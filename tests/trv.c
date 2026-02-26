/*
 * trv.c — the RV64 back end.
 *
 * (c) 2026 Zane Hambly.
 */

#define _GNU_SOURCE
#include "tharns.h"
#include "lt_why.h"
#include "lt_rv.h"
#include "lt_ptx.h"
#include "lt_cfg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static lt_blk_t  B;
static lt_rmod_t S;
static lt_lnch_t LN;

#if defined(__riscv)
#define GO(r) CHEQI((r), LT_OK)
#else
#define GO(r) do { lt_res_t _r = (r); \
    if (_r == LT_EISA) SKIP("not an RV64 host"); \
    CHEQI(_r, LT_OK); } while (0)
#endif

static int32_t kon(lt_blk_t *b, int64_t v, lt_itype_t t)
{
    int32_t d = lt_bval(b);

    if (lt_bemit(b, LT_IR_CONST, t, &d, 1u, v, 0u) != LT_OK) return LT_V_NONE;
    return d;
}

static int32_t un(lt_blk_t *b, uint32_t op, lt_itype_t t, int32_t s, int64_t im)
{
    int32_t a[2];

    a[0] = lt_bval(b);
    a[1] = s;
    if (lt_bemit(b, op, t, a, (s == LT_V_NONE) ? 1u : 2u, im, 0u) != LT_OK)
        return LT_V_NONE;
    return a[0];
}

static int32_t bin(lt_blk_t *b, uint32_t op, lt_itype_t t, int32_t p, int32_t q)
{
    int32_t a[3];

    a[0] = lt_bval(b);
    a[1] = p;
    a[2] = q;
    if (lt_bemit(b, op, t, a, 3u, 0, 0u) != LT_OK) return LT_V_NONE;
    return a[0];
}

static void rv01(void)
{
    static int32_t va[8], vb[8], vo[8];

    lt_bini(&B);
    int32_t pa = un(&B, LT_IR_ARG, LT_IT_U64, kon(&B, 0, LT_IT_U32), 0);
    int32_t pb = un(&B, LT_IR_ARG, LT_IT_U64, kon(&B, 1, LT_IT_U32), 0);
    int32_t po = un(&B, LT_IR_ARG, LT_IT_U64, kon(&B, 2, LT_IT_U32), 0);
    int32_t i  = un(&B, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    int32_t off = bin(&B, LT_IR_IMUL, LT_IT_U64, i, kon(&B, 4, LT_IT_U64));
    int32_t x = bin(&B, LT_IR_LOAD, LT_IT_I32, pa, off);
    int32_t y = bin(&B, LT_IR_LOAD, LT_IT_I32, pb, off);
    int32_t z = bin(&B, LT_IR_IADD, LT_IT_I32, x, y);
    int32_t st[3];

    st[0] = po; st[1] = off; st[2] = z;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u), LT_OK);

    for (int k = 0; k < 8; k++) { va[k] = k; vb[k] = 100 * k; vo[k] = -1; }

    lt_rini(&S);
    CHEQI(lt_remit(&S, &B), LT_OK);

    memset(&LN, 0, sizeof LN);
    LN.arg[0] = (uint64_t)(uintptr_t)va;
    LN.arg[1] = (uint64_t)(uintptr_t)vb;
    LN.arg[2] = (uint64_t)(uintptr_t)vo;
    LN.lsz[0] = 8u;
    LN.gsz[0] = 1u;

    GO(lt_rrun(&S, &LN));
    for (int k = 0; k < 8; k++) CHEQI(vo[k], 101 * k);
    PASS();
}
TH_REG("rv", 1, "a vector add runs and the numbers come out right", rv01)

static void rv02(void)
{
    static int32_t va[6], vo[6];
    int32_t st[3];

    lt_bini(&B);
    int32_t pa = un(&B, LT_IR_ARG, LT_IT_U64, kon(&B, 0, LT_IT_U32), 0);
    int32_t po = un(&B, LT_IR_ARG, LT_IT_U64, kon(&B, 1, LT_IT_U32), 0);
    int32_t i  = un(&B, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    int32_t off = bin(&B, LT_IR_IMUL, LT_IT_U64, i, kon(&B, 4, LT_IT_U64));
    int32_t x  = bin(&B, LT_IR_LOAD, LT_IT_I32, pa, off);
    int32_t c  = bin(&B, LT_IR_CMP, LT_IT_I32, x, kon(&B, 3, LT_IT_I32));
    int32_t hi = lt_bget(&B, "$hi", 3u);
    int32_t en = lt_bget(&B, "$en", 3u);
    int32_t br[2];

    B.ins[B.nins - 1u].imm = (int64_t)LT_CM_LT;

    br[0] = c; br[1] = hi;
    CHEQI(lt_bemit(&B, LT_IR_BRC, LT_IT_PRED, br, 2u, 0, 0u), LT_OK);

    st[0] = po; st[1] = off; st[2] = kon(&B, 70, LT_IT_I32);
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u), LT_OK);
    CHEQI(lt_bemit(&B, LT_IR_BR, LT_IT_NONE, &en, 1u, 0, 0u), LT_OK);

    CHEQI(lt_bmark(&B, "$hi", 3u), LT_OK);
    st[2] = kon(&B, 7, LT_IT_I32);
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u), LT_OK);
    CHEQI(lt_bmark(&B, "$en", 3u), LT_OK);

    for (int k = 0; k < 6; k++) { va[k] = k; vo[k] = -1; }

    lt_rini(&S);
    CHEQI(lt_remit(&S, &B), LT_OK);

    memset(&LN, 0, sizeof LN);
    LN.arg[0] = (uint64_t)(uintptr_t)va;
    LN.arg[1] = (uint64_t)(uintptr_t)vo;
    LN.lsz[0] = 6u;
    LN.gsz[0] = 1u;

    GO(lt_rrun(&S, &LN));
    for (int k = 0; k < 6; k++) CHEQI(vo[k], (k < 3) ? 7 : 70);
    PASS();
}
TH_REG("rv", 2, "a compare and a branch pick the right side", rv02)

static void rv03(void)
{
    static int32_t vo[4];
    int32_t st[3];

    lt_bini(&B);
    int32_t po = un(&B, LT_IR_ARG, LT_IT_U64, kon(&B, 0, LT_IT_U32), 0);
    int32_t i  = un(&B, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    int32_t off = bin(&B, LT_IR_IMUL, LT_IT_U64, i, kon(&B, 4, LT_IT_U64));

    st[0] = po; st[1] = off; st[2] = kon(&B, 11, LT_IT_I32);
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u), LT_OK);
    CHEQI(lt_bemit(&B, LT_IR_EXIT, LT_IT_NONE, NULL, 0u, 0, 0u), LT_OK);
    st[2] = kon(&B, 99, LT_IT_I32);
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u), LT_OK);

    for (int k = 0; k < 4; k++) vo[k] = -1;

    lt_rini(&S);
    CHEQI(lt_remit(&S, &B), LT_OK);

    memset(&LN, 0, sizeof LN);
    LN.arg[0] = (uint64_t)(uintptr_t)vo;
    LN.lsz[0] = 4u;
    LN.gsz[0] = 1u;

    GO(lt_rrun(&S, &LN));
    for (int k = 0; k < 4; k++) CHEQI(vo[k], 11);
    PASS();
}
TH_REG("rv", 3, "exit ends the lane, not the launch", rv03)

static int32_t fkon(lt_blk_t *b, float v)
{
    union { float f; uint32_t u; } c;

    c.f = v;
    return kon(b, (int64_t)c.u, LT_IT_F32);
}

static void setup(lt_blk_t *b, int32_t *pa, int32_t *po, int32_t *off)
{
    int32_t i;

    lt_bini(b);
    *pa = un(b, LT_IR_ARG, LT_IT_U64, kon(b, 0, LT_IT_U32), 0);
    *po = un(b, LT_IR_ARG, LT_IT_U64, kon(b, 1, LT_IT_U32), 0);
    i   = un(b, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    *off = bin(b, LT_IR_IMUL, LT_IT_U64, i, kon(b, 4, LT_IT_U64));
}

static lt_res_t go(const float *in, float *out, uint32_t n)
{
    memset(&LN, 0, sizeof LN);
    LN.arg[0] = (uint64_t)(uintptr_t)in;
    LN.arg[1] = (uint64_t)(uintptr_t)out;
    LN.lsz[0] = n;
    LN.gsz[0] = 1u;

    lt_rini(&S);
    if (lt_remit(&S, &B) != LT_OK) return LT_EBAD;
    return lt_rrun(&S, &LN);
}

static int near(float a, float b)
{
    float d = a - b;

    return (d < 0.0f ? -d : d) < 1e-5f;
}

static void rv04(void)
{
    static const float in[4] = { 1.5f, 2.25f, -3.0f, 0.5f };
    static float out[4];
    int32_t pa, po, off, st[3];

    setup(&B, &pa, &po, &off);
    int32_t v = bin(&B, LT_IR_LOAD, LT_IT_F32, pa, off);
    int32_t w = bin(&B, LT_IR_FMUL, LT_IT_F32, v, fkon(&B, 3.0f));
    int32_t z = bin(&B, LT_IR_FADD, LT_IT_F32, w, fkon(&B, 0.25f));

    st[0] = po; st[1] = off; st[2] = z;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_F32, st, 3u, 0, 0u), LT_OK);
    GO(go(in, out, 4u));
    for (int k = 0; k < 4; k++) CHECK(near(out[k], in[k] * 3.0f + 0.25f));
    PASS();
}
TH_REG("rv", 4, "float multiply and add come out of the FPU", rv04)

static void rv05(void)
{
    static const float in[4] = { 4.0f, 9.0f, 2.25f, 16.0f };
    static float out[4];
    int32_t pa, po, off, st[3];

    setup(&B, &pa, &po, &off);
    int32_t v = bin(&B, LT_IR_LOAD, LT_IT_F32, pa, off);
    int32_t r = un(&B, LT_IR_FSQRT, LT_IT_F32, v, 0);
    int32_t g = un(&B, LT_IR_FNEG, LT_IT_F32, r, 0);
    int32_t h = un(&B, LT_IR_FABS, LT_IT_F32, g, 0);
    int32_t q = un(&B, LT_IR_FRCP, LT_IT_F32, h, 0);

    st[0] = po; st[1] = off; st[2] = q;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_F32, st, 3u, 0, 0u), LT_OK);
    GO(go(in, out, 4u));
    CHECK(near(out[0], 0.5f));
    CHECK(near(out[1], 1.0f / 3.0f));
    CHECK(near(out[2], 1.0f / 1.5f));
    CHECK(near(out[3], 0.25f));
    PASS();
}
TH_REG("rv", 5, "sqrt, negate, absolute and reciprocal", rv05)

static void rv06(void)
{
    static const float in[4] = { 1.0f, 5.0f, 2.0f, 9.0f };
    static float out[4];
    int32_t pa, po, off, st[3], br[2];

    setup(&B, &pa, &po, &off);
    int32_t v = bin(&B, LT_IR_LOAD, LT_IT_F32, pa, off);
    int32_t c = bin(&B, LT_IR_CMP, LT_IT_F32, v, fkon(&B, 3.0f));
    int32_t hi = lt_bget(&B, "$hi", 3u);
    int32_t en = lt_bget(&B, "$en", 3u);

    B.ins[B.nins - 1u].imm = (int64_t)LT_CM_LT;
    br[0] = c; br[1] = hi;
    CHEQI(lt_bemit(&B, LT_IR_BRC, LT_IT_PRED, br, 2u, 0, 0u), LT_OK);

    st[0] = po; st[1] = off; st[2] = fkon(&B, -1.0f);
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_F32, st, 3u, 0, 0u), LT_OK);
    CHEQI(lt_bemit(&B, LT_IR_BR, LT_IT_NONE, &en, 1u, 0, 0u), LT_OK);
    CHEQI(lt_bmark(&B, "$hi", 3u), LT_OK);
    st[2] = fkon(&B, 1.0f);
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_F32, st, 3u, 0, 0u), LT_OK);
    CHEQI(lt_bmark(&B, "$en", 3u), LT_OK);

    GO(go(in, out, 4u));
    CHECK(near(out[0], 1.0f));
    CHECK(near(out[1], -1.0f));
    CHECK(near(out[2], 1.0f));
    CHECK(near(out[3], -1.0f));
    PASS();
}
TH_REG("rv", 6, "an ordered float compare branches the right way", rv06)

static void rv07(void)
{
    static const float in[4] = { 2.75f, -3.5f, 7.9f, 0.4f };
    static float out[4];
    int32_t pa, po, off, st[3];

    setup(&B, &pa, &po, &off);
    int32_t v = bin(&B, LT_IR_LOAD, LT_IT_F32, pa, off);
    int32_t i = un(&B, LT_IR_CVT, LT_IT_I32, v,
                   LT_CPACK(LT_RM_RNE, LT_IT_F32));
    int32_t j = bin(&B, LT_IR_IADD, LT_IT_I32, i, kon(&B, 10, LT_IT_I32));
    int32_t f = un(&B, LT_IR_CVT, LT_IT_F32, j,
                   LT_CPACK(LT_RM_RNE, LT_IT_I32));

    st[0] = po; st[1] = off; st[2] = f;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_F32, st, 3u, 0, 0u), LT_OK);
    GO(go(in, out, 4u));
    CHECK(near(out[0], 12.0f));
    CHECK(near(out[1], 7.0f));
    CHECK(near(out[2], 17.0f));
    CHECK(near(out[3], 10.0f));
    PASS();
}
TH_REG("rv", 7, "conversion both ways knows the source width", rv07)

static void rv08(void)
{
    static const float in[3] = { 1.0f, 2.0f, 3.0f };
    static float out[3];
    int32_t pa, po, off, st[3], a[4];

    setup(&B, &pa, &po, &off);
    int32_t v = bin(&B, LT_IR_LOAD, LT_IT_F32, pa, off);

    a[0] = lt_bval(&B);
    a[1] = v;
    a[2] = fkon(&B, 4.0f);
    a[3] = fkon(&B, 0.5f);
    CHEQI(lt_bemit(&B, LT_IR_FMA, LT_IT_F32, a, 4u, 0, 0u), LT_OK);

    st[0] = po; st[1] = off; st[2] = a[0];
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_F32, st, 3u, 0, 0u), LT_OK);

    GO(go(in, out, 3u));
    for (int k = 0; k < 3; k++) CHECK(near(out[k], in[k] * 4.0f + 0.5f));
    PASS();
}
TH_REG("rv", 8, "a fused multiply add is fused", rv08)

static const char VADD[] =
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    ".entry vadd (\n"
    "\t.param .u64 pa,\n"
    "\t.param .u64 pb,\n"
    "\t.param .u64 po\n"
    ")\n"
    "{\n"
    "\t.reg .u64 %rd<9>;\n"
    "\t.reg .f32 %f<4>;\n"
    "\tld.param.u64 %rd1, [pa];\n"
    "\tld.param.u64 %rd2, [pb];\n"
    "\tld.param.u64 %rd3, [po];\n"
    "\tmov.u64 %rd4, %tid.x;\n"
    "\tmul.lo.u64 %rd5, %rd4, 4;\n"
    "\tadd.u64 %rd6, %rd1, %rd5;\n"
    "\tld.global.f32 %f1, [%rd6];\n"
    "\tadd.u64 %rd7, %rd2, %rd5;\n"
    "\tld.global.f32 %f2, [%rd7];\n"
    "\tadd.f32 %f3, %f1, %f2;\n"
    "\tadd.u64 %rd8, %rd3, %rd5;\n"
    "\tst.global.f32 [%rd8], %f3;\n"
    "\texit;\n"
    "}\n";

static void rv09(void)
{
    static lt_pmod_t M;
    static lt_vmap_t VM;
    static const float ia[5] = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f };
    static const float ib[5] = { 0.5f, 0.25f, -1.0f, 10.0f, 0.0f };
    static float out[5];
    lt_plex_t lx;
    lt_pel_t  e;

    CHEQI(lt_pmod(&M, VADD, (uint32_t)(sizeof VADD - 1u)), LT_OK);
    CHEQ(M.nfn, 1u);
    CHEQ(M.fns[0].nparam, 3u);
    CHEQI(lt_pseek(&M, 0u, &lx), LT_OK);

    lt_bini(&B);
    lt_vini(&VM);
    for (;;) {
        CHEQI(lt_pel(&lx, &e), LT_OK);
        if (e.kind == LT_PE_END) break;
        CHEQI(lt_pemit(&B, &VM, &M.fns[0], &e), LT_OK);
    }
    CHEQI(lt_bfix(&B), LT_OK);

    lt_rini(&S);
    CHEQI(lt_remit(&S, &B), LT_OK);

    memset(&LN, 0, sizeof LN);
    LN.arg[0] = (uint64_t)(uintptr_t)ia;
    LN.arg[1] = (uint64_t)(uintptr_t)ib;
    LN.arg[2] = (uint64_t)(uintptr_t)out;
    LN.lsz[0] = 5u;
    LN.gsz[0] = 1u;

    GO(lt_rrun(&S, &LN));
    for (int k = 0; k < 5; k++) CHECK(near(out[k], ia[k] + ib[k]));
    PASS();
}
TH_REG("rv", 9, "a PTX kernel goes in and the answers come out", rv09)

static void rv10(void)
{
    static const float in[4] = { 1.0f, 8.0f, 0.5f, 64.0f };
    static float out[4];
    int32_t pa, po, off, st[3];

    setup(&B, &pa, &po, &off);
    int32_t v = bin(&B, LT_IR_LOAD, LT_IT_F32, pa, off);
    int32_t l = un(&B, LT_IR_FLOG2, LT_IT_F32, v, 0);
    int32_t e = un(&B, LT_IR_FEXP2, LT_IT_F32, l, 0);
    int32_t c = un(&B, LT_IR_FCOS, LT_IT_F32, e, 0);

    st[0] = po; st[1] = off; st[2] = c;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_F32, st, 3u, 0, 0u), LT_OK);
    GO(go(in, out, 4u));
    for (int k = 0; k < 4; k++) CHECK(near(out[k], cosf(in[k])));
    PASS();
}
TH_REG("rv", 10, "log2, exp2 and cos reach libm and come back", rv10)

static void rv11(void)
{
    static int32_t cell[2];
    static int32_t got[8];
    int32_t st[3], at[4];

    lt_bini(&B);
    int32_t pc = un(&B, LT_IR_ARG, LT_IT_U64, kon(&B, 0, LT_IT_U32), 0);
    int32_t pg = un(&B, LT_IR_ARG, LT_IT_U64, kon(&B, 1, LT_IT_U32), 0);
    int32_t i  = un(&B, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    int32_t off = bin(&B, LT_IR_IMUL, LT_IT_U64, i, kon(&B, 4, LT_IT_U64));
    int32_t z  = kon(&B, 0, LT_IT_U64);

    at[0] = lt_bval(&B);
    at[1] = pc;
    at[2] = z;
    at[3] = kon(&B, 3, LT_IT_I32);
    CHEQI(lt_bemit(&B, LT_IR_ATOMADD, LT_IT_I32, at, 4u, 0, 0u), LT_OK);

    st[0] = pg; st[1] = off; st[2] = at[0];
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u), LT_OK);

    cell[0] = 0; cell[1] = 0;
    memset(&LN, 0, sizeof LN);
    LN.arg[0] = (uint64_t)(uintptr_t)cell;
    LN.arg[1] = (uint64_t)(uintptr_t)got;
    LN.lsz[0] = 8u;
    LN.gsz[0] = 1u;

    lt_rini(&S);
    CHEQI(lt_remit(&S, &B), LT_OK);
    GO(lt_rrun(&S, &LN));

    CHEQI(cell[0], 24);
    CHEQI(cell[1], 0);
    for (int k = 0; k < 8; k++) CHEQI(got[k], 3 * k);
    PASS();
}
TH_REG("rv", 11, "an atomic add accumulates and returns the old value", rv11)

static lt_res_t goi(const int32_t *in, int32_t *out, uint32_t n)
{
    memset(&LN, 0, sizeof LN);
    LN.arg[0] = (uint64_t)(uintptr_t)in;
    LN.arg[1] = (uint64_t)(uintptr_t)out;
    LN.lsz[0] = n;
    LN.gsz[0] = 1u;

    lt_rini(&S);
    if (lt_remit(&S, &B) != LT_OK) return LT_EBAD;
    return lt_rrun(&S, &LN);
}

static void rv12(void)
{
    static const int32_t in[5] = { 17, -9, 0, 100, 3 };
    static int32_t out[5];
    int32_t pa, po, off, st[3];

    setup(&B, &pa, &po, &off);
    int32_t v = bin(&B, LT_IR_LOAD, LT_IT_I32, pa, off);
    int32_t q = bin(&B, LT_IR_IDIV, LT_IT_I32, v, kon(&B, 4, LT_IT_I32));
    int32_t r = bin(&B, LT_IR_IREM, LT_IT_I32, v, kon(&B, 5, LT_IT_I32));
    int32_t z = bin(&B, LT_IR_IADD, LT_IT_I32, q, r);

    st[0] = po; st[1] = off; st[2] = z;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u), LT_OK);
    GO(goi(in, out, 5u));
    for (int k = 0; k < 5; k++) CHEQI(out[k], in[k] / 4 + in[k] % 5);
    PASS();
}
TH_REG("rv", 12, "signed divide and remainder", rv12)

static void rv13(void)
{
    static const int32_t in[3] = { 7, -7, 0 };
    static int32_t out[3];
    int32_t pa, po, off, st[3];

    setup(&B, &pa, &po, &off);
    int32_t v = bin(&B, LT_IR_LOAD, LT_IT_I32, pa, off);
    int32_t q = bin(&B, LT_IR_IDIV, LT_IT_I32, kon(&B, 42, LT_IT_I32), v);

    st[0] = po; st[1] = off; st[2] = q;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u), LT_OK);
    GO(goi(in, out, 3u));
    CHEQI(out[0], 6);
    CHEQI(out[1], -6);
    CHEQI(out[2], 0);
    PASS();
}
TH_REG("rv", 13, "dividing by zero yields zero rather than a trap", rv13)

static void rv14(void)
{
    static const int32_t in[4] = { 5, -5, 40, 0 };
    static int32_t out[4];
    int32_t pa, po, off, st[3];

    setup(&B, &pa, &po, &off);
    int32_t v = bin(&B, LT_IR_LOAD, LT_IT_I32, pa, off);
    int32_t a = bin(&B, LT_IR_IMIN, LT_IT_I32, v, kon(&B, 10, LT_IT_I32));
    int32_t b = bin(&B, LT_IR_IMAX, LT_IT_I32, a, kon(&B, -2, LT_IT_I32));

    st[0] = po; st[1] = off; st[2] = b;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u), LT_OK);
    GO(goi(in, out, 4u));
    CHEQI(out[0], 5);
    CHEQI(out[1], -2);
    CHEQI(out[2], 10);
    CHEQI(out[3], 0);
    PASS();
}
TH_REG("rv", 14, "min and max clamp on the signed side", rv14)

static void rv15(void)
{
    static const int32_t in[4] = { 0, 1, 0, 9 };
    static int32_t out[4];
    int32_t pa, po, off, st[3], se[4];

    setup(&B, &pa, &po, &off);
    int32_t v = bin(&B, LT_IR_LOAD, LT_IT_I32, pa, off);

    se[0] = lt_bval(&B);
    se[1] = kon(&B, 111, LT_IT_I32);
    se[2] = kon(&B, 222, LT_IT_I32);
    se[3] = v;
    CHEQI(lt_bemit(&B, LT_IR_SEL, LT_IT_I32, se, 4u, 0, 0u), LT_OK);

    st[0] = po; st[1] = off; st[2] = se[0];
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u), LT_OK);
    GO(goi(in, out, 4u));
    CHEQI(out[0], 222);
    CHEQI(out[1], 111);
    CHEQI(out[2], 222);
    CHEQI(out[3], 111);
    PASS();
}
TH_REG("rv", 15, "select takes the predicate's side", rv15)

static void rv16(void)
{
    static const int32_t in[3] = { 65536, 3, -1 };
    static int32_t out[3];
    int32_t pa, po, off, st[3];

    setup(&B, &pa, &po, &off);
    int32_t v = bin(&B, LT_IR_LOAD, LT_IT_U32, pa, off);
    int32_t h = bin(&B, LT_IR_IMULH, LT_IT_U32, v, kon(&B, 65536, LT_IT_U32));

    st[0] = po; st[1] = off; st[2] = h;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_U32, st, 3u, 0, 0u), LT_OK);
    GO(goi(in, out, 3u));
    for (int k = 0; k < 3; k++) {
        uint64_t w = (uint64_t)(uint32_t)in[k] * 65536u;
        CHEQI((uint32_t)out[k], (uint32_t)(w >> 32));
    }
    PASS();
}
TH_REG("rv", 16, "the high half of a multiply is the high half", rv16)

static void rv17(void)
{
    static const int32_t in[4] = { 0, 1, 0x0F0F0F0F, -1 };
    static int32_t out[4];
    int32_t pa, po, off, st[3];

    setup(&B, &pa, &po, &off);
    int32_t v = bin(&B, LT_IR_LOAD, LT_IT_B32, pa, off);
    int32_t c = un(&B, LT_IR_BPOPC, LT_IT_B32, v, 0);

    st[0] = po; st[1] = off; st[2] = c;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_B32, st, 3u, 0, 0u), LT_OK);
    GO(goi(in, out, 4u));
    CHEQI(out[0], 0);
    CHEQI(out[1], 1);
    CHEQI(out[2], 16);
    CHEQI(out[3], 32);
    PASS();
}
TH_REG("rv", 17, "population count", rv17)

static void rv18(void)
{
    static const int32_t in[4] = { 0, 1, 0x40000000, -1 };
    static int32_t out[4];
    int32_t pa, po, off, st[3];

    setup(&B, &pa, &po, &off);
    int32_t v = bin(&B, LT_IR_LOAD, LT_IT_B32, pa, off);
    int32_t c = un(&B, LT_IR_BCLZ, LT_IT_B32, v, 0);

    st[0] = po; st[1] = off; st[2] = c;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_B32, st, 3u, 0, 0u), LT_OK);
    GO(goi(in, out, 4u));
    CHEQI(out[0], 32);
    CHEQI(out[1], 31);
    CHEQI(out[2], 1);
    CHEQI(out[3], 0);
    PASS();
}
TH_REG("rv", 18, "leading zero count, zero included", rv18)

static void rv19(void)
{
    static const int32_t in[3] = { 1, 0x0000000F, (int32_t)0x80000000 };
    static int32_t out[3];
    int32_t pa, po, off, st[3];

    setup(&B, &pa, &po, &off);
    int32_t v = bin(&B, LT_IR_LOAD, LT_IT_B32, pa, off);
    int32_t c = un(&B, LT_IR_BBREV, LT_IT_B32, v, 0);

    st[0] = po; st[1] = off; st[2] = c;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_B32, st, 3u, 0, 0u), LT_OK);
    GO(goi(in, out, 3u));
    CHEQI((uint32_t)out[0], 0x80000000u);
    CHEQI((uint32_t)out[1], 0xF0000000u);
    CHEQI((uint32_t)out[2], 1u);
    PASS();
}
TH_REG("rv", 19, "bit reversal", rv19)

static void rv20(void)
{
    static int32_t cell[8];
    static int32_t got[4];
    int32_t st[3], at[4];
    static const uint32_t ops[4] = {
        LT_IR_ATOMAND, LT_IR_ATOMOR, LT_IR_ATOMMAX, LT_IR_ATOMXCH
    };
    static const int32_t seed[4] = { 0x0F, 0x10, 3, 77 };
    static const int32_t want[4] = { 0x0C, 0x1C, 9, 55 };

    for (int k = 0; k < 4; k++) {
        lt_bini(&B);
        int32_t pc = un(&B, LT_IR_ARG, LT_IT_U64, kon(&B, 0, LT_IT_U32), 0);
        int32_t pg = un(&B, LT_IR_ARG, LT_IT_U64, kon(&B, 1, LT_IT_U32), 0);
        int32_t z  = kon(&B, 0, LT_IT_U64);

        at[0] = lt_bval(&B);
        at[1] = pc;
        at[2] = z;
        at[3] = kon(&B, (k == 3) ? 55 : ((k == 2) ? 9 : 0x1C), LT_IT_I32);
        CHEQI(lt_bemit(&B, ops[k], LT_IT_I32, at, 4u, 0, 0u), LT_OK);

        st[0] = pg; st[1] = z; st[2] = at[0];
        CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u), LT_OK);

        cell[0] = seed[k];
        memset(&LN, 0, sizeof LN);
        LN.arg[0] = (uint64_t)(uintptr_t)cell;
        LN.arg[1] = (uint64_t)(uintptr_t)&got[k];
        LN.lsz[0] = 1u;
        LN.gsz[0] = 1u;

        lt_rini(&S);
        CHEQI(lt_remit(&S, &B), LT_OK);
        GO(lt_rrun(&S, &LN));
        CHEQI(got[k], seed[k]);
        CHEQI(cell[0], want[k]);
    }
    PASS();
}
TH_REG("rv", 20, "atomic and, or, max and exchange return the old value", rv20)

static void rv21(void)
{
    static int32_t cell[2];
    static int32_t got[2];
    int32_t st[3], at[5];

    lt_bini(&B);
    int32_t pc = un(&B, LT_IR_ARG, LT_IT_U64, kon(&B, 0, LT_IT_U32), 0);
    int32_t pg = un(&B, LT_IR_ARG, LT_IT_U64, kon(&B, 1, LT_IT_U32), 0);
    int32_t z  = kon(&B, 0, LT_IT_U64);

    at[0] = lt_bval(&B);
    at[1] = pc;
    at[2] = z;
    at[3] = kon(&B, 5, LT_IT_I32);
    at[4] = kon(&B, 99, LT_IT_I32);
    CHEQI(lt_bemit(&B, LT_IR_ATOMCAS, LT_IT_I32, at, 5u, 0, 0u), LT_OK);

    st[0] = pg; st[1] = z; st[2] = at[0];
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u), LT_OK);

    cell[0] = 5;
    memset(&LN, 0, sizeof LN);
    LN.arg[0] = (uint64_t)(uintptr_t)cell;
    LN.arg[1] = (uint64_t)(uintptr_t)got;
    LN.lsz[0] = 1u;
    LN.gsz[0] = 1u;

    lt_rini(&S);
    CHEQI(lt_remit(&S, &B), LT_OK);
    GO(lt_rrun(&S, &LN));
    CHEQI(got[0], 5);
    CHEQI(cell[0], 99);

    cell[0] = 7;
    GO(lt_rrun(&S, &LN));
    CHEQI(got[0], 7);
    CHEQI(cell[0], 7);
    PASS();
}
TH_REG("rv", 21, "compare and swap only swaps when it matches", rv21)

static void rv22(void)
{
    static const float in[4] = { 2.75f, -2.75f, 3.0f, -0.5f };
    static float out[4];
    int32_t pa, po, off, st[3];

    setup(&B, &pa, &po, &off);
    int32_t v = bin(&B, LT_IR_LOAD, LT_IT_F32, pa, off);
    int32_t a = un(&B, LT_IR_FFLOOR, LT_IT_F32, v, 0);
    int32_t c = un(&B, LT_IR_FCEIL, LT_IT_F32, v, 0);
    int32_t z = bin(&B, LT_IR_FADD, LT_IT_F32, a, c);

    st[0] = po; st[1] = off; st[2] = z;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_F32, st, 3u, 0, 0u), LT_OK);
    GO(go(in, out, 4u));
    CHECK(near(out[0], 2.0f + 3.0f));
    CHECK(near(out[1], -3.0f + -2.0f));
    CHECK(near(out[2], 6.0f));
    CHECK(near(out[3], -1.0f + 0.0f));
    PASS();
}
TH_REG("rv", 22, "floor and ceiling round the right way", rv22)

static void rv23(void)
{
    static int32_t cell[1];
    static int32_t log[8];
    int32_t st[3], at[4];

    lt_bini(&B);
    int32_t pc = un(&B, LT_IR_ARG, LT_IT_U64, kon(&B, 0, LT_IT_U32), 0);
    int32_t pl = un(&B, LT_IR_ARG, LT_IT_U64, kon(&B, 1, LT_IT_U32), 0);
    int32_t i  = un(&B, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    int32_t z  = kon(&B, 0, LT_IT_U64);
    int32_t f4 = kon(&B, 4, LT_IT_U64);

    at[0] = lt_bval(&B); at[1] = pc; at[2] = z; at[3] = kon(&B, 1, LT_IT_I32);
    CHEQI(lt_bemit(&B, LT_IR_ATOMADD, LT_IT_I32, at, 4u, 0, 0u), LT_OK);
    int32_t o1 = bin(&B, LT_IR_IMUL, LT_IT_U64, at[0], f4);
    st[0] = pl; st[1] = o1; st[2] = i;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u), LT_OK);

    CHEQI(lt_bemit(&B, LT_IR_BAR, LT_IT_NONE, NULL, 0u, 0, 0u), LT_OK);

    at[0] = lt_bval(&B); at[1] = pc; at[2] = z; at[3] = kon(&B, 1, LT_IT_I32);
    CHEQI(lt_bemit(&B, LT_IR_ATOMADD, LT_IT_I32, at, 4u, 0, 0u), LT_OK);
    int32_t o2 = bin(&B, LT_IR_IMUL, LT_IT_U64, at[0], f4);
    st[0] = pl; st[1] = o2; st[2] = i;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u), LT_OK);
    CHEQI(lt_bemit(&B, LT_IR_EXIT, LT_IT_NONE, NULL, 0u, 0, 0u), LT_OK);

    cell[0] = 0;
    for (int k = 0; k < 8; k++) log[k] = -9;
    memset(&LN, 0, sizeof LN);
    LN.arg[0] = (uint64_t)(uintptr_t)cell;
    LN.arg[1] = (uint64_t)(uintptr_t)log;
    LN.lsz[0] = 4u;
    LN.gsz[0] = 1u;

    lt_rini(&S);
    CHEQI(lt_remit(&S, &B), LT_OK);
    GO(lt_rrun(&S, &LN));

    CHEQI(cell[0], 8);
    for (int k = 0; k < 4; k++) CHEQI(log[k], k);
    for (int k = 0; k < 4; k++) CHEQI(log[4 + k], k);
    PASS();
}
TH_REG("rv", 23, "a barrier splits the lanes into two ordered rounds", rv23)

static void rv24(void)
{
    static const int32_t in[4] = { 10, 20, 30, 40 };
    static int32_t out[4];
    int32_t pa, po, off, st[3];

    setup(&B, &pa, &po, &off);
    int32_t v = bin(&B, LT_IR_LOAD, LT_IT_I32, pa, off);
    int32_t z = kon(&B, 0, LT_IT_U64);

    st[0] = z; st[1] = off; st[2] = v;
    CHEQI(lt_bemit(&B, LT_IR_SSTORE, LT_IT_I32, st, 3u, 0, 0u), LT_OK);
    CHEQI(lt_bemit(&B, LT_IR_BAR, LT_IT_NONE, NULL, 0u, 0, 0u), LT_OK);

    int32_t i  = un(&B, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    int32_t j  = bin(&B, LT_IR_IADD, LT_IT_U64, i, kon(&B, 1, LT_IT_U64));
    int32_t m  = bin(&B, LT_IR_BAND, LT_IT_U64, j, kon(&B, 3, LT_IT_U64));
    int32_t o2 = bin(&B, LT_IR_IMUL, LT_IT_U64, m, kon(&B, 4, LT_IT_U64));
    int32_t w  = bin(&B, LT_IR_SLOAD, LT_IT_I32, z, o2);

    st[0] = po; st[1] = off; st[2] = w;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u), LT_OK);
    CHEQI(lt_bemit(&B, LT_IR_EXIT, LT_IT_NONE, NULL, 0u, 0, 0u), LT_OK);

    B.smem = 16u;

    GO(goi(in, out, 4u));
    CHEQI(out[0], 20);
    CHEQI(out[1], 30);
    CHEQI(out[2], 40);
    CHEQI(out[3], 10);
    PASS();
}
TH_REG("rv", 24, "a lane reads what a later lane wrote to shared", rv24)

static void rv25(void)
{
    static const int32_t in[3] = { -1, 7, 0 };
    static int32_t out[3];
    int32_t pa, po, off, st[3];

    setup(&B, &pa, &po, &off);
    int32_t v = bin(&B, LT_IR_LOAD, LT_IT_U32, pa, off);
    int32_t c = bin(&B, LT_IR_CMP, LT_IT_U32, v, kon(&B, -1, LT_IT_U32));

    B.ins[B.nins - 1u].imm = (int64_t)LT_CM_EQ;
    st[0] = po; st[1] = off; st[2] = c;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u), LT_OK);
    GO(goi(in, out, 3u));
    CHEQI(out[0], 1);
    CHEQI(out[1], 0);
    CHEQI(out[2], 0);
    PASS();
}
TH_REG("rv", 25, "a u32 constant of -1 equals a u32 load of -1", rv25)

static void rv26(void)
{
    static float in[4];
    static float out[4];
    static const uint32_t modes[4] = { LT_CM_LT, LT_CM_NEU, LT_CM_NUM, LT_CM_GEU };
    static const int32_t want[4][4] = {
        { 1, 0, 0, 0 }, { 1, 1, 1, 0 }, { 1, 1, 0, 1 }, { 0, 1, 1, 1 }
    };
    int32_t pa, po, off, st[3], se[4];

    in[0] = 1.0f; in[1] = 3.0f; in[2] = nanf(""); in[3] = 2.0f;
    for (int k = 0; k < 4; k++) {
        setup(&B, &pa, &po, &off);
        int32_t v = bin(&B, LT_IR_LOAD, LT_IT_F32, pa, off);
        int32_t c = bin(&B, LT_IR_CMP, LT_IT_F32, v, fkon(&B, 2.0f));
        B.ins[B.nins - 1u].imm = (int64_t)modes[k];
        se[0] = lt_bval(&B);
        se[1] = fkon(&B, 1.0f);
        se[2] = fkon(&B, 0.0f);
        se[3] = c;
        CHEQI(lt_bemit(&B, LT_IR_SEL, LT_IT_F32, se, 4u, 0, 0u), LT_OK);

        st[0] = po; st[1] = off; st[2] = se[0];
        CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_F32, st, 3u, 0, 0u), LT_OK);
        GO(go(in, out, 4u));
        for (int i = 0; i < 4; i++) CHEQI((int32_t)out[i], want[k][i]);
    }
    PASS();
}
TH_REG("rv", 26, "float compares know ordered from unordered", rv26)

/* ---- What one lane can see of the others ---- */

static int32_t pred(lt_blk_t *b, int32_t i, int64_t k, uint32_t mode)
{
    int32_t a[3];

    a[0] = lt_bval(b);
    a[1] = i;
    a[2] = kon(b, k, LT_IT_U64);
    if (lt_bemit(b, LT_IR_CMP, LT_IT_U64, a, 3u, (int64_t)mode, 0u) != LT_OK)
        return LT_V_NONE;
    return a[0];
}

static int wave(lt_blk_t *b, int32_t v, uint32_t *out)
{
    int32_t i  = un(b, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    int32_t st[3];

    b->wave = 8u;
    st[0] = un(b, LT_IR_ARG, LT_IT_U64, kon(b, 0, LT_IT_U32), 0);
    st[1] = bin(b, LT_IR_IMUL, LT_IT_U64, i, kon(b, 4, LT_IT_U64));
    st[2] = v;
    if (lt_bemit(b, LT_IR_STORE, LT_IT_U32, st, 3u, 0, 0u) != LT_OK) return 1;

    memset(&LN, 0, sizeof LN);
    LN.arg[0] = (uint64_t)(uintptr_t)out;
    LN.lsz[0] = 8u;
    LN.gsz[0] = 1u;
    lt_rini(&S);
    return lt_remit(&S, b) != LT_OK;
}

static void rv27(void)
{
    static uint32_t vo[8];
    int32_t i, c, v;

    lt_bini(&B);
    i = un(&B, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    c = pred(&B, i, 4, LT_CM_LT);
    v = un(&B, LT_IR_BALLOT, LT_IT_U32, c, 0);
    CHEQI(wave(&B, v, vo), 0);
    GO(lt_rrun(&S, &LN));

    for (int k = 0; k < 8; k++) CHEQX(vo[k], 0x0Fu);
    PASS();
}
TH_REG("rv", 27, "ballot answers for the whole wave, not for one lane", rv27)

static void rv28(void)
{
    static uint32_t vo[8];
    int32_t i, s, d, v;

    lt_bini(&B);
    i = un(&B, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    d = bin(&B, LT_IR_IMUL, LT_IT_U32, i, kon(&B, 100, LT_IT_U32));
    s = bin(&B, LT_IR_ISUB, LT_IT_U32, kon(&B, 7, LT_IT_U32), i);
    v = bin(&B, LT_IR_SHUFFLE, LT_IT_U32, d, s);
    CHEQI(wave(&B, v, vo), 0);
    GO(lt_rrun(&S, &LN));

    for (int k = 0; k < 8; k++) CHEQX(vo[k], (uint32_t)((7 - k) * 100));
    PASS();
}
TH_REG("rv", 28, "shuffle reads the lane it was asked for", rv28)

static void rv29(void)
{
    static uint32_t vo[8];
    int32_t i, c, v;

    lt_bini(&B);
    i = un(&B, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    c = pred(&B, i, 4, LT_CM_LT);
    v = un(&B, LT_IR_VANY, LT_IT_U32, c, 0);
    CHEQI(wave(&B, v, vo), 0);
    GO(lt_rrun(&S, &LN));

    for (int k = 0; k < 8; k++) CHEQX(vo[k], 1u);
    PASS();
}
TH_REG("rv", 29, "any is true in a lane where the condition is not", rv29)

static void rv30(void)
{
    static uint32_t vo[8];
    int32_t i, c, v;

    lt_bini(&B);
    i = un(&B, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    c = pred(&B, i, 4, LT_CM_LT);
    v = un(&B, LT_IR_VALL, LT_IT_U32, c, 0);
    CHEQI(wave(&B, v, vo), 0);
    GO(lt_rrun(&S, &LN));

    for (int k = 0; k < 8; k++) CHEQX(vo[k], 0u);
    PASS();
}
TH_REG("rv", 30, "all is false in a lane where the condition is true", rv30)

static int32_t binr(lt_blk_t *b, uint32_t op, lt_itype_t t, int32_t p,
                    int32_t q, int64_t rm)
{
    int32_t a[3];

    a[0] = lt_bval(b);
    a[1] = p;
    a[2] = q;
    if (lt_bemit(b, op, t, a, 3u, rm, 0u) != LT_OK) return LT_V_NONE;
    return a[0];
}

static void aput(lt_blk_t *b, int32_t po, int64_t off, int32_t v,
                 lt_itype_t t)
{
    int32_t st[3];

    st[0] = po;
    st[1] = kon(b, off, LT_IT_U64);
    st[2] = v;
    (void)lt_bemit(b, LT_IR_STORE, t, st, 3u, 0, 0u);
}

static void rv31(void)
{
    static const uint32_t W32[LT_RM_COUNT][4] = {
        { 0x3EAAAAABu, 0xBEAAAAABu, 0x3FB504F3u, 0x4C000001u },
        { 0x3EAAAAAAu, 0xBEAAAAABu, 0x3FB504F3u, 0x4C000000u },
        { 0x3EAAAAABu, 0xBEAAAAAAu, 0x3FB504F4u, 0x4C000001u },
        { 0x3EAAAAAAu, 0xBEAAAAAAu, 0x3FB504F3u, 0x4C000000u }
    };
    static const uint64_t W64[LT_RM_COUNT] = {
        0x3FD5555555555555ull, 0x3FD5555555555555ull,
        0x3FD5555555555556ull, 0x3FD5555555555555ull
    };
    static uint64_t vo[4];

    TH_NEEDHOST();
    for (uint32_t m = 0; m < (uint32_t)LT_RM_COUNT; m++) {
        int32_t po, one, three, mone, two, dl, dh;

        lt_bini(&B);
        po    = un(&B, LT_IR_ARG, LT_IT_U64, kon(&B, 0, LT_IT_U32), 0);
        one   = kon(&B, 0x3F800000, LT_IT_F32);
        three = kon(&B, 0x40400000, LT_IT_F32);
        mone  = kon(&B, 0xBF800000, LT_IT_F32);
        two   = kon(&B, 0x40000000, LT_IT_F32);
        dl    = kon(&B, 0x3FF0000000000000ll, LT_IT_F64);
        dh    = kon(&B, 0x4008000000000000ll, LT_IT_F64);

        aput(&B, po, 0, binr(&B, LT_IR_FDIV, LT_IT_F32, one, three, m),
             LT_IT_B32);
        aput(&B, po, 4, binr(&B, LT_IR_FDIV, LT_IT_F32, mone, three, m),
             LT_IT_B32);
        aput(&B, po, 8, un(&B, LT_IR_FSQRT, LT_IT_F32, two, (int64_t)m),
             LT_IT_B32);
        aput(&B, po, 12, un(&B, LT_IR_CVT, LT_IT_F32,
                            kon(&B, 33554435, LT_IT_I32),
                            LT_CPACK(m, LT_IT_I32)), LT_IT_B32);
        aput(&B, po, 16, binr(&B, LT_IR_FDIV, LT_IT_F64, dl, dh, m),
             LT_IT_B64);

        memset(vo, 0, sizeof vo);
        lt_rini(&S);
        CHEQI(lt_remit(&S, &B), LT_OK);

        memset(&LN, 0, sizeof LN);
        LN.arg[0] = (uint64_t)(uintptr_t)vo;
        LN.lsz[0] = 1u;
        LN.gsz[0] = 1u;
        GO(lt_rrun(&S, &LN));

        CHEQX((uint32_t)vo[0], W32[m][0]);
        CHEQX((uint32_t)(vo[0] >> 32), W32[m][1]);
        CHEQX((uint32_t)vo[1], W32[m][2]);
        CHEQX((uint32_t)(vo[1] >> 32), W32[m][3]);
        CHEQX(vo[2], W64[m]);
    }
    PASS();
}
TH_REG("rv", 31, "the rm field carries all four roundings at f32 and f64", rv31)

static void rv32(void)
{
    int32_t a[3];

    lt_bini(&B);
    a[1] = kon(&B, 0x3C00, LT_IT_F16);
    a[2] = kon(&B, 0x1200, LT_IT_F16);
    a[0] = lt_bval(&B);
    CHEQI(lt_bemit(&B, LT_IR_FADD, LT_IT_F16, a, 3u, LT_RM_RTZ, 0u), LT_OK);

    lt_wclr();
    lt_rini(&S);
    CHNE(lt_remit(&S, &B), LT_OK);
    CHNE(lt_wn(), 0u);
    CHNE(lt_wat(0), NULL);
    CHEQI(lt_wat(0)->code, LT_W_NORND);
    PASS();
}
TH_REG("rv", 32, "no Zfh, so f16 narrows at nearest-even and refuses the rest", rv32)

static void rv33(void)
{
    int32_t a[3];

    lt_bini(&B);
    a[1] = kon(&B, 0x3F80, LT_IT_BF16);
    a[2] = kon(&B, 0x3B00, LT_IT_BF16);
    a[0] = lt_bval(&B);
    CHEQI(lt_bemit(&B, LT_IR_FADD, LT_IT_BF16, a, 3u, LT_RM_RTP, 0u), LT_OK);

    lt_wclr();
    lt_rini(&S);
    CHNE(lt_remit(&S, &B), LT_OK);
    CHNE(lt_wn(), 0u);
    CHNE(lt_wat(0), NULL);
    CHEQI(lt_wat(0)->code, LT_W_NORND);
    PASS();
}
TH_REG("rv", 33, "bf16 narrows by hand at nearest-even, so it refuses", rv33)

#if defined(__riscv)

static void half1(lt_blk_t *b, lt_itype_t t)
{
    int32_t p, i, o, h, f, g, st[3];

    lt_bini(b);
    p = un(b, LT_IR_ARG, LT_IT_U64, kon(b, 0, LT_IT_U32), 0);
    i = un(b, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    o = bin(b, LT_IR_IMUL, LT_IT_U64, i, kon(b, 2, LT_IT_U64));
    h = bin(b, LT_IR_LOAD, LT_IT_B16, p, o);
    f = un(b, LT_IR_MOV, t, h, 0);
    g = un(b, LT_IR_CVT, LT_IT_F32, f, LT_CPACK(LT_RM_RNE, t));
    st[0] = p; st[1] = o;
    st[2] = un(b, LT_IR_CVT, t, g, LT_CPACK(LT_RM_RNE, LT_IT_F32));
    (void)lt_bemit(b, LT_IR_STORE, LT_IT_B16, st, 3u, 0, 0u);
}

static uint32_t hnan(uint32_t v, lt_itype_t t)
{
    uint32_t e = (t == LT_IT_BF16) ? 0x7F80u : 0x7C00u;
    uint32_t f = (t == LT_IT_BF16) ? 0x007Fu : 0x03FFu;
    uint32_t q = (t == LT_IT_BF16) ? 0x7FC0u : 0x7E00u;

    if ((v & e) != e || (v & f) == 0u) return v;
    return q;
}

static int hsweep(lt_itype_t t)
{
    static uint16_t buf[8];
    uint32_t        bad = 0u;

    half1(&B, t);
    lt_rini(&S);
    if (lt_remit(&S, &B) != LT_OK) return -1;

    for (uint32_t k = 0; k < 65536u; k += 8u) {
        for (uint32_t j = 0; j < 8u; j++) buf[j] = (uint16_t)(k + j);
        memset(&LN, 0, sizeof LN);
        LN.arg[0] = (uint64_t)(uintptr_t)buf;
        LN.lsz[0] = 8u;
        LN.gsz[0] = 1u;
        if (lt_rrun(&S, &LN) != LT_OK) return -1;
        for (uint32_t j = 0; j < 8u; j++)
            if (buf[j] != (uint16_t)hnan(k + j, t)) bad++;
    }
    return (int)bad;
}

static void wide(lt_blk_t *b)
{
    int32_t p, i, o, z, x, h, st[3];

    lt_bini(b);
    b->lmem = 64u;
    for (uint32_t k = 0; k < 400u; k++) (void)kon(b, (int64_t)k, LT_IT_U64);

    p = un(b, LT_IR_ARG, LT_IT_U64, kon(b, 0, LT_IT_U32), 0);
    i = un(b, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    o = bin(b, LT_IR_IMUL, LT_IT_U64, i, kon(b, 4, LT_IT_U64));
    z = kon(b, 0, LT_IT_U64);

    x = bin(b, LT_IR_LOAD, LT_IT_I32, p, o);
    st[0] = z; st[1] = o; st[2] = x;
    (void)lt_bemit(b, LT_IR_LSTORE, LT_IT_I32, st, 3u, 0, 0u);
    x = bin(b, LT_IR_LLOAD, LT_IT_I32, z, o);
    x = bin(b, LT_IR_IADD, LT_IT_I32, x, kon(b, 7, LT_IT_I32));

    h = un(b, LT_IR_MOV, LT_IT_F16, kon(b, 0x3C00, LT_IT_F16), 0);
    h = un(b, LT_IR_CVT, LT_IT_F32, h, LT_CPACK(LT_RM_RNE, LT_IT_F16));
    h = un(b, LT_IR_CVT, LT_IT_I32, h, LT_CPACK(LT_RM_RNE, LT_IT_F32));
    x = bin(b, LT_IR_IADD, LT_IT_I32, x, h);

    st[0] = p; st[1] = o; st[2] = x;
    (void)lt_bemit(b, LT_IR_STORE, LT_IT_I32, st, 3u, 0, 0u);
}

#endif

static void rv34(void)
{
#if defined(__riscv)
    CHEQI(hsweep(LT_IT_F16), 0);
    PASS();
#else
    SKIP("not an RV64 host");
#endif
}
TH_REG("rv", 34, "every one of the 65536 f16 patterns widens and narrows back", rv34)

static void rv35(void)
{
#if defined(__riscv)
    CHEQI(hsweep(LT_IT_BF16), 0);
    PASS();
#else
    SKIP("not an RV64 host");
#endif
}
TH_REG("rv", 35, "and every bf16 pattern too", rv35)

static void rv36(void)
{
#if defined(__riscv)
    static int32_t vo[8];

    wide(&B);
    lt_rini(&S);
    CHEQI(lt_remit(&S, &B), LT_OK);
    CHECK(S.slot[B.nval - 1u] > 2047);

    for (int k = 0; k < 8; k++) vo[k] = 100 + k;
    memset(&LN, 0, sizeof LN);
    LN.arg[0] = (uint64_t)(uintptr_t)vo;
    LN.lsz[0] = 8u;
    LN.gsz[0] = 1u;
    CHEQI(lt_rrun(&S, &LN), LT_OK);
    for (int k = 0; k < 8; k++) CHEQI(vo[k], 100 + k + 8);
    PASS();
#else
    SKIP("not an RV64 host");
#endif
}
TH_REG("rv", 36, "a frame past the twelve-bit offset still reaches its slots", rv36)

static void rv37(void)
{
    static uint32_t vo[8];
    int32_t i, v;

    lt_bini(&B);
    i = un(&B, LT_IR_SREG, LT_IT_U32, LT_V_NONE, LT_SR_LID_X);
    v = un(&B, LT_IR_REDADD, LT_IT_U32, i, 0);
    CHEQI(wave(&B, v, vo), 0);
    GO(lt_rrun(&S, &LN));

    for (int k = 0; k < 8; k++) CHEQX(vo[k], 28u);
    PASS();
}
TH_REG("rv", 37, "redadd sums the whole wave and hands every lane the sum", rv37)

static void rv38(void)
{
    static uint32_t vo[8];
    int32_t i, v;

    lt_bini(&B);
    i = un(&B, LT_IR_SREG, LT_IT_I32, LT_V_NONE, LT_SR_LID_X);
    i = bin(&B, LT_IR_ISUB, LT_IT_I32, kon(&B, 3, LT_IT_I32), i);
    v = un(&B, LT_IR_REDMIN, LT_IT_I32, i, 0);
    CHEQI(wave(&B, v, vo), 0);
    GO(lt_rrun(&S, &LN));

    for (int k = 0; k < 8; k++) CHEQX(vo[k], 0xFFFFFFFCu);
    PASS();
}
TH_REG("rv", 38, "redmin at i32 minds the sign, and unsigned would not", rv38)

static void rv39(void)
{
    static uint32_t vo[8];
    int32_t i, c, v, a[1];

    lt_bini(&B);
    i = un(&B, LT_IR_SREG, LT_IT_U32, LT_V_NONE, LT_SR_LID_X);
    c = pred(&B, un(&B, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X),
             4, LT_CM_LT);
    a[0] = LT_V_NONE;
    CHEQI(lt_bemit(&B, LT_IR_PUSHEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);
    a[0] = c;
    CHEQI(lt_bemit(&B, LT_IR_ANDEXEC, LT_IT_PRED, a, 1u, 0, 0u), LT_OK);
    v = un(&B, LT_IR_REDADD, LT_IT_U32, i, 0);
    a[0] = LT_V_NONE;
    CHEQI(lt_bemit(&B, LT_IR_POPEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);

    for (int k = 0; k < 8; k++) vo[k] = 0xDEADu;
    CHEQI(wave(&B, v, vo), 0);
    GO(lt_rrun(&S, &LN));

    for (int k = 0; k < 4; k++) CHEQX(vo[k], 6u);
    for (int k = 4; k < 8; k++) CHEQX(vo[k], 0u);
    PASS();
}
TH_REG("rv", 39, "a lane whose bit is clear puts the identity in, not its value", rv39)

static int32_t arms(lt_blk_t *b, int32_t *v)
{
    int32_t i = un(b, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    int32_t c = pred(b, i, 4, LT_CM_LT);
    int32_t a[2];

    *v = kon(b, 0, LT_IT_U32);
    a[0] = LT_V_NONE;
    if (lt_bemit(b, LT_IR_PUSHEXEC, LT_IT_NONE, a, 0u, 0, 0u) != LT_OK)
        return LT_V_NONE;
    a[0] = c;
    if (lt_bemit(b, LT_IR_ANDEXEC, LT_IT_PRED, a, 1u, 0, 0u) != LT_OK)
        return LT_V_NONE;
    return c;
}

static void rv40(void)
{
    static uint32_t vo[8];
    int32_t v = LT_V_NONE, a[2];

    lt_bini(&B);
    CHNE(arms(&B, &v), LT_V_NONE);
    a[0] = v; a[1] = kon(&B, 0xAA, LT_IT_U32);
    CHEQI(lt_bemit(&B, LT_IR_MOV, LT_IT_U32, a, 2u, 0, 0u), LT_OK);
    a[0] = LT_V_NONE;
    CHEQI(lt_bemit(&B, LT_IR_ELSEEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);
    a[0] = v; a[1] = kon(&B, 0xBB, LT_IT_U32);
    CHEQI(lt_bemit(&B, LT_IR_MOV, LT_IT_U32, a, 2u, 0, 0u), LT_OK);
    a[0] = LT_V_NONE;
    CHEQI(lt_bemit(&B, LT_IR_POPEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);

    for (int k = 0; k < 8; k++) vo[k] = 0xDEADu;
    CHEQI(wave(&B, v, vo), 0);
    GO(lt_rrun(&S, &LN));

    for (int k = 0; k < 4; k++) CHEQX(vo[k], 0xAAu);
    for (int k = 4; k < 8; k++) CHEQX(vo[k], 0xBBu);
    PASS();
}
TH_REG("rv", 40, "the else arm runs in the lanes the if arm did not", rv40)

static void rv41(void)
{
    static uint32_t vo[8];
    int32_t v = LT_V_NONE, m, a[1];

    lt_bini(&B);
    CHNE(arms(&B, &v), LT_V_NONE);
    m = un(&B, LT_IR_READEXEC, LT_IT_U32, LT_V_NONE, 0);
    a[0] = LT_V_NONE;
    CHEQI(lt_bemit(&B, LT_IR_POPEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);

    for (int k = 0; k < 8; k++) vo[k] = 0xDEADu;
    CHEQI(wave(&B, m, vo), 0);
    GO(lt_rrun(&S, &LN));

    for (int k = 0; k < 4; k++) CHEQX(vo[k], 0x0Fu);
    PASS();
}
TH_REG("rv", 41, "readexec is the mask of the lanes still running", rv41)

/* ---- Lanes that meet at a fold ---- */

static void ropt(const char *v)
{
    static char e[48];

    (void)snprintf(e, sizeof e, "LT_OPT=%s", v);
    (void)putenv(e);
    (void)lt_cfini();
}

static int skfold(void)
{
    int32_t i, c, g, v, po, off, sk, en, st[3], br[2];

    lt_bini(&B);
    B.wave = 8u;
    po  = un(&B, LT_IR_ARG, LT_IT_U64, kon(&B, 0, LT_IT_U32), 0);
    i   = un(&B, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    off = bin(&B, LT_IR_IMUL, LT_IT_U64, i, kon(&B, 4, LT_IT_U64));
    sk  = lt_bget(&B, "$sk", 3u);
    en  = lt_bget(&B, "$en", 3u);
    c   = pred(&B, i, 4, LT_CM_LT);
    br[0] = c; br[1] = sk;
    if (lt_bemit(&B, LT_IR_BRC, LT_IT_PRED, br, 2u, 0, 0u) != LT_OK) return 1;
    g = pred(&B, i, 4, LT_CM_GE);
    v = un(&B, LT_IR_VALL, LT_IT_U32, g, 0);
    st[0] = po; st[1] = off; st[2] = v;
    if (lt_bemit(&B, LT_IR_STORE, LT_IT_U32, st, 3u, 0, 0u) != LT_OK) return 1;
    if (lt_bemit(&B, LT_IR_BR, LT_IT_NONE, &en, 1u, 0, 0u) != LT_OK) return 1;
    if (lt_bmark(&B, "$sk", 3u) != LT_OK) return 1;
    st[2] = kon(&B, 9, LT_IT_U32);
    if (lt_bemit(&B, LT_IR_STORE, LT_IT_U32, st, 3u, 0, 0u) != LT_OK) return 1;
    return lt_bmark(&B, "$en", 3u) != LT_OK;
}

static int uloop(void)
{
    int32_t i, n, one, q, t, p, po, off, top, a[3], br[2];

    lt_bini(&B);
    B.wave = 8u;
    po  = un(&B, LT_IR_ARG, LT_IT_U64, kon(&B, 0, LT_IT_U32), 0);
    i   = un(&B, LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    off = bin(&B, LT_IR_IMUL, LT_IT_U64, i, kon(&B, 4, LT_IT_U64));
    n   = kon(&B, 0, LT_IT_U32);
    one = kon(&B, 1, LT_IT_U32);
    top = lt_bget(&B, "$tp", 3u);
    if (lt_bmark(&B, "$tp", 3u) != LT_OK) return 1;
    a[0] = n; a[1] = n; a[2] = one;
    if (lt_bemit(&B, LT_IR_IADD, LT_IT_U32, a, 3u, 0, 0u) != LT_OK) return 1;
    q = pred(&B, n, 3, LT_CM_LT);
    t = un(&B, LT_IR_VANY, LT_IT_U32, q, 0);
    p = pred(&B, i, 2, LT_CM_LT);
    if (lt_bemit(&B, LT_IR_ANDEXEC, LT_IT_PRED, &p, 1u, 0, 0u) != LT_OK) return 1;
    br[0] = t; br[1] = top;
    if (lt_bemit(&B, LT_IR_BRCU, LT_IT_PRED, br, 2u, 0, 0u) != LT_OK) return 1;
    if (lt_bemit(&B, LT_IR_ALLEXEC, LT_IT_NONE, NULL, 0u, 0, 0u) != LT_OK) return 1;
    a[0] = po; a[1] = off; a[2] = n;
    return lt_bemit(&B, LT_IR_STORE, LT_IT_U32, a, 3u, 0, 0u) != LT_OK;
}

static lt_res_t rgo(uint32_t *out)
{
    lt_res_t r;

    memset(out, 0xEE, 8u * sizeof *out);
    lt_rini(&S);
    r = lt_remit(&S, &B);
    if (r != LT_OK) return r;
    memset(&LN, 0, sizeof LN);
    LN.arg[0] = (uint64_t)(uintptr_t)out;
    LN.lsz[0] = 8u;
    LN.gsz[0] = 1u;
    return lt_rrun(&S, &LN);
}

static void rv42(void)
{
    static uint32_t vo[8];

    CHEQI(skfold(), 0);
    GO(rgo(vo));
    for (int k = 0; k < 4; k++) CHEQX(vo[k], 9u);
    for (int k = 4; k < 8; k++) CHEQX(vo[k], 1u);
    PASS();
}
TH_REG("rv", 42, "a fold a branch can skip folds the lanes that reached it", rv42)

static void rv43(void)
{
    static uint32_t vo[8];

    CHEQI(uloop(), 0);
    GO(rgo(vo));
    CHEQX(vo[0], 3u);
    CHEQX(vo[1], 3u);
    for (int k = 2; k < 8; k++) CHEQX(vo[k], 1u);
    PASS();
}
TH_REG("rv", 43, "a lane that is off leaves a uniform loop with the lanes that are on", rv43)

static void rv44(void)
{
    static uint32_t vo[8];
    lt_res_t        r;

    ropt("+valmaj");
    r = (skfold() == 0) ? rgo(vo) : LT_EBAD;
    if (r == LT_OK) {
        for (int k = 0; k < 4; k++) if (vo[k] != 9u) r = LT_EBAD;
        for (int k = 4; k < 8; k++) if (vo[k] != 1u) r = LT_EBAD;
    }
    if (r == LT_OK) {
        r = (uloop() == 0) ? rgo(vo) : LT_EBAD;
        if (r == LT_OK && (vo[0] != 3u || vo[1] != 3u || vo[7] != 1u))
            r = LT_EBAD;
    }
    ropt("");
    GO(r);
    PASS();
}
TH_REG("rv", 44, "both rendezvous shapes give the same answers with the frame value-major", rv44)
