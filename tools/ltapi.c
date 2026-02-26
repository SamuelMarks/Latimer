/*
 * ltapi.c — which runtime entry points a program asks for, and whether
 * Latimer has one.
 *
 *   ltapi -i
 *   ltapi [-f list] program.exe library.dll ...
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_ent.h"
#include "lt_cbl.h"
#include <stdio.h>
#include <string.h>

/* ---- Ceilings ---- */

#define AP_BUF   (4u * 1024u * 1024u)
#define AP_LAP   128u
#define AP_PASS  8192u
#define AP_TOK   96u
#define AP_FILE  4096u

static unsigned char BUF[AP_BUF];
static uint32_t      NF[LT_ENT_N];
static uint8_t       HIT[LT_ENT_N];
static uint8_t       SEEN[LT_ENT_N];
static char          LINE[512];
static uint32_t      NFILE;

#define ENT_N (lt_en())

static int idch(unsigned char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
        || (c >= '0' && c <= '9') || c == '_';
}

/* ---- One buffer's worth ---- */

static void chunk(const unsigned char *p, uint32_t n)
{
    char tok[AP_TOK];

    if (p == NULL || n == 0u) return;
    for (uint32_t i = 0; i < n; i++) {
        uint32_t k = 0u;
        int      id;

        if (i != 0u && idch(p[i - 1u])) continue;
        if (p[i] != 'c' && p[i] != 'h' && p[i] != '_') continue;
        while (i + k < n && k < AP_TOK - 1u && idch(p[i + k])) {
            tok[k] = (char)p[i + k];
            k++;
        }
        if (k < 3u || i + k >= n || p[i + k] != 0u) continue;
        tok[k] = '\0';
        id = lt_efnd(tok);
        if (id >= 0) HIT[id] = 1u;
    }
}

/* ---- One file ---- */

static int file1(const char *path)
{
    FILE    *f = fopen(path, "rb");
    uint32_t keep = 0u;

    if (f == NULL) { fprintf(stderr, "ltapi: cannot read %s\n", path); return 1; }
    memset(HIT, 0, sizeof HIT);
    for (uint32_t pass = 0; pass < AP_PASS; pass++) {
        uint32_t got = (uint32_t)fread(BUF + keep, 1u, AP_BUF - keep, f);
        uint32_t tot;

        if (got == 0u) break;
        tot = keep + got;
        chunk(BUF, tot);
        keep = (tot > AP_LAP) ? AP_LAP : tot;
        memmove(BUF, BUF + tot - keep, keep);
    }
    fclose(f);

    NFILE++;
    for (uint32_t i = 0; i < ENT_N; i++)
        if (HIT[i] != 0u) NF[i]++;
    return 0;
}

/* ---- Report ---- */

static const char *stanm(uint32_t i)
{
    return lt_esta(i) == LT_E_LIVE ? "real" : "hole";
}

static const char *apinm(uint32_t i)
{
    if (lt_eapi(i) == LT_A_CU)  return "cu";
    if (lt_eapi(i) == LT_A_HSA) return "hsa";
    if (lt_eapi(i) == LT_A_CBL) return "cbl";
    return "crt";
}

static uint32_t pick(void)
{
    uint32_t best = 0u, at = ENT_N;

    for (uint32_t i = 0; i < ENT_N; i++) {
        if (SEEN[i] != 0u || NF[i] == 0u) continue;
        if (NF[i] > best) { best = NF[i]; at = i; }
    }
    return at;
}

static void inv(void)
{
    uint32_t live = 0u;

    for (uint32_t i = 0; i < ENT_N; i++) {
        if (lt_esta(i) == LT_E_LIVE) live++;
        printf("%-4s %-4s %s\n", apinm(i), stanm(i), lt_enm(i));
    }
    printf("\nltapi: %u entry points, %u real, %u refuse by name\n",
           ENT_N, live, ENT_N - live);
    lt_cbdmp(stdout);
}

static void report(void)
{
    uint32_t named = 0u, real = 0u;

    for (uint32_t i = 0; i < ENT_N; i++) {
        if (NF[i] == 0u) continue;
        named++;
        if (lt_esta(i) == LT_E_LIVE) real++;
    }
    printf("\nltapi: %u files, %u entry points\n", NFILE, ENT_N);
    printf("ltapi: %u named, %u of those real, %u holes\n",
           named, real, named - real);
    if (named == 0u) { printf("ltapi: nothing named\n"); return; }

    memset(SEEN, 0, sizeof SEEN);
    printf("\n%6s  %-4s %-4s %s\n", "files", "api", "have", "name");
    for (uint32_t k = 0; k < ENT_N; k++) {
        uint32_t at = pick();

        if (at >= ENT_N) break;
        SEEN[at] = 1u;
        printf("%6u  %-4s %-4s %s\n", NF[at], apinm(at), stanm(at),
               lt_enm(at));
    }
}

static int list1(const char *path)
{
    FILE *f = fopen(path, "r");

    if (f == NULL) { fprintf(stderr, "ltapi: cannot read %s\n", path); return 1; }
    for (uint32_t k = 0; k < AP_FILE; k++) {
        size_t n;

        if (fgets(LINE, (int)sizeof LINE, f) == NULL) break;
        n = strlen(LINE);
        while (n > 0u && (LINE[n - 1u] == '\n' || LINE[n - 1u] == '\r')) n--;
        LINE[n] = '\0';
        if (n != 0u) (void)file1(LINE);
    }
    fclose(f);
    return 0;
}

int main(int argc, char **argv)
{
    int k = 1;

    if (argc < 2) {
        fprintf(stderr, "usage: ltapi -i | ltapi [-f list] file ...\n");
        return 2;
    }
    if (strcmp(argv[1], "-i") == 0) { inv(); return 0; }
    if (strcmp(argv[1], "-f") == 0 && argc > 2) { (void)list1(argv[2]); k = 3; }
    for (; k < argc; k++) (void)file1(argv[k]);
    report();
    return 0;
}
