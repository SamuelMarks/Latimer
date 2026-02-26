/*
 * lt_gabt.c — the raw bit escape a probe rig owns, and the target a file
 * says it is for.
 *
 * `bits HI:LO=V` assigns a range after the line is encoded, so an opcode
 * nothing names or a bit no entry claims can be written down without
 * pretending the tables know it. The assembler proper refuses both, which
 * is the right rule for an assembler and the wrong one for a probe.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_gas.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* ---- One assignment ---- */

static int rng(const char *s, lt_gbit_t *b)
{
    unsigned long long hi = 0ull, lo = 0ull, v = 0ull;

    assert(s != NULL && b != NULL);
    assert(LT_MAX_GBIT > 0u);

    if (sscanf(s, "%llu:%llu=%llx", &hi, &lo, &v) == 3) {
        b->hi = (uint32_t)hi;
        b->lo = (uint32_t)lo;
    } else if (sscanf(s, "%llu=%llx", &hi, &v) == 2) {
        b->hi = (uint32_t)hi;
        b->lo = (uint32_t)hi;
    } else {
        return 0;
    }
    b->v = v;
    return b->hi < LT_MAX_GWORD * 32u && b->lo <= b->hi;
}

/* ---- Take them out of the line ---- */

uint32_t
lt_gastr(char *ln, lt_gbit_t *b, uint32_t max)
{
    char    *p = strstr(ln, "bits ");
    uint32_t n = 0u;

    assert(ln != NULL && b != NULL);
    assert(max > 0u);

    for (uint32_t k = 0; k < LT_MAX_GTOK && p != NULL; k++) {
        char *a = p + 5, *e = a;
        char  c;

        while (*e != '\0' && *e != ' ' && *e != '\t' && *e != '\n') e++;
        c = *e;
        *e = '\0';
        if (n < max && rng(a, &b[n])) n++;
        *e = c;
        memset(p, ' ', (size_t)(e - p));
        p = strstr(ln, "bits ");
    }
    return n;
}

/* ---- Put them back into the words ---- */

void
lt_gaput(uint32_t *w, uint32_t n, const lt_gbit_t *b, uint32_t nb)
{
    assert(w != NULL && b != NULL);
    assert(n <= LT_MAX_GWORD);

    for (uint32_t k = 0; k < nb && k < LT_MAX_GBIT; k++) {
        for (uint32_t i = b[k].lo; i <= b[k].hi && i < n * 32u; i++) {
            uint32_t x = (uint32_t)((b[k].v >> (i - b[k].lo)) & 1ull);

            w[i / 32u] = (w[i / 32u] & ~(1u << (i % 32u))) | (x << (i % 32u));
        }
    }
}

/* ---- The target a file names ---- */

lt_gtgt_t
lt_ganm(const char *s)
{
    assert(s != NULL);
    assert(LT_G_COUNT > 1);

    for (uint32_t k = 1; k < (uint32_t)LT_G_COUNT; k++)
        if (strcmp(lt_gcn_tnm[k], s) == 0) return (lt_gtgt_t)k;
    return LT_G_UNK;
}
