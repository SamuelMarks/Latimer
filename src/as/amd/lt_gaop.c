/*
 * lt_gaop.c — what a field's value is called, both ways.
 *
 * The names come from spec/gcn/opnd.spec, which gen/mkopnd.py probed off
 * llvm-mc, so the register file boundary and the m0 and null swap at
 * gfx1100 are read rather than remembered.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_gas.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define OPW LT_MAX_GTOKW

/* ---- Numbers ---- */

static int isnum(const char *s, uint32_t *v)
{
    uint64_t a = 0u;
    uint32_t p = 0u;
    int      hex = 0;

    assert(s != NULL && v != NULL);
    assert(OPW > 2u);

    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) { hex = 1; p = 2u; }
    if (s[p] == '\0') return 0;
    for (; p < OPW && s[p] != '\0'; p++) {
        char     c = s[p];
        uint32_t d;

        if (c >= '0' && c <= '9')              d = (uint32_t)(c - '0');
        else if (hex && c >= 'a' && c <= 'f')  d = (uint32_t)(c - 'a') + 10u;
        else if (hex && c >= 'A' && c <= 'F')  d = (uint32_t)(c - 'A') + 10u;
        else return 0;
        a = a * (hex ? 16u : 10u) + d;
        if (a > 0xFFFFFFFFull) return 0;
    }
    *v = (uint32_t)a;
    return 1;
}

static int sfxnum(const char *s, char pfx, uint32_t *v)
{
    assert(s != NULL && v != NULL);
    assert(pfx != '\0');

    if (s[0] != pfx) return 0;
    if (s[1] < '0' || s[1] > '9') return 0;
    return isnum(s + 1, v);
}

/* ---- The named values a target has ---- */

static const char *named(uint32_t v, lt_gtgt_t t)
{
    assert(t < LT_G_COUNT);
    assert(lt_gcn_onmn > 0u);

    for (uint32_t k = 0; k < lt_gcn_onmn; k++) {
        const lt_gonm_t *n = &lt_gcn_onm[k];

        if (n->v != v) continue;
        if ((uint32_t)t < n->lo || (uint32_t)t > n->hi) continue;
        return n->nm;
    }
    return NULL;
}

static int byname(const char *s, lt_gtgt_t t, uint32_t *v)
{
    assert(s != NULL && v != NULL);
    assert(t < LT_G_COUNT);

    for (uint32_t k = 0; k < lt_gcn_onmn; k++) {
        const lt_gonm_t *n = &lt_gcn_onm[k];

        if ((uint32_t)t < n->lo || (uint32_t)t > n->hi) continue;
        if (strcmp(n->nm, s) != 0) continue;
        *v = n->v;
        return 1;
    }
    return 0;
}

/* ---- Print ---- */

lt_res_t
lt_gaov(char *out, uint32_t n, uint32_t fid, uint32_t w, uint32_t v,
        lt_gtgt_t t)
{
    const lt_gopr_t *o = &lt_gcn_opr[t];
    const char      *nm;
    int              k;

    assert(out != NULL && n > 1u);
    assert(fid < (uint32_t)LT_GF_COUNT && t < LT_G_COUNT);

    if (!lt_gxsrc(fid)) k = snprintf(out, n, "0x%x", v);
    else if (v < o->sgpr)                       k = snprintf(out, n, "s%u", v);
    else if (v == o->lit)                       k = snprintf(out, n, "literal");
    else if (w >= 9u && v >= o->vbase
             && v - o->vbase < o->vgpr)         k = snprintf(out, n, "v%u",
                                                             v - o->vbase);
    else if ((nm = named(v, t)) != NULL)        k = snprintf(out, n, "%s", nm);
    else                                        k = snprintf(out, n, "0x%x", v);

    return (k > 0 && (uint32_t)k < n) ? LT_OK : LT_ETRUNC;
}

/* ---- Parse ---- */

lt_res_t
lt_gaop(uint32_t *v, uint32_t fid, uint32_t w, const char *s, lt_gtgt_t t)
{
    const lt_gopr_t *o = &lt_gcn_opr[t];
    uint32_t         a = 0u;

    assert(v != NULL && s != NULL);
    assert(fid < (uint32_t)LT_GF_COUNT && t < LT_G_COUNT);

    if (!lt_gxsrc(fid)) return isnum(s, v) ? LT_OK : LT_EBAD;
    if (strcmp(s, "literal") == 0) { *v = o->lit; return LT_OK; }
    if (sfxnum(s, 's', &a)) {
        if (a >= o->sgpr) return LT_EBAD;
        *v = a;
        return LT_OK;
    }
    if (w >= 9u && sfxnum(s, 'v', &a)) {
        if (a >= o->vgpr) return LT_EBAD;
        *v = o->vbase + a;
        return LT_OK;
    }
    if (byname(s, t, v)) return LT_OK;
    return isnum(s, v) ? LT_OK : LT_EBAD;
}
