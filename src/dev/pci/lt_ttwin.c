/*
 * lt_ttwin.c — the configurable windows. Which of them an offset in an
 * aperture belongs to, the array in bar 0 that says where each one points,
 * and the NoC target one window and one offset resolve to.
 *
 * (c) 2026 Zane Hambly.
 */

#include "ttp.h"
#include <string.h>
#include <assert.h>

/* ---- The classes of window this part has ---- */

static void wcls(void)
{
    lt_tcls_t *c = LT_TS.cls;

    assert(LT_TE_WH_C1_N + LT_TE_WH_C2_N + LT_TE_WH_C3_N == LT_TE_WH_TLB_NWIN);
    assert(LT_TE_WH_TLB_NWIN * LT_TE_WH_CFG_ENT == LT_TE_WH_CFG_BYTES);

    c[0].n = LT_TE_WH_C1_N;   /* per tt-isa WormholeB0/PCIExpressTile/TLBs.md */
    c[0].bytes = LT_TE_WH_C1_BYTES;
    c[0].lon = LT_TE_WH_C1_LO_N;
    c[1].n = LT_TE_WH_C2_N;   /* per tt-isa WormholeB0/PCIExpressTile/TLBs.md */
    c[1].bytes = LT_TE_WH_C2_BYTES;
    c[1].lon = LT_TE_WH_C2_LO_N;
    c[2].n = LT_TE_WH_C3_N;   /* per tt-isa WormholeB0/PCIExpressTile/TLBs.md */
    c[2].bytes = LT_TE_WH_C3_BYTES;
    c[2].lon = LT_TE_WH_C3_LO_N;
    LT_TS.span  = LT_TE_WH_TLB_SPAN;
    LT_TS.cfgat = LT_TE_WH_CFG_AT;
    LT_TS.cfgn  = LT_TE_WH_CFG_BYTES;
    LT_TS.ent   = LT_TE_WH_CFG_ENT;
    LT_TS.addrb = LT_TE_WH_ADDR_BITS;
}

static void bcls(void)
{
    lt_tcls_t *c = LT_TS.cls;

    assert(LT_TE_BH_C1_N + LT_TE_BH_C2_N + LT_TE_BH_C3_N == LT_TE_BH_TLB_NWIN);
    assert(LT_TE_BH_TLB_NWIN * LT_TE_BH_CFG_ENT
           + LT_TE_BH_STRD_N * LT_TE_BH_STRD_ENT == LT_TE_BH_CFG_BYTES);

    c[0].n = LT_TE_BH_C1_N;   /* per tt-isa BlackholeA0/PCIExpressTile/HostToDeviceTLBs.md */
    c[0].bytes = LT_TE_BH_C1_BYTES;
    c[0].lon = LT_TE_BH_C1_LO_N;
    c[1].n = LT_TE_BH_C2_N;   /* per tt-isa BlackholeA0/PCIExpressTile/HostToDeviceTLBs.md */
    c[1].bytes = LT_TE_BH_C2_BYTES;
    c[1].lon = LT_TE_BH_C2_LO_N;
    c[2].n = LT_TE_BH_C3_N;   /* per tt-isa BlackholeA0/PCIExpressTile/HostToDeviceTLBs.md */
    c[2].bytes = LT_TE_BH_C3_BYTES;
    c[2].lon = LT_TE_BH_C3_LO_N;
    c[2].bar = LT_TP_BAR_NOC;
    LT_TS.span  = LT_TE_BH_TLB_SPAN;
    LT_TS.cfgat = LT_TE_BH_CFG_AT;
    LT_TS.cfgn  = LT_TE_BH_CFG_BYTES;
    LT_TS.ent   = LT_TE_BH_CFG_ENT;
    LT_TS.strd  = LT_TE_BH_TLB_NWIN * LT_TE_BH_CFG_ENT;
    LT_TS.addrb = LT_TE_BH_ADDR_BITS;
}

lt_res_t
lt_tmkcl(void)
{
    uint64_t at = 0u;
    uint32_t k = 0u;

    assert(LT_MAX_TCLS == 3u);
    assert(LT_TS.part < LT_TT_COUNT);

    if (LT_TS.part == LT_TT_WORM) wcls();
    else if (LT_TS.part == LT_TT_BLACK) bcls();
    else return LT_WHY(LT_W_TNOPART, LT_EBAD, "class", 0u,
                       (uint32_t)LT_TS.part, 0u);
    for (uint32_t i = 0u; i < LT_MAX_TCLS; i++) {
        if (LT_TS.cls[i].bar != 0u) at = 0u;
        LT_TS.cls[i].at = at;
        LT_TS.cls[i].first = k;
        at += (uint64_t)LT_TS.cls[i].n * LT_TS.cls[i].bytes;
        k += LT_TS.cls[i].n;
    }
    LT_TS.nwin = k;
    if (LT_TS.cfgn > LT_MAX_TCFG || LT_TS.nwin > LT_MAX_TWIN)
        return LT_WHY(LT_W_TNOPART, LT_EBAD, "class", 0u, LT_TS.nwin,
                      LT_TS.cfgn);
    return LT_OK;
}

/* ---- Window geometry ---- */

static uint32_t clsof(uint32_t win)
{
    assert(LT_MAX_TCLS == 3u);
    assert(LT_TS.nwin <= LT_MAX_TWIN);

    for (uint32_t i = 0u; i < LT_MAX_TCLS; i++)
        if (win >= LT_TS.cls[i].first
            && win - LT_TS.cls[i].first < LT_TS.cls[i].n) return i;
    return LT_MAX_TCLS;
}

uint32_t
lt_tpnw(void)
{
    assert(LT_TS.nwin <= LT_MAX_TWIN);
    assert(LT_MAX_TCLS == 3u);

    return LT_TS.up != 0u ? LT_TS.nwin : 0u;
}

uint64_t
lt_twsz(uint32_t win)
{
    uint32_t c = clsof(win);

    assert(LT_MAX_TCLS == 3u);
    assert(LT_TS.nwin <= LT_MAX_TWIN);

    return c < LT_MAX_TCLS ? LT_TS.cls[c].bytes : 0u;
}

uint64_t
lt_twat(uint32_t win)
{
    uint32_t c = clsof(win);

    assert(LT_MAX_TCLS == 3u);
    assert(LT_TS.nwin <= LT_MAX_TWIN);

    if (c >= LT_MAX_TCLS) return 0u;
    return LT_TS.cls[c].at
           + (uint64_t)(win - LT_TS.cls[c].first) * LT_TS.cls[c].bytes;
}

uint32_t
lt_twlo(uint32_t win)
{
    uint32_t c = clsof(win);

    assert(LT_MAX_TCLS == 3u);
    assert(LT_TS.nwin <= LT_MAX_TWIN);

    return c < LT_MAX_TCLS ? LT_TS.cls[c].lon : 0u;
}

lt_res_t
lt_twndx(lt_tacc_t *t)
{
    assert(t != NULL);
    assert(LT_MAX_TCLS == 3u);

    if (t->apr != LT_TA_WIN || t->win != LT_MAX_TWIN) return LT_OK;
    for (uint32_t i = 0u; i < LT_MAX_TCLS; i++) {
        const lt_tcls_t *c = &LT_TS.cls[i];
        uint64_t n = (uint64_t)c->n * c->bytes;

        if (c->bar != 0u || t->off < c->at || t->off - c->at >= n) continue;
        t->win = c->first + (uint32_t)((t->off - c->at) / c->bytes);
        t->off = (t->off - c->at) % c->bytes;
        return LT_OK;
    }
    return LT_WHY(LT_W_TTLBWIN, LT_EBAD, "window", 0u, (uint32_t)t->off,
                  LT_TS.nwin);
}

/* ---- The array in bar 0 that aims them ---- */

uint32_t
lt_twcrd(uint32_t off)
{
    uint32_t v = 0u;

    assert(LT_TS.cfgn <= LT_MAX_TCFG);
    assert(LT_MAX_TCFG >= LT_TE_BH_CFG_BYTES);

    if (LT_TS.up == 0u || (off % 4u) != 0u || off + 4u > LT_TS.cfgn) {
        (void)LT_WHY(LT_W_PBARSZ, LT_EBAD, "wcfg", 0u, off, LT_TS.cfgn);
        return 0xFFFFFFFFu;
    }
    for (uint32_t i = 0u; i < 4u; i++)
        v |= (uint32_t)LT_TS.tcfg[off + i] << (8u * i);
    return v;
}

lt_res_t
lt_twcwr(uint32_t off, uint32_t v)
{
    assert(LT_TS.cfgn <= LT_MAX_TCFG);
    assert(LT_MAX_TCFG >= LT_TE_BH_CFG_BYTES);

    if (LT_TS.up == 0u || (off % 4u) != 0u || off + 4u > LT_TS.cfgn)
        return LT_WHY(LT_W_PBARSZ, LT_EBAD, "wcfg", 0u, off, LT_TS.cfgn);
    for (uint32_t i = 0u; i < 4u; i++)
        LT_TS.tcfg[off + i] = (uint8_t)(v >> (8u * i));
    return LT_OK;
}

/* ---- Where one window points ---- */

static uint64_t xfld(const uint32_t *w, uint32_t nw, uint32_t p, uint32_t n)
{
    uint32_t k = p / 32u, s = p % 32u;
    uint64_t v = 0u;

    assert(n >= 1u && n <= 43u);
    assert(n + s <= 64u);

    if (k < nw) v = (uint64_t)w[k];
    if (k + 1u < nw) v |= (uint64_t)w[k + 1u] << 32;
    v >>= s;
    return v & ((1ull << n) - 1ull);
}

static uint64_t fat(const uint32_t *w, uint32_t nw, uint32_t b, uint32_t base)
{
    assert((b >> 16) >= 1u);
    assert(nw >= 2u && nw <= 3u);

    return xfld(w, nw, (b & 0xFFFFu) + base, b >> 16);
}

static void wfill(lt_ttgt_t *t, const uint32_t *w, uint32_t nw, uint32_t lon)
{
    assert(t != NULL);
    assert(lon >= 12u && lon <= 43u);

    if (LT_TS.part == LT_TT_WORM) {
        t->xe = (uint8_t)fat(w, nw, LT_TE_B_WH_X_END, lon);
        t->ye = (uint8_t)fat(w, nw, LT_TE_B_WH_Y_END, lon);
        t->xs = (uint8_t)fat(w, nw, LT_TE_B_WH_X_START, lon);
        t->ys = (uint8_t)fat(w, nw, LT_TE_B_WH_Y_START, lon);
        t->noc = (uint8_t)fat(w, nw, LT_TE_B_WH_NOC_SEL, lon);
        t->mcast = (uint8_t)fat(w, nw, LT_TE_B_WH_MCAST, lon);
        t->order = (uint8_t)fat(w, nw, LT_TE_B_WH_ORDER, lon);
        t->svc = (uint8_t)fat(w, nw, LT_TE_B_WH_SVC, lon);
        return;
    }
    t->xe = (uint8_t)fat(w, nw, LT_TE_B_BH_X_END, lon);
    t->ye = (uint8_t)fat(w, nw, LT_TE_B_BH_Y_END, lon);
    t->xs = (uint8_t)fat(w, nw, LT_TE_B_BH_X_START, lon);
    t->ys = (uint8_t)fat(w, nw, LT_TE_B_BH_Y_START, lon);
    t->noc = (uint8_t)fat(w, nw, LT_TE_B_BH_NOC_SEL, lon);
    t->mcast = (uint8_t)fat(w, nw, LT_TE_B_BH_MCAST, lon);
    t->order = (uint8_t)fat(w, nw, LT_TE_B_BH_ORDER, lon);
    t->svc = (uint8_t)fat(w, nw, LT_TE_B_BH_SVC, lon);
}

lt_res_t
lt_twtgt(uint32_t win, uint64_t off, lt_ttgt_t *t)
{
    uint32_t w[3] = { 0u, 0u, 0u };
    uint32_t c = clsof(win), nw = LT_TS.ent / 4u, lon;
    uint64_t lo;

    assert(t != NULL);
    assert(LT_MAX_TCLS == 3u);

    if (LT_TS.up == 0u)
        return LT_WHY(LT_W_PNOINIT, LT_EBAD, "target", win, 0u, 0u);
    if (c >= LT_MAX_TCLS || off >= LT_TS.cls[c].bytes)
        return LT_WHY(LT_W_TTLBWIN, LT_EBAD, "target", win, (uint32_t)off,
                      LT_TS.nwin);
    lon = LT_TS.cls[c].lon;
    for (uint32_t i = 0u; i < nw && i < 3u; i++)
        w[i] = lt_twcrd(win * LT_TS.ent + 4u * i);
    lo = xfld(w, nw, 0u, lon);
    t->nbits = LT_TS.addrb;
    t->addr = (lo << (LT_TS.addrb - lon)) | off;
    wfill(t, w, nw, lon);
    return LT_OK;
}

/* ---- One access off the bus, and the request it becomes ---- */

lt_res_t
lt_ttxn(const lt_tacc_t *a, uint32_t len, lt_tntx_t *t)
{
    lt_ttgt_t g;
    lt_res_t  r;

    assert(a != NULL && t != NULL);
    assert(a->apr == LT_TA_WIN);

    memset(t, 0, sizeof *t);
    r = lt_twtgt(a->win, a->off, &g);
    if (r != LT_OK) return r;
    if (lt_tnup() == 0)
        return LT_WHY(LT_W_TNONOC, LT_EHOLE, "noc", a->win,
                      ((uint32_t)g.xe) | ((uint32_t)g.ye << 8)
                      | ((uint32_t)g.noc << 16), (uint32_t)g.addr);
    t->addr  = g.addr;
    t->len   = len;
    t->end.x = g.xe;
    t->end.y = g.ye;
    t->st.x  = g.xs;
    t->st.y  = g.ys;
    t->noc   = g.noc;
    t->mcast = g.mcast;
    return LT_OK;
}

static lt_res_t wacc(const lt_tacc_t *a, uint32_t len, uint32_t *v, int wr)
{
    lt_tntx_t t;
    uint8_t   b[4] = { 0u, 0u, 0u, 0u };
    lt_res_t  r;

    assert(a != NULL && v != NULL);
    assert(len >= 1u && len <= 4u);

    for (uint32_t i = 0u; i < 4u; i++) b[i] = (uint8_t)(*v >> (8u * i));
    r = lt_ttxn(a, len, &t);
    if (r != LT_OK) return r;
    t.type = (uint8_t)(wr ? LT_NC_NOC_CMD_WR : LT_NC_NOC_CMD_RD);
    if (wr) return lt_tnwr(&t, b);
    r = lt_tnrd(&t, b);
    if (r != LT_OK) return r;
    *v = 0u;
    for (uint32_t i = 0u; i < len && i < 4u; i++)
        *v |= (uint32_t)b[i] << (8u * i);
    return LT_OK;
}

/* ---- What this level can answer ---- */

uint32_t
lt_tprd(uint64_t addr, uint32_t len)
{
    lt_tacc_t a;
    uint32_t  v = 0xFFFFFFFFu;

    assert(LT_MAX_TWIN >= LT_TE_BH_TLB_NWIN);
    assert(LT_TP_CFG_BYTES == 4096u);

    if (lt_tpdec(addr, len, &a) != LT_OK) return 0xFFFFFFFFu;
    if (a.apr == LT_TA_TCFG || a.apr == LT_TA_STRD) {
        if (len == 4u) return lt_twcrd((uint32_t)a.off);
        (void)LT_WHY(LT_W_PBARSZ, LT_EBAD, "wcfg", a.bar, (uint32_t)a.off, len);
        return 0xFFFFFFFFu;
    }
    if (a.apr == LT_TA_WIN) {
        if (len > 4u) {
            (void)LT_WHY(LT_W_PBARSZ, LT_EBAD, "read", a.bar, (uint32_t)a.off,
                         len);
            return 0xFFFFFFFFu;
        }
        if (wacc(&a, len, &v, 0) != LT_OK) return 0xFFFFFFFFu;
        return v;
    }
    (void)LT_WHY(LT_W_TNOCTL, LT_EHOLE, "read", a.bar, (uint32_t)a.off,
                 (uint32_t)a.apr);
    return 0xFFFFFFFFu;
}

lt_res_t
lt_tpwr(uint64_t addr, uint32_t len, uint32_t v)
{
    lt_tacc_t a;
    lt_res_t  r;

    assert(LT_MAX_TWIN >= LT_TE_BH_TLB_NWIN);
    assert(LT_TP_CFG_BYTES == 4096u);

    r = lt_tpdec(addr, len, &a);
    if (r != LT_OK) return r;
    if (a.apr == LT_TA_TCFG || a.apr == LT_TA_STRD) {
        if (len == 4u) return lt_twcwr((uint32_t)a.off, v);
        return LT_WHY(LT_W_PBARSZ, LT_EBAD, "wcfg", a.bar, (uint32_t)a.off, len);
    }
    if (a.apr == LT_TA_WIN) {
        if (len > 4u)
            return LT_WHY(LT_W_PBARSZ, LT_EBAD, "write", a.bar,
                          (uint32_t)a.off, len);
        return wacc(&a, len, &v, 1);
    }
    return LT_WHY(LT_W_TNOCTL, LT_EHOLE, "write", a.bar, (uint32_t)a.off,
                  (uint32_t)a.apr);
}
