/*
 * treg.c — the register file, the command processor and the driver's
 * bring-up sequence against it.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_reg.h"
#include "lt_why.h"
#include "reg_gc11.h"
#include "reg_ih6.h"
#include "reg_nbio43.h"
#include "reg_smuio13.h"
#include "mes11_ids.h"
#include "mqd11_ids.h"
#include "disc_ids.h"
#include "pte_ids.h"
#include "pm4_ids.h"
#include "model_ids.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ---- The device under test ---- */

static lt_dvst_t *dv(void)
{
    return lt_dvix(0u);
}

/* ---- The memory the driver would have had ---- */

#define PG        4096u
#define TR_NSYS   256u
#define TR_WB     0u
#define TR_IH     1u
#define TR_KIQ    2u
#define TR_MES    3u
#define TR_GFX    4u
#define TR_KCQ    5u
#define TR_IB     6u
#define TR_AQL    7u
#define TR_KARG   8u
#define TR_DATA   9u
#define TR_KO     12u
#define TR_GART   0x200000ull
#define TR_MQD    0x10000ull
#define TR_ROOT   0x400000ull
#define TR_PDB0   0x500000ull
#define TR_PTB    0x510000ull
#define TR_MAXMC  0x7FFFFFFFFFFFull
#define TR_GSIZE  (512ull << 20)
#define TR_GSTART ((TR_MAXMC - TR_GSIZE + 1u) & ~((1ull << 32) - 1u))
#define TR_KIQDB  (LT_PT_AMDGPU_NAVI10_DOORBELL_MES_RING1 << 1)
#define TR_MESDB  (LT_PT_AMDGPU_NAVI10_DOORBELL_MES_RING0 << 1)
#define TR_GFXDB  (LT_PT_AMDGPU_NAVI10_DOORBELL_GFX_RING0 << 1)
#define TR_KCQDB  (LT_PT_AMDGPU_NAVI10_DOORBELL_MEC_RING0 << 1)
#define TR_AQLDB  0x40u
#define TR_IHDB   (LT_PT_AMDGPU_NAVI10_DOORBELL_IH << 1)
#define TR_SEQ    0x11u

static uint8_t SYS[TR_NSYS * PG] __attribute__((aligned(4096)));
static uint32_t WP[LT_MAX_RQ];

static uint64_t spa(uint32_t pg)
{
    return (uint64_t)(uintptr_t)(SYS + pg * PG);
}

static uint64_t gtt(uint32_t pg)
{
    return TR_GSTART + (uint64_t)pg * PG;
}

static uint32_t *sysw(uint32_t pg, uint32_t dw)
{
    return (uint32_t *)(void *)(SYS + pg * PG + dw * 4u);
}

static uint64_t pte(uint64_t pa)
{
    return pa | (1ull << (LT_PT_B_AMDGPU_PTE_VALID & 0xFFFFu))
              | (1ull << (LT_PT_B_AMDGPU_PTE_SYSTEM & 0xFFFFu))
              | (1ull << (LT_PT_B_AMDGPU_PTE_READABLE & 0xFFFFu))
              | (1ull << (LT_PT_B_AMDGPU_PTE_WRITEABLE & 0xFFFFu));
}

static void W(lt_rblk_t b, uint32_t code, uint32_t v)
{
    (void)lt_rgwr(lt_rgabs(b, code), v);
}

static uint32_t R(lt_rblk_t b, uint32_t code)
{
    return lt_rgrd(lt_rgabs(b, code));
}

static uint16_t lastw(void)
{
    uint32_t n = lt_wn();
    return (n > 0u) ? lt_wat(n - 1u)->code : 0u;
}

/* ---- What the driver programs before any block is up ---- */

static int start(const char *asic)
{
    lt_wclr();
    lt_dvrst();
    lt_rgrst();
    if (lt_rgini(asic) != LT_OK) return 0;
    memset(SYS, 0, sizeof SYS);
    memset(WP, 0, sizeof WP);
    if (lt_dvsys(dv(), spa(0), SYS, sizeof SYS) != LT_OK) return 0;
    for (uint32_t i = 0u; i < TR_NSYS; i++)
        lt_dvp64(lt_dvram(dv()) + TR_GART + i * 8u, 0x00080000u, pte(spa(i)));
    return 1;
}

static void gart(void)
{
    uint64_t pt = TR_GART | (1ull << (LT_PT_B_AMDGPU_PTE_VALID & 0xFFFFu));

    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_BASE_ADDR_LO32, (uint32_t)pt);
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_BASE_ADDR_HI32, (uint32_t)(pt >> 32));
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_START_ADDR_LO32, (uint32_t)(TR_GSTART >> 12));
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_START_ADDR_HI32, (uint32_t)(TR_GSTART >> 44));
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_END_ADDR_LO32,
      (uint32_t)((TR_GSTART + TR_GSIZE - 1u) >> 12));
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_END_ADDR_HI32,
      (uint32_t)((TR_GSTART + TR_GSIZE - 1u) >> 44));
    W(LT_RB_GC, LT_R_GC_GCMC_VM_AGP_BASE, 0u);
    W(LT_RB_GC, LT_R_GC_GCMC_VM_AGP_BOT, 0xFFFFFFu);
    W(LT_RB_GC, LT_R_GC_GCMC_VM_AGP_TOP, 0u);
    W(LT_RB_GC, LT_R_GC_GCMC_VM_SYSTEM_APERTURE_LOW_ADDR, 0u);
    W(LT_RB_GC, LT_R_GC_GCMC_VM_SYSTEM_APERTURE_HIGH_ADDR,
      (uint32_t)((lt_dvvsz() - 1u) >> 18));
    W(LT_RB_GC, LT_R_GC_GCMC_VM_MX_L1_TLB_CNTL, R(LT_RB_GC, LT_R_GC_GCMC_VM_MX_L1_TLB_CNTL) | 1u);
    W(LT_RB_GC, LT_R_GC_GCVM_L2_CNTL, R(LT_RB_GC, LT_R_GC_GCVM_L2_CNTL) | 1u);
    W(LT_RB_GC, LT_R_GC_GCVM_L2_CNTL2, 3u);
    W(LT_RB_GC, LT_R_GC_GCVM_L2_CNTL3, 0x80120007u);
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_CNTL,
      lt_rgput(0u, LT_RB_GC_GCVM_CONTEXT0_CNTL_ENABLE_CONTEXT, 1u));
    for (uint32_t i = 1u; i < 16u; i++) {
        uint32_t c = lt_rgput(0u, LT_RB_GC_GCVM_CONTEXT0_CNTL_ENABLE_CONTEXT, 1u);
        c = lt_rgput(c, LT_RB_GC_GCVM_CONTEXT0_CNTL_PAGE_TABLE_DEPTH, 2u);
        W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_CNTL + i, c);
        W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_END_ADDR_LO32 + 2u * i, 0xFFFFFFFFu);
        W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_END_ADDR_HI32 + 2u * i, 0xFu);
    }
    for (uint32_t i = 0u; i < 18u; i++) {
        W(LT_RB_GC, LT_R_GC_GCVM_INVALIDATE_ENG0_ADDR_RANGE_LO32 + 2u * i, 0xFFFFFFFFu);
        W(LT_RB_GC, LT_R_GC_GCVM_INVALIDATE_ENG0_ADDR_RANGE_HI32 + 2u * i, 0x1Fu);
    }
    W(LT_RB_GC, LT_R_GC_CP_DEBUG, R(LT_RB_GC, LT_R_GC_CP_DEBUG));
    W(LT_RB_GC, LT_R_GC_GCVM_L2_PROTECTION_FAULT_CNTL, 0x3FFFFFFEu);
}

static int flush(void)
{
    uint32_t req = lt_rgput(0u, LT_RB_GC_GCVM_INVALIDATE_ENG0_REQ_PER_VMID_INVALIDATE_REQ, 1u);

    if ((R(LT_RB_GC, LT_R_GC_GCVM_INVALIDATE_ENG0_SEM + 17u) & 1u) == 0u) return 0;
    W(LT_RB_GC, LT_R_GC_GCVM_INVALIDATE_ENG0_REQ + 17u, req);
    if ((R(LT_RB_GC, LT_R_GC_GCVM_INVALIDATE_ENG0_ACK + 17u) & 1u) == 0u) return 0;
    W(LT_RB_GC, LT_R_GC_GCVM_INVALIDATE_ENG0_SEM + 17u, 0u);
    return 1;
}

static void ihinit(void)
{
    uint32_t c;

    W(LT_RB_IH, LT_R_IH_IH_RB_CNTL, 0u);
    W(LT_RB_NBIO, LT_R_NBIO_BIF_BX0_INTERRUPT_CNTL2, 0u);
    W(LT_RB_NBIO, LT_R_NBIO_BIF_BX0_INTERRUPT_CNTL, 0u);
    W(LT_RB_IH, LT_R_IH_IH_RB_BASE, (uint32_t)(gtt(TR_IH) >> 8));
    W(LT_RB_IH, LT_R_IH_IH_RB_BASE_HI, (uint32_t)(gtt(TR_IH) >> 40) & 0xFFu);
    c = lt_rgput(0u, LT_RB_IH_IH_RB_CNTL_RB_SIZE, 10u);
    c = lt_rgput(c, LT_RB_IH_IH_RB_CNTL_WPTR_WRITEBACK_ENABLE, 1u);
    c = lt_rgput(c, LT_RB_IH_IH_RB_CNTL_WPTR_OVERFLOW_CLEAR, 1u);
    W(LT_RB_IH, LT_R_IH_IH_RB_CNTL, c);
    W(LT_RB_IH, LT_R_IH_IH_RB_WPTR_ADDR_LO, (uint32_t)(gtt(TR_WB) + 16u));
    W(LT_RB_IH, LT_R_IH_IH_RB_WPTR_ADDR_HI, (uint32_t)((gtt(TR_WB) + 16u) >> 32) & 0xFFFFu);
    W(LT_RB_IH, LT_R_IH_IH_RB_WPTR, 0u);
    W(LT_RB_IH, LT_R_IH_IH_RB_RPTR, 0u);
    W(LT_RB_IH, LT_R_IH_IH_DOORBELL_RPTR,
      lt_rgput(lt_rgput(0u, LT_RB_IH_IH_DOORBELL_RPTR_OFFSET, TR_IHDB),
               LT_RB_IH_IH_DOORBELL_RPTR_ENABLE, 1u));
    W(LT_RB_IH, LT_R_IH_IH_STORM_CLIENT_LIST_CNTL, 1u << 18);
    W(LT_RB_IH, LT_R_IH_IH_INT_FLOOD_CNTL, 1u);
    W(LT_RB_IH, LT_R_IH_IH_MSI_STORM_CTRL, 3u);
    W(LT_RB_IH, LT_R_IH_IH_RB_CNTL, lt_rgput(c, LT_RB_IH_IH_RB_CNTL_RB_ENABLE, 1u));
}

/* ---- Rings ---- */

static uint32_t *ring(uint32_t pg, uint32_t db)
{
    (void)db;
    return sysw(pg, 0u);
}

static void pw(uint32_t pg, uint32_t db, uint32_t v)
{
    ring(pg, db)[WP[pg] & 1023u] = v;
    WP[pg]++;
}

static lt_res_t commit(uint32_t pg, uint32_t db)
{
    uint32_t *w = &WP[pg];
    uint32_t pad = (256u - (*w & 255u)) & 255u;

    for (uint32_t i = 0u; i < pad; i++) pw(pg, db, 0xFFFF1000u);
    return lt_rgdb(db, *w);
}

static void cmqd(uint64_t at, uint64_t rb, uint32_t db, uint64_t rptr,
                 uint64_t wptr, uint32_t vmid, uint32_t bufsz)
{
    uint8_t *m = lt_dvram(dv()) + at;
    uint32_t c;

    memset(m, 0, LT_MQ_Z_CMQD);
    lt_dvp64(m, LT_MQ_CMQD_HEADER, 0xC0310800u);
    lt_dvp64(m, LT_MQ_CMQD_CP_HQD_PQ_BASE_LO, (uint32_t)(rb >> 8));
    lt_dvp64(m, LT_MQ_CMQD_CP_HQD_PQ_BASE_HI, (uint32_t)(rb >> 40));
    lt_dvp64(m, LT_MQ_CMQD_CP_HQD_PQ_RPTR_REPORT_ADDR_LO, (uint32_t)rptr);
    lt_dvp64(m, LT_MQ_CMQD_CP_HQD_PQ_RPTR_REPORT_ADDR_HI, (uint32_t)(rptr >> 32));
    lt_dvp64(m, LT_MQ_CMQD_CP_HQD_PQ_WPTR_POLL_ADDR_LO, (uint32_t)wptr);
    lt_dvp64(m, LT_MQ_CMQD_CP_HQD_PQ_WPTR_POLL_ADDR_HI, (uint32_t)(wptr >> 32));
    c = lt_rgput(0x00308509u, LT_RB_GC_CP_HQD_PQ_CONTROL_QUEUE_SIZE, bufsz);
    lt_dvp64(m, LT_MQ_CMQD_CP_HQD_PQ_CONTROL, c);
    c = lt_rgput(0u, LT_RB_GC_CP_HQD_PQ_DOORBELL_CONTROL_DOORBELL_OFFSET, db);
    c = lt_rgput(c, LT_RB_GC_CP_HQD_PQ_DOORBELL_CONTROL_DOORBELL_EN, 1u);
    lt_dvp64(m, LT_MQ_CMQD_CP_HQD_PQ_DOORBELL_CONTROL, c);
    lt_dvp64(m, LT_MQ_CMQD_CP_HQD_VMID, vmid);
    lt_dvp64(m, LT_MQ_CMQD_CP_HQD_ACTIVE, 1u);
}

static void gmqd(uint64_t at, uint64_t rb, uint32_t db, uint64_t rptr, uint64_t wptr)
{
    uint8_t *m = lt_dvram(dv()) + at;
    uint32_t c;

    memset(m, 0, LT_MQ_Z_GMQD);
    lt_dvp64(m, LT_MQ_GMQD_CP_GFX_HQD_BASE, (uint32_t)(rb >> 8));
    lt_dvp64(m, LT_MQ_GMQD_CP_GFX_HQD_BASE_HI, (uint32_t)(rb >> 40));
    lt_dvp64(m, LT_MQ_GMQD_CP_GFX_HQD_RPTR_ADDR, (uint32_t)rptr);
    lt_dvp64(m, LT_MQ_GMQD_CP_GFX_HQD_RPTR_ADDR_HI, (uint32_t)(rptr >> 32));
    lt_dvp64(m, LT_MQ_GMQD_CP_RB_WPTR_POLL_ADDR_LO, (uint32_t)wptr);
    lt_dvp64(m, LT_MQ_GMQD_CP_RB_WPTR_POLL_ADDR_HI, (uint32_t)(wptr >> 32));
    c = lt_rgput(0x00a00000u, LT_RB_GC_CP_GFX_HQD_CNTL_RB_BUFSZ, 9u);
    lt_dvp64(m, LT_MQ_GMQD_CP_GFX_HQD_CNTL, c);
    c = lt_rgput(0u, LT_RB_GC_CP_RB_DOORBELL_CONTROL_DOORBELL_OFFSET, db);
    c = lt_rgput(c, LT_RB_GC_CP_RB_DOORBELL_CONTROL_DOORBELL_EN, 1u);
    lt_dvp64(m, LT_MQ_GMQD_CP_RB_DOORBELL_CONTROL, c);
    lt_dvp64(m, LT_MQ_GMQD_CP_GFX_HQD_ACTIVE, 1u);
}

/* ---- gfx_v11_0_hw_init as far as the KIQ, then the MES ring through it ---- */

static void kiqreg(void)
{
    const uint8_t *m = lt_dvram(dv()) + TR_MQD;
    uint32_t sel = lt_rgput(lt_rgput(0u, LT_RB_GC_GRBM_GFX_CNTL_MEID, 3u),
                            LT_RB_GC_GRBM_GFX_CNTL_PIPEID, 1u);

    W(LT_RB_GC, LT_R_GC_GRBM_GFX_CNTL, sel);
    W(LT_RB_GC, LT_R_GC_CP_HQD_VMID, 0u);
    W(LT_RB_GC, LT_R_GC_CP_HQD_PQ_DOORBELL_CONTROL, 0u);
    W(LT_RB_GC, LT_R_GC_CP_MQD_BASE_ADDR, (uint32_t)TR_MQD);
    W(LT_RB_GC, LT_R_GC_CP_MQD_BASE_ADDR_HI, 0u);
    W(LT_RB_GC, LT_R_GC_CP_MQD_CONTROL, 0u);
    W(LT_RB_GC, LT_R_GC_CP_HQD_PQ_BASE, lt_dvg32(m, LT_MQ_CMQD_CP_HQD_PQ_BASE_LO));
    W(LT_RB_GC, LT_R_GC_CP_HQD_PQ_BASE_HI, lt_dvg32(m, LT_MQ_CMQD_CP_HQD_PQ_BASE_HI));
    W(LT_RB_GC, LT_R_GC_CP_HQD_PQ_RPTR_REPORT_ADDR,
      lt_dvg32(m, LT_MQ_CMQD_CP_HQD_PQ_RPTR_REPORT_ADDR_LO));
    W(LT_RB_GC, LT_R_GC_CP_HQD_PQ_RPTR_REPORT_ADDR_HI,
      lt_dvg32(m, LT_MQ_CMQD_CP_HQD_PQ_RPTR_REPORT_ADDR_HI));
    W(LT_RB_GC, LT_R_GC_CP_HQD_PQ_CONTROL, lt_dvg32(m, LT_MQ_CMQD_CP_HQD_PQ_CONTROL));
    W(LT_RB_GC, LT_R_GC_CP_HQD_PQ_WPTR_POLL_ADDR,
      lt_dvg32(m, LT_MQ_CMQD_CP_HQD_PQ_WPTR_POLL_ADDR_LO));
    W(LT_RB_GC, LT_R_GC_CP_HQD_PQ_WPTR_POLL_ADDR_HI,
      lt_dvg32(m, LT_MQ_CMQD_CP_HQD_PQ_WPTR_POLL_ADDR_HI));
    W(LT_RB_GC, LT_R_GC_CP_HQD_PQ_DOORBELL_CONTROL,
      lt_dvg32(m, LT_MQ_CMQD_CP_HQD_PQ_DOORBELL_CONTROL));
    W(LT_RB_GC, LT_R_GC_CP_HQD_PERSISTENT_STATE, 0x0BE05501u);
    W(LT_RB_GC, LT_R_GC_CP_HQD_ACTIVE, 1u);
    W(LT_RB_GC, LT_R_GC_GRBM_GFX_CNTL, 0u);
}

static void mapq(uint32_t me, uint32_t eng, uint32_t pipe, uint32_t queue,
                 uint32_t db, uint64_t mqd, uint64_t wptr)
{
    uint32_t w1 = lt_rgput(0u, LT_P4_B_MAP_QUEUES_ME, me);

    w1 = lt_rgput(w1, LT_P4_B_MAP_QUEUES_ENGINE_SEL, eng);
    w1 = lt_rgput(w1, LT_P4_B_MAP_QUEUES_PIPE, pipe);
    w1 = lt_rgput(w1, LT_P4_B_MAP_QUEUES_QUEUE, queue);
    w1 = lt_rgput(w1, LT_P4_B_MAP_QUEUES_NUM_QUEUES, 1u);
    pw(TR_KIQ, TR_KIQDB, (3u << 30) | (LT_P4_OP_MAP_QUEUES << 8) | (5u << 16));
    pw(TR_KIQ, TR_KIQDB, w1);
    pw(TR_KIQ, TR_KIQDB, lt_rgput(0u, LT_P4_B_MAP_QUEUES_DOORBELL_OFFSET, db));
    pw(TR_KIQ, TR_KIQDB, (uint32_t)mqd);
    pw(TR_KIQ, TR_KIQDB, (uint32_t)(mqd >> 32));
    pw(TR_KIQ, TR_KIQDB, (uint32_t)wptr);
    pw(TR_KIQ, TR_KIQDB, (uint32_t)(wptr >> 32));
}

static void wreg(uint32_t pg, uint32_t db, uint32_t reg, uint32_t v, uint32_t cmd)
{
    pw(pg, db, (3u << 30) | (LT_P4_OP_WRITE_DATA << 8) | (3u << 16));
    pw(pg, db, cmd);
    pw(pg, db, reg);
    pw(pg, db, 0u);
    pw(pg, db, v);
}

static int gfxinit(void)
{
    W(LT_RB_GC, LT_R_GC_CPC_PSP_DEBUG, R(LT_RB_GC, LT_R_GC_CPC_PSP_DEBUG) | (1u << 3));
    if (R(LT_RB_GC, LT_R_GC_GB_ADDR_CONFIG) == 0u) return 0;
    gart();
    if (!flush()) return 0;
    W(LT_RB_GC, LT_R_GC_GRBM_CNTL, 0xFFu);
    for (uint32_t i = 0u; i < 16u; i++) {
        W(LT_RB_GC, LT_R_GC_GRBM_GFX_CNTL, lt_rgput(0u, LT_RB_GC_GRBM_GFX_CNTL_VMID, i));
        W(LT_RB_GC, LT_R_GC_SH_MEM_CONFIG, 0x0000C00Cu);
        W(LT_RB_GC, LT_R_GC_SH_MEM_BASES, (i != 0u) ? 0x00010001u : 0u);
    }
    W(LT_RB_GC, LT_R_GC_GRBM_GFX_CNTL, 0u);
    for (uint32_t i = 8u; i < 16u; i++) {
        W(LT_RB_GC, LT_R_GC_GDS_VMID0_BASE + 2u * i, 0u);
        W(LT_RB_GC, LT_R_GC_GDS_VMID0_SIZE + 2u * i, 0u);
    }
    W(LT_RB_GC, LT_R_GC_RLC_CNTL, 0u);
    W(LT_RB_GC, LT_R_GC_RLC_CGCG_CGLS_CTRL, 0u);
    W(LT_RB_GC, LT_R_GC_RLC_PG_CNTL, 0u);
    W(LT_RB_GC, LT_R_GC_RLC_GPM_UCODE_ADDR, 0u);
    W(LT_RB_GC, LT_R_GC_RLC_GPM_UCODE_DATA, 0u);
    W(LT_RB_GC, LT_R_GC_RLC_CSIB_ADDR_LO, (uint32_t)gtt(TR_WB));
    W(LT_RB_GC, LT_R_GC_RLC_CNTL, 1u);
    W(LT_RB_GC, LT_R_GC_CP_RB_DOORBELL_RANGE_LOWER, (TR_GFXDB / 2u * 2u) << 2);
    W(LT_RB_GC, LT_R_GC_CP_RB_DOORBELL_RANGE_UPPER,
      (LT_PT_AMDGPU_NAVI10_DOORBELL_GFX_USERQUEUE_END * 2u) << 2);
    W(LT_RB_GC, LT_R_GC_CP_MEC_DOORBELL_RANGE_LOWER, 0u);
    W(LT_RB_GC, LT_R_GC_CP_MEC_DOORBELL_RANGE_UPPER,
      (LT_PT_AMDGPU_NAVI10_DOORBELL_USERQUEUE_END * 2u) << 2);
    W(LT_RB_GC, LT_R_GC_CP_MEC_RS64_CNTL, 0u);
    W(LT_RB_GC, LT_R_GC_CP_ME_CNTL, 0u);
    if (R(LT_RB_GC, LT_R_GC_CP_STAT) != 0u) return 0;
    W(LT_RB_GC, LT_R_GC_CP_MES_CNTL, 0x00030000u);
    W(LT_RB_GC, LT_R_GC_CP_MES_CNTL, 0x0C000000u);
    W(LT_RB_GC, LT_R_GC_GRBM_GFX_CNTL, lt_rgput(0u, LT_RB_GC_GRBM_GFX_CNTL_MEID, 3u));
    if ((R(LT_RB_GC, LT_R_GC_CP_MES_GP3_LO) & 0xFFFu) < 0x47u) return 0;
    W(LT_RB_GC, LT_R_GC_GRBM_GFX_CNTL, 0u);
    W(LT_RB_GC, LT_R_GC_RLC_CP_SCHEDULERS, 0xE8u);
    return 1;
}

static int mesinit(void)
{
    cmqd(TR_MQD, gtt(TR_KIQ), TR_KIQDB, gtt(TR_WB) + 32u, gtt(TR_WB) + 40u, 0u, 9u);
    kiqreg();
    if (lt_rgq(TR_KIQDB) == NULL) return 0;
    cmqd(TR_MQD + PG, gtt(TR_MES), TR_MESDB, gtt(TR_WB) + 48u, gtt(TR_WB) + 56u, 0u, 9u);
    mapq(2u, 5u, 0u, 0u, TR_MESDB, TR_MQD + PG, gtt(TR_WB) + 56u);
    W(LT_RB_GC, LT_R_GC_SCRATCH_REG0, 0xCAFEDEADu);
    wreg(TR_KIQ, TR_KIQDB, lt_rgabs(LT_RB_GC, LT_R_GC_SCRATCH_REG0), 0xDEADBEEFu, 1u << 16);
    if (commit(TR_KIQ, TR_KIQDB) != LT_OK) return 0;
    if (R(LT_RB_GC, LT_R_GC_SCRATCH_REG0) != 0xDEADBEEFu) return 0;
    return lt_rgq(TR_MESDB) != NULL;
}

/* ---- MES frames ---- */

static uint8_t *frame(uint32_t op)
{
    uint8_t *f = SYS + TR_MES * PG + (WP[TR_MES] & 1023u) * 4u;
    uint32_t h = lt_rgput(0u, LT_ME_B_HDR_TYPE, LT_ME_MES_API_TYPE_SCHEDULER);

    h = lt_rgput(h, LT_ME_B_HDR_OPCODE, op);
    h = lt_rgput(h, LT_ME_B_HDR_DWSIZE, LT_ME_API_FRAME_SIZE_IN_DWORDS);
    memset(f, 0, LT_ME_Z_ADDQ);
    lt_dvp64(f, LT_ME_HDR_U32ALL, h);
    WP[TR_MES] += LT_ME_API_FRAME_SIZE_IN_DWORDS;
    return f;
}

static void fence(uint8_t *f, uint32_t stat, uint32_t slot, uint64_t v)
{
    lt_dvp64(f + (stat & 0xFFFFu), LT_ME_STATUS_API_COMPLETION_FENCE_ADDR,
             gtt(TR_WB) + slot * 8u);
    lt_dvp64(f + (stat & 0xFFFFu), LT_ME_STATUS_API_COMPLETION_FENCE_VALUE, v);
}

static lt_res_t submit(uint8_t *f, uint32_t stat, uint32_t seq)
{
    uint8_t *q;

    *sysw(TR_WB, 2u) = 0u; *sysw(TR_WB, 3u) = 0u;
    fence(f, stat, 1u, 1u);
    q = frame(LT_ME_MES_SCH_API_QUERY_SCHEDULER_STATUS);
    fence(q, LT_ME_QUERY_API_STATUS, 0u, seq);
    return lt_rgdb(TR_MESDB, WP[TR_MES]);
}

static int hwrsrc(void)
{
    uint8_t *f = frame(LT_ME_MES_SCH_API_SET_HW_RSRC);

    lt_dvp64(f, LT_ME_HWRSRC_VMID_MASK_GFXHUB, 0xFFFFFF00u);
    lt_dvp64(f, LT_ME_HWRSRC_VMID_MASK_MMHUB, 0xFFFFFF00u);
    lt_dvp64(f, LT_ME_HWRSRC_G_SCH_CTX_GPU_MC_PTR, gtt(TR_WB) + 64u);
    lt_dvp64(f, LT_ME_HWRSRC_QUERY_STATUS_FENCE_GPU_MC_PTR, gtt(TR_WB) + 72u);
    if (submit(f, LT_ME_HWRSRC_API_STATUS, 1u) != LT_OK) return 0;
    if (*sysw(TR_WB, 2u) != 1u || *sysw(TR_WB, 0u) != 1u) return 0;
    f = frame(LT_ME_MES_SCH_API_SET_HW_RSRC_1);
    if (submit(f, LT_ME_HWRSRC1_API_STATUS, 2u) != LT_OK) return 0;
    return *sysw(TR_WB, 0u) == 2u;
}

static int legacy(uint32_t ty, uint32_t db, uint64_t mqd, uint32_t seq)
{
    uint8_t *f = frame(LT_ME_MES_SCH_API_ADD_QUEUE);
    uint32_t fl = lt_rgput(0u, LT_ME_B_ADDQ_MAP_LEGACY_KQ, 1u);

    lt_dvp64(f, LT_ME_ADDQ_QUEUE_TYPE, ty);
    lt_dvp64(f, LT_ME_ADDQ_DOORBELL_OFFSET, db);
    lt_dvp64(f, LT_ME_ADDQ_MQD_ADDR, mqd);
    lt_dvp64(f, LT_ME_ADDQ_MAP_LEGACY_KQ, fl);
    if (submit(f, LT_ME_ADDQ_API_STATUS, seq) != LT_OK) return 0;
    return *sysw(TR_WB, 0u) == seq && lt_rgq(db) != NULL;
}

static int bring(void)
{
    if (!start("gfx1100")) return 0;
    W(LT_RB_NBIO, LT_R_NBIO_BIF_BX0_REMAP_HDP_MEM_FLUSH_CNTL, 0x7F000u);
    W(LT_RB_NBIO, LT_R_NBIO_BIF_BX0_REMAP_HDP_REG_FLUSH_CNTL, 0x7F004u);
    W(LT_RB_NBIO, LT_R_NBIO_RCC_DEV0_EPF0_RCC_DOORBELL_APER_EN, 1u);
    gart();
    if (!flush()) return 0;
    ihinit();
    if (!gfxinit() || !mesinit() || !hwrsrc()) return 0;
    cmqd(TR_MQD + 2u * PG, gtt(TR_KCQ), TR_KCQDB, gtt(TR_WB) + 80u, gtt(TR_WB) + 88u, 0u, 9u);
    gmqd(TR_MQD + 3u * PG, gtt(TR_GFX), TR_GFXDB, gtt(TR_WB) + 96u, gtt(TR_WB) + 104u);
    if (!legacy(LT_ME_MES_QUEUE_TYPE_COMPUTE, TR_KCQDB, TR_MQD + 2u * PG, 3u)) return 0;
    if (!legacy(LT_ME_MES_QUEUE_TYPE_GFX, TR_GFXDB, TR_MQD + 3u * PG, 4u)) return 0;
    return 1;
}

static int rtest(uint32_t pg, uint32_t db)
{
    W(LT_RB_GC, LT_R_GC_SCRATCH_REG0, 0xCAFEDEADu);
    pw(pg, db, (3u << 30) | (LT_P4_OP_SET_UCONFIG_REG << 8) | (1u << 16));
    pw(pg, db, lt_rgabs(LT_RB_GC, LT_R_GC_SCRATCH_REG0) - LT_P4_SET_UCONFIG_REG_START);
    pw(pg, db, 0xDEADBEEFu);
    if (commit(pg, db) != LT_OK) return 0;
    return R(LT_RB_GC, LT_R_GC_SCRATCH_REG0) == 0xDEADBEEFu;
}

static int ibtest(uint32_t pg, uint32_t db, uint32_t me)
{
    uint32_t *ib = sysw(TR_IB, 0u);
    uint32_t irq, e;

    *sysw(TR_WB, 8u) = 0xCAFEDEADu;
    ib[0] = (3u << 30) | (LT_P4_OP_WRITE_DATA << 8) | (3u << 16);
    ib[1] = (5u << 8) | (1u << 20);
    ib[2] = (uint32_t)(gtt(TR_WB) + 32u);
    ib[3] = (uint32_t)((gtt(TR_WB) + 32u) >> 32);
    ib[4] = 0xDEADBEEFu;
    pw(pg, db, (3u << 30) | (LT_P4_OP_INDIRECT_BUFFER << 8) | (2u << 16));
    pw(pg, db, (uint32_t)gtt(TR_IB));
    pw(pg, db, (uint32_t)(gtt(TR_IB) >> 32));
    pw(pg, db, 5u | (1u << 23));
    pw(pg, db, (3u << 30) | (LT_P4_OP_RELEASE_MEM << 8) | (6u << 16));
    pw(pg, db, 0x14u | (5u << 8));
    pw(pg, db, (1u << 29) | (2u << 24));
    pw(pg, db, (uint32_t)(gtt(TR_WB) + 36u));
    pw(pg, db, (uint32_t)((gtt(TR_WB) + 36u) >> 32));
    pw(pg, db, TR_SEQ);
    pw(pg, db, 0u);
    pw(pg, db, 0u);
    (void)lt_rgint();
    if (commit(pg, db) != LT_OK) return 0;
    irq = lt_rgint();
    if (*sysw(TR_WB, 8u) != 0xDEADBEEFu || *sysw(TR_WB, 9u) != TR_SEQ) return 0;
    if (irq != 1u) return 0;
    e = sysw(TR_IH, (R(LT_RB_IH, LT_R_IH_IH_RB_WPTR) - 32u) / 4u)[0];
    return (e & 0xFFu) == LT_DS_SOC21_IH_CLIENTID_GRBM_CP
        && ((e >> 8) & 0xFFu) == LT_DS_GFX_11_0_0__SRCID__CP_EOP_INTERRUPT
        && ((e >> 16) & 0xFFu) == (me << 2);
}

/* ---- The spec is the kernel's, and the anchors agree ---- */

static void reg01(void)
{
    CHECK(start("gfx1100"));
    CHEQX(lt_rgabs(LT_RB_GC, LT_R_GC_GRBM_CNTL), LT_P4_SET_CONFIG_REG_START);
    CHEQX(lt_rgabs(LT_RB_GC, LT_R_GC_PA_SC_TILE_STEERING_OVERRIDE) - 0xD7u,
          LT_P4_SET_CONTEXT_REG_START);
    CHEQX(lt_rgabs(LT_RB_GC, LT_R_GC_SCRATCH_REG0) >= LT_P4_SET_UCONFIG_REG_START, 1u);
    CHEQX(lt_rgabs(LT_RB_NBIO, LT_R_NBIO_RCC_DEV0_EPF0_RCC_CONFIG_MEMSIZE), 0xDE3u);
    CHEQX(lt_rgabs(LT_RB_NBIO, LT_R_NBIO_BIF_BX_PF0_MM_INDEX), 0u);
    CHEQX(lt_rgabs(LT_RB_NBIO, LT_R_NBIO_BIF_BX_PF0_MM_DATA), 1u);
    CHEQX(lt_rgabs(LT_RB_NBIO, LT_R_NBIO_BIF_BX_PF0_MM_INDEX_HI), 6u);
    CHEQX(lt_rgabs(LT_RB_SMUIO, LT_R_SMUIO_GOLDEN_TSC_COUNT_LOWER) - 0x2Eu, 0x16A00u);
    CHEQX(lt_rgblk(LT_RB_MP0)->base[0] + 0x61u, 0x16061u);
    CHEQI(lt_rg_gcn, 593);
    CHEQI(lt_rgpck()->nblk, 10);
    PASS();
}
TH_REG("reg", 1, "the register bases agree with every anchor the kernel quotes", reg01)

/* ---- The discovery binary, read the way amdgpu_discovery_init reads it ---- */

static uint16_t bsum(const uint8_t *p, uint32_t n)
{
    uint16_t s = 0u;
    for (uint32_t i = 0u; i < n; i++) s = (uint16_t)(s + p[i]);
    return s;
}

static void reg02(void)
{
    const uint8_t *b;
    uint32_t off, sz, ipo, nip, gc = 0u;

    CHECK(start("gfx1100"));
    b = lt_dvpa(dv(), lt_rgdsc(), 0u, LT_MAX_RDISC);
    CHECK(b != NULL);
    CHEQX(lt_dvg32(b, LT_DS_BHDR_BINARY_SIGNATURE), LT_DS_BINARY_SIGNATURE);
    off = (LT_DS_BHDR_BINARY_CHECKSUM & 0xFFFFu) + 2u;
    sz  = lt_dvg32(b, LT_DS_BHDR_BINARY_SIZE) - off;
    CHEQX(bsum(b + off, sz), lt_dvg32(b, LT_DS_BHDR_BINARY_CHECKSUM));
    ipo = lt_dvg32(b + (LT_DS_BHDR_TABLE_LIST & 0xFFFFu), LT_DS_TINFO_OFFSET);
    CHEQX(lt_dvg32(b + ipo, LT_DS_IHDR_SIGNATURE), LT_DS_DISCOVERY_TABLE_SIGNATURE);
    CHEQX(bsum(b + ipo, lt_dvg32(b + ipo, LT_DS_IHDR_SIZE)),
          lt_dvg32(b + (LT_DS_BHDR_TABLE_LIST & 0xFFFFu), LT_DS_TINFO_CHECKSUM));
    off = lt_dvg32(b + ipo + (LT_DS_IHDR_DIE_INFO & 0xFFFFu), LT_DS_DINFO_DIE_OFFSET);
    nip = lt_dvg32(b + off, LT_DS_DHDR_NUM_IPS);
    CHEQI(nip, 10);
    off += LT_DS_Z_DHDR;
    for (uint32_t i = 0u; i < nip; i++) {
        const uint8_t *ip = b + off;
        uint32_t nb = lt_dvg32(ip, LT_DS_IPV4_NUM_BASE_ADDRESS);
        if (lt_dvg32(ip, LT_DS_IPV4_HW_ID) == LT_DS_GC_HWID) {
            CHEQI(lt_dvg32(ip, LT_DS_IPV4_MAJOR), 11);
            CHEQX(lt_dvg32(ip, LT_DS_IPV4_BASE_ADDRESS), lt_rgblk(LT_RB_GC)->base[0]);
            gc++;
        }
        off += (LT_DS_IPV4_BASE_ADDRESS & 0xFFFFu) + 4u * nb;
    }
    CHEQI(gc, 1);
    off = lt_dvg32(b + (LT_DS_BHDR_TABLE_LIST & 0xFFFFu) + LT_DS_GC * LT_DS_Z_TINFO,
                   LT_DS_TINFO_OFFSET);
    CHEQX(lt_dvg32(b + off, LT_DS_GHDR_TABLE_ID), LT_DS_GC_TABLE_ID);
    CHEQI(lt_dvg32(b + off, LT_DS_GCINFO_GC_NUM_SE), LT_MD_GC_NUM_SE);
    off = lt_dvg32(b + (LT_DS_BHDR_TABLE_LIST & 0xFFFFu) + LT_DS_HARVEST_INFO * LT_DS_Z_TINFO,
                   LT_DS_TINFO_OFFSET);
    CHEQX(lt_dvg32(b + off, LT_DS_HHDR_SIGNATURE), LT_DS_HARVEST_TABLE_SIGNATURE);
    PASS();
}
TH_REG("reg", 2, "the discovery binary checksums and lists the blocks", reg02)

/* ---- Refusals by name ---- */

static void reg03(void)
{
    lt_rblk_t blk;

    CHECK(start("gfx1100"));
    lt_wclr();
    CHEQX(lt_rgrd(0x1F000u), 0u);
    CHEQI(lastw(), LT_W_RNOREG);
    CHEQX(lt_rgrd(lt_rgabs(LT_RB_GC, LT_R_GC_GRBM_CNTL) + 1u), 0u);
    CHEQI(lastw(), LT_W_RNOREG);
    CHEQX(R(LT_RB_GC, LT_R_GC_RLC_RLCS_BOOTLOAD_STATUS), 0u);
    CHEQI(lastw(), LT_W_RWALL);
    CHSTR(lt_wat(lt_wn() - 1u)->what, "RLC_RLCS_BOOTLOAD_STATUS");
    CHEQI(lt_rgwr(LT_MD_BAR_BYTES / 4u, 1u), LT_EBAD);
    CHEQI(lastw(), LT_W_RNOBLK);
    CHEQX(R(LT_RB_GC, LT_R_GC_GB_ADDR_CONFIG), 0x545u);
    CHSTR(lt_rgnam(lt_rgabs(LT_RB_GC, LT_R_GC_GB_ADDR_CONFIG), &blk), "GB_ADDR_CONFIG");
    CHEQI(blk, LT_RB_GC);
    CHEQI(lt_rgini("gfx9999"), LT_EBAD);
    CHEQI(lastw(), LT_W_RNOASIC);
    PASS();
}
TH_REG("reg", 3, "an offset in no block, no register, or a wall refuses by name", reg03)

/* ---- nbio: the VRAM window, the memory size, the strap, the indirect window ---- */

static void reg04(void)
{
    uint32_t idx;

    CHECK(start("gfx1100"));
    CHEQI(R(LT_RB_NBIO, LT_R_NBIO_RCC_DEV0_EPF0_RCC_CONFIG_MEMSIZE), LT_MD_VRAM_MB);
    W(LT_RB_NBIO, LT_R_NBIO_BIF_BX_PF0_MM_INDEX, (uint32_t)lt_rgdsc() | 0x80000000u);
    W(LT_RB_NBIO, LT_R_NBIO_BIF_BX_PF0_MM_INDEX_HI, (uint32_t)(lt_rgdsc() >> 31));
    CHEQX(R(LT_RB_NBIO, LT_R_NBIO_BIF_BX_PF0_MM_DATA), LT_DS_BINARY_SIGNATURE);
    W(LT_RB_NBIO, LT_R_NBIO_BIF_BX_PF0_MM_INDEX, 0x80001000u);
    W(LT_RB_NBIO, LT_R_NBIO_BIF_BX_PF0_MM_DATA, 0x12345678u);
    CHEQX(lt_dvg32(lt_dvram(dv()) + 0x1000u, 0x00040000u), 0x12345678u);
    CHEQI(lt_rgfld(R(LT_RB_NBIO, LT_R_NBIO_RCC_STRAP0_RCC_DEV0_EPF0_STRAP0),
                   LT_RB_NBIO_RCC_STRAP0_RCC_DEV0_EPF0_STRAP0_STRAP_ATI_REV_ID_DEV0_F0),
          LT_MD_REV_ID);
    idx = lt_rgabs(LT_RB_NBIO, LT_R_NBIO_S2A_DOORBELL_ENTRY_0_CTRL);
    CHECK((uint64_t)idx * 4u >= LT_MD_BAR_BYTES);
    W(LT_RB_NBIO, LT_R_NBIO_BIF_BX_PF0_RSMU_INDEX, idx * 4u);
    W(LT_RB_NBIO, LT_R_NBIO_BIF_BX_PF0_RSMU_DATA, 0x30000007u);
    CHEQX(R(LT_RB_NBIO, LT_R_NBIO_BIF_BX_PF0_RSMU_DATA), 0x30000007u);
    W(LT_RB_NBIO, LT_R_NBIO_BIF_BX_PF0_GPU_HDP_FLUSH_REQ, 0x5u);
    CHEQX(R(LT_RB_NBIO, LT_R_NBIO_BIF_BX_PF0_GPU_HDP_FLUSH_DONE), 0x5u);
    CHECK(R(LT_RB_SMUIO, LT_R_SMUIO_GOLDEN_TSC_COUNT_LOWER) != 0u);
    PASS();
}
TH_REG("reg", 4, "the VRAM window, the memsize and the indirect window answer", reg04)

/* ---- gmc: the GART and the system aperture ---- */

static void reg05(void)
{
    uint64_t pa = 0u;
    uint32_t sys = 0u;

    CHECK(start("gfx1100"));
    gart();
    CHECK(flush());
    CHEQI(lt_dvwlk(dv(), 0u, gtt(3u) + 0x10u, &pa, &sys), LT_OK);
    CHEQI(sys, 1);
    CHECK(pa == spa(3u) + 0x10u);
    CHECK(lt_dvptr(dv(), 0u, gtt(3u), 8u) == SYS + 3u * PG);
    CHEQI(lt_dvwlk(dv(), 0u, 0x1234u, &pa, &sys), LT_OK);
    CHEQI(sys, 0);
    CHECK(pa == 0x1234u);
    CHECK(lt_dvptr(dv(), 0u, TR_MQD, 16u) == lt_dvram(dv()) + TR_MQD);
    lt_wclr();
    CHECK(lt_dvptr(dv(), 0u, gtt(TR_NSYS + 4u), 8u) == NULL);
    CHEQI(lastw(), LT_W_RWALK);
    CHECK(lt_dvptr(dv(), 0u, 0x100000000000ull, 8u) == NULL);
    CHEQI(lastw(), LT_W_RVMCTX);
    CHECK(lt_dvptr(dv(), 0u, gtt(2u) + PG - 4u, 8u) == SYS + 2u * PG + PG - 4u);
    CHECK(lt_dvptr(dv(), 0u, gtt(TR_NSYS - 1u) + PG - 4u, 8u) == NULL);
    PASS();
}
TH_REG("reg", 5, "the GART table the driver wrote resolves, and a hole faults", reg05)

/* ---- gmc: a process address space of two levels ---- */

static void utab(uint64_t va, uint64_t pa, int huge)
{
    uint64_t pfn = va >> 12, e;
    uint8_t *v = lt_dvram(dv());

    e = TR_PDB0 | 1u;
    lt_dvp64(v + TR_ROOT + (pfn >> 18) * 8u, 0x00080000u, e);
    if (huge) {
        e = pte(pa & ~0x1FFFFFull) | (1ull << (LT_PT_B_AMDGPU_PDE_PTE & 0xFFFFu));
        lt_dvp64(v + TR_PDB0 + ((pfn >> 9) & 0x1FFu) * 8u, 0x00080000u, e);
        return;
    }
    e = (TR_PTB + ((pfn >> 9) & 3u) * PG) | 1u;
    lt_dvp64(v + TR_PDB0 + ((pfn >> 9) & 0x1FFu) * 8u, 0x00080000u, e);
    lt_dvp64(v + TR_PTB + ((pfn >> 9) & 3u) * PG + (pfn & 0x1FFu) * 8u, 0x00080000u, pte(pa));
}

static void uvm(uint32_t vmid)
{
    uint32_t c = lt_rgput(0u, LT_RB_GC_GCVM_CONTEXT0_CNTL_ENABLE_CONTEXT, 1u);

    c = lt_rgput(c, LT_RB_GC_GCVM_CONTEXT0_CNTL_PAGE_TABLE_DEPTH, 2u);
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_BASE_ADDR_LO32 + 2u * vmid, (uint32_t)TR_ROOT | 1u);
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_BASE_ADDR_HI32 + 2u * vmid, 0u);
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_START_ADDR_LO32 + 2u * vmid, 0u);
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_END_ADDR_LO32 + 2u * vmid, 0xFFFFFFFFu);
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_END_ADDR_HI32 + 2u * vmid, 0xFu);
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_CNTL + vmid, c);
}

static void reg06(void)
{
    uint64_t pa = 0u;
    uint32_t sys = 0u;

    CHECK(start("gfx1100"));
    gart();
    uvm(8u);
    utab(spa(5u), spa(5u), 0);
    utab(0x40000000ull, spa(6u) & ~0x1FFFFFull, 1);
    CHECK(lt_dvptr(dv(), 8u, spa(5u) + 8u, 8u) == SYS + 5u * PG + 8u);
    CHEQI(lt_dvwlk(dv(), 8u, 0x40000000ull + (spa(6u) & 0x1FFFFFu), &pa, &sys),
          LT_OK);
    CHECK(pa == spa(6u));
    lt_wclr();
    CHECK(lt_dvptr(dv(), 8u, spa(5u) + 0x800000u, 8u) == NULL);
    CHEQI(lastw(), LT_W_RWALK);
    CHECK(lt_dvptr(dv(), 9u, spa(5u), 8u) == NULL);
    CHEQI(lastw(), LT_W_RWALK);
    CHECK(lt_dvptr(dv(), 3u, spa(5u), 8u) == NULL);
    lt_dvp64(lt_dvram(dv()) + TR_PDB0 + ((spa(5u) >> 21) & 0x1FFu) * 8u, 0x00080000u,
             TR_PTB | 1u | (1ull << (LT_PT_B_AMDGPU_PTE_TF & 0xFFFFu)));
    CHECK(lt_dvptr(dv(), 8u, spa(5u), 8u) == NULL);
    CHEQI(lastw(), LT_W_RTF);
    PASS();
}
TH_REG("reg", 6, "a two level process table walks, a huge page walks, and TF refuses", reg06)

/* ---- ih ---- */

static void reg07(void)
{
    uint32_t d[4] = { 0x11u, 0x22u, 0x33u, 0x44u };
    uint32_t *e = sysw(TR_IH, 0u);

    CHECK(start("gfx1100"));
    gart();
    lt_wclr();
    CHEQI(lt_rgirq(1u, 2u, 3u, 4u, 5u, d), LT_EHOLE);
    CHEQI(lastw(), LT_W_RIH);
    ihinit();
    CHEQI(lt_rgirq(0x14u, 181u, 0x4u, 8u, 0x1234u, d), LT_OK);
    CHEQX(e[0], 0x14u | (181u << 8) | (4u << 16) | (8u << 24));
    CHEQX(e[3], 0x1234u);
    CHEQX(e[4], 0x11u);
    CHEQX(e[7], 0x44u);
    CHECK(e[1] != 0u);
    CHEQX(*sysw(TR_WB, 4u), 32u);
    CHEQX(R(LT_RB_IH, LT_R_IH_IH_RB_WPTR), 32u);
    CHEQI(lt_rgint(), 1);
    CHEQI(lt_rgdb(TR_IHDB, 32u), LT_OK);
    CHEQX(R(LT_RB_IH, LT_R_IH_IH_RB_RPTR), 32u);
    for (uint32_t i = 0u; i < 127u; i++) (void)lt_rgirq(0x14u, 181u, 0u, 0u, 0u, d);
    CHEQI(lt_rgirq(0x14u, 181u, 0u, 0u, 0u, d), LT_EFULL);
    CHEQI(lt_rgfld(R(LT_RB_IH, LT_R_IH_IH_RB_WPTR), LT_RB_IH_IH_RB_WPTR_RB_OVERFLOW), 1);
    PASS();
}
TH_REG("reg", 7, "an interrupt lands in the ring in the shape the driver decodes", reg07)

/* ---- The bring-up, in the driver's order ---- */

static void reg08(void)
{
    CHECK(start("gfx1100"));
    W(LT_RB_NBIO, LT_R_NBIO_RCC_DEV0_EPF0_RCC_DOORBELL_APER_EN, 1u);
    gart();
    CHECK(flush());
    ihinit();
    CHECK(gfxinit());
    CHECK(mesinit());
    CHEQI(lt_rgq(TR_KIQDB)->kind, LT_RQ_KIQ);
    CHEQI(lt_rgq(TR_MESDB)->kind, LT_RQ_MES);
    CHEQI(lt_rgnq(), 2);
    CHEQI(lt_wn(), 0);
    PASS();
}
TH_REG("reg", 8, "gfx and mes hw_init, and the KIQ ring test passes", reg08)

static void reg09(void)
{
    CHECK(bring());
    CHEQI(lt_rgnq(), 4);
    CHECK(rtest(TR_GFX, TR_GFXDB));
    CHECK(rtest(TR_KCQ, TR_KCQDB));
    CHECK(ibtest(TR_GFX, TR_GFXDB, 0u));
    CHECK(ibtest(TR_KCQ, TR_KCQDB, 1u));
    CHEQX(*sysw(TR_WB, 24u), (uint32_t)(WP[TR_GFX] & 1023u));
    CHEQI(lt_wn(), 0);
    PASS();
}
TH_REG("reg", 9, "legacy queues map through the MES and both ring tests pass", reg09)

/* ---- The failure model ---- */

static lt_abd_t AB;
static char     ABUF[TH_BUFSZ];

static void wrdmp(FILE *f, const void *v)
{
    (void)v;
    (void)lt_abdmp(&AB, f);
}

static void reg10(void)
{
    CHECK(bring());
    lt_wclr();
    pw(TR_GFX, TR_GFXDB, (3u << 30) | (0x15u << 8) | (2u << 16));
    pw(TR_GFX, TR_GFXDB, 1u);
    pw(TR_GFX, TR_GFXDB, 1u);
    pw(TR_GFX, TR_GFXDB, 1u);
    CHEQI(commit(TR_GFX, TR_GFXDB), LT_EHOLE);
    CHEQI(lt_rgq(TR_GFXDB)->dead, 1);
    CHEQI(lt_rgq(TR_GFXDB)->why, LT_W_RPM4OP);
    CHSTR(lt_wat(lt_wn() - 1u)->what, "op_dispatch_direct");
    CHEQI(lt_rgabd(TR_GFXDB, &AB), 1);
    CHEQX(AB.code, LT_AB_REGISTER);
    CHECK(th_cap(wrdmp, NULL, ABUF, (int)sizeof ABUF) > 0);
    CHSUB(ABUF, "A109");
    CHSUB(ABUF, "END OF DUMP");
    CHEQI(lt_rgdb(TR_GFXDB, WP[TR_GFX] + 1u), LT_EHOLE);
    CHEQI(lastw(), LT_W_RQDEAD);
    CHEQX(R(LT_RB_GC, LT_R_GC_GB_ADDR_CONFIG), 0x545u);
    CHECK(rtest(TR_KCQ, TR_KCQDB));
    CHECK(lt_dvon(dv()));
    PASS();
}
TH_REG("reg", 10, "a PM4 opcode the CP does not run kills its queue, not the device", reg10)

static void reg11(void)
{
    uint8_t *f;

    CHECK(bring());
    lt_wclr();
    CHEQI(lt_rgdb(0x77u, 1u), LT_EBAD);
    CHEQI(lastw(), LT_W_RDBELL);
    f = frame(LT_ME_MES_SCH_API_SUSPEND);
    CHEQI(submit(f, LT_ME_MISC_API_STATUS, 9u), LT_EHOLE);
    CHEQI(lt_rgq(TR_MESDB)->dead, 1);
    CHEQI(lt_rgq(TR_MESDB)->why, LT_W_RMESOP);
    CHSTR(lt_wat(lt_wn() - 1u)->what, "mes_sch_api_suspend");
    CHECK(*sysw(TR_WB, 0u) != 9u);
    CHECK(rtest(TR_GFX, TR_GFXDB));
    CHEQI(lt_rgabd(TR_MESDB, &AB), 1);
    CHEQI(AB.reason, LT_W_RMESOP);
    PASS();
}
TH_REG("reg", 11, "a MES opcode the scheduler does not run kills the MES ring only", reg11)

/* ---- AQL through the MES, meeting dev/core ---- */

#define TK_N     16u
#define TK_LANE  8u

static float    TA[TK_N], TB[TK_N], TC[TK_N];
static lt_img_t TKM;

static uint32_t rdb(const char *path, void *dst, uint32_t max)
{
    FILE  *f = fopen(path, "rb");
    size_t n;

    if (f == NULL) return 0u;
    n = fread(dst, 1u, max, f);
    (void)fclose(f);
    return (uint32_t)n;
}

static int addaql(uint32_t db, uint32_t seq)
{
    uint8_t *f = frame(LT_ME_MES_SCH_API_ADD_QUEUE);
    uint32_t fl = lt_rgput(0u, LT_ME_B_ADDQ_IS_AQL_QUEUE, 1u);

    fl = lt_rgput(fl, LT_ME_B_ADDQ_IS_KFD_PROCESS, 1u);
    cmqd(TR_MQD + 4u * PG, spa(TR_AQL), db, spa(TR_KARG) + 2048u, spa(TR_KARG) + 2056u, 0u, 9u);
    lt_dvp64(f, LT_ME_ADDQ_PROCESS_ID, 0x8001u);
    lt_dvp64(f, LT_ME_ADDQ_PAGE_TABLE_BASE_ADDR, TR_ROOT | 1u);
    lt_dvp64(f, LT_ME_ADDQ_PROCESS_VA_START, 0u);
    lt_dvp64(f, LT_ME_ADDQ_PROCESS_VA_END, 0xFFFFFFFFFull);
    lt_dvp64(f, LT_ME_ADDQ_PROCESS_CONTEXT_ADDR, spa(TR_KARG) + 3072u);
    lt_dvp64(f, LT_ME_ADDQ_GANG_CONTEXT_ADDR, spa(TR_KARG) + 3584u);
    lt_dvp64(f, LT_ME_ADDQ_DOORBELL_OFFSET, db);
    lt_dvp64(f, LT_ME_ADDQ_MQD_ADDR, TR_MQD + 4u * PG);
    lt_dvp64(f, LT_ME_ADDQ_WPTR_ADDR, spa(TR_KARG) + 2056u);
    lt_dvp64(f, LT_ME_ADDQ_QUEUE_TYPE, LT_ME_MES_QUEUE_TYPE_COMPUTE);
    lt_dvp64(f, LT_ME_ADDQ_GDS_SIZE, 1024u);
    lt_dvp64(f, LT_ME_ADDQ_VM_CONTEXT_CNTL, R(LT_RB_GC, LT_R_GC_GCVM_CONTEXT1_CNTL));
    lt_dvp64(f, LT_ME_ADDQ_IS_AQL_QUEUE, fl);
    if (submit(f, LT_ME_ADDQ_API_STATUS, seq) != LT_OK) return 0;
    return *sysw(TR_WB, 0u) == seq && lt_rgq(db) != NULL;
}

static void umap(void)
{
    for (uint32_t i = 0u; i < TR_NSYS; i++) utab(spa(i), spa(i), 0);
    utab((uint64_t)(uintptr_t)TA, (uint64_t)(uintptr_t)TA & ~(PG - 1u), 0);
    utab((uint64_t)(uintptr_t)TB, (uint64_t)(uintptr_t)TB & ~(PG - 1u), 0);
    utab((uint64_t)(uintptr_t)TC, (uint64_t)(uintptr_t)TC & ~(PG - 1u), 0);
    utab((uint64_t)(uintptr_t)TA + PG, ((uint64_t)(uintptr_t)TA & ~(PG - 1u)) + PG, 0);
}

static uint8_t KOF[64u * PG];

static uint64_t rd64f(const uint8_t *p)
{
    uint64_t v = 0u;

    for (uint32_t i = 0u; i < 8u; i++) v |= (uint64_t)p[i] << (8u * i);
    return v;
}

static uint32_t rd16f(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8);
}

/* A loader places each PT_LOAD at its virtual address, and this fixture's
   offsets and addresses differ, so the descriptor's entry offset only lands
   on the code once the segments are laid out the way hardware would see them. */
static uint64_t loadko(void)
{
    const lt_sym_t *s;
    uint32_t n = rdb("tests/kernels/tri_vadd.hsaco", KOF, (uint32_t)sizeof KOF);
    uint64_t pho;
    uint32_t phn, phe;

    if (n < 64u) return 0u;
    if (lt_load(&TKM, KOF, n) != LT_OK) return 0u;

    pho = rd64f(KOF + 0x20);
    phe = rd16f(KOF + 0x36);
    phn = rd16f(KOF + 0x38);
    if (pho + (uint64_t)phn * phe > n) return 0u;
    for (uint32_t i = 0u; i < phn; i++) {
        const uint8_t *h = KOF + pho + (uint64_t)i * phe;
        uint64_t off, va, fsz;

        if (rd16f(h) != 1u) continue;
        off = rd64f(h + 8);
        va  = rd64f(h + 16);
        fsz = rd64f(h + 32);
        if (off + fsz > n || va + fsz > 64u * PG) return 0u;
        memcpy(SYS + TR_KO * PG + va, KOF + off, (size_t)fsz);
    }
    s = lt_symb(&TKM, "vector_add", ".kd");
    return (s == NULL) ? 0u : spa(TR_KO) + s->val;
}

static void reg12(void)
{
    uint64_t kd, karg = spa(TR_KARG), sig = spa(TR_KARG) + 1024u, *ka;
    uint8_t  *p = SYS + TR_AQL * PG;

    TH_NEEDHOST();
    CHECK(bring());
    umap();
    CHECK(addaql(TR_AQLDB, 5u));
    CHEQI(lt_rgq(TR_AQLDB)->kind, LT_RQ_AQL);
    CHEQI(lt_rgq(TR_AQLDB)->vmid, 8);
    CHECK(lt_dvvmc(dv(), 8u)->on);
    CHEQI(lt_dvnq(dv()), 1);
    kd = loadko();
    if (kd == 0u) SKIP("no tests/kernels/tri_vadd.hsaco");
    ka = (uint64_t *)(void *)(SYS + TR_KARG * PG);
    for (uint32_t k = 0u; k < TK_N; k++) { TA[k] = (float)k; TB[k] = (float)(3u * k); TC[k] = -1.0f; }
    ka[0] = (uint64_t)(uintptr_t)TA; ka[1] = (uint64_t)(uintptr_t)TB;
    ka[2] = (uint64_t)(uintptr_t)TC; ka[3] = TK_N; ka[4] = TK_LANE;
    lt_dvp64(SYS + TR_KARG * PG + 1024u, LT_SG_SIGNAL_VALUE, 1u);
    lt_dvp64(p, LT_AQ_DISPATCH_HEADER, LT_AQ_PT_DISPATCH);
    lt_dvp64(p, LT_AQ_DISPATCH_SETUP, 1u);
    lt_dvp64(p, LT_AQ_DISPATCH_WORKGROUP_SIZE_X, TK_LANE);
    lt_dvp64(p, LT_AQ_DISPATCH_WORKGROUP_SIZE_Y, 1u);
    lt_dvp64(p, LT_AQ_DISPATCH_WORKGROUP_SIZE_Z, 1u);
    lt_dvp64(p, LT_AQ_DISPATCH_GRID_SIZE_X, TK_N);
    lt_dvp64(p, LT_AQ_DISPATCH_GRID_SIZE_Y, 1u);
    lt_dvp64(p, LT_AQ_DISPATCH_GRID_SIZE_Z, 1u);
    lt_dvp64(p, LT_AQ_DISPATCH_KERNEL_OBJECT, kd);
    lt_dvp64(p, LT_AQ_DISPATCH_KERNARG_ADDRESS, karg);
    lt_dvp64(p, LT_AQ_DISPATCH_COMPLETION_SIGNAL, sig);
    lt_wclr();
    CHEQI(lt_rgdb(TR_AQLDB, 1u), LT_OK);
    CHEQI(lt_dvq(dv(), lt_rgq(TR_AQLDB)->coreq)->dead, 0);
    CHEQI((int64_t)lt_dvg64(SYS + TR_KARG * PG + 1024u, LT_SG_SIGNAL_VALUE), 0);
    CHEQI(lt_dvg64(SYS + TR_KARG * PG + 2048u, 0x00080000u), 1);
    CHEQI(lt_dvnkr(dv()), 1);
    CHEQI(lt_dvkat(dv(), kd)->vmid, 8);
    for (uint32_t k = 0u; k < TK_N; k++) CHECK(TC[k] == TA[k] + TB[k]);
    PASS();
}
TH_REG("reg", 12, "an AQL queue the MES added dispatches through the page tables", reg12)

static void reg13(void)
{
    uint8_t *p = SYS + TR_AQL * PG;

    CHECK(bring());
    umap();
    CHECK(addaql(TR_AQLDB, 5u));
    lt_dvp64(p, LT_AQ_DISPATCH_HEADER, LT_AQ_PT_DISPATCH);
    lt_dvp64(p, LT_AQ_DISPATCH_WORKGROUP_SIZE_X, 1u);
    lt_dvp64(p, LT_AQ_DISPATCH_WORKGROUP_SIZE_Y, 1u);
    lt_dvp64(p, LT_AQ_DISPATCH_WORKGROUP_SIZE_Z, 1u);
    lt_dvp64(p, LT_AQ_DISPATCH_GRID_SIZE_X, 1u);
    lt_dvp64(p, LT_AQ_DISPATCH_GRID_SIZE_Y, 1u);
    lt_dvp64(p, LT_AQ_DISPATCH_GRID_SIZE_Z, 1u);
    lt_dvp64(p, LT_AQ_DISPATCH_KERNEL_OBJECT, 0x7000000000ull);
    lt_wclr();
    CHEQI(lt_rgdb(TR_AQLDB, 1u), LT_EHOLE);
    CHEQI(lt_dvq(dv(), lt_rgq(TR_AQLDB)->coreq)->dead, 1);
    CHEQI(lt_dvq(dv(), lt_rgq(TR_AQLDB)->coreq)->why, LT_W_KNOKD);
    CHECK(lt_wn() >= 2u);
    CHEQI(lt_wat(0u)->code, LT_W_RWALK);
    CHECK(rtest(TR_KCQ, TR_KCQDB));
    CHECK(lt_dvon(dv()));
    PASS();
}
TH_REG("reg", 13, "a dispatch naming an unmapped kernel faults its queue and the device stays up", reg13)

/* ---- The other ASIC ---- */

static void reg14(void)
{
    CHECK(start("gfx942"));
    CHEQI(lt_rgblk(LT_RB_GC)->maj, 9);
    CHEQI(lt_rgblk(LT_RB_GC)->min, 4);
    CHEQI(lt_rgblk(LT_RB_GC)->rev, 3);
    lt_wclr();
    CHEQX(lt_rgrd(lt_rgblk(LT_RB_GC)->base[0] + 0xDA0u), 0u);
    CHEQI(lastw(), LT_W_RNOREG);
    CHEQX(lt_rgrd(lt_rgblk(LT_RB_IH)->base[0] + 0x81u), 0u);
    CHEQI(lastw(), LT_W_RNOREG);
    CHEQI(lt_rgpck()->nblk, 10);
    CHSTR(lt_rgblk(LT_RB_GC)->file, "gfx_v9_4_3.c");
    CHEQI(lt_rgdb(TR_KIQDB, 1u), LT_EBAD);
    CHECK(lt_dvon(dv()));
    PASS();
}
TH_REG("reg", 14, "gfx942 is a list of block versions none of which is modelled yet", reg14)

/* ---- Provenance ---- */

static void reg15(void)
{
    uint32_t seen = 0u;

    for (uint32_t i = 0u; i < lt_provn; i++)
        if (strcmp(lt_prov[i].isa, "reg") == 0
            && strstr(lt_prov[i].src, "7d0a66e4bb9081d75c82ec4957c50034cb0ea449") != NULL)
            seen++;
    CHEQI(seen, 14);
    CHSUB(lt_rg_gcsrc, "gc_11_0_0_offset.h");
    CHSUB(lt_me_src, "mes_v11_api_def.h");
    CHSUB(lt_p4_src, "nvd.h");
    CHSUB(lt_ds_src, "discovery.h");
    CHSTR(lt_md_src, "latimer");
    PASS();
}
TH_REG("reg", 15, "every register table names the kernel commit it was read from", reg15)
