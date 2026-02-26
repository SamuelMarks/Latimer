/*
 * ltfgen.c — random blocks that a front end could have emitted.
 *
 * Every value is defined before it is used, every operand carries the
 * operation's own type, every branch names a marked label, and every loop
 * counts a frozen counter up to a constant bound.
 *
 * (c) 2026 Zane Hambly.
 */

#include "ltfz.h"
#include "lt_ir.h"
#include <string.h>
#include <assert.h>

/* ---- Random ---- */

static uint64_t rnd(fz_gen_t *g)
{
    uint64_t z;

    assert(g != NULL);
    assert(FZ_MAXV > FZ_ROOM);

    g->s += 0x9E3779B97F4A7C15ull;
    z = g->s;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

static uint32_t rn(fz_gen_t *g, uint32_t n)
{
    return (n == 0u) ? 0u : (uint32_t)(rnd(g) % n);
}

/* ---- Vocabulary ---- */

static const uint8_t TINT[8] = {
    LT_IT_I8, LT_IT_I16, LT_IT_I32, LT_IT_I64,
    LT_IT_U8, LT_IT_U16, LT_IT_U32, LT_IT_U64
};

static const uint8_t TWIDE[4] = {
    LT_IT_I32, LT_IT_I64, LT_IT_U32, LT_IT_U64
};

static const uint8_t TBIT[4] = {
    LT_IT_B8, LT_IT_B16, LT_IT_B32, LT_IT_B64
};

static const uint8_t TW32[3] = {
    LT_IT_B32, LT_IT_U32, LT_IT_I32
};

static const uint8_t TWBIT[4] = {
    LT_IT_B32, LT_IT_B64, LT_IT_U32, LT_IT_U64
};

static const uint8_t TFLT[4] = {
    LT_IT_F32, LT_IT_F64, LT_IT_F16, LT_IT_BF16
};

static const uint8_t TRAW[12] = {
    LT_IT_I8, LT_IT_I16, LT_IT_I32, LT_IT_I64,
    LT_IT_U8, LT_IT_U16, LT_IT_U32, LT_IT_U64,
    LT_IT_B8, LT_IT_B16, LT_IT_B32, LT_IT_B64
};

static const uint8_t TANY[16] = {
    LT_IT_I8, LT_IT_I16, LT_IT_I32, LT_IT_I64,
    LT_IT_U8, LT_IT_U16, LT_IT_U32, LT_IT_U64,
    LT_IT_B8, LT_IT_B16, LT_IT_B32, LT_IT_B64,
    LT_IT_F32, LT_IT_F64, LT_IT_F16, LT_IT_BF16
};

static const uint64_t KI[12] = {
    0u, 1u, 2u, 3u, 7u, 0xFFFFFFFFFFFFFFFFull, 0x8000000000000000ull,
    0x7FFFFFFFFFFFFFFFull, 0x80000000ull, 0x7FFFFFFFull, 0xFFFFFFFFull,
    0x100000000ull
};

static const uint32_t KF[12] = {
    0x00000000u, 0x80000000u, 0x3F800000u, 0xBF800000u, 0x40000000u,
    0x7F800000u, 0xFF800000u, 0x7FC00000u, 0x00000001u, 0x00800000u,
    0x4F32D05Eu, 0x3FC00000u
};

static const uint16_t KH[12] = {
    0x0000u, 0x8000u, 0x3C00u, 0xBC00u, 0x4000u, 0x7C00u, 0xFC00u,
    0x7E00u, 0x0001u, 0x0400u, 0x6641u, 0x3E00u
};

static const uint16_t KB[12] = {
    0x0000u, 0x8000u, 0x3F80u, 0xBF80u, 0x4000u, 0x7F80u, 0xFF80u,
    0x7FC0u, 0x0001u, 0x0080u, 0x4F33u, 0x3FC0u
};

static const uint64_t KD[12] = {
    0x0000000000000000ull, 0x8000000000000000ull, 0x3FF0000000000000ull,
    0xBFF0000000000000ull, 0x4000000000000000ull, 0x7FF0000000000000ull,
    0xFFF0000000000000ull, 0x7FF8000000000000ull, 0x0000000000000001ull,
    0x0010000000000000ull, 0x4093480000000000ull, 0x3FF8000000000000ull
};

static int64_t kval(fz_gen_t *g, uint32_t ty)
{
    uint32_t k = rn(g, 18u);

    if (ty == (uint32_t)LT_IT_F32)
        return (int64_t)(uint64_t)((k < 12u) ? KF[k] : (uint32_t)rnd(g));
    if (ty == (uint32_t)LT_IT_F64)
        return (int64_t)((k < 12u) ? KD[k] : rnd(g));
    if (ty == (uint32_t)LT_IT_F16)
        return (int64_t)(uint64_t)((k < 12u) ? KH[k] : (uint16_t)rnd(g));
    if (ty == (uint32_t)LT_IT_BF16)
        return (int64_t)(uint64_t)((k < 12u) ? KB[k] : (uint16_t)rnd(g));
    return (int64_t)((k < 12u) ? KI[k] : rnd(g));
}

/* ---- Emission ---- */

static int room(const fz_gen_t *g, uint32_t n)
{
    return (g->b->nins + n) <= g->cap;
}

static int emit(fz_gen_t *g, uint32_t op, uint32_t ty, const int32_t *a,
                uint32_t na, int64_t im)
{
    for (uint32_t i = 0; i < na; i++)
        if (a[i] == LT_V_NONE) return 0;
    if (!room(g, 1u)) return 0;
    if (lt_bemit(g->b, op, ty, a, na, im, 0u) != LT_OK) return 0;

    if ((lt_ir_ops[op].flags & LT_IF_SINK) == 0u && na > 0u
        && a[0] >= 0 && (uint32_t)a[0] < g->nv) g->v[a[0]].def = 1u;
    g->cv->op[op]++;
    g->cv->ty[ty]++;
    g->cv->ins++;
    if ((lt_ir_ops[op].flags & LT_IF_MODE) != 0u)   g->cv->md[(uint32_t)im]++;
    if ((lt_ir_ops[op].flags & LT_IF_RND) != 0u)    g->cv->rm[LT_CRND(im)]++;
    if ((lt_ir_ops[op].flags & LT_IF_SYSREG) != 0u) g->cv->sr[(uint32_t)im]++;
    return 1;
}

static int32_t newv(fz_gen_t *g, uint32_t ty)
{
    int32_t v;

    if (g->nv >= g->vcap) return LT_V_NONE;
    v = lt_bval(g->b);
    if (v == LT_V_NONE || (uint32_t)v != g->nv) return LT_V_NONE;
    g->v[g->nv].ty  = (uint8_t)ty;
    g->v[g->nv].ptr = 0u;
    g->v[g->nv].frz = (uint8_t)((g->edep != 0u) ? 1u : 0u);
    g->v[g->nv].def = 0u;
    g->nv++;
    return v;
}

static int32_t konv(fz_gen_t *g, int32_t v, uint32_t ty, int64_t im)
{
    int32_t a[1];

    a[0] = v;
    return emit(g, LT_IR_CONST, ty, a, 1u, im) ? v : LT_V_NONE;
}

static int32_t kon(fz_gen_t *g, uint32_t ty, int64_t im)
{
    return konv(g, newv(g, ty), ty, im);
}

static int32_t pick(fz_gen_t *g, uint32_t ty)
{
    uint32_t n = 0u, k;

    for (uint32_t i = 0; i < g->nv; i++)
        if (g->v[i].ty == (uint8_t)ty && g->v[i].ptr == 0u
            && g->v[i].def != 0u) n++;
    if (n == 0u || (rn(g, 4u) == 0u && g->nv < g->vcap))
        return kon(g, ty, kval(g, ty));

    k = rn(g, n);
    for (uint32_t i = 0; i < g->nv; i++)
        if (g->v[i].ty == (uint8_t)ty && g->v[i].ptr == 0u
            && g->v[i].def != 0u) {
            if (k == 0u) return (int32_t)i;
            k--;
        }
    return LT_V_NONE;
}

static int32_t dst(fz_gen_t *g, uint32_t ty)
{
    uint32_t n = 0u, k;

    if (g->edep != 0u || rn(g, 4u) != 0u) return newv(g, ty);

    for (uint32_t i = 0; i < g->nv; i++)
        if (g->v[i].ty == (uint8_t)ty && g->v[i].ptr == 0u
            && g->v[i].frz == 0u) n++;
    if (n == 0u) return newv(g, ty);

    k = rn(g, n);
    for (uint32_t i = 0; i < g->nv; i++)
        if (g->v[i].ty == (uint8_t)ty && g->v[i].ptr == 0u
            && g->v[i].frz == 0u) {
            if (k == 0u) return (int32_t)i;
            k--;
        }
    return newv(g, ty);
}

static int32_t un(fz_gen_t *g, uint32_t op, uint32_t ty, int32_t s)
{
    int32_t a[2];

    a[0] = dst(g, ty);
    a[1] = s;
    return emit(g, op, ty, a, 2u, 0) ? a[0] : LT_V_NONE;
}

static int32_t bin(fz_gen_t *g, uint32_t op, uint32_t ty, int32_t x,
                   int32_t y)
{
    int32_t a[3];

    a[0] = dst(g, ty);
    a[1] = x;
    a[2] = y;
    return emit(g, op, ty, a, 3u, 0) ? a[0] : LT_V_NONE;
}

static int64_t rmode(fz_gen_t *g, uint32_t op, uint32_t ty)
{
    if ((lt_ir_ops[op].flags & LT_IF_RND) == 0u) return 0;
    if (lt_itcls(ty) != (uint32_t)LT_TC_FLOAT) return 0;
    if (lt_itbits(ty) != 32u && lt_itbits(ty) != 64u) return 0;
    if (rn(g, 3u) != 0u) return 0;
    return (int64_t)(1u + rn(g, (uint32_t)LT_RM_COUNT - 1u));
}

/* ---- Integer arithmetic ---- */

static int32_t guard(fz_gen_t *g, uint32_t ty, int32_t d)
{
    uint32_t w = lt_itbits(ty);
    int64_t  m;

    if ((g->pin & FZ_P_DIV) == 0u || lt_itcls(ty) != LT_TC_SINT) return d;
    m = (int64_t)((1ull << (w - 1u)) - 1ull);
    return bin(g, LT_IR_BAND, ty, d, kon(g, ty, m));
}

static void gari(fz_gen_t *g)
{
    static const uint8_t OP[7] = { LT_IR_IADD, LT_IR_ISUB, LT_IR_IMUL,
        LT_IR_IMIN, LT_IR_IMAX, LT_IR_IDIV, LT_IR_IREM };
    uint32_t k  = rn(g, 9u);
    uint32_t ty;

    if (k == 7u) {
        ty = TWIDE[rn(g, 4u)];
        (void)bin(g, LT_IR_IMULH, ty, pick(g, ty), pick(g, ty));
        return;
    }
    if (k == 8u) {
        ty = TINT[rn(g, 8u)];
        (void)un(g, LT_IR_INEG, ty, pick(g, ty));
        return;
    }
    ty = TINT[rn(g, 8u)];
    if (OP[k] == LT_IR_IDIV || OP[k] == LT_IR_IREM) {
        (void)bin(g, OP[k], ty, pick(g, ty), guard(g, ty, pick(g, ty)));
        return;
    }
    (void)bin(g, OP[k], ty, pick(g, ty), pick(g, ty));
}

/* ---- Bit operations ---- */

static void gbit(fz_gen_t *g)
{
    static const uint8_t OP[3] = { LT_IR_BAND, LT_IR_BOR, LT_IR_BXOR };
    uint32_t k = rn(g, 11u);
    uint32_t ty;
    int32_t  c;

    if (k < 3u) {
        ty = (rn(g, 2u) != 0u) ? TBIT[rn(g, 4u)] : TINT[rn(g, 8u)];
        (void)bin(g, OP[k], ty, pick(g, ty), pick(g, ty));
        return;
    }
    if (k == 3u) {
        ty = TBIT[rn(g, 4u)];
        (void)un(g, LT_IR_BNOT, ty, pick(g, ty));
        return;
    }
    if (k < 7u) {
        ty = TRAW[rn(g, 12u)];
        c  = pick(g, ty);
        (void)bin(g, (k == 4u) ? LT_IR_BSHL
                  : (k == 5u) ? LT_IR_BSHR : LT_IR_BSAR, ty,
                  pick(g, ty), c);
        return;
    }
    if (k == 10u) {
        int32_t a[4];
        uint32_t bt = TW32[rn(g, 3u)];

        a[1] = pick(g, bt);
        a[2] = pick(g, bt);
        a[3] = pick(g, bt);
        a[0] = dst(g, bt);
        (void)emit(g, LT_IR_BPERM, bt, a, 4u, 0);
        return;
    }
    ty = TRAW[rn(g, 12u)];
    (void)un(g, (k == 7u) ? LT_IR_BPOPC
             : (k == 8u) ? LT_IR_BCLZ : LT_IR_BBREV, ty, pick(g, ty));
}

/* ---- Floating point ---- */

static void gflt(fz_gen_t *g)
{
    static const uint8_t BI[8] = { LT_IR_FADD, LT_IR_FSUB, LT_IR_FMUL,
        LT_IR_FDIV, LT_IR_FMIN, LT_IR_FMAX, LT_IR_FMINNUM, LT_IR_FMAXNUM };
    static const uint8_t UN[14] = { LT_IR_FNEG, LT_IR_FABS, LT_IR_FSQRT,
        LT_IR_FRCP, LT_IR_FFLOOR, LT_IR_FCEIL, LT_IR_FROUND, LT_IR_FTRUNC,
        LT_IR_FFTZ, LT_IR_FLOG2, LT_IR_FEXP2, LT_IR_FSIN, LT_IR_FCOS,
        LT_IR_FSAT };
    uint32_t ty = TFLT[rn(g, 4u)];
    uint32_t k  = rn(g, 26u);
    int32_t  a[4];

    if (k < 8u) {
        int32_t p = pick(g, ty), q = pick(g, ty);

        a[1] = p; a[2] = q; a[0] = dst(g, ty);
        (void)emit(g, BI[k], ty, a, 3u, rmode(g, BI[k], ty));
        return;
    }
    if (k == 8u) {
        ty = (uint32_t)LT_IT_F32;
        a[1] = pick(g, ty);
        a[2] = pick(g, ty);
        a[3] = pick(g, ty);
        a[0] = dst(g, ty);
        (void)emit(g, LT_IR_FMA, ty, a, 4u, rmode(g, LT_IR_FMA, ty));
        return;
    }
    if (k >= 23u) {
        uint32_t op = (k == 23u) ? (uint32_t)LT_IR_FLDEXP
                    : (k == 24u) ? (uint32_t)LT_IR_FFREXPM
                                 : (uint32_t)LT_IR_FFREXPE;

        a[1] = pick(g, ty);
        if (k == 23u) {
            a[2] = pick(g, (uint32_t)LT_IT_I32);
            a[0] = dst(g, ty);
            (void)emit(g, op, ty, a, 3u, 0);
            return;
        }
        a[0] = dst(g, (k == 24u) ? ty : (uint32_t)LT_IT_I32);
        (void)emit(g, op, ty, a, 2u, 0);
        return;
    }
    {
        uint32_t op = UN[k - 9u];
        int32_t  s  = pick(g, ty);

        a[1] = s; a[0] = dst(g, ty);
        (void)emit(g, op, ty, a, 2u, rmode(g, op, ty));
    }
}

/* ---- Move, convert, compare, select ---- */

static int twice(uint32_t st, uint32_t dt)
{
    if (lt_itcls(dt) != LT_TC_FLOAT || lt_itbits(dt) != 16u) return 0;
    if (lt_itcls(st) == LT_TC_FLOAT) return lt_itbits(st) == 64u;
    return dt == (uint32_t)LT_IT_BF16 && lt_itbits(st) > 16u;
}

static void gcvt(fz_gen_t *g)
{
    uint32_t st, dt;
    uint32_t k = rn(g, 4u);

    if (k == 0u) {
        st = TFLT[rn(g, 4u)];
        dt = TFLT[rn(g, 4u)];
    } else if (k == 1u) {
        st = TINT[rn(g, 7u)];
        dt = TFLT[rn(g, 4u)];
    } else if (k == 3u) {
        st = TINT[rn(g, 8u)];
        dt = TINT[rn(g, 8u)];
    } else {
        st = TFLT[rn(g, 4u)];
        dt = TINT[rn(g, 7u)];
    }
    if (twice(st, dt)) return;
    {
        int32_t a[2];
        int64_t rm = (lt_itbits(st) == 16u
                      && lt_itcls(st) == (uint32_t)LT_TC_FLOAT)
                   ? 0 : rmode(g, LT_IR_CVT, dt);

        a[1] = pick(g, st);
        a[0] = dst(g, dt);
        (void)emit(g, LT_IR_CVT, dt, a, 2u, LT_CPACK(rm, st));
    }
}

static void gmov(fz_gen_t *g)
{
    uint32_t ty;
    uint32_t k = rn(g, 7u);
    int32_t  a[4];

    if (k == 0u) { gcvt(g); return; }
    if (k == 1u) {
        ty = TANY[rn(g, 16u)];
        (void)un(g, LT_IR_MOV, ty, pick(g, ty));
        return;
    }
    if (k < 4u) {
        ty = TANY[rn(g, 16u)];
        a[1] = pick(g, ty);
        a[2] = pick(g, ty);
        a[3] = pick(g, (uint32_t)LT_IT_PRED);
        a[0] = dst(g, ty);
        (void)emit(g, LT_IR_SEL, ty, a, 4u, 0);
        return;
    }
    if (k == 6u) {
        ty = TFLT[rn(g, 4u)];
        a[1] = pick(g, ty);
        a[2] = pick(g, (uint32_t)LT_IT_U32);
        a[0] = dst(g, (uint32_t)LT_IT_PRED);
        (void)emit(g, LT_IR_FCLASS, ty, a, 3u, 0);
        return;
    }
    ty = TANY[rn(g, 16u)];
    a[1] = pick(g, ty);
    a[2] = pick(g, ty);
    a[0] = dst(g, (uint32_t)LT_IT_PRED);
    (void)emit(g, LT_IR_CMP, ty, a, 3u,
               (int64_t)rn(g, (lt_itcls(ty) == LT_TC_FLOAT) ? 14u : 6u));
}

/* ---- Memory ---- */

static int32_t moff(fz_gen_t *g, uint32_t ty, uint32_t lim)
{
    uint32_t w = lt_itbits(ty) / 8u;
    int32_t  t;

    if (w == 0u) w = 1u;
    t = bin(g, LT_IR_BAND, (uint32_t)LT_IT_U64, pick(g, (uint32_t)LT_IT_U64),
            kon(g, (uint32_t)LT_IT_U64, (int64_t)(lim / w) - 1));
    return bin(g, LT_IR_IMUL, (uint32_t)LT_IT_U64, t,
               kon(g, (uint32_t)LT_IT_U64, (int64_t)w));
}

static void gmem(fz_gen_t *g)
{
    uint32_t ty = TRAW[rn(g, 12u)];
    int      sh = (rn(g, 3u) == 0u);
    int32_t  a[3];
    int32_t  o;

    if (!room(g, 8u)) return;
    o = moff(g, ty, sh ? FZ_SHM : FZ_MEM);
    if (o == LT_V_NONE) return;

    if (rn(g, 2u) == 0u) {
        a[1] = sh ? g->pshm : g->pmem;
        a[2] = o;
        a[0] = dst(g, ty);
        (void)emit(g, sh ? LT_IR_SLOAD : LT_IR_LOAD, ty, a, 3u, 0);
        return;
    }
    a[0] = sh ? g->pshm : g->pmem;
    a[1] = o;
    a[2] = pick(g, ty);
    (void)emit(g, sh ? LT_IR_SSTORE : LT_IR_STORE, ty, a, 3u, 0);
}

static void gatm(fz_gen_t *g)
{
    static const uint8_t OP[8] = { LT_IR_ATOMADD, LT_IR_ATOMAND,
        LT_IR_ATOMOR, LT_IR_ATOMXOR, LT_IR_ATOMMIN, LT_IR_ATOMMAX,
        LT_IR_ATOMXCH, LT_IR_ATOMCAS };
    uint32_t k  = rn(g, 8u);
    uint32_t ty = TWIDE[rn(g, 4u)];
    int32_t  a[5];
    int32_t  o;

    if (!room(g, 8u)) return;
    if (rn(g, 4u) == 0u) ty = TWBIT[rn(g, 2u)];
    o = moff(g, ty, FZ_MEM);
    if (o == LT_V_NONE) return;

    a[1] = g->pmem;
    a[2] = o;
    a[3] = pick(g, ty);
    a[4] = pick(g, ty);
    a[0] = dst(g, ty);
    (void)emit(g, OP[k], ty, a, (OP[k] == LT_IR_ATOMCAS) ? 5u : 4u, 0);
}

/* ---- Machine state and the rest of the wave ---- */

static void gmsc(fz_gen_t *g)
{
    uint32_t k = rn(g, 8u);
    int32_t  a[1] = { LT_V_NONE };

    if (k == 0u) { (void)emit(g, LT_IR_NOP, (uint32_t)LT_IT_NONE, a, 0u, 0); }
    else if (k == 1u) {
        (void)emit(g, LT_IR_FENCE, (uint32_t)LT_IT_NONE, a, 0u, 0);
    } else if (k == 2u) {
        a[0] = pick(g, (uint32_t)LT_IT_U32);
        (void)emit(g, LT_IR_WAIT, (uint32_t)LT_IT_U32, a, 1u, 0);
    } else if (k < 6u) {
        a[0] = dst(g, (uint32_t)LT_IT_U64);
        (void)emit(g, LT_IR_SREG, (uint32_t)LT_IT_U64, a, 1u,
                   (int64_t)rn(g, (uint32_t)LT_SR_LANE + 1u));
    } else if (k == 6u) {
        a[0] = dst(g, (uint32_t)LT_IT_U64);
        (void)emit(g, LT_IR_SREG, (uint32_t)LT_IT_U64, a, 1u,
                   (int64_t)rn(g, (uint32_t)LT_SR_LANE + 1u));
    } else {
        uint32_t ty = TANY[rn(g, 16u)];

        (void)kon(g, ty, kval(g, ty));
    }
}

static const uint8_t RIOP[3] = { LT_IR_REDADD, LT_IR_REDMIN, LT_IR_REDMAX };
static const uint8_t RBOP[3] = { LT_IR_REDAND, LT_IR_REDOR, LT_IR_REDXOR };

static void gred(fz_gen_t *g)
{
    uint32_t k = rn(g, 6u);
    uint32_t ty = (k < 3u) ? TINT[rn(g, 8u)] : TBIT[rn(g, 4u)];
    uint32_t op = (k < 3u) ? RIOP[k] : RBOP[k - 3u];

    (void)un(g, op, ty, pick(g, ty));
}

static void glan(fz_gen_t *g)
{
    uint32_t k = rn(g, 16u);
    uint32_t ty;
    int32_t  a[3] = { LT_V_NONE, LT_V_NONE, LT_V_NONE };

    if (g->nbar >= 24u || !room(g, 4u)) return;
    g->nbar++;

    if (k == 0u) { (void)emit(g, LT_IR_BAR, (uint32_t)LT_IT_NONE, a, 0u, 0); }
    else if (k >= 12u) {
        ty = TWBIT[rn(g, 4u)];
        a[0] = dst(g, ty);
        (void)emit(g, LT_IR_READEXEC, ty, a, 1u, 0);
    } else if (k == 1u) {
        ty = TWBIT[rn(g, 4u)];
        (void)un(g, LT_IR_BALLOT, ty, pick(g, (uint32_t)LT_IT_PRED));
    } else if (k < 4u) {
        (void)un(g, (k == 2u) ? LT_IR_VANY : LT_IR_VALL,
                 (uint32_t)LT_IT_PRED, pick(g, (uint32_t)LT_IT_PRED));
    } else if (k < 6u) {
        ty = TWBIT[rn(g, 4u)];
        a[1] = pick(g, ty);
        a[2] = pick(g, ty);
        a[0] = dst(g, ty);
        (void)emit(g, (k == 4u) ? LT_IR_SHUFFLE : LT_IR_READLANE, ty, a,
                   3u, 0);
    } else if (k == 6u) {
        ty = TWBIT[rn(g, 4u)];
        (void)un(g, LT_IR_READFRST, ty, pick(g, ty));
    } else if (k == 7u) {
        uint32_t p = rn(g, lt_ir_lprmn);

        ty = TWBIT[rn(g, 4u)];
        a[1] = pick(g, ty);
        a[2] = pick(g, ty);
        a[0] = dst(g, ty);
        (void)emit(g, LT_IR_LPERM, ty, a, 3u,
                   LT_LPPACK(p, rn(g, 0x1000000u)));
    } else {
        gred(g);
    }
}

/* ---- One operation ---- */

static void gop(fz_gen_t *g)
{
    switch (rn(g, 24u)) {
    case 0: case 1: case 2: case 3: case 4: gari(g); break;
    case 5: case 6: case 7: case 8: case 9: gbit(g); break;
    case 10: case 11: case 12: case 13: case 14: gflt(g); break;
    case 15: case 16: case 17: case 18: gmov(g); break;
    case 19: case 20: gmem(g); break;
    case 21: gatm(g); break;
    case 22: gmsc(g); break;
    default: glan(g); break;
    }
}

/* ---- Structure ---- */

static void gseq(fz_gen_t *g, uint32_t n)
{
    for (uint32_t i = 0; i < n && room(g, 12u); i++) gop(g);
}

static int32_t label(fz_gen_t *g)
{
    char     nm[LT_MAX_VNAME];
    uint32_t n;

    n = (uint32_t)snprintf(nm, sizeof nm, "l%u", g->nl++);
    return lt_bget(g->b, nm, n);
}

static int mark(fz_gen_t *g, int32_t l)
{
    if (l < 0 || (uint32_t)l >= g->b->nlbl) return 0;
    g->b->lbl[l].at = (int32_t)g->b->nins;
    return 1;
}

static void gbody(fz_gen_t *g, uint32_t n);

static void gif(fz_gen_t *g)
{
    int32_t lt, le, a[2];

    if (!room(g, 24u)) return;
    lt = label(g);
    le = label(g);
    if (lt < 0 || le < 0) return;

    a[0] = pick(g, (uint32_t)LT_IT_PRED);
    a[1] = lt;
    (void)emit(g, LT_IR_BRC, (uint32_t)LT_IT_PRED, a, 2u, 0);
    gbody(g, 1u + rn(g, 3u));
    a[0] = le;
    (void)emit(g, LT_IR_BR, (uint32_t)LT_IT_NONE, a, 1u, 0);
    (void)mark(g, lt);
    gbody(g, 1u + rn(g, 3u));
    (void)mark(g, le);
}

static void gloop(fz_gen_t *g)
{
    int32_t c, p, lt, a[3];
    int64_t trip = (int64_t)(1u + rn(g, FZ_TRIP));

    if (!room(g, 32u) || g->dep >= 2u) return;
    c = newv(g, (uint32_t)LT_IT_U32);
    if (konv(g, c, (uint32_t)LT_IT_U32, 0) == LT_V_NONE) return;
    g->v[c].frz = 1u;

    lt = label(g);
    if (lt < 0 || !mark(g, lt)) return;

    g->dep++;
    gbody(g, 1u + rn(g, 3u));
    g->dep--;

    a[0] = c;
    a[1] = c;
    a[2] = kon(g, (uint32_t)LT_IT_U32, 1);
    if (!emit(g, LT_IR_IADD, (uint32_t)LT_IT_U32, a, 3u, 0)) return;

    p = newv(g, (uint32_t)LT_IT_PRED);
    a[0] = p;
    a[1] = c;
    a[2] = kon(g, (uint32_t)LT_IT_U32, trip);
    if (!emit(g, LT_IR_CMP, (uint32_t)LT_IT_U32, a, 3u, (int64_t)LT_CM_LT))
        return;

    a[0] = p;
    a[1] = lt;
    (void)emit(g, LT_IR_BRC, (uint32_t)LT_IT_PRED, a, 2u, 0);
}

static void gmask(fz_gen_t *g)
{
    int32_t a[1];

    if (!room(g, 16u) || g->edep >= 4u) return;
    a[0] = LT_V_NONE;
    if (!emit(g, LT_IR_PUSHEXEC, (uint32_t)LT_IT_NONE, a, 0u, 0)) return;
    g->edep++;

    a[0] = pick(g, (uint32_t)LT_IT_PRED);
    (void)emit(g, LT_IR_ANDEXEC, (uint32_t)LT_IT_PRED, a, 1u, 0);
    if (rn(g, 4u) == 0u) {
        a[0] = LT_V_NONE;
        (void)emit(g, LT_IR_ALLEXEC, (uint32_t)LT_IT_NONE, a, 0u, 0);
        a[0] = pick(g, (uint32_t)LT_IT_PRED);
        (void)emit(g, LT_IR_ANDEXEC, (uint32_t)LT_IT_PRED, a, 1u, 0);
    }
    if (rn(g, 2u) == 0u) glan(g);
    gseq(g, 1u + rn(g, 4u));
    if (rn(g, 3u) == 0u) gmask(g);

    if (rn(g, 2u) == 0u) {
        a[0] = LT_V_NONE;
        (void)emit(g, LT_IR_ELSEEXEC, (uint32_t)LT_IT_NONE, a, 0u, 0);
        if (rn(g, 2u) == 0u) glan(g);
        gseq(g, 1u + rn(g, 3u));
        if (rn(g, 3u) == 0u) gmask(g);
    }

    a[0] = LT_V_NONE;
    (void)emit(g, LT_IR_POPEXEC, (uint32_t)LT_IT_NONE, a, 0u, 0);
    g->edep--;
}

static const uint8_t END[3] = { LT_IR_EXIT, LT_IR_RET, LT_IR_TRAP };

static void gskip(fz_gen_t *g)
{
    int32_t l, a[2];

    if (!room(g, 8u)) return;
    l = label(g);
    if (l < 0) return;

    a[0] = pick(g, (uint32_t)LT_IT_PRED);
    a[1] = l;
    (void)emit(g, (rn(g, 2u) == 0u) ? LT_IR_BRC : LT_IR_BRCU,
               (uint32_t)LT_IT_PRED, a, 2u, 0);
    (void)emit(g, END[rn(g, 3u)], (uint32_t)LT_IT_NONE, a, 0u, 0);
    (void)mark(g, l);
}

static void gbody(fz_gen_t *g, uint32_t n)
{
    for (uint32_t i = 0; i < n && room(g, 12u); i++) {
        switch (rn(g, 10u)) {
        case 0: case 1: gif(g); break;
        case 2: gloop(g); break;
        case 3: gskip(g); break;
        case 4: gmask(g); break;
        default: gseq(g, 1u + rn(g, 4u)); break;
        }
    }
}

/* ---- Prologue and epilogue ---- */

static int32_t parg(fz_gen_t *g, uint32_t k)
{
    int32_t a[2];

    a[1] = kon(g, (uint32_t)LT_IT_U32, (int64_t)k);
    a[0] = newv(g, (uint32_t)LT_IT_U64);
    if (a[0] == LT_V_NONE || a[1] == LT_V_NONE) return LT_V_NONE;
    g->v[a[1]].frz = 1u;
    if (!emit(g, LT_IR_ARG, (uint32_t)LT_IT_U64, a, 2u, 0)) return LT_V_NONE;
    g->v[a[0]].ptr = 1u;
    g->v[a[0]].frz = 1u;
    return a[0];
}

static void gtail(fz_gen_t *g)
{
    int32_t  base;
    int32_t  a[3] = { LT_V_NONE, LT_V_NONE, LT_V_NONE };
    uint32_t n = 0u, put = 0u;

    g->cap  = FZ_MAXI + 5u * FZ_KEEP + 16u;
    g->vcap = FZ_MAXV;
    a[0] = newv(g, (uint32_t)LT_IT_U64);
    if (!emit(g, LT_IR_SREG, (uint32_t)LT_IT_U64, a, 1u,
              (int64_t)LT_SR_LID_X)) return;
    base = bin(g, LT_IR_IMUL, (uint32_t)LT_IT_U64, a[0],
               kon(g, (uint32_t)LT_IT_U64, (int64_t)(FZ_KEEP * 8u)));
    if (base == LT_V_NONE) return;
    g->v[base].frz = 1u;

    for (uint32_t i = 0; i < g->nv && put < FZ_KEEP; i++) {
        if (g->v[i].ptr != 0u || g->v[i].def == 0u) continue;
        if (lt_itcls(g->v[i].ty) == LT_TC_FLOAT) continue;
        if ((n++ % 3u) != 0u && g->nv > 3u * FZ_KEEP) continue;
        a[0] = g->pout;
        a[1] = bin(g, LT_IR_IADD, (uint32_t)LT_IT_U64, base,
                   kon(g, (uint32_t)LT_IT_U64, (int64_t)(put * 8u)));
        a[2] = (int32_t)i;
        if (!emit(g, LT_IR_STORE, (uint32_t)LT_IT_B64, a, 3u, 0)) break;
        put++;
    }
    (void)emit(g, LT_IR_EXIT, (uint32_t)LT_IT_NONE, a, 0u, 0);
}

/* ---- Entry ---- */

uint32_t
fz_nbar(const lt_blk_t *b)
{
    uint32_t n = 0u;

    assert(b != NULL);
    assert(b->nins <= LT_MAX_BINS);

    for (uint32_t i = 0; i < b->nins; i++) {
        uint32_t op = b->ins[i].op;

        if (op == (uint32_t)LT_IR_BAR || lt_ir_ops[op].cls == LT_IC_LANE) n++;
    }
    return n;
}

int
fz_gen(fz_gen_t *g, lt_blk_t *b, fz_cov_t *c, uint64_t sd, uint32_t pin)
{
    assert(g != NULL && b != NULL && c != NULL);
    assert(FZ_KEEP * 8u * FZ_LANE <= FZ_OUT);

    memset(g, 0, sizeof *g);
    g->b    = b;
    g->cv   = c;
    g->s    = sd;
    g->cap  = FZ_MAXI;
    g->vcap = FZ_MAXV - FZ_ROOM;
    g->pin  = pin;

    lt_bini(b);
    b->wave = 1u << rn(g, 7u);
    g->pmem = parg(g, 0u);
    g->pout = parg(g, 1u);
    g->pshm = kon(g, (uint32_t)LT_IT_U64, 0);
    if (g->pmem == LT_V_NONE || g->pout == LT_V_NONE
        || g->pshm == LT_V_NONE) return 0;
    g->v[g->pshm].ptr = 1u;
    g->v[g->pshm].frz = 1u;

    for (uint32_t i = 0; i < 16u; i++)
        (void)kon(g, TANY[i], kval(g, TANY[i]));
    (void)kon(g, (uint32_t)LT_IT_PRED, 1);

    gbody(g, 6u + rn(g, 10u));
    gtail(g);

    b->smem = FZ_SHM;
    c->blk++;
    return lt_bfix(b) == LT_OK && g->nv <= FZ_MAXV;
}
