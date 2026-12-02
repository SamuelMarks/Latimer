/* Generated from blas/obj by blas/mkt.py. Do not edit. */
/*
 * tblas.c — the substituted BLAS, from Booth's OCaml subset through PTX.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_dev.h"
#include "lt_cbl.h"
#include "lt_ptx.h"
#include "lt_x86.h"
#include "lt_sve.h"
#include "lt_rv.h"
#include "lt_amd.h"
#include "lt_spv.h"
#include "lt_nv.h"
#include "lt_z.h"
#include "lt_why.h"
#include <string.h>
#include <math.h>

static const char SAXPY[] =
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    ".entry saxpy (\n"
    "	.param .u64 param0,\n"
    "	.param .u64 param1,\n"
    "	.param .f32 param2,\n"
    "	.param .u32 param3\n"
    ")\n"
    "{\n"
    "	.reg .b32  %r<7>;\n"
    "	.reg .u64  %rd<9>;\n"
    "	.reg .f32  %f<6>;\n"
    "	.reg .pred %p<2>;\n"
    "$L0_0:\n"
    "	ld.param.u64 %rd1, [param0];\n"
    "	ld.param.u64 %rd2, [param1];\n"
    "	ld.param.f32 %f1, [param2];\n"
    "	ld.param.u32 %r1, [param3];\n"
    "	mov.u32 %r2, %ctaid.x;\n"
    "	mov.u32 %r3, %ntid.x;\n"
    "	mul.lo.u32 %r4, %r2, %r3;\n"
    "	mov.u32 %r5, %tid.x;\n"
    "	add.u32 %r6, %r4, %r5;\n"
    "	setp.lt.s32 %p1, %r6, %r1;\n"
    "	@%p1 bra $L0_1;\n"
    "	bra $L0_2;\n"
    "$L0_1:\n"
    "	cvt.s64.s32 %rd4, %r6;\n"
    "	mad.lo.u64 %rd3, %rd4, 4, %rd2;\n"
    "	cvt.s64.s32 %rd6, %r6;\n"
    "	mad.lo.u64 %rd5, %rd6, 4, %rd1;\n"
    "	ld.global.f32 %f2, [%rd5];\n"
    "	mul.rn.f32 %f3, %f1, %f2;\n"
    "	cvt.s64.s32 %rd8, %r6;\n"
    "	mad.lo.u64 %rd7, %rd8, 4, %rd2;\n"
    "	ld.global.f32 %f4, [%rd7];\n"
    "	add.rn.f32 %f5, %f3, %f4;\n"
    "	st.global.f32 [%rd3], %f5;\n"
    "	bra $L0_2;\n"
    "$L0_2:\n"
    "	exit;\n"
    "}\n";

static const char SDOT[] =
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    ".entry sdot (\n"
    "	.param .u64 param0,\n"
    "	.param .u64 param1,\n"
    "	.param .u64 param2,\n"
    "	.param .u32 param3\n"
    ")\n"
    "{\n"
    "	.reg .b32  %r<9>;\n"
    "	.reg .u64  %rd<9>;\n"
    "	.reg .f32  %f<6>;\n"
    "	.reg .pred %p<3>;\n"
    "$L0_0:\n"
    "	ld.param.u64 %rd1, [param0];\n"
    "	ld.param.u64 %rd2, [param1];\n"
    "	ld.param.u64 %rd3, [param2];\n"
    "	ld.param.u32 %r1, [param3];\n"
    "	mov.u32 %r2, %ctaid.x;\n"
    "	mov.u32 %r3, %ntid.x;\n"
    "	mul.lo.u32 %r4, %r2, %r3;\n"
    "	mov.u32 %r5, %tid.x;\n"
    "	add.u32 %r6, %r4, %r5;\n"
    "	setp.eq.u32 %p1, %r6, 0;\n"
    "	@%p1 bra $L0_1;\n"
    "	bra $L0_5;\n"
    "$L0_1:\n"
    "	mov.u32 %r7, 0;\n"
    "	mov.f32 %f1, 0f00000000;\n"
    "	bra $L0_2;\n"
    "$L0_2:\n"
    "	setp.lt.s32 %p2, %r7, %r1;\n"
    "	@%p2 bra $L0_3;\n"
    "	bra $L0_4;\n"
    "$L0_3:\n"
    "	cvt.s64.s32 %rd5, %r7;\n"
    "	mad.lo.u64 %rd4, %rd5, 4, %rd1;\n"
    "	ld.global.f32 %f3, [%rd4];\n"
    "	cvt.s64.s32 %rd7, %r7;\n"
    "	mad.lo.u64 %rd6, %rd7, 4, %rd2;\n"
    "	ld.global.f32 %f4, [%rd6];\n"
    "	mul.rn.f32 %f5, %f3, %f4;\n"
    "	add.rn.f32 %f2, %f1, %f5;\n"
    "	add.u32 %r8, %r7, 1;\n"
    "	mov.u32 %r7, %r8;\n"
    "	mov.f32 %f1, %f2;\n"
    "	bra $L0_2;\n"
    "$L0_4:\n"
    "	add.u64 %rd8, %rd3, 0;\n"
    "	st.global.f32 [%rd8], %f1;\n"
    "	bra $L0_5;\n"
    "$L0_5:\n"
    "	exit;\n"
    "}\n";

static const char IMAX[] =
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    ".entry isamax (\n"
    "	.param .u64 param0,\n"
    "	.param .u64 param1,\n"
    "	.param .u32 param2\n"
    ")\n"
    "{\n"
    "	.reg .b32  %r<11>;\n"
    "	.reg .u64  %rd<6>;\n"
    "	.reg .f32  %f<5>;\n"
    "	.reg .pred %p<4>;\n"
    "$L0_0:\n"
    "	ld.param.u64 %rd1, [param0];\n"
    "	ld.param.u64 %rd2, [param1];\n"
    "	ld.param.u32 %r1, [param2];\n"
    "	mov.u32 %r2, %ctaid.x;\n"
    "	mov.u32 %r3, %ntid.x;\n"
    "	mul.lo.u32 %r4, %r2, %r3;\n"
    "	mov.u32 %r5, %tid.x;\n"
    "	add.u32 %r6, %r4, %r5;\n"
    "	setp.eq.u32 %p1, %r6, 0;\n"
    "	@%p1 bra $L0_1;\n"
    "	bra $L0_7;\n"
    "$L0_1:\n"
    "	mov.u32 %r9, 0;\n"
    "	mov.f32 %f1, 0f00000000;\n"
    "	mov.u32 %r7, 0;\n"
    "	bra $L0_2;\n"
    "$L0_2:\n"
    "	setp.lt.s32 %p2, %r9, %r1;\n"
    "	@%p2 bra $L0_3;\n"
    "	bra $L0_6;\n"
    "$L0_3:\n"
    "	cvt.s64.s32 %rd4, %r9;\n"
    "	mad.lo.u64 %rd3, %rd4, 4, %rd1;\n"
    "	ld.global.f32 %f3, [%rd3];\n"
    "	abs.f32 %f4, %f3;\n"
    "	setp.gt.f32 %p3, %f4, %f1;\n"
    "	@%p3 bra $L0_4;\n"
    "	mov.f32 %f2, %f1;\n"
    "	mov.u32 %r8, %r7;\n"
    "	bra $L0_5;\n"
    "$L0_4:\n"
    "	mov.f32 %f2, %f4;\n"
    "	mov.u32 %r8, %r9;\n"
    "	bra $L0_5;\n"
    "$L0_5:\n"
    "	add.u32 %r10, %r9, 1;\n"
    "	mov.u32 %r9, %r10;\n"
    "	mov.f32 %f1, %f2;\n"
    "	mov.u32 %r7, %r8;\n"
    "	bra $L0_2;\n"
    "$L0_6:\n"
    "	add.u64 %rd5, %rd2, 0;\n"
    "	st.global.u32 [%rd5], %r7;\n"
    "	bra $L0_7;\n"
    "$L0_7:\n"
    "	exit;\n"
    "}\n";

static lt_pmod_t PM;
static lt_blk_t  B;
static lt_vmap_t VM;
static lt_xmod_t XM;
static lt_smod_t SM;
static lt_rmod_t RM;
static lt_amod_t AM;
static lt_kmod_t KM;
static lt_nmod_t NMD;
static lt_zmod_t ZM;

static const uint32_t LSZ[3] = { 64u, 1u, 1u };

static int lower(const char *ptx, const char *name)
{
    lt_plex_t lx;
    lt_pel_t  e;
    uint32_t  fn = 0u, g = 0u;

    if (lt_pmod(&PM, ptx, (uint32_t)strlen(ptx)) != LT_OK) return 0;
    while (fn < PM.nfn && strcmp(PM.fns[fn].name, name) != 0) fn++;
    if (fn >= PM.nfn) return 0;
    if (lt_pseek(&PM, fn, &lx) != LT_OK) return 0;
    lt_bini(&B);
    lt_vini(&VM);
    for (;;) {
        if (g++ > 65536u) return 0;
        if (lt_pel(&lx, &e) != LT_OK) return 0;
        if (e.kind == LT_PE_END) break;
        if (lt_pemit(&B, &VM, &PM.fns[fn], &e) != LT_OK) return 0;
    }
    return lt_bfix(&B) == LT_OK;
}

static int host(void)
{
#if defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(__riscv)
    return 1;
#else
    return 0;
#endif
}

static uint32_t bits(float v)
{
    uint32_t u;

    memcpy(&u, &v, sizeof u);
    return u;
}

static void blas01(void)
{
    CHECK(lower(SAXPY, "saxpy"));
    CHECK(lower(SDOT, "sdot"));
    CHECK(lower(IMAX, "isamax"));
    PASS();
}
TH_REG("blas", 1, "Booth's level 1 lowers to Lingua", blas01)

static void blas02(void)
{
    CHECK(lower(SAXPY, "saxpy"));
    lt_xini(&XM); CHEQI(lt_xemit(&XM, &B), LT_OK);
    lt_sini(&SM); CHEQI(lt_semit(&SM, &B), LT_OK);
    lt_rini(&RM); CHEQI(lt_remit(&RM, &B), LT_OK);
    lt_aini(&AM, LT_G_GFX1100); CHEQI(lt_aemit(&AM, &B), LT_OK);
    lt_kini(&KM); CHEQI(lt_kemit(&KM, &B, LSZ), LT_OK);
    lt_nini(&NMD, "saxpy", 4u); CHEQI(lt_nemit(&NMD, &B), LT_OK);
    PASS();
}
TH_REG("blas", 2, "six hosts take the same saxpy block", blas02)

static void blas03(void)
{
    static float hx[64], hy[64];
    CUdeviceptr dx = 0, dy = 0;
    void       *mod = NULL, *fn = NULL, *ctx = NULL;
    CUdevice    dev;
    float       a = 2.5f;
    void       *arg[4];
    int         n = 64;

    if (!host()) SKIP("no native back end on this host");
    for (int i = 0; i < 64; i++) { hx[i] = (float)i / 8.0f; hy[i] = 1.25f; }

    CHEQI(cuInit(0u), CUDA_SUCCESS);
    CHEQI(cuDeviceGet(&dev, 0), CUDA_SUCCESS);
    CHEQI(cuCtxCreate_v2(&ctx, 0u, dev), CUDA_SUCCESS);
    CHEQI(cuModuleLoadData(&mod, SAXPY), CUDA_SUCCESS);
    CHEQI(cuModuleGetFunction(&fn, mod, "saxpy"), CUDA_SUCCESS);
    CHEQI(cuMemAlloc_v2(&dx, sizeof hx), CUDA_SUCCESS);
    CHEQI(cuMemAlloc_v2(&dy, sizeof hy), CUDA_SUCCESS);
    CHEQI(cuMemcpyHtoD_v2(dx, hx, sizeof hx), CUDA_SUCCESS);
    CHEQI(cuMemcpyHtoD_v2(dy, hy, sizeof hy), CUDA_SUCCESS);
    arg[0] = &dx; arg[1] = &dy; arg[2] = &a; arg[3] = &n;
    CHEQI(cuLaunchKernel(fn, 1u, 1u, 1u, 64u, 1u, 1u, 0u, NULL, arg, NULL),
          CUDA_SUCCESS);
    CHEQI(cuCtxSynchronize(), CUDA_SUCCESS);
    CHEQI(cuMemcpyDtoH_v2(hy, dy, sizeof hy), CUDA_SUCCESS);

    for (int i = 0; i < 64; i++)
        CHEQX(bits(hy[i]), bits(2.5f * ((float)i / 8.0f) + 1.25f));
    cuModuleUnload(mod);
    PASS();
}
TH_REG("blas", 3, "saxpy is bit-exact on every element", blas03)

static void blas04(void)
{
    static float hx[64], hy[64], ho[4];
    CUdeviceptr dx = 0, dy = 0, dou = 0;
    void       *mod = NULL, *fn = NULL, *ctx = NULL;
    CUdevice    dev;
    void       *arg[4];
    int         n = 64;
    double      want = 0.0, mag = 0.0;

    if (!host()) SKIP("no native back end on this host");
    for (int i = 0; i < 64; i++) {
        hx[i] = (float)((i % 13) - 6) / 4.0f;
        hy[i] = (float)((i % 7) - 3) / 2.0f;
        want += (double)hx[i] * (double)hy[i];
        mag  += fabs((double)hx[i] * (double)hy[i]);
    }

    CHEQI(cuInit(0u), CUDA_SUCCESS);
    CHEQI(cuDeviceGet(&dev, 0), CUDA_SUCCESS);
    CHEQI(cuCtxCreate_v2(&ctx, 0u, dev), CUDA_SUCCESS);
    CHEQI(cuModuleLoadData(&mod, SDOT), CUDA_SUCCESS);
    CHEQI(cuModuleGetFunction(&fn, mod, "sdot"), CUDA_SUCCESS);
    CHEQI(cuMemAlloc_v2(&dx, sizeof hx), CUDA_SUCCESS);
    CHEQI(cuMemAlloc_v2(&dy, sizeof hy), CUDA_SUCCESS);
    CHEQI(cuMemAlloc_v2(&dou, sizeof ho), CUDA_SUCCESS);
    CHEQI(cuMemcpyHtoD_v2(dx, hx, sizeof hx), CUDA_SUCCESS);
    CHEQI(cuMemcpyHtoD_v2(dy, hy, sizeof hy), CUDA_SUCCESS);
    arg[0] = &dx; arg[1] = &dy; arg[2] = &dou; arg[3] = &n;
    CHEQI(cuLaunchKernel(fn, 1u, 1u, 1u, 1u, 1u, 1u, 0u, NULL, arg, NULL),
          CUDA_SUCCESS);
    CHEQI(cuCtxSynchronize(), CUDA_SUCCESS);
    CHEQI(cuMemcpyDtoH_v2(ho, dou, sizeof ho), CUDA_SUCCESS);

    CHECK(fabs((double)ho[0] - want)
          <= (64.0 * 5.9604644775390625e-08) * mag);
    cuModuleUnload(mod);
    PASS();
}
TH_REG("blas", 4, "sdot holds the serial float32 error bound", blas04)

static void blas05(void)
{
    static float   hx[64], ho[4];
    static int32_t hi[4];
    CUdeviceptr dx = 0, dou = 0;
    void       *mod = NULL, *fn = NULL, *ctx = NULL;
    CUdevice    dev;
    void       *arg[3];
    int         n = 64;

    if (!host()) SKIP("no native back end on this host");
    for (int i = 0; i < 64; i++) hx[i] = 1.0f;
    hx[9]  = -4.0f;
    hx[40] =  4.0f;

    CHEQI(cuInit(0u), CUDA_SUCCESS);
    CHEQI(cuDeviceGet(&dev, 0), CUDA_SUCCESS);
    CHEQI(cuCtxCreate_v2(&ctx, 0u, dev), CUDA_SUCCESS);
    CHEQI(cuModuleLoadData(&mod, IMAX), CUDA_SUCCESS);
    CHEQI(cuModuleGetFunction(&fn, mod, "isamax"), CUDA_SUCCESS);
    CHEQI(cuMemAlloc_v2(&dx, sizeof hx), CUDA_SUCCESS);
    CHEQI(cuMemAlloc_v2(&dou, sizeof ho), CUDA_SUCCESS);
    CHEQI(cuMemcpyHtoD_v2(dx, hx, sizeof hx), CUDA_SUCCESS);
    arg[0] = &dx; arg[1] = &dou; arg[2] = &n;
    CHEQI(cuLaunchKernel(fn, 1u, 1u, 1u, 1u, 1u, 1u, 0u, NULL, arg, NULL),
          CUDA_SUCCESS);
    CHEQI(cuCtxSynchronize(), CUDA_SUCCESS);
    CHEQI(cuMemcpyDtoH_v2(ho, dou, sizeof ho), CUDA_SUCCESS);
    memcpy(hi, ho, sizeof hi);

    CHEQ(hi[0], 9);
    cuModuleUnload(mod);
    PASS();
}
TH_REG("blas", 5, "isamax takes the first of equal magnitudes", blas05)

static void blas06(void)
{
    FILE *f = fopen("/dev/null", "w");

    CHECK(lower(SAXPY, "saxpy"));
    lt_wclr();
    lt_zini(&ZM, (f != NULL) ? f : stderr, 1u, NULL);
    CHEQI(lt_zemit(&ZM, &B, "saxpy"), LT_OK);
    CHEQ(lt_wn(), 0u);
    if (f != NULL) fclose(f);
    PASS();
}
TH_REG("blas", 6, "saxpy reaches HLASM with nothing refused", blas06)

/* ---- Level 3 ---- */

#define G_M  4
#define G_N  3
#define G_K  5
#define G_B  3

static float GA[G_B * G_M * G_K], GB[G_B * G_K * G_N];
static float GC[G_B * G_M * G_N], GW[G_B * G_M * G_N];
static CUdeviceptr GDA, GDB, GDC, GDE;
static cublasHandle_t GH;

static int gini(void)
{
    void    *ctx = NULL;
    CUdevice dev;

    for (int i = 0; i < G_B * G_M * G_K; i++)
        GA[i] = (float)((i % 9) - 4) / 4.0f;
    for (int i = 0; i < G_B * G_K * G_N; i++)
        GB[i] = (float)((i % 7) - 3) / 2.0f;
    for (int i = 0; i < G_B * G_M * G_N; i++)
        GC[i] = (float)((i % 5) - 2) / 8.0f;
    if (cuInit(0u) != CUDA_SUCCESS) return 0;
    if (cuDeviceGet(&dev, 0) != CUDA_SUCCESS) return 0;
    if (cuCtxCreate_v2(&ctx, 0u, dev) != CUDA_SUCCESS) return 0;
    if (cuMemAlloc_v2(&GDA, sizeof GA) != CUDA_SUCCESS) return 0;
    if (cuMemAlloc_v2(&GDB, sizeof GB) != CUDA_SUCCESS) return 0;
    if (cuMemAlloc_v2(&GDC, sizeof GC) != CUDA_SUCCESS) return 0;
    if (cuMemAlloc_v2(&GDE, sizeof GC) != CUDA_SUCCESS) return 0;
    if (cuMemcpyHtoD_v2(GDA, GA, sizeof GA) != CUDA_SUCCESS) return 0;
    if (cuMemcpyHtoD_v2(GDB, GB, sizeof GB) != CUDA_SUCCESS) return 0;
    return cublasCreate_v2(&GH) == CUBLAS_STATUS_SUCCESS;
}

static double gref(int ta, int tb, int i, int j, float al, float be,
                   double *mag)
{
    double s = 0.0, m = 0.0, c = (double)GC[i + j * G_M];

    for (int l = 0; l < G_K; l++) {
        double a = (ta == 0) ? (double)GA[i + l * G_M] : (double)GA[l + i * G_K];
        double b = (tb == 0) ? (double)GB[l + j * G_K] : (double)GB[j + l * G_N];

        s += a * b;
        m += fabs(a * b);
    }
    if (be == 0.0f) { *mag = fabs((double)al) * m; return (double)al * s; }
    *mag = fabs((double)al) * m + fabs((double)be * c);
    return (double)al * s + (double)be * c;
}

static int gchk(int ta, int tb, float al, float be)
{
    double nu = (double)(G_K + 4) * 5.9604644775390625e-08;
    double gam = nu / (1.0 - nu);

    if (cuMemcpyDtoH_v2(GW, GDC, (size_t)(G_M * G_N) * sizeof GW[0])
        != CUDA_SUCCESS) return 0;
    for (int j = 0; j < G_N; j++)
        for (int i = 0; i < G_M; i++) {
            double mag = 0.0, w = gref(ta, tb, i, j, al, be, &mag);

            if (!(fabs((double)GW[i + j * G_M] - w) <= gam * mag)) return 0;
        }
    return 1;
}

static cublasStatus_t gcall(int ta, int tb, const float *al, const float *be)
{
    static const int LDA[2] = { G_M, G_K };
    static const int LDB[2] = { G_K, G_N };

    return cublasSgemm_v2(GH, (ta != 0) ? CUBLAS_OP_T : CUBLAS_OP_N,
                          (tb != 0) ? CUBLAS_OP_T : CUBLAS_OP_N,
                          G_M, G_N, G_K, al,
                          (const float *)(uintptr_t)GDA, LDA[ta],
                          (const float *)(uintptr_t)GDB, LDB[tb], be,
                          (float *)(uintptr_t)GDC, G_M);
}

static void blas07(void)
{
    float al = 0.75f, be = -0.25f;

    if (!host()) SKIP("no native back end on this host");
    CHECK(gini());
    for (int t = 0; t < 4; t++) {
        CHEQI(cuMemcpyHtoD_v2(GDC, GC, (size_t)(G_M * G_N) * sizeof GC[0]),
              CUDA_SUCCESS);
        CHEQI(gcall(t & 1, (t >> 1) & 1, &al, &be), CUBLAS_STATUS_SUCCESS);
        CHECK(gchk(t & 1, (t >> 1) & 1, al, be));
    }
    PASS();
}
TH_REG("blas", 7, "sgemm holds the bound in all four transpose modes", blas07)

static void blas08(void)
{
    static float poison[G_M * G_N];
    float al = 1.0f, be = 0.0f;

    if (!host()) SKIP("no native back end on this host");
    CHECK(gini());
    for (int i = 0; i < G_M * G_N; i++) poison[i] = nanf("");
    CHEQI(cuMemcpyHtoD_v2(GDC, poison, sizeof poison), CUDA_SUCCESS);
    CHEQI(gcall(0, 0, &al, &be), CUBLAS_STATUS_SUCCESS);
    CHECK(gchk(0, 0, al, be));
    PASS();
}
TH_REG("blas", 8, "a zero beta leaves C unread", blas08)

static void blas09(void)
{
    float al = 1.0f, be = 0.0f;

    if (!host()) SKIP("no native back end on this host");
    CHECK(gini());
    lt_wclr();
    CHEQI(cublasSgemm_v2(GH, (cublasOperation_t)9, CUBLAS_OP_N, G_M, G_N, G_K,
                         &al, (const float *)(uintptr_t)GDA, G_M,
                         (const float *)(uintptr_t)GDB, G_K, &be,
                         (float *)(uintptr_t)GDC, G_M),
          CUBLAS_STATUS_NOT_SUPPORTED);
    CHNE(lt_wn(), 0u);
    CHEQI(cublasSgemm_v2(GH, CUBLAS_OP_N, CUBLAS_OP_N, G_M, G_N, G_K, &al,
                         (const float *)(uintptr_t)GDA, G_M - 1,
                         (const float *)(uintptr_t)GDB, G_K, &be,
                         (float *)(uintptr_t)GDC, G_M),
          CUBLAS_STATUS_INVALID_VALUE);
    PASS();
}
TH_REG("blas", 9, "sgemm refuses a mode it does not know and a short lda", blas09)

static int gbit(int b)
{
    const float *p = (const float *)(uintptr_t)GDC;
    const float *q = (const float *)(uintptr_t)GDE;

    for (int i = 0; i < G_M * G_N; i++)
        if (bits(p[b * G_M * G_N + i]) != bits(q[i])) return 0;
    return 1;
}

static void blas10(void)
{
    float al = 0.75f, be = -0.25f;

    if (!host()) SKIP("no native back end on this host");
    CHECK(gini());
    CHEQI(cuMemcpyHtoD_v2(GDC, GC, sizeof GC), CUDA_SUCCESS);
    CHEQI(cublasSgemmStridedBatched(GH, CUBLAS_OP_N, CUBLAS_OP_N, G_M, G_N,
                                    G_K, &al, (const float *)(uintptr_t)GDA,
                                    G_M, G_M * G_K,
                                    (const float *)(uintptr_t)GDB, G_K,
                                    G_K * G_N, &be,
                                    (float *)(uintptr_t)GDC, G_M, G_M * G_N,
                                    G_B),
          CUBLAS_STATUS_SUCCESS);
    for (int b = 0; b < G_B; b++) {
        const float *a = (const float *)(uintptr_t)GDA + b * G_M * G_K;
        const float *q = (const float *)(uintptr_t)GDB + b * G_K * G_N;

        CHEQI(cuMemcpyHtoD_v2(GDE, GC + b * G_M * G_N,
                              (size_t)(G_M * G_N) * sizeof GC[0]),
              CUDA_SUCCESS);
        CHEQI(cublasSgemm_v2(GH, CUBLAS_OP_N, CUBLAS_OP_N, G_M, G_N, G_K, &al,
                             a, G_M, q, G_K, &be,
                             (float *)(uintptr_t)GDE, G_M),
              CUBLAS_STATUS_SUCCESS);
        CHECK(gbit(b));
    }
    PASS();
}
TH_REG("blas", 10, "a strided batch is three separate sgemms", blas10)

static void blas11(void)
{
    const float *ap[G_B], *bp[G_B];
    float       *cp[G_B];
    float        al = 0.75f, be = -0.25f;

    if (!host()) SKIP("no native back end on this host");
    CHECK(gini());
    CHEQI(cuMemcpyHtoD_v2(GDC, GC, sizeof GC), CUDA_SUCCESS);
    for (int b = 0; b < G_B; b++) {
        ap[b] = (const float *)(uintptr_t)GDA + b * G_M * G_K;
        bp[b] = (const float *)(uintptr_t)GDB + b * G_K * G_N;
        cp[b] = (float *)(uintptr_t)GDC + b * G_M * G_N;
    }
    CHEQI(cublasSgemmBatched(GH, CUBLAS_OP_N, CUBLAS_OP_N, G_M, G_N, G_K, &al,
                             ap, G_M, bp, G_K, &be, cp, G_M, G_B),
          CUBLAS_STATUS_SUCCESS);
    for (int b = 0; b < G_B; b++) {
        CHEQI(cuMemcpyHtoD_v2(GDE, GC + b * G_M * G_N,
                              (size_t)(G_M * G_N) * sizeof GC[0]),
              CUDA_SUCCESS);
        CHEQI(cublasSgemm_v2(GH, CUBLAS_OP_N, CUBLAS_OP_N, G_M, G_N, G_K, &al,
                             ap[b], G_M, bp[b], G_K, &be,
                             (float *)(uintptr_t)GDE, G_M),
              CUBLAS_STATUS_SUCCESS);
        CHECK(gbit(b));
    }
    PASS();
}
TH_REG("blas", 11, "a pointer-array batch agrees with the strided one", blas11)

static char GPTX[8192];

static int rdptx(void)
{
    FILE  *f = fopen("tests/kernels/tri_sgemm.ptx", "rb");
    size_t n;

    if (f == NULL) return 0;
    n = fread(GPTX, 1u, sizeof GPTX - 1u, f);
    (void)fclose(f);
    GPTX[n] = '\0';
    return n != 0u;
}

static void blas12(void)
{
    if (!host()) SKIP("no native back end on this host");
    CHECK(rdptx());
    CHECK(lower(GPTX, "sgemm"));
    lt_xini(&XM); CHEQI(lt_xemit(&XM, &B), LT_OK);
    lt_sini(&SM); CHEQI(lt_semit(&SM, &B), LT_OK);
    lt_rini(&RM); CHEQI(lt_remit(&RM, &B), LT_OK);
    lt_aini(&AM, LT_G_GFX1100); CHEQI(lt_aemit(&AM, &B), LT_OK);
    lt_kini(&KM); CHEQI(lt_kemit(&KM, &B, LSZ), LT_OK);
    lt_nini(&NMD, "sgemm", 4u); CHEQI(lt_nemit(&NMD, &B), LT_OK);
    PASS();
}
TH_REG("blas", 12, "six hosts take the same sgemm block", blas12)

/* ---- Level 3, the Ex forms ---- */

static cublasStatus_t xcall(int ta, int tb, const float *al, const float *be)
{
    static const int LDA[2] = { G_M, G_K };
    static const int LDB[2] = { G_K, G_N };

    return cublasGemmEx(GH, (ta != 0) ? CUBLAS_OP_T : CUBLAS_OP_N,
                        (tb != 0) ? CUBLAS_OP_T : CUBLAS_OP_N,
                        G_M, G_N, G_K, al,
                        (const void *)(uintptr_t)GDA, CUDA_R_32F, LDA[ta],
                        (const void *)(uintptr_t)GDB, CUDA_R_32F, LDB[tb], be,
                        (void *)(uintptr_t)GDE, CUDA_R_32F, G_M,
                        CUBLAS_COMPUTE_32F, 0);
}

static void blas13(void)
{
    float al = 0.75f, be = -0.25f;

    if (!host()) SKIP("no native back end on this host");
    CHECK(gini());
    for (int t = 0; t < 4; t++) {
        CHEQI(cuMemcpyHtoD_v2(GDC, GC, (size_t)(G_M * G_N) * sizeof GC[0]),
              CUDA_SUCCESS);
        CHEQI(cuMemcpyHtoD_v2(GDE, GC, (size_t)(G_M * G_N) * sizeof GC[0]),
              CUDA_SUCCESS);
        CHEQI(gcall(t & 1, (t >> 1) & 1, &al, &be), CUBLAS_STATUS_SUCCESS);
        CHEQI(xcall(t & 1, (t >> 1) & 1, &al, &be), CUBLAS_STATUS_SUCCESS);
        CHECK(gbit(0));
        CHECK(gchk(t & 1, (t >> 1) & 1, al, be));
    }
    PASS();
}
TH_REG("blas", 13, "GemmEx answers what Sgemm answers, bit for bit", blas13)

static void blas14(void)
{
    float al = 0.75f, be = -0.25f;

    if (!host()) SKIP("no native back end on this host");
    CHECK(gini());
    CHEQI(cuMemcpyHtoD_v2(GDC, GC, sizeof GC), CUDA_SUCCESS);
    CHEQI(cublasGemmStridedBatchedEx(GH, CUBLAS_OP_N, CUBLAS_OP_N, G_M, G_N,
                                     G_K, &al,
                                     (const void *)(uintptr_t)GDA,
                                     CUDA_R_32F, G_M, G_M * G_K,
                                     (const void *)(uintptr_t)GDB,
                                     CUDA_R_32F, G_K, G_K * G_N, &be,
                                     (void *)(uintptr_t)GDC, CUDA_R_32F, G_M,
                                     G_M * G_N, G_B, CUBLAS_COMPUTE_32F, 0),
          CUBLAS_STATUS_SUCCESS);
    for (int b = 0; b < G_B; b++) {
        const void *a = (const void *)((const float *)(uintptr_t)GDA
                                       + b * G_M * G_K);
        const void *q = (const void *)((const float *)(uintptr_t)GDB
                                       + b * G_K * G_N);

        CHEQI(cuMemcpyHtoD_v2(GDE, GC + b * G_M * G_N,
                              (size_t)(G_M * G_N) * sizeof GC[0]),
              CUDA_SUCCESS);
        CHEQI(cublasGemmEx(GH, CUBLAS_OP_N, CUBLAS_OP_N, G_M, G_N, G_K, &al,
                           a, CUDA_R_32F, G_M, q, CUDA_R_32F, G_K, &be,
                           (void *)(uintptr_t)GDE, CUDA_R_32F, G_M,
                           CUBLAS_COMPUTE_32F, 0),
              CUBLAS_STATUS_SUCCESS);
        CHECK(gbit(b));
    }
    PASS();
}
TH_REG("blas", 14, "a strided Ex batch is three separate GemmEx", blas14)

static void blas15(void)
{
    const void *ap[G_B], *bp[G_B];
    void       *cp[G_B];
    float       al = 0.75f, be = -0.25f;

    if (!host()) SKIP("no native back end on this host");
    CHECK(gini());
    CHEQI(cuMemcpyHtoD_v2(GDC, GC, sizeof GC), CUDA_SUCCESS);
    for (int b = 0; b < G_B; b++) {
        ap[b] = (const void *)((const float *)(uintptr_t)GDA + b * G_M * G_K);
        bp[b] = (const void *)((const float *)(uintptr_t)GDB + b * G_K * G_N);
        cp[b] = (void *)((float *)(uintptr_t)GDC + b * G_M * G_N);
    }
    CHEQI(cublasGemmBatchedEx(GH, CUBLAS_OP_N, CUBLAS_OP_N, G_M, G_N, G_K,
                              &al, ap, CUDA_R_32F, G_M, bp, CUDA_R_32F, G_K,
                              &be, cp, CUDA_R_32F, G_M, G_B,
                              CUBLAS_COMPUTE_32F, 0),
          CUBLAS_STATUS_SUCCESS);
    for (int b = 0; b < G_B; b++) {
        CHEQI(cuMemcpyHtoD_v2(GDE, GC + b * G_M * G_N,
                              (size_t)(G_M * G_N) * sizeof GC[0]),
              CUDA_SUCCESS);
        CHEQI(cublasGemmEx(GH, CUBLAS_OP_N, CUBLAS_OP_N, G_M, G_N, G_K, &al,
                           ap[b], CUDA_R_32F, G_M, bp[b], CUDA_R_32F, G_K,
                           &be, (void *)(uintptr_t)GDE, CUDA_R_32F, G_M,
                           CUBLAS_COMPUTE_32F, 0),
              CUBLAS_STATUS_SUCCESS);
        CHECK(gbit(b));
    }
    PASS();
}
TH_REG("blas", 15, "a pointer-array Ex batch agrees with the strided one", blas15)

static void blas16(void)
{
    float al = 1.0f, be = 0.0f;

    if (!host()) SKIP("no native back end on this host");
    CHECK(gini());
    lt_wclr();
    CHEQI(cublasGemmEx(GH, CUBLAS_OP_N, CUBLAS_OP_N, G_M, G_N, G_K, &al,
                       (const void *)(uintptr_t)GDA, CUDA_R_16F, G_M,
                       (const void *)(uintptr_t)GDB, CUDA_R_32F, G_K, &be,
                       (void *)(uintptr_t)GDC, CUDA_R_32F, G_M,
                       CUBLAS_COMPUTE_32F, 0),
          CUBLAS_STATUS_NOT_SUPPORTED);
    CHNE(lt_wn(), 0u);
    lt_wclr();
    CHEQI(cublasGemmEx(GH, CUBLAS_OP_N, CUBLAS_OP_N, G_M, G_N, G_K, &al,
                       (const void *)(uintptr_t)GDA, CUDA_R_32F, G_M,
                       (const void *)(uintptr_t)GDB, CUDA_R_32F, G_K, &be,
                       (void *)(uintptr_t)GDC, CUDA_R_32F, G_M,
                       CUBLAS_COMPUTE_64F, 0),
          CUBLAS_STATUS_NOT_SUPPORTED);
    CHNE(lt_wn(), 0u);
    CHECK(strcmp(cublasGetStatusString(CUBLAS_STATUS_SUCCESS),
                 "CUBLAS_STATUS_SUCCESS") == 0);
    CHECK(strcmp(cublasGetStatusString(CUBLAS_STATUS_NOT_SUPPORTED),
                 "CUBLAS_STATUS_NOT_SUPPORTED") == 0);
    PASS();
}
TH_REG("blas", 16, "a mixed pair of types and an f64 compute each refuse", blas16)

/* ---- Level 3, half precision ---- */

#define H_N 65536u

static uint16_t   SWA[H_N];
static uint16_t   SWH[H_N];
static float      SWC[H_N];
static CUdeviceptr SDA, SDB, SDC;

static float rwide(uint16_t h, uint32_t eb)
{
    uint32_t mb = 15u - eb, em = (1u << eb) - 1u;
    uint32_t e = ((uint32_t)h >> mb) & em;
    uint32_t m = (uint32_t)h & ((1u << mb) - 1u);
    int      bi = (int)((1u << (eb - 1u)) - 1u);
    float    v;

    if (e == em) v = (m != 0u) ? NAN : INFINITY;
    else if (e == 0u) v = ldexpf((float)m, 1 - bi - (int)mb);
    else v = ldexpf((float)(m + (1u << mb)), (int)e - bi - (int)mb);
    return (((uint32_t)h & 0x8000u) != 0u) ? -v : v;
}

static uint16_t rone(uint32_t eb)
{
    return (uint16_t)(((1u << (eb - 1u)) - 1u) << (15u - eb));
}

static int swini(void)
{
    void    *ctx = NULL;
    CUdevice dev;

    for (uint32_t i = 0; i < H_N; i++) SWA[i] = (uint16_t)i;
    if (cuInit(0u) != CUDA_SUCCESS) return 0;
    if (cuDeviceGet(&dev, 0) != CUDA_SUCCESS) return 0;
    if (cuCtxCreate_v2(&ctx, 0u, dev) != CUDA_SUCCESS) return 0;
    if (cuMemAlloc_v2(&SDA, sizeof SWA) != CUDA_SUCCESS) return 0;
    if (cuMemAlloc_v2(&SDB, 4u) != CUDA_SUCCESS) return 0;
    if (cuMemAlloc_v2(&SDC, sizeof SWC) != CUDA_SUCCESS) return 0;
    if (cuMemcpyHtoD_v2(SDA, SWA, sizeof SWA) != CUDA_SUCCESS) return 0;
    return cublasCreate_v2(&GH) == CUBLAS_STATUS_SUCCESS;
}

static int sweep(uint32_t eb, uint32_t half)
{
    cudaDataType_t dt = (eb == 5u) ? CUDA_R_16F : CUDA_R_16BF;
    uint16_t       b1[2];
    float          al = 1.0f, be = 0.0f;

    b1[0] = rone(eb);
    b1[1] = 0u;
    if (cuMemcpyHtoD_v2(SDB, b1, sizeof b1) != CUDA_SUCCESS) return 0;
    if (cublasGemmEx(GH, CUBLAS_OP_N, CUBLAS_OP_N, (int)H_N, 1, 1, &al,
                     (const void *)(uintptr_t)SDA, dt, (int)H_N,
                     (const void *)(uintptr_t)SDB, dt, 1, &be,
                     (void *)(uintptr_t)SDC, (half != 0u) ? dt : CUDA_R_32F,
                     (int)H_N, CUBLAS_COMPUTE_32F, 0)
        != CUBLAS_STATUS_SUCCESS) return 0;
    if (half != 0u)
        return cuMemcpyDtoH_v2(SWH, SDC, H_N * 2u) == CUDA_SUCCESS;
    return cuMemcpyDtoH_v2(SWC, SDC, sizeof SWC) == CUDA_SUCCESS;
}

static int isnanh(uint16_t h, uint32_t eb)
{
    uint32_t mb = 15u - eb, em = (1u << eb) - 1u;

    return ((((uint32_t)h >> mb) & em) == em
            && ((uint32_t)h & ((1u << mb) - 1u)) != 0u) ? 1 : 0;
}

static void blas17(void)
{
    if (!host()) SKIP("no native back end on this host");
    CHECK(swini());
    uint32_t bad = 0u;

    CHECK(sweep(5u, 0u));
    for (uint32_t i = 0; i < H_N; i++) {
        uint16_t h = (uint16_t)i;

        if (isnanh(h, 5u)) { CHECK(isnan(SWC[i])); continue; }
        if (bits(SWC[i]) == bits(0.0f + rwide(h, 5u))) continue;
        if (bad < 8u)
            printf("    h=%04x got=%08x want=%08x\n", (unsigned)h,
                   (unsigned)bits(SWC[i]), (unsigned)bits(0.0f + rwide(h, 5u)));
        bad++;
    }
    CHEQ(bad, 0u);
    PASS();
}
TH_REG("blas", 17, "every f16 pattern widens to the one right float", blas17)

static void blas18(void)
{
    if (!host()) SKIP("no native back end on this host");
    CHECK(swini());
    uint32_t bad = 0u;

    CHECK(sweep(8u, 0u));
    for (uint32_t i = 0; i < H_N; i++) {
        uint16_t h = (uint16_t)i;

        if (isnanh(h, 8u)) { CHECK(isnan(SWC[i])); continue; }
        if (bits(SWC[i]) == bits(0.0f + rwide(h, 8u))) continue;
        if (bad < 8u)
            printf("    h=%04x got=%08x want=%08x\n", (unsigned)h,
                   (unsigned)bits(SWC[i]), (unsigned)bits(0.0f + rwide(h, 8u)));
        bad++;
    }
    CHEQ(bad, 0u);
    PASS();
}
TH_REG("blas", 18, "every bf16 pattern widens to the one right float", blas18)

static void blas19(void)
{
    if (!host()) SKIP("no native back end on this host");
    CHECK(swini());
    for (uint32_t e = 0; e < 2u; e++) {
        uint32_t eb = (e == 0u) ? 5u : 8u;

        CHECK(sweep(eb, 1u));
        for (uint32_t i = 0; i < H_N; i++) {
            uint16_t h = (uint16_t)i;
            uint16_t w = (((uint32_t)h & 0x7FFFu) == 0u) ? (uint16_t)0u : h;

            if (isnanh(h, eb)) { CHECK(isnanh(SWH[i], eb)); continue; }
            CHEQX(SWH[i], w);
        }
    }
    PASS();
}
TH_REG("blas", 19, "a half survives the widen and the narrow unchanged", blas19)

static uint16_t hround(float v, uint32_t eb)
{
    cudaDataType_t dt = (eb == 5u) ? CUDA_R_16F : CUDA_R_16BF;
    uint16_t       b1[2], out[2];
    float          be = 0.0f;

    b1[0] = rone(eb);
    b1[1] = 0u;
    if (cuMemcpyHtoD_v2(SDA, b1, sizeof b1) != CUDA_SUCCESS) return 0xFFFFu;
    if (cuMemcpyHtoD_v2(SDB, b1, sizeof b1) != CUDA_SUCCESS) return 0xFFFFu;
    if (cublasGemmEx(GH, CUBLAS_OP_N, CUBLAS_OP_N, 1, 1, 1, &v,
                     (const void *)(uintptr_t)SDA, dt, 1,
                     (const void *)(uintptr_t)SDB, dt, 1, &be,
                     (void *)(uintptr_t)SDC, dt, 1, CUBLAS_COMPUTE_32F, 0)
        != CUBLAS_STATUS_SUCCESS) return 0xFFFFu;
    if (cuMemcpyDtoH_v2(out, SDC, sizeof out) != CUDA_SUCCESS) return 0xFFFFu;
    return out[0];
}

static void blas20(void)
{
    uint32_t mb = 10u, em = 31u, bi = 15u;

    if (!host()) SKIP("no native back end on this host");
    CHECK(swini());

    CHEQX(hround(1.0f + ldexpf(1.0f, -11), 5u), rone(5u));
    CHEQX(hround(1.0f + ldexpf(1.5f, -10), 5u),
          (uint16_t)(rone(5u) + 2u));
    CHEQX(hround(ldexpf(1.0f, -25), 5u), 0u);
    CHEQX(hround(ldexpf(3.0f, -25), 5u), 2u);
    CHEQX(hround(65520.0f, 5u), (uint16_t)(em << mb));
    CHEQX(hround(65519.0f, 5u),
          (uint16_t)(((em - 1u) << mb) | ((1u << mb) - 1u)));
    CHEQX(hround(-0.0f, 5u), 0x8000u);
    CHEQX(hround(1.0f + ldexpf(1.0f, -8), 8u), rone(8u));
    CHECK(bi == 15u && em == 31u);
    PASS();
}
TH_REG("blas", 20, "a tie narrows to even, and past the top to infinity", blas20)

/* ---- Level 3, the triangular solve ---- */

#define T_N 4

static float TSA[T_N * T_N], TSB[T_N * T_N], TSW[T_N * T_N];
static CUdeviceptr TDA, TDB;

static int tsini(int un)
{
    void    *ctx = NULL;
    CUdevice dev;

    for (int j = 0; j < T_N; j++)
        for (int i = 0; i < T_N; i++)
            TSA[i + j * T_N] = (i == j)
                ? ((un != 0) ? nanf("") : (float)(j + 2))
                : ((i < j) ? (float)((i + j) % 3) * 0.25f : nanf(""));
    for (int i = 0; i < T_N * T_N; i++)
        TSB[i] = (float)((i % 7) - 3) * 0.5f;
    if (cuInit(0u) != CUDA_SUCCESS) return 0;
    if (cuDeviceGet(&dev, 0) != CUDA_SUCCESS) return 0;
    if (cuCtxCreate_v2(&ctx, 0u, dev) != CUDA_SUCCESS) return 0;
    if (cuMemAlloc_v2(&TDA, sizeof TSA) != CUDA_SUCCESS) return 0;
    if (cuMemAlloc_v2(&TDB, sizeof TSB) != CUDA_SUCCESS) return 0;
    if (cuMemcpyHtoD_v2(TDA, TSA, sizeof TSA) != CUDA_SUCCESS) return 0;
    if (cuMemcpyHtoD_v2(TDB, TSB, sizeof TSB) != CUDA_SUCCESS) return 0;
    return cublasCreate_v2(&GH) == CUBLAS_STATUS_SUCCESS;
}

static cublasStatus_t tscall(cublasSideMode_t sd, cublasDiagType_t dg,
                             float al)
{
    const float *ap[1];
    float       *xp[1];

    ap[0] = (const float *)(uintptr_t)TDA;
    xp[0] = (float *)(uintptr_t)TDB;
    return cublasStrsmBatched(GH, sd, CUBLAS_FILL_MODE_UPPER, CUBLAS_OP_N, dg,
                              T_N, T_N, &al, ap, T_N, xp, T_N, 1);
}

static void blas21(void)
{
    double x[T_N];
    float  al = 0.75f;

    if (!host()) SKIP("no native back end on this host");
    CHECK(tsini(0));
    CHEQI(tscall(CUBLAS_SIDE_RIGHT, CUBLAS_DIAG_NON_UNIT, al),
          CUBLAS_STATUS_SUCCESS);
    CHEQI(cuMemcpyDtoH_v2(TSW, TDB, sizeof TSW), CUDA_SUCCESS);
    for (int r = 0; r < T_N; r++) {
        for (int j = 0; j < T_N; j++) {
            double acc = (double)al * (double)TSB[r + j * T_N];

            for (int q = 0; q < j; q++)
                acc -= x[q] * (double)TSA[q + j * T_N];
            x[j] = acc / (double)TSA[j + j * T_N];
            CHECK(fabs((double)TSW[r + j * T_N] - x[j])
                  <= 1e-5 * (fabs(x[j]) + 1.0));
        }
    }
    PASS();
}
TH_REG("blas", 21, "a right upper solve answers what substitution answers", blas21)

static void blas22(void)
{
    float al = 1.0f;

    if (!host()) SKIP("no native back end on this host");
    CHECK(tsini(1));
    CHEQI(tscall(CUBLAS_SIDE_RIGHT, CUBLAS_DIAG_UNIT, al),
          CUBLAS_STATUS_SUCCESS);
    CHEQI(cuMemcpyDtoH_v2(TSW, TDB, sizeof TSW), CUDA_SUCCESS);
    for (int i = 0; i < T_N * T_N; i++) CHECK(!isnan(TSW[i]));
    lt_wclr();
    CHEQI(tscall((cublasSideMode_t)9, CUBLAS_DIAG_NON_UNIT, al),
          CUBLAS_STATUS_NOT_SUPPORTED);
    CHNE(lt_wn(), 0u);
    PASS();
}
TH_REG("blas", 22, "a unit diagonal is never read, and a bad side refuses", blas22)

static void blas23(void)
{
    CHEQI((int)CUBLAS_COMPUTE_16F, 64);
    CHEQI((int)CUBLAS_COMPUTE_32F, 68);
    CHEQI((int)CUBLAS_COMPUTE_64F, 70);
    CHEQI((int)CUBLAS_COMPUTE_32F_FAST_16F, 74);
    CHEQI((int)CUBLAS_COMPUTE_32F_FAST_TF32, 77);
    CHEQI((int)CUDA_R_16F, 2);
    CHEQI((int)CUDA_R_16BF, 14);
    PASS();
}
TH_REG("blas", 23, "the compute and data type numbers are the ABI's, not ours", blas23)
