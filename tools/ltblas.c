/*
 * ltblas.c — the numerical harness for the substituted BLAS.
 *
 * One Booth-generated PTX per routine, lowered once and offered to every
 * host, so a disagreement between two hosts on the same guest is a
 * translation defect and not a compiler having chosen differently.
 *
 * (c) 2026 Zane Hambly.
 */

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
#include "lt_sfpu.h"
#include "lt_why.h"
#include "lt_cfg.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <assert.h>

/* ---- Ceilings ---- */

#define BL_MAXN   256u
#define BL_SRC    262144u
#define BL_CASE   5u
#define BL_HOST   8u
#define BL_LINE   256u
#define BL_BASE   512u
#define BL_MAXE   8192u
#define BL_MAXC   1024u
#define BL_NGC   5u
#define BL_NTC   3u
#define BL_F16   5u
#define BL_BF16  8u

#define BL_U      5.9604644775390625e-08

/* ---- What a routine looks like ---- */

#define BL_ELEM   0u
#define BL_FRED   1u
#define BL_IRED   2u

#define BL_WX     1u
#define BL_WY     2u

typedef struct {
    const char *nm;
    uint8_t     nv;
    uint8_t     ns;
    uint8_t     kind;
    uint8_t     wr;
    uint8_t     nr;
} bl_rt_t;

static const bl_rt_t RT[] = {
    { "saxpy",  2u, 1u, BL_ELEM, BL_WY,         2u },
    { "sscal",  1u, 1u, BL_ELEM, BL_WX,         1u },
    { "scopy",  2u, 0u, BL_ELEM, BL_WY,         0u },
    { "sswap",  2u, 0u, BL_ELEM, BL_WX | BL_WY, 0u },
    { "srot",   2u, 2u, BL_ELEM, BL_WX | BL_WY, 2u },
    { "sdot",   2u, 0u, BL_FRED, 0u,            0u },
    { "sasum",  1u, 0u, BL_FRED, 0u,            0u },
    { "snrm2",  1u, 0u, BL_FRED, 0u,            0u },
    { "isamax", 1u, 0u, BL_IRED, 0u,            0u }
};

#define BL_NRT (sizeof RT / sizeof RT[0])

static const uint32_t CN[BL_CASE] = { 1u, 64u, 200u, 255u, 256u };

static const char *const HNM[BL_HOST] = {
    "x86", "a64", "rv", "amd", "spv", "nv", "z", "sfpu"
};

/* ---- What a GEMM case looks like ---- */

typedef struct {
    uint16_t m;
    uint16_t n;
    uint16_t k;
    float    al;
    float    be;
} bl_gc_t;

static const bl_gc_t GCS[BL_NGC] = {
    {  1u,  1u,   1u, 0.75f, -0.25f },
    {  8u,  8u,   8u, 0.75f, -0.25f },
    { 32u, 16u,  64u, 0.75f,  0.0f  },
    { 16u, 32u, 200u, 1.0f,  -0.25f },
    { 13u,  7u, 256u, 0.75f,  1.0f  }
};

static const char *const TNM[4] = { "nn", "tn", "nt", "tt" };

/* ---- Buffers ---- */

static char      SRC[BL_SRC];
static float     HX[BL_MAXN], HY[BL_MAXN];
static float     GX[BL_MAXN], GY[BL_MAXN];
static double    RX[BL_MAXN], RY[BL_MAXN];
static float     HO[4];
static int32_t   HI[4];
static float     MA[BL_MAXE], MB[BL_MAXE], MC0[BL_MAXC], MCG[BL_MAXC];
static uint16_t  HAH[BL_MAXE], HBH[BL_MAXE], HCI[BL_MAXC], HCG[BL_MAXC];
static double    WA[BL_MAXE], WB[BL_MAXE], WC[BL_MAXC];
static float     TA[BL_MAXE], TX0[BL_MAXC], TXG[BL_MAXC], TF[BL_MAXC];
static double    TR[BL_MAXC], TE[BL_MAXC];

static lt_pmod_t PM;
static lt_blk_t  B;
static lt_vmap_t VM;
static lt_xmod_t XM;
static lt_smod_t SM;
static lt_rmod_t RM;
static lt_amod_t AM;
static lt_kmod_t KM;
static lt_nmod_t NM;
static lt_zmod_t ZM;
static lt_umod_t UM;
static FILE     *ZF;

static const uint32_t LSZ[3] = { 64u, 1u, 1u };

static uint16_t    HWY[BL_HOST];
static const char *HWT[BL_HOST];
static uint32_t    HWN[BL_HOST];

static char      BNM[BL_BASE][48];
static double    BVL[BL_BASE];
static uint32_t  NBASE;

static uint32_t  NFAIL, NRUN, NEXACT, NCMP, NSPILL;
static double    WRAT;
static FILE     *OF;

/* ---- The world every run sees ---- */

static uint32_t mix(uint32_t i, uint32_t s)
{
    uint32_t h = i * 2654435761u + s * 40503u + 1u;

    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    return h;
}

static float gen(uint32_t i, uint32_t s, uint32_t rg)
{
    uint32_t h = mix(i, s);
    float    m;
    int      e;

    if (rg == 0u) return (float)((int32_t)(h % 4096u) - 2048) / 64.0f;
    m = 1.0f + (float)(h & 0x7FFFFFu) / 8388608.0f;
    e = (int)((h >> 24) % 9u) - 4;
    m = ldexpf(m, e);
    return ((h & 0x800000u) != 0u) ? -m : m;
}

static void world(uint32_t n, uint32_t rg)
{
    for (uint32_t i = 0; i < n && i < BL_MAXN; i++) {
        HX[i] = gen(i, 1u, rg);
        HY[i] = gen(i, 2u, rg);
        RX[i] = (double)HX[i];
        RY[i] = (double)HY[i];
    }
}

/* ---- The guest ---- */

static int guest(const char *path, const char *name)
{
    FILE     *f;
    size_t    n;
    uint32_t  fn = 0u;

    f = fopen(path, "rb");
    if (f == NULL) { printf("  cannot read %s\n", path); return 1; }
    n = fread(SRC, 1u, sizeof SRC - 1u, f);
    SRC[n] = 0;
    fclose(f);

    if (lt_pmod(&PM, SRC, (uint32_t)n) != LT_OK) { printf("  not PTX\n"); return 1; }
    while (fn < PM.nfn && strcmp(PM.fns[fn].name, name) != 0) fn++;
    if (fn >= PM.nfn) { printf("  no entry %s\n", name); return 1; }

    return (lt_pkern(&B, &VM, &PM, fn) == LT_OK) ? 0 : 1;
}

/* ---- Every host ---- */

static uint16_t wcap(lt_res_t r, uint32_t h)
{
    const lt_wrec_t *w;

    assert(h < BL_HOST);
    assert(lt_why_msgn > 0u);

    HWT[h] = NULL;
    HWN[h] = 0u;
    if (r == LT_OK || lt_wn() == 0u) return 0u;
    w = lt_wat(0u);
    if (w == NULL) return 0u;
    HWT[h] = w->what;
    HWN[h] = lt_wn();
    return w->code;
}

static void hosts(lt_res_t *r)
{
    if (ZF == NULL) ZF = fopen("/dev/null", "w");
    if (ZF == NULL) ZF = tmpfile();
    lt_wclr(); lt_xini(&XM); r[0] = lt_xemit(&XM, &B);
    HWY[0] = wcap(r[0], 0u);
    lt_wclr(); lt_sini(&SM); r[1] = lt_semit(&SM, &B);
    HWY[1] = wcap(r[1], 1u);
    lt_wclr(); lt_rini(&RM); r[2] = lt_remit(&RM, &B);
    HWY[2] = wcap(r[2], 2u);
    lt_wclr(); lt_aini(&AM, LT_G_GFX1100); r[3] = lt_aemit(&AM, &B);
    HWY[3] = wcap(r[3], 3u);
    lt_wclr(); lt_kini(&KM); r[4] = lt_kemit(&KM, &B, LSZ);
    HWY[4] = wcap(r[4], 4u);
    lt_wclr(); lt_nini(&NM, "blas", 4u); r[5] = lt_nemit(&NM, &B);
    HWY[5] = wcap(r[5], 5u);
    lt_wclr(); lt_zini(&ZM, ZF, 1u, NULL); r[6] = lt_zemit(&ZM, &B, "blas");
    HWY[6] = wcap(r[6], 6u);
    lt_wclr(); lt_uini(&UM, LT_T_WORMHOLE); r[7] = lt_uemit(&UM, &B);
    HWY[7] = wcap(r[7], 7u);
}

static void hline(const lt_res_t *r)
{
    assert(r != NULL);
    assert(BL_HOST == 8u);

    printf("  hosts:");
    for (uint32_t h = 0; h < BL_HOST; h++) {
        printf(" %s=%s", HNM[h],
               (r[h] == LT_OK) ? "ok" : ((r[h] == LT_EHOLE) ? "hole" : "no"));
        if (HWY[h] != 0u) {
            printf("(%s %s", lt_wname(HWY[h]),
                   (HWT[h] != NULL) ? HWT[h] : "?");
            if (HWN[h] > 1u) printf(" +%u", HWN[h] - 1u);
            printf(")");
        }
    }
    printf("\n");
}

/* ---- The x86 host ---- */

static CUdeviceptr DX, DY, DOU, DA, DB, DC;
static void       *CTX;
static int         READY;

static int setup(void)
{
    CUdevice dev;

    if (READY != 0) return 0;
    if (cuInit(0u) != CUDA_SUCCESS) return 1;
    if (cuDeviceGet(&dev, 0) != CUDA_SUCCESS) return 1;
    if (cuCtxCreate_v2(&CTX, 0u, dev) != CUDA_SUCCESS) return 1;
    if (cuMemAlloc_v2(&DX, BL_MAXN * 4u) != CUDA_SUCCESS) return 1;
    if (cuMemAlloc_v2(&DY, BL_MAXN * 4u) != CUDA_SUCCESS) return 1;
    if (cuMemAlloc_v2(&DOU, 64u) != CUDA_SUCCESS) return 1;
    if (cuMemAlloc_v2(&DA, BL_MAXE * 4u) != CUDA_SUCCESS) return 1;
    if (cuMemAlloc_v2(&DB, BL_MAXE * 4u) != CUDA_SUCCESS) return 1;
    if (cuMemAlloc_v2(&DC, BL_MAXC * 4u) != CUDA_SUCCESS) return 1;
    READY = 1;
    return 0;
}

static int run(const bl_rt_t *t, void *fn, uint32_t n)
{
    void    *arg[6];
    uint32_t k = 0u, nb, nl;
    int      nn = (int)n;
    float    s0 = 0.75f, s1 = -0.25f;

    if (cuMemcpyHtoD_v2(DX, HX, BL_MAXN * 4u) != CUDA_SUCCESS) return 1;
    if (cuMemcpyHtoD_v2(DY, HY, BL_MAXN * 4u) != CUDA_SUCCESS) return 1;
    memset(HO, 0, sizeof HO);
    if (cuMemcpyHtoD_v2(DOU, HO, sizeof HO) != CUDA_SUCCESS) return 1;

    arg[k++] = &DX;
    if (t->nv > 1u) arg[k++] = &DY;
    if (t->kind != BL_ELEM) arg[k++] = &DOU;
    if (t->ns > 0u) arg[k++] = &s0;
    if (t->ns > 1u) arg[k++] = &s1;
    arg[k] = &nn;

    nb = (t->kind == BL_ELEM) ? (n + 63u) / 64u : 1u;
    nl = (t->kind == BL_ELEM) ? 64u : 1u;
    if (cuLaunchKernel(fn, nb, 1u, 1u, nl, 1u, 1u, 0u, NULL, arg, NULL)
        != CUDA_SUCCESS) return 1;
    if (cuCtxSynchronize() != CUDA_SUCCESS) return 1;

    if (cuMemcpyDtoH_v2(GX, DX, BL_MAXN * 4u) != CUDA_SUCCESS) return 1;
    if (cuMemcpyDtoH_v2(GY, DY, BL_MAXN * 4u) != CUDA_SUCCESS) return 1;
    if (cuMemcpyDtoH_v2(HO, DOU, sizeof HO) != CUDA_SUCCESS) return 1;
    memcpy(HI, HO, sizeof HI);
    return 0;
}

/* ---- What the answer should be ---- */

static float fref(const bl_rt_t *t, uint32_t i, uint32_t b)
{
    float a = 0.75f, c = 0.75f, s = -0.25f, p, q;

    if (b == 0u) {
        if (strcmp(t->nm, "sscal") == 0) return a * HX[i];
        if (strcmp(t->nm, "sswap") == 0) return HY[i];
        p = c * HX[i];
        q = s * HY[i];
        return p + q;
    }
    if (strcmp(t->nm, "saxpy") == 0) { p = a * HX[i]; return p + HY[i]; }
    if (strcmp(t->nm, "scopy") == 0) return HX[i];
    if (strcmp(t->nm, "sswap") == 0) return HX[i];
    p = c * HY[i];
    q = s * HX[i];
    return p - q;
}

static double eref(const bl_rt_t *t, uint32_t i, uint32_t b, double *mag)
{
    double a = 0.75, c = 0.75, s = -0.25;

    if (b == 0u) {
        if (strcmp(t->nm, "sscal") == 0) { *mag = fabs(a * RX[i]); return a * RX[i]; }
        if (strcmp(t->nm, "sswap") == 0) { *mag = fabs(RY[i]); return RY[i]; }
        *mag = fabs(c * RX[i]) + fabs(s * RY[i]);
        return c * RX[i] + s * RY[i];
    }
    if (strcmp(t->nm, "saxpy") == 0) {
        *mag = fabs(a * RX[i]) + fabs(RY[i]);
        return a * RX[i] + RY[i];
    }
    if (strcmp(t->nm, "scopy") == 0) { *mag = fabs(RX[i]); return RX[i]; }
    if (strcmp(t->nm, "sswap") == 0) { *mag = fabs(RX[i]); return RX[i]; }
    *mag = fabs(c * RY[i]) + fabs(s * RX[i]);
    return c * RY[i] - s * RX[i];
}

static double rref(const bl_rt_t *t, uint32_t n, double *mag)
{
    double a = 0.0, m = 0.0;

    if (strcmp(t->nm, "sdot") == 0) {
        for (uint32_t i = 0; i < n; i++) { a += RX[i] * RY[i]; m += fabs(RX[i] * RY[i]); }
    } else if (strcmp(t->nm, "sasum") == 0) {
        for (uint32_t i = 0; i < n; i++) { a += fabs(RX[i]); m += fabs(RX[i]); }
    } else {
        for (uint32_t i = 0; i < n; i++) { a += RX[i] * RX[i]; m += RX[i] * RX[i]; }
        *mag = sqrt(m);
        return sqrt(a);
    }
    *mag = m;
    return a;
}

static int32_t iref(uint32_t n)
{
    int32_t b = 0;
    double  v = -1.0;

    for (uint32_t i = 0; i < n; i++)
        if (fabs(RX[i]) > v) { v = fabs(RX[i]); b = (int32_t)i; }
    return b;
}

/* ---- The committed baseline ---- */

static void bload(const char *path)
{
    char  ln[BL_LINE];
    FILE *f = fopen(path, "r");

    NBASE = 0u;
    if (f == NULL) return;
    while (NBASE < BL_BASE && fgets(ln, (int)sizeof ln, f) != NULL) {
        if (ln[0] == '#' || ln[0] == '\n') continue;
        if (sscanf(ln, "%47s %lf", BNM[NBASE], &BVL[NBASE]) == 2) NBASE++;
    }
    fclose(f);
}

static int bfind(const char *key, double *out)
{
    for (uint32_t i = 0; i < NBASE; i++)
        if (strcmp(BNM[i], key) == 0) { *out = BVL[i]; return 1; }
    return 0;
}

/* ---- Judging ---- */

static void judge(const char *key, double got, double want, double bound,
                  double mean, int exact)
{
    double err = fabs(got - want);
    double prev = 0.0;
    int    bad = 0, seen, drift = 0;

    NRUN++;
    NCMP++;
    if (exact >= 0) { if (exact != 0) NEXACT++; }
    if (bound > 0.0 && err / bound > WRAT) WRAT = err / bound;
    if (err > bound) bad = 1;
    if (exact == 0) bad = 1;
    seen = bfind(key, &prev);
    if (seen != 0 && mean != prev) { drift = 1; bad = 1; }

    printf("  %-5s %-26s got=%.9g want=%.9g err=%.3e bound=%.3e",
           bad ? "FAIL" : "ok", key, got, want, err, bound);
    if (bound > 0.0) printf(" rat=%.3g", err / bound);
    if (exact == 0) printf(" [not bit-exact]");
    if (drift != 0) printf(" [drift, baseline %.9g]", prev);
    if (seen == 0) printf(" [no baseline]");
    printf("\n");
    if (bad != 0) NFAIL++;
}

/* ---- Scoring one case ---- */

static void score(const bl_rt_t *t, uint32_t n, double *got, double *want,
                  double *bound, double *mean, int *exact)
{
    double   mag = 0.0, worst = 0.0, wb = 0.0;
    uint32_t nb = 0u;

    assert(t != NULL);
    assert(n > 0u);

    if (t->kind == BL_IRED) {
        *got = (double)HI[0];
        *want = (double)iref(n);
        *bound = 0.0;
        *mean = *got;
        return;
    }
    if (t->kind == BL_FRED) {
        *got = (double)HO[0];
        *want = rref(t, n, &mag);
        *bound = ((double)n * BL_U / (1.0 - (double)n * BL_U)) * mag;
        if (strcmp(t->nm, "snrm2") == 0) *bound = *bound * 0.5 + BL_U * mag;
        *mean = *got;
        *exact = -1;
        return;
    }
    for (uint32_t b = 0; b < 2u; b++) {
        const float *o = (b == 0u) ? GX : GY;

        if ((t->wr & (BL_WX << b)) == 0u) continue;
        nb++;
        for (uint32_t i = 0; i < n; i++) {
            double w = eref(t, i, b, &mag);
            double e = fabs((double)o[i] - w);
            double lb = (double)t->nr * BL_U * mag;

            if (fref(t, i, b) != o[i]) *exact = 0;
            if (e > worst) worst = e;
            wb = (wb > lb) ? wb : lb;
            *mean += (double)o[i];
        }
    }
    for (uint32_t i = n; i < BL_MAXN; i++)
        if (GX[i] != HX[i] || GY[i] != HY[i]) { *exact = 0; NSPILL++; }
    *mean /= (double)n * (double)nb;
    *got = worst;
    *want = 0.0;
    *bound = wb;
}

/* ---- One routine ---- */

static void one(const bl_rt_t *t, const char *dir, FILE *up)
{
    char path[BL_LINE], key[48];
    lt_res_t r[BL_HOST];
    void *mod = NULL, *fn = NULL;

    snprintf(path, sizeof path, "%s/%s.ptx", dir, t->nm);
    printf("%s\n", t->nm);
    if (guest(path, t->nm) != 0) { printf("  GUEST FAIL\n"); NFAIL++; return; }

    if (setup() != 0) { printf("  NO DEVICE\n"); NFAIL++; return; }
    if (cuModuleLoadData(&mod, SRC) != CUDA_SUCCESS ||
        cuModuleGetFunction(&fn, mod, t->nm) != CUDA_SUCCESS) {
        printf("  MODULE FAIL\n");
        lt_wdump(stdout);
        NFAIL++;
        return;
    }

    hosts(r);
    hline(r);

    for (uint32_t c = 0; c < BL_CASE * 2u; c++) {
        uint32_t n = CN[c % BL_CASE], rg = c / BL_CASE;
        double   want, got, mean = 0.0, bound;
        int      exact = 1;

        world(n, rg);
        if (run(t, fn, n) != 0) { printf("  RUN FAIL n=%u\n", n); NFAIL++; continue; }
        snprintf(key, sizeof key, "%s/r%u/n=%u", t->nm, rg, n);

        score(t, n, &got, &want, &bound, &mean, &exact);
        judge(key, got, want, bound, mean, exact);
        if (up != NULL) fprintf(up, "%-40s %.17g\n", key, mean);
    }
    cuModuleUnload(mod);

}

/* ---- Level 3 ---- */

static uint32_t aidx(const bl_gc_t *g, uint32_t tr, uint32_t i, uint32_t l)
{
    assert(g != NULL);
    assert(tr < 2u);

    return (tr == 0u) ? (i + l * (uint32_t)g->m) : (l + i * (uint32_t)g->k);
}

static uint32_t bidx(const bl_gc_t *g, uint32_t tr, uint32_t l, uint32_t j)
{
    assert(g != NULL);
    assert(tr < 2u);

    return (tr == 0u) ? (l + j * (uint32_t)g->k) : (j + l * (uint32_t)g->n);
}

static void gworld(uint32_t rg)
{
    assert(rg < 2u);
    assert(BL_MAXC <= BL_MAXE);

    for (uint32_t i = 0; i < BL_MAXE; i++) {
        MA[i] = gen(i, 4u, rg);
        MB[i] = gen(i, 5u, rg);
    }
    for (uint32_t i = 0; i < BL_MAXC; i++) MC0[i] = gen(i, 6u, rg);
}

static int grun(const bl_gc_t *g, void *fn, uint32_t ta, uint32_t tb)
{
    void    *arg[14];
    int32_t  mm, nn, kk, lda, ldb, ars, acs, brs, bcs, ldc, bz;
    float    al, be;
    uint32_t nbk;

    assert(g != NULL && fn != NULL);
    assert(ta < 2u && tb < 2u);

    mm = (int32_t)g->m; nn = (int32_t)g->n; kk = (int32_t)g->k;
    lda = (ta == 0u) ? mm : kk;
    ldb = (tb == 0u) ? kk : nn;
    ars = (ta == 0u) ? 1 : lda;
    acs = (ta == 0u) ? lda : 1;
    brs = (tb == 0u) ? 1 : ldb;
    bcs = (tb == 0u) ? ldb : 1;
    ldc = mm;
    bz  = (g->be == 0.0f) ? 1 : 0;
    al  = g->al;
    be  = g->be;

    if (cuMemcpyHtoD_v2(DA, MA, BL_MAXE * 4u) != CUDA_SUCCESS) return 1;
    if (cuMemcpyHtoD_v2(DB, MB, BL_MAXE * 4u) != CUDA_SUCCESS) return 1;
    if (cuMemcpyHtoD_v2(DC, MC0, BL_MAXC * 4u) != CUDA_SUCCESS) return 1;

    arg[0] = &DA;   arg[1] = &DB;   arg[2] = &DC;
    arg[3] = &al;   arg[4] = &be;
    arg[5] = &mm;   arg[6] = &nn;   arg[7] = &kk;
    arg[8] = &ars;  arg[9] = &acs;  arg[10] = &brs; arg[11] = &bcs;
    arg[12] = &ldc; arg[13] = &bz;

    nbk = ((uint32_t)mm + 63u) / 64u;
    if (cuLaunchKernel(fn, nbk, (uint32_t)nn, 1u, 64u, 1u, 1u, 0u, NULL, arg,
                       NULL) != CUDA_SUCCESS) return 1;
    if (cuCtxSynchronize() != CUDA_SUCCESS) return 1;
    return (cuMemcpyDtoH_v2(MCG, DC, BL_MAXC * 4u) == CUDA_SUCCESS) ? 0 : 1;
}

static void owrit(const bl_gc_t *g, uint32_t ta, uint32_t tb, uint32_t i,
                  uint32_t j, double s)
{
    assert(OF != NULL);
    assert(g->k > 0u);

    fprintf(OF, "%u\n%.17g\n", (uint32_t)g->k, s);
    for (uint32_t l = 0; l < (uint32_t)g->k; l++)
        fprintf(OF, "%.17g %.17g\n", (double)MA[aidx(g, ta, i, l)],
                (double)MB[bidx(g, tb, l, j)]);
}

static double gelem(const bl_gc_t *g, uint32_t ta, uint32_t tb, uint32_t i,
                    uint32_t j, double *mag, float *rf)
{
    double   s = 0.0, m = 0.0;
    float    sf = 0.0f, r;
    uint32_t o = i + j * (uint32_t)g->m;

    assert(mag != NULL && rf != NULL);
    assert(o < BL_MAXC);

    for (uint32_t l = 0; l < (uint32_t)g->k; l++) {
        float af = MA[aidx(g, ta, i, l)];
        float bf = MB[bidx(g, tb, l, j)];

        s += (double)af * (double)bf;
        m += fabs((double)af * (double)bf);
        sf += af * bf;
    }
    if (OF != NULL && g->k == 256u) owrit(g, ta, tb, i, j, s);
    s *= (double)g->al;
    m *= fabs((double)g->al);
    r = g->al * sf;
    if (g->be != 0.0f) {
        s += (double)g->be * (double)MC0[o];
        m += fabs((double)g->be * (double)MC0[o]);
        r += g->be * MC0[o];
    }
    *mag = m;
    *rf = r;
    return s;
}

static void gscore(const bl_gc_t *g, uint32_t ta, uint32_t tb, double *got,
                   double *bound, double *mean, int *exact)
{
    double   nu = (double)((uint32_t)g->k + 4u) * BL_U;
    double   gam = nu / (1.0 - nu), rat = -1.0, sum = 0.0;
    uint32_t nc = (uint32_t)g->m * (uint32_t)g->n;

    assert(nu < 1.0);
    assert(nc > 0u && nc <= BL_MAXC);

    *got = 0.0;
    *bound = 0.0;
    for (uint32_t j = 0; j < (uint32_t)g->n; j++)
        for (uint32_t i = 0; i < (uint32_t)g->m; i++) {
            uint32_t o = i + j * (uint32_t)g->m;
            double   mag = 0.0, w, e, bd, rr;
            float    rf = 0.0f;

            w = gelem(g, ta, tb, i, j, &mag, &rf);
            bd = gam * mag;
            e = fabs((double)MCG[o] - w);
            rr = (bd > 0.0) ? (e / bd) : ((e > 0.0) ? 1.0e30 : 0.0);
            if (rf != MCG[o]) *exact = 0;
            if (rr > rat) { rat = rr; *got = e; *bound = bd; }
            sum += (double)MCG[o];
        }
    for (uint32_t o = nc; o < BL_MAXC; o++)
        if (MCG[o] != MC0[o]) { *exact = 0; NSPILL++; }
    *mean = sum / (double)nc;
}

static void kline(const char *dir, const char *nm)
{
    char     path[BL_LINE];
    lt_res_t r[BL_HOST];

    assert(dir != NULL && nm != NULL);
    assert(BL_HOST == 8u);

    snprintf(path, sizeof path, "%s/%s.ptx", dir, nm);
    printf("%s\n", nm);
    if (guest(path, nm) != 0) { printf("  GUEST FAIL\n"); NFAIL++; return; }
    hosts(r);
    hline(r);
}

static void gemm(const char *dir, FILE *up)
{
    char     path[BL_LINE], key[48];
    lt_res_t r[BL_HOST];
    void    *mod = NULL, *fn = NULL;

    assert(dir != NULL);
    assert(BL_NGC == 5u);

    snprintf(path, sizeof path, "%s/sgemm.ptx", dir);
    printf("sgemm\n");
    if (guest(path, "sgemm") != 0) { printf("  GUEST FAIL\n"); NFAIL++; return; }
    if (setup() != 0) { printf("  NO DEVICE\n"); NFAIL++; return; }
    if (cuModuleLoadData(&mod, SRC) != CUDA_SUCCESS ||
        cuModuleGetFunction(&fn, mod, "sgemm") != CUDA_SUCCESS) {
        printf("  MODULE FAIL\n");
        lt_wdump(stdout);
        NFAIL++;
        return;
    }
    hosts(r);
    hline(r);

    for (uint32_t c = 0; c < BL_NGC * 8u; c++) {
        const bl_gc_t *g = &GCS[c % BL_NGC];
        uint32_t ta = (c / BL_NGC) & 1u, tb = ((c / BL_NGC) >> 1) & 1u;
        uint32_t rg = c / (BL_NGC * 4u);
        double   got, bound, mean = 0.0;
        int      exact = 1;

        gworld(rg);
        if (grun(g, fn, ta, tb) != 0) { printf("  RUN FAIL\n"); NFAIL++; continue; }
        snprintf(key, sizeof key, "sgemm/%s/r%u/%ux%ux%u",
                 TNM[(c / BL_NGC) % 4u], rg, g->m, g->n, g->k);
        gscore(g, ta, tb, &got, &bound, &mean, &exact);
        judge(key, got, 0.0, bound, mean, exact);
        if (up != NULL) fprintf(up, "%-40s %.17g\n", key, mean);
    }
    cuModuleUnload(mod);
}

/* ---- Level 3, the Ex forms ---- */

#define BL_NBAT 3u

static float MEX[BL_MAXC];

static int exrun(const bl_gc_t *g, cublasHandle_t h, uint32_t ta, uint32_t tb)
{
    int32_t mm, nn, kk, lda, ldb;
    float   al, be;

    assert(g != NULL && h != NULL);
    assert(ta < 2u && tb < 2u);

    mm = (int32_t)g->m; nn = (int32_t)g->n; kk = (int32_t)g->k;
    lda = (ta == 0u) ? mm : kk;
    ldb = (tb == 0u) ? kk : nn;
    al = g->al; be = g->be;

    if (cuMemcpyHtoD_v2(DA, MA, BL_MAXE * 4u) != CUDA_SUCCESS) return 1;
    if (cuMemcpyHtoD_v2(DB, MB, BL_MAXE * 4u) != CUDA_SUCCESS) return 1;
    if (cuMemcpyHtoD_v2(DC, MC0, BL_MAXC * 4u) != CUDA_SUCCESS) return 1;
    if (cublasGemmEx(h, (ta != 0u) ? CUBLAS_OP_T : CUBLAS_OP_N,
                     (tb != 0u) ? CUBLAS_OP_T : CUBLAS_OP_N, mm, nn, kk,
                     &al, (const void *)(uintptr_t)DA, CUDA_R_32F, lda,
                     (const void *)(uintptr_t)DB, CUDA_R_32F, ldb,
                     &be, (void *)(uintptr_t)DC, CUDA_R_32F, mm,
                     CUBLAS_COMPUTE_32F, 0) != CUBLAS_STATUS_SUCCESS)
        return 1;
    return (cuMemcpyDtoH_v2(MCG, DC, BL_MAXC * 4u) == CUDA_SUCCESS) ? 0 : 1;
}

static int exone(cublasHandle_t h, const bl_gc_t *g, uint32_t b)
{
    int32_t mm = (int32_t)g->m, nn = (int32_t)g->n, kk = (int32_t)g->k;
    uint32_t ea = (uint32_t)g->m * (uint32_t)g->k;
    uint32_t eb = (uint32_t)g->k * (uint32_t)g->n;
    uint32_t ec = (uint32_t)g->m * (uint32_t)g->n;
    float    al = g->al, be = g->be;

    assert(h != NULL && g != NULL);
    assert(b < BL_NBAT);

    return (cublasGemmEx(h, CUBLAS_OP_N, CUBLAS_OP_N, mm, nn, kk, &al,
                         (const void *)(uintptr_t)(DA + b * ea * 4u),
                         CUDA_R_32F, mm,
                         (const void *)(uintptr_t)(DB + b * eb * 4u),
                         CUDA_R_32F, kk, &be,
                         (void *)(uintptr_t)(DC + b * ec * 4u), CUDA_R_32F,
                         mm, CUBLAS_COMPUTE_32F, 0) == CUBLAS_STATUS_SUCCESS)
           ? 0 : 1;
}

static int exseq(cublasHandle_t h, const bl_gc_t *g, uint32_t n)
{
    assert(h != NULL && g != NULL);
    assert(n <= BL_MAXC);

    if (cuMemcpyHtoD_v2(DC, MC0, BL_MAXC * 4u) != CUDA_SUCCESS) return 1;
    for (uint32_t b = 0; b < BL_NBAT; b++)
        if (exone(h, g, b) != 0) return 1;
    return (cuMemcpyDtoH_v2(MEX, DC, n * 4u) == CUDA_SUCCESS) ? 0 : 1;
}

static void exbit(const char *key, uint32_t n)
{
    int exact = 1;

    assert(key != NULL);
    assert(n <= BL_MAXC);

    for (uint32_t i = 0; i < n; i++)
        if (memcmp(&MCG[i], &MEX[i], sizeof MCG[i]) != 0) exact = 0;
    judge(key, 0.0, 0.0, 0.0, (double)MCG[0], exact);
}

static void exbat(cublasHandle_t h, FILE *up)
{
    const bl_gc_t *g = &GCS[1];
    const void    *ap[BL_NBAT], *bp[BL_NBAT];
    void          *cp[BL_NBAT];
    int32_t        mm = (int32_t)g->m, nn = (int32_t)g->n, kk = (int32_t)g->k;
    uint32_t       ea = (uint32_t)g->m * (uint32_t)g->k;
    uint32_t       eb = (uint32_t)g->k * (uint32_t)g->n;
    uint32_t       ec = (uint32_t)g->m * (uint32_t)g->n;
    float          al = g->al, be = g->be;

    assert(h != NULL);
    assert(ec * BL_NBAT <= BL_MAXC);

    gworld(0u);
    if (exseq(h, g, ec * BL_NBAT) != 0) { printf("  RUN FAIL\n"); NFAIL++; return; }

    if (cuMemcpyHtoD_v2(DC, MC0, BL_MAXC * 4u) != CUDA_SUCCESS) return;
    if (cublasGemmStridedBatchedEx(h, CUBLAS_OP_N, CUBLAS_OP_N, mm, nn, kk,
                                   &al, (const void *)(uintptr_t)DA,
                                   CUDA_R_32F, mm, (long long)ea,
                                   (const void *)(uintptr_t)DB, CUDA_R_32F,
                                   kk, (long long)eb, &be,
                                   (void *)(uintptr_t)DC, CUDA_R_32F, mm,
                                   (long long)ec, (int)BL_NBAT,
                                   CUBLAS_COMPUTE_32F, 0)
        != CUBLAS_STATUS_SUCCESS) { printf("  RUN FAIL\n"); NFAIL++; return; }
    if (cuMemcpyDtoH_v2(MCG, DC, ec * BL_NBAT * 4u) != CUDA_SUCCESS) return;
    exbit("gemmstridedex/vs-gemmex", ec * BL_NBAT);
    if (up != NULL) fprintf(up, "%-40s %.17g\n", "gemmstridedex/vs-gemmex",
                            (double)MCG[0]);

    for (uint32_t b = 0; b < BL_NBAT; b++) {
        ap[b] = (const void *)(uintptr_t)(DA + b * ea * 4u);
        bp[b] = (const void *)(uintptr_t)(DB + b * eb * 4u);
        cp[b] = (void *)(uintptr_t)(DC + b * ec * 4u);
    }
    if (cuMemcpyHtoD_v2(DC, MC0, BL_MAXC * 4u) != CUDA_SUCCESS) return;
    if (cublasGemmBatchedEx(h, CUBLAS_OP_N, CUBLAS_OP_N, mm, nn, kk, &al,
                            ap, CUDA_R_32F, mm, bp, CUDA_R_32F, kk, &be,
                            cp, CUDA_R_32F, mm, (int)BL_NBAT,
                            CUBLAS_COMPUTE_32F, 0) != CUBLAS_STATUS_SUCCESS)
        { printf("  RUN FAIL\n"); NFAIL++; return; }
    if (cuMemcpyDtoH_v2(MCG, DC, ec * BL_NBAT * 4u) != CUDA_SUCCESS) return;
    exbit("gemmbatchedex/vs-gemmex", ec * BL_NBAT);
    if (up != NULL) fprintf(up, "%-40s %.17g\n", "gemmbatchedex/vs-gemmex",
                            (double)MCG[0]);
}

static void exref(cublasHandle_t h, FILE *up)
{
    char key[48];

    assert(h != NULL);
    assert(BL_NGC == 5u);

    for (uint32_t c = 0; c < BL_NGC * 8u; c++) {
        const bl_gc_t *g = &GCS[c % BL_NGC];
        uint32_t ta = (c / BL_NGC) & 1u, tb = ((c / BL_NGC) >> 1) & 1u;
        uint32_t rg = c / (BL_NGC * 4u);
        double   got, bound, mean = 0.0;
        int      exact = 1;

        gworld(rg);
        if (exrun(g, h, ta, tb) != 0) { printf("  RUN FAIL\n"); NFAIL++; continue; }
        snprintf(key, sizeof key, "gemmex/%s/r%u/%ux%ux%u",
                 TNM[(c / BL_NGC) % 4u], rg, g->m, g->n, g->k);
        gscore(g, ta, tb, &got, &bound, &mean, &exact);
        judge(key, got, 0.0, bound, mean, exact);
        if (up != NULL) fprintf(up, "%-40s %.17g\n", key, mean);
    }
}

static void gemmex(FILE *up)
{
    cublasHandle_t h = NULL;
    FILE          *keep = OF;

    assert(BL_NGC == 5u);
    assert(BL_NBAT <= BL_MAXC);

    printf("gemmex\n");
    if (setup() != 0) { printf("  NO DEVICE\n"); NFAIL++; return; }
    if (cublasCreate_v2(&h) != CUBLAS_STATUS_SUCCESS) {
        printf("  NO HANDLE\n");
        NFAIL++;
        return;
    }
    OF = NULL;
    exref(h, up);
    exbat(h, up);
    OF = keep;
    (void)cublasDestroy_v2(h);
}

/* ---- Level 3, half precision ---- */

typedef struct {
    uint32_t eb;
    uint32_t cw;
    uint32_t tr;
    uint32_t rg;
    uint32_t si;
} bl_hc_t;

static const uint8_t HCS[3][2] = { { 1u, 0u }, { 1u, 1u }, { 0u, 0u } };

static float hwide(uint16_t h, uint32_t eb)
{
    uint32_t mb = 15u - eb, em = (1u << eb) - 1u;
    uint32_t e = ((uint32_t)h >> mb) & em;
    uint32_t m = (uint32_t)h & ((1u << mb) - 1u);
    int      bi = (int)((1u << (eb - 1u)) - 1u);
    float    v;

    assert(eb == BL_F16 || eb == BL_BF16);
    assert(mb > 0u && mb < 16u);

    if (e == em) v = (m != 0u) ? NAN : INFINITY;
    else if (e == 0u) v = ldexpf((float)m, 1 - bi - (int)mb);
    else v = ldexpf((float)(m + (1u << mb)), (int)e - bi - (int)mb);
    return (((uint32_t)h & 0x8000u) != 0u) ? -v : v;
}

static uint16_t hnarr(float f, uint32_t eb)
{
    uint32_t mb = 15u - eb, em = (1u << eb) - 1u;
    uint32_t s = (signbit(f) != 0) ? 0x8000u : 0u;
    int      bi = (int)((1u << (eb - 1u)) - 1u), emin = 1 - bi, k = 0;
    double   av = fabs((double)f), r;

    assert(eb == BL_F16 || eb == BL_BF16);
    assert(mb > 0u && mb < 16u);

    if (isnan(f)) return (uint16_t)((em << mb) | (1u << (mb - 1u)));
    if (isinf(f)) return (uint16_t)(s | (em << mb));
    if (av == 0.0) return (uint16_t)s;
    (void)frexp(av, &k);
    k -= 1;
    if (k < emin) k = emin;
    r = nearbyint(ldexp(av, (int)mb - k));
    if (r >= ldexp(1.0, (int)mb + 1)) { k++; r = ldexp(1.0, (int)mb); }
    if (k == emin) return (uint16_t)(s | (uint32_t)r);
    if (k + bi >= (int)em) return (uint16_t)(s | (em << mb));
    return (uint16_t)(s | ((uint32_t)(k + bi) << mb)
                      | ((uint32_t)r - (1u << mb)));
}

static void hworld(uint32_t rg, uint32_t eb)
{
    assert(rg < 2u);
    assert(eb == BL_F16 || eb == BL_BF16);

    for (uint32_t i = 0; i < BL_MAXE; i++) {
        HAH[i] = hnarr(gen(i, 4u, rg), eb);
        HBH[i] = hnarr(gen(i, 5u, rg), eb);
        WA[i] = (double)hwide(HAH[i], eb);
        WB[i] = (double)hwide(HBH[i], eb);
    }
    for (uint32_t i = 0; i < BL_MAXC; i++) {
        HCI[i] = hnarr(gen(i, 6u, rg), eb);
        MC0[i] = hwide(HCI[i], eb);
        WC[i] = (double)MC0[i];
    }
}

static int hxrun(const bl_gc_t *g, cublasHandle_t h, const bl_hc_t *q)
{
    cudaDataType_t dt = (q->eb == BL_F16) ? CUDA_R_16F : CUDA_R_16BF;
    cudaDataType_t ct = (q->cw != 0u) ? dt : CUDA_R_32F;
    int32_t  mm = (int32_t)g->m, nn = (int32_t)g->n, kk = (int32_t)g->k;
    int32_t  lda = (q->tr == 0u) ? mm : kk;
    int32_t  ldb = (q->tr == 0u) ? kk : nn;
    float    al = g->al, be = g->be;

    assert(g != NULL && h != NULL);
    assert(q->tr < 2u);

    if (cuMemcpyHtoD_v2(DA, HAH, BL_MAXE * 2u) != CUDA_SUCCESS) return 1;
    if (cuMemcpyHtoD_v2(DB, HBH, BL_MAXE * 2u) != CUDA_SUCCESS) return 1;
    if (q->cw != 0u) {
        if (cuMemcpyHtoD_v2(DC, HCI, BL_MAXC * 2u) != CUDA_SUCCESS) return 1;
    } else if (cuMemcpyHtoD_v2(DC, MC0, BL_MAXC * 4u) != CUDA_SUCCESS) {
        return 1;
    }
    if (cublasGemmEx(h, (q->tr != 0u) ? CUBLAS_OP_T : CUBLAS_OP_N,
                     (q->tr != 0u) ? CUBLAS_OP_T : CUBLAS_OP_N, mm, nn, kk,
                     &al, (const void *)(uintptr_t)DA, dt, lda,
                     (const void *)(uintptr_t)DB, dt, ldb, &be,
                     (void *)(uintptr_t)DC, ct, mm, CUBLAS_COMPUTE_32F, 0)
        != CUBLAS_STATUS_SUCCESS) return 1;
    if (q->cw != 0u)
        return (cuMemcpyDtoH_v2(HCG, DC, BL_MAXC * 2u) == CUDA_SUCCESS) ? 0 : 1;
    return (cuMemcpyDtoH_v2(MCG, DC, BL_MAXC * 4u) == CUDA_SUCCESS) ? 0 : 1;
}

static double helem(const bl_gc_t *g, uint32_t tr, uint32_t i, uint32_t j,
                    double *mag, float *rf)
{
    double   s = 0.0, m = 0.0;
    float    sf = 0.0f, r;
    uint32_t o = i + j * (uint32_t)g->m;

    assert(mag != NULL && rf != NULL);
    assert(o < BL_MAXC);

    for (uint32_t l = 0; l < (uint32_t)g->k; l++) {
        double af = WA[aidx(g, tr, i, l)], bf = WB[bidx(g, tr, l, j)];

        s += af * bf;
        m += fabs(af * bf);
        sf += (float)af * (float)bf;
    }
    s *= (double)g->al;
    m *= fabs((double)g->al);
    r = g->al * sf;
    if (g->be != 0.0f) {
        s += (double)g->be * WC[o];
        m += fabs((double)g->be * WC[o]);
        r += g->be * (float)WC[o];
    }
    *mag = m;
    *rf = r;
    return s;
}

static void hscore(const bl_gc_t *g, const bl_hc_t *q, double *got,
                   double *bnd, double *mean, int *exact)
{
    double   nu = (double)((uint32_t)g->k + 4u) * BL_U;
    double   gam = nu / (1.0 - nu), rat = -1.0, sum = 0.0;
    double   uh = ldexp(1.0, -(int)(16u - q->eb));
    double   ab = ldexp(1.0, 1 - (int)((1u << (q->eb - 1u)) - 1u)
                             - (int)(15u - q->eb)) * 0.5;
    uint32_t nc = (uint32_t)g->m * (uint32_t)g->n;

    assert(nu < 1.0);
    assert(nc > 0u && nc <= BL_MAXC);

    *got = 0.0;
    *bnd = 0.0;
    for (uint32_t j = 0; j < (uint32_t)g->n; j++)
        for (uint32_t i = 0; i < (uint32_t)g->m; i++) {
            uint32_t o = i + j * (uint32_t)g->m;
            double   mag = 0.0, w, e, bd, rr, gv;
            float    rf = 0.0f;

            w = helem(g, q->tr, i, j, &mag, &rf);
            bd = gam * mag;
            if (q->cw != 0u) bd += uh * (fabs(w) + bd) + ab;
            gv = (q->cw != 0u) ? (double)hwide(HCG[o], q->eb) : (double)MCG[o];
            e = fabs(gv - w);
            rr = (bd > 0.0) ? (e / bd) : ((e > 0.0) ? 1.0e30 : 0.0);
            if (q->cw != 0u) {
                if (hnarr(rf, q->eb) != HCG[o]) *exact = 0;
            } else if (rf != MCG[o]) *exact = 0;
            if (rr > rat) { rat = rr; *got = e; *bnd = bd; }
            sum += gv;
        }
    for (uint32_t o = nc; o < BL_MAXC; o++) {
        if (q->cw != 0u && HCG[o] != HCI[o]) { *exact = 0; NSPILL++; }
        if (q->cw == 0u && MCG[o] != MC0[o]) { *exact = 0; NSPILL++; }
    }
    *mean = sum / (double)nc;
}

static void hone(cublasHandle_t h, FILE *up, const bl_hc_t *q)
{
    const bl_gc_t *g = &GCS[q->si];
    char     key[48];
    double   got, bnd, mean = 0.0;
    int      exact = 1;

    assert(h != NULL && q != NULL);
    assert(q->si < BL_NGC);

    hworld(q->rg, q->eb);
    if (hxrun(g, h, q) != 0) { printf("  RUN FAIL\n"); NFAIL++; return; }
    snprintf(key, sizeof key, "hgemm/%s/%s/r%u/%ux%ux%u",
             (q->eb == BL_F16) ? "f16" : "bf16",
             (q->cw != 0u) ? TNM[q->tr * 3u] : "f32", q->rg, g->m, g->n,
             g->k);
    hscore(g, q, &got, &bnd, &mean, &exact);
    judge(key, got, 0.0, bnd, mean, exact);
    if (up != NULL) fprintf(up, "%-40s %.17g\n", key, mean);
}

static void hgemm(const char *dir, FILE *up)
{
    cublasHandle_t h = NULL;

    assert(dir != NULL);
    assert(BL_NGC == 5u);

    kline(dir, "hgemm");
    if (setup() != 0) { printf("  NO DEVICE\n"); NFAIL++; return; }
    if (cublasCreate_v2(&h) != CUBLAS_STATUS_SUCCESS) {
        printf("  NO HANDLE\n");
        NFAIL++;
        return;
    }
    for (uint32_t f = 0; f < 2u; f++)
        for (uint32_t kd = 0; kd < 3u; kd++)
            for (uint32_t rg = 0; rg < 2u; rg++)
                for (uint32_t si = 0; si < BL_NGC; si++) {
                    bl_hc_t q;

                    q.eb = (f == 0u) ? BL_F16 : BL_BF16;
                    q.cw = HCS[kd][0];
                    q.tr = HCS[kd][1];
                    q.rg = rg;
                    q.si = si;
                    hone(h, up, &q);
                }
    (void)cublasDestroy_v2(h);
}

/* ---- Level 3, the triangular solve ---- */

typedef struct {
    uint16_t m;
    uint16_t n;
} bl_tc_t;

static const bl_tc_t TCS[BL_NTC] = {
    { 1u, 1u }, { 7u, 5u }, { 24u, 16u }
};

static const char *const SNM[16] = {
    "llnn", "rlnn", "lunn", "runn", "llnu", "rlnu", "lunu", "runu",
    "lltn", "rltn", "lutn", "rutn", "lltu", "rltu", "lutu", "rutu"
};

static uint32_t tord(uint32_t md)
{
    uint32_t up = (md >> 1) & 1u, tr = (md >> 2) & 1u;

    assert(md < 16u);
    assert(BL_NTC == 3u);

    return (((up != 0u) == (tr == 0u)) == ((md & 1u) != 0u)) ? 1u : 0u;
}

static void tworld(uint32_t md, uint32_t na, uint32_t rg)
{
    uint32_t up = (md >> 1) & 1u, un = (md >> 3) & 1u;

    assert(na > 0u && na * na <= BL_MAXE);
    assert(rg < 2u);

    for (uint32_t j = 0; j < na; j++)
        for (uint32_t i = 0; i < na; i++) {
            uint32_t o = i + j * na;
            int      in = (up != 0u) ? (i <= j) : (i >= j);

            if (i == j)
                TA[o] = (un != 0u) ? NAN : (2.0f + fabsf(gen(o, 7u, rg)));
            else TA[o] = (in != 0) ? (gen(o, 7u, rg) * 0.25f) : NAN;
        }
    for (uint32_t i = 0; i < BL_MAXC; i++) TX0[i] = gen(i, 8u, rg);
}

static double tael(uint32_t md, uint32_t na, uint32_t r, uint32_t c)
{
    uint32_t tr = (md >> 2) & 1u, up = (md >> 1) & 1u, un = (md >> 3) & 1u;
    uint32_t i = (tr != 0u) ? c : r, j = (tr != 0u) ? r : c;
    int      in;

    assert(md < 16u);
    assert(i < na && j < na);

    if (r == c) return (un != 0u) ? 1.0 : (double)TA[i + j * na];
    in = (up != 0u) ? (i <= j) : (i >= j);
    return (in != 0) ? (double)TA[i + j * na] : 0.0;
}

static void tsolve(uint32_t md, uint32_t na, uint32_t nb, uint32_t ldb,
                   double al)
{
    uint32_t sd = md & 1u, fw = tord(md);

    assert(md < 16u);
    assert(na > 0u && nb > 0u);

    for (uint32_t t = 0; t < nb; t++)
        for (uint32_t z = 0; z < na; z++) {
            uint32_t s = (fw != 0u) ? z : (na - 1u - z);
            uint32_t o = (sd != 0u) ? (t + s * ldb) : (s + t * ldb);
            double   acc = al * (double)TX0[o], er, d, x;
            float    fa = (float)al * TX0[o];

            er = BL_U * fabs(acc);
            for (uint32_t y = 0; y < z; y++) {
                uint32_t pp = (fw != 0u) ? y : (na - 1u - y);
                uint32_t po = (sd != 0u) ? (t + pp * ldb) : (pp + t * ldb);
                double   a = (sd != 0u) ? tael(md, na, pp, s)
                                        : tael(md, na, s, pp);
                double   tm = TR[po] * a;

                er += fabs(a) * TE[po] + BL_U * (fabs(acc) + 2.0 * fabs(tm));
                acc -= tm;
                fa -= TF[po] * (float)a;
            }
            d = tael(md, na, s, s);
            x = acc / d;
            TR[o] = x;
            TF[o] = fa / (float)d;
            TE[o] = er / fabs(d) + BL_U * fabs(x);
        }
}

static int trun(uint32_t md, cublasHandle_t h, uint32_t na, uint32_t m,
                uint32_t n)
{
    const float *ap[1];
    float       *xp[1];
    float        al = 0.75f;

    assert(h != NULL);
    assert(md < 16u);

    if (cuMemcpyHtoD_v2(DA, TA, BL_MAXE * 4u) != CUDA_SUCCESS) return 1;
    if (cuMemcpyHtoD_v2(DC, TX0, BL_MAXC * 4u) != CUDA_SUCCESS) return 1;
    ap[0] = (const float *)(uintptr_t)DA;
    xp[0] = (float *)(uintptr_t)DC;
    if (cublasStrsmBatched(h, ((md & 1u) != 0u) ? CUBLAS_SIDE_RIGHT
                                                : CUBLAS_SIDE_LEFT,
                           (((md >> 1) & 1u) != 0u) ? CUBLAS_FILL_MODE_UPPER
                                                    : CUBLAS_FILL_MODE_LOWER,
                           (((md >> 2) & 1u) != 0u) ? CUBLAS_OP_T
                                                    : CUBLAS_OP_N,
                           (((md >> 3) & 1u) != 0u) ? CUBLAS_DIAG_UNIT
                                                    : CUBLAS_DIAG_NON_UNIT,
                           (int)m, (int)n, &al, ap, (int)na, xp, (int)m, 1)
        != CUBLAS_STATUS_SUCCESS) return 1;
    return (cuMemcpyDtoH_v2(TXG, DC, BL_MAXC * 4u) == CUDA_SUCCESS) ? 0 : 1;
}

static void tscore(uint32_t md, uint32_t na, uint32_t nb, uint32_t ldb,
                   double *got, double *bnd, double *mean, int *exact)
{
    double   rat = -1.0, sum = 0.0;
    uint32_t sd = md & 1u, nc = na * nb;

    assert(nc > 0u && nc <= BL_MAXC);
    assert(md < 16u);

    *got = 0.0;
    *bnd = 0.0;
    for (uint32_t t = 0; t < nb; t++)
        for (uint32_t s = 0; s < na; s++) {
            uint32_t o = (sd != 0u) ? (t + s * ldb) : (s + t * ldb);
            double   e = fabs((double)TXG[o] - TR[o]), rr;

            rr = (TE[o] > 0.0) ? (e / TE[o]) : ((e > 0.0) ? 1.0e30 : 0.0);
            if (TF[o] != TXG[o]) *exact = 0;
            if (rr > rat) { rat = rr; *got = e; *bnd = TE[o]; }
            sum += (double)TXG[o];
        }
    for (uint32_t o = 0; o < BL_MAXC; o++)
        if (o >= nc && TXG[o] != TX0[o]) { *exact = 0; NSPILL++; }
    *mean = sum / (double)nc;
}

static void tone(cublasHandle_t h, FILE *up, uint32_t md, uint32_t ci,
                 uint32_t rg)
{
    const bl_tc_t *c = &TCS[ci];
    uint32_t na = ((md & 1u) != 0u) ? c->n : c->m;
    uint32_t nb = ((md & 1u) != 0u) ? c->m : c->n;
    char     key[48];
    double   got, bnd, mean = 0.0;
    int      exact = 1;

    assert(h != NULL && ci < BL_NTC);
    assert(md < 16u);

    tworld(md, na, rg);
    if (trun(md, h, na, c->m, c->n) != 0) {
        printf("  RUN FAIL\n");
        NFAIL++;
        return;
    }
    tsolve(md, na, nb, c->m, 0.75);
    snprintf(key, sizeof key, "strsm/%s/r%u/%ux%u", SNM[md], rg, c->m, c->n);
    tscore(md, na, nb, c->m, &got, &bnd, &mean, &exact);
    judge(key, got, 0.0, bnd, mean, exact);
    if (up != NULL) fprintf(up, "%-40s %.17g\n", key, mean);
}

static void tbat(cublasHandle_t h, FILE *up)
{
    const float *ap[3];
    float       *xp[3];
    float        al = 0.75f;
    uint32_t     na = TCS[1].n, m = TCS[1].m, e = TCS[1].m * TCS[1].n;
    int          exact = 1;

    assert(h != NULL);
    assert(e * 3u <= BL_MAXC);

    tworld(3u, na, 0u);
    for (uint32_t b = 1; b < 3u; b++)
        for (uint32_t i = 0; i < e; i++) TX0[b * e + i] = TX0[i];
    if (cuMemcpyHtoD_v2(DA, TA, BL_MAXE * 4u) != CUDA_SUCCESS) return;
    if (cuMemcpyHtoD_v2(DC, TX0, BL_MAXC * 4u) != CUDA_SUCCESS) return;
    for (uint32_t b = 0; b < 3u; b++) {
        ap[b] = (const float *)(uintptr_t)DA;
        xp[b] = (float *)(uintptr_t)DC + b * e;
    }
    if (cublasStrsmBatched(h, CUBLAS_SIDE_RIGHT, CUBLAS_FILL_MODE_UPPER,
                           CUBLAS_OP_N, CUBLAS_DIAG_NON_UNIT, (int)m,
                           (int)TCS[1].n, &al, ap, (int)na, xp, (int)m, 3)
        != CUBLAS_STATUS_SUCCESS) { printf("  RUN FAIL\n"); NFAIL++; return; }
    if (cuMemcpyDtoH_v2(TXG, DC, BL_MAXC * 4u) != CUDA_SUCCESS) return;
    tsolve(3u, na, TCS[1].m, m, 0.75);
    for (uint32_t b = 1; b < 3u; b++)
        for (uint32_t i = 0; i < e; i++)
            if (memcmp(&TXG[i], &TXG[b * e + i], sizeof TXG[0]) != 0)
                exact = 0;
    judge("strsmbatched/vs-one", 0.0, 0.0, 0.0, (double)TXG[0], exact);
    if (up != NULL) fprintf(up, "%-40s %.17g\n", "strsmbatched/vs-one",
                            (double)TXG[0]);
}

static void trsm(const char *dir, FILE *up)
{
    cublasHandle_t h = NULL;

    assert(dir != NULL);
    assert(BL_NTC == 3u);

    kline(dir, "strsm");
    if (setup() != 0) { printf("  NO DEVICE\n"); NFAIL++; return; }
    if (cublasCreate_v2(&h) != CUBLAS_STATUS_SUCCESS) {
        printf("  NO HANDLE\n");
        NFAIL++;
        return;
    }
    for (uint32_t md = 0; md < 16u; md++) tone(h, up, md, 1u, 0u);
    for (uint32_t rg = 0; rg < 2u; rg++)
        for (uint32_t ci = 0; ci < BL_NTC; ci++) {
            if (ci == 1u && rg == 0u) continue;
            tone(h, up, 3u, ci, rg);
        }
    tbat(h, up);
    (void)cublasDestroy_v2(h);
}

/* ---- Report ---- */

int main(int argc, char **argv)
{
    const char *dir = "blas/obj";
    FILE       *up = NULL;

    if (argc > 3 || (argc > 1 && argv[1][0] == '-')
        || (argc > 2 && strcmp(argv[2], "--needle") != 0
                     && strcmp(argv[2], "--update") != 0)) {
        fprintf(stderr, "usage: ltblas [dir [--needle | --update]]\n"
                        "  dir       where the kernels' PTX is, default blas/obj\n"
                        "  --needle  also write blas/obj/gneed.txt for needle/gemmo\n"
                        "  --update  rewrite blas/base.txt from this run\n");
        return 2;
    }
    if (lt_cfini() != LT_OK) { lt_wdump(stderr); return 2; }
    if (argc > 1) dir = argv[1];
    bload("blas/base.txt");
    if (argc > 2 && strcmp(argv[2], "--needle") == 0)
        OF = fopen("blas/obj/gneed.txt", "w");
    if (argc > 2 && strcmp(argv[2], "--update") == 0) {
        up = fopen("blas/base.txt", "w");
        if (up != NULL)
            fprintf(up, "# The mean this host last produced, per routine and count.\n"
                        "# Regenerated by tools/ltblas --update. Host is x86-64.\n");
    }
    printf("ltblas: %u routines, guest is Booth PTX, host that runs is x86\n\n",
           (uint32_t)BL_NRT + 3u);
    for (uint32_t i = 0; i < BL_NRT; i++) one(&RT[i], dir, up);
    gemm(dir, up);
    gemmex(up);
    hgemm(dir, up);
    trsm(dir, up);
    if (up != NULL) fclose(up);
    if (OF != NULL) { fclose(OF); printf("wrote blas/obj/gneed.txt\n"); }
    printf("\n%u comparisons, %u failed, %u wrote past n", NCMP, NFAIL, NSPILL);
    printf(", worst err/bound %.3g", WRAT);
    if (NCMP > NFAIL) printf(", %u of the elementwise cases bit-exact", NEXACT);
    printf("\n");
    return (NFAIL == 0u) ? 0 : 1;
}
