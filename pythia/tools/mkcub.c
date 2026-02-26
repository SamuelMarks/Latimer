/*
 * mkcub.c — PTX in, cubin out, through the pre-installed driver.
 *
 *   mkcub [-v] [-t SM] kernel.ptx kernel.cubin
 *
 * -v prints the JIT's complaint, -t targets something other than this card.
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

#define MK_MAX_PTX  (4u * 1024u * 1024u)
#define MK_NTYPE    5

typedef int CUresult;
typedef void (*mk_void_t)(void);

typedef CUresult (*mk_init_t)(unsigned);
typedef CUresult (*mk_dev_t)(int *, int);
typedef CUresult (*mk_name_t)(char *, int, int);
typedef CUresult (*mk_ctx_t)(void **, unsigned, int);
typedef CUresult (*mk_dtor_t)(void *);
typedef CUresult (*mk_lcre_t)(unsigned, int *, void **, void **);
typedef CUresult (*mk_ladd_t)(void *, int, void *, size_t, const char *,
                              unsigned, int *, void **);
typedef CUresult (*mk_lfin_t)(void *, void **, size_t *);
typedef CUresult (*mk_estr_t)(CUresult, const char **);

static mk_init_t f_init;
static mk_dev_t  f_dev;
static mk_name_t f_name;
static mk_ctx_t  f_ctx;
static mk_dtor_t f_ctxd;
static mk_lcre_t f_lcre;
static mk_ladd_t f_ladd;
static mk_lfin_t f_lfin;
static mk_dtor_t f_ldes;
static mk_estr_t f_estr;

static char PTX[MK_MAX_PTX];
static char ELOG[8192];
static int  VERB;
static int  TGT;

static void *drv(void)
{
#ifdef _WIN32
    return (void *)LoadLibraryA("C:\\Windows\\System32\\nvcuda.dll");
#else
    void *h = dlopen("/usr/lib/x86_64-linux-gnu/libcuda.so.1", RTLD_NOW);
    return h != NULL ? h : dlopen("libcuda.so.1", RTLD_NOW);
#endif
}

static mk_void_t sym(void *lib, const char *n)
{
#ifdef _WIN32
    union { FARPROC p; mk_void_t f; } u;
    u.p = GetProcAddress((HMODULE)lib, n);
#else
    union { void *p; mk_void_t f; } u;
    u.p = dlsym(lib, n);
#endif
    return u.f;
}

static int hook(void *lib)
{
    f_init = (mk_init_t)sym(lib, "cuInit");
    f_dev  = (mk_dev_t) sym(lib, "cuDeviceGet");
    f_name = (mk_name_t)sym(lib, "cuDeviceGetName");
    f_ctx  = (mk_ctx_t) sym(lib, "cuCtxCreate_v2");
    f_ctxd = (mk_dtor_t)sym(lib, "cuCtxDestroy_v2");
    f_lcre = (mk_lcre_t)sym(lib, "cuLinkCreate_v2");
    f_ladd = (mk_ladd_t)sym(lib, "cuLinkAddData_v2");
    f_lfin = (mk_lfin_t)sym(lib, "cuLinkComplete");
    f_ldes = (mk_dtor_t)sym(lib, "cuLinkDestroy");
    f_estr = (mk_estr_t)sym(lib, "cuGetErrorString");

    return f_init != NULL && f_dev != NULL && f_name != NULL && f_ctx != NULL
        && f_ctxd != NULL && f_lcre != NULL && f_ladd != NULL
        && f_lfin != NULL && f_ldes != NULL;
}

static const char *why(CUresult r)
{
    const char *s = NULL;

    if (f_estr != NULL && f_estr(r, &s) == 0 && s != NULL) return s;
    return "no description";
}

static int fail(const char *what, CUresult r)
{
    fprintf(stderr, "mkcub: %s failed, %d, %s\n", what, r, why(r));
    return 1;
}

/* ---- Linking ---- */

static int save(const char *path, const void *img, size_t n)
{
    FILE *f = fopen(path, "wb");

    if (f == NULL) { fprintf(stderr, "mkcub: cannot write %s\n", path); return 1; }
    if (fwrite(img, 1u, n, f) != n) {
        fclose(f);
        fprintf(stderr, "mkcub: short write to %s\n", path);
        return 1;
    }
    fclose(f);
    return 0;
}

static int link1(int type, size_t len, const char *out)
{
    void    *st  = NULL;
    void    *img = NULL;
    size_t   n   = 0;
    int      opt[3];
    void    *val[3];
    unsigned no  = 0u;
    CUresult r;

    ELOG[0] = 0;
    if (VERB) {
        opt[no] = 5; val[no] = ELOG;                        no++;
        opt[no] = 6; val[no] = (void *)(size_t)sizeof ELOG; no++;
    }
    if (TGT > 0) {
        opt[no] = 9; val[no] = (void *)(size_t)TGT;         no++;
    }

    if (f_lcre(no, no != 0u ? opt : NULL, no != 0u ? val : NULL, &st) != 0)
        return -1;

    r = f_ladd(st, type, PTX, len, "kernel.ptx", 0u, NULL, NULL);
    if (r == 0) r = f_lfin(st, &img, &n);

    if (r != 0 || img == NULL || n < 4u
        || memcmp(img, "\177ELF", 4) != 0) {
        if (VERB && ELOG[0] != 0)
            fprintf(stderr, "mkcub: type %d: %s\n", type, ELOG);
        f_ldes(st);
        return -1;
    }

    printf("mkcub: input type %d gave %llu bytes of ELF\n",
           type, (unsigned long long)n);
    r = save(out, img, n) == 0 ? 0 : -1;
    f_ldes(st);
    return (int)r;
}

int main(int argc, char **argv)
{
    void    *lib, *ctx = NULL;
    FILE    *f;
    size_t   len;
    char     name[256];
    int      dev = 0;
    CUresult r;

    for (int k = 0; k < 4 && argc >= 2 && argv[1][0] == '-'; k++) {
        if (strcmp(argv[1], "-v") == 0) { VERB = 1; argv++; argc--; continue; }
        if (strcmp(argv[1], "-t") == 0 && argc >= 3
            && sscanf(argv[2], "%d", &TGT) == 1) { argv += 2; argc -= 2; continue; }
        break;
    }
    if (argc != 3) {
        fprintf(stderr, "usage: mkcub [-v] [-t SM] kernel.ptx kernel.cubin\n");
        return 2;
    }

    f = fopen(argv[1], "rb");
    if (f == NULL) { fprintf(stderr, "mkcub: cannot read %s\n", argv[1]); return 1; }
    len = fread(PTX, 1u, sizeof PTX - 1u, f);
    fclose(f);
    if (len == 0u) { fprintf(stderr, "mkcub: %s is empty\n", argv[1]); return 1; }
    PTX[len] = '\0';

    lib = drv();
    if (lib == NULL) { fprintf(stderr, "mkcub: no driver here\n"); return 1; }
    if (!hook(lib)) { fprintf(stderr, "mkcub: the driver is missing an entry point\n"); return 1; }

    r = f_init(0u);
    if (r != 0) return fail("cuInit", r);
    r = f_dev(&dev, 0);
    if (r != 0) return fail("cuDeviceGet", r);

    name[0] = '\0';
    if (f_name(name, (int)sizeof name, dev) == 0)
        printf("mkcub: %s\n", name);

    r = f_ctx(&ctx, 0u, dev);
    if (r != 0) return fail("cuCtxCreate", r);

    for (int t = 0; t < MK_NTYPE; t++) {
        if (link1(t, len + 1u, argv[2]) == 0) {
            f_ctxd(ctx);
            printf("mkcub: wrote %s\n", argv[2]);
            return 0;
        }
    }

    f_ctxd(ctx);
    fprintf(stderr, "mkcub: no input type turned that into a cubin\n");
    return 1;
}
