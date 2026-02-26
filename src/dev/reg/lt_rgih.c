/*
 * lt_rgih.c — ih 6.0: one interrupt ring, eight dwords an entry, in the
 * shape amdgpu_ih_decode_iv_helper reads back.
 *
 * (c) 2026 Zane Hambly.
 */

#include "reg.h"
#include <assert.h>

#define IV 32u

/* ---- The ring as the registers describe it ---- */

static uint32_t rbsz(void)
{
    return 4u << lt_rgfld(LT_RG.ihcntl, LT_RB_IH_IH_RB_CNTL_RB_SIZE);
}

static uint64_t rbase(void)
{
    return (((uint64_t)lt_rgfld(LT_RG.ihhi, LT_RB_IH_IH_RB_BASE_HI_ADDR) << 32)
            | LT_RG.ihbase) << 8;
}

static int ihon(void)
{
    return lt_rgfld(LT_RG.ihcntl, LT_RB_IH_IH_RB_CNTL_RB_ENABLE) != 0u;
}

/* ---- The read pointer catching up, and what is left behind it ---- */

/* The kernel sets bit 21 and no header on this desk says what it does, so
   this reading is ours: a ring still short of wptr re-raises. The other
   reading hangs, and a model that hangs where silicon does not is worse
   than one that forgives too much. */
static void rearm(void)
{
    assert(LT_RG.up != 0u);
    assert(IV == 32u);

    if (lt_rgfld(LT_RG.ihcntl,
                 LT_RB_IH_IH_RB_CNTL_RPTR_REARM) == 0u) return;
    if (LT_RG.ihrptr == LT_RG.ihwptr) return;
    lt_dvirq(lt_dvix(0u));
}

/* ---- Registers ---- */

lt_res_t
lt_rgihw(uint32_t code, uint32_t v)
{
    assert(LT_RG.up != 0u);
    assert(LT_RG_NCTX == 16u);

    if (code - LT_R_IH_IH_VMID_0_LUT < LT_RG_NCTX) {
        LT_RG.ihlut[code - LT_R_IH_IH_VMID_0_LUT] = v;
        return LT_OK;
    }
    switch (code) {
    case LT_R_IH_IH_RB_BASE:        LT_RG.ihbase = v; return LT_OK;
    case LT_R_IH_IH_RB_BASE_HI:     LT_RG.ihhi = v;   return LT_OK;
    case LT_R_IH_IH_RB_CNTL:
        LT_RG.ihcntl = v;
        if (lt_rgfld(v, LT_RB_IH_IH_RB_CNTL_WPTR_OVERFLOW_CLEAR)) LT_RG.ihovf = 0u;
        return LT_OK;
    case LT_R_IH_IH_RB_WPTR:        LT_RG.ihwptr = v & (rbsz() - 1u); return LT_OK;
    case LT_R_IH_IH_RB_RPTR:
        LT_RG.ihrptr = v & (rbsz() - 1u);
        rearm();                                /* per linux amdgpu_ih_v6_0.c:280 */
        return LT_OK;
    case LT_R_IH_IH_RB_WPTR_ADDR_LO: LT_RG.ihwlo = v; return LT_OK;
    case LT_R_IH_IH_RB_WPTR_ADDR_HI: LT_RG.ihwhi = v; return LT_OK;
    case LT_R_IH_IH_DOORBELL_RPTR:  LT_RG.ihdb = v;   return LT_OK;
    default:
        break;
    }
    return LT_WHY(LT_W_RNOREG, LT_EHOLE, "ih", 0u, code, v);
}

lt_res_t
lt_rgihr(uint32_t code, uint32_t *v)
{
    assert(v != NULL);
    assert(LT_RG.up != 0u);

    *v = 0u;
    if (code - LT_R_IH_IH_VMID_0_LUT < LT_RG_NCTX) {
        *v = LT_RG.ihlut[code - LT_R_IH_IH_VMID_0_LUT];
        return LT_OK;
    }
    switch (code) {
    case LT_R_IH_IH_RB_BASE:        *v = LT_RG.ihbase; return LT_OK;
    case LT_R_IH_IH_RB_BASE_HI:     *v = LT_RG.ihhi;   return LT_OK;
    case LT_R_IH_IH_RB_CNTL:        *v = LT_RG.ihcntl; return LT_OK;
    case LT_R_IH_IH_RB_WPTR:
        *v = lt_rgput(LT_RG.ihwptr, LT_RB_IH_IH_RB_WPTR_RB_OVERFLOW, LT_RG.ihovf);
        return LT_OK;
    case LT_R_IH_IH_RB_RPTR:        *v = LT_RG.ihrptr; return LT_OK;
    case LT_R_IH_IH_RB_WPTR_ADDR_LO: *v = LT_RG.ihwlo; return LT_OK;
    case LT_R_IH_IH_RB_WPTR_ADDR_HI: *v = LT_RG.ihwhi; return LT_OK;
    case LT_R_IH_IH_DOORBELL_RPTR:  *v = LT_RG.ihdb;   return LT_OK;
    default:
        break;
    }
    return LT_WHY(LT_W_RNOREG, LT_EHOLE, "ih", 0u, code, 0u);
}

/* ---- The doorbell the driver returns its read pointer through ---- */

int
lt_rgish(uint32_t idx)
{
    assert(LT_RG.up != 0u);
    assert(IV == 32u);

    return lt_rgfld(LT_RG.ihdb, LT_RB_IH_IH_DOORBELL_RPTR_ENABLE) != 0u
        && lt_rgfld(LT_RG.ihdb, LT_RB_IH_IH_DOORBELL_RPTR_OFFSET) == idx;
}

lt_res_t
lt_rgidb(uint32_t idx, uint32_t v)
{
    assert(lt_rgish(idx));
    assert(IV == 32u);

    if (!ihon()) return LT_WHY(LT_W_RIH, LT_EBAD, "rptr", 0u, idx, v);
    LT_RG.ihrptr = v & (rbsz() - 1u);
    rearm();                                    /* per linux amdgpu_ih_v6_0.c:280 */
    return LT_OK;
}

/* ---- One entry ---- */

lt_res_t
lt_rgirq(uint32_t client, uint32_t src, uint32_t ring, uint32_t vmid,
         uint32_t pasid, const uint32_t *d)
{
    uint8_t *e;
    uint32_t next, wb;

    assert(d != NULL);
    assert(IV == 8u * 4u);

    if (!ihon()) return LT_WHY(LT_W_RIH, LT_EHOLE, "irq", client, src, 0u);
    next = (LT_RG.ihwptr + IV) & (rbsz() - 1u);
    if (next == LT_RG.ihrptr) {
        LT_RG.ihovf = 1u;
        return LT_WHY(LT_W_RIH, LT_EFULL, "irq", client, src, LT_RG.ihwptr);
    }
    e = lt_dvptr(lt_dvix(0u), 0u, rbase() + LT_RG.ihwptr, IV);
    if (e == NULL) return LT_WHY(LT_W_RRING, LT_EBAD, "irq", 0u,
                                 (uint32_t)(rbase() >> 32), (uint32_t)rbase());
    lt_dvtick(lt_dvix(0u));
    lt_dvp64(e, 0x00040000u, (client & 0xFFu) | ((src & 0xFFu) << 8)
                             | ((ring & 0xFFu) << 16) | ((vmid & 0xFu) << 24));
    lt_dvp64(e, 0x00040004u, (uint32_t)lt_dvclk(lt_dvix(0u)));
    lt_dvp64(e, 0x00040008u, (uint32_t)(lt_dvclk(lt_dvix(0u)) >> 32) & 0xFFFFu);
    lt_dvp64(e, 0x0004000Cu, pasid & 0xFFFFu);
    for (uint32_t i = 0u; i < 4u; i++) lt_dvp64(e, 0x00040010u + 4u * i, d[i]);
    LT_RG.ihwptr = next;
    if (lt_rgfld(LT_RG.ihcntl, LT_RB_IH_IH_RB_CNTL_WPTR_WRITEBACK_ENABLE)) {
        uint8_t *w = lt_dvptr(lt_dvix(0u), 0u,
                              ((uint64_t)LT_RG.ihwhi << 32) | LT_RG.ihwlo, 4u);
        if (w == NULL) return LT_WHY(LT_W_RFENCE, LT_EBAD, "irq", 0u,
                                     LT_RG.ihwhi, LT_RG.ihwlo);
        wb = lt_rgput(LT_RG.ihwptr, LT_RB_IH_IH_RB_WPTR_RB_OVERFLOW, LT_RG.ihovf);
        lt_dvp64(w, 0x00040000u, wb);
    }
    LT_RG.irq++;
    lt_dvirq(lt_dvix(0u));
    LT_OBS(LT_O_IRQ, client, src, ring);
    return LT_OK;
}
