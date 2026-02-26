/*
 * lt_nocr.c — routing. The path one request takes across the torus, how many
 * hops that is, and which tiles a broadcast rectangle actually reaches.
 *
 * (c) 2026 Zane Hambly.
 */

#include "noc.h"
#include <assert.h>

/* ---- Steps from a to b, in the direction the NoC flows ---- */

static uint32_t fwd(uint32_t a, uint32_t b, uint32_t n)
{
    assert(n >= 1u && n <= 64u);
    assert(a < n && b < n);

    return (b + n - a) % n;
}

uint32_t
lt_tnhop(uint32_t noc, lt_tncr_t a, lt_tncr_t b)
{
    uint32_t dx, dy;

    assert(LT_TN.w <= LT_NOC_MAXW);
    assert(LT_TN.h <= LT_NOC_MAXH);

    if (!lt_tnok(a) || !lt_tnok(b) || noc > 1u) return 0u;
    if (noc == 0u) {                 /* per tt-isa WormholeB0/NoC/RoutingPaths.md */
        dx = fwd(a.x, b.x, LT_TN.w);
        dy = fwd(a.y, b.y, LT_TN.h);
    } else {                         /* per tt-isa WormholeB0/NoC/RoutingPaths.md */
        dx = fwd(b.x, a.x, LT_TN.w);
        dy = fwd(b.y, a.y, LT_TN.h);
    }
    return dx + dy;
}

/* ---- The path itself ---- */

static void step(uint32_t noc, lt_tncr_t *c, int axis)
{
    assert(c != NULL);
    assert(noc <= 1u);

    if (axis == 0) {                 /* per tt-isa Diagrams/Src/NoC.lua */
        c->x = (uint8_t)((c->x + (noc == 0u ? 1u : LT_TN.w - 1u)) % LT_TN.w);
        return;
    }
    c->y = (uint8_t)((c->y + (noc == 0u ? 1u : LT_TN.h - 1u)) % LT_TN.h);
}

lt_res_t
lt_tnrte(uint32_t noc, lt_tncr_t a, lt_tncr_t b, lt_tncr_t *p, uint32_t max,
        uint32_t *n)
{
    lt_tncr_t c = a;
    uint32_t  k = 0u, want;

    assert(p != NULL && n != NULL);
    assert(LT_MAX_NHOP >= LT_NOC_MAXW + LT_NOC_MAXH);

    *n = 0u;
    if (LT_TN.up == 0u) return LT_WHY(LT_W_NNOUP, LT_EBAD, "route", 0u, 0u, 0u);
    if (!lt_tnok(a) || !lt_tnok(b) || noc > 1u)
        return LT_WHY(LT_W_NNOTILE, LT_EBAD, "route", noc,
                      ((uint32_t)b.x << 8) | b.y, LT_TN.w);
    want = lt_tnhop(noc, a, b);
    if (want > max || want > LT_MAX_NHOP)
        return LT_WHY(LT_W_NNOROOM, LT_EBAD, "route", want, max, LT_MAX_NHOP);
    for (uint32_t i = 0u; i < LT_MAX_NHOP && k < want; i++) {
        /* per tt-isa WormholeB0/NoC/RoutingPaths.md */
        int major = (noc == 0u) ? (c.x != b.x) : (c.y != b.y);

        step(noc, &c, major ? (int)noc : (int)(1u - noc));
        p[k++] = c;
    }
    *n = k;
    return LT_OK;
}

/* ---- One axis of a broadcast rectangle ---- */

int
lt_tnspn(uint32_t s, uint32_t e, uint32_t n, uint32_t v)
{
    assert(n <= LT_NOC_MAXW || n <= LT_NOC_MAXH);
    assert(LT_TN.up <= 1u);

    if (n == 0u || s >= n || e >= n || v >= n) return 0;
    if (s <= e) return v >= s && v <= e; /* per tt-isa WormholeB0/NoC/MemoryMap.md */
    return v <= e || v >= s;             /* per tt-isa WormholeB0/NoC/MemoryMap.md */
}

/* ---- Who receives it ---- */

lt_res_t
lt_tnbdt(const lt_tntx_t *t, lt_tncr_t *d, uint32_t max, uint32_t *n)
{
    uint32_t k = 0u;

    assert(t != NULL && d != NULL && n != NULL);
    assert(LT_MAX_NDST >= LT_NOC_MAXT);

    *n = 0u;
    if (LT_TN.up == 0u) return LT_WHY(LT_W_NNOUP, LT_EBAD, "brcst", 0u, 0u, 0u);
    if (t->mcast == 0u || t->type == (uint8_t)LT_NC_NOC_CMD_RD)
        return LT_WHY(LT_W_NNOBCST, LT_EBAD, "brcst", t->type, t->mcast, 0u);
    if (!lt_tnok(t->st) || !lt_tnok(t->end))
        return LT_WHY(LT_W_NNOTILE, LT_EBAD, "brcst",
                      ((uint32_t)t->st.x << 8) | t->st.y,
                      ((uint32_t)t->end.x << 8) | t->end.y, LT_TN.w);
    for (uint32_t y = 0u; y < LT_TN.h && y < LT_NOC_MAXH; y++)
        for (uint32_t x = 0u; x < LT_TN.w && x < LT_NOC_MAXW; x++) {
            lt_tncr_t c = { (uint8_t)x, (uint8_t)y };

            if (!lt_tnspn(t->st.x, t->end.x, LT_TN.w, x)) continue;
            if (!lt_tnspn(t->st.y, t->end.y, LT_TN.h, y)) continue;
            /* per tt-isa WormholeB0/NoC/MemoryMap.md */
            if (lt_tnkin(c) != (uint32_t)LT_NK_TENSIX) continue;
            if (k >= max || k >= LT_MAX_NDST)
                return LT_WHY(LT_W_NNOROOM, LT_EBAD, "brcst", k, max,
                              LT_MAX_NDST);
            d[k++] = c;
        }
    if (k == 0u)
        return LT_WHY(LT_W_NNOBCST, LT_EBAD, "brcst",
                      ((uint32_t)t->st.x << 8) | t->st.y,
                      ((uint32_t)t->end.x << 8) | t->end.y, 0u);
    *n = k;
    return LT_OK;
}
