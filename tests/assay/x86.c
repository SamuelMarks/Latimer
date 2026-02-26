/*
 * x86.c — emit one block using every encoding path, for x86.sh to
 * disassemble and check against x86.want.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_x86.h"
#include <stdio.h>
#include <stdlib.h>

static lt_blk_t  B;
static lt_xmod_t X;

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

    (void)bin(LT_IR_IADD,  LT_IT_U32, i, j, 0);
    (void)bin(LT_IR_ISUB,  LT_IT_U32, i, j, 0);
    (void)bin(LT_IR_IMUL,  LT_IT_U64, i, j, 0);
    (void)bin(LT_IR_IMULH, LT_IT_U32, i, j, 0);
    (void)bin(LT_IR_IMULH, LT_IT_I32, i, j, 0);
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
    (void)bin(LT_IR_CMP, LT_IT_F32, f, f, (int64_t)LT_CM_LT);
    (void)bin(LT_IR_CMP, LT_IT_F64, g, g, (int64_t)LT_CM_GT);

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
    (void)un(LT_IR_CVT, LT_IT_I32, f, LT_CPACK(LT_RM_RNE, LT_IT_F32));

    (void)bin(LT_IR_LOAD, LT_IT_U8, p, o, 0);
    (void)tri(LT_IR_ATOMADD, LT_IT_U32, p, o, i);
    (void)tri(LT_IR_ATOMXCH, LT_IT_U32, p, o, i);
    (void)tri(LT_IR_ATOMAND, LT_IT_U32, p, o, i);
    {
        int32_t a[5];

        a[0] = lt_bval(&B);
        a[1] = p;
        a[2] = o;
        a[3] = i;
        a[4] = j;
        if (lt_bemit(&B, LT_IR_ATOMCAS, LT_IT_U32, a, 5u, 0, 0u) != LT_OK) exit(9);
    }
    (void)un(LT_IR_BPOPC, LT_IT_B32, i, 0);
    (void)un(LT_IR_BCLZ,  LT_IT_B32, i, 0);
    (void)un(LT_IR_BBREV, LT_IT_B32, i, 0);
    (void)un(LT_IR_FFLOOR, LT_IT_F32, f, 0);
    (void)un(LT_IR_FCEIL,  LT_IT_F32, f, 0);
    (void)un(LT_IR_FTRUNC, LT_IT_F32, f, 0);
    (void)un(LT_IR_FFTZ,   LT_IT_F32, f, 0);
    (void)un(LT_IR_FLOG2, LT_IT_F32, f, 0);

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

    lt_xini(&X);
    if (lt_xemit(&X, &B) != LT_OK) { fprintf(stderr, "x86: emit failed\n"); return 1; }
    if (argc < 2) { fprintf(stderr, "x86: need an output path\n"); return 1; }

    out = fopen(argv[1], "wb");
    if (out == NULL) return 1;
    (void)fwrite(X.code, 1, X.clen, out);
    (void)fclose(out);

    printf("x86: %u operations, %u bytes\n", B.nins, X.clen);
    return 0;
}
