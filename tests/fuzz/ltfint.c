/*
 * ltfint.c — Lingua, made executable a second time.
 *
 * Written from spec/ir/ops.spec and the hand computed answers in
 * tests/tcor.c rather than from any back end, so that a disagreement with
 * one is worth reading. A value is a 64-bit slot holding the result
 * narrowed to the type of the operation that wrote it.
 *
 * (c) 2026 Zane Hambly.
 */

#include "ltfz.h"
#include <fenv.h>
#include "lt_ir.h"
#include <string.h>
#include <math.h>
#include <assert.h>

/* ---- Slots ---- */

static uint64_t rdv(const fz_mac_t *m, uint32_t l, int32_t v)
{
    if (v < 0 || (uint32_t)v >= FZ_MAXV || l >= FZ_LANE) return 0u;
    return m->sl[l][v];
}

static void wrv(fz_mac_t *m, uint32_t l, int32_t v, uint64_t x)
{
    if (v < 0 || (uint32_t)v >= FZ_MAXV) { m->err = FZ_E_SLOT; return; }
    if (l >= FZ_LANE || m->ex[l] == 0u) return;
    m->sl[l][v] = x;
}

static uint64_t zext(uint64_t x, uint32_t w)
{
    return (w == 0u || w >= 64u) ? x : (x & ((1ull << w) - 1ull));
}

static uint64_t sext(uint64_t x, uint32_t w)
{
    uint64_t lo;

    if (w == 0u || w >= 64u) return x;
    lo = (1ull << w) - 1ull;
    x &= lo;
    if (((x >> (w - 1u)) & 1u) != 0u) x |= ~lo;
    return x;
}

static uint64_t nar(uint64_t x, uint32_t ty)
{
    uint32_t w = lt_itbits(ty);
    uint64_t lo;

    if (w == 0u || w >= 64u) return x;
    if (w == 1u) return x & 1u;
    lo = (1ull << w) - 1ull;
    x &= lo;
    if (lt_itcls(ty) == LT_TC_SINT && ((x >> (w - 1u)) & 1u) != 0u) x |= ~lo;
    return x;
}

/* ---- Bit patterns and floats ---- */

static float g32(uint64_t x)
{
    union { uint32_t u; float f; } c;

    c.u = (uint32_t)x;
    return c.f;
}

static uint64_t p32(float v)
{
    union { uint32_t u; float f; } c;

    c.f = v;
    return (uint64_t)c.u;
}

static double g64(uint64_t x)
{
    union { uint64_t u; double d; } c;

    c.u = x;
    return c.d;
}

static uint64_t p64(double v)
{
    union { uint64_t u; double d; } c;

    c.d = v;
    return c.u;
}

/* ---- Integer arithmetic ---- */

static uint64_t umulh(uint64_t a, uint64_t b)
{
    uint64_t a0 = a & 0xFFFFFFFFull, a1 = a >> 32;
    uint64_t b0 = b & 0xFFFFFFFFull, b1 = b >> 32;
    uint64_t p0 = a0 * b0, p1 = a0 * b1, p2 = a1 * b0;
    uint64_t md = (p0 >> 32) + (p1 & 0xFFFFFFFFull) + (p2 & 0xFFFFFFFFull);

    return a1 * b1 + (p1 >> 32) + (p2 >> 32) + (md >> 32);
}

static uint64_t mulh(uint64_t a, uint64_t b, uint32_t ty)
{
    uint64_t h;

    if (lt_itbits(ty) == 32u) {
        if (lt_itcls(ty) == LT_TC_SINT)
            return (uint64_t)(((int64_t)(int32_t)a * (int64_t)(int32_t)b)
                              >> 32);
        return ((uint64_t)(uint32_t)a * (uint64_t)(uint32_t)b) >> 32;
    }
    h = umulh(a, b);
    if (lt_itcls(ty) != LT_TC_SINT) return h;
    if ((int64_t)a < 0) h -= b;
    if ((int64_t)b < 0) h -= a;
    return h;
}

static uint64_t divrem(uint64_t x, uint64_t y, uint32_t ty, int rem)
{
    int64_t p = (int64_t)x, q = (int64_t)y;

    if (y == 0u) return 0u;
    if (lt_itcls(ty) != LT_TC_SINT) return rem ? (x % y) : (x / y);
    if (p == INT64_MIN && q == -1) return rem ? 0u : (uint64_t)p;
    return (uint64_t)(rem ? (p % q) : (p / q));
}

static uint64_t xari(uint32_t op, uint32_t ty, uint64_t x, uint64_t y)
{
    int s = (lt_itcls(ty) == LT_TC_SINT);

    x = nar(x, ty);
    y = nar(y, ty);
    switch (op) {
    case LT_IR_IADD:  return nar(x + y, ty);
    case LT_IR_ISUB:  return nar(x - y, ty);
    case LT_IR_IMUL:  return nar(x * y, ty);
    case LT_IR_INEG:  return nar(0u - x, ty);
    case LT_IR_IMULH: return nar(mulh(x, y, ty), ty);
    case LT_IR_IDIV:  return nar(divrem(x, y, ty, 0), ty);
    case LT_IR_IREM:  return nar(divrem(x, y, ty, 1), ty);
    case LT_IR_IMIN:
        if (s) return nar(((int64_t)x < (int64_t)y) ? x : y, ty);
        return nar((x < y) ? x : y, ty);
    default:
        if (s) return nar(((int64_t)x > (int64_t)y) ? x : y, ty);
        return nar((x > y) ? x : y, ty);
    }
}

/* ---- Bit operations ---- */

static uint64_t popc(uint64_t x)
{
    uint64_t n = 0u;

    for (uint32_t i = 0; i < 64u; i++) n += (x >> i) & 1u;
    return n;
}

static uint64_t brev(uint64_t x, uint32_t w)
{
    uint64_t r = 0u;

    for (uint32_t i = 0; i < w; i++) r |= ((x >> i) & 1u) << (w - 1u - i);
    return r;
}

static uint64_t clz(uint64_t x, uint32_t w)
{
    for (uint32_t i = 0; i < w; i++)
        if (((x >> (w - 1u - i)) & 1u) != 0u) return i;
    return w;
}

static uint64_t xbit(uint32_t op, uint32_t ty, uint64_t x, uint64_t y)
{
    uint32_t w = lt_itbits(ty);
    uint32_t c;

    if (w == 0u) w = 64u;
    c = (uint32_t)(y & (uint64_t)(w - 1u));

    switch (op) {
    case LT_IR_BAND: return nar(x & y, ty);
    case LT_IR_BOR:  return nar(x | y, ty);
    case LT_IR_BXOR: return nar(x ^ y, ty);
    case LT_IR_BNOT: return nar(~x, ty);
    case LT_IR_BSHL: return nar(x << c, ty);
    case LT_IR_BSHR: return nar(zext(x, w) >> c, ty);
    case LT_IR_BSAR: return nar((uint64_t)((int64_t)sext(x, w) >> c), ty);
    case LT_IR_BPOPC: return nar(popc(zext(x, w)), ty);
    case LT_IR_BCLZ:  return nar(clz(zext(x, w), w), ty);
    default:          return nar(brev(zext(x, w), w), ty);
    }
}

static uint64_t xprm(uint64_t a, uint64_t b, uint64_t c)
{
    uint64_t d = (a & 0xFFFFFFFFu) | ((b & 0xFFFFFFFFu) << 32);
    uint64_t r = 0;

    for (uint32_t k = 0; k < 4u; k++) {
        uint32_t s = (uint32_t)((c >> (k * 8u)) & 0xFFu);
        uint64_t v;

        if (s >= 13u)      v = 0xFFu;
        else if (s == 12u) v = 0u;
        else if (s >= 8u)  v = (((d >> ((2u * (s - 8u) + 1u) * 8u + 7u)) & 1u)
                                != 0u) ? 0xFFu : 0u;
        else               v = (d >> (s * 8u)) & 0xFFu;
        r |= v << (k * 8u);
    }
    return r;
}

/* ---- Floating point ---- */

static uint64_t cnan(uint64_t r, uint32_t ty)
{
    if (lt_itbits(ty) == 64u)
        return ((r & 0x7FFFFFFFFFFFFFFFull) > 0x7FF0000000000000ull)
             ? 0x7FF8000000000000ull : r;
    return ((r & 0x7FFFFFFFu) > 0x7F800000u) ? 0x7FC00000ull : r;
}

/* ---- Half precision ---- */

static const struct { uint8_t pb; uint8_t eb; int16_t smin; } HW[3] = {
    { 0u, 0u, 0 }, { 11u, 5u, -24 }, { 8u, 8u, -133 }
};

static int hlf(uint32_t ty)
{
    if (lt_itcls(ty) != LT_TC_FLOAT || lt_itbits(ty) != 16u) return 0;
    return (ty == (uint32_t)LT_IT_BF16) ? 2 : 1;
}

static uint64_t qn16(int k)
{
    return (k == 2) ? 0x7FC0ull : 0x7E00ull;
}

static double h2d(uint64_t h)
{
    uint32_t e = (uint32_t)((h >> 10) & 0x1Fu);
    uint64_t m = h & 0x3FFull;
    double   v;

    if (e == 31u) v = g64(m != 0u ? 0x7FF8000000000000ull
                                  : 0x7FF0000000000000ull);
    else if (e == 0u) v = ldexp((double)m, -24);
    else v = ldexp((double)(m + 1024u), (int)e - 25);
    return ((h >> 15) & 1u) != 0u ? -v : v;
}

static double n2d(uint64_t x, int k)
{
    return (k == 2) ? (double)g32((uint32_t)(x << 16)) : h2d(x);
}

static uint64_t d2n(double v, int st, int k)
{
    uint32_t pb = HW[k].pb, eb = HW[k].eb;
    uint64_t u  = p64(v);
    uint64_t sg = (u >> 63) << 15;
    int32_t  e  = (int32_t)((u >> 52) & 0x7FFu);
    uint64_t m  = u & 0xFFFFFFFFFFFFFull;
    uint64_t in = ((1ull << eb) - 1ull) << (pb - 1u);
    int32_t  bi = (1 << (eb - 1u)) - 1;
    int32_t  E, sh;
    uint64_t M, r, rem, hf;

    if (e == 0x7FF) return sg | (m != 0u ? (in | (1ull << (pb - 2u))) : in);
    if (e == 0) return sg;
    E  = e - 1023;
    sh = ((E >= 1 - bi) ? (E - (int32_t)pb + 1) : (int32_t)HW[k].smin)
       - E + 52;
    if (sh >= 64) return sg;
    M   = m + (1ull << 52);
    r   = M >> sh;
    rem = M & ((1ull << sh) - 1ull);
    hf  = 1ull << (sh - 1);
    if (rem > hf || (rem == hf && (st > 0 || (st == 0 && (r & 1u) != 0u))))
        r++;
    if (E < 1 - bi) return sg | r;
    if (r == (2ull << (pb - 1u))) { E++; r >>= 1; }
    if (E + bi >= (1 << eb) - 1) return sg | in;
    return sg | ((uint64_t)(E + bi) << (pb - 1u))
              | (r - (1ull << (pb - 1u)));
}

static uint64_t hfma(double a, double b, double c, int k)
{
    double p = a * b;
    double s = p + c;
    double t, e;
    int    st;

    if (s != s || s + s == s) return (s != s) ? qn16(k) : d2n(s, 0, k);
    t = s - p;
    e = (p - (s - t)) + (c - t);
    st = (e == 0.0) ? 0 : (((e > 0.0) == (s > 0.0)) ? 1 : -1);
    return d2n(s, st, k);
}

static uint64_t hbin(uint32_t op, uint64_t x, uint64_t y, uint64_t z, int k)
{
    double a = n2d(x, k), b = n2d(y, k), r;

    switch (op) {
    case LT_IR_FADD: r = a + b; break;
    case LT_IR_FSUB: r = a - b; break;
    case LT_IR_FMUL: r = a * b; break;
    case LT_IR_FDIV: r = a / b; break;
    case LT_IR_FMIN: case LT_IR_FMAX:
        if (a != a || b != b) return qn16(k);
        r = (op == (uint32_t)LT_IR_FMIN) ? ((a < b) ? a : b)
                                         : ((a > b) ? a : b);
        return d2n(r, 0, k);
    default: return hfma(a, b, n2d(z, k), k);
    }
    return (r != r) ? qn16(k) : d2n(r, 0, k);
}

static uint64_t hun(uint32_t op, uint64_t x, int k)
{
    double a = n2d(x, k), r;
    float  f;

    switch (op) {
    case LT_IR_FNEG: return x ^ 0x8000ull;
    case LT_IR_FABS: return x & 0x7FFFull;
    case LT_IR_FFTZ:
        return ((x & 0x7FFFull) < (uint64_t)(k == 2 ? 0x80 : 0x400))
             ? (x & 0x8000ull) : x;
    case LT_IR_FSAT:
        if (!(a > 0.0)) return 0u;
        return (a < 1.0) ? x : (uint64_t)((k == 2) ? 0x3F80u : 0x3C00u);
    case LT_IR_FSQRT:  r = sqrt(a);  break;
    case LT_IR_FRCP:   r = 1.0 / a;  break;
    case LT_IR_FFLOOR: r = floor(a); break;
    case LT_IR_FCEIL:  r = ceil(a);  break;
    case LT_IR_FROUND: r = rint(a);  break;
    case LT_IR_FTRUNC: r = trunc(a); break;
    default:
        f = (float)a;
        f = (op == (uint32_t)LT_IR_FLOG2) ? log2f(f)
          : (op == (uint32_t)LT_IR_FEXP2) ? exp2f(f)
          : (op == (uint32_t)LT_IR_FSIN)  ? sinf(f) : cosf(f);
        return (f != f) ? qn16(k) : d2n((double)f, 0, k);
    }
    return (r != r) ? qn16(k) : d2n(r, 0, k);
}

static int isfmt(uint32_t op)
{
    return op == (uint32_t)LT_IR_FLDEXP || op == (uint32_t)LT_IR_FFREXPM
        || op == (uint32_t)LT_IR_FFREXPE;
}

static int isnum(uint32_t op)
{
    return op == (uint32_t)LT_IR_FMINNUM || op == (uint32_t)LT_IR_FMAXNUM;
}

static uint32_t nmb(uint32_t ty)
{
    switch (ty) {
    case LT_IT_F16:  return 10u;
    case LT_IT_BF16: return 7u;
    case LT_IT_F32:  return 23u;
    default:         return 52u;
    }
}

static uint64_t nkey(uint64_t x, uint64_t sb, uint64_t msk)
{
    return ((x & sb) != 0u) ? (~x & msk) : (x | sb);
}

static uint64_t xcls(uint64_t x, uint32_t ty, uint64_t m)
{
    uint32_t mb = nmb(ty);
    uint32_t w  = lt_itbits(ty);
    uint64_t sb = 1ull << (w - 1u);
    uint64_t mm = (1ull << mb) - 1ull;
    uint64_t ex = (sb - 1ull) & ~mm;
    uint32_t k;

    if ((x & ex) == ex && (x & mm) != 0u)
        k = ((x & (1ull << (mb - 1u))) == 0u) ? 0u : 1u;
    else if ((x & ex) == ex) k = ((x & sb) != 0u) ? 2u : 9u;
    else if ((x & ex) != 0u) k = ((x & sb) != 0u) ? 3u : 8u;
    else if ((x & mm) != 0u) k = ((x & sb) != 0u) ? 4u : 7u;
    else                     k = ((x & sb) != 0u) ? 5u : 6u;
    return (m >> k) & 1u;
}

static uint64_t xnmm(uint32_t ty, uint64_t x, uint64_t y, int mx)
{
    uint32_t mb = nmb(ty);
    uint32_t w  = lt_itbits(ty);
    uint64_t sb = 1ull << (w - 1u);
    uint64_t mm = (1ull << mb) - 1ull;
    uint64_t ex = (sb - 1ull) & ~mm;
    uint64_t qb = 1ull << (mb - 1u);
    uint64_t ms = sb | (sb - 1ull);
    int      nx = (x & ex) == ex && (x & mm) != 0u;
    int      ny = (y & ex) == ex && (y & mm) != 0u;

    if ((nx && (x & qb) == 0u) || (ny && (y & qb) == 0u)) return ex | qb;
    if (nx && ny) return ex | qb;
    if (nx) return y;
    if (ny) return x;
    return (mx ? (nkey(x, sb, ms) > nkey(y, sb, ms))
               : (nkey(x, sb, ms) < nkey(y, sb, ms))) ? x : y;
}

static double tod(uint64_t x, int k, int w)
{
    if (k != 0) return n2d(x, k);
    return w ? g64(x) : (double)g32(x);
}

static uint64_t fmex(double d)
{
    int e = 0;

    if (d != d || d + d == d) return 0u;
    (void)frexp(d, &e);
    return (uint64_t)(int64_t)e;
}

static uint64_t fmman(double d, uint64_t x, int k, int w)
{
    int    e = 0;
    double m;

    if (d != d) return (k != 0) ? qn16(k)
                                : (w ? 0x7FF8000000000000ull : 0x7FC00000ull);
    if (d + d == d) return x;
    m = frexp(d, &e);
    if (k != 0) return d2n(m, 0, k);
    return w ? p64(m) : p32((float)m);
}

static uint64_t fmsc(double d, uint64_t nb, int k, int w)
{
    int32_t n = (int32_t)(uint32_t)nb;
    int32_t c = w ? 3000 : ((k != 0) ? 500 : 400);
    double  r;

    if (n >  c) n =  c;
    if (n < -c) n = -c;
    r = ldexp(d, (int)n);
    if (r != r) return (k != 0) ? qn16(k)
                              : (w ? 0x7FF8000000000000ull : 0x7FC00000ull);
    if (k != 0) return d2n(r, 0, k);
    return w ? p64(r) : p32((float)r);
}

static uint64_t xfmt(uint32_t op, uint32_t ty, uint64_t x, uint64_t nb)
{
    int    k = hlf(ty);
    int    w = (lt_itbits(ty) == 64u);
    double d = tod(x, k, w);

    if (op == (uint32_t)LT_IR_FFREXPE) return fmex(d);
    if (op == (uint32_t)LT_IR_FFREXPM) return fmman(d, x, k, w);
    return fmsc(d, nb, k, w);
}

static uint64_t hflt(uint32_t op, uint32_t ty, uint64_t x, uint64_t y,
                     uint64_t z, uint32_t na)
{
    int k = hlf(ty);

    return (na >= 3u) ? hbin(op, x, y, z, k) : hun(op, x, k);
}

static uint64_t i2n(uint64_t x, int k)
{
    int64_t  s = (int64_t)x;
    uint64_t a = (s < 0) ? (0u - x) : x;
    double   v = (double)a;
    uint64_t r;
    int      st = 0;

    if (v < 18446744073709551616.0) {
        uint64_t b = (uint64_t)v;

        st = (b == a) ? 0 : ((a > b) ? 1 : -1);
    } else {
        st = -1;
    }
    r = d2n(v, st, k);
    return (s < 0) ? (r | 0x8000ull) : r;
}

static uint64_t fma32(uint64_t xb, uint64_t yb, uint64_t zb, int dir)
{
    union { double d; uint64_t u; } r;
    double x = (double)g32(xb), y = (double)g32(yb), z = (double)g32(zb);
    double p = x * y, s = p + z, bp = s - z, bz = s - bp;
    double e = (p - bp) + (z - bz);

    r.d = s;
    if (dir || e == 0.0 || (r.u & 0x1FFFFFFFull) != 0x10000000ull
        || ((r.u >> 52) & 0x7FFull) == 0x7FFull)
        return p32((float)s);
    if ((e > 0.0) == ((r.u >> 63) == 0u)) r.u++;
    else                                  r.u--;
    return p32((float)r.d);
}

static uint64_t fbin(uint32_t op, uint32_t ty, uint64_t x, uint64_t y,
                     uint64_t z, int dir)
{
    int w = (lt_itbits(ty) == 64u);
    float  a = g32(x), b = g32(y);
    double p = g64(x), q = g64(y);

    switch (op) {
    case LT_IR_FADD: return w ? p64(p + q) : p32(a + b);
    case LT_IR_FSUB: return w ? p64(p - q) : p32(a - b);
    case LT_IR_FMUL: return w ? p64(p * q) : p32(a * b);
    case LT_IR_FDIV: return w ? p64(p / q) : p32(a / b);
    case LT_IR_FMIN: case LT_IR_FMAX: {
        int mn = (op == (uint32_t)LT_IR_FMIN);

        if (w) {
            if (p != p || q != q) return 0x7FF8000000000000ull;
            return p64(mn ? ((p < q) ? p : q) : ((p > q) ? p : q));
        }
        if (a != a || b != b) return 0x7FC00000ull;
        return p32(mn ? ((a < b) ? a : b) : ((a > b) ? a : b));
    }
    default:
        return w ? p64(fma(p, q, g64(z))) : fma32(x, y, z, dir);
    }
}

static uint64_t ftz(uint64_t x, int w)
{
    if (w) return ((x & 0x7FFFFFFFFFFFFFFFull) < 0x0010000000000000ull)
                  ? (x & 0x8000000000000000ull) : x;
    return ((x & 0x7FFFFFFFu) < 0x00800000u) ? (x & 0x80000000u) : x;
}

static uint64_t fun32(uint32_t op, uint64_t x)
{
    float a = g32(x);

    switch (op) {
    case LT_IR_FNEG:   return x ^ 0x80000000u;
    case LT_IR_FABS:   return x & 0x7FFFFFFFu;
    case LT_IR_FFTZ:   return ftz(x, 0);
    case LT_IR_FSAT:
        if (!(a > 0.0f)) return 0u;
        return (a < 1.0f) ? x : 0x3F800000u;
    case LT_IR_FSQRT:  return p32(sqrtf(a));
    case LT_IR_FRCP:   return p32(1.0f / a);
    case LT_IR_FFLOOR: return p32(floorf(a));
    case LT_IR_FCEIL:  return p32(ceilf(a));
    case LT_IR_FROUND: return p32(rintf(a));
    case LT_IR_FTRUNC: return p32(truncf(a));
    case LT_IR_FLOG2:  return p32(log2f(a));
    case LT_IR_FEXP2:  return p32(exp2f(a));
    case LT_IR_FSIN:   return p32(sinf(a));
    default:           return p32(cosf(a));
    }
}

static uint64_t fun64(uint32_t op, uint64_t x)
{
    double a = g64(x);

    switch (op) {
    case LT_IR_FNEG:   return x ^ 0x8000000000000000ull;
    case LT_IR_FABS:   return x & 0x7FFFFFFFFFFFFFFFull;
    case LT_IR_FFTZ:   return ftz(x, 1);
    case LT_IR_FSAT:
        if (!(a > 0.0)) return 0u;
        return (a < 1.0) ? x : 0x3FF0000000000000ull;
    case LT_IR_FSQRT:  return p64(sqrt(a));
    case LT_IR_FRCP:   return p64(1.0 / a);
    case LT_IR_FFLOOR: return p64(floor(a));
    case LT_IR_FCEIL:  return p64(ceil(a));
    case LT_IR_FROUND: return p64(rint(a));
    case LT_IR_FTRUNC: return p64(trunc(a));
    case LT_IR_FLOG2:  return p64(log2(a));
    case LT_IR_FEXP2:  return p64(exp2(a));
    case LT_IR_FSIN:   return p64(sin(a));
    default:           return p64(cos(a));
    }
}

/* ---- Compare ---- */

static uint64_t fcmp(uint32_t md, double p, double q)
{
    int uno = (p != p) || (q != q);
    int lt  = (!uno && p < q);
    int eq  = (!uno && p == q);
    int gt  = (!uno && p > q);

    switch (md) {
    case LT_CM_EQ:  return (uint64_t)(!uno && eq);
    case LT_CM_NE:  return (uint64_t)(!uno && !eq);
    case LT_CM_LT:  return (uint64_t)lt;
    case LT_CM_LE:  return (uint64_t)(lt || eq);
    case LT_CM_GT:  return (uint64_t)gt;
    case LT_CM_GE:  return (uint64_t)(gt || eq);
    case LT_CM_EQU: return (uint64_t)(uno || eq);
    case LT_CM_NEU: return (uint64_t)(uno || !eq);
    case LT_CM_LTU: return (uint64_t)(uno || lt);
    case LT_CM_LEU: return (uint64_t)(uno || lt || eq);
    case LT_CM_GTU: return (uint64_t)(uno || gt);
    case LT_CM_GEU: return (uint64_t)(uno || gt || eq);
    case LT_CM_NUM: return (uint64_t)(!uno);
    default:        return (uint64_t)uno;
    }
}

static uint64_t icmp(uint32_t md, uint32_t ty, uint64_t x, uint64_t y)
{
    int s = (lt_itcls(ty) == LT_TC_SINT);

    if (lt_itcls(ty) == LT_TC_FLOAT) {
        int k = hlf(ty);

        if (k != 0) return fcmp(md, n2d(x, k), n2d(y, k));
        return (lt_itbits(ty) == 64u) ? fcmp(md, g64(x), g64(y))
                                      : fcmp(md, (double)g32(x),
                                             (double)g32(y));
    }
    x = nar(x, ty);
    y = nar(y, ty);
    switch (md) {
    case LT_CM_EQ: return (uint64_t)(x == y);
    case LT_CM_NE: return (uint64_t)(x != y);
    case LT_CM_LT: return (uint64_t)(s ? ((int64_t)x <  (int64_t)y) : (x <  y));
    case LT_CM_LE: return (uint64_t)(s ? ((int64_t)x <= (int64_t)y) : (x <= y));
    case LT_CM_GT: return (uint64_t)(s ? ((int64_t)x >  (int64_t)y) : (x >  y));
    default:       return (uint64_t)(s ? ((int64_t)x >= (int64_t)y) : (x >= y));
    }
}

/* ---- Convert ---- */

static uint64_t f2i(double v, uint32_t ty)
{
    uint32_t w  = lt_itbits(ty);
    int      sg = (lt_itcls(ty) == LT_TC_SINT);
    uint64_t sb;
    double   lo, hi;

    if (w == 0u) return 0u;
    sb = 1ull << (w - 1u);
    lo = sg ? -ldexp(1.0, (int)w - 1) : 0.0;
    hi = ldexp(1.0, sg ? (int)w - 1 : (int)w);

    if (v != v) return 0u;
    if (v <= lo) return sg ? ~(sb - 1ull) : 0ull;
    if (v >= hi)
        return sg ? (sb - 1ull)
                  : ((w >= 64u) ? ~0ull : ((1ull << w) - 1ull));
    return sg ? (uint64_t)(int64_t)v : (uint64_t)v;
}

static uint64_t xcvt(uint32_t st, uint32_t dt, uint64_t x)
{
    int sf = (lt_itcls(st) == LT_TC_FLOAT);
    int df = (lt_itcls(dt) == LT_TC_FLOAT);
    int sk = hlf(st), dk = hlf(dt);
    int sw = (lt_itbits(st) == 64u);
    int dw = (lt_itbits(dt) == 64u);

    if (!sf && !df) return nar(x, dt);
    if (sf && df) {
        double v;

        if (sk == 0 && dk == 0) {
            if (sw == dw) return x;
            return sw ? cnan(p32((float)g64(x)), dt)
                      : cnan(p64((double)g32(x)), dt);
        }
        v = sk != 0 ? n2d(x, sk) : (sw ? g64(x) : (double)g32(x));
        if (dk != 0) return (v != v) ? qn16(dk) : d2n(v, 0, dk);
        return dw ? cnan(p64(v), dt) : cnan(p32((float)v), dt);
    }
    if (df) {
        if (dk != 0) return i2n(x, dk);
        return dw ? p64((double)(int64_t)x) : p32((float)(int64_t)x);
    }
    if (sk != 0) return nar(f2i(n2d(x, sk), dt), dt);
    return nar(f2i(sw ? g64(x) : (double)g32(x), dt), dt);
}

/* ---- Memory ---- */

static uint64_t rdm(fz_mac_t *m, uint8_t *p, uint32_t lim, uint64_t ad,
                    uint32_t w)
{
    uint64_t r = 0u;

    if (ad + w > (uint64_t)lim) { m->err = FZ_E_ADDR; return 0u; }
    for (uint32_t i = 0; i < w; i++) r |= (uint64_t)p[ad + i] << (i * 8u);
    return r;
}

static void wrm(fz_mac_t *m, uint8_t *p, uint32_t lim, uint64_t ad,
                uint32_t w, uint64_t x)
{
    if (ad + w > (uint64_t)lim) { m->err = FZ_E_ADDR; return; }
    for (uint32_t i = 0; i < w; i++)
        p[ad + i] = (uint8_t)((x >> (i * 8u)) & 0xFFu);
}

static void xmem(fz_mac_t *m, uint32_t l, const lt_bin_t *n)
{
    int      sh = (n->op == (uint8_t)LT_IR_SLOAD
                   || n->op == (uint8_t)LT_IR_SSTORE);
    int      ld = (n->op == (uint8_t)LT_IR_LOAD
                   || n->op == (uint8_t)LT_IR_SLOAD);
    uint8_t *p  = sh ? m->shm : m->mem;
    uint32_t lm = sh ? FZ_SHM : FZ_ADDR;
    uint32_t w  = lt_itbits(n->ty) / 8u;
    uint64_t ad;

    if (w == 0u) w = 1u;
    if (!ld && m->ex[l] == 0u) return;
    if (ld) {
        ad = rdv(m, l, n->a[1]) + rdv(m, l, n->a[2]) - (sh ? 0u : m->arg[0]);
        wrv(m, l, n->a[0], nar(rdm(m, p, lm, ad, w), n->ty));
        return;
    }
    ad = rdv(m, l, n->a[0]) + rdv(m, l, n->a[1]) - (sh ? 0u : m->arg[0]);
    wrm(m, p, lm, ad, w, rdv(m, l, n->a[2]));
}

static uint64_t rmw(uint32_t op, uint32_t ty, uint64_t o, uint64_t v)
{
    int s = (lt_itcls(ty) == LT_TC_SINT);

    switch (op) {
    case LT_IR_ATOMADD: return o + v;
    case LT_IR_ATOMAND: return o & v;
    case LT_IR_ATOMOR:  return o | v;
    case LT_IR_ATOMXOR: return o ^ v;
    case LT_IR_ATOMMIN:
        if (s) return ((int64_t)o < (int64_t)v) ? o : v;
        return (o < v) ? o : v;
    case LT_IR_ATOMMAX:
        if (s) return ((int64_t)o > (int64_t)v) ? o : v;
        return (o > v) ? o : v;
    default: return v;
    }
}

static void xatm(fz_mac_t *m, uint32_t l, const lt_bin_t *n)
{
    uint32_t w  = lt_itbits(n->ty) / 8u;
    uint64_t ad = rdv(m, l, n->a[1]) + rdv(m, l, n->a[2]) - m->arg[0];
    uint64_t v  = rdv(m, l, n->a[3]);
    uint64_t raw, old, nw;

    if (m->ex[l] == 0u) return;
    raw = rdm(m, m->mem, FZ_ADDR, ad, w);
    if (m->err != 0u) return;
    old = nar(raw, n->ty);

    if (n->op == (uint8_t)LT_IR_ATOMCAS)
        nw = (nar(raw, n->ty) == nar(v, n->ty)) ? rdv(m, l, n->a[4]) : raw;
    else
        nw = rmw(n->op, n->ty, old, v);

    wrm(m, m->mem, FZ_ADDR, ad, w, nw);
    wrv(m, l, n->a[0], old);
}

/* ---- Launch state ---- */

static int64_t kidx(const lt_blk_t *b, int32_t v)
{
    for (uint32_t i = 0; i < b->nins; i++)
        if (b->ins[i].op == (uint8_t)LT_IR_CONST && b->ins[i].a[0] == v)
            return b->ins[i].imm;
    return -1;
}

static uint64_t sreg(const fz_mac_t *m, uint32_t l, int64_t r)
{
    switch (r) {
    case LT_SR_LID_X: return l;
    case LT_SR_LANE:  return (m->wv != 0u) ? (l % m->wv) : l;
    case LT_SR_LSZ_X: return m->lsz[0];
    case LT_SR_LSZ_Y: return m->lsz[1];
    case LT_SR_LSZ_Z: return m->lsz[2];
    case LT_SR_GSZ_X: return m->gsz[0];
    case LT_SR_GSZ_Y: return m->gsz[1];
    case LT_SR_GSZ_Z: return m->gsz[2];
    case LT_SR_GID_X: return m->gid[0];
    case LT_SR_GID_Y: return m->gid[1];
    case LT_SR_GID_Z: return m->gid[2];
    default:          return 0u;
    }
}

/* ---- The rest of the wave ---- */

static uint64_t peek(const fz_mac_t *m, uint32_t k, int32_t v)
{
    if (v < 0 || (uint32_t)v >= FZ_MAXV || k >= FZ_LANE) return 0u;
    return m->sl[k][v];
}

static int isred(uint32_t op)
{
    return op == (uint32_t)LT_IR_REDADD || op == (uint32_t)LT_IR_REDAND
        || op == (uint32_t)LT_IR_REDOR  || op == (uint32_t)LT_IR_REDXOR
        || op == (uint32_t)LT_IR_REDMIN || op == (uint32_t)LT_IR_REDMAX;
}

static uint64_t rid(uint32_t op, uint32_t ty)
{
    uint64_t hi = 1ull << (lt_itbits(ty) - 1u);
    int      s  = (lt_itcls(ty) == LT_TC_SINT);

    switch (op) {
    case LT_IR_REDAND: return nar(~0ull, ty);
    case LT_IR_REDMIN: return s ? nar(hi - 1u, ty) : nar(~0ull, ty);
    case LT_IR_REDMAX: return s ? nar(hi, ty) : 0u;
    default:           return 0u;
    }
}

static uint64_t rfold(uint32_t op, uint32_t ty, uint64_t a, uint64_t b)
{
    switch (op) {
    case LT_IR_REDAND: return nar(a & b, ty);
    case LT_IR_REDOR:  return nar(a | b, ty);
    case LT_IR_REDXOR: return nar(a ^ b, ty);
    case LT_IR_REDADD: return xari((uint32_t)LT_IR_IADD, ty, a, b);
    case LT_IR_REDMIN: return xari((uint32_t)LT_IR_IMIN, ty, a, b);
    default:           return xari((uint32_t)LT_IR_IMAX, ty, a, b);
    }
}

static uint32_t wbase(const fz_mac_t *m, uint32_t l)
{
    return (m->wv == 0u) ? 0u : (l / m->wv) * m->wv;
}

static uint32_t wspan(const fz_mac_t *m, uint32_t l)
{
    uint32_t b = wbase(m, l);

    if (m->wv == 0u || b >= m->nl) return m->nl;
    return (m->nl - b < m->wv) ? (m->nl - b) : m->wv;
}

static int gat(const fz_mac_t *m, uint32_t k)
{
    if (m->rzv == 0u) return 1;
    if (m->arm[k] == 1u && m->key[k] == 2u * m->gpc + 1u) return 1;
    return m->key[k] == 2u * m->gpc + 2u && m->rnd[k] == m->now;
}

static int on(const fz_mac_t *m, uint32_t k)
{
    return gat(m, k) && m->xm[k] != 0u;
}

static uint64_t xfrst(const fz_mac_t *m, uint32_t l)
{
    uint32_t b = wbase(m, l), e = b + wspan(m, l);
    uint64_t r = m->xv[b];

    for (uint32_t k = b; k < e; k++) if (gat(m, k)) { r = m->xv[k]; break; }
    for (uint32_t k = b; k < e; k++) if (on(m, k))  { r = m->xv[k]; break; }
    return r;
}

static uint64_t xred(const fz_mac_t *m, uint32_t l, const lt_bin_t *n)
{
    uint64_t r = rid(n->op, n->ty);
    uint32_t b = wbase(m, l), e = b + wspan(m, l);

    for (uint32_t k = b; k < e; k++)
        if (on(m, k))
            r = rfold(n->op, n->ty, r, nar(m->xv[k], n->ty));
    return r;
}

static int64_t xlpi(const lt_lprm_t *x, uint32_t r, uint32_t p)
{
    int64_t q;

    if (x->w != 0u) return (int64_t)((p >> (x->w * r)) & ((1u << x->w) - 1u));
    q = (int64_t)x->s * (int64_t)r + (int64_t)x->k + (int64_t)x->kp * (int64_t)p;
    if (x->xp != 0u) q ^= (int64_t)p;
    if (x->bnd == LT_LB_WRAP) q = ((q % (int64_t)x->g) + x->g) % (int64_t)x->g;
    return q;
}

static uint64_t xlprm(const fz_mac_t *m, uint32_t l, const lt_bin_t *n,
                      uint32_t b, uint32_t e)
{
    uint32_t id = LT_LPRM((uint64_t)n->imm);
    uint64_t fb = peek(m, l, n->a[2]);
    const lt_lprm_t *x;
    uint32_t lane, r, gb;
    int64_t  q, t;

    if (id >= lt_ir_lprmn) return fb;
    x = &lt_ir_lprm[id];
    lane = l - b;
    r    = lane % x->g;
    gb   = lane - r;
    q    = xlpi(x, r, LT_LPAR((uint64_t)n->imm));
    if (x->bnd == LT_LB_GRP && (q < 0 || q >= (int64_t)x->g)) return fb;
    t = (int64_t)gb + q;
    if (t < 0 || t >= (int64_t)(e - b)) return fb;
    if (!on(m, b + (uint32_t)t)) return fb;
    return m->xv[b + (uint32_t)t];
}

static void xlan(fz_mac_t *m, uint32_t l, const lt_bin_t *n)
{
    uint64_t r = 0u;
    uint32_t k;

    uint32_t b = wbase(m, l);
    uint32_t e = b + wspan(m, l);

    if (n->op == (uint8_t)LT_IR_BAR || n->op == (uint8_t)LT_IR_SLOAD
        || n->op == (uint8_t)LT_IR_SSTORE) return;
    if (isred(n->op)) {
        wrv(m, l, n->a[0], xred(m, l, n));
        return;
    }

    switch (n->op) {
    case LT_IR_READEXEC:
        for (k = b; k < e; k++)
            if (on(m, k)) r |= 1ull << (k - b);
        break;
    case LT_IR_BALLOT:
        for (k = b; k < e; k++)
            if (on(m, k) && m->xv[k] != 0u) r |= 1ull << (k - b);
        break;
    case LT_IR_VANY:
        for (k = b; k < e; k++)
            if (on(m, k) && m->xv[k] != 0u) r = 1u;
        break;
    case LT_IR_VALL:
        r = 1u;
        for (k = b; k < e; k++)
            if (on(m, k) && m->xv[k] == 0u) r = 0u;
        break;
    case LT_IR_READFRST:
        r = xfrst(m, l);
        break;
    case LT_IR_LPERM:
        r = xlprm(m, l, n, b, e);
        break;
    default:
        k = (uint32_t)(peek(m, l, n->a[2]) & 0xFFFFFFFFull);
        r = (k < e - b) ? m->xv[b + k] : 0u;
        break;
    }
    wrv(m, l, n->a[0], nar(r, n->ty));
}

/* ---- One instruction ---- */

static void rset(int64_t rm)
{
    static const int M[LT_RM_COUNT] = {
        FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO
    };

    if (rm >= 0 && rm < (int64_t)LT_RM_COUNT) (void)fesetround(M[rm]);
}

static int dirrnd(const lt_bin_t *n)
{
    return (lt_ir_ops[n->op].flags & LT_IF_RND) != 0u
        && LT_CRND(n->imm) != (uint32_t)LT_RM_RNE;
}

static void exec(fz_mac_t *m, const lt_blk_t *b, uint32_t l,
                 const lt_bin_t *n)
{
    uint64_t x   = rdv(m, l, n->a[1]);
    uint64_t y   = rdv(m, l, n->a[2]);
    int      dir = dirrnd(n);

    if (dir) rset((int64_t)LT_CRND(n->imm));
    switch (lt_ir_ops[n->op].cls) {
    case LT_IC_ARITH:
        if (isfmt(n->op)) {
            wrv(m, l, n->a[0], xfmt(n->op, n->ty, x, y));
        } else if (lt_itcls(n->ty) != LT_TC_FLOAT) {
            wrv(m, l, n->a[0], xari(n->op, n->ty, x, y));
        } else if (isnum(n->op)) {
            wrv(m, l, n->a[0],
                xnmm(n->ty, x, y, n->op == (uint8_t)LT_IR_FMAXNUM));
        } else if (hlf(n->ty) != 0) {
            wrv(m, l, n->a[0],
                hflt(n->op, n->ty, x, y,
                     (n->na >= 4u) ? rdv(m, l, n->a[3]) : 0u, n->na));
        } else if (n->na >= 3u) {
            wrv(m, l, n->a[0],
                cnan(fbin(n->op, n->ty, x, y, rdv(m, l, n->a[3]), dir),
                     n->ty));
        } else {
            uint64_t r = (lt_itbits(n->ty) == 64u) ? fun64(n->op, x)
                                                   : fun32(n->op, x);

            if (n->op != (uint8_t)LT_IR_FNEG && n->op != (uint8_t)LT_IR_FABS
                && n->op != (uint8_t)LT_IR_FFTZ) r = cnan(r, n->ty);
            wrv(m, l, n->a[0], r);
        }
        break;
    case LT_IC_BIT:
        if (n->op == (uint8_t)LT_IR_BPERM)
            wrv(m, l, n->a[0],
                nar(xprm(x, y, rdv(m, l, n->a[3])), n->ty));
        else
            wrv(m, l, n->a[0], xbit(n->op, n->ty, x, y));
        break;
    case LT_IC_MOVE: wrv(m, l, n->a[0], nar(x, n->ty)); break;
    case LT_IC_CVT:
        wrv(m, l, n->a[0], xcvt(LT_CSTY(n->imm), n->ty, x));
        break;
    case LT_IC_CMP:
        if (n->op == (uint8_t)LT_IR_FCLASS)
            wrv(m, l, n->a[0], xcls(x, n->ty, y));
        else
            wrv(m, l, n->a[0], icmp((uint32_t)n->imm, n->ty, x, y));
        break;
    case LT_IC_SEL:
        wrv(m, l, n->a[0],
            nar((rdv(m, l, n->a[3]) != 0u) ? x : y, n->ty));
        break;
    case LT_IC_MEM:  xmem(m, l, n); break;
    case LT_IC_ATOM: xatm(m, l, n); break;
    case LT_IC_LANE: xlan(m, l, n); break;
    case LT_IC_MISC:
        if (n->op == (uint8_t)LT_IR_CONST)
            wrv(m, l, n->a[0], nar((uint64_t)n->imm, n->ty));
        else if (n->op == (uint8_t)LT_IR_SREG)
            wrv(m, l, n->a[0], sreg(m, l, n->imm));
        else if (n->op == (uint8_t)LT_IR_ARG)
            wrv(m, l, n->a[0], m->arg[(kidx(b, n->a[1]) == 1) ? 1u : 0u]);
        break;
    case LT_IC_EXEC:
        if (n->op == (uint8_t)LT_IR_PUSHEXEC) {
            if (m->ed[l] < FZ_EDEP) m->est[l][m->ed[l]++] = m->ex[l];
        } else if (n->op == (uint8_t)LT_IR_POPEXEC) {
            if (m->ed[l] > 0u) m->ex[l] = m->est[l][--m->ed[l]];
        } else if (n->op == (uint8_t)LT_IR_ALLEXEC) {
            m->ex[l] = 1u;
        } else if (n->op == (uint8_t)LT_IR_ELSEEXEC) {
            if (m->ed[l] > 0u)
                m->ex[l] = (uint8_t)(m->est[l][m->ed[l] - 1u]
                                     & (m->ex[l] ^ 1u));
        } else if (rdv(m, l, n->a[0]) == 0u) {
            m->ex[l] = 0u;
        }
        break;
    case LT_IC_CTRL: case LT_IC_SYNC: case LT_IC_COUNT:
    default:
        break;
    }
    if (dir) rset((int64_t)LT_RM_RNE);
}

/* ---- One lane, up to its next barrier ---- */

static int isbar(uint32_t op)
{
    return op == (uint32_t)LT_IR_BAR
        || op == (uint32_t)LT_IR_SSTORE
        || op == (uint32_t)LT_IR_SLOAD
        || lt_ir_ops[op].cls == LT_IC_LANE;
}

static int plain(uint32_t op)
{
    return op == (uint32_t)LT_IR_BAR
        || op == (uint32_t)LT_IR_SSTORE
        || op == (uint32_t)LT_IR_SLOAD;
}

static void park(fz_mac_t *m, uint32_t l, uint32_t key)
{
    m->key[l] = key;
    m->rnd[l] = m->now;
}

static uint32_t tgt(const lt_blk_t *b, int32_t lb)
{
    if (lb < 0 || (uint32_t)lb >= b->nlbl) return b->nins;
    return (b->lbl[lb].at < 0) ? b->nins : (uint32_t)b->lbl[lb].at;
}

static void lane(fz_mac_t *m, const lt_blk_t *b, uint32_t l)
{
    uint32_t pc = m->pc[l];

    for (uint32_t k = 0; k < FZ_STEP; k++) {
        const lt_bin_t *n;

        m->pc[l] = pc;
        if (pc >= b->nins) { m->live[l] = 0u; return; }
        if (++m->step >= FZ_STEP) { m->err = FZ_E_STEP; return; }
        n = &b->ins[pc];

        if (isbar(n->op) || (m->rzv != 0u && n->op == (uint8_t)LT_IR_BRCU)) {
            if (m->arm[l] == 2u) {
                m->arm[l] = 0u;
                pc = (m->bc[l] != 0u) ? tgt(b, n->a[1]) : pc + 1u;
                continue;
            }
            if (m->arm[l] == 0u) {
                m->arm[l] = 1u;
                park(m, l, 2u * pc + 1u);
                if (n->op == (uint8_t)LT_IR_BRCU) {
                    m->xm[l] = m->ex[l];
                    m->xv[l] = rdv(m, l, n->a[0]);
                } else if (!plain(n->op)) {
                    m->xm[l] = m->ex[l];
                    m->xv[l] = (n->na > 1u) ? rdv(m, l, n->a[1]) : 0u;
                }
                return;
            }
            m->arm[l] = 0u;
            m->gpc    = pc;
            if (n->op == (uint8_t)LT_IR_BRCU) {
                park(m, l, 2u * pc + 2u);
                m->bc[l]  = xfrst(m, l);
                m->arm[l] = 2u;
                return;
            }
            if (!plain(n->op)) park(m, l, 2u * pc + 2u);
            xlan(m, l, n);
            if (m->err != 0u) return;
            if (!plain(n->op)) { m->pc[l] = pc + 1u; return; }
            if (n->op != (uint8_t)LT_IR_BAR) exec(m, b, l, n);
            if (m->err != 0u) return;
        } else if (n->op == (uint8_t)LT_IR_BR) {
            pc = tgt(b, n->a[0]);
            continue;
        } else if (n->op == (uint8_t)LT_IR_BRC
                   || n->op == (uint8_t)LT_IR_BRCU) {
            pc = (rdv(m, l, n->a[0]) != 0u) ? tgt(b, n->a[1]) : pc + 1u;
            continue;
        } else if (n->op == (uint8_t)LT_IR_RET
                   || n->op == (uint8_t)LT_IR_EXIT) {
            m->live[l] = 0u;
            return;
        } else if (n->op == (uint8_t)LT_IR_TRAP) {
            memset(m->live, 0, sizeof m->live);
            m->trp = 1u;
            return;
        } else {
            exec(m, b, l, n);
        }
        if (m->err != 0u) return;
        pc++;
        if (m->lst != 0u) { m->pc[l] = pc; return; }
    }
    m->err = FZ_E_STEP;
}

/* ---- Entry ---- */

void
fz_run(fz_mac_t *m, const lt_blk_t *b, uint32_t nl)
{
    assert(m != NULL && b != NULL);
    assert(nl <= FZ_LANE);

    memset(m->sl, 0, sizeof m->sl);
    memset(m->shm, 0, sizeof m->shm);
    memset(m->pc, 0, sizeof m->pc);
    memset(m->arm, 0, sizeof m->arm);
    memset(m->xm, 0, sizeof m->xm);
    memset(m->xv, 0, sizeof m->xv);
    m->wv = b->wave;
    memset(m->ed, 0, sizeof m->ed);
    memset(m->est, 0, sizeof m->est);
    for (uint32_t l = 0; l < FZ_LANE; l++) m->ex[l] = 1u;
    m->nl   = nl;
    m->step = 0u;
    m->err  = 0u;
    m->trp  = 0u;
    for (uint32_t l = 0; l < nl; l++) m->live[l] = 1u;
    memset(m->key, 0, sizeof m->key);
    memset(m->rnd, 0, sizeof m->rnd);
    memset(m->bc, 0, sizeof m->bc);
    m->rzv = (uint8_t)lt_blsk(b);
    m->gpc = 0u;
    m->now = 0u;

    for (uint32_t p = 0; p < FZ_PASS; p++) {
        uint32_t any = 0u, mk = 0xFFFFFFFFu;

        m->now = p + 1u;
        for (uint32_t j = 0; j < nl && m->rzv != 0u; j++)
            if (m->live[j] != 0u && m->key[j] < mk) mk = m->key[j];
        for (uint32_t j = 0; j < nl; j++) {
            uint32_t l = (m->rev != 0u) ? (nl - 1u - j) : j;

            if (m->live[l] == 0u) continue;
            any = 1u;
            if (m->rzv != 0u && m->key[l] != mk) continue;
            lane(m, b, l);
            if (m->err != 0u) return;
        }
        if (any == 0u) return;
    }
    m->err = FZ_E_PASS;
}
