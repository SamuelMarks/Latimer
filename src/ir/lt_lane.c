/*
 * lt_lane.c — what a lane can see of the others.
 *
 * A host that runs one lane at a time reaches a cross-lane operation with
 * nobody else's answer to hand. The barrier that precedes it is what makes
 * every lane's operand sit in its own slab slot, and this reads them.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_lane.h"
#include <string.h>
#include <assert.h>

/* ---- One lane's slot ---- */

static uint64_t slotof(const lt_lnch_t *l, uint64_t k, uint64_t off)
{
    uint64_t w = (l->xwid != 0u) ? l->xwid : 1u;
    uint64_t v = 0;

    assert(l->slab != 0u);
    assert((w & (w - 1u)) == 0u);

    memcpy(&v, (const void *)(uintptr_t)(l->slab + (k & ~(w - 1u)) * l->xstr
                                         + (k & (w - 1u)) * l->xlst + off),
           sizeof v);
    return v;
}

static int gath(const lt_lnch_t *l, uint64_t k)
{
    int64_t r;

    assert(l != NULL);
    assert(l->xbar != 0u || l->xres == 0u);

    if (l->xres == 0u) return 1;
    r = (int64_t)slotof(l, k, l->xres);
    if (r == (int64_t)l->xbar) return 1;
    return r == (int64_t)l->xbar + 1 && slotof(l, k, l->xrnd) == l->xnow;
}

static int onat(const lt_lnch_t *l, uint64_t k)
{
    assert(l != NULL);

    if (!gath(l, k)) return 0;
    if (l->xexe == LT_X_ALL) return 1;
    return slotof(l, k, l->xexe) != 0u;
}

/* ---- Reduction ---- */

static uint64_t ident(uint32_t op, uint32_t ty)
{
    uint32_t w = lt_itbits(ty);
    uint64_t m = (w >= 64u) ? ~0ull : ((1ull << w) - 1ull);

    assert(w != 0u && w <= 64u);

    switch (op) {
    case LT_IR_REDAND: return m;
    case LT_IR_REDMIN: return (lt_itcls(ty) == LT_TC_SINT) ? (m >> 1) : m;
    case LT_IR_REDMAX: return (lt_itcls(ty) == LT_TC_SINT) ? (m >> 1) + 1ull
                                                           : 0ull;
    default:           return 0ull;
    }
}

static int64_t sext(uint64_t v, uint32_t w)
{
    uint64_t s = 1ull << (w - 1u);

    assert(w != 0u && w <= 64u);

    return (int64_t)((v ^ s) - s);
}

static uint64_t fold(uint32_t op, uint32_t ty, uint64_t a, uint64_t b)
{
    uint32_t w = lt_itbits(ty);
    int      s = (lt_itcls(ty) == LT_TC_SINT);

    assert(w != 0u && w <= 64u);

    switch (op) {
    case LT_IR_REDAND: return a & b;
    case LT_IR_REDOR:  return a | b;
    case LT_IR_REDXOR: return a ^ b;
    case LT_IR_REDADD: return a + b;
    case LT_IR_REDMIN:
        if (s) return (sext(b, w) < sext(a, w)) ? b : a;
        return (b < a) ? b : a;
    case LT_IR_REDMAX:
        if (s) return (sext(b, w) > sext(a, w)) ? b : a;
        return (b > a) ? b : a;
    default:
        return a;
    }
}

static uint64_t reduce(const lt_lnch_t *l, uint64_t b, uint64_t n)
{
    uint32_t op = (uint32_t)l->xop;
    uint32_t ty = (uint32_t)l->xty;
    uint32_t w  = lt_itbits(ty);
    uint64_t m, r;

    assert(l != NULL);
    assert(n <= 64u);

    if (w == 0u || w > 64u) return 0u;
    m = (w >= 64u) ? ~0ull : ((1ull << w) - 1ull);

    r = ident(op, ty) & m;
    for (uint64_t k = 0; k < n; k++)
        if (onat(l, b + k))
            r = fold(op, ty, r, slotof(l, b + k, l->xsrc) & m) & m;
    return r;
}

/* ---- A declared permutation ---- */

static int64_t lpidx(const lt_lprm_t *x, uint64_t r, uint32_t p)
{
    int64_t q;

    assert(x != NULL);
    assert(x->g != 0u && r < x->g);

    if (x->w != 0u) return (int64_t)((p >> (x->w * (uint32_t)r))
                                     & ((1u << x->w) - 1u));
    q = (int64_t)x->s * (int64_t)r + (int64_t)x->k
      + (int64_t)x->kp * (int64_t)p;
    if (x->xp != 0u) q ^= (int64_t)p;
    if (x->bnd == LT_LB_WRAP) q = ((q % (int64_t)x->g) + x->g) % (int64_t)x->g;
    return q;
}

static uint64_t lprm(const lt_lnch_t *l, uint64_t b, uint64_t n)
{
    uint32_t id = LT_LPRM((uint64_t)l->xa);
    uint64_t fb = slotof(l, l->xcur, l->xlan);
    const lt_lprm_t *x;
    uint64_t lane, r, gb;
    int64_t  q, t;

    assert(l != NULL);
    assert(n != 0u && n <= 64u);

    if (id >= lt_ir_lprmn) return fb;
    x = &lt_ir_lprm[id];
    if (x->g == 0u) return fb;

    lane = l->xcur - b;
    r    = lane % x->g;
    gb   = lane - r;
    q    = lpidx(x, r, LT_LPAR((uint64_t)l->xa));
    if (x->bnd == LT_LB_GRP && (q < 0 || q >= (int64_t)x->g)) return fb;

    t = (int64_t)gb + q;
    if (t < 0 || t >= (int64_t)n) return fb;
    if (!onat(l, b + (uint64_t)t)) return fb;
    return slotof(l, b + (uint64_t)t, l->xsrc);
}

/* ---- This lane's own wave ---- */

static uint64_t nlan(const lt_lnch_t *l)
{
    uint64_t n = 1u;

    assert(l != NULL);

    for (uint32_t k = 0; k < 3u; k++)
        if (l->lsz[k] != 0u) n *= l->lsz[k];
    return n;
}

static uint64_t span(const lt_lnch_t *l, uint64_t *base)
{
    uint64_t w = l->xwid;
    uint64_t n = nlan(l);

    assert(l != NULL && base != NULL);
    assert(w != 0u && w <= 64u);

    *base = (l->xcur / w) * w;
    if (*base >= n) return 0u;
    return (n - *base < w) ? (n - *base) : w;
}

/* ---- The whole work-group ---- */

static uint64_t gfold(const lt_lnch_t *l)
{
    uint64_t n = nlan(l), on = 0u, c = 0u;

    assert(l != NULL);
    assert(l->slab != 0u);

    for (uint64_t k = 0; k < n; k++) {
        if (!onat(l, k)) continue;
        on++;
        if (slotof(l, k, l->xsrc) != 0u) c++;
    }
    if ((uint32_t)l->xop == (uint32_t)LT_IR_GANY) return (c != 0u) ? 1u : 0u;
    if ((uint32_t)l->xop == (uint32_t)LT_IR_GALL) return (c == on) ? 1u : 0u;
    return c;
}

uint64_t
lt_lane(const lt_lnch_t *l)
{
    uint64_t b = 0, n, r = 0;

    assert(l != NULL);
    assert(l->slab != 0u);

    if (l->xwid == 0u || l->xwid > 64u || l->lsz[0] == 0u) return 0u;
    if ((l->xwid & (l->xwid - 1u)) != 0u) return 0u;
    n = span(l, &b);
    if (n == 0u) return 0u;

    switch ((uint32_t)l->xop) {
    case LT_IR_READEXEC:
        for (uint64_t k = 0; k < n; k++)
            if (onat(l, b + k)) r |= 1ull << k;
        return r;
    case LT_IR_BALLOT:
        for (uint64_t k = 0; k < n; k++)
            if (onat(l, b + k) && slotof(l, b + k, l->xsrc) != 0u)
                r |= 1ull << k;
        return r;
    case LT_IR_VANY:
        for (uint64_t k = 0; k < n; k++)
            if (onat(l, b + k) && slotof(l, b + k, l->xsrc) != 0u) return 1u;
        return 0u;
    case LT_IR_VALL:
        for (uint64_t k = 0; k < n; k++)
            if (onat(l, b + k) && slotof(l, b + k, l->xsrc) == 0u) return 0u;
        return 1u;
    case LT_IR_GANY: case LT_IR_GALL: case LT_IR_GPOPC:
        return gfold(l);
    case LT_IR_READFRST:
        for (uint64_t k = 0; k < n; k++)
            if (onat(l, b + k)) return slotof(l, b + k, l->xsrc);
        for (uint64_t k = 0; k < n; k++)
            if (gath(l, b + k)) return slotof(l, b + k, l->xsrc);
        return slotof(l, b, l->xsrc);
    case LT_IR_SHUFFLE:
    case LT_IR_READLANE:
        r = slotof(l, l->xcur, l->xlan) & 0xFFFFFFFFu;
        return (r < n) ? slotof(l, b + r, l->xsrc) : 0u;
    case LT_IR_SHFLOWN:
        r = slotof(l, l->xcur, l->xlan) & 0xFFFFFFFFu;
        return (r < n) ? slotof(l, b + r, l->xsrc)
                       : slotof(l, l->xcur, l->xsrc);
    case LT_IR_REDADD: case LT_IR_REDAND: case LT_IR_REDOR:
    case LT_IR_REDXOR: case LT_IR_REDMIN: case LT_IR_REDMAX:
        return reduce(l, b, n);
    case LT_IR_LPERM:
        return lprm(l, b, n);
    case LT_IR_MATMUL:
        return lt_mmul(l, b, n);
    case LT_IR_FRAG:
        return lt_frag(l, b, n);
    default:
        return 0u;
    }
}
