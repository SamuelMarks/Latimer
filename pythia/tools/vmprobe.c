/*
 * vmprobe.c — what the driver's virtual memory allocator calls things.
 *
 *   vmprobe [journal], default obj/nvx/vmm.jrnl
 *
 * The questions behind spec/nv/vmm.spec, answered by the installed driver
 * itself rather than a header.
 *
 * (c) 2026 Zane Hambly.
 */

#include <stdio.h>
#include <string.h>
#include <stddef.h>

#ifdef _WIN32
#  include <windows.h>
#else
#  include <dlfcn.h>
#endif

#define VP_CHUNK  (2u * 1024u * 1024u)
#define VP_WORDS  8
#define VP_VALS   4
#define VP_TAIL   64

typedef int CUresult;
typedef unsigned long long U64;
typedef void (*vp_void_t)(void);

typedef CUresult (*vp_init_t)(unsigned);
typedef CUresult (*vp_dev_t)(int *, int);
typedef CUresult (*vp_ctx_t)(void **, unsigned, int);
typedef CUresult (*vp_gran_t)(size_t *, const void *, unsigned);
typedef CUresult (*vp_rsv_t)(U64 *, size_t, size_t, U64, U64);
typedef CUresult (*vp_afre_t)(U64, size_t);
typedef CUresult (*vp_cre_t)(U64 *, size_t, const void *, U64);
typedef CUresult (*vp_map_t)(U64, size_t, size_t, U64, U64);
typedef CUresult (*vp_unmp_t)(U64, size_t);
typedef CUresult (*vp_rel_t)(U64);
typedef CUresult (*vp_sacc_t)(U64, size_t, const void *, size_t);
typedef CUresult (*vp_h2d_t)(U64, const void *, size_t);
typedef CUresult (*vp_d2h_t)(void *, U64, size_t);

static vp_init_t f_init;
static vp_dev_t  f_dev;
static vp_ctx_t  f_ctx;
static vp_gran_t f_gran;
static vp_rsv_t  f_rsv;
static vp_afre_t f_afre;
static vp_cre_t  f_cre;
static vp_map_t  f_map;
static vp_unmp_t f_unmp;
static vp_rel_t  f_rel;
static vp_sacc_t f_sacc;
static vp_h2d_t  f_h2d;
static vp_d2h_t  f_d2h;

static FILE *J;

static void *drv(void)
{
#ifdef _WIN32
    return (void *)LoadLibraryA("C:\\Windows\\System32\\nvcuda.dll");
#else
    void *h = dlopen("/usr/lib/x86_64-linux-gnu/libcuda.so.1", RTLD_NOW);
    return h != NULL ? h : dlopen("libcuda.so.1", RTLD_NOW);
#endif
}

static vp_void_t sym(void *lib, const char *n)
{
#ifdef _WIN32
    union { FARPROC p; vp_void_t f; } u;
    u.p = GetProcAddress((HMODULE)lib, n);
#else
    union { void *p; vp_void_t f; } u;
    u.p = dlsym(lib, n);
#endif
    return u.f;
}

static int hook(void *lib)
{
    f_init = (vp_init_t)sym(lib, "cuInit");
    f_dev  = (vp_dev_t) sym(lib, "cuDeviceGet");
    f_ctx  = (vp_ctx_t) sym(lib, "cuCtxCreate_v2");
    f_gran = (vp_gran_t)sym(lib, "cuMemGetAllocationGranularity");
    f_rsv  = (vp_rsv_t) sym(lib, "cuMemAddressReserve");
    f_afre = (vp_afre_t)sym(lib, "cuMemAddressFree");
    f_cre  = (vp_cre_t) sym(lib, "cuMemCreate");
    f_map  = (vp_map_t) sym(lib, "cuMemMap");
    f_unmp = (vp_unmp_t)sym(lib, "cuMemUnmap");
    f_rel  = (vp_rel_t) sym(lib, "cuMemRelease");
    f_sacc = (vp_sacc_t)sym(lib, "cuMemSetAccess");
    f_h2d  = (vp_h2d_t) sym(lib, "cuMemcpyHtoD_v2");
    f_d2h  = (vp_d2h_t) sym(lib, "cuMemcpyDtoH_v2");

    return f_init != NULL && f_dev != NULL && f_ctx != NULL && f_gran != NULL
        && f_rsv != NULL && f_afre != NULL && f_cre != NULL && f_map != NULL
        && f_unmp != NULL && f_rel != NULL && f_sacc != NULL
        && f_h2d != NULL && f_d2h != NULL;
}

static void put(unsigned char *b, int word, unsigned v)
{
    memcpy(b + word * 4, &v, sizeof v);
}

static void prop1(unsigned char *b, unsigned lt, unsigned id)
{
    memset(b, 0, VP_TAIL);
    put(b, 0, 1u);
    put(b, 2, lt);
    put(b, 3, id);
}

/* ---- The questions ---- */

static void askprop(void)
{
    unsigned char b[VP_TAIL];
    U64 h;

    fprintf(J, "# cuMemCreate over a zeroed buffer, two words set at a time\n");
    for (int tw = 0; tw < VP_WORDS; tw++)
        for (unsigned tv = 1; tv <= VP_VALS; tv++)
            for (int lw = 0; lw < VP_WORDS; lw++) {
                if (lw == tw) continue;
                for (unsigned lv = 1; lv <= VP_VALS; lv++) {
                    memset(b, 0, sizeof b);
                    put(b, tw, tv);
                    put(b, lw, lv);
                    h = 0;
                    if (f_cre(&h, VP_CHUNK, b, 0ull) != 0) continue;
                    fprintf(J, "accept word%d=%u word%d=%u\n", tw, tv, lw, lv);
                    f_rel(h);
                }
            }
}

static void askloc(void)
{
    unsigned char b[VP_TAIL];
    U64 h;

    fprintf(J, "# which location type reads its id as a device ordinal\n");
    for (unsigned lt = 1; lt <= VP_VALS; lt++)
        for (unsigned id = 0; id <= 2u; id++) {
            prop1(b, lt, id);
            h = 0;
            fprintf(J, "loc %u id %u rc %d\n", lt, id, f_cre(&h, VP_CHUNK, b, 0ull));
            if (h != 0) f_rel(h);
        }
}

static void asksize(void)
{
    unsigned char b[VP_TAIL];
    U64 h;
    int r;

    fprintf(J, "# which bytes past the first sixteen the driver reads\n");
    for (int off = 16; off < VP_TAIL; off++) {
        prop1(b, 1u, 0u);
        b[off] = 0xFFu;
        h = 0;
        r = f_cre(&h, VP_CHUNK, b, 0ull);
        if (r != 0) fprintf(J, "byte %d read, rc %d\n", off, r);
        else f_rel(h);
    }
}

static void askgran(void)
{
    unsigned char b[VP_TAIL];
    size_t g;
    int r;

    prop1(b, 1u, 0u);
    fprintf(J, "# granularity by option\n");
    for (unsigned o = 0; o <= 2u; o++) {
        g = 0;
        r = f_gran(&g, b, o);
        fprintf(J, "option %u rc %d value %llu\n", o, r, (unsigned long long)g);
    }
}

static void askacc(void)
{
    unsigned char b[VP_TAIL], d[VP_TAIL], in[16], out[16];
    U64 h = 0, va = 0;
    int w, rd;

    prop1(b, 1u, 0u);
    if (f_rsv(&va, VP_CHUNK, 0u, 0ull, 0ull) != 0) return;
    if (f_cre(&h, VP_CHUNK, b, 0ull) != 0) return;
    if (f_map(va, VP_CHUNK, 0u, h, 0ull) != 0) return;

    fprintf(J, "# what each access flag lets through\n");
    for (unsigned f = 0; f <= 7u; f++) {
        memset(d, 0, sizeof d);
        put(d, 0, 1u);
        put(d, 2, f);
        if (f_sacc(va, VP_CHUNK, d, 1u) != 0) {
            fprintf(J, "flag %u refused\n", f);
            continue;
        }
        memset(in, 0xA5, sizeof in);
        memset(out, 0, sizeof out);
        w  = f_h2d(va, in, sizeof in);
        rd = f_d2h(out, va, sizeof out);
        fprintf(J, "flag %u write %d read %d back %s\n", f, w, rd,
                (w == 0 && rd == 0 && out[0] == 0xA5u) ? "same" : "no");
    }

    memset(d, 0, sizeof d);
    put(d, 0, 1u);
    put(d, 2, 3u);
    f_sacc(va, VP_CHUNK, d, 1u);
    w  = f_unmp(va, VP_CHUNK);
    rd = f_rel(h);
    fprintf(J, "cycle unmap %d release %d free %d\n",
            w, rd, f_afre(va, VP_CHUNK));
}

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "obj/nvx/vmm.jrnl";
    void *lib, *ctx = NULL;
    int   dev = 0;

    lib = drv();
    if (lib == NULL) { fprintf(stderr, "vmprobe: no driver here\n"); return 1; }
    if (!hook(lib)) {
        fprintf(stderr, "vmprobe: the driver is missing an entry point\n");
        return 1;
    }

    J = fopen(path, "wb");
    if (J == NULL) { fprintf(stderr, "vmprobe: cannot write %s\n", path); return 1; }

    if (f_init(0u) != 0 || f_dev(&dev, 0) != 0 || f_ctx(&ctx, 0u, dev) != 0) {
        fprintf(stderr, "vmprobe: no device answered\n");
        fclose(J);
        return 1;
    }

    fprintf(J, "# vmprobe, the installed driver asked directly\n");
    askprop();
    askloc();
    asksize();
    askgran();
    askacc();
    fclose(J);
    printf("vmprobe: wrote %s\n", path);
    return 0;
}
