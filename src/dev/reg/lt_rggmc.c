/*
 * lt_rggmc.c — gmc 11 through the gfxhub: where VRAM sits in the address
 * space, sixteen page table contexts, and the invalidation engines. Every
 * write here is handed straight to the device's own address spaces.
 *
 * (c) 2026 Zane Hambly.
 */

#include "reg.h"
#include <assert.h>

/* ---- Which context a register belongs to ---- */

#define CTX_CNTL(c)  ((c) - LT_R_GC_GCVM_CONTEXT0_CNTL)
#define CTX_BASE(c)  ((c) - LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_BASE_ADDR_LO32)
#define CTX_START(c) ((c) - LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_START_ADDR_LO32)
#define CTX_END(c)   ((c) - LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_END_ADDR_LO32)
#define ENG_REQ(c)   ((c) - LT_R_GC_GCVM_INVALIDATE_ENG0_REQ)
#define ENG_ACK(c)   ((c) - LT_R_GC_GCVM_INVALIDATE_ENG0_ACK)
#define ENG_SEM(c)   ((c) - LT_R_GC_GCVM_INVALIDATE_ENG0_SEM)

static int between(uint32_t c, uint32_t lo, uint32_t n)
{
    return c >= lo && c < lo + n;
}

/* ---- What the device is told about one context ---- */

static lt_res_t apply(uint32_t ctx)
{
    uint64_t pdb   = ((uint64_t)LT_RG.phi[ctx] << 32) | LT_RG.plo[ctx];
    uint64_t start = ((uint64_t)LT_RG.shi[ctx] << 32) | LT_RG.slo[ctx];
    uint64_t end   = ((uint64_t)LT_RG.ehi[ctx] << 32) | LT_RG.elo[ctx];
    uint32_t cntl  = LT_RG.ctl[ctx];

    assert(ctx < LT_RG_NCTX);
    assert(LT_RG_NCTX == LT_MAX_DVM);

    return lt_dvvmr(lt_dvix(0u), ctx, pdb, start << 12, (end << 12) | 0xFFFu,
                    lt_rgfld(cntl, LT_RB_GC_GCVM_CONTEXT0_CNTL_PAGE_TABLE_DEPTH),
                    lt_rgfld(cntl, LT_RB_GC_GCVM_CONTEXT0_CNTL_PAGE_TABLE_BLOCK_SIZE) + 9u,
                    lt_rgfld(cntl, LT_RB_GC_GCVM_CONTEXT0_CNTL_ENABLE_CONTEXT));
}

static lt_res_t apert(void)
{
    uint64_t lo = (uint64_t)LT_RG.aplo << 18;
    uint64_t hi = ((uint64_t)LT_RG.aphi << 18) | 0x3FFFFu;
    uint64_t fb = (uint64_t)lt_rgfld(LT_RG.fbbase, LT_RB_GC_GCMC_VM_FB_LOCATION_BASE_FB_BASE) << 24;

    assert(LT_RG.up != 0u);
    assert(LT_RG_NCTX == 16u);

    return lt_dvapt(lt_dvix(0u), lo, hi, fb);
}

/* ---- Writes ---- */

static lt_res_t ctxw(uint32_t code, uint32_t v)
{
    uint32_t i;

    assert(LT_RG_NCTX == 16u);
    assert(LT_RG_NENG == 18u);

    if (between(code, LT_R_GC_GCVM_CONTEXT0_CNTL, LT_RG_NCTX)) {
        i = CTX_CNTL(code); LT_RG.ctl[i] = v; return apply(i);
    }
    if (between(code, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_BASE_ADDR_LO32, 2u * LT_RG_NCTX)) {
        i = CTX_BASE(code) / 2u;
        if (CTX_BASE(code) & 1u) LT_RG.phi[i] = v; else LT_RG.plo[i] = v;
        return apply(i);
    }
    if (between(code, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_START_ADDR_LO32, 2u * LT_RG_NCTX)) {
        i = CTX_START(code) / 2u;
        if (CTX_START(code) & 1u) LT_RG.shi[i] = v; else LT_RG.slo[i] = v;
        return apply(i);
    }
    if (between(code, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_END_ADDR_LO32, 2u * LT_RG_NCTX)) {
        i = CTX_END(code) / 2u;
        if (CTX_END(code) & 1u) LT_RG.ehi[i] = v; else LT_RG.elo[i] = v;
        return apply(i);
    }
    if (between(code, LT_R_GC_GCVM_INVALIDATE_ENG0_REQ, LT_RG_NENG)) {
        LT_RG.req[ENG_REQ(code)] = v;
        return LT_OK;
    }
    if (between(code, LT_R_GC_GCVM_INVALIDATE_ENG0_ACK, LT_RG_NENG)
        || between(code, LT_R_GC_GCVM_INVALIDATE_ENG0_SEM, LT_RG_NENG)
        || between(code, LT_R_GC_GCVM_INVALIDATE_ENG0_ADDR_RANGE_LO32, 2u * LT_RG_NENG))
        return lt_rgset(lt_rgabs(LT_RB_GC, code), v);
    return LT_EBAD;
}

lt_res_t
lt_rgmcw(uint32_t code, uint32_t v)
{
    lt_res_t rc = ctxw(code, v);

    assert(LT_RG.up != 0u);
    assert(LT_RG.asic != NULL);

    if (rc != LT_EBAD) return rc;
    switch (code) {
    case LT_R_GC_GCMC_VM_FB_LOCATION_BASE: LT_RG.fbbase = v; return apert();
    case LT_R_GC_GCMC_VM_FB_LOCATION_TOP:  LT_RG.fbtop = v;  return LT_OK;
    case LT_R_GC_GCMC_VM_FB_OFFSET:        LT_RG.fboff = v;  return LT_OK;
    case LT_R_GC_GCMC_VM_SYSTEM_APERTURE_LOW_ADDR:  LT_RG.aplo = v; return apert();
    case LT_R_GC_GCMC_VM_SYSTEM_APERTURE_HIGH_ADDR: LT_RG.aphi = v; return apert();
    case LT_R_GC_GCVM_L2_PROTECTION_FAULT_STATUS:
        return LT_OK;
    case LT_R_GC_GCVM_L2_PROTECTION_FAULT_CNTL:
        LT_RG.pfcntl = v;
        if (lt_rgfld(v, LT_RB_GC_GCVM_L2_PROTECTION_FAULT_CNTL_CLEAR_PROTECTION_FAULT_STATUS_ADDR))
            LT_RG.pfstat = 0u;
        return LT_OK;
    case LT_R_GC_GCMC_VM_AGP_BASE:
    case LT_R_GC_GCMC_VM_AGP_BOT:
    case LT_R_GC_GCMC_VM_AGP_TOP:
    case LT_R_GC_GCMC_VM_SYSTEM_APERTURE_DEFAULT_ADDR_LSB:
    case LT_R_GC_GCMC_VM_SYSTEM_APERTURE_DEFAULT_ADDR_MSB:
    case LT_R_GC_GCMC_VM_MX_L1_TLB_CNTL:
    case LT_R_GC_GCVM_L2_CNTL:
    case LT_R_GC_GCVM_L2_CNTL2:
    case LT_R_GC_GCVM_L2_CNTL3:
    case LT_R_GC_GCVM_L2_CNTL4:
    case LT_R_GC_GCVM_L2_CNTL5:
    case LT_R_GC_GCVM_L2_PROTECTION_FAULT_CNTL2:
    case LT_R_GC_GCVM_L2_PROTECTION_FAULT_DEFAULT_ADDR_LO32:
    case LT_R_GC_GCVM_L2_PROTECTION_FAULT_DEFAULT_ADDR_HI32:
    case LT_R_GC_GCVM_L2_CONTEXT1_IDENTITY_APERTURE_LOW_ADDR_LO32:
    case LT_R_GC_GCVM_L2_CONTEXT1_IDENTITY_APERTURE_LOW_ADDR_HI32:
    case LT_R_GC_GCVM_L2_CONTEXT1_IDENTITY_APERTURE_HIGH_ADDR_LO32:
    case LT_R_GC_GCVM_L2_CONTEXT1_IDENTITY_APERTURE_HIGH_ADDR_HI32:
    case LT_R_GC_GCVM_L2_CONTEXT_IDENTITY_PHYSICAL_OFFSET_LO32:
    case LT_R_GC_GCVM_L2_CONTEXT_IDENTITY_PHYSICAL_OFFSET_HI32:
        return lt_rgset(lt_rgabs(LT_RB_GC, code), v);
    default:
        break;
    }
    return LT_WHY(LT_W_RNOREG, LT_EHOLE, "gmc", 0u, code, v);
}

/* ---- Reads ---- */

static lt_res_t ctxr(uint32_t code, uint32_t *v)
{
    uint32_t i;

    assert(v != NULL);
    assert(LT_RG_NCTX == 16u);

    if (between(code, LT_R_GC_GCVM_CONTEXT0_CNTL, LT_RG_NCTX)) {
        *v = LT_RG.ctl[CTX_CNTL(code)]; return LT_OK;
    }
    if (between(code, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_BASE_ADDR_LO32, 2u * LT_RG_NCTX)) {
        i = CTX_BASE(code) / 2u;
        *v = (CTX_BASE(code) & 1u) ? LT_RG.phi[i] : LT_RG.plo[i];
        return LT_OK;
    }
    if (between(code, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_START_ADDR_LO32, 2u * LT_RG_NCTX)) {
        i = CTX_START(code) / 2u;
        *v = (CTX_START(code) & 1u) ? LT_RG.shi[i] : LT_RG.slo[i];
        return LT_OK;
    }
    if (between(code, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_END_ADDR_LO32, 2u * LT_RG_NCTX)) {
        i = CTX_END(code) / 2u;
        *v = (CTX_END(code) & 1u) ? LT_RG.ehi[i] : LT_RG.elo[i];
        return LT_OK;
    }
    if (between(code, LT_R_GC_GCVM_INVALIDATE_ENG0_REQ, LT_RG_NENG)) {
        *v = LT_RG.req[ENG_REQ(code)]; return LT_OK;
    }
    if (between(code, LT_R_GC_GCVM_INVALIDATE_ENG0_ACK, LT_RG_NENG)) {
        *v = lt_rgfld(LT_RG.req[ENG_ACK(code)],
                      LT_RB_GC_GCVM_INVALIDATE_ENG0_REQ_PER_VMID_INVALIDATE_REQ);
        return LT_OK;
    }
    if (between(code, LT_R_GC_GCVM_INVALIDATE_ENG0_SEM, LT_RG_NENG)) {
        *v = lt_rgput(0u, LT_RB_GC_GCVM_INVALIDATE_ENG0_SEM_SEMAPHORE, 1u);
        return LT_OK;
    }
    if (between(code, LT_R_GC_GCVM_INVALIDATE_ENG0_ADDR_RANGE_LO32, 2u * LT_RG_NENG)) {
        (void)lt_rgget(lt_rgabs(LT_RB_GC, code), v);
        return LT_OK;
    }
    return LT_EBAD;
}

lt_res_t
lt_rgmcr(uint32_t code, uint32_t *v)
{
    lt_res_t rc;

    assert(v != NULL);
    assert(LT_RG.asic != NULL);

    *v = 0u;
    rc = ctxr(code, v);
    if (rc != LT_EBAD) return rc;
    switch (code) {
    case LT_R_GC_GCMC_VM_FB_LOCATION_BASE: *v = LT_RG.fbbase; return LT_OK;
    case LT_R_GC_GCMC_VM_FB_LOCATION_TOP:  *v = LT_RG.fbtop;  return LT_OK;
    case LT_R_GC_GCMC_VM_FB_OFFSET:        *v = LT_RG.fboff;  return LT_OK;
    case LT_R_GC_GCMC_VM_SYSTEM_APERTURE_LOW_ADDR:  *v = LT_RG.aplo; return LT_OK;
    case LT_R_GC_GCMC_VM_SYSTEM_APERTURE_HIGH_ADDR: *v = LT_RG.aphi; return LT_OK;
    case LT_R_GC_GCVM_L2_PROTECTION_FAULT_STATUS:   *v = LT_RG.pfstat; return LT_OK;
    case LT_R_GC_GCVM_L2_PROTECTION_FAULT_CNTL:     *v = LT_RG.pfcntl; return LT_OK;
    default:
        break;
    }
    (void)lt_rgget(lt_rgabs(LT_RB_GC, code), v);
    return LT_OK;
}
