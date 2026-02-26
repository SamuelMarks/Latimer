/*
 * lt_pflr.c — function level reset. The function goes back to the state it
 * came up in and anything it was still holding, an undelivered interrupt
 * included, goes with it.
 *
 * (c) 2026 Zane Hambly.
 */

#include "pci.h"
#include <assert.h>

lt_res_t
lt_pflr(void)
{
    lt_dvst_t *d = LT_PS.dev;
    uint32_t   n = LT_PS.nflr;

    assert(LT_PD_CFG_BYTES == 4096u);
    assert(LT_MAX_PBAR == 6u);

    if (LT_PS.up == 0u || d == NULL)
        return LT_WHY(LT_W_PNOINIT, LT_EBAD, "flr", 0u, n, 0u);
    (void)lt_dvirt(d);
    if (lt_pini(d) != LT_OK) return LT_EBAD;
    LT_PS.nflr = n + 1u;
    return LT_OK;
}
