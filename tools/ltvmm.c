/*
 * ltvmm.c — a CUDA driver API program that owns none of Latimer and asks for
 * its memory through the virtual memory allocator rather than cuMemAlloc.
 *
 * It reserves an address range, creates one allocation, maps it, grants
 * itself read and write, runs a kernel over the mapped bytes and checks the
 * arithmetic before unmapping. Nothing here is linked against the translator.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef _WIN32
#define _GNU_SOURCE
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>

#ifdef _WIN32
#  include <windows.h>
#  define VM_DRV "nvcuda.dll"
#else
#  include <dlfcn.h>
#  define VM_DRV "libcuda.so.1"
#endif

/* ---- Ceilings ---- */

#define VM_N      256u
#define VM_GRAIN  4096u
#define VM_SPAN   (2u * VM_GRAIN)

/* ---- Driver entry points ---- */

typedef int CUresult;
typedef unsigned long long CUdptr;
typedef unsigned long long CUmemh;
typedef void (*vm_void_t)(void);

typedef struct { int type; int id; } vm_loc_t;

typedef struct {
    int      type;
    int      rhandle;
    vm_loc_t location;
    void    *w32meta;
    struct {
        unsigned char  ctype;
        unsigned char  rdma;
        unsigned short usage;
        unsigned char  rsv[4];
    } aflags;
} vm_prop_t;

typedef struct { vm_loc_t location; int flags; } vm_desc_t;

typedef CUresult (*vm_init_t)(unsigned);
typedef CUresult (*vm_dev_t)(int *, int);
typedef CUresult (*vm_name_t)(char *, int, int);
typedef CUresult (*vm_ctx_t)(void **, unsigned, int);
typedef CUresult (*vm_gran_t)(size_t *, const vm_prop_t *, unsigned);
typedef CUresult (*vm_rsv_t)(CUdptr *, size_t, size_t, CUdptr, unsigned long long);
typedef CUresult (*vm_afre_t)(CUdptr, size_t);
typedef CUresult (*vm_cre_t)(CUmemh *, size_t, const vm_prop_t *, unsigned long long);
typedef CUresult (*vm_map_t)(CUdptr, size_t, size_t, CUmemh, unsigned long long);
typedef CUresult (*vm_unmp_t)(CUdptr, size_t);
typedef CUresult (*vm_rel_t)(CUmemh);
typedef CUresult (*vm_sacc_t)(CUdptr, size_t, const vm_desc_t *, size_t);
typedef CUresult (*vm_h2d_t)(CUdptr, const void *, size_t);
typedef CUresult (*vm_d2h_t)(void *, CUdptr, size_t);
typedef CUresult (*vm_modl_t)(void **, const void *);
typedef CUresult (*vm_func_t)(void **, void *, const char *);
typedef CUresult (*vm_lnch_t)(void *, unsigned, unsigned, unsigned,
                              unsigned, unsigned, unsigned, unsigned,
                              void *, void **, void **);
typedef CUresult (*vm_sync_t)(void);
typedef CUresult (*vm_estr_t)(CUresult, const char **);

static vm_init_t f_init;
static vm_dev_t  f_dev;
static vm_name_t f_name;
static vm_ctx_t  f_ctx;
static vm_gran_t f_gran;
static vm_rsv_t  f_rsv;
static vm_afre_t f_afre;
static vm_cre_t  f_cre;
static vm_map_t  f_map;
static vm_unmp_t f_unmp;
static vm_rel_t  f_rel;
static vm_sacc_t f_sacc;
static vm_h2d_t  f_h2d;
static vm_d2h_t  f_d2h;
static vm_modl_t f_modl;
static vm_func_t f_func;
static vm_lnch_t f_lnch;
static vm_sync_t f_sync;
static vm_estr_t f_estr;

/* The values the driver was asked for, and which spec/nv/vmm.spec records. */

#define VM_PINNED   1
#define VM_DEVICE   1
#define VM_HNONE    0
#define VM_RW       3
#define VM_GRECOMM  1

static const char SAXPY[] =
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    ".entry saxpy (\n"
    "\t.param .u64 px,\n"
    "\t.param .u64 py,\n"
    "\t.param .f32 a\n"
    ")\n"
    "{\n"
    "\t.reg .u32 %r<4>;\n"
    "\t.reg .u64 %rd<9>;\n"
    "\t.reg .f32 %f<5>;\n"
    "$BB0:\n"
    "\tld.param.u64 %rd1, [px];\n"
    "\tld.param.u64 %rd2, [py];\n"
    "\tld.param.f32 %f4, [a];\n"
    "\tmov.u32 %r1, %ctaid.x;\n"
    "\tmov.u32 %r2, %ntid.x;\n"
    "\tmul.lo.u32 %r3, %r1, %r2;\n"
    "\tmov.u32 %r1, %tid.x;\n"
    "\tadd.u32 %r3, %r3, %r1;\n"
    "\tcvt.u64.u32 %rd3, %r3;\n"
    "\tmad.lo.u64 %rd4, %rd3, 4, %rd1;\n"
    "\tld.global.f32 %f1, [%rd4];\n"
    "\tmad.lo.u64 %rd5, %rd3, 4, %rd2;\n"
    "\tld.global.f32 %f2, [%rd5];\n"
    "\tmul.rn.f32 %f3, %f1, %f4;\n"
    "\tadd.rn.f32 %f3, %f3, %f2;\n"
    "\tst.global.f32 [%rd5], %f3;\n"
    "\texit;\n"
    "}\n";

static float X[VM_N];
static float Y[VM_N];
static float G[VM_N];

/* ---- Dynamic loading ---- */

static void *drv(void)
{
#ifdef _WIN32
    return (void *)LoadLibraryA(VM_DRV);
#else
    return dlopen(VM_DRV, RTLD_NOW);
#endif
}

static vm_void_t sym(void *lib, const char *n)
{
#ifdef _WIN32
    union { FARPROC p; vm_void_t f; } u;
    u.p = GetProcAddress((HMODULE)lib, n);
#else
    union { void *p; vm_void_t f; } u;
    u.p = dlsym(lib, n);
#endif
    return u.f;
}

static int hook(void *lib)
{
    f_init = (vm_init_t)sym(lib, "cuInit");
    f_dev  = (vm_dev_t) sym(lib, "cuDeviceGet");
    f_name = (vm_name_t)sym(lib, "cuDeviceGetName");
    f_ctx  = (vm_ctx_t) sym(lib, "cuCtxCreate_v2");
    f_gran = (vm_gran_t)sym(lib, "cuMemGetAllocationGranularity");
    f_rsv  = (vm_rsv_t) sym(lib, "cuMemAddressReserve");
    f_afre = (vm_afre_t)sym(lib, "cuMemAddressFree");
    f_cre  = (vm_cre_t) sym(lib, "cuMemCreate");
    f_map  = (vm_map_t) sym(lib, "cuMemMap");
    f_unmp = (vm_unmp_t)sym(lib, "cuMemUnmap");
    f_rel  = (vm_rel_t) sym(lib, "cuMemRelease");
    f_sacc = (vm_sacc_t)sym(lib, "cuMemSetAccess");
    f_h2d  = (vm_h2d_t) sym(lib, "cuMemcpyHtoD_v2");
    f_d2h  = (vm_d2h_t) sym(lib, "cuMemcpyDtoH_v2");
    f_modl = (vm_modl_t)sym(lib, "cuModuleLoadData");
    f_func = (vm_func_t)sym(lib, "cuModuleGetFunction");
    f_lnch = (vm_lnch_t)sym(lib, "cuLaunchKernel");
    f_sync = (vm_sync_t)sym(lib, "cuCtxSynchronize");
    f_estr = (vm_estr_t)sym(lib, "cuGetErrorString");

    return f_init != NULL && f_dev != NULL && f_ctx != NULL && f_gran != NULL
        && f_rsv != NULL && f_afre != NULL && f_cre != NULL && f_map != NULL
        && f_unmp != NULL && f_rel != NULL && f_sacc != NULL && f_h2d != NULL
        && f_d2h != NULL && f_modl != NULL && f_func != NULL && f_lnch != NULL;
}

static int fail(const char *what, CUresult r)
{
    const char *s = NULL;

    if (f_estr != NULL && f_estr(r, &s) == 0 && s != NULL)
        fprintf(stderr, "ltvmm: %s failed, %d, %s\n", what, r, s);
    else
        fprintf(stderr, "ltvmm: %s failed, %d\n", what, r);
    return 1;
}

int main(void)
{
    void     *lib, *ctx = NULL, *mod = NULL, *fn = NULL;
    vm_prop_t prop;
    vm_desc_t desc;
    CUdptr    va = 0, px, py;
    CUmemh    h = 0;
    size_t    gran = 0;
    float     a = 2.5f;
    void     *args[3];
    char      name[256];
    int       dev = 0, bad = 0;
    CUresult  r;

    lib = drv();
    if (lib == NULL) { fprintf(stderr, "ltvmm: no %s here\n", VM_DRV); return 1; }
    if (!hook(lib)) {
        fprintf(stderr, "ltvmm: the driver is missing an entry point\n");
        return 1;
    }

    r = f_init(0u);        if (r != 0) return fail("cuInit", r);
    r = f_dev(&dev, 0);    if (r != 0) return fail("cuDeviceGet", r);
    name[0] = '\0';
    if (f_name != NULL && f_name(name, (int)sizeof name, dev) == 0)
        printf("ltvmm: %s\n", name);
    r = f_ctx(&ctx, 0u, dev); if (r != 0) return fail("cuCtxCreate", r);

    memset(&prop, 0, sizeof prop);
    prop.type          = VM_PINNED;
    prop.rhandle       = VM_HNONE;
    prop.location.type = VM_DEVICE;
    prop.location.id   = dev;

    r = f_gran(&gran, &prop, VM_GRECOMM);
    if (r != 0) return fail("cuMemGetAllocationGranularity", r);
    if (gran == 0u || (VM_SPAN % gran) != 0u) {
        fprintf(stderr, "ltvmm: %llu is no use as a granularity\n",
                (unsigned long long)gran);
        return 1;
    }
    printf("ltvmm: granularity %llu\n", (unsigned long long)gran);

    r = f_rsv(&va, VM_SPAN, 0u, 0u, 0ull);
    if (r != 0) return fail("cuMemAddressReserve", r);
    r = f_cre(&h, VM_SPAN, &prop, 0ull);
    if (r != 0) return fail("cuMemCreate", r);
    r = f_map(va, VM_SPAN, 0u, h, 0ull);
    if (r != 0) return fail("cuMemMap", r);

    memset(&desc, 0, sizeof desc);
    desc.location.type = VM_DEVICE;
    desc.location.id   = dev;
    desc.flags         = VM_RW;
    r = f_sacc(va, VM_SPAN, &desc, 1u);
    if (r != 0) return fail("cuMemSetAccess", r);

    r = f_rel(h);
    if (r != 0) return fail("cuMemRelease", r);

    for (unsigned i = 0; i < VM_N; i++) {
        X[i] = (float)i;
        Y[i] = (float)(VM_N - i);
    }
    px = va;
    py = va + VM_GRAIN;
    r = f_h2d(px, X, sizeof X); if (r != 0) return fail("cuMemcpyHtoD x", r);
    r = f_h2d(py, Y, sizeof Y); if (r != 0) return fail("cuMemcpyHtoD y", r);

    r = f_modl(&mod, SAXPY);         if (r != 0) return fail("cuModuleLoadData", r);
    r = f_func(&fn, mod, "saxpy");   if (r != 0) return fail("cuModuleGetFunction", r);

    args[0] = &px;
    args[1] = &py;
    args[2] = &a;
    r = f_lnch(fn, VM_N / 64u, 1u, 1u, 64u, 1u, 1u, 0u, NULL, args, NULL);
    if (r != 0) return fail("cuLaunchKernel", r);
    if (f_sync != NULL) { r = f_sync(); if (r != 0) return fail("cuCtxSynchronize", r); }

    r = f_d2h(G, py, sizeof G); if (r != 0) return fail("cuMemcpyDtoH", r);

    for (unsigned i = 0; i < VM_N; i++) {
        float want = a * X[i] + Y[i];

        if (G[i] == want) continue;
        if (bad < 4)
            fprintf(stderr, "ltvmm: [%u] is %g and should be %g\n",
                    i, (double)G[i], (double)want);
        bad++;
    }

    r = f_unmp(va, VM_SPAN);       if (r != 0) return fail("cuMemUnmap", r);
    r = f_afre(va, VM_SPAN);       if (r != 0) return fail("cuMemAddressFree", r);

    if (bad != 0) {
        fprintf(stderr, "ltvmm: %d of %u wrong\n", bad, VM_N);
        return 1;
    }
    printf("ltvmm: %u elements of a*x+y through the allocator, all correct\n",
           VM_N);
    return 0;
}
