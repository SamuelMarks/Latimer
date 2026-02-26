/*
 * agree.c — hold what the NVIDIA card wrote against what the AMD card wrote
 * for the same kernel, and say where they part company.
 *
 *   agree nvdir amddir [-v]
 *
 * (c) 2026 Zane Hambly.
 */

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <dirent.h>

/* ---- Ceilings ---- */

#define AG_SCR   (1u << 20)
#define AG_HEAD  (1u << 19)

static uint8_t  L[AG_SCR];
static uint8_t  R[AG_SCR];
static uint32_t NSAME, NDIFF, NONLY;

static uint32_t slurp(const char *dir, const char *nm, uint8_t *out)
{
    char  p[512];
    FILE *f;
    uint32_t n;

    snprintf(p, sizeof p, "%s/%s", dir, nm);
    f = fopen(p, "rb");
    if (f == NULL) return 0u;
    n = (uint32_t)fread(out, 1u, AG_SCR, f);
    fclose(f);
    return n;
}

static void one(const char *nv, const char *amd, const char *nm, int v)
{
    uint32_t a = slurp(nv, nm, L);
    uint32_t b = slurp(amd, nm, R);
    uint32_t bad = 0u, first = 0u, lo, hi;

    if (a == 0u || b == 0u || a != b) { NONLY++; return; }

    for (uint32_t i = 0; i < a; i++) {
        if (L[i] == R[i]) continue;
        if (bad == 0u) first = i;
        bad++;
    }
    if (bad == 0u) {
        NSAME++;
        if (v) printf("  agreed     %s\n", nm);
        return;
    }
    NDIFF++;
    memcpy(&lo, L + (first & ~3u), 4u);
    memcpy(&hi, R + (first & ~3u), 4u);
    printf("  DISAGREED  %-30s %6u bytes, first %+d, nv %08X amd %08X\n",
           nm, bad, (int)(first & ~3u) - (int)AG_HEAD, lo, hi);
}

int main(int argc, char **argv)
{
    DIR *d;
    struct dirent *e;
    int v = (argc > 3 && strcmp(argv[3], "-v") == 0);

    if (argc < 3) { fprintf(stderr, "usage: agree nvdir amddir [-v]\n"); return 2; }

    d = opendir(argv[2]);
    if (d == NULL) { fprintf(stderr, "agree: cannot read %s\n", argv[2]); return 1; }
    while ((e = readdir(d)) != NULL) {
        size_t n = strlen(e->d_name);

        if (n > 4u && strcmp(e->d_name + n - 4u, ".bin") == 0)
            one(argv[1], argv[2], e->d_name, v);
    }
    closedir(d);

    printf("agree: %u kernels\n", NSAME + NDIFF + NONLY);
    printf("  %4u the two cards wrote the same bytes\n", NSAME);
    printf("  %4u DISAGREED\n", NDIFF);
    printf("  %4u only one side has\n", NONLY);
    return NDIFF == 0u ? 0 : 1;
}
