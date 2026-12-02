/*
 * ltcrt.c — a CUDA runtime API program that owns none of Latimer.
 *
 * It does what nvcc's host glue does: wrap a fatbin, register it, register a
 * stub address for a kernel, then launch through that stub. The runtime is
 * loaded by bare name, so whichever library the loader finds is the one that
 * answers.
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
#  define RT_LIB "cudart64_12.dll"
#else
#  include <dlfcn.h>
#  include <link.h>
#  define RT_LIB "libcudart.so.12"
#endif

/* ---- Ceilings ---- */

#define RT_MAX_N    1024u
#define RT_MAX_PTX  (4u * 1024u * 1024u)
#define RT_MAX_FAT  (RT_MAX_PTX + 128u)
#define RT_MAX_PATH 4096u

/* ---- Runtime entry points ---- */

typedef int cudaError_t;
typedef void (*rt_void_t)(void);
typedef struct { unsigned x, y, z; } dim3;

typedef void **(*rt_rfb_t)(void *);
typedef void (*rt_rfe_t)(void **);
typedef void (*rt_rfn_t)(void **, const char *, char *, const char *, int,
                         void *, void *, void *, void *, int *);
typedef void (*rt_ufb_t)(void **);
typedef cudaError_t (*rt_mal_t)(void **, size_t);
typedef cudaError_t (*rt_fre_t)(void *);
typedef cudaError_t (*rt_cpy_t)(void *, const void *, size_t, int, void *);
typedef cudaError_t (*rt_lnc_t)(const void *, dim3, dim3, void **, size_t,
                                void *);
typedef cudaError_t (*rt_syn_t)(void);
typedef cudaError_t (*rt_ssy_t)(void *);
typedef cudaError_t (*rt_scr_t)(void **, unsigned);
typedef cudaError_t (*rt_cnt_t)(int *);
typedef cudaError_t (*rt_prp_t)(void *, int);
typedef cudaError_t (*rt_set_t)(void *, int, size_t, void *);
typedef cudaError_t (*rt_las_t)(void);
typedef const char *(*rt_str_t)(cudaError_t);
typedef cudaError_t (*rt_gph_t)(void **, void *, unsigned long long);

static rt_rfb_t f_rfb;
static rt_rfe_t f_rfe;
static rt_rfn_t f_rfn;
static rt_ufb_t f_ufb;
static rt_mal_t f_mal;
static rt_fre_t f_fre;
static rt_cpy_t f_cpy;
static rt_lnc_t f_lnc;
static rt_syn_t f_syn;
static rt_ssy_t f_ssy;
static rt_scr_t f_scr;
static rt_cnt_t f_cnt;
static rt_prp_t f_prp;
static rt_set_t f_set;
static rt_las_t f_las;
static rt_str_t f_str;
static rt_gph_t f_gph;

/* ---- State ---- */

static unsigned char PTX[RT_MAX_PTX];
static unsigned char FAT[RT_MAX_FAT];
static unsigned char PROP[2048];
static float         A[RT_MAX_N];
static float         B[RT_MAX_N];
static float         C[RT_MAX_N];
static char          WHO[RT_MAX_PATH];

/* The address nvcc would have given the host side stub. */
static const char STUB[1];

/* ---- Loading ---- */

static void *rtl(void)
{
#ifdef _WIN32
    return (void *)LoadLibraryA(RT_LIB);
#else
    return dlopen(RT_LIB, RTLD_NOW);
#endif
}

static const char *whom(void *lib)
{
#ifdef _WIN32
    DWORD n = GetModuleFileNameA((HMODULE)lib, WHO, (DWORD)sizeof WHO - 1u);

    if (n == 0u || n >= sizeof WHO - 1u) return "unknown";
    WHO[n] = '\0';
    return WHO;
#else
    struct link_map *m = NULL;

    if (dlinfo(lib, RTLD_DI_LINKMAP, &m) != 0 || m == NULL) return "unknown";
    if (m->l_name == NULL || m->l_name[0] == '\0') return RT_LIB;
    strncpy(WHO, m->l_name, sizeof WHO - 1u);
    WHO[sizeof WHO - 1u] = '\0';
    return WHO;
#endif
}

static rt_void_t sym(void *lib, const char *n)
{
#ifdef _WIN32
    union { FARPROC p; rt_void_t f; } u;
    u.p = GetProcAddress((HMODULE)lib, n);
#else
    union { void *p; rt_void_t f; } u;
    u.p = dlsym(lib, n);
#endif
    return u.f;
}

static int hook(void *lib)
{
    f_rfb = (rt_rfb_t)sym(lib, "__cudaRegisterFatBinary");
    f_rfe = (rt_rfe_t)sym(lib, "__cudaRegisterFatBinaryEnd");
    f_rfn = (rt_rfn_t)sym(lib, "__cudaRegisterFunction");
    f_ufb = (rt_ufb_t)sym(lib, "__cudaUnregisterFatBinary");
    f_mal = (rt_mal_t)sym(lib, "cudaMalloc");
    f_fre = (rt_fre_t)sym(lib, "cudaFree");
    f_cpy = (rt_cpy_t)sym(lib, "cudaMemcpyAsync");
    f_lnc = (rt_lnc_t)sym(lib, "cudaLaunchKernel");
    f_syn = (rt_syn_t)sym(lib, "cudaDeviceSynchronize");
    f_ssy = (rt_ssy_t)sym(lib, "cudaStreamSynchronize");
    f_scr = (rt_scr_t)sym(lib, "cudaStreamCreateWithFlags");
    f_cnt = (rt_cnt_t)sym(lib, "cudaGetDeviceCount");
    f_prp = (rt_prp_t)sym(lib, "cudaGetDeviceProperties_v2");
    f_set = (rt_set_t)sym(lib, "cudaMemsetAsync");
    f_las = (rt_las_t)sym(lib, "cudaGetLastError");
    f_str = (rt_str_t)sym(lib, "cudaGetErrorString");
    f_gph = (rt_gph_t)sym(lib, "cudaGraphInstantiate");

    return f_rfb && f_rfe && f_rfn && f_ufb && f_mal && f_fre && f_cpy
        && f_lnc && f_syn && f_ssy && f_scr && f_cnt && f_prp && f_set;
}

static const char *why(cudaError_t r)
{
    const char *s = (f_str != NULL) ? f_str(r) : NULL;

    return (s != NULL) ? s : "no description";
}

static int step(const char *what, cudaError_t r)
{
    if (r == 0) return 0;
    fprintf(stderr, "ltcrt: %s failed, %d, %s\n", what, r, why(r));
    return 1;
}

/* ---- Wrapping PTX the way nvcc would ---- */

static void put16(unsigned char *p, unsigned v)
{
    p[0] = (unsigned char)(v & 0xffu);
    p[1] = (unsigned char)((v >> 8) & 0xffu);
}

static void put32(unsigned char *p, unsigned v)
{
    put16(p, v & 0xffffu);
    put16(p + 2, (v >> 16) & 0xffffu);
}

static void put64(unsigned char *p, unsigned long long v)
{
    put32(p, (unsigned)(v & 0xffffffffu));
    put32(p + 4, (unsigned)((v >> 32) & 0xffffffffu));
}

static unsigned smof(const unsigned char *p)
{
    const char *t = strstr((const char *)p, ".target sm_");

    if (t == NULL) return 50u;
    return (unsigned)strtoul(t + 11, NULL, 10);
}

static unsigned wrap(unsigned n)
{
    unsigned pad = (n + 8u) & ~7u;

    if (pad + 96u > sizeof FAT) return 0u;
    memset(FAT, 0, 96u);
    put32(FAT, 0xba55ed50u);
    put16(FAT + 4, 1u);
    put16(FAT + 6, 16u);
    put64(FAT + 8, 80u + pad);

    put16(FAT + 16, 1u);
    put16(FAT + 18, 0x0101u);
    put32(FAT + 20, 80u);
    put64(FAT + 24, pad);
    put32(FAT + 32, n);
    put16(FAT + 40, 0u);
    put16(FAT + 42, 8u);
    put32(FAT + 44, smof(PTX));
    put64(FAT + 56, 0x8041u);
    put64(FAT + 72, n);

    memcpy(FAT + 96, PTX, n);
    memset(FAT + 96 + n, 0, pad - n);
    return 96u + pad;
}

/* ---- The kernel's text ---- */

static unsigned slurp(const char *path)
{
    FILE    *f = fopen(path, "rb");
    unsigned n;

    if (f == NULL) { fprintf(stderr, "ltcrt: cannot read %s\n", path); return 0u; }
    n = (unsigned)fread(PTX, 1u, sizeof PTX - 1u, f);
    fclose(f);
    PTX[n] = '\0';
    if (n == 0u) fprintf(stderr, "ltcrt: %s is empty\n", path);
    return n;
}

/* ---- The run ---- */

static int vadd(unsigned n, void *st)
{
    void    *da = NULL, *db = NULL, *dc = NULL;
    void    *args[5];
    unsigned cnt = n, wide = n;
    size_t   w = (size_t)n * sizeof A[0];
    dim3     g, b;

    for (unsigned i = 0; i < n; i++) {
        A[i] = (float)i; B[i] = 0.25f * (float)i; C[i] = 0.0f;
    }
    if (step("cudaMalloc a", f_mal(&da, w))) return 1;
    if (step("cudaMalloc b", f_mal(&db, w))) return 1;
    if (step("cudaMalloc c", f_mal(&dc, w))) return 1;
    if (step("cudaMemsetAsync c", f_set(dc, 0, w, st))) return 1;
    if (step("cudaMemcpyAsync a", f_cpy(da, A, w, 1, st))) return 1;
    if (step("cudaMemcpyAsync b", f_cpy(db, B, w, 1, st))) return 1;

    args[0] = &da; args[1] = &db; args[2] = &dc;
    args[3] = &cnt; args[4] = &wide;
    g.x = 1u; g.y = 1u; g.z = 1u;
    b.x = n;  b.y = 1u; b.z = 1u;
    if (step("cudaLaunchKernel", f_lnc(STUB, g, b, args, 0u, st))) return 1;
    if (step("cudaStreamSynchronize", f_ssy(st))) return 1;
    if (step("cudaMemcpyAsync out", f_cpy(C, dc, w, 2, st))) return 1;
    if (step("cudaDeviceSynchronize", f_syn())) return 1;

    for (unsigned i = 0; i < n; i++) {
        float want = A[i] + B[i];

        if (C[i] == want) continue;
        fprintf(stderr, "ltcrt: lane %u is %g, wanted %g\n", i,
                (double)C[i], (double)want);
        return 1;
    }
    printf("ltcrt: %u lanes, c[0]=%g c[1]=%g c[%u]=%g, all agree\n",
           n, (double)C[0], (double)C[1], n - 1u, (double)C[n - 1u]);
    (void)f_fre(da); (void)f_fre(db); (void)f_fre(dc);
    return 0;
}

/* ---- A name with nothing behind it ---- */

static void hole(void)
{
    void       *e = NULL;
    cudaError_t r;

    if (f_gph == NULL) {
        printf("ltcrt: cudaGraphInstantiate is not exported\n");
        return;
    }
    r = f_gph(&e, NULL, 0ull);
    printf("ltcrt: cudaGraphInstantiate returned %d, %s\n", r, why(r));
}

int main(int argc, char **argv)
{
    struct { int magic; int version; const void *data; void *filename; } w;
    void      **h;
    void       *lib, *st = NULL;
    const char *knm;
    unsigned    n, fn;
    int         nd = 0;

    if (argc < 2) {
        fprintf(stderr,
                "usage: ltcrt kernel.ptx [kernel] [lanes]\n"
                "\n"
                "Wraps the PTX in a fatbin, registers it the way nvcc's host\n"
                "glue does, and adds two vectors through the CUDA runtime\n"
                "API. The runtime is loaded by bare name.\n"
                "\n"
                "  ltcrt tests/kernels/tri_vadd.ptx\n");
        return 2;
    }
    knm = (argc > 2) ? argv[2] : "vector_add";
    n   = (argc > 3) ? (unsigned)strtoul(argv[3], NULL, 10) : 64u;
    if (n == 0u || n > RT_MAX_N) n = 64u;

    lib = rtl();
    if (lib == NULL) {
        fprintf(stderr, "ltcrt: no %s on the loader's path\n", RT_LIB);
        return 3;
    }
    printf("ltcrt: runtime is %s\n", whom(lib));
    if (!hook(lib)) {
        fprintf(stderr, "ltcrt: %s is missing entry points\n", RT_LIB);
        return 3;
    }

    fn = slurp(argv[1]);
    if (fn == 0u || wrap(fn) == 0u) return 4;

    w.magic = 0x466243b1; w.version = 1; w.data = FAT; w.filename = NULL;
    h = f_rfb(&w);
    if (h == NULL) { fprintf(stderr, "ltcrt: the fatbin was refused\n"); return 5; }
    f_rfn(h, STUB, NULL, knm, -1, NULL, NULL, NULL, NULL, NULL);
    f_rfe(h);

    if (step("cudaGetDeviceCount", f_cnt(&nd))) return 5;
    if (step("cudaGetDeviceProperties", f_prp(PROP, 0))) return 5;
    printf("ltcrt: %d device, %s, cc %d.%d, warp %d\n", nd, (const char *)PROP,
           *(const int *)(const void *)(PROP + 360),
           *(const int *)(const void *)(PROP + 364),
           *(const int *)(const void *)(PROP + 308));
    if (step("cudaStreamCreateWithFlags", f_scr(&st, 0u))) return 5;

    if (vadd(n, st) != 0) {
        (void)f_las();
        return 6;
    }
    hole();
    f_ufb(h);
    return 0;
}
