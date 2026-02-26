/*
 * nvload.c — hand a cubin to the driver's loader and say what it said,
 * without ever launching it.
 *
 *   nvload base.cubin batch.txt kernel
 *
 * batch.txt is "key byteoff lo hi" in hex, one candidate a line. Each gets
 * patched into base.cubin and goes through cuModuleLoadData,
 * cuModuleGetFunction and cuFuncLoad, which is as close to the device as
 * code gets without a launch. Nothing runs, so one context does the lot.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt.h"
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#  include <windows.h>
#else
#  include <dlfcn.h>
#endif

#define NL_IMG   (2u * 1024u * 1024u)
#define NL_LINE  256

typedef int CUresult;
typedef void (*nl_void_t)(void);

typedef CUresult (*nl_init_t)(unsigned);
typedef CUresult (*nl_dev_t)(int *, int);
typedef CUresult (*nl_ctx_t)(void **, unsigned, int);
typedef CUresult (*nl_dtor_t)(void *);
typedef CUresult (*nl_modl_t)(void **, const void *);
typedef CUresult (*nl_modu_t)(void *);
typedef CUresult (*nl_func_t)(void **, void *, const char *);
typedef CUresult (*nl_fld_t)(void *);

static nl_init_t f_init;
static nl_dev_t  f_dev;
static nl_ctx_t  f_ctx;
static nl_dtor_t f_ctxd;
static nl_modl_t f_modl;
static nl_modu_t f_modu;
static nl_func_t f_func;
static nl_fld_t  f_fld;

static uint8_t IMG[NL_IMG];
static uint8_t WRK[NL_IMG];
static uint32_t ILEN;

static void *drv(void)
{
#ifdef _WIN32
    return (void *)LoadLibraryA("C:\\Windows\\System32\\nvcuda.dll");
#else
    void *h = dlopen("/usr/lib/x86_64-linux-gnu/libcuda.so.1", RTLD_NOW);
    return h != NULL ? h : dlopen("libcuda.so.1", RTLD_NOW);
#endif
}

static nl_void_t sym(void *lib, const char *n)
{
    union { void *p; nl_void_t f; } u;
#ifdef _WIN32
    u.f = (nl_void_t)GetProcAddress((HMODULE)lib, n);
#else
    u.p = dlsym(lib, n);
#endif
    return u.f;
}

static int hook(void)
{
    void *lib = drv();

    if (lib == NULL) { fprintf(stderr, "nvload: no driver\n"); return 1; }
    f_init = (nl_init_t) sym(lib, "cuInit");
    f_dev  = (nl_dev_t)  sym(lib, "cuDeviceGet");
    f_ctx  = (nl_ctx_t)  sym(lib, "cuCtxCreate_v2");
    f_ctxd = (nl_dtor_t) sym(lib, "cuCtxDestroy_v2");
    f_modl = (nl_modl_t) sym(lib, "cuModuleLoadData");
    f_modu = (nl_modu_t) sym(lib, "cuModuleUnload");
    f_func = (nl_func_t) sym(lib, "cuModuleGetFunction");
    f_fld  = (nl_fld_t)  sym(lib, "cuFuncLoad");
    if (f_fld == NULL)
        fprintf(stderr, "nvload: no cuFuncLoad, gate three is absent\n");
    return (f_init && f_dev && f_ctx && f_modl && f_func) ? 0 : 1;
}

static int one(uint32_t at, uint64_t lo, uint64_t hi, const char *kern,
               int *rl, int *rf, int *rd)
{
    void *mod = NULL, *fn = NULL;

    if (at + 16u > ILEN) return 1;
    memcpy(WRK, IMG, ILEN);
    memcpy(WRK + at, &lo, 8u);
    memcpy(WRK + at + 8u, &hi, 8u);

    *rl = f_modl(&mod, WRK);
    *rf = -1;
    *rd = -1;
    if (*rl == 0) {
        *rf = f_func(&fn, mod, kern);
        if (*rf == 0 && f_fld != NULL) *rd = f_fld(fn);
        if (f_modu != NULL) f_modu(mod);
    }
    return 0;
}

static int run(const char *bp, const char *kern)
{
    FILE *h = fopen(bp, "r");
    char  ln[NL_LINE];

    if (h == NULL) { fprintf(stderr, "nvload: cannot read %s\n", bp); return 1; }
    while (fgets(ln, (int)sizeof ln, h) != NULL) {
        unsigned long long lo = 0ull, hi = 0ull;
        unsigned           key = 0u, at = 0u;
        int                rl = -1, rf = -1, rd = -1;

        if (sscanf(ln, "%x %x %llx %llx", &key, &at, &lo, &hi) != 4) continue;
        if (one(at, (uint64_t)lo, (uint64_t)hi, kern, &rl, &rf, &rd) != 0) {
            printf("%03X oob\n", key);
        } else {
            printf("%03X %d %d %d\n", key, rl, rf, rd);
        }
        fflush(stdout);
    }
    fclose(h);
    return 0;
}

int main(int argc, char **argv)
{
    void *ctx = NULL;
    int   dev = 0;
    FILE *h;

    if (argc != 4) {
        fprintf(stderr, "usage: nvload base.cubin batch.txt kernel\n");
        return 2;
    }
    h = fopen(argv[1], "rb");
    if (h == NULL) { fprintf(stderr, "nvload: cannot read %s\n", argv[1]); return 1; }
    ILEN = (uint32_t)fread(IMG, 1u, sizeof IMG, h);
    fclose(h);
    if (ILEN == 0u) { fprintf(stderr, "nvload: %s is empty\n", argv[1]); return 1; }

    if (hook() != 0) return 1;
    if (f_init(0u) != 0 || f_dev(&dev, 0) != 0) {
        fprintf(stderr, "nvload: no card\n");
        return 1;
    }
    if (f_ctx(&ctx, 0u, dev) != 0) { fprintf(stderr, "nvload: no context\n"); return 1; }

    {   int bad = run(argv[2], argv[3]);
        if (f_ctxd != NULL) f_ctxd(ctx);
        return bad; }
}
