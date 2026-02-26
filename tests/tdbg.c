/*
 * tdbg.c — stopping part of the way through.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_x86.h"
#include "lt_dbg.h"
#include "lt_obs.h"
#include "lt_dev.h"
#include "lt_ir.h"
#include <string.h>

static lt_blk_t  B;
static lt_xmod_t X;
static lt_lnch_t LN;
static uint32_t  OUT;

#if defined(__x86_64__) || defined(_M_X64)
#define GO(r) CHEQI((r), LT_OK)
#else
#define GO(r) do { lt_res_t _r = (r); \
    if (_r == LT_EISA) SKIP("not an x86-64 host"); \
    CHEQI(_r, LT_OK); } while (0)
#endif

static int32_t kon(int64_t v, lt_itype_t t)
{
    int32_t d = lt_bval(&B);

    if (lt_bemit(&B, LT_IR_CONST, t, &d, 1u, v, 0u) != LT_OK) return LT_V_NONE;
    return d;
}

static int32_t arg(uint32_t k)
{
    int32_t a[2];

    a[0] = lt_bval(&B);
    a[1] = kon((int64_t)k, LT_IT_U32);
    if (lt_bemit(&B, LT_IR_ARG, LT_IT_U64, a, 2u, 0, 0u) != LT_OK)
        return LT_V_NONE;
    return a[0];
}

static int32_t sum(int32_t l, int32_t r)
{
    int32_t a[3];

    a[0] = lt_bval(&B); a[1] = l; a[2] = r;
    if (lt_bemit(&B, LT_IR_IADD, LT_IT_U32, a, 3u, 0, 0u) != LT_OK)
        return LT_V_NONE;
    return a[0];
}

static int32_t build(void)
{
    int32_t po, off, va, vb, vc, st[3];

    lt_bini(&B);
    po  = arg(0u);
    off = kon(0, LT_IT_U64);
    va  = kon(7, LT_IT_U32);
    vb  = kon(5, LT_IT_U32);
    vc  = sum(va, vb);

    st[0] = po; st[1] = off; st[2] = vc;
    if (lt_bemit(&B, LT_IR_STORE, LT_IT_B32, st, 3u, 0, 0u) != LT_OK)
        return LT_V_NONE;
    return vc;
}

static void launch(void)
{
    OUT = 0u;
    memset(&LN, 0, sizeof LN);
    LN.arg[0] = (uint64_t)(uintptr_t)&OUT;
    LN.lsz[0] = 1u;
    LN.gsz[0] = 1u;
}

/* ---- Nothing until it is armed ---- */

static void dbg01(void)
{
    CHECK(build() != LT_V_NONE);
    lt_dbarm(0);
    lt_xini(&X);
    CHEQI(lt_xemit(&X, &B), LT_OK);

    launch();
    GO(lt_xrun(&X, &LN));

    CHEQX(OUT, 12u);
    CHEQ(lt_dbran(), 0u);
    CHEQI(lt_dbhit(), 0);
    PASS();
}
TH_REG("dbg", 1, "an unarmed block runs to the end and answers", dbg01)

static void dbg02(void)
{
    CHECK(build() != LT_V_NONE);
    lt_dbarm(1);
    lt_xini(&X);
    CHEQI(lt_xemit(&X, &B), LT_OK);

    lt_dbbud(0);
    launch();
    GO(lt_xrun(&X, &LN));

    CHEQX(OUT, 0u);
    CHEQ(lt_dbran(), 0u);
    CHEQI(lt_dbhit(), 1);
    lt_dbarm(0);
    PASS();
}
TH_REG("dbg", 2, "a budget of nothing retires nothing", dbg02)

/* ---- Stopping where it was told to ---- */

static void dbg03(void)
{
    int32_t vc = build();

    CHECK(vc != LT_V_NONE);
    lt_dbarm(1);
    lt_xini(&X);
    CHEQI(lt_xemit(&X, &B), LT_OK);

    lt_dbbud(6);
    launch();
    GO(lt_xrun(&X, &LN));

    CHEQX(OUT, 0u);
    CHEQ(lt_dbran(), 6u);
    CHEQI(lt_dbhit(), 1);
    CHEQ(lt_dblan(), 0u);
    CHEQ(lt_xval(&X, &LN, vc) & 0xFFFFFFFFu, 12u);
    lt_dbarm(0);
    PASS();
}
TH_REG("dbg", 3, "it stops before the store and the sum is already there", dbg03)

static void dbg04(void)
{
    CHECK(build() != LT_V_NONE);
    lt_dbarm(1);
    lt_xini(&X);
    CHEQI(lt_xemit(&X, &B), LT_OK);

    lt_dbbud(7);
    launch();
    GO(lt_xrun(&X, &LN));

    CHEQX(OUT, 12u);
    CHEQ(lt_dbran(), 7u);
    CHEQI(lt_dbhit(), 0);

    lt_dbbud(1000);
    launch();
    GO(lt_xrun(&X, &LN));
    CHEQX(OUT, 12u);
    CHEQ(lt_dbran(), 7u);
    CHEQI(lt_dbhit(), 0);
    lt_dbarm(0);
    PASS();
}
TH_REG("dbg", 4, "one more operation stores, and a budget past the end is the whole block", dbg04)

/* ---- The two mechanisms agree ---- */

static void dbg05(void)
{
    uint32_t nstep = 0;

    CHECK(build() != LT_V_NONE);
    lt_dbarm(1);
    lt_oclr();
    lt_oarm(LT_OC_LANE);
    lt_xini(&X);
    CHEQI(lt_xemit(&X, &B), LT_OK);

    lt_dbbud(4);
    launch();
    GO(lt_xrun(&X, &LN));

    for (uint32_t k = 0; k < lt_on(); k++)
        if (lt_oat(k)->ev == LT_O_STEP) nstep++;

    CHEQ(nstep, 4u);
    CHEQ(lt_dbran(), 4u);
    lt_oarm(0u);
    lt_oclr();
    lt_dbarm(0);
    PASS();
}
TH_REG("dbg", 5, "the trace records exactly what the budget paid for", dbg05)

static void dbg06(void)
{
    int32_t  vc = build();
    uint64_t got[8];

    CHECK(vc != LT_V_NONE);
    lt_dbarm(1);
    lt_xini(&X);
    CHEQI(lt_xemit(&X, &B), LT_OK);

    for (int64_t n = 0; n < 8; n++) {
        lt_dbbud(n);
        launch();
        GO(lt_xrun(&X, &LN));
        got[n] = lt_xval(&X, &LN, vc) & 0xFFFFFFFFu;
        CHEQ(lt_dbran(), (uint64_t)(n < 7 ? n : 7));
    }
    CHEQ(got[4], 0u);
    CHEQ(got[6], 12u);
    CHEQ(got[7], 12u);
    lt_dbarm(0);
    PASS();
}
TH_REG("dbg", 6, "stepping one at a time walks the block from nothing to done", dbg06)

/* ---- Where it stopped ---- */

static void dbg09(void)
{
    CHECK(build() != LT_V_NONE);
    lt_dbarm(1);
    lt_xini(&X);
    CHEQI(lt_xemit(&X, &B), LT_OK);
    CHEQ(lt_dbop(), LT_DB_NOAT);

    lt_dbbud(6);
    launch();
    GO(lt_xrun(&X, &LN));
    CHEQ(lt_dbop(), 6u);
    CHEQ(lt_dblan(), 0u);

    lt_dbbud(10);
    launch();
    LN.lsz[0] = 4u;
    GO(lt_xrun(&X, &LN));
    CHEQ(lt_dblan(), 1u);
    CHEQ(lt_dbop(), 3u);

    lt_dbbud(1000);
    launch();
    GO(lt_xrun(&X, &LN));
    CHEQI(lt_dbhit(), 0);
    CHEQ(lt_dbop(), LT_DB_NOAT);
    lt_dbarm(0);
    PASS();
}
TH_REG("dbg", 9, "a stopped launch names the operation and the lane it stopped before", dbg09)

static void dbg10(void)
{
    int32_t po, off, v, st[3];

    lt_bini(&B);
    po  = arg(0u);
    off = kon(0x1000, LT_IT_U64);
    v   = kon(7, LT_IT_U32);
    st[0] = po; st[1] = off; st[2] = v;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_B32, st, 3u, 0, 0u), LT_OK);

    lt_dbarm(1);
    lt_xini(&X);
    CHEQI(lt_xemit(&X, &B), LT_OK);

    lt_dbbud(4);
    launch();
    LN.arg[0] = 64u;
    GO(lt_xrun(&X, &LN));
    CHEQI(lt_dbhit(), 1);
    CHEQ(lt_dbop(), 4u);
    CHEQ(lt_xval(&X, &LN, po) + lt_xval(&X, &LN, off), 0x1040u);
    lt_dbarm(0);
    PASS();
}
TH_REG("dbg", 10, "a store through a wild pointer stops before it and its address reads back", dbg10)

static void dbg11(void)
{
    int32_t po, off, v, st[3];
    uint64_t lo = (uint64_t)(uintptr_t)&OUT;

    lt_bini(&B);
    po  = arg(0u);
    off = kon(0x1000, LT_IT_U64);
    v   = kon(7, LT_IT_U32);
    st[0] = po; st[1] = off; st[2] = v;
    CHEQI(lt_bemit(&B, LT_IR_STORE, LT_IT_B32, st, 3u, 0, 0u), LT_OK);

    lt_dbarm(1);
    lt_dbfnc(0u, lo, lo + sizeof OUT);
    lt_xini(&X);
    CHEQI(lt_xemit(&X, &B), LT_OK);
    lt_dbbud(1000);
    launch();
    GO(lt_xrun(&X, &LN));
    CHEQI(lt_dbhit(), 1);
    CHEQI(lt_dbwld(), 1);
    CHEQ(lt_dbop(), 4u);
    CHEQ(lt_dbran(), 4u);
    CHEQX(OUT, 0u);

    CHECK(build() != LT_V_NONE);
    lt_xini(&X);
    CHEQI(lt_xemit(&X, &B), LT_OK);
    lt_dbbud(1000);
    launch();
    GO(lt_xrun(&X, &LN));
    CHEQI(lt_dbhit(), 0);
    CHEQI(lt_dbwld(), 0);
    CHEQX(OUT, 12u);
    lt_dbarm(0);
    PASS();
}
TH_REG("dbg", 11, "a fence stops the lane before a store outside it and lets one inside through", dbg11)

/* ---- Through the device ---- */

static const char POKE[] =
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    ".entry poke (\n"
    "\t.param .u64 po\n"
    ")\n"
    "{\n"
    "\t.reg .u32 %r<2>;\n"
    "\t.reg .u64 %rd<2>;\n"
    "$BB0:\n"
    "\tld.param.u64 %rd1, [po];\n"
    "\tmov.u32 %r1, 48879;\n"
    "\tst.global.u32 [%rd1], %r1;\n"
    "\texit;\n"
    "}\n";

static void dbg07(void)
{
    CUdeviceptr dp = 0;
    uint32_t    got = 1u, nins = 0, op = 0, ty = 0;
    int32_t     dst = 0;
    void       *m = NULL, *f = NULL, *args[1];

    TH_NEEDHOST();

    lt_dbarm(1);
    CHEQI(cuInit(0u), CUDA_SUCCESS);
    CHEQI(cuModuleLoadData(&m, POKE), CUDA_SUCCESS);
    CHEQI(cuModuleGetFunction(&f, m, "poke"), CUDA_SUCCESS);
    CHEQI(lt_dnins(f, &nins), CUDA_SUCCESS);
    CHNE(nins, 0u);
    CHEQI(lt_dinsn(f, nins, &op, &ty, &dst), CUDA_ERROR_INVALID_VALUE);
    CHEQI(lt_dinsn(f, 0u, &op, &ty, &dst), CUDA_SUCCESS);
    CHNE(lt_irnm(op), NULL);

    CHEQI(cuMemAlloc_v2(&dp, sizeof got), CUDA_SUCCESS);
    CHEQI(cuMemcpyHtoD_v2(dp, &got, sizeof got), CUDA_SUCCESS);
    args[0] = &dp;

    lt_dbbud(1);
    CHEQI(cuLaunchKernel(f, 1u, 1u, 1u, 1u, 1u, 1u, 0u, NULL, args, NULL),
          CUDA_SUCCESS);
    CHEQ(lt_dbran(), 1u);
    CHEQI(lt_dbhit(), 1);
    CHEQI(cuMemcpyDtoH_v2(&got, dp, sizeof got), CUDA_SUCCESS);
    CHEQX(got, 1u);

    lt_dbbud((int64_t)nins);
    CHEQI(cuLaunchKernel(f, 1u, 1u, 1u, 1u, 1u, 1u, 0u, NULL, args, NULL),
          CUDA_SUCCESS);
    CHEQI(cuMemcpyDtoH_v2(&got, dp, sizeof got), CUDA_SUCCESS);
    CHEQX(got, 48879u);

    lt_dbarm(0);
    PASS();
}
TH_REG("dbg", 7, "a kernel through the driver stops and its slots can be read", dbg07)

static const char NOP[] =
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    ".entry nop (\n"
    "\t.param .u64 po\n"
    ")\n"
    "{\n"
    "$BB0:\n"
    "\texit;\n"
    "}\n";

static void dbg08(void)
{
    uint32_t nins = 0u, n2 = 0u, op = 0u, ty = 0u, ops[8], tys[8];
    int32_t  dst = 0, dsts[8];
    void    *m = NULL, *m2 = NULL, *f = NULL, *g = NULL;

    TH_NEEDHOST();

    CHEQI(cuInit(0u), CUDA_SUCCESS);
    CHEQI(cuModuleLoadData(&m, POKE), CUDA_SUCCESS);
    CHEQI(cuModuleGetFunction(&f, m, "poke"), CUDA_SUCCESS);
    CHEQI(lt_dnins(f, &nins), CUDA_SUCCESS);
    CHNE(nins, 0u);
    CHECK(nins <= 8u);
    for (uint32_t i = 0; i < nins && i < 8u; i++)
        CHEQI(lt_dinsn(f, i, &ops[i], &tys[i], &dsts[i]), CUDA_SUCCESS);

    CHEQI(cuModuleLoadData(&m2, NOP), CUDA_SUCCESS);
    CHEQI(cuModuleGetFunction(&g, m2, "nop"), CUDA_SUCCESS);
    CHEQI(lt_dnins(g, &n2), CUDA_SUCCESS);
    CHNE(n2, nins);

    for (uint32_t i = 0; i < nins && i < 8u; i++) {
        CHEQI(lt_dinsn(f, i, &op, &ty, &dst), CUDA_SUCCESS);
        CHEQ(op, ops[i]);
        CHEQ(ty, tys[i]);
        CHEQI(dst, dsts[i]);
    }
    CHEQI(lt_dinsn(g, 0u, &op, &ty, &dst), CUDA_SUCCESS);

    CHEQI(cuModuleUnload(m), CUDA_SUCCESS);
    CHEQI(lt_dinsn(f, 0u, &op, &ty, &dst), CUDA_ERROR_INVALID_VALUE);
    PASS();
}
TH_REG("dbg", 8, "an instruction reads back after another kernel took the block", dbg08)
