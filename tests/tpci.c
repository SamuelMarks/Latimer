/*
 * tpci.c — the PCIe boundary: config space, the capability list, the BARs a
 * driver sizes and places, MSI-X and function level reset.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_pci.h"
#include "lt_reg.h"
#include "lt_why.h"
#include "reg_gc11.h"
#include "reg_ih6.h"
#include "pte_ids.h"
#include "model_ids.h"
#include "mmap_ids.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ---- The memory the driver would have had ---- */

#define PG        4096u
#define TP_NSYS   64u
#define TP_WB     0u
#define TP_IH     1u
#define TP_MSI    2u
#define TP_GART   0x200000ull
#define TP_MAXMC  0x7FFFFFFFFFFFull
#define TP_GSIZE  (512ull << 20)
#define TP_GSTART ((TP_MAXMC - TP_GSIZE + 1u) & ~((1ull << 32) - 1u))
#define TP_IHDB   (LT_PT_AMDGPU_NAVI10_DOORBELL_IH << 1)

#define TP_B0     0x0000000800000000ull
#define TP_B2     0x0000000810000000ull
#define TP_B4     0x00000000F0000000ull
#define TP_B5     0x00000000F1000000ull

#define CFG_CMD   (LT_PC_CFG0_COMMAND & 0xFFFFu)
#define CFG_STA   (LT_PC_CFG0_STATUS & 0xFFFFu)
#define CFG_BAR   (LT_PC_CFG0_BASE_ADDRESS_0 & 0xFFFFu)
#define CFG_CAP   (LT_PC_CFG0_CAPABILITY_LIST & 0xFFFFu)
#define MX_FLAGS  (LT_PD_CAP_MSIX_AT + (LT_PC_MSIX_FLAGS & 0xFFFFu))
#define EX_DEVCTL (LT_PD_CAP_EXP_AT + (LT_PC_EXP_DEVCTL & 0xFFFFu))
#define RB_CTRL   (LT_PD_EXT_REBAR_AT + (LT_PC_REBAR_CTRL & 0xFFFFu))
#define RB_CAP    (LT_PD_EXT_REBAR_AT + (LT_PC_REBAR_CAP & 0xFFFFu))

static uint8_t SYS[TP_NSYS * PG] __attribute__((aligned(4096)));

static lt_dvst_t *dv(void)
{
    return lt_dvix(0u);
}

static uint64_t spa(uint32_t pg)
{
    return (uint64_t)(uintptr_t)(SYS + pg * PG);
}

static uint64_t gtt(uint32_t pg)
{
    return TP_GSTART + (uint64_t)pg * PG;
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

static int haswhy(uint16_t code)
{
    for (uint32_t i = 0u; i < lt_wn(); i++)
        if (lt_wat(i)->code == code) return 1;
    return 0;
}

/* ---- The device behind the function ---- */

static int start(void)
{
    lt_wclr();
    lt_prst();
    lt_dvrst();
    lt_rgrst();
    if (lt_rgini("gfx1100") != LT_OK) return 0;
    memset(SYS, 0, sizeof SYS);
    if (lt_dvsys(dv(), spa(0), SYS, sizeof SYS) != LT_OK) return 0;
    for (uint32_t i = 0u; i < TP_NSYS; i++)
        lt_dvp64(lt_dvram(dv()) + TP_GART + i * 8u, 0x00080000u, pte(spa(i)));
    return lt_pini(dv()) == LT_OK;
}

static void gart(void)
{
    uint64_t pt = TP_GART | (1ull << (LT_PT_B_AMDGPU_PTE_VALID & 0xFFFFu));

    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_BASE_ADDR_LO32, (uint32_t)pt);
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_BASE_ADDR_HI32,
      (uint32_t)(pt >> 32));
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_START_ADDR_LO32,
      (uint32_t)(TP_GSTART >> 12));
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_START_ADDR_HI32,
      (uint32_t)(TP_GSTART >> 44));
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_END_ADDR_LO32,
      (uint32_t)((TP_GSTART + TP_GSIZE - 1u) >> 12));
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_END_ADDR_HI32,
      (uint32_t)((TP_GSTART + TP_GSIZE - 1u) >> 44));
    W(LT_RB_GC, LT_R_GC_GCMC_VM_AGP_BASE, 0u);
    W(LT_RB_GC, LT_R_GC_GCMC_VM_AGP_BOT, 0xFFFFFFu);
    W(LT_RB_GC, LT_R_GC_GCMC_VM_AGP_TOP, 0u);
    W(LT_RB_GC, LT_R_GC_GCMC_VM_SYSTEM_APERTURE_LOW_ADDR, 0u);
    W(LT_RB_GC, LT_R_GC_GCMC_VM_SYSTEM_APERTURE_HIGH_ADDR,
      (uint32_t)((lt_dvvsz() - 1u) >> 18));
    W(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_CNTL,
      lt_rgput(0u, LT_RB_GC_GCVM_CONTEXT0_CNTL_ENABLE_CONTEXT, 1u));
}

static void ihinit(void)
{
    uint32_t c;

    W(LT_RB_IH, LT_R_IH_IH_RB_CNTL, 0u);
    W(LT_RB_IH, LT_R_IH_IH_RB_BASE, (uint32_t)(gtt(TP_IH) >> 8));
    W(LT_RB_IH, LT_R_IH_IH_RB_BASE_HI, (uint32_t)(gtt(TP_IH) >> 40) & 0xFFu);
    c = lt_rgput(0u, LT_RB_IH_IH_RB_CNTL_RB_SIZE, 10u);
    c = lt_rgput(c, LT_RB_IH_IH_RB_CNTL_WPTR_WRITEBACK_ENABLE, 1u);
    W(LT_RB_IH, LT_R_IH_IH_RB_WPTR_ADDR_LO, (uint32_t)(gtt(TP_WB) + 16u));
    W(LT_RB_IH, LT_R_IH_IH_RB_WPTR_ADDR_HI,
      (uint32_t)((gtt(TP_WB) + 16u) >> 32) & 0xFFFFu);
    W(LT_RB_IH, LT_R_IH_IH_RB_WPTR, 0u);
    W(LT_RB_IH, LT_R_IH_IH_RB_RPTR, 0u);
    W(LT_RB_IH, LT_R_IH_IH_DOORBELL_RPTR,
      lt_rgput(lt_rgput(0u, LT_RB_IH_IH_DOORBELL_RPTR_OFFSET, TP_IHDB),
               LT_RB_IH_IH_DOORBELL_RPTR_ENABLE, 1u));
    W(LT_RB_IH, LT_R_IH_IH_RB_CNTL,
      lt_rgput(c, LT_RB_IH_IH_RB_CNTL_RB_ENABLE, 1u));
}

static void iharm(uint32_t on)
{
    W(LT_RB_IH, LT_R_IH_IH_RB_CNTL,
      lt_rgput(R(LT_RB_IH, LT_R_IH_IH_RB_CNTL),
               LT_RB_IH_IH_RB_CNTL_RPTR_REARM, on));
}

/* ---- What a driver does to the header ---- */

static uint64_t bsize(uint32_t bar, int wide)
{
    uint32_t o = CFG_BAR + 4u * bar;
    uint32_t olo = lt_pcrd(o, 4u), ohi = 0u, lo, hi = 0xFFFFFFFFu;

    if (wide) ohi = lt_pcrd(o + 4u, 4u);
    (void)lt_pcwr(o, 4u, 0xFFFFFFFFu);
    if (wide) (void)lt_pcwr(o + 4u, 4u, 0xFFFFFFFFu);
    lo = lt_pcrd(o, 4u);
    if (wide) hi = lt_pcrd(o + 4u, 4u);
    (void)lt_pcwr(o, 4u, olo);
    if (wide) (void)lt_pcwr(o + 4u, 4u, ohi);
    return ~(((uint64_t)hi << 32) | (lo & 0xFFFFFFF0u)) + 1ull;
}

static void place(void)
{
    (void)lt_pcwr(CFG_BAR + 0u, 4u, (uint32_t)TP_B0);
    (void)lt_pcwr(CFG_BAR + 4u, 4u, (uint32_t)(TP_B0 >> 32));
    (void)lt_pcwr(CFG_BAR + 8u, 4u, (uint32_t)TP_B2);
    (void)lt_pcwr(CFG_BAR + 12u, 4u, (uint32_t)(TP_B2 >> 32));
    (void)lt_pcwr(CFG_BAR + 16u, 4u, (uint32_t)TP_B4);
    (void)lt_pcwr(CFG_BAR + 20u, 4u, (uint32_t)TP_B5);
}

static void enable(void)
{
    (void)lt_pcwr(CFG_CMD, 2u,
                  lt_pmsk(LT_PC_B_CMD_MEMORY) | lt_pmsk(LT_PC_B_CMD_MASTER));
}

static uint32_t findcap(uint32_t id)
{
    uint32_t p = lt_pcrd(CFG_CAP, 1u) & 0xFCu;

    for (uint32_t n = 0u; n < 48u && p >= LT_PC_STD_HEADER_SIZEOF; n++) {
        if (lt_pcrd(p, 1u) == id) return p;
        p = lt_pcrd(p + 1u, 1u) & 0xFCu;
    }
    return 0u;
}

static uint32_t findext(uint32_t id)
{
    uint32_t p = LT_PC_CFG_SPACE_SIZE;

    for (uint32_t n = 0u; n < 48u && p >= LT_PC_CFG_SPACE_SIZE; n++) {
        uint32_t h = lt_pcrd(p, 4u);

        if ((h & LT_PC_EXT_CAP_ID_MASK) == id) return p;
        p = (h >> LT_PC_EXT_CAP_NEXT_SHIFT) & LT_PC_EXT_CAP_NEXT_MASK;
    }
    return 0u;
}

static void msixon(uint64_t at, uint32_t data)
{
    (void)lt_pmxw(LT_PD_MSIX_TABLE_AT + 0u, (uint32_t)at);
    (void)lt_pmxw(LT_PD_MSIX_TABLE_AT + 4u, (uint32_t)(at >> 32));
    (void)lt_pmxw(LT_PD_MSIX_TABLE_AT + 8u, data);
    (void)lt_pmxw(LT_PD_MSIX_TABLE_AT + 12u, 0u);
    (void)lt_pcwr(MX_FLAGS, 2u, lt_pmsk(LT_PC_B_MSIX_ENABLE));
}

static lt_res_t raise(void)
{
    uint32_t d[4] = { 1u, 2u, 3u, 4u };

    return lt_rgirq(0x14u, 181u, 0u, 0u, 0u, d);
}

/* ---- Enumeration ---- */

static void pci01(void)
{
    CHECK(start());
    CHEQX(lt_pcrd(LT_PC_CFG0_VENDOR_ID & 0xFFFFu, 2u), LT_PD_VENDOR_ID);
    CHEQX(lt_pcrd(LT_PC_CFG0_DEVICE_ID & 0xFFFFu, 2u), LT_PD_DEVICE_ID);
    CHEQX(lt_pcrd(LT_PC_CFG0_CLASS_DEVICE & 0xFFFFu, 2u),
          LT_PD_CLASS_DISPLAY_OTHER);
    CHEQX(lt_pcrd(LT_PC_CFG0_REVISION_ID & 0xFFFFu, 1u), LT_MD_REV_ID);
    CHEQX(lt_pcrd(LT_PC_CFG0_HEADER_TYPE & 0xFFFFu, 1u), LT_PC_HDR_TYPE_NORMAL);
    CHEQX(lt_pcrd(LT_PC_CFG0_SUBSYSTEM_VENDOR_ID & 0xFFFFu, 2u),
          LT_PD_SUBSYS_VENDOR);
    CHEQX(lt_pcrd(LT_PC_CFG0_INTERRUPT_PIN & 0xFFFFu, 1u), 0u);
    CHEQX(lt_pcrd(LT_PC_CFG0_ROM_ADDRESS & 0xFFFFu, 4u), 0u);
    CHEQI(lt_pfld(lt_pcrd(CFG_STA, 2u), LT_PC_B_STA_CAP_LIST), 1);
    CHEQX(lt_pcrd(CFG_CAP, 1u), LT_PD_CAP_FIRST);
    PASS();
}
TH_REG("pci", 1, "the function says who it is", pci01)

static void pci02(void)
{
    CHECK(start());
    CHEQI(lt_pcwr(LT_PC_CFG0_VENDOR_ID & 0xFFFFu, 4u, 0xFFFFFFFFu), LT_OK);
    CHEQX(lt_pcrd(LT_PC_CFG0_VENDOR_ID & 0xFFFFu, 4u), LT_PD_VENDOR_ID);
    CHEQI(lt_pcwr(LT_PC_CFG0_VENDOR_ID & 0xFFFFu, 1u, 0x55u), LT_OK);
    CHEQX(lt_pcrd(LT_PC_CFG0_VENDOR_ID & 0xFFFFu, 1u), LT_PD_VENDOR_ID & 0xFFu);
    CHEQI(lt_pcwr(LT_PC_CFG0_CLASS_REVISION & 0xFFFFu, 4u, 0xFFFFFFFFu), LT_OK);
    CHEQX(lt_pcrd(LT_PC_CFG0_CLASS_DEVICE & 0xFFFFu, 2u),
          LT_PD_CLASS_DISPLAY_OTHER);
    CHEQI(lt_pcwr(LT_PC_CFG0_HEADER_TYPE & 0xFFFFu, 1u, 0x81u), LT_OK);
    CHEQX(lt_pcrd(LT_PC_CFG0_HEADER_TYPE & 0xFFFFu, 1u), LT_PC_HDR_TYPE_NORMAL);
    CHEQI(lt_pcwr(CFG_CAP, 1u, 0u), LT_OK);
    CHEQX(lt_pcrd(CFG_CAP, 1u), LT_PD_CAP_FIRST);
    CHEQI(lt_pcwr(LT_PC_CFG0_CACHE_LINE_SIZE & 0xFFFFu, 1u, 0x10u), LT_OK);
    CHEQX(lt_pcrd(LT_PC_CFG0_CACHE_LINE_SIZE & 0xFFFFu, 1u), 0x10u);
    PASS();
}
TH_REG("pci", 2, "a read-only field is read-only at every width", pci02)

static void pci03(void)
{
    CHECK(start());
    CHEQI(lt_pmen(), 0);
    CHEQI(lt_pbme(), 0);
    CHEQI(lt_pcwr(CFG_CMD, 2u, 0xFFFFu), LT_OK);
    CHEQX(lt_pcrd(CFG_CMD, 2u),
          lt_pmsk(LT_PC_B_CMD_MEMORY) | lt_pmsk(LT_PC_B_CMD_MASTER)
          | lt_pmsk(LT_PC_B_CMD_PARITY) | lt_pmsk(LT_PC_B_CMD_SERR)
          | lt_pmsk(LT_PC_B_CMD_INTX_DISABLE));
    CHEQI(lt_pfld(lt_pcrd(CFG_CMD, 2u), LT_PC_B_CMD_IO), 0);
    CHEQI(lt_pmen(), 1);
    CHEQI(lt_pbme(), 1);
    CHEQI(lt_pcwr(CFG_CMD, 2u, lt_pmsk(LT_PC_B_CMD_MEMORY)), LT_OK);
    CHEQI(lt_pmen(), 1);
    CHEQI(lt_pbme(), 0);
    PASS();
}
TH_REG("pci", 3, "memory space and bus master are the two bits that move", pci03)

/* ---- The BARs ---- */

static void pci04(void)
{
    CHECK(start());
    CHECK(bsize(LT_PD_BAR_VRAM, 1) == (uint64_t)LT_MD_VRAM_MB * 1024u * 1024u);
    CHECK(bsize(LT_PD_BAR_DBELL, 1) == LT_MM_DBELL_PAGE);
    CHECK(bsize(LT_PD_BAR_MSIX, 0) == LT_PD_MSIX_BYTES);
    CHECK(bsize(LT_PD_BAR_MMIO, 0) == LT_MD_BAR_BYTES);
    CHEQI(lt_pfld(lt_pcrd(CFG_BAR, 4u), LT_PC_B_BAR_MEM_TYPE),
          LT_PC_BAR_MEM_TYPE_64 >> 1);
    CHEQI(lt_pfld(lt_pcrd(CFG_BAR, 4u), LT_PC_B_BAR_MEM_PREFETCH), 1);
    CHEQI(lt_pfld(lt_pcrd(CFG_BAR + 20u, 4u), LT_PC_B_BAR_SPACE),
          LT_PC_BAR_SPACE_MEMORY);
    CHECK(lt_pbsz(LT_PD_BAR_VRAM + 1u) == 0u);
    CHECK(lt_pbsz(LT_PD_BAR_DBELL + 1u) == 0u);
    PASS();
}
TH_REG("pci", 4, "all ones in, the bits a size hardwires to zero out", pci04)

static void pci05(void)
{
    lt_pacc_t t;

    CHECK(start());
    place();
    lt_wclr();
    CHEQI(lt_pbdec(TP_B5, 4u, &t), LT_EBAD);
    CHEQI(lastw(), LT_W_PNODEC);
    enable();
    CHEQI(lt_pbdec(TP_B5, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_PA_MMIO);
    CHEQI(lt_pbdec(0x1000ull, 4u, &t), LT_EBAD);
    CHEQI(lastw(), LT_W_PNOBAR);
    CHEQI(lt_pbdec(TP_B5 + LT_MD_BAR_BYTES - 2u, 4u, &t), LT_EBAD);
    CHEQI(lastw(), LT_W_PBARSZ);
    CHEQI(lt_pcwr(CFG_BAR + 20u, 4u, 0u), LT_OK);
    CHEQI(lt_pbdec(TP_B5, 4u, &t), LT_EBAD);
    CHEQI(lastw(), LT_W_PNOBAR);
    PASS();
}
TH_REG("pci", 5, "nothing is claimed before memory decoding is on", pci05)

/* ---- The capability list ---- */

static void pci06(void)
{
    uint32_t pm, ex, mx;

    CHECK(start());
    pm = findcap(LT_PC_CAP_ID_PM);
    ex = findcap(LT_PC_CAP_ID_EXP);
    mx = findcap(LT_PC_CAP_ID_MSIX);
    CHEQX(pm, LT_PD_CAP_PM_AT);
    CHEQX(ex, LT_PD_CAP_EXP_AT);
    CHEQX(mx, LT_PD_CAP_MSIX_AT);
    CHEQI(findcap(LT_PC_CAP_ID_MSI), 0);
    CHEQI(lt_pfld(lt_pcrd(pm + (LT_PC_PM_PMC & 0xFFFFu), 2u),
                  LT_PC_B_PM_CAP_VER), LT_PD_PM_VERSION);
    CHEQI(lt_pfld(lt_pcrd(ex + (LT_PC_EXP_FLAGS & 0xFFFFu), 2u),
                  LT_PC_B_EXP_FLAGS_VERS), LT_PD_EXP_VERS);
    CHEQI(lt_pfld(lt_pcrd(ex + (LT_PC_EXP_FLAGS & 0xFFFFu), 2u),
                  LT_PC_B_EXP_FLAGS_TYPE), LT_PC_EXP_TYPE_ENDPOINT);
    CHEQI(lt_pfld(lt_pcrd(ex + (LT_PC_EXP_DEVCAP & 0xFFFFu), 4u),
                  LT_PC_B_EXP_DEVCAP_FLR), 1);
    CHEQI(lt_pfld(lt_pcrd(ex + (LT_PC_EXP_LNKCAP & 0xFFFFu), 4u),
                  LT_PC_B_EXP_LNKCAP_MLW), LT_PD_EXP_LNK_WIDTH);
    CHEQI(lt_pfld(lt_pcrd(mx + (LT_PC_MSIX_FLAGS & 0xFFFFu), 2u),
                  LT_PC_B_MSIX_QSIZE) + 1u, LT_PD_MSIX_NVEC);
    CHEQX(lt_pcrd(mx + (LT_PC_MSIX_NEXT & 0xFFFFu), 1u), 0u);
    PASS();
}
TH_REG("pci", 6, "the list walks to power management, express and MSI-X", pci06)

static void pci07(void)
{
    uint32_t rb, ctl, k = 0u;

    CHECK(start());
    rb = findext(LT_PC_EXT_CAP_ID_REBAR);
    CHEQX(rb, LT_PD_EXT_REBAR_AT);
    CHEQI(findext(LT_PC_EXT_CAP_ID_VNDR), 0);
    CHEQI(lt_pfld(lt_pcrd(rb, 4u), LT_PC_B_EXT_CAP_VER), 1);
    ctl = lt_pcrd(RB_CTRL, 4u);
    CHEQI(lt_pfld(ctl, LT_PC_B_REBAR_CTRL_BAR_IDX), LT_PD_BAR_VRAM);
    CHEQI(lt_pfld(ctl, LT_PC_B_REBAR_CTRL_NBAR), 1);
    while (k < 31u && (1u << k) < LT_MD_VRAM_MB) k++;
    CHEQI(lt_pfld(ctl, LT_PC_B_REBAR_CTRL_BAR_SIZE), k);
    CHEQX(lt_pfld(lt_pcrd(RB_CAP, 4u), LT_PC_B_REBAR_CAP_SIZES),
          (1u << (k + 1u)) - 1u);
    PASS();
}
TH_REG("pci", 7, "resizable BAR is the first extended capability", pci07)

/* ---- What the driver reaches through the apertures ---- */

static void pci08(void)
{
    lt_pacc_t t;
    uint32_t at;

    CHECK(start());
    at = lt_rgabs(LT_RB_GC, LT_R_GC_GB_ADDR_CONFIG);
    CHECK(bsize(LT_PD_BAR_MMIO, 0) == LT_MD_BAR_BYTES);
    place();
    enable();
    CHECK(lt_pbat(LT_PD_BAR_MMIO) == TP_B5);
    CHEQI(lt_pbdec(TP_B5 + (uint64_t)at * 4u, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_PA_MMIO);
    CHEQI(t.bar, LT_PD_BAR_MMIO);
    CHECK(t.off == (uint64_t)at * 4u);
    CHECK(lt_rgrd((uint32_t)(t.off / 4u)) != 0u);
    CHEQX(lt_rgrd((uint32_t)(t.off / 4u)), R(LT_RB_GC, LT_R_GC_GB_ADDR_CONFIG));
    PASS();
}
TH_REG("pci", 8, "a register read arrives through BAR 5", pci08)

static void pci09(void)
{
    lt_pacc_t t;

    CHECK(start());
    place();
    enable();
    gart();
    ihinit();
    CHEQI(raise(), LT_OK);
    CHEQX(R(LT_RB_IH, LT_R_IH_IH_RB_WPTR), 32u);
    CHEQI(lt_pbdec(TP_B2 + (uint64_t)TP_IHDB * 4u, 8u, &t), LT_OK);
    CHEQI(t.apr, LT_PA_DBELL);
    CHEQI(t.bar, LT_PD_BAR_DBELL);
    CHEQI(lt_rgdb((uint32_t)(t.off / 4u), 32u), LT_OK);
    CHEQX(R(LT_RB_IH, LT_R_IH_IH_RB_RPTR), 32u);
    PASS();
}
TH_REG("pci", 9, "a doorbell rung through BAR 2 reaches the ring", pci09)

/* ---- MSI-X ---- */

static void pci10(void)
{
    CHECK(start());
    place();
    enable();
    gart();
    ihinit();
    msixon(spa(TP_MSI), 0xB0BAu);
    CHEQI(lt_pirq(), 0);
    CHEQI(raise(), LT_OK);
    CHEQI(lt_pirq(), 1);
    CHEQX(*sysw(TP_MSI, 0u), 0xB0BAu);
    CHEQX(lt_pmxr(LT_PD_MSIX_PBA_AT), 0u);
    CHEQI(lt_pirq(), 0);
    PASS();
}
TH_REG("pci", 10, "an interrupt leaves as the address and data programmed", pci10)

static void pci11(void)
{
    CHECK(start());
    place();
    enable();
    gart();
    ihinit();
    msixon(spa(TP_MSI), 0xB0BAu);
    (void)lt_pmxw(LT_PD_MSIX_TABLE_AT + 12u,
                  lt_pmsk(LT_PC_B_MSIXE_CTRL_MASKBIT));
    CHEQI(raise(), LT_OK);
    CHEQI(lt_pirq(), 0);
    CHEQX(*sysw(TP_MSI, 0u), 0u);
    CHEQX(lt_pmxr(LT_PD_MSIX_PBA_AT), 1u);
    (void)lt_pmxw(LT_PD_MSIX_TABLE_AT + 12u, 0u);
    CHEQI(lt_pirq(), 1);
    CHEQX(*sysw(TP_MSI, 0u), 0xB0BAu);
    CHEQX(lt_pmxr(LT_PD_MSIX_PBA_AT), 0u);
    PASS();
}
TH_REG("pci", 11, "a masked vector pends in the bit array and nothing goes out", pci11)

static void pci12(void)
{
    CHECK(start());
    place();
    enable();
    gart();
    ihinit();
    msixon(spa(TP_MSI), 0xB0BAu);
    CHEQI(raise(), LT_OK);
    (void)lt_pcwr(CFG_CMD, 2u, lt_pmsk(LT_PC_B_CMD_MEMORY));
    lt_wclr();
    CHEQI(lt_pirq(), 0);
    CHEQI(lastw(), LT_W_PNOMSTR);
    CHEQX(*sysw(TP_MSI, 0u), 0u);
    enable();
    CHEQI(lt_pirq(), 1);
    (void)lt_pcwr(MX_FLAGS, 2u, 0u);
    CHEQI(raise(), LT_OK);
    lt_wclr();
    CHEQI(lt_pirq(), 0);
    CHEQI(lastw(), LT_W_PNOINTX);
    PASS();
}
TH_REG("pci", 12, "no DMA without bus mastering, no message without MSI-X", pci12)

static void pci13(void)
{
    lt_pacc_t t;
    uint32_t tb;

    CHECK(start());
    place();
    enable();
    tb = lt_pcrd(LT_PD_CAP_MSIX_AT + (LT_PC_MSIX_TABLE & 0xFFFFu), 4u);
    CHEQI(lt_pfld(tb, LT_PC_B_MSIX_TABLE_BIR), LT_PD_BAR_MSIX);
    CHECK(lt_pfld(tb, LT_PC_B_MSIX_TABLE_BIR) != LT_PD_BAR_MMIO);
    CHEQI(lt_pbdec(TP_B4 + LT_PD_MSIX_TABLE_AT, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_PA_MSIX);
    CHEQI(lt_pbdec(TP_B5, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_PA_MMIO);
    CHEQI(lt_pbdec(TP_B5 + LT_MD_BAR_BYTES - 4u, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_PA_MMIO);
    CHECK(t.off == LT_MD_BAR_BYTES - 4u);
    CHEQI(lt_pbdec(TP_B5 + LT_MD_BAR_BYTES, 4u, &t), LT_EBAD);
    lt_wclr();
    CHEQX(lt_pmxr(LT_PD_MSIX_BYTES), 0xFFFFFFFFu);
    CHEQI(lastw(), LT_W_PBARSZ);
    PASS();
}
TH_REG("pci", 13, "the table has its own BAR because BAR 5 is registers throughout", pci13)

/* ---- Reset ---- */

static void pci14(void)
{
    CHECK(start());
    place();
    enable();
    gart();
    ihinit();
    msixon(spa(TP_MSI), 0xB0BAu);
    CHEQI(raise(), LT_OK);
    CHEQI(lt_pnflr(), 0);
    CHEQI(lt_pcwr(EX_DEVCTL, 2u, lt_pmsk(LT_PC_B_EXP_DEVCTL_BCR_FLR)), LT_OK);
    CHEQI(lt_pnflr(), 1);
    CHEQI(lt_pmen(), 0);
    CHEQI(lt_pbme(), 0);
    CHEQX(lt_pcrd(CFG_CMD, 2u), 0u);
    CHECK(lt_pbat(LT_PD_BAR_VRAM) == 0u);
    CHECK(lt_pbat(LT_PD_BAR_MMIO) == 0u);
    CHEQX(lt_pcrd(MX_FLAGS, 2u), 0u);
    CHEQX(lt_pmxr(LT_PD_MSIX_TABLE_AT + 8u), 0u);
    CHEQI(lt_pfld(lt_pmxr(LT_PD_MSIX_TABLE_AT + 12u),
                  LT_PC_B_MSIXE_CTRL_MASKBIT), 1);
    CHEQX(lt_pmxr(LT_PD_MSIX_PBA_AT), 0u);
    CHEQX(lt_pcrd(EX_DEVCTL, 2u), 0u);
    CHEQX(lt_pcrd(LT_PC_CFG0_VENDOR_ID & 0xFFFFu, 2u), LT_PD_VENDOR_ID);
    place();
    enable();
    CHEQI(lt_pirq(), 0);
    PASS();
}
TH_REG("pci", 14, "function level reset puts it back where it came up", pci14)

/* ---- Resizable BAR ---- */

static void pci15(void)
{
    uint32_t ctl;

    CHECK(start());
    place();
    enable();
    ctl = lt_pcrd(RB_CTRL, 4u);
    lt_wclr();
    CHEQI(lt_pcwr(RB_CTRL, 4u,
                  lt_pput(ctl, LT_PC_B_REBAR_CTRL_BAR_SIZE, 20u)), LT_EBAD);
    CHEQI(lastw(), LT_W_PREBARSZ);
    CHEQX(lt_pcrd(RB_CTRL, 4u), ctl);
    CHECK(lt_pbsz(LT_PD_BAR_VRAM) == (uint64_t)LT_MD_VRAM_MB * 1024u * 1024u);
    CHEQI(lt_pcwr(RB_CTRL, 4u,
                  lt_pput(ctl, LT_PC_B_REBAR_CTRL_BAR_SIZE, 0u)), LT_OK);
    CHECK(lt_pbsz(LT_PD_BAR_VRAM) == 1024ull * 1024ull);
    CHECK(lt_pbat(LT_PD_BAR_VRAM) == 0u);
    CHECK(bsize(LT_PD_BAR_VRAM, 1) == 1024ull * 1024ull);
    PASS();
}
TH_REG("pci", 15, "a size the capability offers is taken, one it does not is refused", pci15)

static void pci16(void)
{
    lt_pacc_t t;
    uint32_t cmd, ctl;

    CHECK(start());
    place();
    enable();
    cmd = lt_pcrd(CFG_CMD, 2u);
    CHEQI(lt_pcwr(CFG_CMD, 2u, cmd & ~lt_pmsk(LT_PC_B_CMD_MEMORY)), LT_OK);
    CHEQI(lt_pmen(), 0);
    CHEQI(lt_pcwr(CFG_BAR + 8u, 4u, 0u), LT_OK);
    CHEQI(lt_pcwr(CFG_BAR + 12u, 4u, 0u), LT_OK);
    CHEQI(lt_pcwr(CFG_BAR + 0u, 4u, 0u), LT_OK);
    CHEQI(lt_pcwr(CFG_BAR + 4u, 4u, 0u), LT_OK);
    CHECK(lt_pbat(LT_PD_BAR_VRAM) == 0u);
    CHECK(lt_pbat(LT_PD_BAR_DBELL) == 0u);
    ctl = lt_pcrd(RB_CTRL, 4u);
    CHEQI(lt_pcwr(RB_CTRL, 4u,
                  lt_pput(ctl, LT_PC_B_REBAR_CTRL_BAR_SIZE, 3u)), LT_OK);
    CHECK(lt_pbsz(LT_PD_BAR_VRAM) == 8ull * 1024ull * 1024ull);
    place();
    CHEQI(lt_pcwr(CFG_CMD, 2u, cmd), LT_OK);
    CHECK(lt_pbat(LT_PD_BAR_VRAM) == TP_B0);
    CHECK(lt_pbat(LT_PD_BAR_DBELL) == TP_B2);
    CHEQI(lt_pbdec(TP_B0, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_PA_VRAM);
    CHEQI(lt_pbdec(TP_B2, 8u, &t), LT_OK);
    CHEQI(t.apr, LT_PA_DBELL);
    PASS();
}
TH_REG("pci", 16, "the resize sequence the driver performs, both BARs back", pci16)

/* ---- The rest of the header ---- */

static void pci17(void)
{
    uint32_t sta;

    CHECK(start());
    sta = lt_pcrd(CFG_STA, 2u);
    CHEQI(lt_pcwr(CFG_STA, 2u, 0xFFFFu), LT_OK);
    CHEQX(lt_pcrd(CFG_STA, 2u), sta);
    CHEQI(lt_pcwr(CFG_STA, 2u, 0u), LT_OK);
    CHEQX(lt_pcrd(CFG_STA, 2u), sta);
    CHEQI(lt_pfld(lt_pcrd(CFG_STA, 2u), LT_PC_B_STA_CAP_LIST), 1);
    PASS();
}
TH_REG("pci", 17, "status keeps what is hardwired and clears on a one", pci17)

static void pci18(void)
{
    lt_pacc_t t;

    lt_prst();
    lt_wclr();
    CHEQX(lt_pcrd(0u, 4u), 0xFFFFFFFFu);
    CHEQI(lastw(), LT_W_PNOINIT);
    CHEQI(lt_pbdec(TP_B5, 4u, &t), LT_EBAD);
    CHEQI(lastw(), LT_W_PNOINIT);
    CHECK(start());
    lt_wclr();
    CHEQX(lt_pcrd(LT_PD_CFG_BYTES, 4u), 0xFFFFFFFFu);
    CHEQI(lastw(), LT_W_PCFGOFF);
    CHEQX(lt_pcrd(1u, 2u), 0xFFFFFFFFu);
    CHEQI(lastw(), LT_W_PCFGW);
    CHEQI(lt_pcwr(0u, 3u, 0u), LT_EBAD);
    CHEQI(lastw(), LT_W_PCFGW);
    CHEQI(lt_pcwr(LT_PD_CFG_BYTES + 4u, 4u, 0u), LT_EBAD);
    CHEQI(lastw(), LT_W_PCFGOFF);
    CHEQI(lt_pini(NULL), LT_EBAD);
    PASS();
}
TH_REG("pci", 18, "a bad configuration access is refused and says which", pci18)

static void pci19(void)
{
    CHECK(start());
    place();
    enable();
    gart();
    ihinit();
    (void)lt_pcwr(CFG_CMD, 2u, lt_pmsk(LT_PC_B_CMD_MEMORY));
    lt_wclr();
    CHEQI(raise(), LT_EBAD);
    CHECK(haswhy(LT_W_PNOMSTR));
    CHEQX(R(LT_RB_IH, LT_R_IH_IH_RB_WPTR), 0u);
    enable();
    CHEQI(raise(), LT_OK);
    CHEQX(R(LT_RB_IH, LT_R_IH_IH_RB_WPTR), 32u);
    PASS();
}
TH_REG("pci", 19, "the ring entry is DMA too, and mastering gates it", pci19)

static void pci20(void)
{
    CHECK(start());
    place();
    enable();
    gart();
    ihinit();
    iharm(1u);
    msixon(spa(TP_MSI), 0xB0BAu);
    CHEQI(raise(), LT_OK);
    CHEQI(raise(), LT_OK);
    CHEQI(lt_pirq(), 2);
    CHEQI(lt_rgdb(TP_IHDB, 32u), LT_OK);
    CHEQI(lt_pirq(), 1);
    CHEQI(lt_rgdb(TP_IHDB, 64u), LT_OK);
    CHEQI(lt_pirq(), 0);
    iharm(0u);
    CHEQI(raise(), LT_OK);
    CHEQI(raise(), LT_OK);
    CHEQI(lt_pirq(), 2);
    CHEQI(lt_rgdb(TP_IHDB, 96u), LT_OK);
    CHEQI(lt_pirq(), 0);
    PASS();
}
TH_REG("pci", 20, "rptr rearm brings the interrupt back for what is left", pci20)
