/*
 * gas.c — the AMDGCN assembler against itself and against llvm-mc.
 *
 *   gas -r out.tsv kernel.hsaco ...   decode, print, assemble back, compare
 *   gas -a out.tsv target file.amd    assemble a source file
 *
 * The tsv is one row per distinct encoding this run produced, the target,
 * the mnemonic our table names and the bytes we wrote, which gas.sh hands
 * to llvm-mc so a second opinion decides.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_gas.h"
#include "lt_why.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define GA_MAX_IMG  (16u * 1024u * 1024u)
#define GA_MAX_ROW  60000u
#define GA_MAX_BKT  256u
#define GA_MAX_PATH 512u

static uint8_t   IMG[GA_MAX_IMG];
static lt_img_t  M;
static lt_gkd_t  KD;
static lt_inst_t I;
static char      TXT[LT_MAX_GLINE];

static uint32_t NINS, NOK, NBAD, NLOST, NNODEC;

typedef struct {
    uint8_t     tgt;
    uint8_t     n;
    uint32_t    w[LT_MAX_GWORD];
    const char *mnem;
} row_t;

static row_t    ROW[GA_MAX_ROW];
static uint32_t NROW;

static struct { const char *mn; uint32_t n; } BKT[GA_MAX_BKT];
static uint32_t NBKT;

/* ---- Tallies ---- */

static void bucket(const char *mn)
{
    uint32_t k;

    assert(mn != NULL);
    assert(NBKT <= GA_MAX_BKT);

    for (k = 0; k < NBKT && k < GA_MAX_BKT; k++)
        if (BKT[k].mn == mn) break;
    if (k >= GA_MAX_BKT) return;
    if (k == NBKT) { BKT[NBKT].mn = mn; NBKT++; }
    BKT[k].n++;
}

static void keep(const uint32_t *w, uint32_t n, const char *mn, lt_gtgt_t t)
{
    assert(w != NULL && mn != NULL);
    assert(n > 0u && n <= LT_MAX_GWORD);

    for (uint32_t k = 0; k < NROW; k++) {
        if (ROW[k].tgt != (uint8_t)t || ROW[k].n != (uint8_t)n) continue;
        if (memcmp(ROW[k].w, w, n * 4u) == 0) return;
    }
    if (NROW >= GA_MAX_ROW) return;
    ROW[NROW].tgt  = (uint8_t)t;
    ROW[NROW].n    = (uint8_t)n;
    ROW[NROW].mnem = mn;
    memcpy(ROW[NROW].w, w, n * 4u);
    NROW++;
}

static const char *why1(void)
{
    const lt_wrec_t *r = lt_wn() > 0u ? lt_wat(0) : NULL;

    return r == NULL ? "none" : lt_wname(r->code);
}

/* ---- Round trip ---- */

static int trip(const uint32_t *w, uint32_t n, lt_gtgt_t t, const char *path,
                uint32_t at)
{
    uint32_t g[LT_MAX_GWORD];
    uint32_t gn = 0u;

    assert(w != NULL && path != NULL);
    assert(n > 0u && t < LT_G_COUNT);

    NINS++;
    lt_wclr();
    if (lt_gdec(&I, w, n, t) != LT_OK) { NNODEC++; return 0; }
    if (lt_gapr(TXT, (uint32_t)sizeof TXT, &I, t) != LT_OK
        || lt_gasm(g, &gn, TXT, t) != LT_OK) {
        printf("%s+%u: %s (%s)\n", path, at, why1(), TXT);
        NBAD++;
        return 0;
    }
    if (gn == I.len && memcmp(g, w, gn * 4u) == 0) {
        NOK++;
        keep(g, gn, I.mnem, t);
        return 1;
    }
    {
        uint32_t c[LT_MAX_GWORD];
        uint32_t cn = 0u;

        (void)lt_gacv(c, &cn, &I, t);
        printf("%s+%u: %s differs in", path, at, I.mnem);
        for (uint32_t k = 0; k < gn * 32u && k < cn * 32u; k++) {
            uint32_t d = (w[k / 32u] ^ g[k / 32u]) >> (k % 32u);

            if ((d & 1u) == 0u) continue;
            printf(" %u%s", k,
                   ((c[k / 32u] >> (k % 32u)) & 1u) ? "" : "*");
        }
        printf(" (%s)\n", TXT);
    }
    bucket(I.mnem);
    NLOST++;
    return 0;
}

/* ---- One image ---- */

static uint32_t rdbin(const char *path, void *dst, uint32_t max)
{
    FILE  *f = fopen(path, "rb");
    size_t n;

    assert(path != NULL && dst != NULL);
    assert(max > 0u);

    if (f == NULL) return 0u;
    n = fread(dst, 1u, max, f);
    (void)fclose(f);
    return (uint32_t)n;
}

static uint32_t flen(uint32_t w0, lt_gtgt_t t)
{
    assert(t < LT_G_COUNT);
    assert(lt_gcn_fmtn > 0u);

    for (uint32_t i = 0; i < lt_gcn_fmtn; i++) {
        const lt_gfmt_t *f = &lt_gcn_fmt[i];

        if (f->tgt != (uint8_t)t) continue;
        if ((w0 & f->mask) == f->sig) return f->ndw != 0u ? f->ndw : 1u;
    }
    return 1u;
}

static void walk(const uint8_t *c, uint32_t size, lt_gtgt_t t,
                 const char *path)
{
    uint32_t at = 0u;

    assert(c != NULL && path != NULL);
    assert(t < LT_G_COUNT);

    for (uint32_t k = 0; k < size / 4u && at < size; k++) {
        uint32_t w[LT_MAX_GWORD];
        uint32_t avail = (size - at) / 4u;
        uint32_t take  = avail < LT_MAX_GWORD ? avail : LT_MAX_GWORD;

        memset(w, 0, sizeof w);
        memcpy(w, c + at, take * 4u);
        (void)trip(w, take, t, path, at);
        at += (lt_gdec(&I, w, take, t) == LT_OK ? I.len : flen(w[0], t)) * 4u;
    }
}

static int iskd(const char *s)
{
    size_t n = strlen(s);

    assert(s != NULL);
    assert(LT_MAX_NAME > 3u);

    return n > 3u && strcmp(s + n - 3u, ".kd") == 0;
}

static int image(const char *path)
{
    uint32_t  n = rdbin(path, IMG, sizeof IMG);
    lt_gtgt_t t;

    assert(path != NULL);
    assert(sizeof IMG == GA_MAX_IMG);

    if (n == 0u) { fprintf(stderr, "gas: cannot read %s\n", path); return 1; }
    lt_wclr();
    if (lt_load(&M, IMG, n) != LT_OK) {
        fprintf(stderr, "gas: %s is not an image\n", path);
        return 1;
    }
    t = lt_gtgt(M.eflags);
    if (t == LT_G_UNK) {
        fprintf(stderr, "gas: %s names no target\n", path);
        return 1;
    }
    for (uint32_t k = 0; k < M.nsym && k < LT_MAX_SYM; k++) {
        const char *s = lt_ynam(&M, &M.syms[k]);
        char        nm[LT_MAX_NAME];
        size_t      w;

        if (!iskd(s)) continue;
        w = strlen(s) - 3u;
        if (w >= sizeof nm) continue;
        memcpy(nm, s, w);
        nm[w] = '\0';
        lt_wclr();
        if (lt_gkd(&KD, &M, nm) != LT_OK) continue;
        walk(M.data + KD.code, KD.size, t, path);
    }
    return 0;
}

/* ---- One source file ---- */

static lt_gtgt_t dirtgt(const char *ln, lt_gtgt_t t, const char *path,
                        uint32_t at)
{
    char      nm[LT_MAX_GNAME];
    lt_gtgt_t g;

    assert(ln != NULL && path != NULL);
    assert(t < LT_G_COUNT);

    if (sscanf(ln, ".target %15s", nm) != 1) {
        fprintf(stderr, "gas: %s+%u: no directive there\n", path, at);
        return t;
    }
    g = lt_ganm(nm);
    if (g == LT_G_UNK) {
        fprintf(stderr, "gas: %s+%u: %s is no target\n", path, at, nm);
        return t;
    }
    return g;
}

static int source(const char *path, lt_gtgt_t t)
{
    FILE     *f = fopen(path, "r");
    char      ln[LT_MAX_GLINE];
    lt_gbit_t bits[LT_MAX_GBIT];
    uint32_t  at = 0u;

    assert(path != NULL);
    assert(t < LT_G_COUNT);

    if (f == NULL) { fprintf(stderr, "gas: cannot read %s\n", path); return 1; }
    while (fgets(ln, (int)sizeof ln, f) != NULL) {
        uint32_t w[LT_MAX_GWORD];
        uint32_t n = 0u;
        uint32_t nb;

        at++;
        if (ln[0] == '.') { t = dirtgt(ln, t, path, at); continue; }
        nb = lt_gastr(ln, bits, LT_MAX_GBIT);
        lt_wclr();
        if (lt_gabl(ln)) continue;
        NINS++;
        if (lt_gapa(&I, ln, t) != LT_OK || lt_gaen(w, &n, &I, t) != LT_OK) {
            fprintf(stderr, "gas: %s+%u: %s", path, at, ln);
            lt_wdump(stderr);
            (void)fclose(f);
            NBAD++;
            return 1;
        }
        lt_gaput(w, n, bits, nb);
        NOK++;
        keep(w, n, nb != 0u ? "?" : I.mnem, t);
    }
    (void)fclose(f);
    return 0;
}

/* ---- Report ---- */

static int rows(const char *path)
{
    FILE *f = fopen(path, "wb");

    assert(path != NULL);
    assert(NROW <= GA_MAX_ROW);

    if (f == NULL) { fprintf(stderr, "gas: cannot write %s\n", path); return 1; }
    for (uint32_t k = 0; k < NROW; k++) {
        fprintf(f, "%s\t%s\t", lt_gcn_tnm[ROW[k].tgt], ROW[k].mnem);
        for (uint32_t b = 0; b < (uint32_t)ROW[k].n * 4u; b++)
            fprintf(f, "%s0x%02x", b == 0u ? "" : ",",
                    (ROW[k].w[b / 4u] >> (8u * (b % 4u))) & 0xFFu);
        fprintf(f, "\n");
    }
    (void)fclose(f);
    return 0;
}

static void tally(void)
{
    assert(NBKT <= GA_MAX_BKT);
    assert(NROW <= GA_MAX_ROW);

    printf("gas: %u instructions, %u round trip, %u differ, %u refused, "
           "%u never decoded, %u distinct encodings\n",
           NINS, NOK, NLOST, NBAD, NNODEC, NROW);
    for (uint32_t k = 0; k < NBKT; k++)
        printf("  %-24s %5u differ\n", BKT[k].mn, BKT[k].n);
}

int main(int argc, char **argv)
{
    int bad = 0;

    if (argc < 4) {
        fprintf(stderr, "usage: gas -r|-f out.tsv hsaco|list | "
                        "gas -a out.tsv target file.amd...\n");
        return 2;
    }
    if (strcmp(argv[1], "-r") == 0) {
        for (int k = 3; k < argc; k++) bad |= image(argv[k]);
    } else if (strcmp(argv[1], "-f") == 0) {
        FILE *l = fopen(argv[3], "r");
        char  p[GA_MAX_PATH];

        if (l == NULL) { fprintf(stderr, "gas: cannot read %s\n", argv[3]); return 2; }
        while (fgets(p, (int)sizeof p, l) != NULL) {
            size_t n = strlen(p);

            while (n > 0u && (p[n - 1u] == '\n' || p[n - 1u] == '\r')) p[--n] = '\0';
            if (n != 0u) bad |= image(p);
        }
        (void)fclose(l);
    } else if (strcmp(argv[1], "-p") == 0) {
        lt_gtgt_t t = lt_ganm(argv[2]);
        uint32_t  w[LT_MAX_GWORD];

        if (t == LT_G_UNK) return 2;
        for (int k = 3; k < argc && k - 3 < (int)LT_MAX_GWORD; k++)
            if (sscanf(argv[k], "%x", &w[k - 3]) != 1) return 2;
        if (lt_gdec(&I, w, (uint32_t)(argc - 3), t) != LT_OK) {
            fprintf(stderr, "gas: does not decode\n");
            return 1;
        }
        if (lt_gapr(TXT, (uint32_t)sizeof TXT, &I, t) != LT_OK) return 1;
        printf("%s\n", TXT);
        return 0;
    } else if (strcmp(argv[1], "-a") == 0) {
        lt_gtgt_t t = lt_ganm(argv[3]);

        if (t == LT_G_UNK) {
            fprintf(stderr, "gas: %s is no target\n", argv[3]);
            return 2;
        }
        for (int k = 4; k < argc; k++) bad |= source(argv[k], t);
    } else {
        return 2;
    }
    bad |= rows(argv[2]);
    tally();
    return (bad != 0 || NBAD != 0u || NLOST != 0u) ? 1 : 0;
}
