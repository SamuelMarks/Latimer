/*
 * lt_nocm.c — the address space on the far side of a request. What a tile
 * answers at an address, and which host memory is standing behind it.
 *
 * (c) 2026 Zane Hambly.
 */

#include "noc.h"
#include <assert.h>

/* ---- The high bits an address is allowed to carry ---- */

uint64_t
lt_tnmsk(void)
{
    assert(LT_TN.abits >= 1u && LT_TN.abits <= 64u);
    assert(LT_TN.up <= 1u);

    if (LT_TN.abits >= 64u) return ~0ull;
    return (1ull << LT_TN.abits) - 1ull;
}

/* ---- Where the NIU of one kind of tile sits ---- */

static uint64_t niuat(uint32_t kind, uint32_t noc)
{
    assert(kind < (uint32_t)LT_NK_COUNT);
    assert(noc <= 1u);

    /* per tt-isa WormholeB0/NoC/MemoryMap.md */
    return lt_noc_niu[LT_TN.part][kind]
           | (noc == 0u ? LT_NC_NIU0_AT : LT_NC_NIU1_AT);
}

/* ---- What an address in a tile turned out to be ---- */

uint32_t
lt_tncls(lt_tncr_t c, uint32_t noc, uint64_t a)
{
    uint32_t kind = lt_tnkin(c);
    uint64_t sz, at;

    assert(LT_NOC_NKIND == (uint32_t)LT_NK_COUNT);
    assert(LT_TN.niusp <= 0x10000ull);

    if (kind >= (uint32_t)LT_NK_COUNT || noc > 1u) return (uint32_t)LT_NA_NONE;
    if (a != (a & lt_tnmsk())) return (uint32_t)LT_NA_NONE;
    sz = lt_noc_size[LT_TN.part][kind];
    if (sz != 0ull && a < sz)
        return kind == (uint32_t)LT_NK_DRAM ? (uint32_t)LT_NA_DRAM
                                            : (uint32_t)LT_NA_L1;
    if (lt_noc_hniu[LT_TN.part][kind] != 0u) {
        at = niuat(kind, noc);
        if (a >= at && a - at < LT_TN.niusp) return (uint32_t)LT_NA_NIU;
    }
    /* per tt-isa WormholeB0/NoC/Alignment.md */
    if (LT_TN.part == (uint32_t)LT_NP_WORM && sz != 0ull && a >= LT_NC_WH_MMIO_AT)
        return (uint32_t)LT_NA_MMIO;
    return (uint32_t)LT_NA_NONE;
}

/* ---- The memory a tile answers with ---- */

lt_res_t
lt_tnbak(lt_tncr_t c, uint64_t at, uint64_t n, uint8_t *p)
{
    lt_tnbk_t *b;
    uint64_t   sz;

    assert(LT_MAX_NBAK >= 1u);
    assert(LT_TN.nbak <= LT_MAX_NBAK);

    if (LT_TN.up == 0u) return LT_WHY(LT_W_NNOUP, LT_EBAD, "back", 0u, 0u, 0u);
    if (!lt_tnok(c) || p == NULL || n == 0ull || at + n < at)
        return LT_WHY(LT_W_NNOTILE, LT_EBAD, "back",
                      ((uint32_t)c.x << 8) | c.y, (uint32_t)at, (uint32_t)n);
    sz = lt_noc_size[LT_TN.part][lt_tnkin(c)];
    if (sz == 0ull || at >= sz || n > sz - at)
        return LT_WHY(LT_W_NNOADDR, LT_EBAD, "back",
                      ((uint32_t)c.x << 8) | c.y, (uint32_t)at, (uint32_t)sz);
    if (LT_TN.nbak >= LT_MAX_NBAK)
        return LT_WHY(LT_W_NNOROOM, LT_EBAD, "back", LT_TN.nbak, LT_MAX_NBAK,
                      0u);
    b = &LT_TN.bak[LT_TN.nbak++];
    b->at = at;
    b->n = n;
    b->p = p;
    b->x = c.x;
    b->y = c.y;
    b->live = 1u;
    return LT_OK;
}

lt_res_t
lt_tnfnd(lt_tncr_t c, uint64_t a, uint64_t n, uint8_t **p)
{
    assert(p != NULL);
    assert(LT_TN.nbak <= LT_MAX_NBAK);

    *p = NULL;
    if (LT_TN.up == 0u) return LT_WHY(LT_W_NNOUP, LT_EBAD, "find", 0u, 0u, 0u);
    if (n == 0ull || a + n < a)
        return LT_WHY(LT_W_NNOADDR, LT_EBAD, "find",
                      ((uint32_t)c.x << 8) | c.y, (uint32_t)a, (uint32_t)n);
    for (uint32_t i = 0u; i < LT_TN.nbak && i < LT_MAX_NBAK; i++) {
        const lt_tnbk_t *b = &LT_TN.bak[i];

        if (b->live == 0u || b->x != c.x || b->y != c.y) continue;
        if (a < b->at || a - b->at >= b->n || n > b->n - (a - b->at)) continue;
        *p = b->p + (a - b->at);
        return LT_OK;
    }
    return LT_WHY(LT_W_NNOBAK, LT_EHOLE, "find", ((uint32_t)c.x << 8) | c.y,
                  (uint32_t)a, (uint32_t)n);
}
