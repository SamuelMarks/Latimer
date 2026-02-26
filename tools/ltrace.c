/*
 * ltrace.c — run a kernel and print what Latimer saw.
 *
 *   ltrace k.ptx name [mod mem run lane why all] [-a buf,16,0]
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_obs.h"
#include "lt_dev.h"
#include "lt_lnch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUFSZ  4096u

static char        TEXT[LT_MAX_DTEXT];
static uint64_t    VAL[LT_MAX_KARG];
static void       *ARGS[LT_MAX_KARG];
static CUdeviceptr DP;

static uint32_t clsof(const char *s)
{
    if (strcmp(s, "mod")  == 0) return LT_OC_MOD;
    if (strcmp(s, "mem")  == 0) return LT_OC_MEM;
    if (strcmp(s, "run")  == 0) return LT_OC_RUN;
    if (strcmp(s, "lane") == 0) return LT_OC_LANE;
    if (strcmp(s, "why")  == 0) return LT_OC_WHY;
    if (strcmp(s, "all")  == 0) return LT_OC_ALL;
    return 0u;
}

static int slurp(const char *path)
{
    FILE  *h = fopen(path, "rb");
    size_t n;

    if (h == NULL) { fprintf(stderr, "ltrace: cannot read it\n"); return 1; }
    n = fread(TEXT, 1u, sizeof TEXT - 1u, h);
    fclose(h);
    if (n == 0u) { fprintf(stderr, "ltrace: nothing in it\n"); return 1; }
    TEXT[n] = '\0';
    return 0;
}

static void vals(const char *list)
{
    const char *p = list;

    for (uint32_t i = 0; i < LT_MAX_KARG && *p != '\0'; i++) {
        if (strncmp(p, "buf", 3u) == 0) VAL[i] = (uint64_t)DP;
        else                            VAL[i] = strtoull(p, NULL, 0);
        while (*p != '\0' && *p != ',') p++;
        if (*p == ',') p++;
    }
}

static int setup(int argc, char **argv, uint32_t *cls)
{
    for (int i = 3; i < argc; i++) {
        uint32_t c;

        if (strcmp(argv[i], "-a") == 0) {
            if (i + 1 >= argc) { fprintf(stderr, "ltrace: -a wants a list\n"); return 2; }
            vals(argv[++i]);
            continue;
        }
        c = clsof(argv[i]);
        if (c == 0u) { fprintf(stderr, "ltrace: no class %s\n", argv[i]); return 2; }
        *cls |= c;
    }
    return 0;
}

int main(int argc, char **argv)
{
    void    *m = NULL, *f = NULL;
    uint32_t cls = 0u;
    CUresult rc;

    if (argc < 3) {
        fprintf(stderr,
                "usage: ltrace k.ptx name [mod mem run lane why all] [-a buf,16,0]\n");
        return 2;
    }
    if (slurp(argv[1]) != 0) return 1;
    if (cuInit(0u) != CUDA_SUCCESS) { fprintf(stderr, "ltrace: no device\n"); return 1; }
    if (cuMemAlloc_v2(&DP, BUFSZ) != CUDA_SUCCESS) return 1;

    for (uint32_t i = 0; i < LT_MAX_KARG; i++) {
        VAL[i]  = (uint64_t)DP;
        ARGS[i] = &VAL[i];
    }
    if (setup(argc, argv, &cls) != 0) return 2;
    if (cls == 0u) cls = LT_OC_ALL;

    lt_oclr();
    lt_oarm(cls);

    if (cuModuleLoadData(&m, TEXT) != CUDA_SUCCESS) {
        fprintf(stderr, "ltrace: that is not PTX this build reads\n");
        lt_odump(stderr);
        return 1;
    }
    if (cuModuleGetFunction(&f, m, argv[2]) != CUDA_SUCCESS) {
        fprintf(stderr, "ltrace: %s did not translate\n", argv[2]);
        lt_odump(stderr);
        return 1;
    }
    rc = cuLaunchKernel(f, 1u, 1u, 1u, 4u, 1u, 1u, 0u, NULL, ARGS, NULL);
    if (rc != CUDA_SUCCESS)
        fprintf(stderr, "ltrace: the launch did not finish, rc %d\n", rc);

    lt_odump(stdout);
    printf("ltrace: %llu seen, %u kept, %llu dropped\n",
           (unsigned long long)lt_otot(), lt_on(),
           (unsigned long long)lt_olost());
    return 0;
}
