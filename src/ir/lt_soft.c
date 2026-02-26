/*
 * lt_soft.c — the operations a host has no instruction for.
 *
 * ldexp, frexp, the saturate, the byte permute, the two numeric minimums
 * and the class test, over the bit patterns a value slot holds. A sixteen-bit float
 * reaches here already widened to f32.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_soft.h"
#include <assert.h>

/* ---- Bit patterns ---- */

static double g64(uint64_t u)
{
    union { uint64_t u; double d; } c;

    c.u = u;
    return c.d;
}

static uint64_t p64(double d)
{
    union { uint64_t u; double d; } c;

    c.d = d;
    return c.u;
}

static float g32(uint32_t u)
{
    union { uint32_t u; float f; } c;

    c.u = u;
    return c.f;
}

static uint64_t p32(float f)
{
    union { uint32_t u; float f; } c;

    c.f = f;
    return c.u;
}

static uint32_t clz(uint64_t v, uint32_t w)
{
    uint32_t n = 0;

    assert(w != 0u && w <= 64u);
    assert(v != 0u);

    for (uint32_t k = 0; k < w; k++) {
        if ((v >> (w - 1u - k)) != 0u) break;
        n++;
    }
    return n;
}

static uint64_t sx32(int32_t v)
{
    return (uint64_t)(int64_t)v;
}

static double pw2(int32_t e)
{
    assert(e >= -1022 && e <= 1023);
    assert(e + 1023 > 0);

    return g64((uint64_t)(e + 1023) << 52);
}

/* ---- Scale ---- */

static uint64_t ld64(uint64_t x, int32_t n)
{
    double y = g64(x);

    if (n >  2200) n =  2200;
    if (n < -2200) n = -2200;
    if (n < -1022) { y *= pw2(-969);  n += 969; }
    if (n < -1022) { y *= pw2(-969);  n += 969; }
    if (n >  1023) { y *= pw2(1023);  n -= 1023; }
    if (n >  1023) { y *= pw2(1023);  n -= 1023; }

    assert(n >= -1022 && n <= 1023);

    y *= pw2(n);
    return (y != y) ? 0x7FF8000000000000ull : p64(y);
}

static uint64_t ld32(uint64_t x, int32_t n)
{
    double y;

    if (n >  400) n =  400;
    if (n < -400) n = -400;

    assert(n >= -400 && n <= 400);

    y = (double)g32((uint32_t)x) * pw2(n);
    return (y != y) ? 0x7FC00000ull : p32((float)y);
}

/* ---- Split ---- */

static uint64_t fm64(uint64_t x)
{
    uint32_t e = (uint32_t)((x >> 52) & 0x7FFu);
    uint64_t m = x & 0xFFFFFFFFFFFFFull;
    uint32_t z;

    assert(e <= 0x7FFu);

    if (e == 0x7FFu) return (m != 0u) ? 0x7FF8000000000000ull : x;
    if (e == 0u && m == 0u) return x;
    if (e != 0u) return (x & 0x800FFFFFFFFFFFFFull) | (1022ull << 52);
    z = clz(m, 64u) - 12u;
    return (x & 0x8000000000000000ull)
         | ((m << (z + 1u)) & 0xFFFFFFFFFFFFFull) | (1022ull << 52);
}

static uint64_t fe64(uint64_t x)
{
    uint32_t e = (uint32_t)((x >> 52) & 0x7FFu);
    uint64_t m = x & 0xFFFFFFFFFFFFFull;

    assert(e <= 0x7FFu);

    if (e == 0x7FFu) return 0u;
    if (e == 0u && m == 0u) return 0u;
    if (e != 0u) return sx32((int32_t)e - 1022);
    return sx32(-1022 - (int32_t)(clz(m, 64u) - 12u));
}

static uint64_t fm32(uint64_t x)
{
    uint32_t u = (uint32_t)x;
    uint32_t e = (u >> 23) & 0xFFu;
    uint32_t m = u & 0x7FFFFFu;
    uint32_t z;

    assert(e <= 0xFFu);

    if (e == 0xFFu) return (m != 0u) ? 0x7FC00000u : u;
    if (e == 0u && m == 0u) return u;
    if (e != 0u) return (u & 0x807FFFFFu) | (126u << 23);
    z = clz(m, 32u) - 9u;
    return (u & 0x80000000u) | ((m << (z + 1u)) & 0x7FFFFFu) | (126u << 23);
}

static uint64_t fe32(uint64_t x)
{
    uint32_t u = (uint32_t)x;
    uint32_t e = (u >> 23) & 0xFFu;
    uint32_t m = u & 0x7FFFFFu;

    assert(e <= 0xFFu);

    if (e == 0xFFu) return 0u;
    if (e == 0u && m == 0u) return 0u;
    if (e != 0u) return sx32((int32_t)e - 126);
    return sx32(-126 - (int32_t)(clz(m, 32u) - 9u));
}

/* ---- Saturate ---- */

static uint64_t st64(uint64_t x)
{
    double y = g64(x);

    assert((x >> 63) <= 1u);

    if (!(y > 0.0)) return 0u;
    return (y < 1.0) ? x : 0x3FF0000000000000ull;
}

static uint64_t st32(uint64_t x)
{
    float y = g32((uint32_t)x);

    assert((x >> 32) == 0u);

    if (!(y > 0.0f)) return 0u;
    return (y < 1.0f) ? x : 0x3F800000ull;
}

/* ---- Minimum and maximum number ---- */

static uint32_t mant(uint32_t ty)
{
    switch (ty) {
    case LT_IT_F16:  return 10u;
    case LT_IT_BF16: return 7u;
    case LT_IT_F32:  return 23u;
    default:         return 52u;
    }
}

static uint64_t ordk(uint64_t x, uint64_t sb, uint64_t msk)
{
    assert(sb != 0u);
    assert((x & ~msk) == 0u);

    return ((x & sb) != 0u) ? (~x & msk) : (x | sb);
}

static uint64_t nmm(uint64_t a, uint64_t b, uint32_t ty, int mx)
{
    uint32_t mb = mant(ty);
    uint32_t w  = lt_itbits(ty);
    uint64_t sb = 1ull << (w - 1u);
    uint64_t mm = (1ull << mb) - 1ull;
    uint64_t ex = (sb - 1ull) & ~mm;
    uint64_t qb = 1ull << (mb - 1u);
    uint64_t ms = sb | (sb - 1ull);
    int      na = (a & ex) == ex && (a & mm) != 0u;
    int      nb = (b & ex) == ex && (b & mm) != 0u;

    assert(mx == 0 || mx == 1);
    assert(w >= 16u && w <= 64u);

    if ((na && (a & qb) == 0u) || (nb && (b & qb) == 0u)) return ex | qb;
    if (na && nb) return ex | qb;
    if (na) return b;
    if (nb) return a;
    return (mx ? (ordk(a, sb, ms) > ordk(b, sb, ms))
               : (ordk(a, sb, ms) < ordk(b, sb, ms))) ? a : b;
}

/* ---- Numeric class ---- */

static uint64_t fcls(uint64_t x, uint32_t ty, uint64_t m)
{
    uint32_t mb = mant(ty);
    uint32_t w  = lt_itbits(ty);
    uint64_t sb = 1ull << (w - 1u);
    uint64_t mm = (1ull << mb) - 1ull;
    uint64_t ex = (sb - 1ull) & ~mm;
    uint32_t k;

    assert(w >= 16u && w <= 64u);
    assert(mb >= 7u && mb <= 52u);

    /* per cdna3-isa V_CMP_CLASS_F32 */
    if ((x & ex) == ex && (x & mm) != 0u)
        k = ((x & (1ull << (mb - 1u))) == 0u) ? 0u : 1u;
    else if ((x & ex) == ex)      k = ((x & sb) != 0u) ? 2u : 9u;
    else if ((x & ex) != 0u)      k = ((x & sb) != 0u) ? 3u : 8u;
    else if ((x & mm) != 0u)      k = ((x & sb) != 0u) ? 4u : 7u;
    else                          k = ((x & sb) != 0u) ? 5u : 6u;
    return (m >> k) & 1u;
}

/* ---- Byte permute ---- */

static uint64_t bprm(uint64_t d, uint64_t s)
{
    uint64_t r = 0;

    assert((s >> 32) == 0u);

    for (uint32_t k = 0; k < 4u; k++) {
        uint32_t c = (uint32_t)((s >> (k * 8u)) & 0xFFu);
        uint64_t v;

        if (c >= 13u)      v = 0xFFu;
        else if (c == 12u) v = 0u;
        else if (c >= 8u)  v = (((d >> ((2u * (c - 8u) + 1u) * 8u + 7u)) & 1u)
                                != 0u) ? 0xFFu : 0u;
        else               v = (d >> (c * 8u)) & 0xFFu;
        r |= v << (k * 8u);
    }
    return r;
}

/* ---- The one entry point ---- */

uint64_t
lt_soft(const lt_lnch_t *l)
{
    int      w;
    int32_t  n;

    assert(l != NULL);
    assert(l->xty < (uint64_t)LT_IT_COUNT);

    if (l->xop == (uint64_t)LT_IR_BPERM)
        return bprm(l->xa | (l->xb << 32), l->xc);

    w = (lt_itbits((uint32_t)l->xty) == 64u);
    n = (int32_t)(uint32_t)l->xb;

    switch ((uint32_t)l->xop) {
    case LT_IR_FSAT:    return w ? st64(l->xa) : st32(l->xa);
    case LT_IR_FLDEXP:  return w ? ld64(l->xa, n) : ld32(l->xa, n);
    case LT_IR_FFREXPM: return w ? fm64(l->xa)    : fm32(l->xa);
    case LT_IR_FFREXPE: return w ? fe64(l->xa)    : fe32(l->xa);
    case LT_IR_FMINNUM: return nmm(l->xa, l->xb, (uint32_t)l->xty, 0);
    case LT_IR_FMAXNUM: return nmm(l->xa, l->xb, (uint32_t)l->xty, 1);
    case LT_IR_FCLASS:  return fcls(l->xa, (uint32_t)l->xty, l->xb);
    default:            return 0u;
    }
}
