/*
 * sprobe.c — assemble a hand written SASS file into our own cubin and run it
 * once, in a process that expects to be killed.
 *
 *   sprobe [-g x] [-y y] [-z z] [-t threads] [-r regs] [-m ms] [-w words]
 *          [-s smem] probe.sass out.bin
 *
 * Lines are whatever src/as/sass takes, plus `bits HI:LO=V`, which sets raw
 * bits after encoding. That's for opcodes and bits the tables don't know.
 *
 * (c) 2026 Zane Hambly.
 */

#define _GNU_SOURCE
#include "lt_sas.h"
#include "lt_nv.h"
#include "lt_why.h"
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

#define SP_SCR   (1u << 20)
#define SP_PB    0x80000u
#define SP_CODE  8192u

typedef int CUresult;
typedef unsigned long long CUdptr;
typedef void (*sp_void_t)(void);

typedef CUresult (*sp_init_t)(unsigned);
typedef CUresult (*sp_dev_t)(int *, int);
typedef CUresult (*sp_ctx_t)(void **, unsigned, int);
typedef CUresult (*sp_dtor_t)(void *);
typedef CUresult (*sp_modl_t)(void **, const void *);
typedef CUresult (*sp_func_t)(void **, void *, const char *);
typedef CUresult (*sp_alloc_t)(CUdptr *, size_t);
typedef CUresult (*sp_h2d_t)(CUdptr, const void *, size_t);
typedef CUresult (*sp_d2h_t)(void *, CUdptr, size_t);
typedef CUresult (*sp_lnch_t)(void *, unsigned, unsigned, unsigned,
                              unsigned, unsigned, unsigned, unsigned,
                              void *, void **, void **);
typedef CUresult (*sp_sync_t)(void);

static sp_init_t  f_init;
static sp_dev_t   f_dev;
static sp_ctx_t   f_ctx;
static sp_dtor_t  f_ctxd;
static sp_modl_t  f_modl;
static sp_func_t  f_func;
static sp_alloc_t f_alloc;
static sp_h2d_t   f_h2d;
static sp_d2h_t   f_d2h;
static sp_lnch_t  f_lnch;
static sp_sync_t  f_sync;

static uint8_t CODE[SP_CODE];
static uint8_t IMG[LT_MAX_NVIMG];
static uint8_t SEED[SP_SCR];
static uint8_t GOT[SP_SCR];
static uint8_t PBLK[16];
static char    RESP[1024];

static uint32_t NBLK = 1u, NBY = 1u, NBZ = 1u;
static uint32_t NTHR = 32u, NREG = 64u, WMS = 20000u, NW = 16u, NSMEM;

#define SP_RAN    0
#define SP_SETUP  2
#define SP_NOLOAD 3
#define SP_NOFN   4
#define SP_NOLNCH 5
#define SP_FAULT  6
#define SP_HUNG   7

static void mark(const char *w, int code)
{
    FILE *h = fopen(RESP, "wb");

    if (h == NULL) return;
    fprintf(h, "%s %d\n", w, code);
    fclose(h);
    printf("sprobe: %s %d\n", w, code);
    fflush(stdout);
}

/* ---- The watchdog ---- */

#ifdef _WIN32
static DWORD WINAPI bark(LPVOID p)
{
    Sleep((DWORD)(uintptr_t)p);
    TerminateProcess(GetCurrentProcess(), SP_HUNG);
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
    _exit(SP_HUNG);
    return NULL;
}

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

static sp_void_t sym(void *lib, const char *n)
{
    union { void *p; sp_void_t f; } u;
#ifdef _WIN32
    u.f = (sp_void_t)GetProcAddress((HMODULE)lib, n);
#else
    u.p = dlsym(lib, n);
#endif
    return u.f;
}

static int hook(void)
{
    void *lib = drv();

    if (lib == NULL) return 1;
    f_init  = (sp_init_t)  sym(lib, "cuInit");
    f_dev   = (sp_dev_t)   sym(lib, "cuDeviceGet");
    f_ctx   = (sp_ctx_t)   sym(lib, "cuCtxCreate_v2");
    f_ctxd  = (sp_dtor_t)  sym(lib, "cuCtxDestroy_v2");
    f_modl  = (sp_modl_t)  sym(lib, "cuModuleLoadData");
    f_func  = (sp_func_t)  sym(lib, "cuModuleGetFunction");
    f_alloc = (sp_alloc_t) sym(lib, "cuMemAlloc_v2");
    f_h2d   = (sp_h2d_t)   sym(lib, "cuMemcpyHtoD_v2");
    f_d2h   = (sp_d2h_t)   sym(lib, "cuMemcpyDtoH_v2");
    f_lnch  = (sp_lnch_t)  sym(lib, "cuLaunchKernel");
    f_sync  = (sp_sync_t)  sym(lib, "cuCtxSynchronize");
    return (f_init && f_dev && f_ctx && f_modl && f_func && f_alloc
            && f_h2d && f_d2h && f_lnch && f_sync) ? 0 : 1;
}

/* ---- The bits escape ---- */

static void wput(uint64_t *lo, uint64_t *hi, uint32_t h, uint32_t l,
                 uint64_t v)
{
    for (uint32_t b = l; b <= h && b < 128u; b++) {
        uint64_t  x = (v >> (b - l)) & 1ull;
        uint64_t *w = (b < 64u) ? lo : hi;
        uint32_t  s = b & 63u;

        *w = (*w & ~(1ull << s)) | (x << s);
    }
}

static int rng(const char *s, uint32_t *h, uint32_t *l, uint64_t *v)
{
    unsigned long long a = 0ull, b = 0ull, x = 0ull;

    if (sscanf(s, "%llu:%llu=%llx", &a, &b, &x) == 3) {
        *h = (uint32_t)a; *l = (uint32_t)b; *v = x;
    } else if (sscanf(s, "%llu=%llx", &a, &x) == 2) {
        *h = (uint32_t)a; *l = (uint32_t)a; *v = x;
    } else {
        return 0;
    }
    return (*h < 128u && *l <= *h);
}

static uint32_t NBIT;
static struct { uint32_t h, l; uint64_t v; } BIT[8];

static void strip(char *ln)
{
    char    *p = strstr(ln, "bits ");
    uint32_t h, l;
    uint64_t v;

    while (p != NULL) {
        char *a = p + 5, *e = a;
        char  c;

        while (*e != '\0' && *e != ' ' && *e != '\t' && *e != '\n') e++;
        c = *e;
        *e = '\0';
        if (rng(a, &h, &l, &v) && NBIT < 8u) {
            BIT[NBIT].h = h; BIT[NBIT].l = l; BIT[NBIT].v = v;
            NBIT++;
        }
        *e = c;
        memset(p, ' ', (size_t)(e - p));
        p = strstr(ln, "bits ");
    }
}

static int line(const char *path, uint32_t at, char *ln, uint32_t *n)
{
    uint64_t lo = 0u, hi = 0u;

    NBIT = 0u;
    strip(ln);
    lt_wclr();
    if (lt_sabl(ln)) return 0;
    if (lt_sasm(&lo, &hi, ln, (lt_stgt_t)(LT_S_COUNT - 1)) != LT_OK) {
        fprintf(stderr, "sprobe: %s+%u: %s", path, at, ln);
        lt_wdump(stderr);
        return 1;
    }
    for (uint32_t j = 0; j < NBIT; j++)
        wput(&lo, &hi, BIT[j].h, BIT[j].l, BIT[j].v);
    if (*n + 16u > SP_CODE) {
        fprintf(stderr, "sprobe: %s is longer than the code buffer\n", path);
        return 1;
    }
    printf("  %04x  %016llx %016llx\n", *n, (unsigned long long)lo,
           (unsigned long long)hi);
    memcpy(CODE + *n, &lo, 8u);
    memcpy(CODE + *n + 8u, &hi, 8u);
    *n += 16u;
    return 0;
}

static int build(const char *path, uint32_t *clen)
{
    FILE    *f = fopen(path, "r");
    char     ln[LT_MAX_SLINE];
    uint32_t n = 0u, at = 0u;

    if (f == NULL) { fprintf(stderr, "sprobe: cannot read %s\n", path); return 1; }
    printf("sprobe: %s\n", path);
    while (fgets(ln, (int)sizeof ln, f) != NULL) {
        at++;
        if (line(path, at, ln, &n) != 0) { fclose(f); return 1; }
    }
    fclose(f);
    if (n == 0u) { fprintf(stderr, "sprobe: %s holds no instruction\n", path); return 1; }
    *clen = n;
    return 0;
}

static int pack(uint32_t clen, uint32_t *len)
{
    lt_nvk_t k;

    memset(&k, 0, sizeof k);
    k.name = "probe";
    k.nreg = NREG;
    k.psz[k.np++] = 8u;
    k.psz[k.np++] = 8u;
    lt_wclr();
    if (lt_nvcub(IMG, (uint32_t)sizeof IMG, len, &k, CODE, clen) != LT_OK) {
        fprintf(stderr, "sprobe: the container would not go together\n");
        lt_wdump(stderr);
        return 1;
    }
    return 0;
}

static int shot(const char *op)
{
    void   *mod = NULL, *fn = NULL, *ctx = NULL;
    CUdptr  scr = 0ull;
    void   *xtra[5];
    size_t  n = sizeof PBLK;
    int     dev = 0, r;

    if (f_init(0u) != 0 || f_dev(&dev, 0) != 0) return SP_SETUP;
    if (f_ctx(&ctx, 0u, dev) != 0) return SP_SETUP;

    r = f_modl(&mod, IMG);
    if (r != 0) { mark("noload", r); return SP_NOLOAD; }
    r = f_func(&fn, mod, "probe");
    if (r != 0) { mark("nofn", r); return SP_NOFN; }

    if (f_alloc(&scr, SP_SCR) != 0) return SP_SETUP;
    if (f_h2d(scr, SEED, SP_SCR) != 0) return SP_SETUP;

    memcpy(PBLK, &scr, 8u);
    {   CUdptr pb = scr + SP_PB;
        memcpy(PBLK + 8, &pb, 8u); }

    xtra[0] = (void *)(uintptr_t)1u;
    xtra[1] = PBLK;
    xtra[2] = (void *)(uintptr_t)2u;
    xtra[3] = &n;
    xtra[4] = (void *)(uintptr_t)0u;

    mark("launching", 0);
    r = f_lnch(fn, NBLK, NBY, NBZ, NTHR, 1u, 1u, NSMEM, NULL, NULL, xtra);
    if (r != 0) { mark("nolaunch", r); return SP_NOLNCH; }

    r = f_sync();
    if (r != 0) { mark("fault", r); return SP_FAULT; }
    if (f_d2h(GOT, scr, SP_SCR) != 0) { mark("fault", -1); return SP_FAULT; }

    {   FILE *h = fopen(op, "wb");

        if (h == NULL) return SP_SETUP;
        fwrite(GOT, 1u, SP_SCR, h);
        fclose(h); }

    if (f_ctxd != NULL) f_ctxd(ctx);
    mark("ran", 0);
    return SP_RAN;
}

static void show(void)
{
    for (uint32_t i = 0; i < NW; i++) {
        uint32_t v;

        memcpy(&v, GOT + i * 4u, 4u);
        printf("  [%02x] %08x%s", i * 4u, v, (i % 4u) == 3u ? "\n" : "");
    }
    if ((NW % 4u) != 0u) printf("\n");
}

static int opts(int argc, char **argv)
{
    int k = 1;

    while (k + 1 < argc && argv[k][0] == '-' && argv[k][1] != '\0') {
        unsigned long v = strtoul(argv[k + 1], NULL, 0);

        switch (argv[k][1]) {
        case 'g': NBLK = (uint32_t)v; break;
        case 'y': NBY  = (uint32_t)v; break;
        case 'z': NBZ  = (uint32_t)v; break;
        case 't': NTHR = (uint32_t)v; break;
        case 'r': NREG = (uint32_t)v; break;
        case 'm': WMS  = (uint32_t)v; break;
        case 'w': NW   = (uint32_t)v; break;
        case 's': NSMEM = (uint32_t)v; break;
        default:  return -1;
        }
        k += 2;
    }
    return k;
}

int main(int argc, char **argv)
{
    uint32_t clen = 0u, len = 0u;
    int      k = opts(argc, argv), rc;

    if (k < 0 || k + 2 != argc) {
        fprintf(stderr, "usage: sprobe [-g n] [-t n] [-r n] [-m ms] [-w n] "
                        "probe.sass out.bin\n");
        return 2;
    }
    if (NW > SP_SCR / 4u) NW = SP_SCR / 4u;
    snprintf(RESP, sizeof RESP, "%s.res", argv[k + 1]);
    mark("hung", 0);

    if (build(argv[k], &clen) != 0) return SP_SETUP;
    if (pack(clen, &len) != 0) return SP_SETUP;
    printf("sprobe: %u bytes of code, %u byte cubin, %ux%ux%u by %u, %u regs\n",
           clen, len, NBLK, NBY, NBZ, NTHR, NREG);

    for (uint32_t i = 0; i < SP_SCR; i++) SEED[i] = (uint8_t)(i * 7u + 3u);

    if (hook() != 0) { mark("nodriver", 0); return SP_SETUP; }
    guard(WMS);
    rc = shot(argv[k + 1]);
    if (rc == SP_RAN) show();
    return rc;
}
