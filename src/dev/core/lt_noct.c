/*
 * lt_noct.c — the transactions. What a request has to look like before the
 * NoC will carry it, and the bytes moving once it does.
 *
 * (c) 2026 Zane Hambly.
 */

#include "noc.h"
#include <string.h>
#include <assert.h>

/* ---- Where the far end of the request lands ---- */

static uint32_t cls(const lt_tntx_t *t)
{
    assert(t != NULL);
    assert(t->noc <= 1u);

    return lt_tncls(t->end, t->noc, t->addr);
}

static int isreg(uint32_t c)
{
    assert(c < (uint32_t)LT_NA_COUNT);
    assert(LT_NA_COUNT == 5);

    return c == (uint32_t)LT_NA_NIU || c == (uint32_t)LT_NA_MMIO;
}

/* ---- How much one request may carry ---- */

static lt_res_t chklen(const lt_tntx_t *t, uint32_t c)
{
    assert(t != NULL);
    assert(LT_TN.maxlen >= LT_NC_WH_MAXLEN);

    if (t->len == 0u)
        return LT_WHY(LT_W_NNOLEN, LT_EBAD, "len", t->len, c, 0u);
    if (t->inl != 0u)                /* per tt-isa WormholeB0/NoC/MemoryMap.md */
        return t->len == (uint32_t)LT_NC_MMIOLEN ? LT_OK
               : LT_WHY(LT_W_NNOLEN, LT_EBAD, "inline", t->len, c, 4u);
    if (t->be != 0u)                 /* per tt-isa WormholeB0/NoC/MemoryMap.md */
        return t->len <= LT_TN.belen ? LT_OK
               : LT_WHY(LT_W_NNOLEN, LT_EBAD, "byteen", t->len, c,
                        (uint32_t)LT_TN.belen);
    if (!isreg(c))                   /* per tt-isa WormholeB0/NoC/README.md */
        return t->len <= LT_TN.maxlen ? LT_OK
               : LT_WHY(LT_W_NNOLEN, LT_EBAD, "len", t->len, c,
                        (uint32_t)LT_TN.maxlen);
    /* per tt-isa WormholeB0/NoC/Alignment.md */
    if (t->type == (uint8_t)LT_NC_NOC_CMD_RD)
        return (uint64_t)t->len + (t->addr % LT_NC_MMIOLEN) <= LT_NC_MMIOLEN
               ? LT_OK
               : LT_WHY(LT_W_NNOLEN, LT_EBAD, "mmio", t->len, c, 4u);
    return t->len == (uint32_t)LT_NC_MMIOLEN ? LT_OK
           : LT_WHY(LT_W_NNOLEN, LT_EBAD, "mmio", t->len, c, 4u);
}

/* ---- Where it is allowed to land ---- */

static lt_res_t chkaln(const lt_tntx_t *t, uint32_t c)
{
    uint64_t a;

    assert(t != NULL);
    assert(LT_TN.part < (uint32_t)LT_NP_COUNT);

    /* per tt-isa BlackholeA0/NoC/MemoryMap.md */
    if (t->inl != 0u && !isreg(c) && LT_TN.part == (uint32_t)LT_NP_BLACK)
        return LT_WHY(LT_W_NNOTYPE, LT_EBAD, "inline", t->type, c, 0u);
    if (LT_TN.part != (uint32_t)LT_NP_WORM) return LT_OK;
    /* per tt-isa WormholeB0/NoC/Alignment.md */
    if (t->inl != 0u) a = isreg(c) ? LT_NC_ALGN_C4 : LT_NC_ALGN_DA16;
    else if (t->be != 0u) a = isreg(c) ? LT_NC_ALGN_C4 : LT_NC_ALGN_DA32;
    else if (isreg(c)) a = LT_NC_ALGN_C4;
    else return LT_OK;
    if ((t->addr % a) != 0ull)
        return LT_WHY(LT_W_NNOALGN, LT_EBAD, "align", (uint32_t)t->addr,
                      (uint32_t)a, c);
    return LT_OK;
}

/* ---- A request the NoC will carry ---- */

lt_res_t
lt_tnchk(const lt_tntx_t *t)
{
    uint32_t c;
    lt_res_t r;

    assert(t != NULL);
    assert(LT_NA_NONE == 0);

    if (LT_TN.up == 0u) return LT_WHY(LT_W_NNOUP, LT_EBAD, "txn", 0u, 0u, 0u);
    if (t->type == (uint8_t)LT_NC_NOC_CMD_RSVD)
        return LT_WHY(LT_W_NNOTYPE, LT_EBAD, "txn", t->type, 0u, 0u);
    if (t->type == (uint8_t)LT_NC_NOC_CMD_AT)
        return LT_WHY(LT_W_NNOATOM, LT_EHOLE, "txn", t->type, 0u, 0u);
    if (t->noc > 1u || !lt_tnok(t->end))
        return LT_WHY(LT_W_NNOTILE, LT_EBAD, "txn", t->noc,
                      ((uint32_t)t->end.x << 8) | t->end.y, LT_TN.w);
    if (t->mcast != 0u && t->type == (uint8_t)LT_NC_NOC_CMD_RD)
        return LT_WHY(LT_W_NNOBCST, LT_EBAD, "txn", t->type, t->mcast, 0u);
    if (t->mcast != 0u && !lt_tnok(t->st))
        return LT_WHY(LT_W_NNOTILE, LT_EBAD, "txn", t->noc,
                      ((uint32_t)t->st.x << 8) | t->st.y, LT_TN.w);
    c = cls(t);
    if (c == (uint32_t)LT_NA_NONE)
        return LT_WHY(LT_W_NNOADDR, LT_EBAD, "txn",
                      ((uint32_t)t->end.x << 8) | t->end.y, (uint32_t)t->addr,
                      lt_tnkin(t->end));
    r = chklen(t, c);
    if (r != LT_OK) return r;
    return chkaln(t, c);
}

/* ---- One tile's share of the request ---- */

static lt_res_t one(lt_tncr_t c, uint32_t noc, const lt_tntx_t *t,
                    const void *src, void *dst)
{
    uint8_t *p;
    lt_res_t r;

    assert(t != NULL);
    assert(src == NULL || dst == NULL);

    if (lt_tncls(c, noc, t->addr) == (uint32_t)LT_NA_NIU)
        return LT_WHY(LT_W_NNONIU, LT_EHOLE, "niu",
                      ((uint32_t)c.x << 8) | c.y, (uint32_t)t->addr, noc);
    r = lt_tnfnd(c, t->addr, t->len, &p);
    if (r != LT_OK) return r;
    if (dst != NULL) memcpy(dst, p, t->len);
    else memcpy(p, src, t->len);
    return LT_OK;
}

lt_res_t
lt_tnrd(const lt_tntx_t *t, void *dst)
{
    lt_res_t r;

    assert(LT_TN.up <= 1u);
    assert(LT_NA_COUNT == 5);

    if (t == NULL || dst == NULL)
        return LT_WHY(LT_W_NNOADDR, LT_EBAD, "read", 0u, 0u, 0u);
    r = lt_tnchk(t);
    if (r != LT_OK) return r;
    if (t->type != (uint8_t)LT_NC_NOC_CMD_RD)
        return LT_WHY(LT_W_NNOTYPE, LT_EBAD, "read", t->type, 0u, 0u);
    return one(t->end, t->noc, t, NULL, dst);
}

lt_res_t
lt_tnwr(const lt_tntx_t *t, const void *src)
{
    lt_tncr_t d[LT_MAX_NDST];
    uint32_t  n = 0u;
    lt_res_t  r;

    assert(LT_MAX_NDST >= LT_NOC_MAXT);
    assert(LT_TN.up <= 1u);

    if (t == NULL || src == NULL)
        return LT_WHY(LT_W_NNOADDR, LT_EBAD, "write", 0u, 0u, 0u);
    r = lt_tnchk(t);
    if (r != LT_OK) return r;
    if (t->type != (uint8_t)LT_NC_NOC_CMD_WR)
        return LT_WHY(LT_W_NNOTYPE, LT_EBAD, "write", t->type, 0u, 0u);
    if (t->mcast == 0u) return one(t->end, t->noc, t, src, NULL);
    r = lt_tnbdt(t, d, LT_MAX_NDST, &n);
    if (r != LT_OK) return r;
    for (uint32_t i = 0u; i < n && i < LT_MAX_NDST; i++) {
        r = one(d[i], t->noc, t, src, NULL);
        if (r != LT_OK) return r;
    }
    return LT_OK;
}
