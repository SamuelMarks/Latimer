/*
 * lt_ttrst.c — reset, and the one thing this function refuses outright. The
 * stack's reset is a PCI Express link reset with configuration state saved
 * before it and written back after, which is a different contract from the
 * function level reset the first function offers.
 *
 * (c) 2026 Zane Hambly.
 */

#include "ttp.h"
#include <assert.h>

/* ---- The link goes down and comes back ---- */

lt_res_t
lt_tplnk(void)
{
    lt_tprt_t p = LT_TS.part;
    uint32_t  n = LT_TS.nlk;

    assert(LT_TP_CFG_BYTES == 4096u);
    assert(LT_MAX_TBAR == 6u);

    if (LT_TS.up == 0u)
        return LT_WHY(LT_W_PNOINIT, LT_EBAD, "link", 0u, n, 0u);
    if (lt_tpini(p) != LT_OK) return LT_EBAD;
    LT_TS.nlk = n + 1u;
    return LT_OK;
}

uint32_t
lt_tpnlk(void)
{
    assert(LT_MAX_TBAR == 6u);
    assert(LT_TP_CFG_BYTES == 4096u);

    return LT_TS.nlk;
}

/* ---- What the host has to put back afterwards ---- */

lt_res_t
lt_tpsav(uint8_t *b, uint32_t n)
{
    assert(LT_TP_CFG_BYTES == 4096u);
    assert(LT_MAX_TBAR == 6u);

    if (LT_TS.up == 0u)
        return LT_WHY(LT_W_PNOINIT, LT_EBAD, "save", 0u, n, 0u);
    if (b == NULL || n < LT_TP_CFG_BYTES)
        return LT_WHY(LT_W_TSTATE, LT_EBAD, "save", 0u, n, LT_TP_CFG_BYTES);
    for (uint32_t i = 0u; i < LT_TP_CFG_BYTES; i++)
        b[i] = LT_TS.cfg[i];
    return LT_OK;
}

lt_res_t
lt_tpres(const uint8_t *b, uint32_t n)
{
    assert(LT_TP_CFG_BYTES == 4096u);
    assert(LT_MAX_TBAR == 6u);

    if (LT_TS.up == 0u)
        return LT_WHY(LT_W_PNOINIT, LT_EBAD, "restore", 0u, n, 0u);
    if (b == NULL || n < LT_TP_CFG_BYTES)
        return LT_WHY(LT_W_TSTATE, LT_EBAD, "restore", 0u, n, LT_TP_CFG_BYTES);
    for (uint32_t i = 0u; i < LT_TP_CFG_BYTES; i += 4u) {
        uint32_t v = (uint32_t)b[i] | ((uint32_t)b[i + 1u] << 8)
                     | ((uint32_t)b[i + 2u] << 16) | ((uint32_t)b[i + 3u] << 24);

        if (lt_tpcwr(i, 4u, v) != LT_OK) return LT_EBAD;
    }
    return LT_OK;
}

/* ---- The one thing this function will not pretend to have ---- */

lt_res_t
lt_tpirq(void)
{
    assert(LT_TP_MSIX_NVEC == 0u);
    assert(LT_TP_CAP_EXP_AT > LT_TP_CAP_PM_AT);

    return LT_WHY(LT_W_TNOIRQ, LT_EHOLE, "irq", 0u, LT_TP_MSIX_NVEC,
                  LT_TP_CAP_FIRST);
}
