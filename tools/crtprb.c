/*
 * crtprb.c — put questions to the installed CUDA runtime.
 *
 * The runtime that shipped with the driver answers what its error numbers
 * are called, what cudaDeviceProp holds at which offset, whether its device
 * attribute numbering is the driver's, and which cudaMemcpyKind is which.
 * The journals under obj/crt are what src/dev/api cites.
 *
 * (c) 2026 Zane Hambly.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <windows.h>

/* ---- Ceilings ---- */

#define PB_MAXE   1200
#define PB_PROP   4096u
#define PB_MAXA   140
#define PB_COPY   256u
#define PB_FATN   64

typedef void (*pb_void_t)(void);
typedef const char *(*pb_nm_t)(int);
typedef int (*pb_pr_t)(void *, int);
typedef int (*pb_at_t)(int *, int, int);
typedef int (*pb_cn_t)(int *);
typedef int (*pb_mi_t)(size_t *, size_t *);
typedef int (*pb_ml_t)(void **, size_t);
typedef int (*pb_cp_t)(void *, const void *, size_t, int);
typedef int (*pb_sc_t)(void *, unsigned);
typedef int (*pb_si_t)(void *, int *);
typedef int (*pb_sd_t)(void *);
typedef int (*pb_ini_t)(unsigned);
typedef int (*pb_dg_t)(int *, int);

typedef struct { const char *nm; unsigned off; unsigned w; int attr; } pb_f_t;

static const pb_f_t FLD[] = {
    { "totalGlobalMem",       288u, 8u,  0 },
    { "sharedMemPerBlock",    296u, 8u,  8 },
    { "regsPerBlock",         304u, 4u, 12 },
    { "warpSize",             308u, 4u, 10 },
    { "memPitch",             312u, 8u, 11 },
    { "maxThreadsPerBlock",   320u, 4u,  1 },
    { "maxThreadsDim0",       324u, 4u,  2 },
    { "maxThreadsDim1",       328u, 4u,  3 },
    { "maxThreadsDim2",       332u, 4u,  4 },
    { "maxGridSize0",         336u, 4u,  5 },
    { "maxGridSize1",         340u, 4u,  6 },
    { "maxGridSize2",         344u, 4u,  7 },
    { "clockRate",            348u, 4u, 13 },
    { "totalConstMem",        352u, 8u,  9 },
    { "major",                360u, 4u, 75 },
    { "minor",                364u, 4u, 76 },
    { "textureAlignment",     368u, 8u, 14 },
    { "multiProcessorCount",  388u, 4u, 16 },
    { "memoryClockRate",      608u, 4u, 36 },
    { "memoryBusWidth",       612u, 4u, 37 },
    { "l2CacheSize",          616u, 4u, 38 },
    { "maxThreadsPerMP",      624u, 4u, 39 },
    { "sharedMemPerMP",       640u, 4u, 81 },
    { "sharedMemPerBlockOpt", 696u, 4u, 97 },
    { "reservedSharedMem",    712u, 4u,106 },
};

#define FLD_N ((int)(sizeof FLD / sizeof FLD[0]))

static unsigned char P0[PB_PROP];
static unsigned char P1[PB_PROP];
static unsigned char HB[PB_COPY];

/* Where the installed runtime lives is this machine's business, not the
   tree's, so it is asked for rather than assumed. */
static const char *DLL;
static const char *GGML;

static pb_void_t pick(HMODULE h, const char *n)
{
    union { FARPROC p; pb_void_t f; } u;

    u.p = GetProcAddress(h, n);
    return u.f;
}

/* ---- What the error numbers are called ---- */

static int errs(HMODULE h, FILE *f)
{
    pb_nm_t nm = (pb_nm_t)pick(h, "cudaGetErrorName");
    pb_nm_t st = (pb_nm_t)pick(h, "cudaGetErrorString");
    int     n  = 0;

    if (nm == NULL || st == NULL) return 0;
    fprintf(f, "# cudaGetErrorName and cudaGetErrorString over 0..%d\n",
            PB_MAXE);
    for (int i = 0; i <= PB_MAXE; i++) {
        const char *a = nm(i), *b = st(i);

        if (a == NULL) continue;
        if (strcmp(a, "cudaErrorUnknown") == 0 && i != 999) continue;
        fprintf(f, "err %d %s | %s\n", i, a, b ? b : "");
        n++;
    }
    return n;
}

/* ---- Where the fields of cudaDeviceProp sit ---- */

static void pfld(HMODULE h, FILE *f, pb_at_t at)
{
    pb_mi_t mi = (pb_mi_t)pick(h, "cudaMemGetInfo");
    size_t  fr = 0u, tot = 0u;

    if (mi != NULL) (void)mi(&fr, &tot);
    for (int i = 0; i < FLD_N; i++) {
        uint64_t got = 0u;
        int64_t  wnt;
        int      v = 0;

        memcpy(&got, P0 + FLD[i].off, FLD[i].w);
        if (FLD[i].attr == 0) wnt = (int64_t)tot;
        else if (at(&v, FLD[i].attr, 0) == 0) wnt = v;
        else continue;
        fprintf(f, "field %-22s off %3u width %u attr %3d is %lld want %lld %s\n",
                FLD[i].nm, FLD[i].off, FLD[i].w, FLD[i].attr,
                (long long)got, (long long)wnt,
                ((int64_t)got == wnt) ? "agree" : "DISAGREE");
    }
}

static int props(HMODULE h, FILE *f)
{
    pb_pr_t pr = (pb_pr_t)pick(h, "cudaGetDeviceProperties_v2");
    pb_at_t at = (pb_at_t)pick(h, "cudaDeviceGetAttribute");
    pb_cn_t cn = (pb_cn_t)pick(h, "cudaGetDeviceCount");
    int     nd = 0, hits = 0;
    unsigned end = 0u;

    if (pr == NULL || at == NULL || cn == NULL) return 0;
    if (cn(&nd) != 0 || nd < 1) { fprintf(f, "# no device\n"); return 0; }

    memset(P0, 0xAA, sizeof P0);
    memset(P1, 0x55, sizeof P1);
    if (pr(P0, 0) != 0 || pr(P1, 0) != 0) return 0;

    for (unsigned i = 0; i < PB_PROP; i++)
        if (P0[i] == P1[i]) end = i + 1u;
    fprintf(f, "propsize %u\n", end);
    fprintf(f, "name %s\n", (const char *)P0);

    for (int a = 1; a < PB_MAXA; a++) {
        int v = 0, seen = -1, many = 0;

        if (at(&v, a, 0) != 0) continue;
        for (unsigned o = 0; o + 4u <= PB_PROP; o += 4u) {
            int w;

            memcpy(&w, P0 + o, sizeof w);
            if (w != v) continue;
            if (seen < 0) seen = (int)o; else many++;
        }
        fprintf(f, "attr %d value %d offsets %d first %d\n",
                a, v, many + (seen >= 0), seen);
        hits++;
    }
    pfld(h, f, at);
    return hits;
}

/* ---- The runtime enum against the driver enum ---- */

static int enums(HMODULE h, FILE *f)
{
    HMODULE  d = LoadLibraryA("C:/Windows/System32/nvcuda.dll");
    pb_at_t  ra = (pb_at_t)pick(h, "cudaDeviceGetAttribute");
    pb_ini_t in;
    pb_dg_t  dg;
    pb_at_t  da;
    int      dev = 0, same = 0, diff = 0;

    if (d == NULL || ra == NULL) return 0;
    in = (pb_ini_t)pick(d, "cuInit");
    dg = (pb_dg_t)pick(d, "cuDeviceGet");
    da = (pb_at_t)pick(d, "cuDeviceGetAttribute");
    if (in == NULL || dg == NULL || da == NULL) return 0;
    if (in(0u) != 0 || dg(&dev, 0) != 0) return 0;

    for (int a = 1; a < PB_MAXA; a++) {
        int r = 0, v = 0;

        if (ra(&r, a, 0) != 0 || da(&v, a, dev) != 0) continue;
        if (r == v) same++;
        else { diff++; fprintf(f, "enum %d runtime %d driver %d DISAGREE\n",
                               a, r, v); }
    }
    fprintf(f, "enums %d agree %d disagree\n", same, diff);
    return same;
}

/* ---- Which cudaMemcpyKind is which ---- */

static void kinds(HMODULE h, FILE *f)
{
    pb_ml_t ml = (pb_ml_t)pick(h, "cudaMalloc");
    pb_cp_t cp = (pb_cp_t)pick(h, "cudaMemcpy");
    pb_sc_t sc = (pb_sc_t)pick(h, "cudaStreamCreateWithFlags");
    pb_si_t si = (pb_si_t)pick(h, "cudaStreamIsCapturing");
    pb_sd_t sd = (pb_sd_t)pick(h, "cudaStreamDestroy");
    void   *dv = NULL, *st = NULL;
    int     cap = -1;

    if (ml == NULL || cp == NULL || ml(&dv, PB_COPY) != 0) return;
    for (int k = 0; k < 6; k++)
        fprintf(f, "kind %d h2h %d h2d %d d2h %d\n", k,
                cp(HB, HB, PB_COPY, k), cp(dv, HB, PB_COPY, k),
                cp(HB, dv, PB_COPY, k));
    if (sc == NULL || si == NULL || sc(&st, 0u) != 0) return;
    (void)si(st, &cap);
    fprintf(f, "capture idle %d\n", cap);
    if (sd != NULL) (void)sd(st);
}

/* ---- The container the kernels arrive in ---- */

static int fatb(FILE *f)
{
    FILE          *g = (GGML != NULL) ? fopen(GGML, "rb") : NULL;
    unsigned char *b;
    long           n = 0, at = -1;
    int            k = 0;

    if (g == NULL) return 0;
    b = (unsigned char *)malloc(0x1000000u);
    if (b == NULL) { fclose(g); return 0; }
    n = (long)fread(b, 1u, 0x1000000u, g);
    fclose(g);
    for (long i = 0; i + 4 <= n; i++)
        if (b[i] == 0x50u && b[i+1] == 0xedu && b[i+2] == 0x55u
            && b[i+3] == 0xbau) { at = i; break; }
    if (at < 0) { free(b); return 0; }

    fprintf(f, "# %s\n", GGML);
    fprintf(f, "magic %02x%02x%02x%02x hdrsize %u fatsize %u\n",
            b[at+3], b[at+2], b[at+1], b[at],
            (unsigned)(b[at+6] | (b[at+7] << 8)),
            (unsigned)(b[at+8] | (b[at+9] << 8) | (b[at+10] << 16)));
    for (long p = at + 16; k < PB_FATN && p + 64 <= n; k++) {
        unsigned kind = (unsigned)(b[p] | (b[p+1] << 8));
        unsigned eh   = (unsigned)(b[p+4] | (b[p+5] << 8) | (b[p+6] << 16));
        unsigned pad  = (unsigned)(b[p+8] | (b[p+9] << 8) | (b[p+10] << 16));
        unsigned csz  = (unsigned)(b[p+16] | (b[p+17] << 8) | (b[p+18] << 16));
        unsigned dsz  = (unsigned)(b[p+56] | (b[p+57] << 8) | (b[p+58] << 16));
        unsigned mn   = (unsigned)(b[p+24] | (b[p+25] << 8));
        unsigned mj   = (unsigned)(b[p+26] | (b[p+27] << 8));
        unsigned ar   = (unsigned)(b[p+28] | (b[p+29] << 8));
        const unsigned char *q = b + p + eh;

        if (eh < 64u || p + (long)eh + (long)pad > n) break;
        fprintf(f, "entry %d kind %u ehdr %u padded %u csize %u dsize %u "
                   "ver %u.%u sm_%u first %02x%02x%02x%02x %s\n",
                k, kind, eh, pad, csz, dsz, mj, mn, ar,
                q[3], q[2], q[1], q[0],
                (q[0] == 0x28u && q[1] == 0xb5u && q[2] == 0x2fu
                 && q[3] == 0xfdu) ? "zstd" : "plain");
        p += (long)eh + (long)pad;
    }
    free(b);
    return k;
}

int main(int argc, char **argv)
{
    HMODULE h;
    FILE   *fe, *fp, *ff;
    int     ne, np, nf;

    DLL  = (argc > 1) ? argv[1] : getenv("LT_CUDART");
    GGML = getenv("LT_GGML");
    if (DLL == NULL) {
        fprintf(stderr, "crtprb: set LT_CUDART to the installed cudart64_12.dll,"
                        " or name it on the command line\n");
        return 2;
    }
    h = LoadLibraryA(DLL);
    if (h == NULL) { fprintf(stderr, "crtprb: cannot load %s\n", DLL); return 2; }

    (void)CreateDirectoryA("obj", NULL);
    (void)CreateDirectoryA("obj/crt", NULL);
    fe = fopen("obj/crt/err.jrnl", "w");
    fp = fopen("obj/crt/prop.jrnl", "w");
    ff = fopen("obj/crt/fatbin.jrnl", "w");
    if (fe == NULL || fp == NULL || ff == NULL) {
        fprintf(stderr, "crtprb: cannot write obj/crt, mkdir it first\n");
        return 3;
    }
    fprintf(fe, "# %s\n", DLL);
    fprintf(fp, "# %s\n", DLL);
    ne = errs(h, fe);
    np = props(h, fp);
    (void)enums(h, fp);
    kinds(h, fp);
    nf = fatb(ff);
    fclose(fe); fclose(fp); fclose(ff);
    printf("crtprb: %d error numbers, %d attributes, %d fatbin entries\n",
           ne, np, nf);
    return 0;
}
