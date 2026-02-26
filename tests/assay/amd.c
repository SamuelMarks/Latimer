/*
 * amd.c — emit two blocks using every encoding path, for amd.sh to
 * disassemble with llvm-mc and check against amd.want.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_why.h"
#include "lt_amd.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static lt_blk_t  B;
static lt_amod_t A;

static int32_t kon(int64_t v, lt_itype_t t)
{
    int32_t d = lt_bval(&B);

    if (lt_bemit(&B, LT_IR_CONST, t, &d, 1u, v, 0u) != LT_OK) exit(2);
    return d;
}

static int32_t un(uint32_t op, lt_itype_t t, int32_t s, int64_t im)
{
    int32_t a[2];

    a[0] = lt_bval(&B);
    a[1] = s;
    if (lt_bemit(&B, op, t, a, (s == LT_V_NONE) ? 1u : 2u, im, 0u) != LT_OK)
        exit(3);
    return a[0];
}

static int32_t bin(uint32_t op, lt_itype_t t, int32_t p, int32_t q, int64_t im)
{
    int32_t a[3];

    a[0] = lt_bval(&B);
    a[1] = p;
    a[2] = q;
    if (lt_bemit(&B, op, t, a, 3u, im, 0u) != LT_OK) exit(4);
    return a[0];
}

static int32_t tri(uint32_t op, lt_itype_t t, int32_t p, int32_t q, int32_t r)
{
    int32_t a[4];

    a[0] = lt_bval(&B);
    a[1] = p;
    a[2] = q;
    a[3] = r;
    if (lt_bemit(&B, op, t, a, 4u, 0, 0u) != LT_OK) exit(5);
    return a[0];
}

static void sink(uint32_t op, lt_itype_t t, int32_t p, int32_t q, int32_t r)
{
    int32_t a[3];

    a[0] = p;
    a[1] = q;
    a[2] = r;
    if (lt_bemit(&B, op, t, a, 3u, 0, 0u) != LT_OK) exit(6);
}

static void nil(uint32_t op)
{
    if (lt_bemit(&B, op, LT_IT_NONE, NULL, 0u, 0, 0u) != LT_OK) exit(7);
}

static void ints(int32_t i, int32_t j, int32_t o, int32_t q)
{
    (void)bin(LT_IR_IADD,  LT_IT_U32, i, j, 0);
    (void)bin(LT_IR_ISUB,  LT_IT_U32, i, j, 0);
    (void)bin(LT_IR_IMUL,  LT_IT_U32, i, j, 0);
    (void)bin(LT_IR_IMUL,  LT_IT_U64, o, o, 0);
    (void)bin(LT_IR_IMULH, LT_IT_U32, i, j, 0);
    (void)bin(LT_IR_IMULH, LT_IT_I32, i, j, 0);
    (void)bin(LT_IR_IMULH, LT_IT_I64, o, o, 0);
    (void)bin(LT_IR_IDIV,  LT_IT_I64, o, o, 0);
    (void)bin(LT_IR_IREM,  LT_IT_U64, o, o, 0);
    (void)bin(LT_IR_IDIV,  LT_IT_I32, i, j, 0);
    (void)bin(LT_IR_IREM,  LT_IT_U32, i, j, 0);
    (void)un (LT_IR_INEG,  LT_IT_I32, i, 0);
    (void)un (LT_IR_INEG,  LT_IT_I64, o, 0);
    (void)un (LT_IR_BNOT,  LT_IT_B64, o, 0);
    (void)bin(LT_IR_BAND,  LT_IT_B32, i, j, 0);
    (void)bin(LT_IR_BOR,   LT_IT_B32, i, j, 0);
    (void)bin(LT_IR_BXOR,  LT_IT_B32, i, j, 0);
    (void)bin(LT_IR_BSHL,  LT_IT_B32, i, j, 0);
    (void)bin(LT_IR_BSHR,  LT_IT_U32, i, j, 0);
    (void)bin(LT_IR_BSAR,  LT_IT_I32, i, j, 0);
    (void)bin(LT_IR_BSHL,  LT_IT_B64, o, i, 0);
    (void)bin(LT_IR_BSAR,  LT_IT_I64, o, i, 0);
    (void)bin(LT_IR_IMIN,  LT_IT_I32, i, j, 0);
    (void)bin(LT_IR_IMAX,  LT_IT_U32, i, j, 0);
    (void)tri(LT_IR_SEL,   LT_IT_I32, i, j, q);
    (void)bin(LT_IR_IADD,  LT_IT_U64, o, o, 0);
    (void)bin(LT_IR_ISUB,  LT_IT_I8,  i, j, 0);
    (void)bin(LT_IR_IADD,  LT_IT_U16, i, j, 0);
    (void)un (LT_IR_BPOPC, LT_IT_B32, i, 0);
    (void)un (LT_IR_BCLZ,  LT_IT_B32, i, 0);
    (void)un (LT_IR_BBREV, LT_IT_B32, i, 0);
    (void)tri(LT_IR_BPERM, LT_IT_B32, i, j, i);
    (void)un (LT_IR_BNOT,  LT_IT_PRED, q, 0);
}

static void cmps(int32_t i, int32_t f, int32_t g, int32_t o)
{
    (void)bin(LT_IR_CMP, LT_IT_I32, i, i, (int64_t)LT_CM_LT);
    (void)bin(LT_IR_CMP, LT_IT_U32, i, i, (int64_t)LT_CM_GE);
    (void)bin(LT_IR_CMP, LT_IT_I64, o, o, (int64_t)LT_CM_NE);
    (void)bin(LT_IR_CMP, LT_IT_U64, o, o, (int64_t)LT_CM_EQ);
    (void)bin(LT_IR_CMP, LT_IT_F32, f, f, (int64_t)LT_CM_LT);
    (void)bin(LT_IR_CMP, LT_IT_F64, g, g, (int64_t)LT_CM_GT);
    (void)bin(LT_IR_CMP, LT_IT_F32, f, f, (int64_t)LT_CM_LTU);
    (void)bin(LT_IR_CMP, LT_IT_F32, f, f, (int64_t)LT_CM_NEU);
    (void)bin(LT_IR_CMP, LT_IT_F32, f, f, (int64_t)LT_CM_NAN);
    (void)bin(LT_IR_CMP, LT_IT_F64, g, g, (int64_t)LT_CM_NUM);
}

static void flts(int32_t i, int32_t f, int32_t g)
{
    (void)bin(LT_IR_FADD, LT_IT_F32, f, f, 0);
    (void)bin(LT_IR_FADD, LT_IT_F64, g, g, 0);
    (void)bin(LT_IR_FSUB, LT_IT_F32, f, f, 0);
    (void)bin(LT_IR_FSUB, LT_IT_F64, g, g, 0);
    (void)bin(LT_IR_FMUL, LT_IT_F32, f, f, 0);
    (void)bin(LT_IR_FMUL, LT_IT_F64, g, g, 0);
    (void)bin(LT_IR_FDIV, LT_IT_F32, f, f, 0);
    (void)bin(LT_IR_FDIV, LT_IT_F64, g, g, 0);
    (void)bin(LT_IR_FMIN, LT_IT_F32, f, f, 0);
    (void)bin(LT_IR_FMAX, LT_IT_F64, g, g, 0);
    (void)un (LT_IR_FSQRT, LT_IT_F64, g, 0);
    (void)un (LT_IR_FNEG,  LT_IT_F32, f, 0);
    (void)un (LT_IR_FABS,  LT_IT_F32, f, 0);
    (void)un (LT_IR_FRCP,  LT_IT_F32, f, 0);
    (void)tri(LT_IR_FMA,   LT_IT_F32, f, f, f);
    (void)tri(LT_IR_FMA,   LT_IT_F64, g, g, g);
    (void)un (LT_IR_FFLOOR, LT_IT_F32, f, 0);
    (void)un (LT_IR_FCEIL,  LT_IT_F64, g, 0);
    (void)un (LT_IR_FROUND, LT_IT_F32, f, 0);
    (void)un (LT_IR_FTRUNC, LT_IT_F32, f, 0);
    (void)un (LT_IR_FTRUNC, LT_IT_F64, g, 0);
    (void)un (LT_IR_FFTZ,   LT_IT_F32, f, 0);
    (void)un (LT_IR_FFTZ,   LT_IT_F64, g, 0);
    (void)un (LT_IR_FLOG2, LT_IT_F32, f, 0);
    (void)un (LT_IR_FEXP2, LT_IT_F32, f, 0);
    (void)un (LT_IR_FSIN,  LT_IT_F32, f, 0);
    (void)un (LT_IR_FCOS,  LT_IT_F32, f, 0);
    (void)un (LT_IR_CVT, LT_IT_F64, f, LT_CPACK(LT_RM_RNE, LT_IT_F32));
    (void)un (LT_IR_CVT, LT_IT_F32, g, LT_CPACK(LT_RM_RNE, LT_IT_F64));
    (void)un (LT_IR_CVT, LT_IT_F32, i, LT_CPACK(LT_RM_RNE, LT_IT_I32));
    (void)un (LT_IR_CVT, LT_IT_I32, f, LT_CPACK(LT_RM_RNE, LT_IT_F32));
    (void)un (LT_IR_CVT, LT_IT_I64, i, LT_CPACK(LT_RM_RNE, LT_IT_I32));
    (void)un (LT_IR_CVT, LT_IT_U8,  i, LT_CPACK(LT_RM_RNE, LT_IT_I32));
    (void)un (LT_IR_CVT, LT_IT_F64, i, LT_CPACK(LT_RM_RNE, LT_IT_I32));
    (void)un (LT_IR_CVT, LT_IT_U32, g, LT_CPACK(LT_RM_RNE, LT_IT_F64));
    (void)un (LT_IR_FSAT, LT_IT_F32, f, 0);
    (void)un (LT_IR_FSAT, LT_IT_F64, g, 0);
    (void)un (LT_IR_FFREXPM, LT_IT_F32, f, 0);
    (void)un (LT_IR_FFREXPM, LT_IT_F64, g, 0);
    (void)un (LT_IR_FFREXPE, LT_IT_F32, f, 0);
    (void)un (LT_IR_FFREXPE, LT_IT_F64, g, 0);
    (void)bin(LT_IR_FLDEXP,  LT_IT_F32, f, i, 0);
    (void)bin(LT_IR_FLDEXP,  LT_IT_F64, g, i, 0);
}

static void rnds(int32_t i, int32_t f, int32_t g)
{
    for (int64_t m = 1; m < (int64_t)LT_RM_COUNT; m++) {
        (void)bin(LT_IR_FADD, LT_IT_F32, f, f, m);
        (void)bin(LT_IR_FSUB, LT_IT_F64, g, g, m);
        (void)bin(LT_IR_FMUL, LT_IT_F32, f, f, m);
        (void)un (LT_IR_CVT,  LT_IT_F32, i, LT_CPACK(m, LT_IT_I32));
        (void)un (LT_IR_CVT,  LT_IT_F32, g, LT_CPACK(m, LT_IT_F64));
        (void)un (LT_IR_CVT,  LT_IT_F64, f, LT_CPACK(m, LT_IT_F32));
    }
}

static void halfs(int32_t i, int32_t f, int32_t h, int32_t e)
{
    (void)bin(LT_IR_FADD,  LT_IT_F16,  h, h, 0);
    (void)bin(LT_IR_FDIV,  LT_IT_F16,  h, h, 0);
    (void)tri(LT_IR_FMA,   LT_IT_F16,  h, h, h);
    (void)un (LT_IR_FSQRT, LT_IT_F16,  h, 0);
    (void)un (LT_IR_FNEG,  LT_IT_F16,  h, 0);
    (void)un (LT_IR_FFTZ,  LT_IT_F16,  h, 0);
    (void)bin(LT_IR_CMP,   LT_IT_F16,  h, h, (int64_t)LT_CM_LT);
    (void)un (LT_IR_CVT,   LT_IT_F32,  h, LT_CPACK(LT_RM_RNE, LT_IT_F16));
    (void)un (LT_IR_CVT,   LT_IT_F16,  f, LT_CPACK(LT_RM_RNE, LT_IT_F32));
    (void)un (LT_IR_CVT,   LT_IT_F16,  i, LT_CPACK(LT_RM_RNE, LT_IT_I32));
    (void)un (LT_IR_CVT,   LT_IT_I32,  h, LT_CPACK(LT_RM_RNE, LT_IT_F16));
    (void)bin(LT_IR_FMUL,  LT_IT_BF16, e, e, 0);
    (void)un (LT_IR_FABS,  LT_IT_BF16, e, 0);
    (void)un (LT_IR_CVT,   LT_IT_BF16, f, LT_CPACK(LT_RM_RNE, LT_IT_F32));
}

static void mems(int32_t i, int32_t p, int32_t o)
{
    int32_t a[5];

    (void)bin(LT_IR_LOAD, LT_IT_U8,  p, o, 0);
    (void)bin(LT_IR_LOAD, LT_IT_I8,  p, o, 0);
    (void)bin(LT_IR_LOAD, LT_IT_U16, p, o, 0);
    (void)bin(LT_IR_LOAD, LT_IT_I16, p, o, 0);
    (void)bin(LT_IR_LOAD, LT_IT_I32, p, o, 0);
    (void)bin(LT_IR_LOAD, LT_IT_U64, p, o, 0);
    sink(LT_IR_STORE, LT_IT_I32, p, o, i);
    sink(LT_IR_STORE, LT_IT_U64, p, o, o);
    sink(LT_IR_STORE, LT_IT_U16, p, o, i);
    sink(LT_IR_STORE, LT_IT_U8,  p, o, i);
    (void)tri(LT_IR_ATOMADD, LT_IT_U32, p, o, i);
    (void)tri(LT_IR_ATOMXCH, LT_IT_U32, p, o, i);
    (void)tri(LT_IR_ATOMAND, LT_IT_U32, p, o, i);
    (void)tri(LT_IR_ATOMMIN, LT_IT_I32, p, o, i);
    (void)tri(LT_IR_ATOMMAX, LT_IT_U64, p, o, o);
    a[0] = lt_bval(&B); a[1] = p; a[2] = o; a[3] = i; a[4] = i;
    if (lt_bemit(&B, LT_IR_ATOMCAS, LT_IT_U32, a, 5u, 0, 0u) != LT_OK) exit(9);
    (void)bin(LT_IR_SLOAD, LT_IT_I32, o, o, 0);
    (void)bin(LT_IR_SLOAD, LT_IT_U64, o, o, 0);
    sink(LT_IR_SSTORE, LT_IT_I32, o, o, i);
    sink(LT_IR_SSTORE, LT_IT_U8, o, o, i);
    nil(LT_IR_BAR);
    if (lt_bemit(&B, LT_IR_FENCE, LT_IT_NONE, NULL, 0u,
                 LT_MPACK(LT_MO_ACQREL, LT_MS_AGENT), 0u) != LT_OK) exit(7);
}

static void lprm(int32_t s, int32_t f, uint32_t id, uint32_t pr)
{
    (void)bin(LT_IR_LPERM, LT_IT_U32, s, f,
              (int64_t)id | ((int64_t)pr << 8));
}

static void lanes(int32_t i, int32_t j, int32_t o, int32_t q)
{
    (void)un(LT_IR_SREG, LT_IT_U32, LT_V_NONE, LT_SR_LID_X);
    (void)un(LT_IR_SREG, LT_IT_U32, LT_V_NONE, LT_SR_LID_Y);
    (void)un(LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_GID_X);
    (void)un(LT_IR_SREG, LT_IT_U32, LT_V_NONE, LT_SR_LSZ_X);
    (void)un(LT_IR_SREG, LT_IT_U32, LT_V_NONE, LT_SR_LSZ_Y);
    (void)un(LT_IR_SREG, LT_IT_U32, LT_V_NONE, LT_SR_GSZ_Z);
    (void)un(LT_IR_SREG, LT_IT_U32, LT_V_NONE, LT_SR_LANE);
    (void)un(LT_IR_BALLOT, LT_IT_U64, q, 0);
    (void)un(LT_IR_VANY, LT_IT_PRED, q, 0);
    (void)un(LT_IR_VALL, LT_IT_PRED, q, 0);
    (void)bin(LT_IR_SHUFFLE, LT_IT_B32, i, j, 0);
    (void)bin(LT_IR_READLANE, LT_IT_B32, i, j, 0);
    (void)un(LT_IR_REDADD, LT_IT_U32, i, 0);
    (void)un(LT_IR_REDMIN, LT_IT_I32, i, 0);
    (void)un(LT_IR_REDMAX, LT_IT_I32, i, 0);
    (void)un(LT_IR_REDMIN, LT_IT_U32, i, 0);
    (void)un(LT_IR_REDMAX, LT_IT_U32, i, 0);
    (void)un(LT_IR_REDAND, LT_IT_B32, i, 0);
    (void)un(LT_IR_REDOR,  LT_IT_B32, i, 0);
    (void)un(LT_IR_REDXOR, LT_IT_B32, i, 0);
    (void)un(LT_IR_REDADD, LT_IT_U64, o, 0);
    (void)un(LT_IR_REDAND, LT_IT_B64, o, 0);
    (void)un(LT_IR_REDMIN, LT_IT_I64, o, 0);
    lprm(i, j, LT_LP_QUAD, 0x1Bu);
    lprm(i, j, LT_LP_ROWSHR, 2u);
    lprm(i, j, LT_LP_ROWMIR, 0u);
    lprm(i, j, LT_LP_ROWXMSK, 5u);
    lprm(i, j, LT_LP_WVROR, 1u);
    lprm(i, j, LT_LP_BCAST15, 0u);
    (void)un(LT_IR_READEXEC, LT_IT_B32, LT_V_NONE, 0);
    (void)un(LT_IR_READEXEC, LT_IT_B64, LT_V_NONE, 0);
    nil(LT_IR_PUSHEXEC);
    if (lt_bemit(&B, LT_IR_ANDEXEC, LT_IT_PRED, &q, 1u, 0, 0u) != LT_OK) exit(10);
    nil(LT_IR_ELSEEXEC);
    nil(LT_IR_POPEXEC);
}

static int32_t mopr(uint32_t n, uint32_t ty)
{
    uint32_t r = lt_mrun(n, ty);
    int32_t  f = 0;

    if (r == 1u)
        return kon(1, (n * lt_itbits(ty) > 32u) ? LT_IT_B64 : LT_IT_B32);
    for (uint32_t k = 0; k < r; k++) {
        int32_t v = kon(1, LT_IT_B64);

        if (k == 0u) f = v;
    }
    return f;
}

static void mtxs(uint32_t wv)
{
    static const uint32_t s64[8] = {
        (uint32_t)LT_MX_M16N16K4F32,   (uint32_t)LT_MX_M32N32K2F32,
        (uint32_t)LT_MX_M16N16K16F16,  (uint32_t)LT_MX_M32N32K8F16,
        (uint32_t)LT_MX_M16N16K16BF16, (uint32_t)LT_MX_M32N32K8BF16,
        (uint32_t)LT_MX_M16N16K32I8,   (uint32_t)LT_MX_M32N32K16I8
    };
    static const uint32_t s32[3] = {
        (uint32_t)LT_MX_M16N16K16F16R32, (uint32_t)LT_MX_M16N16K16BF16R32,
        (uint32_t)LT_MX_M16N16K16I8R32
    };
    const uint32_t *sh = (wv == 32u) ? s32 : s64;
    uint32_t        ns = (wv == 32u) ? 3u : 8u;
    int32_t         c[16];

    for (uint32_t s = 0; s < ns; s++) {
        const lt_mtx_t *y = &lt_ir_mtx[sh[s]];
        lt_itype_t      t = (lt_itype_t)y->tc;
        int32_t         a[4];
        int32_t         u = mopr(y->na, y->ta);
        int32_t         v = mopr(y->nb, y->tb);

        for (uint32_t e = 0; e < y->nd; e++) c[e] = kon(0, t);
        for (uint32_t e = 0; e < y->nd; e++) {
            a[0] = lt_bval(&B);
            a[1] = u;
            a[2] = v;
            a[3] = c[e];
            if (lt_bemit(&B, LT_IR_MATMUL, t, a, 4u,
                         LT_MMPACK(sh[s], e), 0u) != LT_OK) exit(14);
        }
    }
    nil(LT_IR_EXIT);
}

static void flow(int32_t q)
{
    int32_t e = lt_bget(&B, "$e", 2u);
    int32_t l = lt_bget(&B, "$l", 2u);
    int32_t f = lt_bget(&B, "$f", 2u);
    int32_t a[2];

    if (lt_bemit(&B, LT_IR_BR, LT_IT_NONE, &e, 1u, 0, 0u) != LT_OK) exit(11);
    if (lt_bmark(&B, "$e", 2u) != LT_OK) exit(12);
    a[0] = q; a[1] = f;
    if (lt_bemit(&B, LT_IR_BRC, LT_IT_PRED, a, 2u, 0, 0u) != LT_OK) exit(13);
    if (lt_bmark(&B, "$l", 2u) != LT_OK) exit(12);
    a[1] = l;
    if (lt_bemit(&B, LT_IR_BRC, LT_IT_PRED, a, 2u, 0, 0u) != LT_OK) exit(13);
    if (lt_bmark(&B, "$f", 2u) != LT_OK) exit(12);
    nil(LT_IR_EXIT);
}

static void block(int kind, uint32_t wv)
{
    int32_t i, j, f, g, p, o, q, h, e;

    lt_bini(&B);
    B.wave = wv;
    if (kind == 2) { mtxs(wv); return; }
    i = kon(7, LT_IT_I32);
    j = kon(3, LT_IT_I32);
    f = kon(0x40400000, LT_IT_F32);
    g = kon(0x4010000000000000LL, LT_IT_F64);
    p = un(LT_IR_ARG, LT_IT_U64, kon(0, LT_IT_U32), 0);
    o = kon(0, LT_IT_U64);
    q = kon(1, LT_IT_PRED);
    h = kon(0x3C00, LT_IT_F16);
    e = kon(0x3F80, LT_IT_BF16);
    if (kind == 1) {
        o = un(LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LMEM);
        B.lmem = 16u;
        mems(i, p, o);
        (void)bin(LT_IR_LLOAD, LT_IT_I32, o, o, 0);
        (void)bin(LT_IR_LLOAD, LT_IT_U64, o, o, 0);
        sink(LT_IR_LSTORE, LT_IT_I32, o, o, i);
        sink(LT_IR_LSTORE, LT_IT_U8, o, o, i);
        nil(LT_IR_EXIT);
        return;
    }
    ints(i, j, o, q);
    cmps(i, f, g, o);
    flts(i, f, g);
    rnds(i, f, g);
    halfs(i, f, h, e);
    mems(i, p, o);
    lanes(i, j, o, q);
    flow(q);
}

int
main(int argc, char **argv)
{
    FILE     *out;
    lt_gtgt_t t;

    if (argc < 3) { fprintf(stderr, "amd: need a target and an output path\n"); return 1; }
    if (strcmp(argv[1], "gfx942") == 0)       t = LT_G_GFX942;
    else if (strcmp(argv[1], "gfx1100") == 0) t = LT_G_GFX1100;
    else { fprintf(stderr, "amd: unknown target %s\n", argv[1]); return 1; }

    out = fopen(argv[2], "wb");
    if (out == NULL) return 1;

    for (int k = 0; k < 3; k++) {
        block(k, (t == LT_G_GFX942) ? 64u : 32u);
        lt_aini(&A, t);
        if (lt_aemit(&A, &B) != LT_OK) {
            fprintf(stderr, "amd: emit failed on block %d, %u errors\n", k, A.nerr);
            lt_wdump(stderr);
            return 1;
        }
        (void)fwrite(A.code, 1, A.clen, out);
        printf("amd: %s block %d, %u operations, %u bytes\n", argv[1], k, B.nins, A.clen);
    }
    (void)fclose(out);
    return 0;
}
