/*
 * tobs.c — the observation stream.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_obs.h"
#include "lt_why.h"
#include "lt_dev.h"
#include "lt_ir.h"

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

static uint8_t CUB[1u << 20];

static uint32_t slurp(const char *path)
{
    FILE  *f = fopen(path, "rb");
    size_t n;

    if (f == NULL) return 0u;
    n = fread(CUB, 1u, sizeof CUB, f);
    (void)fclose(f);
    return (uint32_t)n;
}

static uint64_t cara(void)
{
    for (uint32_t k = 0; k < lt_on(); k++)
        if (lt_oat(k)->ev == LT_O_CARRY) return lt_oat(k)->a;
    return 0xFFu;
}

static int seen(uint16_t ev)
{
    for (uint32_t k = 0; k < lt_on(); k++)
        if (lt_oat(k)->ev == ev) return 1;
    return 0;
}

static void dump(FILE *f, const void *a)
{
    (void)a;
    lt_odump(f);
}

static int order(uint16_t a, uint16_t b)
{
    uint32_t ia = lt_on(), ib = lt_on();

    for (uint32_t k = 0; k < lt_on(); k++) {
        if (ia == lt_on() && lt_oat(k)->ev == a) ia = k;
        if (ib == lt_on() && lt_oat(k)->ev == b) ib = k;
    }
    return ia < ib && ib < lt_on();
}

/* ---- The vocabulary ---- */

static void obs01(void)
{
    CHNE(lt_obs_evn, 0u);
    CHNE(lt_obs_src, NULL);

    for (uint32_t i = 0; i < lt_obs_evn; i++) {
        CHNE(lt_obs_ev[i].cls, 0u);
        CHECK((lt_obs_ev[i].cls & ~(uint32_t)LT_OC_ALL) == 0u);
        CHECK((lt_obs_ev[i].cls & (lt_obs_ev[i].cls - 1u)) == 0u);
        CHNE(lt_obs_ev[i].name, NULL);
        CHNE(lt_obs_ev[i].text, NULL);
        for (uint32_t j = i + 1u; j < lt_obs_evn; j++)
            CHNE(lt_obs_ev[i].ev, lt_obs_ev[j].ev);
    }
    PASS();
}
TH_REG("obs", 1, "every event is unique, named and in exactly one class", obs01)

static void obs02(void)
{
    CHSTR(lt_oname(65535u), "?");
    CHSUB(lt_otext(65535u), "no such");
    CHEQ(lt_ocls(65535u), 0u);
    CHSTR(lt_oname(LT_O_STEP), "step");
    CHEQ(lt_ocls(LT_O_STEP), (uint32_t)LT_OC_LANE);
    PASS();
}
TH_REG("obs", 2, "an event that is not there says so rather than reading off the end", obs02)

/* ---- Watching ---- */

static void obs03(void)
{
    lt_oclr();
    lt_oarm(0u);
    lt_oput(LT_O_STEP, 1u, 2u, 3u);
    lt_oput(LT_O_LOAD, 1u, 2u, 3u);

    CHEQ(lt_on(), 0u);
    CHEQ(lt_otot(), 0u);
    CHEQ(lt_omask(), 0u);
    PASS();
}
TH_REG("obs", 3, "nothing is watched until something arms it", obs03)

static void obs04(void)
{
    lt_oclr();
    lt_oarm(LT_OC_MEM);

    lt_oput(LT_O_ALLOC, 0u, 0x1000u, 64u);
    lt_oput(LT_O_STEP, 0u, 1u, 1u);
    lt_oput(LT_O_LOAD, 0u, 1u, 1u);
    lt_oput(LT_O_COPYIN, 0u, 0x1000u, 64u);

    CHEQ(lt_on(), 2u);
    CHEQ(lt_oat(0)->ev, LT_O_ALLOC);
    CHEQ(lt_oat(1)->ev, LT_O_COPYIN);
    CHEQ(lt_oat(0)->a, 0x1000u);
    CHEQ(lt_oat(0)->b, 64u);
    CHEQ(lt_oat(2), NULL);
    PASS();
}
TH_REG("obs", 4, "one class arms and the rest stay quiet", obs04)

static void obs05(void)
{
    lt_oclr();
    lt_oarm(LT_OC_LANE);
    lt_olane(9u);

    for (uint32_t i = 0; i < LT_MAX_OBS + 904u; i++)
        lt_oput(LT_O_STEP, i, i, 0u);

    CHEQ(lt_on(), LT_MAX_OBS);
    CHEQ(lt_otot(), LT_MAX_OBS + 904u);
    CHEQ(lt_olost(), 904u);
    CHEQ(lt_oat(0)->at, 904u);
    CHEQ(lt_oat(0)->lane, 9u);
    CHEQ(lt_oat(LT_MAX_OBS - 1u)->at, LT_MAX_OBS + 903u);
    PASS();
}
TH_REG("obs", 5, "the stream wraps, keeps its order and counts what it dropped", obs05)

/* ---- Every layer writes to it ---- */

static void obs06(void)
{
    lt_oclr();
    lt_wclr();
    lt_oarm(LT_OC_ALL);

    for (uint32_t i = 0; i < LT_MAX_WHY + 8u; i++)
        lt_wput(LT_W_NODECODE, LT_EBAD, "made up", i, 0u, 0u);

    CHEQ(lt_wn(), LT_MAX_WHY);
    CHEQ(lt_wlost(), 8u);
    CHEQ(lt_on(), LT_MAX_WHY + 8u);
    CHEQ(lt_oat(0)->ev, LT_O_REFUSE);
    CHEQ(lt_oat(0)->a, LT_W_NODECODE);
    lt_oarm(0u);
    lt_oclr();
    lt_wclr();
    PASS();
}
TH_REG("obs", 6, "a refusal reaches the stream even once the record is full", obs06)

static void obs07(void)
{
    CUdeviceptr dp = 0;
    uint32_t    got = 0, put = 0;
    void       *m = NULL, *f = NULL, *args[1];

    TH_NEEDHOST();

    CHEQI(cuInit(0u), CUDA_SUCCESS);
    lt_oclr();
    lt_oarm(LT_OC_MOD | LT_OC_MEM | LT_OC_RUN);

    CHEQI(cuModuleLoadData(&m, POKE), CUDA_SUCCESS);
    CHEQI(cuModuleGetFunction(&f, m, "poke"), CUDA_SUCCESS);
    CHEQI(cuMemAlloc_v2(&dp, sizeof put), CUDA_SUCCESS);
    CHEQI(cuMemcpyHtoD_v2(dp, &put, sizeof put), CUDA_SUCCESS);

    args[0] = &dp;
    CHEQI(cuLaunchKernel(f, 1u, 1u, 1u, 1u, 1u, 1u, 0u, NULL, args, NULL),
          CUDA_SUCCESS);
    CHEQI(cuMemcpyDtoH_v2(&got, dp, sizeof got), CUDA_SUCCESS);
    CHEQX(got, 48879u);

    CHECK(seen(LT_O_LOAD));
    CHECK(seen(LT_O_XLATE));
    CHECK(seen(LT_O_ALLOC));
    CHECK(seen(LT_O_LAUNCH));
    CHECK(seen(LT_O_GROUP));
    CHECK(seen(LT_O_RETIRE));
    CHECK(order(LT_O_LOAD, LT_O_XLATE));
    CHECK(order(LT_O_COPYIN, LT_O_LAUNCH));
    CHECK(order(LT_O_LAUNCH, LT_O_GROUP));
    CHECK(order(LT_O_GROUP, LT_O_RETIRE));
    CHECK(order(LT_O_RETIRE, LT_O_COPYOUT));

    lt_oarm(0u);
    lt_oclr();
    PASS();
}
TH_REG("obs", 7, "one launch leaves a legible trace from load to copy out", obs07)

static void obs08(void)
{
    char b[1024];

    lt_oclr();
    lt_oarm(LT_OC_MEM);
    CHECK(th_cap(dump, NULL, b, (int)sizeof b) > 0);
    CHSUB(b, "nothing seen");

    lt_oput(LT_O_ALLOC, 0u, 0x2000u, 32u);
    CHECK(th_cap(dump, NULL, b, (int)sizeof b) > 0);
    CHSUB(b, "alloc");
    CHSUB(b, "0000000000002000");
    lt_oarm(0u);
    lt_oclr();
    PASS();
}
TH_REG("obs", 8, "the stream prints itself", obs08)

/* ---- What the emitted code writes ---- */

static void obs09(void)
{
    CUdeviceptr dp = 0;
    uint32_t    got = 0, put = 0, nstep = 0, lanes = 0;
    void       *m = NULL, *f = NULL, *args[1];

    TH_NEEDHOST();

    CHEQI(cuInit(0u), CUDA_SUCCESS);
    lt_oclr();
    lt_oarm(LT_OC_LANE);

    CHEQI(cuModuleLoadData(&m, POKE), CUDA_SUCCESS);
    CHEQI(cuModuleGetFunction(&f, m, "poke"), CUDA_SUCCESS);
    CHEQI(cuMemAlloc_v2(&dp, sizeof put), CUDA_SUCCESS);
    CHEQI(cuMemcpyHtoD_v2(dp, &put, sizeof put), CUDA_SUCCESS);

    args[0] = &dp;
    CHEQI(cuLaunchKernel(f, 1u, 1u, 1u, 4u, 1u, 1u, 0u, NULL, args, NULL),
          CUDA_SUCCESS);
    CHEQI(cuMemcpyDtoH_v2(&got, dp, sizeof got), CUDA_SUCCESS);
    CHEQX(got, 48879u);

    for (uint32_t k = 0; k < lt_on(); k++) {
        const lt_orec_t *r = lt_oat(k);

        CHEQ(r->ev, LT_O_STEP);
        CHNE(lt_irnm((uint32_t)r->a), NULL);
        CHECK(r->lane < 4u);
        lanes |= 1u << r->lane;
        nstep++;
    }
    CHNE(nstep, 0u);
    CHEQ(nstep % 4u, 0u);
    CHEQ(lanes, 15u);

    lt_oarm(0u);
    lt_oclr();
    PASS();
}
TH_REG("obs", 9, "every lane leaves one record per operation it retired", obs09)

static void obs10(void)
{
    CUdeviceptr dp = 0;
    uint32_t    put = 0;
    void       *m = NULL, *f = NULL, *args[1];

    TH_NEEDHOST();

    CHEQI(cuInit(0u), CUDA_SUCCESS);
    lt_oclr();
    lt_oarm(LT_OC_MEM);

    CHEQI(cuModuleLoadData(&m, POKE), CUDA_SUCCESS);
    CHEQI(cuModuleGetFunction(&f, m, "poke"), CUDA_SUCCESS);
    CHEQI(cuMemAlloc_v2(&dp, sizeof put), CUDA_SUCCESS);

    args[0] = &dp;
    lt_oclr();
    CHEQI(cuLaunchKernel(f, 1u, 1u, 1u, 4u, 1u, 1u, 0u, NULL, args, NULL),
          CUDA_SUCCESS);

    CHEQ(lt_on(), 0u);
    CHEQ(lt_otot(), 0u);
    lt_oarm(0u);
    lt_oclr();
    PASS();
}
TH_REG("obs", 10, "a kernel translated unwatched costs nothing to run", obs10)

/* ---- Which front end carried it ---- */

static void obs11(void)
{
    void *m = NULL, *f = NULL;

    TH_NEEDHOST();

    CHEQI(cuInit(0u), CUDA_SUCCESS);
    lt_oclr();
    lt_oarm(LT_OC_MOD);

    CHEQI(cuModuleLoadData(&m, POKE), CUDA_SUCCESS);
    CHEQI(cuModuleGetFunction(&f, m, "poke"), CUDA_SUCCESS);

    CHECK(seen(LT_O_CARRY));
    CHECK(order(LT_O_XLATE, LT_O_CARRY));
    CHEQ(cara(), 0u);

    lt_oarm(0u);
    lt_oclr();
    PASS();
}
TH_REG("obs", 11, "a kernel the PTX front end carried says PTX", obs11)

static void obs12(void)
{
    void *m = NULL, *f = NULL;

    TH_NEEDHOST();
    if (slurp("tests/kernels/dev_two.cubin") == 0u) SKIP("no dev_two.cubin here");

    CHEQI(cuInit(0u), CUDA_SUCCESS);
    lt_oclr();
    lt_oarm(LT_OC_MOD);

    CHEQI(cuModuleLoadData(&m, CUB), CUDA_SUCCESS);
    CHEQI(cuModuleGetFunction(&f, m, "twice"), CUDA_SUCCESS);

    CHECK(seen(LT_O_CARRY));
    CHEQ(cara(), 1u);

    lt_oarm(0u);
    lt_oclr();
    PASS();
}
TH_REG("obs", 12, "a kernel the SASS front end carried says SASS", obs12)

static void obs13(void)
{
    void *m = NULL, *f = NULL;

    TH_NEEDHOST();

    CHEQI(cuInit(0u), CUDA_SUCCESS);
    lt_oclr();
    lt_oarm(LT_OC_MEM);

    CHEQI(cuModuleLoadData(&m, POKE), CUDA_SUCCESS);
    CHEQI(cuModuleGetFunction(&f, m, "poke"), CUDA_SUCCESS);

    CHEQ(lt_on(), 0u);
    CHEQ(lt_otot(), 0u);

    lt_oarm(0u);
    lt_oclr();
    PASS();
}
TH_REG("obs", 13, "nobody watching and the carriage costs nothing", obs13)
