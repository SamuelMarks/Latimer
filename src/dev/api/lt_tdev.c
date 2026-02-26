/*
 * lt_tdev.c — the Tensix device.
 *
 * One Dst register file and three threads' worth of configuration. Nothing
 * is known until something says so, which is the whole point.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_tdev.h"
#include "lt_why.h"
#include <string.h>
#include <assert.h>

/* ---- State ---- */

static uint16_t   DST[LT_T_DROW * LT_T_DCOL];
static lt_tcfg_t  THR[LT_MAX_TTHR];
static lt_tarch_t ARCH;

void
lt_tdini(lt_tarch_t arch)
{
    assert((uint32_t)arch < (uint32_t)LT_T_COUNT);
    assert(sizeof DST == LT_T_DSIZE);

    ARCH = arch;
    for (uint32_t t = 0; t < LT_MAX_TTHR; t++) lt_tcini(&THR[t], arch);
    memset(DST, 0, sizeof DST);
}

void
lt_tdzro(void)
{
    assert(sizeof DST == LT_T_DSIZE);
    assert(LT_T_DROW > 0u);

    memset(DST, 0, sizeof DST);
}

uint16_t *
lt_tddst(void)
{
    assert(sizeof DST == LT_T_DSIZE);
    assert(LT_T_DCOL == 16u);

    return DST;
}

/* ---- Configuration ---- */

lt_res_t
lt_tdset(uint32_t thr, uint32_t f, uint32_t v)
{
    assert(f < (uint32_t)LT_TS_COUNT);
    assert(LT_MAX_TTHR == 3u);

    if (thr >= LT_MAX_TTHR) return LT_EBAD;
    if (ARCH == LT_T_UNK) return LT_W0(LT_W_BADTGT, LT_EISA);
    return lt_tcset(&THR[thr], f, v);
}

lt_res_t
lt_tdcfg(lt_tcfg_t *out, uint32_t thr)
{
    assert(out != NULL);
    assert(LT_MAX_TTHR == 3u);

    if (thr >= LT_MAX_TTHR) return LT_EBAD;
    if (ARCH == LT_T_UNK) return LT_W0(LT_W_BADTGT, LT_EISA);
    *out = THR[thr];
    return LT_OK;
}

/* ---- Launch ---- */

lt_res_t
lt_tdbnd(lt_lnch_t *l)
{
    assert(l != NULL);
    assert(sizeof DST == LT_T_DSIZE);

    if (ARCH == LT_T_UNK) return LT_W0(LT_W_BADTGT, LT_EISA);
    l->acc = (uint64_t)(uintptr_t)DST;
    return LT_OK;
}
