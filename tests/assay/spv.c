/*
 * spv.c — emit one module using every encoding path, for spv.sh to
 * disassemble and check against spv.want.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_spv.h"
#include "lt_why.h"
#include <stdio.h>
#include <stdlib.h>

static lt_blk_t  B;
static lt_kmod_t S;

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

static void mtxs(void)
{
    static const uint32_t sh[4] = {
        (uint32_t)LT_MX_M16N16K16F16, (uint32_t)LT_MX_M16N16K16BF16,
        (uint32_t)LT_MX_M16N16K32I8,  (uint32_t)LT_MX_M16N16K4F32
    };

    for (uint32_t q = 0; q < 4u; q++) {
        const lt_mtx_t *y = &lt_ir_mtx[sh[q]];
        lt_itype_t      t = (lt_itype_t)y->tc;
        int32_t         a[4];

        a[1] = kon(1, (y->na * lt_itbits(y->ta) > 32u) ? LT_IT_B64 : LT_IT_B32);
        a[2] = kon(1, (y->nb * lt_itbits(y->tb) > 32u) ? LT_IT_B64 : LT_IT_B32);
        a[3] = kon(0, t);
        a[0] = lt_bval(&B);
        if (lt_bemit(&B, LT_IR_MATMUL, t, a, 4u,
                     LT_MMPACK(sh[q], q), 0u) != LT_OK) exit(16);
    }
}

int
main(int argc, char **argv)
{
    static const uint32_t lsz[3] = { 64u, 1u, 1u };
    int32_t i, j, f, g, h, p, o, lb, c, z, st[3];
    FILE   *out;

    lt_bini(&B);
    B.wave = 64u;

    i = kon(7, LT_IT_I32);
    j = kon(3, LT_IT_I32);
    f = kon(0x40400000, LT_IT_F32);
    g = kon(0x4010000000000000LL, LT_IT_F64);
    p = un(LT_IR_ARG, LT_IT_U64, kon(0, LT_IT_U32), 0);
    o = kon(0, LT_IT_U64);
    z = un(LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    (void)un(LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LSZ_Y);
    (void)un(LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_GID_Z);
    (void)un(LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_GSZ_X);
    (void)un(LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LANE);

    (void)bin(LT_IR_IADD,  LT_IT_U32, i, j, 0);
    (void)bin(LT_IR_ISUB,  LT_IT_U32, i, j, 0);
    (void)bin(LT_IR_IMUL,  LT_IT_U64, i, j, 0);
    (void)bin(LT_IR_IMULH, LT_IT_U32, i, j, 0);
    (void)bin(LT_IR_IMULH, LT_IT_I32, i, j, 0);
    (void)bin(LT_IR_IDIV,  LT_IT_I32, i, j, 0);
    (void)bin(LT_IR_IDIV,  LT_IT_U32, i, j, 0);
    (void)bin(LT_IR_IREM,  LT_IT_I32, i, j, 0);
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
    (void)bin(LT_IR_IADD,  LT_IT_F32, f, f, 0);
    (void)bin(LT_IR_BAND,  LT_IT_F64, g, g, 0);
    (void)un (LT_IR_INEG,  LT_IT_F32, f, 0);
    (void)bin(LT_IR_FADD,  LT_IT_I32, i, j, 0);
    (void)un (LT_IR_FSQRT, LT_IT_U64, o, 0);

    c = bin(LT_IR_CMP, LT_IT_I32, i, j, (int64_t)LT_CM_LT);
    (void)bin(LT_IR_CMP, LT_IT_U32, i, j, (int64_t)LT_CM_GE);
    (void)bin(LT_IR_CMP, LT_IT_F32, f, f, (int64_t)LT_CM_LT);
    (void)bin(LT_IR_CMP, LT_IT_F64, g, g, (int64_t)LT_CM_GTU);
    (void)bin(LT_IR_CMP, LT_IT_F32, f, f, (int64_t)LT_CM_NAN);
    (void)tri(LT_IR_SEL, LT_IT_I32, i, j, c);
    (void)un (LT_IR_BNOT, LT_IT_PRED, c, 0);

    (void)bin(LT_IR_FADD, LT_IT_F32, f, f, 0);
    (void)bin(LT_IR_FSUB, LT_IT_F64, g, g, 0);
    (void)bin(LT_IR_FMUL, LT_IT_F32, f, f, 0);
    (void)bin(LT_IR_FDIV, LT_IT_F64, g, g, 0);
    (void)bin(LT_IR_FMIN, LT_IT_F32, f, f, 0);
    (void)bin(LT_IR_FMAX, LT_IT_F32, f, f, 0);
    (void)bin(LT_IR_FMINNUM, LT_IT_F32, f, f, 0);
    (void)bin(LT_IR_FMAXNUM, LT_IT_F64, g, g, 0);
    (void)bin(LT_IR_FCLASS, LT_IT_F32, f, i, 0);
    (void)bin(LT_IR_FCLASS, LT_IT_F64, g, i, 0);
    (void)un (LT_IR_FSQRT, LT_IT_F64, g, 0);
    (void)un (LT_IR_FNEG,  LT_IT_F32, f, 0);
    (void)un (LT_IR_FABS,  LT_IT_F32, f, 0);
    (void)un (LT_IR_FRCP,  LT_IT_F32, f, 0);
    (void)tri(LT_IR_FMA,   LT_IT_F32, f, f, f);
    (void)un (LT_IR_FLOG2, LT_IT_F32, f, 0);
    (void)un (LT_IR_FEXP2, LT_IT_F32, f, 0);
    (void)un (LT_IR_FSIN,  LT_IT_F32, f, 0);
    (void)un (LT_IR_FCOS,  LT_IT_F32, f, 0);
    (void)un (LT_IR_FFLOOR, LT_IT_F32, f, 0);
    (void)un (LT_IR_FCEIL,  LT_IT_F32, f, 0);
    (void)un (LT_IR_FROUND, LT_IT_F32, f, 0);
    (void)un (LT_IR_FTRUNC, LT_IT_F32, f, 0);
    (void)un (LT_IR_FFTZ,   LT_IT_F32, f, 0);

    h = kon(0x3C00, LT_IT_F16);
    (void)bin(LT_IR_FADD, LT_IT_F16, h, h, 0);
    (void)bin(LT_IR_FMUL, LT_IT_F16, h, h, 0);
    (void)un (LT_IR_FSQRT, LT_IT_F16, h, 0);
    (void)un (LT_IR_CVT,   LT_IT_F16, f, LT_CPACK(LT_RM_RNE, LT_IT_F32));
    (void)un (LT_IR_CVT,   LT_IT_F32, h, LT_CPACK(LT_RM_RNE, LT_IT_F16));
    (void)un (LT_IR_CVT,   LT_IT_I32, h, LT_CPACK(LT_RM_RNE, LT_IT_F16));

    (void)un(LT_IR_CVT, LT_IT_F64, f, LT_CPACK(LT_RM_RNE, LT_IT_F32));
    (void)un(LT_IR_CVT, LT_IT_F32, i, LT_CPACK(LT_RM_RNE, LT_IT_I32));
    (void)un(LT_IR_CVT, LT_IT_F32, kon(9, LT_IT_U32), LT_CPACK(LT_RM_RNE, LT_IT_U32));
    (void)un(LT_IR_CVT, LT_IT_I32, f, LT_CPACK(LT_RM_RNE, LT_IT_F32));
    (void)un(LT_IR_CVT, LT_IT_U32, f, LT_CPACK(LT_RM_RNE, LT_IT_F32));
    (void)un(LT_IR_CVT, LT_IT_I64, i, LT_CPACK(LT_RM_RNE, LT_IT_I32));
    (void)un(LT_IR_MOV, LT_IT_U32, f, 0);

    (void)bin(LT_IR_LOAD, LT_IT_U8, p, o, 0);
    (void)bin(LT_IR_LOAD, LT_IT_F16, p, o, 0);
    st[0] = p; st[1] = o; st[2] = i;
    if (lt_bemit(&B, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u) != LT_OK) exit(7);
    (void)tri(LT_IR_ATOMADD, LT_IT_U32, p, o, i);
    (void)tri(LT_IR_ATOMXCH, LT_IT_U32, p, o, i);
    (void)tri(LT_IR_ATOMAND, LT_IT_U32, p, o, i);
    (void)tri(LT_IR_ATOMOR,  LT_IT_U32, p, o, i);
    (void)tri(LT_IR_ATOMXOR, LT_IT_U32, p, o, i);
    (void)tri(LT_IR_ATOMMIN, LT_IT_I32, p, o, i);
    (void)tri(LT_IR_ATOMMAX, LT_IT_U64, p, o, i);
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

    (void)un (LT_IR_BALLOT, LT_IT_U32,  c, 0);
    (void)un (LT_IR_BALLOT, LT_IT_U64,  c, 0);
    (void)un (LT_IR_VANY,   LT_IT_PRED, c, 0);
    (void)un (LT_IR_VALL,   LT_IT_PRED, c, 0);
    (void)bin(LT_IR_SHUFFLE,  LT_IT_I32, i, j, 0);
    (void)bin(LT_IR_LPERM, LT_IT_U32, i, j, (int64_t)LT_LP_QUAD | (0x1B << 8));
    (void)bin(LT_IR_LPERM, LT_IT_U32, i, j, (int64_t)LT_LP_ROWSHR | (2 << 8));
    (void)bin(LT_IR_LPERM, LT_IT_F32, f, f, (int64_t)LT_LP_ROWMIR);
    (void)bin(LT_IR_LPERM, LT_IT_U32, i, j, (int64_t)LT_LP_BCAST15);
    (void)bin(LT_IR_READLANE, LT_IT_F32, f, j, 0);
    (void)un (LT_IR_READFRST, LT_IT_U32, i, 0);
    (void)un (LT_IR_READFRST, LT_IT_F32, f, 0);
    (void)un (LT_IR_REDADD, LT_IT_U32,  i, 0);
    (void)un (LT_IR_REDADD, LT_IT_U64,  o, 0);
    (void)un (LT_IR_REDMIN, LT_IT_I32,  i, 0);
    (void)un (LT_IR_REDMAX, LT_IT_I32,  i, 0);
    (void)un (LT_IR_REDMIN, LT_IT_U32,  i, 0);
    (void)un (LT_IR_REDMAX, LT_IT_U32,  i, 0);
    (void)un (LT_IR_REDAND, LT_IT_B32,  i, 0);
    (void)un (LT_IR_REDOR,  LT_IT_B32,  i, 0);
    (void)un (LT_IR_REDXOR, LT_IT_B32,  i, 0);
    (void)un (LT_IR_REDADD, LT_IT_F32,  f, 0);
    (void)un (LT_IR_REDMAX, LT_IT_F64,  g, 0);
    (void)un (LT_IR_REDAND, LT_IT_PRED, c, 0);
    (void)un (LT_IR_REDOR,  LT_IT_PRED, c, 0);
    (void)un (LT_IR_REDXOR, LT_IT_PRED, c, 0);

    (void)un (LT_IR_READEXEC, LT_IT_U32, LT_V_NONE, 0);
    (void)un (LT_IR_READEXEC, LT_IT_U64, LT_V_NONE, 0);

    if (lt_bemit(&B, LT_IR_PUSHEXEC, LT_IT_NONE, NULL, 0u, 0, 0u) != LT_OK)
        exit(16);
    if (lt_bemit(&B, LT_IR_ANDEXEC, LT_IT_PRED, &c, 1u, 0, 0u) != LT_OK)
        exit(17);
    if (lt_bemit(&B, LT_IR_ELSEEXEC, LT_IT_NONE, NULL, 0u, 0, 0u) != LT_OK)
        exit(19);
    if (lt_bemit(&B, LT_IR_POPEXEC, LT_IT_NONE, NULL, 0u, 0, 0u) != LT_OK)
        exit(18);

    if (lt_bemit(&B, LT_IR_FENCE, LT_IT_NONE, NULL, 0u,
                 LT_MPACK(LT_MO_ACQREL, LT_MS_AGENT), 0u) != LT_OK) exit(10);

    st[0] = o; st[1] = z; st[2] = i;
    if (lt_bemit(&B, LT_IR_SSTORE, LT_IT_I32, st, 3u, 0, 0u) != LT_OK) exit(11);
    if (lt_bemit(&B, LT_IR_BAR, LT_IT_NONE, NULL, 0u, 0, 0u) != LT_OK) exit(12);
    (void)bin(LT_IR_SLOAD, LT_IT_I32, o, z, 0);

    st[0] = z; st[1] = z; st[2] = i;
    if (lt_bemit(&B, LT_IR_LSTORE, LT_IT_I32, st, 3u, 0, 0u) != LT_OK) exit(15);
    (void)bin(LT_IR_LLOAD, LT_IT_I32, z, z, 0);

    lb = lt_bget(&B, "$e", 2u);
    {
        int32_t a[2];

        a[0] = c;
        a[1] = lb;
        if (lt_bemit(&B, LT_IR_BRC, LT_IT_PRED, a, 2u, 0, 0u) != LT_OK) exit(13);
    }
    if (lt_bemit(&B, LT_IR_BR, LT_IT_NONE, &lb, 1u, 0, 0u) != LT_OK) exit(6);
    if (lt_bmark(&B, "$e", 2u) != LT_OK) exit(8);
    mtxs();
    if (lt_bemit(&B, LT_IR_EXIT, LT_IT_NONE, NULL, 0u, 0, 0u) != LT_OK) exit(14);
    B.smem = 256u;
    B.lmem = 64u;

    lt_kini(&S);
    if (lt_kemit(&S, &B, lsz) != LT_OK) {
        (void)fprintf(stderr, "spv: emit refused, %u errors\n", S.nerr);
        lt_wdump(stderr);
        return 1;
    }

    if (argc < 2) return 1;
    out = fopen(argv[1], "wb");
    if (out == NULL) return 1;
    if (fwrite(S.word, 4u, S.nword, out) != S.nword) return 1;
    (void)fclose(out);
    return 0;
}
