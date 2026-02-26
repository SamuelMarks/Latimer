/*
 * a64.c, emit one block using every encoding path, for a64.sh to
 * disassemble and check against a64.want.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_sve.h"
#include <stdio.h>
#include <stdlib.h>

static lt_blk_t  B;
static lt_smod_t S;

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

static void ints(int32_t i, int32_t j)
{
    (void)bin(LT_IR_IADD,  LT_IT_U32, i, j, 0);
    (void)bin(LT_IR_ISUB,  LT_IT_U32, i, j, 0);
    (void)bin(LT_IR_IMUL,  LT_IT_U64, i, j, 0);
    (void)bin(LT_IR_IMULH, LT_IT_U64, i, j, 0);
    (void)bin(LT_IR_IMULH, LT_IT_I64, i, j, 0);
    (void)bin(LT_IR_IDIV,  LT_IT_I32, i, j, 0);
    (void)bin(LT_IR_IREM,  LT_IT_U32, i, j, 0);
    (void)un (LT_IR_INEG,  LT_IT_I64, i, 0);
    (void)un (LT_IR_BNOT,  LT_IT_B64, i, 0);
    (void)bin(LT_IR_BAND,  LT_IT_B32, i, j, 0);
    (void)bin(LT_IR_BOR,   LT_IT_B32, i, j, 0);
    (void)bin(LT_IR_BXOR,  LT_IT_B32, i, j, 0);
    (void)bin(LT_IR_BSHL,  LT_IT_B32, i, j, 0);
    (void)bin(LT_IR_BSHR,  LT_IT_U32, i, j, 0);
    (void)bin(LT_IR_BSAR,  LT_IT_I32, i, j, 0);
    (void)bin(LT_IR_IMIN,  LT_IT_I32, i, j, 0);
    (void)bin(LT_IR_IMAX,  LT_IT_U32, i, j, 0);
    (void)tri(LT_IR_SEL,   LT_IT_I32, i, j, i);
    (void)bin(LT_IR_CMP, LT_IT_I32, i, j, (int64_t)LT_CM_LT);
    (void)bin(LT_IR_CMP, LT_IT_U32, i, j, (int64_t)LT_CM_LT);
}

static void flts(int32_t i, int32_t f, int32_t g)
{
    (void)bin(LT_IR_CMP, LT_IT_F32, f, f, (int64_t)LT_CM_LT);
    (void)bin(LT_IR_CMP, LT_IT_F64, g, g, (int64_t)LT_CM_GT);
    (void)bin(LT_IR_CMP, LT_IT_F32, f, f, (int64_t)LT_CM_NE);
    (void)bin(LT_IR_CMP, LT_IT_F32, f, f, (int64_t)LT_CM_LTU);
    (void)bin(LT_IR_CMP, LT_IT_F32, f, f, (int64_t)LT_CM_EQU);
    (void)bin(LT_IR_CMP, LT_IT_F32, f, f, (int64_t)LT_CM_NAN);

    (void)bin(LT_IR_FADD, LT_IT_F32, f, f, 0);
    (void)bin(LT_IR_FADD, LT_IT_F64, g, g, 0);
    (void)bin(LT_IR_FSUB, LT_IT_F32, f, f, 0);
    (void)bin(LT_IR_FMUL, LT_IT_F32, f, f, 0);
    (void)bin(LT_IR_FDIV, LT_IT_F64, g, g, 0);
    (void)bin(LT_IR_FMIN, LT_IT_F32, f, f, 0);
    (void)bin(LT_IR_FMAX, LT_IT_F32, f, f, 0);
    (void)un (LT_IR_FSQRT, LT_IT_F64, g, 0);
    (void)un (LT_IR_FNEG,  LT_IT_F32, f, 0);
    (void)un (LT_IR_FABS,  LT_IT_F32, f, 0);
    (void)un (LT_IR_FRCP,  LT_IT_F32, f, 0);
    (void)tri(LT_IR_FMA,   LT_IT_F32, f, f, f);

    (void)un(LT_IR_CVT, LT_IT_F64, f, LT_CPACK(LT_RM_RNE, LT_IT_F32));
    (void)un(LT_IR_CVT, LT_IT_F32, g, LT_CPACK(LT_RM_RNE, LT_IT_F64));
    (void)un(LT_IR_CVT, LT_IT_F32, i, LT_CPACK(LT_RM_RNE, LT_IT_I32));
    (void)un(LT_IR_CVT, LT_IT_F64, un(LT_IR_MOV, LT_IT_U32, i, 0),
             LT_CPACK(LT_RM_RNE, LT_IT_U32));
    (void)un(LT_IR_CVT, LT_IT_I32, f, LT_CPACK(LT_RM_RNE, LT_IT_F32));
    (void)un(LT_IR_CVT, LT_IT_U64, g, LT_CPACK(LT_RM_RNE, LT_IT_F64));
}

static void mems(int32_t i, int32_t j, int32_t p, int32_t o)
{
    int32_t st[3];
    int32_t a[5];

    (void)bin(LT_IR_LOAD, LT_IT_U8, p, o, 0);
    (void)bin(LT_IR_LOAD, LT_IT_I16, p, o, 0);
    (void)bin(LT_IR_LOAD, LT_IT_U64, p, o, 0);
    st[0] = p; st[1] = o; st[2] = i;
    if (lt_bemit(&B, LT_IR_STORE, LT_IT_B16, st, 3u, 0, 0u) != LT_OK) exit(9);
    if (lt_bemit(&B, LT_IR_STORE, LT_IT_B32, st, 3u, 0, 0u) != LT_OK) exit(9);

    (void)tri(LT_IR_ATOMADD, LT_IT_U32, p, o, i);
    (void)tri(LT_IR_ATOMXCH, LT_IT_U64, p, o, i);
    (void)tri(LT_IR_ATOMAND, LT_IT_U32, p, o, i);
    (void)tri(LT_IR_ATOMMIN, LT_IT_I32, p, o, i);
    a[0] = lt_bval(&B);
    a[1] = p;
    a[2] = o;
    a[3] = i;
    a[4] = j;
    if (lt_bemit(&B, LT_IR_ATOMCAS, LT_IT_U32, a, 5u, 0, 0u) != LT_OK) exit(9);
}

static void votes(int32_t i, int32_t j)
{
    (void)un (LT_IR_READEXEC, LT_IT_U32, LT_V_NONE, 0);
    (void)un (LT_IR_BALLOT,   LT_IT_U32, i, 0);
    (void)un (LT_IR_VANY,     LT_IT_U32, i, 0);
    (void)un (LT_IR_VALL,     LT_IT_U32, i, 0);
    (void)bin(LT_IR_SHUFFLE,  LT_IT_U32, i, j, 0);
    (void)bin(LT_IR_READLANE, LT_IT_U32, i, j, 0);
    (void)un (LT_IR_REDADD, LT_IT_U32, i, 0);
    (void)un (LT_IR_REDMIN, LT_IT_I32, i, 0);
    (void)un (LT_IR_REDMAX, LT_IT_U32, i, 0);
    (void)un (LT_IR_REDAND, LT_IT_B32, i, 0);
    (void)un (LT_IR_REDOR,  LT_IT_B32, i, 0);
    (void)un (LT_IR_REDXOR, LT_IT_B64, i, 0);

    if (lt_bemit(&B, LT_IR_PUSHEXEC, LT_IT_NONE, NULL, 0u, 0, 0u) != LT_OK)
        exit(20);
    if (lt_bemit(&B, LT_IR_ANDEXEC, LT_IT_PRED, &i, 1u, 0, 0u) != LT_OK)
        exit(21);
    if (lt_bemit(&B, LT_IR_ELSEEXEC, LT_IT_NONE, NULL, 0u, 0, 0u) != LT_OK)
        exit(22);
    if (lt_bemit(&B, LT_IR_POPEXEC, LT_IT_NONE, NULL, 0u, 0, 0u) != LT_OK)
        exit(23);
}

int
main(int argc, char **argv)
{
    int32_t i, j, f, g, p, o, lb;
    FILE   *out;

    lt_bini(&B);
    B.wave = 32u;

    i = kon(7, LT_IT_I32);
    j = kon(3, LT_IT_I32);
    f = kon(0x40400000, LT_IT_F32);
    g = kon(0x4010000000000000LL, LT_IT_F64);
    p = un(LT_IR_ARG, LT_IT_U64, kon(0, LT_IT_U32), 0);
    o = kon(0, LT_IT_U64);

    ints(i, j);
    flts(i, f, g);
    mems(i, j, p, o);

    (void)un(LT_IR_BPOPC, LT_IT_B32, i, 0);
    (void)un(LT_IR_BCLZ,  LT_IT_B32, i, 0);
    (void)un(LT_IR_BBREV, LT_IT_B64, i, 0);
    (void)tri(LT_IR_BPERM, LT_IT_B32, i, j, i);
    (void)un(LT_IR_FFLOOR, LT_IT_F32, f, 0);
    (void)un(LT_IR_FCEIL,  LT_IT_F32, f, 0);
    (void)un(LT_IR_FROUND, LT_IT_F64, g, 0);
    (void)un(LT_IR_FTRUNC, LT_IT_F32, f, 0);
    (void)un(LT_IR_FFTZ,   LT_IT_F32, f, 0);
    (void)un(LT_IR_FLOG2, LT_IT_F32, f, 0);
    (void)un (LT_IR_FSAT, LT_IT_F32, f, 0);
    (void)un (LT_IR_FSAT, LT_IT_F64, g, 0);
    (void)un (LT_IR_FFREXPM, LT_IT_F32, f, 0);
    (void)un (LT_IR_FFREXPM, LT_IT_F64, g, 0);
    (void)un (LT_IR_FFREXPE, LT_IT_F32, f, 0);
    (void)un (LT_IR_FFREXPE, LT_IT_F64, g, 0);
    (void)bin(LT_IR_FLDEXP,  LT_IT_F32, f, i, 0);
    (void)bin(LT_IR_FLDEXP,  LT_IT_F64, g, i, 0);

    votes(i, j);

    {
        int32_t h = kon(0x3C00, LT_IT_F16);
        int32_t v = kon(0x3F80, LT_IT_BF16);

        (void)bin(LT_IR_FADD, LT_IT_F16,  h, h, 0);
        (void)bin(LT_IR_FMUL, LT_IT_BF16, v, v, 0);
        (void)bin(LT_IR_CMP,  LT_IT_F16,  h, h, (int64_t)LT_CM_LT);
        (void)un (LT_IR_FNEG, LT_IT_F16,  h, 0);
        (void)un (LT_IR_FFTZ, LT_IT_F16,  h, 0);
        (void)un (LT_IR_CVT,  LT_IT_F32,  h, LT_CPACK(LT_RM_RNE, LT_IT_F16));
        (void)un (LT_IR_CVT,  LT_IT_F16,  f, LT_CPACK(LT_RM_RNE, LT_IT_F32));
        (void)un (LT_IR_FFREXPM, LT_IT_F16,  h, 0);
        (void)un (LT_IR_FFREXPM, LT_IT_BF16, v, 0);
        (void)un (LT_IR_FFREXPE, LT_IT_F16,  h, 0);
        (void)bin(LT_IR_FLDEXP,  LT_IT_F16,  h, i, 0);
        (void)bin(LT_IR_FLDEXP,  LT_IT_BF16, v, i, 0);
    }

    lb = lt_bget(&B, "$e", 2u);
    if (lt_bemit(&B, LT_IR_BR, LT_IT_NONE, &lb, 1u, 0, 0u) != LT_OK) exit(6);
    {
        int32_t a[2];

        a[0] = i;
        a[1] = lb;
        if (lt_bemit(&B, LT_IR_BRC, LT_IT_PRED, a, 2u, 0, 0u) != LT_OK) exit(7);
    }
    if (lt_bmark(&B, "$e", 2u) != LT_OK) exit(8);

    lt_sini(&S);
    if (lt_semit(&S, &B) != LT_OK) { fprintf(stderr, "a64: emit failed\n"); return 1; }
    if (argc < 2) { fprintf(stderr, "a64: need an output path\n"); return 1; }

    out = fopen(argv[1], "wb");
    if (out == NULL) return 1;
    for (uint32_t k = 0; k < S.clen; k++) {
        uint8_t w[4];

        w[0] = (uint8_t)S.code[k];
        w[1] = (uint8_t)(S.code[k] >> 8);
        w[2] = (uint8_t)(S.code[k] >> 16);
        w[3] = (uint8_t)(S.code[k] >> 24);
        (void)fwrite(w, 1, 4, out);
    }
    (void)fclose(out);

    printf("a64: %u operations, %u words\n", B.nins, S.clen);
    return 0;
}
