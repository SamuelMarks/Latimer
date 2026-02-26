/*
 * lt_rggc.c — gc 11.0.0: the GRBM selector, the HQD window it selects, the
 * gfx ring registers, the per VMID shader memory setup, and the scheduler
 * firmware's own version and clock.
 *
 * (c) 2026 Zane Hambly.
 */

#include "reg.h"
#include <string.h>
#include <assert.h>

/* ---- Where in the block ---- */

static uint32_t rel(uint32_t code)
{
    return code & 0x0FFFFFFFu;
}

static int ingmc(uint32_t code)
{
    return (code >> 28) == 0u && rel(code) >= 0x1500u && rel(code) < 0x1800u;
}

static int inhqd(uint32_t code)
{
    return code >= LT_R_GC_CP_MQD_BASE_ADDR
        && code < LT_R_GC_CP_MQD_BASE_ADDR + LT_RG_NHQD;
}

/* ---- The HQD window GRBM_GFX_CNTL selects ---- */

static lt_rhqd_t *hqd(int make)
{
    lt_rhqd_t *h = NULL;

    assert(LT_MAX_RHQD > 0u);
    assert(LT_RG.selme < 4u);

    for (uint32_t i = 0u; i < LT_MAX_RHQD; i++) {
        lt_rhqd_t *c = &LT_RG.hqd[i];
        if (c->live != 0u && c->me == LT_RG.selme && c->pipe == LT_RG.selpipe
            && c->queue == LT_RG.selq)
            return c;
        if (c->live == 0u && h == NULL) h = c;
    }
    if (!make || h == NULL) return NULL;
    memset(h, 0, sizeof *h);
    h->me = LT_RG.selme; h->pipe = LT_RG.selpipe; h->queue = LT_RG.selq;
    h->live = 1u;
    return h;
}

static lt_res_t hqdw(uint32_t code, uint32_t v)
{
    lt_rhqd_t *h = hqd(1);
    uint32_t i = code - LT_R_GC_CP_MQD_BASE_ADDR;

    assert(i < LT_RG_NHQD);
    assert(LT_MAX_RHQD > 0u);

    if (h == NULL) return LT_WHY(LT_W_RQFULL, LT_EFULL, "hqd", 0u, LT_RG.selme,
                                 LT_RG.selpipe);
    h->v[i] = v;
    if (code == LT_R_GC_CP_HQD_ACTIVE && (v & 1u) != 0u) return lt_rgqhq(h);
    if (code == LT_R_GC_CP_HQD_DEQUEUE_REQUEST && v != 0u) {
        uint32_t dbc = h->v[LT_R_GC_CP_HQD_PQ_DOORBELL_CONTROL - LT_R_GC_CP_MQD_BASE_ADDR];
        h->v[LT_R_GC_CP_HQD_ACTIVE - LT_R_GC_CP_MQD_BASE_ADDR] = 0u;
        (void)lt_rgqdl(lt_rgfld(dbc, LT_RB_GC_CP_HQD_PQ_DOORBELL_CONTROL_DOORBELL_OFFSET));
    }
    return LT_OK;
}

/* ---- Per VMID shader state ---- */

static uint32_t *vmreg(uint32_t code)
{
    uint32_t *r = LT_RG.vmreg[LT_RG.selvmid & (LT_MAX_DVM - 1u)];

    assert(LT_RG_NVMREG == 3u);
    assert(LT_MAX_DVM == 16u);

    switch (code) {
    case LT_R_GC_SH_MEM_CONFIG:         return &r[0];
    case LT_R_GC_SH_MEM_BASES:          return &r[1];
    case LT_R_GC_SPI_GDBG_PER_VMID_CNTL: return &r[2];
    default: break;
    }
    return NULL;
}

/* ---- Writes ---- */

static lt_res_t rbw(uint32_t code, uint32_t v)
{
    assert(LT_RG.up != 0u);
    assert(code != 0u);

    switch (code) {
    case LT_R_GC_CP_RB0_BASE:         LT_RG.rb0base = v; return LT_OK;
    case LT_R_GC_CP_RB0_BASE_HI:      LT_RG.rb0hi = v;   return LT_OK;
    case LT_R_GC_CP_RB0_CNTL:         LT_RG.rb0cntl = v; return LT_OK;
    case LT_R_GC_CP_RB0_RPTR:         LT_RG.rb0rptr = v; return LT_OK;
    case LT_R_GC_CP_RB0_RPTR_ADDR:    LT_RG.rb0rlo = v;  return LT_OK;
    case LT_R_GC_CP_RB0_RPTR_ADDR_HI: LT_RG.rb0rhi = v;  return LT_OK;
    case LT_R_GC_CP_RB0_WPTR:         LT_RG.rb0wptr = v; return LT_OK;
    case LT_R_GC_CP_RB0_WPTR_HI:      LT_RG.rb0whi = v;  return LT_OK;
    case LT_R_GC_CP_RB_DOORBELL_CONTROL: LT_RG.rbdb = v; return LT_OK;
    case LT_R_GC_CP_RB_WPTR_POLL_ADDR_LO: LT_RG.pollo = v; return LT_OK;
    case LT_R_GC_CP_RB_WPTR_POLL_ADDR_HI: LT_RG.pollhi = v; return LT_OK;
    case LT_R_GC_CP_RB_DOORBELL_RANGE_LOWER:  LT_RG.rbrng[0] = v;  return LT_OK;
    case LT_R_GC_CP_RB_DOORBELL_RANGE_UPPER:  LT_RG.rbrng[1] = v;  return LT_OK;
    case LT_R_GC_CP_MEC_DOORBELL_RANGE_LOWER: LT_RG.mecrng[0] = v; return LT_OK;
    case LT_R_GC_CP_MEC_DOORBELL_RANGE_UPPER: LT_RG.mecrng[1] = v; return LT_OK;
    case LT_R_GC_CP_RB_ACTIVE:
        LT_RG.rbact = v;
        return (v & 1u) ? lt_rgqrb() : LT_OK;
    default:
        break;
    }
    return LT_WHY(LT_W_RNOREG, LT_EHOLE, "gc", 0u, code, v);
}

lt_res_t
lt_rggcw(uint32_t code, uint32_t v)
{
    uint32_t *r;

    assert(LT_RG.up != 0u);
    assert(LT_RG.asic != NULL);

    if (ingmc(code)) return lt_rgmcw(code, v);
    if (inhqd(code)) return hqdw(code, v);
    r = vmreg(code);
    if (r != NULL) { *r = v; return LT_OK; }
    switch (code) {
    case LT_R_GC_GRBM_GFX_CNTL:
        LT_RG.selpipe = lt_rgfld(v, LT_RB_GC_GRBM_GFX_CNTL_PIPEID);
        LT_RG.selme   = lt_rgfld(v, LT_RB_GC_GRBM_GFX_CNTL_MEID);
        LT_RG.selvmid = lt_rgfld(v, LT_RB_GC_GRBM_GFX_CNTL_VMID);
        LT_RG.selq    = lt_rgfld(v, LT_RB_GC_GRBM_GFX_CNTL_QUEUEID);
        return LT_OK;
    case LT_R_GC_GRBM_GFX_INDEX: LT_RG.gfxidx = v; return LT_OK;
    case LT_R_GC_CPC_INT_STATUS:
    case LT_R_GC_CP_MES_GP3_LO:
    case LT_R_GC_CP_MES_MTIME_LO:
    case LT_R_GC_CP_MES_MTIME_HI:
        return lt_rgset(lt_rgabs(LT_RB_GC, code), v);
    default:
        break;
    }
    return rbw(code, v);
}

/* ---- Reads ---- */

static lt_res_t rbr(uint32_t code, uint32_t *v)
{
    assert(v != NULL);
    assert(code != 0u);

    switch (code) {
    case LT_R_GC_CP_RB0_BASE:         *v = LT_RG.rb0base; return LT_OK;
    case LT_R_GC_CP_RB0_BASE_HI:      *v = LT_RG.rb0hi;   return LT_OK;
    case LT_R_GC_CP_RB0_CNTL:         *v = LT_RG.rb0cntl; return LT_OK;
    case LT_R_GC_CP_RB0_RPTR:         *v = LT_RG.rb0rptr; return LT_OK;
    case LT_R_GC_CP_RB0_RPTR_ADDR:    *v = LT_RG.rb0rlo;  return LT_OK;
    case LT_R_GC_CP_RB0_RPTR_ADDR_HI: *v = LT_RG.rb0rhi;  return LT_OK;
    case LT_R_GC_CP_RB0_WPTR:         *v = LT_RG.rb0wptr; return LT_OK;
    case LT_R_GC_CP_RB0_WPTR_HI:      *v = LT_RG.rb0whi;  return LT_OK;
    case LT_R_GC_CP_RB_DOORBELL_CONTROL: *v = LT_RG.rbdb; return LT_OK;
    case LT_R_GC_CP_RB_WPTR_POLL_ADDR_LO: *v = LT_RG.pollo; return LT_OK;
    case LT_R_GC_CP_RB_WPTR_POLL_ADDR_HI: *v = LT_RG.pollhi; return LT_OK;
    case LT_R_GC_CP_RB_DOORBELL_RANGE_LOWER:  *v = LT_RG.rbrng[0];  return LT_OK;
    case LT_R_GC_CP_RB_DOORBELL_RANGE_UPPER:  *v = LT_RG.rbrng[1];  return LT_OK;
    case LT_R_GC_CP_MEC_DOORBELL_RANGE_LOWER: *v = LT_RG.mecrng[0]; return LT_OK;
    case LT_R_GC_CP_MEC_DOORBELL_RANGE_UPPER: *v = LT_RG.mecrng[1]; return LT_OK;
    case LT_R_GC_CP_RB_ACTIVE:        *v = LT_RG.rbact;   return LT_OK;
    default:
        break;
    }
    return LT_WHY(LT_W_RNOREG, LT_EHOLE, "gc", 0u, code, 0u);
}

lt_res_t
lt_rggcr(uint32_t code, uint32_t *v)
{
    const uint32_t *r;
    const lt_rhqd_t *h;

    assert(v != NULL);
    assert(LT_RG.asic != NULL);

    *v = 0u;
    if (ingmc(code)) return lt_rgmcr(code, v);
    if (inhqd(code)) {
        h = hqd(0);
        if (h != NULL) *v = h->v[code - LT_R_GC_CP_MQD_BASE_ADDR];
        return LT_OK;
    }
    r = vmreg(code);
    if (r != NULL) { *v = *r; return LT_OK; }
    switch (code) {
    case LT_R_GC_GRBM_GFX_CNTL:
        *v = lt_rgput(0u, LT_RB_GC_GRBM_GFX_CNTL_PIPEID, LT_RG.selpipe);
        *v = lt_rgput(*v, LT_RB_GC_GRBM_GFX_CNTL_MEID, LT_RG.selme);
        *v = lt_rgput(*v, LT_RB_GC_GRBM_GFX_CNTL_VMID, LT_RG.selvmid);
        *v = lt_rgput(*v, LT_RB_GC_GRBM_GFX_CNTL_QUEUEID, LT_RG.selq);
        return LT_OK;
    case LT_R_GC_GRBM_GFX_INDEX: *v = LT_RG.gfxidx; return LT_OK;
    case LT_R_GC_CPC_INT_STATUS:
        (void)lt_rgget(lt_rgabs(LT_RB_GC, code), v);
        return LT_OK;
    case LT_R_GC_CP_MES_GP3_LO:
        *v = LT_MD_MES_VERSION | (LT_MD_MES_API_VERSION << 12);
        return LT_OK;
    case LT_R_GC_CP_MES_MTIME_LO:
        lt_dvtick(lt_dvix(0u));
        *v = (uint32_t)lt_dvclk(lt_dvix(0u));
        return LT_OK;
    case LT_R_GC_CP_MES_MTIME_HI:
        *v = (uint32_t)(lt_dvclk(lt_dvix(0u)) >> 32);
        return LT_OK;
    default:
        break;
    }
    return rbr(code, v);
}
