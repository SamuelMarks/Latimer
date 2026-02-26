/*
 * nvfire.c — run one candidate instruction on the card and keep what it left
 * behind, in a process that expects to be killed.
 *
 *   nvfire base.cubin kernel patchoff lo hi out.bin ms
 *
 * One candidate a process, since a fault poisons the context and a hang takes
 * the process down. out.bin.res is written up front and rewritten as each
 * stage survives, so even a process that never comes back leaves a verdict.
 *
 * (c) 2026 Zane Hambly.
 */

#define _GNU_SOURCE
#include "lt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#  include <windows.h>
#else
#  include <dlfcn.h>
#  include <pthread.h>
#  include <unistd.h>
#endif

#define NF_IMG  (2u * 1024u * 1024u)
#define NF_SCR  (1u << 16)
#define NF_PB   0x1000u

typedef int CUresult;
typedef unsigned long long CUdptr;
typedef void (*nf_void_t)(void);

typedef CUresult (*nf_init_t)(unsigned);
typedef CUresult (*nf_dev_t)(int *, int);
typedef CUresult (*nf_ctx_t)(void **, unsigned, int);
typedef CUresult (*nf_dtor_t)(void *);
typedef CUresult (*nf_modl_t)(void **, const void *);
typedef CUresult (*nf_func_t)(void **, void *, const char *);
typedef CUresult (*nf_alloc_t)(CUdptr *, size_t);
typedef CUresult (*nf_h2d_t)(CUdptr, const void *, size_t);
typedef CUresult (*nf_d2h_t)(void *, CUdptr, size_t);
typedef CUresult (*nf_lnch_t)(void *, unsigned, unsigned, unsigned,
                              unsigned, unsigned, unsigned, unsigned,
                              void *, void **, void **);
typedef CUresult (*nf_sync_t)(void);

static nf_init_t  f_init;
static nf_dev_t   f_dev;
static nf_ctx_t   f_ctx;
static nf_dtor_t  f_ctxd;
static nf_modl_t  f_modl;
static nf_func_t  f_func;
static nf_alloc_t f_alloc;
static nf_h2d_t   f_h2d;
static nf_d2h_t   f_d2h;
static nf_lnch_t  f_lnch;
static nf_sync_t  f_sync;

static uint8_t IMG[NF_IMG];
static uint8_t SEED[NF_SCR];
static uint8_t GOT[NF_SCR];
static uint8_t PBLK[16];

static char RESP[1024];

#define NF_HUNG   7
#define NF_NOLOAD 3
#define NF_NOFN   4
#define NF_NOLNCH 5
#define NF_FAULT  6
#define NF_RAN    0
#define NF_SETUP  2

static void mark(const char *w, int code)
{
    FILE *h = fopen(RESP, "wb");

    if (h == NULL) return;
    fprintf(h, "%s %d\n", w, code);
    fclose(h);
}

/* ---- The watchdog ---- */

#ifdef _WIN32
static DWORD WINAPI bark(LPVOID p)
{
    Sleep((DWORD)(uintptr_t)p);
    TerminateProcess(GetCurrentProcess(), NF_HUNG);
    return 0;
}

static void guard(unsigned ms)
{
    DWORD  id = 0;
    HANDLE t  = CreateThread(NULL, 0, bark, (LPVOID)(uintptr_t)ms, 0, &id);

    if (t != NULL) CloseHandle(t);
}
#else
static void *bark(void *p)
{
    usleep((useconds_t)(*(unsigned *)p) * 1000u);
    _exit(NF_HUNG);
    return NULL;
}

static unsigned WMS;

static void guard(unsigned ms)
{
    pthread_t t;

    WMS = ms;
    if (pthread_create(&t, NULL, bark, &WMS) == 0) pthread_detach(t);
}
#endif

static void *drv(void)
{
#ifdef _WIN32
    return (void *)LoadLibraryA("C:\\Windows\\System32\\nvcuda.dll");
#else
    void *h = dlopen("/usr/lib/x86_64-linux-gnu/libcuda.so.1", RTLD_NOW);
    return h != NULL ? h : dlopen("libcuda.so.1", RTLD_NOW);
#endif
}

static nf_void_t sym(void *lib, const char *n)
{
    union { void *p; nf_void_t f; } u;
#ifdef _WIN32
    u.f = (nf_void_t)GetProcAddress((HMODULE)lib, n);
#else
    u.p = dlsym(lib, n);
#endif
    return u.f;
}

static int hook(void)
{
    void *lib = drv();

    if (lib == NULL) return 1;
    f_init  = (nf_init_t)  sym(lib, "cuInit");
    f_dev   = (nf_dev_t)   sym(lib, "cuDeviceGet");
    f_ctx   = (nf_ctx_t)   sym(lib, "cuCtxCreate_v2");
    f_ctxd  = (nf_dtor_t)  sym(lib, "cuCtxDestroy_v2");
    f_modl  = (nf_modl_t)  sym(lib, "cuModuleLoadData");
    f_func  = (nf_func_t)  sym(lib, "cuModuleGetFunction");
    f_alloc = (nf_alloc_t) sym(lib, "cuMemAlloc_v2");
    f_h2d   = (nf_h2d_t)   sym(lib, "cuMemcpyHtoD_v2");
    f_d2h   = (nf_d2h_t)   sym(lib, "cuMemcpyDtoH_v2");
    f_lnch  = (nf_lnch_t)  sym(lib, "cuLaunchKernel");
    f_sync  = (nf_sync_t)  sym(lib, "cuCtxSynchronize");
    return (f_init && f_dev && f_ctx && f_modl && f_func && f_alloc
            && f_h2d && f_d2h && f_lnch && f_sync) ? 0 : 1;
}

static int shot(const char *kern, const char *op)
{
    void   *mod = NULL, *fn = NULL, *ctx = NULL;
    CUdptr  scr = 0ull;
    void   *xtra[5];
    size_t  n = sizeof PBLK;
    int     dev = 0, r;

    if (f_init(0u) != 0 || f_dev(&dev, 0) != 0) return NF_SETUP;
    if (f_ctx(&ctx, 0u, dev) != 0) return NF_SETUP;

    r = f_modl(&mod, IMG);
    if (r != 0) { mark("noload", r); return NF_NOLOAD; }
    r = f_func(&fn, mod, kern);
    if (r != 0) { mark("nofn", r); return NF_NOFN; }

    if (f_alloc(&scr, NF_SCR) != 0) return NF_SETUP;
    if (f_h2d(scr, SEED, NF_SCR) != 0) return NF_SETUP;

    memcpy(PBLK, &scr, 8u);
    {   CUdptr pb = scr + NF_PB;
        memcpy(PBLK + 8, &pb, 8u); }

    xtra[0] = (void *)(uintptr_t)1u;
    xtra[1] = PBLK;
    xtra[2] = (void *)(uintptr_t)2u;
    xtra[3] = &n;
    xtra[4] = (void *)(uintptr_t)0u;

    mark("launching", 0);
    r = f_lnch(fn, 1u, 1u, 1u, 32u, 1u, 1u, 0u, NULL, NULL, xtra);
    if (r != 0) { mark("nolaunch", r); return NF_NOLNCH; }

    r = f_sync();
    if (r != 0) { mark("fault", r); return NF_FAULT; }
    if (f_d2h(GOT, scr, NF_SCR) != 0) { mark("fault", -1); return NF_FAULT; }

    {   FILE *h = fopen(op, "wb");

        if (h == NULL) return NF_SETUP;
        fwrite(GOT, 1u, NF_SCR, h);
        fclose(h); }

    if (f_ctxd != NULL) f_ctxd(ctx);
    mark("ran", 0);
    return NF_RAN;
}

int main(int argc, char **argv)
{
    unsigned long at, ms;
    unsigned long long lo, hi;
    FILE    *h;
    uint32_t ilen;

    if (argc != 8) {
        fprintf(stderr, "usage: nvfire base.cubin kernel patchoff lo hi out.bin ms\n");
        return 2;
    }
    at = strtoul(argv[3], NULL, 16);
    lo = strtoull(argv[4], NULL, 16);
    hi = strtoull(argv[5], NULL, 16);
    ms = strtoul(argv[7], NULL, 10);
    snprintf(RESP, sizeof RESP, "%s.res", argv[6]);
    mark("hung", 0);

    h = fopen(argv[1], "rb");
    if (h == NULL) { mark("nobase", 0); return NF_SETUP; }
    ilen = (uint32_t)fread(IMG, 1u, sizeof IMG, h);
    fclose(h);
    if (at + 16ul > (unsigned long)ilen) { mark("oob", 0); return NF_SETUP; }
    {   uint64_t a = (uint64_t)lo, b = (uint64_t)hi;

        memcpy(IMG + at, &a, 8u);
        memcpy(IMG + at + 8u, &b, 8u); }

    for (uint32_t i = 0; i < NF_SCR; i++) SEED[i] = (uint8_t)(i * 7u + 3u);

    if (hook() != 0) { mark("nodriver", 0); return NF_SETUP; }
    guard((unsigned)ms);
    return shot(argv[2], argv[6]);
}
