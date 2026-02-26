/*
 * ttx.c — the Tensix side of the assay.
 *
 * Reads instruction words and prints what the front end made of each one.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_ttx.h"
#include <stdio.h>
#include <string.h>

/* ---- Probe ---- */

static lt_tarch_t pick(const char *n)
{
    if (strcmp(n, "wormhole") == 0)  return LT_T_WORMHOLE;
    if (strcmp(n, "blackhole") == 0) return LT_T_BLACKHOLE;
    return LT_T_UNK;
}

int main(int argc, char **argv)
{
    char line[64];
    lt_tinst_t in;
    lt_tarch_t a;
    unsigned long w;
    uint32_t i;

    if (argc < 2) {
        fprintf(stderr, "usage: ttx <arch> < words\n");
        return 2;
    }
    a = pick(argv[1]);
    if (a == LT_T_UNK) {
        fprintf(stderr, "ttx: %s is not an architecture\n", argv[1]);
        return 2;
    }

    while (fgets(line, (int)sizeof line, stdin) != NULL) {
        if (sscanf(line, "%lx", &w) != 1) continue;
        if (lt_tdec(&in, (uint32_t)w, a) != LT_OK || in.mnem == NULL) {
            printf("-\n");
            continue;
        }
        printf("%s", in.mnem);
        for (i = 0; i < in.nf; i++)
            printf(" %s=%lx", in.fnm[i], (unsigned long)in.fv[i]);
        printf("\n");
    }
    return 0;
}
