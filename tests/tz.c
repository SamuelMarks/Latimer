/*
 * tz.c — the z/Architecture back end, which emits HLASM rather than bytes.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_z.h"
#include "lt_why.h"
#include <assert.h>
#include <string.h>

static lt_blk_t  B;
static lt_zmod_t Z;
static char      T[65536];

/* ---- Building ---- */

static int32_t kon(int64_t v, lt_itype_t t)
{
    int32_t d = lt_bval(&B);

    if (lt_bemit(&B, LT_IR_CONST, t, &d, 1u, v, 0u) != LT_OK) return LT_V_NONE;
    return d;
}

static int32_t un(uint32_t op, lt_itype_t t, int32_t s)
{
    int32_t a[2];

    a[0] = lt_bval(&B);
    a[1] = s;
    if (lt_bemit(&B, op, t, a, 2u, 0, 0u) != LT_OK) return LT_V_NONE;
    return a[0];
}

static int32_t bin(uint32_t op, lt_itype_t t, int32_t p, int32_t q, int64_t im)
{
    int32_t a[3];

    a[0] = lt_bval(&B);
    a[1] = p;
    a[2] = q;
    if (lt_bemit(&B, op, t, a, 3u, im, 0u) != LT_OK) return LT_V_NONE;
    return a[0];
}

static int32_t tri(uint32_t op, lt_itype_t t, int32_t p, int32_t q, int32_t r)
{
    int32_t a[4];

    a[0] = lt_bval(&B);
    a[1] = p;
    a[2] = q;
    a[3] = r;
    if (lt_bemit(&B, op, t, a, 4u, 0, 0u) != LT_OK) return LT_V_NONE;
    return a[0];
}

static void run(FILE *f, const void *arg)
{
    (void)arg;
    lt_zini(&Z, f, 1u, NULL);
    (void)lt_zemit(&Z, &B, "TZ");
}

static int emit(void)
{
    lt_wclr();
    T[0] = '\0';
    return th_cap(run, NULL, T, (int)sizeof T);
}

static int fbin2(uint32_t op, lt_itype_t t)
{
    int32_t x, y;

    lt_bini(&B);
    x = kon(1, t);
    y = kon(2, t);
    if (bin(op, t, x, y, 0) == LT_V_NONE) return 0;
    return emit() > 0;
}

static int fun2(uint32_t op, lt_itype_t t)
{
    int32_t x;

    lt_bini(&B);
    x = kon(1, t);
    if (un(op, t, x) == LT_V_NONE) return 0;
    return emit() > 0;
}

/* ---- Arithmetic ---- */

static void z01(void)
{
    CHECK(fbin2(LT_IR_FADD, LT_IT_F32));
    CHSUB(T, "         AEBR  F0,F2\n");
    CHSUB(T, "         CEBR  F0,F0\n");
    CHSUB(T, "         LGDR  R0,F0\n");
    CHSUB(T, "         SRLG  R0,R0,32\n");
    CHSUB(T, "=XL8'000000007FC00000'");
    CHEQ(Z.nerr, 0u);
    PASS();
}
TH_REG("z", 1, "fadd.f32 is AEBR and a canonical NaN", z01)

static void z02(void)
{
    CHECK(fbin2(LT_IR_FADD, LT_IT_F64));
    CHSUB(T, "         ADBR  F0,F2\n");
    CHSUB(T, "         CDBR  F0,F0\n");
    CHSUB(T, "=XL8'7FF8000000000000'");
    CHECK(strstr(T, "SRLG  R0,R0,32") == NULL);
    PASS();
}
TH_REG("z", 2, "fadd.f64 is ADBR and never shifts", z02)

static void z03(void)
{
    CHECK(fbin2(LT_IR_FSUB, LT_IT_F32));
    CHSUB(T, "         SEBR  F0,F2\n");
    CHECK(fbin2(LT_IR_FMUL, LT_IT_F32));
    CHSUB(T, "         MEEBR F0,F2\n");
    CHECK(fbin2(LT_IR_FDIV, LT_IT_F32));
    CHSUB(T, "         DEBR  F0,F2\n");
    CHECK(fbin2(LT_IR_FSUB, LT_IT_F64));
    CHSUB(T, "         SDBR  F0,F2\n");
    CHECK(fbin2(LT_IR_FMUL, LT_IT_F64));
    CHSUB(T, "         MDBR  F0,F2\n");
    CHECK(fbin2(LT_IR_FDIV, LT_IT_F64));
    CHSUB(T, "         DDBR  F0,F2\n");
    PASS();
}
TH_REG("z", 3, "fsub, fmul and fdiv at both widths", z03)

static void z04(void)
{
    CHECK(fbin2(LT_IR_FMAX, LT_IT_F32));
    CHSUB(T, "         CEBR  F0,F2\n");
    CHSUB(T, "         BRC   2,I");
    CHSUB(T, "         LDR   F0,F2\n");
    CHECK(fbin2(LT_IR_FMIN, LT_IT_F32));
    CHSUB(T, "         BRC   4,I");
    PASS();
}
TH_REG("z", 4, "fmax keeps on high, fmin keeps on low", z04)

static void z05(void)
{
    CHECK(fun2(LT_IR_FSQRT, LT_IT_F32));
    CHSUB(T, "         SQEBR F0,F0\n");
    CHECK(fun2(LT_IR_FSQRT, LT_IT_F64));
    CHSUB(T, "         SQDBR F0,F0\n");
    CHECK(fun2(LT_IR_FRCP, LT_IT_F32));
    CHSUB(T, "=XL8'3F80000000000000'");
    CHSUB(T, "         DEBR  F0,F2\n");
    PASS();
}
TH_REG("z", 5, "fsqrt is SQxBR, frcp divides one", z05)

static void z06(void)
{
    CHECK(fun2(LT_IR_FFLOOR, LT_IT_F32));
    CHSUB(T, "         FIEBR F0,7,F2\n");
    CHECK(fun2(LT_IR_FCEIL, LT_IT_F32));
    CHSUB(T, "         FIEBR F0,6,F2\n");
    CHECK(fun2(LT_IR_FROUND, LT_IT_F64));
    CHSUB(T, "         FIDBR F0,4,F2\n");
    CHECK(fun2(LT_IR_FTRUNC, LT_IT_F64));
    CHSUB(T, "         FIDBR F0,5,F2\n");
    PASS();
}
TH_REG("z", 6, "the four roundings pick their modifier", z06)

static void z07(void)
{
    CHECK(fun2(LT_IR_FNEG, LT_IT_F32));
    CHSUB(T, "         XG    R0,=XL8'0000000080000000'\n");
    CHECK(strstr(T, "CEBR") == NULL);
    CHECK(fun2(LT_IR_FABS, LT_IT_F64));
    CHSUB(T, "         NG    R0,=XL8'7FFFFFFFFFFFFFFF'\n");
    CHECK(fun2(LT_IR_FFTZ, LT_IT_F32));
    CHSUB(T, "         CLG   R1,=XL8'0000000000800000'\n");
    CHSUB(T, "         BRC   10,I");
    PASS();
}
TH_REG("z", 7, "fneg, fabs and fftz stay in the GPRs", z07)

static void z08(void)
{
    int32_t x, y, z;

    lt_bini(&B);
    x = kon(1, LT_IT_F32);
    y = kon(2, LT_IT_F32);
    z = kon(3, LT_IT_F32);
    CHECK(tri(LT_IR_FMA, LT_IT_F32, x, y, z) != LT_V_NONE);
    CHECK(emit() > 0);
    CHSUB(T, "         MAEBR F0,F2,F4\n");
    CHEQ(Z.nerr, 0u);
    PASS();
}
TH_REG("z", 8, "fma is the fused MAEBR", z08)

/* ---- Compare ---- */

static int fcmp2(uint32_t md)
{
    int32_t x, y;

    lt_bini(&B);
    x = kon(1, LT_IT_F32);
    y = kon(2, LT_IT_F32);
    if (bin(LT_IR_CMP, LT_IT_F32, x, y, (int64_t)md) == LT_V_NONE) return 0;
    return emit() > 0;
}

static void z09(void)
{
    CHECK(fcmp2((uint32_t)LT_CM_EQ));
    CHSUB(T, "         BRC   8,I");
    CHECK(fcmp2((uint32_t)LT_CM_LT));
    CHSUB(T, "         BRC   4,I");
    CHECK(fcmp2((uint32_t)LT_CM_GT));
    CHSUB(T, "         BRC   2,I");
    CHECK(fcmp2((uint32_t)LT_CM_NE));
    CHSUB(T, "         BRC   6,I");
    PASS();
}
TH_REG("z", 9, "the ordered float compares", z09)

static void z10(void)
{
    CHECK(fcmp2((uint32_t)LT_CM_EQU));
    CHSUB(T, "         BRC   9,I");
    CHECK(fcmp2((uint32_t)LT_CM_LTU));
    CHSUB(T, "         BRC   5,I");
    CHECK(fcmp2((uint32_t)LT_CM_GEU));
    CHSUB(T, "         BRC   11,I");
    CHECK(fcmp2((uint32_t)LT_CM_NUM));
    CHSUB(T, "         BRC   14,I");
    CHECK(fcmp2((uint32_t)LT_CM_NAN));
    CHSUB(T, "         BRC   1,I");
    PASS();
}
TH_REG("z", 10, "unordered is condition code three", z10)

/* ---- Convert ---- */

static int cvt2(lt_itype_t st, lt_itype_t dt, int64_t v)
{
    int32_t a[2];

    lt_bini(&B);
    a[1] = kon(v, st);
    a[0] = lt_bval(&B);
    if (lt_bemit(&B, LT_IR_CVT, dt, a, 2u, LT_CPACK(LT_RM_RNE, st), 0u)
        != LT_OK) return 0;
    return emit() > 0;
}

static void z11(void)
{
    CHECK(cvt2(LT_IT_F32, LT_IT_F64, 1));
    CHSUB(T, "         LDEBR F0,F2\n");
    CHECK(cvt2(LT_IT_F64, LT_IT_F32, 1));
    CHSUB(T, "         LEDBR F0,F2\n");
    CHEQ(Z.nerr, 0u);
    PASS();
}
TH_REG("z", 11, "float to float is lengthen and round", z11)

static void z12(void)
{
    CHECK(cvt2(LT_IT_F32, LT_IT_I32, 1));
    CHSUB(T, "         CGEBR R0,5,F0\n");
    CHSUB(T, "         CEBR  F0,F0\n");
    CHSUB(T, "         LGHI  R0,0\n");
    CHSUB(T, "         LLGFR R0,R0\n");
    CHECK(cvt2(LT_IT_F64, LT_IT_I64, 1));
    CHSUB(T, "         CGDBR R0,5,F0\n");
    CHEQ(Z.nerr, 0u);
    PASS();
}
TH_REG("z", 12, "float to signed rounds to zero, NaN gives nought", z12)

static void z13(void)
{
    CHECK(cvt2(LT_IT_F32, LT_IT_U32, 1));
    CHSUB(T, "         CLGEBR R0,5,F0,0\n");
    CHECK(strstr(T, "CEBR  F0,F0") == NULL);
    CHSUB(T, "=XL8'00000000FFFFFFFF'");
    CHECK(cvt2(LT_IT_F64, LT_IT_U64, 1));
    CHSUB(T, "         CLGDBR R0,5,F0,0\n");
    CHEQ(Z.nerr, 0u);
    PASS();
}
TH_REG("z", 13, "float to unsigned is CONVERT TO LOGICAL", z13)

static void z14(void)
{
    CHECK(cvt2(LT_IT_I32, LT_IT_F32, 7));
    CHSUB(T, "         LGFR  R0,R0\n");
    CHSUB(T, "         CEGBR F0,R0\n");
    CHECK(cvt2(LT_IT_U16, LT_IT_F64, 7));
    CHSUB(T, "         CDGBR F0,R0\n");
    CHECK(strstr(T, "LGHR") == NULL);
    CHEQ(Z.nerr, 0u);
    PASS();
}
TH_REG("z", 14, "a signed source widens before it converts", z14)

static void z15(void)
{
    CHECK(cvt2(LT_IT_I8, LT_IT_I64, 0xFB));
    CHSUB(T, "         LGBR  R0,R0\n");
    CHECK(cvt2(LT_IT_U32, LT_IT_U8, 300));
    CHSUB(T, "         LLGCR R0,R0\n");
    CHEQ(Z.nerr, 0u);
    PASS();
}
TH_REG("z", 15, "integer to integer widens then narrows", z15)

/* ---- What it will not do ---- */

static int refused(uint16_t code)
{
    const lt_wrec_t *w;

    if (lt_wn() == 0u) return 0;
    w = lt_wat(lt_wn() - 1u);
    return w != NULL && w->code == code;
}

static int sawwhy(uint16_t code)
{
    for (uint32_t i = 0; i < lt_wn(); i++) {
        const lt_wrec_t *w = lt_wat(i);

        if (w != NULL && w->code == code) return 1;
    }
    return 0;
}

static void z16(void)
{
    CHECK(fbin2(LT_IR_FADD, LT_IT_F16));
    CHECK(Z.nerr != 0u);
    CHECK(refused(LT_W_NOTYPE));
    CHECK(fbin2(LT_IR_FMUL, LT_IT_BF16));
    CHECK(Z.nerr != 0u);
    CHECK(refused(LT_W_NOTYPE));
    PASS();
}
TH_REG("z", 16, "no half precision unit, so it refuses by name", z16)

static void z17(void)
{
    CHECK(cvt2(LT_IT_U64, LT_IT_F32, 1));
    CHECK(Z.nerr != 0u);
    CHECK(refused(LT_W_NOTYPE));
    CHECK(cvt2(LT_IT_F32, LT_IT_F16, 1));
    CHECK(Z.nerr != 0u);
    CHECK(refused(LT_W_NOTYPE));
    PASS();
}
TH_REG("z", 17, "an unsigned doubleword source has no encoding", z17)

static void z18(void)
{
    CHECK(fun2(LT_IR_FLOG2, LT_IT_F32));
    CHECK(Z.nerr != 0u);
    CHECK(refused(LT_W_NOOP));
    CHECK(fun2(LT_IR_FSIN, LT_IT_F64));
    CHECK(refused(LT_W_NOOP));
    PASS();
}
TH_REG("z", 18, "the transcendentals are a hole, not a lie", z18)

/* ---- The shape of the file ---- */

static void z19(void)
{
    CHECK(fbin2(LT_IR_FADD, LT_IT_F32));
    CHSUB(T, "         SFPC  R0\n");
    lt_bini(&B);
    CHECK(bin(LT_IR_IADD, LT_IT_I32, kon(1, LT_IT_I32), kon(2, LT_IT_I32), 0)
          != LT_V_NONE);
    CHECK(emit() > 0);
    CHECK(strstr(T, "SFPC") == NULL);
    PASS();
}
TH_REG("z", 19, "a float block seats the FPC, an integer one does not", z19)

static void z20(void)
{
    const char *p = T;
    int         w = 0;

    CHECK(fbin2(LT_IR_FDIV, LT_IT_F64));
    while (*p != '\0' && w < 200000) {
        const char *e = strchr(p, '\n');

        if (e == NULL) break;
        CHECK(e - p <= 71);
        p = e + 1;
        w++;
    }
    CHECK(w > 0);
    PASS();
}
TH_REG("z", 20, "nothing runs past column seventy-one", z20)

static void z21(void)
{
    static char first[65536];
    int         n;

    CHECK(fbin2(LT_IR_FMAX, LT_IT_F64));
    n = (int)strlen(T);
    memcpy(first, T, (size_t)n + 1u);
    CHECK(fbin2(LT_IR_FMAX, LT_IT_F64));
    CHEQI((int)strlen(T), n);
    CHECK(memcmp(first, T, (size_t)n) == 0);
    PASS();
}
TH_REG("z", 21, "the same block twice is the same text", z21)

/* ---- Integer compare, which has to normalise its own operands ---- */

static int icmp2(uint32_t md, lt_itype_t t, int64_t p, int64_t q)
{
    int32_t x, y;

    lt_bini(&B);
    x = kon(p, t);
    y = kon(q, t);
    if (bin(LT_IR_CMP, t, x, y, (int64_t)md) == LT_V_NONE) return 0;
    return emit() > 0;
}

static void z22(void)
{
    CHECK(icmp2((uint32_t)LT_CM_LT, LT_IT_I32, -1, 1));
    CHSUB(T, "         LGFR  R0,R0\n");
    CHSUB(T, "         LGFR  R1,R1\n");
    CHSUB(T, "         CGR   R0,R1\n");
    CHEQ(Z.nerr, 0u);
    PASS();
}
TH_REG("z", 22, "a signed word compare widens before it compares", z22)

static void z23(void)
{
    CHECK(icmp2((uint32_t)LT_CM_LT, LT_IT_I8, -1, 1));
    CHSUB(T, "         LGBR  R0,R0\n");
    CHSUB(T, "         LGBR  R1,R1\n");
    CHECK(icmp2((uint32_t)LT_CM_GE, LT_IT_I16, -1, 1));
    CHSUB(T, "         LGHR  R0,R0\n");
    CHSUB(T, "         LGHR  R1,R1\n");
    PASS();
}
TH_REG("z", 23, "byte and halfword compares widen too", z23)

static void z24(void)
{
    CHECK(icmp2((uint32_t)LT_CM_LT, LT_IT_U8, 1, 2));
    CHSUB(T, "         LLGCR R0,R0\n");
    CHSUB(T, "         LLGCR R1,R1\n");
    CHSUB(T, "         CLGR  R0,R1\n");
    CHECK(icmp2((uint32_t)LT_CM_LT, LT_IT_U16, 1, 2));
    CHSUB(T, "         LLGHR R0,R0\n");
    CHECK(icmp2((uint32_t)LT_CM_LT, LT_IT_U32, 1, 2));
    CHSUB(T, "         LLGFR R0,R0\n");
    PASS();
}
TH_REG("z", 24, "an unsigned compare narrows before it compares", z24)

static void z25(void)
{
    CHECK(icmp2((uint32_t)LT_CM_LT, LT_IT_I64, -1, 1));
    CHSUB(T, "         CGR   R0,R1\n");
    CHECK(strstr(T, "LGFR") == NULL);
    CHECK(icmp2((uint32_t)LT_CM_LT, LT_IT_U64, 1, 2));
    CHSUB(T, "         CLGR  R0,R1\n");
    CHECK(strstr(T, "LLGFR") == NULL);
    PASS();
}
TH_REG("z", 25, "a doubleword compare needs no widening", z25)

static void z26(void)
{
    CHECK(icmp2((uint32_t)LT_CM_EQ, LT_IT_I32, 1, 1));
    CHSUB(T, "         BRC   8,I");
    CHECK(icmp2((uint32_t)LT_CM_NE, LT_IT_I32, 1, 1));
    CHSUB(T, "         BRC   7,I");
    CHECK(icmp2((uint32_t)LT_CM_LT, LT_IT_I32, 1, 1));
    CHSUB(T, "         BRC   4,I");
    CHECK(icmp2((uint32_t)LT_CM_LE, LT_IT_I32, 1, 1));
    CHSUB(T, "         BRC   13,I");
    CHECK(icmp2((uint32_t)LT_CM_GT, LT_IT_I32, 1, 1));
    CHSUB(T, "         BRC   2,I");
    CHECK(icmp2((uint32_t)LT_CM_GE, LT_IT_I32, 1, 1));
    CHSUB(T, "         BRC   11,I");
    PASS();
}
TH_REG("z", 26, "the six integer modes and their masks", z26)

/* ---- Nothing branches off a base register any more ---- */

static void z27(void)
{
    int32_t br[2], en;

    lt_bini(&B);
    br[0] = kon(1, LT_IT_PRED);
    br[1] = lt_bget(&B, "$e", 2u);
    en    = br[1];
    CHECK(en >= 0);
    CHECK(lt_bemit(&B, LT_IR_BRC, LT_IT_PRED, br, 2u, 0, 0u) == LT_OK);
    CHECK(lt_bemit(&B, LT_IR_BR, LT_IT_NONE, &en, 1u, 0, 0u) == LT_OK);
    CHECK(lt_bmark(&B, "$e", 2u) == LT_OK);
    CHECK(lt_bemit(&B, LT_IR_EXIT, LT_IT_NONE, NULL, 0u, 0, 0u) == LT_OK);
    CHECK(emit() > 0);
    CHSUB(T, "         BRCL  7,LB000\n");
    CHSUB(T, "         BRCL  15,LB000\n");
    CHSUB(T, "         BRCL  15,LEND\n");
    CHSUB(T, "         BRCL  4,LANE\n");
    CHECK(strstr(T, "         B     ") == NULL);
    CHECK(strstr(T, "         BE    ") == NULL);
    CHECK(strstr(T, "         BL    ") == NULL);
    CHECK(strstr(T, "         BZ    ") == NULL);
    CHECK(strstr(T, "         BNZ   ") == NULL);
    CHECK(strstr(T, "         BNH   ") == NULL);
    CHECK(strstr(T, "         BNL   ") == NULL);
    CHECK(strstr(T, "         BH    ") == NULL);
    CHECK(strstr(T, "         BNE   ") == NULL);
    PASS();
}
TH_REG("z", 27, "every branch is relative, none reaches off a base", z27)

static void z28(void)
{
    int32_t a[4];

    lt_bini(&B);
    a[1] = kon(1, LT_IT_I32);
    a[2] = kon(2, LT_IT_I32);
    a[3] = kon(1, LT_IT_PRED);
    a[0] = lt_bval(&B);
    CHECK(lt_bemit(&B, LT_IR_SEL, LT_IT_I32, a, 4u, 0, 0u) == LT_OK);
    CHECK(emit() > 0);
    CHSUB(T, "         BRC   8,I");
    CHSUB(T, "         BRC   15,I");
    CHEQ(Z.nerr, 0u);
    PASS();
}
TH_REG("z", 28, "select branches relative as well", z28)

/* ---- Shifts, which know their own width ---- */

static int sh2(uint32_t op, lt_itype_t t, int64_t v, int64_t c)
{
    int32_t x, y;

    lt_bini(&B);
    x = kon(v, t);
    y = kon(c, LT_IT_U32);
    if (bin(op, t, x, y, 0) == LT_V_NONE) return 0;
    return emit() > 0;
}

static void z29(void)
{
    CHECK(sh2(LT_IR_BSHL, LT_IT_I8, 1, 8));
    CHSUB(T, "         NILL  R1,7\n");
    CHSUB(T, "         SLLG  R0,R0,0(R1)\n");
    CHECK(strstr(T, "LLGCR R0,R0") == NULL);
    CHECK(sh2(LT_IR_BSHL, LT_IT_U32, 1, 32));
    CHSUB(T, "         NILL  R1,31\n");
    CHEQ(Z.nerr, 0u);
    PASS();
}
TH_REG("z", 29, "a left shift takes its count modulo the width", z29)

static void z30(void)
{
    CHECK(sh2(LT_IR_BSHR, LT_IT_U8, 255, 1));
    CHSUB(T, "         LLGCR R0,R0\n");
    CHSUB(T, "         NILL  R1,7\n");
    CHSUB(T, "         SRLG  R0,R0,0(R1)\n");
    CHECK(sh2(LT_IR_BSHR, LT_IT_I16, -1, 1));
    CHSUB(T, "         LLGHR R0,R0\n");
    CHSUB(T, "         NILL  R1,15\n");
    PASS();
}
TH_REG("z", 30, "a logical right shift brings in the type's own zeros", z30)

static void z31(void)
{
    CHECK(sh2(LT_IR_BSAR, LT_IT_I8, -1, 1));
    CHSUB(T, "         LGBR  R0,R0\n");
    CHSUB(T, "         SRAG  R0,R0,0(R1)\n");
    CHECK(sh2(LT_IR_BSAR, LT_IT_U16, 0x8000, 1));
    CHSUB(T, "         LGHR  R0,R0\n");
    CHECK(sh2(LT_IR_BSAR, LT_IT_U32, 1, 1));
    CHSUB(T, "         LGFR  R0,R0\n");
    PASS();
}
TH_REG("z", 31, "an arithmetic shift copies the type's top bit, not bit 63",
       z31)

static void z32(void)
{
    CHECK(sh2(LT_IR_BSHL, LT_IT_I64, 1, 65));
    CHECK(strstr(T, "NILL") == NULL);
    CHECK(sh2(LT_IR_BSAR, LT_IT_U64, 1, 1));
    CHECK(strstr(T, "NILL") == NULL);
    CHECK(strstr(T, "LGFR") == NULL);
    CHSUB(T, "         SRAG  R0,R0,0(R1)\n");
    PASS();
}
TH_REG("z", 32, "a doubleword shift is already inside its width", z32)

/* ---- The high half of a narrow multiply ---- */

static int mul2(uint32_t op, lt_itype_t t)
{
    int32_t x, y;

    lt_bini(&B);
    x = kon(3, t);
    y = kon(5, t);
    if (bin(op, t, x, y, 0) == LT_V_NONE) return 0;
    return emit() > 0;
}

static void z33(void)
{
    CHECK(mul2(LT_IR_IMULH, LT_IT_I32));
    CHSUB(T, "         LGFR  R0,R0\n");
    CHSUB(T, "         LGFR  R1,R1\n");
    CHSUB(T, "         MSGR  R0,R1\n");
    CHSUB(T, "         SRAG  R0,R0,32\n");
    CHEQ(Z.nerr, 0u);
    PASS();
}
TH_REG("z", 33, "a signed high multiply is signed all the way through", z33)

static void z34(void)
{
    CHECK(mul2(LT_IR_IMULH, LT_IT_U32));
    CHSUB(T, "         LLGFR R0,R0\n");
    CHSUB(T, "         MSGR  R0,R1\n");
    CHSUB(T, "         SRLG  R0,R0,32\n");
    CHECK(strstr(T, "SRAG") == NULL);
    PASS();
}
TH_REG("z", 34, "an unsigned high multiply shifts in zeros", z34)

static void z35(void)
{
    CHECK(mul2(LT_IR_IMULH, LT_IT_I8));
    CHSUB(T, "         LGBR  R0,R0\n");
    CHSUB(T, "         SRAG  R0,R0,8\n");
    CHECK(mul2(LT_IR_IMULH, LT_IT_U16));
    CHSUB(T, "         LLGHR R0,R0\n");
    CHSUB(T, "         SRLG  R0,R0,16\n");
    PASS();
}
TH_REG("z", 35, "the high half is the type's width, not thirty-two", z35)

static void z36(void)
{
    CHECK(mul2(LT_IR_IMUL, LT_IT_I32));
    CHSUB(T, "         MSR   R0,R1\n");
    CHSUB(T, "         LLGFR R0,R0\n");
    CHECK(strstr(T, "MSGR  R0,R1") == NULL);
    CHECK(mul2(LT_IR_IMULH, LT_IT_I64));
    CHECK(Z.nerr != 0u);
    CHECK(refused(LT_W_NOOP));
    PASS();
}
TH_REG("z", 36, "the low half stays cheap, the doubleword still refuses", z36)

/* ---- Memory, which must touch exactly its own width ---- */

static int ld2(lt_itype_t t)
{
    int32_t a[3];

    lt_bini(&B);
    a[1] = kon(0, LT_IT_U64);
    a[2] = kon(0, LT_IT_U64);
    a[0] = lt_bval(&B);
    if (lt_bemit(&B, LT_IR_LOAD, t, a, 3u, 0, 0u) != LT_OK) return 0;
    return emit() > 0;
}

static int st2(lt_itype_t t)
{
    int32_t a[3];

    lt_bini(&B);
    a[0] = kon(0, LT_IT_U64);
    a[1] = kon(0, LT_IT_U64);
    a[2] = kon(1, t);
    if (lt_bemit(&B, LT_IR_STORE, t, a, 3u, 0, 0u) != LT_OK) return 0;
    return emit() > 0;
}

static void z37(void)
{
    CHECK(st2(LT_IT_U8));
    CHSUB(T, "         STC   R0,0(,R1)\n");
    CHECK(strstr(T, "ST    R0,0(,R1)") == NULL);
    CHECK(ld2(LT_IT_U8));
    CHSUB(T, "         LLGC  R0,0(,R1)\n");
    CHECK(strstr(T, "LLGF  R0,0(,R1)") == NULL);
    CHEQ(Z.nerr, 0u);
    PASS();
}
TH_REG("z", 37, "a byte load and store touch one byte", z37)

static void z38(void)
{
    CHECK(st2(LT_IT_U16));
    CHSUB(T, "         STH   R0,0(,R1)\n");
    CHECK(ld2(LT_IT_U16));
    CHSUB(T, "         LLGH  R0,0(,R1)\n");
    PASS();
}
TH_REG("z", 38, "a halfword load and store touch two bytes", z38)

static void z39(void)
{
    CHECK(st2(LT_IT_U32));
    CHSUB(T, "         ST    R0,0(,R1)\n");
    CHECK(ld2(LT_IT_U32));
    CHSUB(T, "         LLGF  R0,0(,R1)\n");
    CHECK(st2(LT_IT_U64));
    CHSUB(T, "         STG   R0,0(,R1)\n");
    CHECK(ld2(LT_IT_U64));
    CHSUB(T, "         LG    R0,0(,R1)\n");
    PASS();
}
TH_REG("z", 39, "the word and doubleword widths are unchanged", z39)

static void z40(void)
{
    CHECK(ld2(LT_IT_I8));
    CHSUB(T, "         LLGC  R0,0(,R1)\n");
    CHECK(strstr(T, "LGBR") == NULL);
    CHECK(st2(LT_IT_I16));
    CHSUB(T, "         STH   R0,0(,R1)\n");
    PASS();
}
TH_REG("z", 40, "a signed narrow load lands zero extended", z40)

static void z41(void)
{
    CHECK(ld2(LT_IT_PRED));
    CHSUB(T, "         LLGC  R0,0(,R1)\n");
    CHSUB(T, "         NILL  R0,1\n");
    CHECK(st2(LT_IT_PRED));
    CHSUB(T, "         STC   R0,0(,R1)\n");
    PASS();
}
TH_REG("z", 41, "a predicate reads one byte and keeps one bit", z41)

static int mem3(uint32_t op, lt_itype_t t)
{
    int32_t a[3];

    lt_bini(&B);
    B.smem = 64u;
    B.lmem = 64u;
    a[0] = kon(0, LT_IT_U64);
    a[1] = kon(0, LT_IT_U64);
    a[2] = kon(1, t);
    if (lt_bemit(&B, op, t, a, 3u, 0, 0u) != LT_OK) return 0;
    return emit() > 0;
}

static void z42(void)
{
    CHECK(mem3(LT_IR_SSTORE, LT_IT_I32));
    CHSUB(T, "         LARL  R2,SMEM\n");
    CHSUB(T, "         ST    R0,0(,R1)\n");
    CHEQ(Z.nerr, 0u);
    CHECK(mem3(LT_IR_LSTORE, LT_IT_B64));
    CHSUB(T, "         AGR   R2,R12\n");
    CHSUB(T, "         STG   R0,0(,R1)\n");
    CHECK(strstr(T, "LARL  R2,SMEM") == NULL);
    CHEQ(Z.nerr, 0u);
    PASS();
}
TH_REG("z", 42, "shared memory is a label, local memory is the frame", z42)

/* ---- A constant is only as wide as its type ---- */

static int kn2(lt_itype_t t, int64_t v)
{
    lt_bini(&B);
    if (kon(v, t) == LT_V_NONE) return 0;
    return emit() > 0;
}

static void z43(void)
{
    CHECK(kn2(LT_IT_U8, 256));
    CHSUB(T, "         LGHI  R0,0\n");
    CHECK(kn2(LT_IT_U8, 0x1FF));
    CHSUB(T, "         LGHI  R0,255\n");
    CHECK(kn2(LT_IT_I8, -1));
    CHSUB(T, "         LGHI  R0,255\n");
    CHECK(kn2(LT_IT_U16, 0x12345));
    CHSUB(T, "         LGHI  R0,9029\n");
    CHECK(kn2(LT_IT_PRED, 2));
    CHSUB(T, "         LGHI  R0,0\n");
    PASS();
}
TH_REG("z", 43, "a constant is masked to its own width, not to thirty-two",
       z43)

static void z44(void)
{
    static const char *const W[LT_RM_COUNT] = { NULL, "3", "2", "1" };

    for (uint32_t r = 1u; r < (uint32_t)LT_RM_COUNT; r++) {
        char want[32];
        int32_t x, y;

        lt_bini(&B);
        x = kon(1, LT_IT_F32);
        y = kon(2, LT_IT_F32);
        CHNE(bin(LT_IR_FADD, LT_IT_F32, x, y, (int64_t)r), LT_V_NONE);
        CHECK(emit() > 0);
        snprintf(want, sizeof want, "         SRNMB %s(0)\n", W[r]);
        CHSUB(T, want);
        CHSUB(T, "         AEBR  F0,F2\n");
        CHSUB(T, "         SRNMB 0(0)\n");
        CHEQ(Z.nerr, 0u);
    }
    PASS();
}
TH_REG("z", 44, "a directed rounding seats the FPC around the operation", z44)

static void z45(void)
{
    int32_t x, y;

    lt_bini(&B);
    x = kon(1, LT_IT_F32);
    y = kon(2, LT_IT_F32);
    CHNE(bin(LT_IR_FADD, LT_IT_F32, x, y, 0), LT_V_NONE);
    CHECK(emit() > 0);
    CHECK(strstr(T, "SRNMB") == NULL);
    PASS();
}
TH_REG("z", 45, "nearest-even leaves the FPC the prologue seated alone", z45)

static void z46(void)
{
    static const uint32_t OP[6] = {
        LT_IR_REDADD, LT_IR_REDAND, LT_IR_REDOR,
        LT_IR_REDXOR, LT_IR_REDMIN, LT_IR_REDMAX
    };

    static const char *const NM[6] = {
        "ADD", "AND", "OR", "XOR", "MIN", "MAX"
    };

    for (uint32_t k = 0; k < 6u; k++) {
        char want[48];

        lt_bini(&B);
        B.wave = 32u;
        CHNE(un(OP[k], LT_IT_U32, kon(7, LT_IT_U32)), LT_V_NONE);
        CHECK(emit() > 0);
        CHEQ(Z.nerr, 0u);
        snprintf(want, sizeof want,
                 "         LTZWOP OP=%s,SRC=%u,LAN=0,WD=32,SG=0\n",
                 NM[k], Z.xsno);
        CHSUB(T, want);
    }
    CHSUB(T, "         LTZWAVE STR=");
    PASS();
}
TH_REG("z", 46, "the six reductions are one call into the macro library", z46)

static void z47(void)
{
    static const uint32_t OP[3] = {
        LT_IR_FFREXPM, LT_IR_FFREXPE, LT_IR_FLDEXP
    };

    for (uint32_t k = 0; k < 3u; k++) {
        lt_bini(&B);
        if (k == 2u) {
            CHNE(bin(OP[k], LT_IT_F32, kon(0x3F800000, LT_IT_F32),
                     kon(1, LT_IT_I32), 0), LT_V_NONE);
        } else {
            CHNE(un(OP[k], LT_IT_F32, kon(0x3F800000, LT_IT_F32)),
                 LT_V_NONE);
        }
        CHECK(emit() > 0);
        CHNE(Z.nerr, 0u);
        CHNE(lt_wn(), 0u);
        CHNE(lt_wat(0), NULL);
        CHEQI(lt_wat(0)->code, LT_W_NOOP);
    }
    PASS();
}
TH_REG("z", 47, "z has no scale and no split, and says so", z47)

/* ---- The barrier the cross-lane family rides on ---- */

static const char *wop(const char *nm, uint32_t sr, uint32_t la,
                       uint32_t wd, uint32_t sg)
{
    static char w[64];

    assert(nm != NULL);
    assert(wd != 0u);

    snprintf(w, sizeof w, "         LTZWOP OP=%s,SRC=%u,LAN=%u,WD=%u,SG=%u\n",
             nm, sr, la, wd, sg);
    return w;
}

static int lan2(uint32_t op, lt_itype_t t, uint32_t wave)
{
    int32_t  a[3];
    uint32_t na = lt_ir_ops[op].arity;

    lt_bini(&B);
    B.wave = wave;
    for (uint32_t k = 1; k < na; k++) a[k] = kon(1, t);
    a[0] = lt_bval(&B);
    if (lt_bemit(&B, op, t, a, na, 0, 0u) != LT_OK) return 0;
    return emit() > 0;
}

static const char *stg(const char *r, uint32_t off)
{
    static char w[64];

    assert(r != NULL);
    assert(off < 1u << 20);

    snprintf(w, sizeof w, "         STG   %s,%u(,R12)\n", r, off);
    return w;
}

static void z48(void)
{
    CHECK(lan2(LT_IR_BALLOT, LT_IT_U32, 32u));
    CHEQ(Z.nerr, 0u);
    CHSUB(T, "SWEEP    DS    0H\n");
    CHSUB(T, stg("R0", Z.reso));
    CHSUB(T, "RS001    DS    0H\n");
    CHSUB(T, "         BRCL  8,RS001\n");
    CHSUB(T, "         LTGR  R8,R8\n");
    CHSUB(T, "         BRCL  7,SWEEP\n");
    PASS();
}
TH_REG("z", 48, "a lane suspends at a barrier and the loop sweeps again",
       z48)

static void z49(void)
{
    CHECK(lan2(LT_IR_BALLOT, LT_IT_U32, 0u));
    CHNE(Z.nerr, 0u);
    CHECK(sawwhy(LT_W_NOWIDTH));
    CHECK(lan2(LT_IR_BALLOT, LT_IT_U32, 24u));
    CHNE(Z.nerr, 0u);
    CHECK(sawwhy(LT_W_BADWIDTH));
    CHECK(lan2(LT_IR_READLANE, LT_IT_U32, 64u));
    CHEQ(Z.nerr, 0u);
    CHSUB(T, wop("SHF", Z.xsno, Z.pitc, 32u, 0u));
    PASS();
}
TH_REG("z", 49, "a wave with no width or a width of twenty-four refuses",
       z49)

static void z50(void)
{
    CHECK(lan2(LT_IR_REDMIN, LT_IT_I64, 64u));
    CHSUB(T, wop("MIN", Z.xsno, 0u, 64u, 1u));
    CHSUB(T, "         LTZWAVE STR=");
    CHSUB(T, ",WID=64,EXE=");
    CHECK(lan2(LT_IR_REDMIN, LT_IT_U8, 32u));
    CHSUB(T, wop("MIN", Z.xsno, 0u, 8u, 0u));
    PASS();
}
TH_REG("z", 50, "the fold is told the type's width and whether it is signed",
       z50)

/* ---- EXEC, which is one bit of the lane's own frame ---- */

static int exec2(uint32_t op)
{
    lt_bini(&B);
    if (lt_bemit(&B, LT_IR_PUSHEXEC, LT_IT_NONE, NULL, 0u, 0, 0u) != LT_OK)
        return 0;
    if (op == (uint32_t)LT_IR_ANDEXEC) {
        int32_t p = kon(1, LT_IT_PRED);

        if (lt_bemit(&B, op, LT_IT_PRED, &p, 1u, 0, 0u) != LT_OK) return 0;
    } else if (op != (uint32_t)LT_IR_PUSHEXEC) {
        if (lt_bemit(&B, op, LT_IT_NONE, NULL, 0u, 0, 0u) != LT_OK) return 0;
    }
    if (op != (uint32_t)LT_IR_POPEXEC
        && lt_bemit(&B, LT_IR_POPEXEC, LT_IT_NONE, NULL, 0u, 0, 0u) != LT_OK)
        return 0;
    return emit() > 0;
}

static void z51(void)
{
    CHECK(exec2(LT_IR_POPEXEC));
    CHEQ(Z.nerr, 0u);
    CHSUB(T, "         LG    R0,40(,R12)\n");
    CHSUB(T, "         STG   R0,48(,R12)\n");
    CHSUB(T, "         LG    R0,48(,R12)\n");
    CHSUB(T, "         STG   R0,40(,R12)\n");
    PASS();
}
TH_REG("z", 51, "a push saves the bit and a pop puts it back", z51)

static void z61(void)
{
    lt_bini(&B);
    CHEQI(lt_bemit(&B, LT_IR_ALLEXEC, LT_IT_NONE, NULL, 0u, 0, 0u), LT_OK);
    CHECK(emit() > 0);
    CHEQ(Z.nerr, 0u);
    CHSUB(T, "         LGHI  R0,1\n");
    CHSUB(T, "         STG   R0,40(,R12)\n");
    PASS();
}
TH_REG("z", 61, "allexec puts the lane's bit back with nothing pushed", z61)

static void z52(void)
{
    CHECK(exec2(LT_IR_ELSEEXEC));
    CHEQ(Z.nerr, 0u);
    CHSUB(T, "         LGHI  R1,1\n");
    CHSUB(T, "         XGR   R0,R1\n");
    CHSUB(T, "         NG    R0,48(,R12)\n");
    CHECK(exec2(LT_IR_ANDEXEC));
    CHEQ(Z.nerr, 0u);
    CHSUB(T, "         NG    R0,48(,R12)\n");
    CHSUB(T, "         STG   R0,48(,R12)\n");
    PASS();
}
TH_REG("z", 52, "an else takes the complement against the saved mask", z52)

static void z53(void)
{
    lt_bini(&B);
    CHEQI(lt_bemit(&B, LT_IR_PUSHEXEC, LT_IT_NONE, NULL, 0u, 0, 0u), LT_OK);
    CHECK(emit() > 0);
    CHECK(refused(LT_W_EXECBAL));

    lt_bini(&B);
    CHEQI(lt_bemit(&B, LT_IR_ELSEEXEC, LT_IT_NONE, NULL, 0u, 0, 0u), LT_OK);
    CHECK(emit() > 0);
    CHNE(Z.nerr, 0u);
    CHECK(refused(LT_W_BADEXEC));
    PASS();
}
TH_REG("z", 53, "a push with no pop and an else with no push both refuse",
       z53)

static void z54(void)
{
    int32_t a[3];

    lt_bini(&B);
    a[0] = kon(0, LT_IT_U64);
    a[1] = kon(0, LT_IT_U64);
    a[2] = kon(1, LT_IT_I32);
    CHEQI(lt_bemit(&B, LT_IR_PUSHEXEC, LT_IT_NONE, NULL, 0u, 0, 0u), LT_OK);
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_I32, a, 3u, 0, 0u), LT_OK);
    CHEQI(lt_bemit(&B, LT_IR_POPEXEC, LT_IT_NONE, NULL, 0u, 0, 0u), LT_OK);
    CHECK(emit() > 0);
    CHEQ(Z.nerr, 0u);
    CHSUB(T, "         LG    R5,64(,R12)\n");
    CHSUB(T, "         LTGR  R5,R5\n");
    PASS();
}
TH_REG("z", 54, "a store under a mask is skipped when the bit is clear", z54)

/* ---- The integer instructions that took a while to arrive ---- */

static int bin2(uint32_t op, lt_itype_t t)
{
    int32_t x, y;

    lt_bini(&B);
    x = kon(100, t);
    y = kon(7, t);
    if (bin(op, t, x, y, 0) == LT_V_NONE) return 0;
    return emit() > 0;
}

static int un2(uint32_t op, lt_itype_t t)
{
    lt_bini(&B);
    if (un(op, t, kon(1, t)) == LT_V_NONE) return 0;
    return emit() > 0;
}

static void z55(void)
{
    CHECK(bin2(LT_IR_IDIV, LT_IT_I32));
    CHSUB(T, "         DSGR  R0,R3\n");
    CHSUB(T, "         CGHI  R3,-1\n");
    CHSUB(T, "         LCGR  R0,R1\n");
    CHEQ(Z.nerr, 0u);
    CHECK(bin2(LT_IR_IREM, LT_IT_U64));
    CHSUB(T, "         DLGR  R0,R3\n");
    CHECK(strstr(T, "DSGR") == NULL);
    CHEQ(Z.nerr, 0u);
    PASS();
}
TH_REG("z", 55, "divide is DSGR signed and DLGR logical, and guards both",
       z55)

static void z56(void)
{
    CHECK(un2(LT_IR_BPOPC, LT_IT_B32));
    CHSUB(T, "         POPCNT R0,R0\n");
    CHSUB(T, "         AHHLR R0,R0,R0\n");
    CHSUB(T, "         SRLG  R0,R0,56\n");
    CHECK(un2(LT_IR_BCLZ, LT_IT_B32));
    CHSUB(T, "         SLLG  R1,R1,32\n");
    CHSUB(T, "         FLOGR R0,R1\n");
    CHSUB(T, "         LGHI  R0,32\n");
    CHECK(un2(LT_IR_BCLZ, LT_IT_B64));
    CHSUB(T, "         FLOGR R0,R1\n");
    CHECK(strstr(T, "SLLG  R1,R1,") == NULL);
    PASS();
}
TH_REG("z", 56, "population count sums its bytes and leading zeros is FLOGR",
       z56)

static void z57(void)
{
    int32_t a[5];

    lt_bini(&B);
    a[1] = kon(1, LT_IT_U64);
    a[2] = kon(0, LT_IT_U64);
    a[3] = kon(5, LT_IT_I32);
    a[0] = lt_bval(&B);
    CHEQI(lt_bemit(&B, LT_IR_ATOMADD, LT_IT_I32, a, 4u, 0, 0u), LT_OK);
    CHECK(emit() > 0);
    CHEQ(Z.nerr, 0u);
    CHSUB(T, "         CS    R0,R3,0(R2)\n");
    CHSUB(T, "         AR    R3,R4\n");

    lt_bini(&B);
    a[1] = kon(1, LT_IT_U64);
    a[2] = kon(0, LT_IT_U64);
    a[3] = kon(5, LT_IT_U64);
    a[4] = kon(6, LT_IT_U64);
    a[0] = lt_bval(&B);
    CHEQI(lt_bemit(&B, LT_IR_ATOMCAS, LT_IT_U64, a, 5u, 0, 0u), LT_OK);
    CHECK(emit() > 0);
    CHSUB(T, "         CSG   R0,R3,0(R2)\n");
    CHECK(strstr(T, "BRC   4,I") == NULL);
    PASS();
}
TH_REG("z", 57, "an atomic is a compare and swap loop, a cas is one swap",
       z57)

static void z58(void)
{
    int32_t a[4];

    lt_bini(&B);
    CHNE(un(LT_IR_BBREV, LT_IT_B32, kon(1, LT_IT_B32)), LT_V_NONE);
    CHECK(emit() > 0);
    CHEQ(Z.nerr, 0u);
    CHSUB(T, "         LGHI  R6,32\n");
    CHSUB(T, "         BRASL R14,LTBREV\n");
    CHSUB(T, "         LTZBITS\n");

    lt_bini(&B);
    a[1] = kon(1, LT_IT_B32); a[2] = a[1]; a[3] = a[1];
    a[0] = lt_bval(&B);
    CHEQI(lt_bemit(&B, LT_IR_BPERM, LT_IT_B32, a, 4u, 0, 0u), LT_OK);
    CHECK(emit() > 0);
    CHEQ(Z.nerr, 0u);
    CHSUB(T, "         SLLG  R4,R4,32\n");
    CHSUB(T, "         BRASL R14,LTBPRM\n");
    PASS();
}
TH_REG("z", 58, "bit reverse and byte permute go out to the macro library",
       z58)

static void z59(void)
{
    CHECK(un2(LT_IR_FSAT, LT_IT_F32));
    CHEQ(Z.nerr, 0u);
    CHSUB(T, "         LG    R0,=XL8'3F80000000000000'\n");
    CHSUB(T, "         CEBR  F0,F2\n");
    CHECK(un2(LT_IR_FSAT, LT_IT_F64));
    CHSUB(T, "         LG    R0,=XL8'3FF0000000000000'\n");
    CHSUB(T, "         CDBR  F0,F2\n");
    PASS();
}
TH_REG("z", 59, "saturate clamps against nought and one of its own width",
       z59)

static void z60(void)
{
    lt_bini(&B);
    CHEQI(lt_bemit(&B, LT_IR_FENCE, LT_IT_NONE, NULL, 0u, 0, 0u), LT_OK);
    CHEQI(lt_bemit(&B, LT_IR_RET, LT_IT_NONE, NULL, 0u, 0, 0u), LT_OK);
    CHECK(emit() > 0);
    CHEQ(Z.nerr, 0u);
    CHSUB(T, "         BRCL  15,LEND\n");
    CHECK(strstr(T, "SWEEP") == NULL);

    lt_bini(&B);
    B.wave = 32u;
    CHEQI(lt_bemit(&B, LT_IR_BAR, LT_IT_NONE, NULL, 0u, 0, 0u), LT_OK);
    CHECK(emit() > 0);
    CHEQ(Z.nerr, 0u);
    CHSUB(T, "RS001    DS    0H\n");
    PASS();
}
TH_REG("z", 60, "a fence costs nothing, a return ends a lane, a barrier does not",
       z60)

static void z62(void)
{
    CHECK(lan2(LT_IR_READFRST, LT_IT_U32, 32u));
    CHEQ(Z.nerr, 0u);
    CHSUB(T, wop("FST", Z.xsno, 0u, 32u, 0u));
    CHSUB(T, "         LTZWAVE STR=");
    PASS();
}
TH_REG("z", 62, "the lowest lane that is on is one more call into the macro library",
       z62)

static void z63(void)
{
    lt_bini(&B);
    CHEQI(lt_bemit(&B, LT_IR_TRAP, LT_IT_NONE, NULL, 0u, 0, 0u), LT_OK);
    CHECK(emit() > 0);
    CHEQ(Z.nerr, 0u);
    CHSUB(T, "         BRCL  15,LTRAP\n");
    CHSUB(T, "LTRAP    DS    0H\n");
    CHSUB(T, "         LTZEXIT RC=12\n");

    lt_bini(&B);
    CHEQI(lt_bemit(&B, LT_IR_EXIT, LT_IT_NONE, NULL, 0u, 0, 0u), LT_OK);
    CHECK(emit() > 0);
    CHECK(strstr(T, "LTRAP") == NULL);
    PASS();
}
TH_REG("z", 63, "a trap leaves the lane loop and the job comes back with a code",
       z63)
