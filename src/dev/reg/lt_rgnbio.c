/*
 * lt_rgnbio.c — nbio 4.3: the window into VRAM the driver reads the
 * discovery table through, the indirect register window, how much memory
 * there is, and the strap the revision comes from.
 *
 * (c) 2026 Zane Hambly.
 */

#include "reg.h"
#include <assert.h>

/* ---- Where MM_INDEX points ---- */

static uint8_t *mmwin(void)
{
    uint64_t pos = ((uint64_t)LT_RG.mmhi << 31) | (LT_RG.mmidx & 0x7FFFFFFFu);

    assert(LT_MD_VRAM_MB > 0u);
    assert(LT_RG.up != 0u);

    if (lt_rgfld(LT_RG.mmidx, LT_RB_NBIO_BIF_BX_PF0_MM_INDEX_MM_APER) == 0u)
        return NULL;
    return lt_dvpa(lt_dvix(0u), pos, 0u, 4u);
}

/* ---- Reads ---- */

lt_res_t
lt_rgnbr(uint32_t code, uint32_t *v)
{
    uint8_t *p;

    assert(v != NULL);
    assert(LT_RG.asic != NULL);

    *v = 0u;
    switch (code) {
    case LT_R_NBIO_BIF_BX_PF0_MM_INDEX:    *v = LT_RG.mmidx; return LT_OK;
    case LT_R_NBIO_BIF_BX_PF0_MM_INDEX_HI: *v = LT_RG.mmhi;  return LT_OK;
    case LT_R_NBIO_BIF_BX_PF0_MM_DATA:
        p = mmwin();
        if (p == NULL) return LT_WHY(LT_W_RNOPA, LT_EBAD, "mm_data", 0u,
                                     LT_RG.mmhi, LT_RG.mmidx);
        *v = lt_dvg32(p, 0x00040000u);
        return LT_OK;
    case LT_R_NBIO_BIF_BX_PF0_RSMU_INDEX:  *v = LT_RG.rsmu;  return LT_OK;
    case LT_R_NBIO_BIF_BX_PF0_RSMU_DATA:
        return LT_WHY(LT_W_RNOREG, LT_EBAD, "rsmu_data", 0u, LT_RG.rsmu, 0u);
    case LT_R_NBIO_RCC_DEV0_EPF0_RCC_CONFIG_MEMSIZE:
        *v = LT_MD_VRAM_MB;
        return LT_OK;
    case LT_R_NBIO_RCC_STRAP0_RCC_DEV0_EPF0_STRAP0:
        *v = lt_rgput(0u, LT_RB_NBIO_RCC_STRAP0_RCC_DEV0_EPF0_STRAP0_STRAP_ATI_REV_ID_DEV0_F0,
                      LT_MD_REV_ID);
        return LT_OK;
    case LT_R_NBIO_BIF_BX_PF0_GPU_HDP_FLUSH_REQ:
    case LT_R_NBIO_BIF_BX_PF0_GPU_HDP_FLUSH_DONE:
        *v = LT_RG.hdpreq;
        return LT_OK;
    default:
        break;
    }
    return LT_WHY(LT_W_RNOREG, LT_EHOLE, "nbio", 0u, code, 0u);
}

/* ---- Writes ---- */

lt_res_t
lt_rgnbw(uint32_t code, uint32_t v)
{
    uint8_t *p;

    assert(LT_RG.asic != NULL);
    assert(LT_RG.up != 0u);

    switch (code) {
    case LT_R_NBIO_BIF_BX_PF0_MM_INDEX:    LT_RG.mmidx = v; return LT_OK;
    case LT_R_NBIO_BIF_BX_PF0_MM_INDEX_HI: LT_RG.mmhi = v;  return LT_OK;
    case LT_R_NBIO_BIF_BX_PF0_MM_DATA:
        p = mmwin();
        if (p == NULL) return LT_WHY(LT_W_RNOPA, LT_EBAD, "mm_data", 0u,
                                     LT_RG.mmhi, LT_RG.mmidx);
        lt_dvp64(p, 0x00040000u, v);
        return LT_OK;
    case LT_R_NBIO_BIF_BX_PF0_RSMU_INDEX:  LT_RG.rsmu = v;  return LT_OK;
    case LT_R_NBIO_BIF_BX_PF0_RSMU_DATA:
        return LT_WHY(LT_W_RNOREG, LT_EBAD, "rsmu_data", 0u, LT_RG.rsmu, v);
    case LT_R_NBIO_RCC_DEV0_EPF0_RCC_CONFIG_MEMSIZE:
    case LT_R_NBIO_RCC_STRAP0_RCC_DEV0_EPF0_STRAP0:
    case LT_R_NBIO_BIF_BX_PF0_GPU_HDP_FLUSH_DONE:
        return LT_OK;
    case LT_R_NBIO_BIF_BX_PF0_GPU_HDP_FLUSH_REQ:
        LT_RG.hdpreq = v;
        return LT_OK;
    default:
        break;
    }
    return LT_WHY(LT_W_RNOREG, LT_EHOLE, "nbio", 0u, code, v);
}

/* ---- What a posted part left in the scratch registers ---- */

lt_res_t
lt_rgpst(void)
{
    uint32_t at = lt_rgabs(LT_RB_NBIO, LT_R_NBIO_BIF_BX0_BIOS_SCRATCH_0);

    assert(at == LT_MD_BIOS_SCRATCH);
    assert(LT_VB_SCRATCH_ASIC < 16u);

    if (at != LT_MD_BIOS_SCRATCH)
        return LT_WHY(LT_W_RNOREG, LT_EBAD, "bios_scratch", LT_RB_NBIO, at,
                      LT_MD_BIOS_SCRATCH);
    return lt_rgset(at + LT_VB_SCRATCH_ASIC, LT_VB_ASIC_INIT_DONE);
}

/* ---- The timestamp counter the clock reads ---- */

lt_res_t
lt_rgsmr(uint32_t code, uint32_t *v)
{
    assert(v != NULL);
    assert(LT_RG.asic != NULL);

    switch (code) {
    case LT_R_SMUIO_GOLDEN_TSC_COUNT_LOWER:
        lt_dvtick(lt_dvix(0u));
        *v = (uint32_t)lt_dvclk(lt_dvix(0u));
        return LT_OK;
    case LT_R_SMUIO_GOLDEN_TSC_COUNT_UPPER:
        *v = (uint32_t)(lt_dvclk(lt_dvix(0u)) >> 32) & 0x00FFFFFFu;
        return LT_OK;
    default:
        break;
    }
    return LT_WHY(LT_W_RNOREG, LT_EHOLE, "smuio", 0u, code, 0u);
}
