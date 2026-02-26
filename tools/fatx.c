/*
 * fatx.c — the image lt_fpick chooses out of every fatbin in a PE, written to
 * a directory. The pile make scan ranks over, as a command rather than a
 * number somebody once had. With no file named it reads LT_GGML.
 *
 *   fatx obj/ggml89
 *   fatx -s 86 -k ptx obj/ptx86 cublas64_12.dll
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_fat.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- Ceilings ---- */

#define FX_MAX_OUT  (32u * 1024u * 1024u)
#define FX_MAX_PATH 512u

static uint8_t    *OUT;
static const char *DIR;
static uint32_t    SM   = 89u;
static uint32_t    KIND = LT_FK_CUB;
static uint32_t    NWRAP, NPICK, NWROTE;

static uint32_t le32(const uint8_t *p)
{
    assert(p != NULL);
    assert(OUT != NULL);

    return (uint32_t)p[0] | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void stem(char *dst, uint32_t cap, const char *path)
{
    const char *b = path;
    uint32_t    n;

    assert(path != NULL);
    assert(cap > 1u);

    for (const char *p = path; *p != '\0'; p++)
        if (*p == '/' || *p == '\\') b = p + 1;
    n = (uint32_t)strlen(b);
    for (uint32_t i = n; i > 1u; i--)
        if (b[i - 1u] == '.') { n = i - 1u; break; }
    if (n >= cap) n = cap - 1u;
    memcpy(dst, b, n);
    dst[n] = '\0';
}

static void put1(const char *stm, uint32_t idx, const uint8_t *p, uint32_t n)
{
    char  path[FX_MAX_PATH];
    FILE *f;
    int   k;

    assert(stm != NULL);
    assert(n != 0u);

    k = snprintf(path, sizeof path, "%s/%s-%04u.%s", DIR, stm, idx,
                 (KIND == LT_FK_PTX) ? "ptx" : "cubin");
    if (k < 0 || (size_t)k >= sizeof path) {
        fprintf(stderr, "fatx: %s-%04u does not fit a path\n", stm, idx);
        return;
    }
    f = fopen(path, "wb");
    if (f == NULL) { fprintf(stderr, "fatx: cannot write %s\n", path); return; }
    if (fwrite(p, 1u, n, f) == n) NWROTE++;
    else fprintf(stderr, "fatx: short write on %s\n", path);
    fclose(f);
}

static void wrap1(const char *stm, const void *fat)
{
    lt_fent_t e;
    uint32_t  got = 0u, at = NWRAP;

    assert(fat != NULL);
    assert(OUT != NULL);

    NWRAP++;
    if (lt_fpick(fat, SM, KIND, &e) != LT_OK) return;
    NPICK++;
    if (lt_fdec(&e, OUT, FX_MAX_OUT, &got) != LT_OK || got == 0u) {
        fprintf(stderr, "fatx: wrapper %u did not decompress\n", at);
        return;
    }
    put1(stm, at, OUT, got);
}

/* ---- Walking a PE ---- */

static void sec1(const char *stm, const uint8_t *b, size_t n, const uint8_t *s)
{
    uint32_t rsz = le32(s + 16), ra = le32(s + 20), off;

    assert(b != NULL);
    assert(s != NULL);

    if ((size_t)ra + rsz > n) return;
    for (off = ra; off + 16u <= ra + rsz; ) {
        uint32_t sz = 0u;

        if (lt_fsize(b + off, &sz) != LT_OK || sz == 0u
            || (size_t)off + sz > (size_t)ra + rsz) { off += 8u; continue; }
        wrap1(stm, b + off);
        off += (sz + 7u) & ~7u;
    }
}

static void pe1(const char *stm, const uint8_t *b, size_t n)
{
    uint32_t pe, nsec, opt, st;

    assert(b != NULL);
    assert(stm != NULL);

    if (n < 0x40u) return;
    pe = le32(b + 0x3c);
    if ((size_t)pe + 24u > n || memcmp(b + pe, "PE", 3u) != 0) return;
    nsec = (uint32_t)b[pe + 6] | ((uint32_t)b[pe + 7] << 8);
    opt  = (uint32_t)b[pe + 20] | ((uint32_t)b[pe + 21] << 8);
    st   = pe + 24u + opt;
    for (uint32_t i = 0; i < nsec; i++) {
        const uint8_t *s = b + st + i * 40u;

        if ((size_t)(st + i * 40u + 40u) > n) return;
        if (memcmp(s, ".nv_fatb", 8u) == 0) sec1(stm, b, n, s);
    }
}

/* ---- One file ---- */

static void file1(const char *path)
{
    char     stm[FX_MAX_PATH];
    FILE    *f = fopen(path, "rb");
    uint8_t *b;
    long     n;

    assert(path != NULL);
    assert(DIR != NULL);

    if (f == NULL) { fprintf(stderr, "fatx: cannot read %s\n", path); return; }
    (void)fseek(f, 0, SEEK_END);
    n = ftell(f);
    (void)fseek(f, 0, SEEK_SET);
    b = (n > 0) ? (uint8_t *)malloc((size_t)n) : NULL;
    if (b == NULL || fread(b, 1u, (size_t)n, f) != (size_t)n) {
        fprintf(stderr, "fatx: cannot hold %s\n", path);
        fclose(f);
        free(b);
        return;
    }
    fclose(f);
    stem(stm, (uint32_t)sizeof stm, path);
    pe1(stm, b, (size_t)n);
    free(b);
}

/* ---- Entry ---- */

static int usage(void)
{
    fprintf(stderr, "usage: fatx [-s sm] [-k cubin|ptx] dir [file.dll ...]\n");
    return 2;
}

int main(int argc, char **argv)
{
    int k = 1;

    while (k + 1 < argc && argv[k][0] == '-') {
        if (strcmp(argv[k], "-s") == 0) SM = (uint32_t)strtoul(argv[k + 1],
                                                               NULL, 10);
        else if (strcmp(argv[k], "-k") == 0)
            KIND = (strcmp(argv[k + 1], "ptx") == 0) ? LT_FK_PTX : LT_FK_CUB;
        else return usage();
        k += 2;
    }
    if (k >= argc || SM == 0u) return usage();
    DIR = argv[k++];
    if (k >= argc && getenv("LT_GGML") == NULL) return usage();

    OUT = (uint8_t *)malloc(FX_MAX_OUT);
    if (OUT == NULL) { fprintf(stderr, "fatx: no room\n"); return 2; }
    if (k >= argc) file1(getenv("LT_GGML"));
    for (; k < argc; k++) file1(argv[k]);
    free(OUT);

    printf("fatx: %u wrappers, %u carry sm_%u, %u written to %s\n",
           NWRAP, NPICK, SM, NWROTE, DIR);
    return (NWROTE != 0u && NWROTE == NPICK) ? 0 : 1;
}
