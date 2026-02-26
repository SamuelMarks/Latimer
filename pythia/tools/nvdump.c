/*
 * nvdump.c — run a cubin untouched on the NVIDIA card and keep what it wrote,
 * so a translation of the same kernel has something to be held against.
 *
 *   nvdump one.cubin outdir
 *
 * One cubin a run, since a faulting kernel wedges the device for the next.
 * Scratch, seed and parameter block match tools/amdrt.c so both sides see
 * the same world.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_sass.h"
#include "lt_nv.h"
#include "lt_why.h"
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#  include <windows.h>
#else
#  include <dlfcn.h>
#endif

#define ND_IMG   (8u * 1024u * 1024u)
#define ND_SCR   (1u << 20)
#define ND_HEAD  (1u << 19)
#define ND_PRM   LT_MAX_KBLK

typedef int CUresult;
typedef unsigned long long CUdptr;
typedef void (*nd_void_t)(void);

typedef CUresult (*nd_init_t)(unsigned);
typedef CUresult (*nd_dev_t)(int *, int);
typedef CUresult (*nd_ctx_t)(void **, unsigned, int);
typedef CUresult (*nd_dtor_t)(void *);
typedef CUresult (*nd_modl_t)(void **, const void *);
typedef CUresult (*nd_func_t)(void **, void *, const char *);
typedef CUresult (*nd_alloc_t)(CUdptr *, size_t);
typedef CUresult (*nd_free_t)(CUdptr);
typedef CUresult (*nd_h2d_t)(CUdptr, const void *, size_t);
typedef CUresult (*nd_d2h_t)(void *, CUdptr, size_t);
typedef CUresult (*nd_lnch_t)(void *, unsigned, unsigned, unsigned,
                              unsigned, unsigned, unsigned, unsigned,
                              void *, void **, void **);
typedef CUresult (*nd_sync_t)(void);

static nd_init_t  f_init;
static nd_dev_t   f_dev;
static nd_ctx_t   f_ctx;
static nd_dtor_t  f_ctxd;
static nd_modl_t  f_modl;
static nd_func_t  f_func;
static nd_alloc_t f_alloc;
static nd_free_t  f_free;
static nd_h2d_t   f_h2d;
static nd_d2h_t   f_d2h;
static nd_lnch_t  f_lnch;
static nd_sync_t  f_sync;

static uint8_t   IMG[ND_IMG];
static uint8_t   SEED[ND_SCR];
static uint8_t   GOT[ND_SCR];
static uint8_t   PBLK[ND_PRM];
static lt_img_t  M;
static lt_skd_t  KD;
static uint32_t  NRUN, NOK, NNOKD, NNOLD, NFAIL;
static void     *CTX;
static int       DEV;

static void *drv(void)
{
#ifdef _WIN32
    return (void *)LoadLibraryA("C:\\Windows\\System32\\nvcuda.dll");
#else
    void *h = dlopen("/usr/lib/x86_64-linux-gnu/libcuda.so.1", RTLD_NOW);
    return h != NULL ? h : dlopen("libcuda.so.1", RTLD_NOW);
#endif
}

static nd_void_t sym(void *lib, const char *n)
{
    union { void *p; nd_void_t f; } u;
#ifdef _WIN32
    u.f = (nd_void_t)GetProcAddress((HMODULE)lib, n);
#else
    u.p = dlsym(lib, n);
#endif
    return u.f;
}

static int hook(void)
{
    void *lib = drv();

    if (lib == NULL) { fprintf(stderr, "nvdump: no driver\n"); return 1; }
    f_init  = (nd_init_t)  sym(lib, "cuInit");
    f_dev   = (nd_dev_t)   sym(lib, "cuDeviceGet");
    f_ctx   = (nd_ctx_t)   sym(lib, "cuCtxCreate_v2");
    f_ctxd  = (nd_dtor_t)  sym(lib, "cuCtxDestroy_v2");
    f_modl  = (nd_modl_t)  sym(lib, "cuModuleLoadData");
    f_func  = (nd_func_t)  sym(lib, "cuModuleGetFunction");
    f_alloc = (nd_alloc_t) sym(lib, "cuMemAlloc_v2");
    f_free  = (nd_free_t)  sym(lib, "cuMemFree_v2");
    f_h2d   = (nd_h2d_t)   sym(lib, "cuMemcpyHtoD_v2");
    f_d2h   = (nd_d2h_t)   sym(lib, "cuMemcpyDtoH_v2");
    f_lnch  = (nd_lnch_t)  sym(lib, "cuLaunchKernel");
    f_sync  = (nd_sync_t)  sym(lib, "cuCtxSynchronize");
    return (f_init && f_dev && f_ctx && f_modl && f_func && f_alloc
            && f_h2d && f_d2h && f_lnch && f_sync) ? 0 : 1;
}

/* ---- Parameter shape ---- */

static lt_kprm_t PR;

static int shape(const char *kern)
{
    lt_wclr();
    if (lt_sshp(&PR, &M, kern, LT_NV_PBASE) != LT_OK) {
        fprintf(stderr, "nvdump: %s says nothing about its parameters\n", kern);
        lt_wdump(stderr);
        return 1;
    }
    return 0;
}

static int pfill(uint8_t *blk, uint32_t cap, uint64_t p)
{
    uint32_t gap  = lt_kgap(&PR, ND_SCR - ND_HEAD);
    uint32_t used = 0u;

    if (gap == 0u) return 1;
    if (lt_kfill(blk, cap, &used, &PR, p, gap) != LT_OK) {
        lt_wdump(stderr);
        return 1;
    }
    return 0;
}

/* ---- One kernel ---- */

static int launch(const char *name, uint32_t smem)
{
    void   *mod, *fn;
    CUdptr  dscr;
    void   *xtra[5];
    size_t  n = PR.size;

    if (f_modl(&mod, IMG) != 0) return 1;
    if (f_func(&fn, mod, name) != 0) return 1;
    if (f_alloc(&dscr, ND_SCR) != 0) return 1;
    if (f_h2d(dscr, SEED, ND_SCR) != 0) return 1;

    if (pfill(PBLK, (uint32_t)sizeof PBLK, (uint64_t)dscr + ND_HEAD) != 0)
        return 1;

    xtra[0] = (void *)(uintptr_t)1u;
    xtra[1] = PBLK;
    xtra[2] = (void *)(uintptr_t)2u;
    xtra[3] = &n;
    xtra[4] = (void *)(uintptr_t)0u;

    if (f_lnch(fn, 1u, 1u, 1u, 64u, 1u, 1u, smem, NULL, NULL, xtra) != 0) return 1;
    if (f_sync() != 0) return 1;
    if (f_d2h(GOT, dscr, ND_SCR) != 0) return 1;
    f_free(dscr);
    return 0;
}

static void one(const char *path, const char *out)
{
    const char *base, *name;
    char        dp[512];
    FILE       *f;
    uint32_t    n;

    f = fopen(path, "rb");
    if (f == NULL) return;
    n = (uint32_t)fread(IMG, 1u, sizeof IMG, f);
    fclose(f);

    lt_wclr();
    if (lt_load(&M, IMG, n) != LT_OK || lt_snkr(&M) == 0u) return;
    name = lt_sknm(&M, 0);
    if (name == NULL) return;

    NRUN++;
    if (lt_skd(&KD, &M, name, LT_NV_PBASE) != LT_OK) { NNOKD++; return; }
    if (shape(name) != 0) { NNOKD++; return; }

    if (f_ctx(&CTX, 0u, DEV) != 0) { NFAIL++; return; }
    {   int bad = launch(name, KD.smem);
        if (f_ctxd != NULL) f_ctxd(CTX);
        if (bad != 0) {
            NFAIL++;
            printf("  would not run  %s\n", path);
            return;
        } }

    base = strrchr(path, '/');
    base = (base != NULL) ? base + 1 : path;
    snprintf(dp, sizeof dp, "%s/%s.bin", out, base);
    f = fopen(dp, "wb");
    if (f == NULL) { NNOLD++; return; }
    fwrite(GOT, 1u, ND_SCR, f);
    fclose(f);
    NOK++;
}

int main(int argc, char **argv)
{

    if (argc != 3) { fprintf(stderr, "usage: nvdump one.cubin outdir\n"); return 2; }
    if (hook()) return 1;
    if (f_init(0u) != 0 || f_dev(&DEV, 0) != 0) {
        fprintf(stderr, "nvdump: no card\n");
        return 1;
    }

    for (uint32_t i = 0; i < ND_SCR; i++) SEED[i] = (uint8_t)(i * 7u + 3u);
    one(argv[1], argv[2]);
    return NOK == 1u ? 0 : 1;
}

