/*
 * lt_noc.c — the grid. Which part's NoC is up, how wide and how tall it is,
 * what kind of tile sits at a coordinate, and the same tile's coordinate on
 * the other NoC.
 *
 * (c) 2026 Zane Hambly.
 */

#include "noc.h"
#include <string.h>
#include <assert.h>

lt_tnst_t LT_TN;

/* ---- Coming up ---- */

static void limits(uint32_t part)
{
    assert(part < (uint32_t)LT_NP_COUNT);
    assert(LT_NOC_NPART == (uint32_t)LT_NP_COUNT);

    switch ((lt_npart_t)part) {
    case LT_NP_WORM:
        LT_TN.niusp  = LT_NC_WH_NIU_SPAN;  /* per tt-isa WormholeB0/NoC/MemoryMap.md */
        LT_TN.maxlen = LT_NC_WH_MAXLEN;    /* per tt-isa WormholeB0/NoC/README.md */
        LT_TN.belen  = LT_NC_WH_BELEN;     /* per tt-isa WormholeB0/NoC/MemoryMap.md */
        break;
    case LT_NP_BLACK:
        LT_TN.niusp  = LT_NC_BH_NIU_SPAN;  /* per tt-isa BlackholeA0/NoC/MemoryMap.md */
        LT_TN.maxlen = LT_NC_BH_MAXLEN;    /* per tt-isa BlackholeA0/NoC/README.md */
        LT_TN.belen  = LT_NC_BH_BELEN;     /* per tt-isa BlackholeA0/NoC/MemoryMap.md */
        break;
    case LT_NP_COUNT:
    default:
        break;
    }
}

lt_res_t
lt_tnini(uint32_t part)
{
    const lt_ngeo_t *g;

    assert(LT_NOC_MAXT <= LT_MAX_NDST);
    assert(LT_NOC_MAXW <= 64u && LT_NOC_MAXH <= 64u);

    if (part >= (uint32_t)LT_NP_COUNT)
        return LT_WHY(LT_W_NNOPART, LT_EBAD, "noc", part,
                      (uint32_t)LT_NP_COUNT, 0u);
    lt_tnrst();
    g = &lt_noc_geo[part];
    LT_TN.part  = part;
    LT_TN.w     = g->w;
    LT_TN.h     = g->h;
    LT_TN.abits = g->abits;
    LT_TN.at    = g->at;
    limits(part);
    LT_TN.nprp = lt_dvtpf(LT_TN.prp, LT_MAX_DPRP, LT_DPV_TT, part);
    if (LT_TN.at + LT_TN.w * LT_TN.h > lt_noc_gridn)
        return LT_WHY(LT_W_NNOPART, LT_EBAD, "grid", part, LT_TN.at,
                      lt_noc_gridn);
    LT_TN.up = 1u;
    return LT_OK;
}

void
lt_tnrst(void)
{
    assert(LT_MAX_NBAK >= 1u);
    assert(sizeof LT_TN.bak == LT_MAX_NBAK * sizeof LT_TN.bak[0]);

    memset(&LT_TN, 0, sizeof LT_TN);
}

uint32_t
lt_tnnp(void)
{
    assert(LT_TN.nprp <= LT_MAX_DPRP);
    assert(LT_MAX_DPRP > 0u);
    return LT_TN.nprp;
}

const lt_dprp_t *
lt_tnpr(uint32_t i)
{
    assert(LT_TN.nprp <= LT_MAX_DPRP);
    assert(LT_MAX_DPRP > 0u);

    if (i >= LT_TN.nprp) return NULL;
    return &LT_TN.prp[i];
}

int
lt_tnup(void)
{
    assert(LT_TN.up <= 1u);
    assert(LT_TN.part < (uint32_t)LT_NP_COUNT || LT_TN.up == 0u);

    return LT_TN.up != 0u;
}

uint32_t
lt_tnpt(void)
{
    assert(LT_TN.up <= 1u);
    assert(LT_NOC_NPART == (uint32_t)LT_NP_COUNT);

    return LT_TN.up != 0u ? LT_TN.part : (uint32_t)LT_NP_COUNT;
}

const char *
lt_tnsrc(void)
{
    assert(lt_noc_src != NULL);
    assert(LT_TN.part < (uint32_t)LT_NP_COUNT);

    return LT_TN.up != 0u ? lt_noc_geo[LT_TN.part].src : lt_noc_src;
}

/* ---- The grid ---- */

uint32_t
lt_tngw(void)
{
    assert(LT_TN.w <= LT_NOC_MAXW);
    assert(LT_TN.up <= 1u);

    return LT_TN.up != 0u ? LT_TN.w : 0u;
}

uint32_t
lt_tngh(void)
{
    assert(LT_TN.h <= LT_NOC_MAXH);
    assert(LT_TN.up <= 1u);

    return LT_TN.up != 0u ? LT_TN.h : 0u;
}

int
lt_tnok(lt_tncr_t c)
{
    assert(LT_TN.w <= LT_NOC_MAXW);
    assert(LT_TN.h <= LT_NOC_MAXH);

    return LT_TN.up != 0u && c.x < LT_TN.w && c.y < LT_TN.h;
}

uint32_t
lt_tnkin(lt_tncr_t c)
{
    assert(LT_NOC_NKIND == (uint32_t)LT_NK_COUNT);
    assert(LT_TN.at <= lt_noc_gridn);

    if (!lt_tnok(c)) return (uint32_t)LT_NK_COUNT;
    return lt_noc_grid[LT_TN.at + (uint32_t)c.y * LT_TN.w + c.x];
}

uint32_t
lt_tncnt(uint32_t kind)
{
    uint32_t n = 0u;

    assert(LT_NOC_MAXT <= 4096u);
    assert(LT_TN.w * LT_TN.h <= LT_NOC_MAXT);

    if (LT_TN.up == 0u || kind >= (uint32_t)LT_NK_COUNT) return 0u;
    for (uint32_t i = 0u; i < LT_TN.w * LT_TN.h && i < LT_NOC_MAXT; i++)
        if (lt_noc_grid[LT_TN.at + i] == kind) n++;
    return n;
}

lt_tncr_t
lt_tnflp(lt_tncr_t c)
{
    lt_tncr_t o = { 0u, 0u };

    assert(LT_TN.w <= LT_NOC_MAXW);
    assert(LT_TN.h <= LT_NOC_MAXH);

    if (!lt_tnok(c)) return o;
    o.x = (uint8_t)(LT_TN.w - 1u - c.x); /* per tt-isa WormholeB0/NoC/Coordinates.md */
    o.y = (uint8_t)(LT_TN.h - 1u - c.y); /* per tt-isa WormholeB0/NoC/Coordinates.md */
    return o;
}

/* ---- One field of a request register ---- */

uint64_t
lt_tnfld(uint64_t w, uint32_t b)
{
    uint32_t lo = b & 0xFFFFu, n = b >> 16;

    assert(n >= 1u && n <= 64u);
    assert(lo < 64u);

    if (lo >= 64u) return 0u;
    if (n >= 64u) return w >> lo;
    return (w >> lo) & ((1ull << n) - 1ull);
}
