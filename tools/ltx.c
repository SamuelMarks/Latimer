/*
 * ltx.c — the store is an optimisation, so prove it changes nothing.
 *
 * Every kernel is translated four ways: with no store, into an empty
 * store, out of that store in memory, and out of it again from disk in
 * a process that has forgotten the index. The four must agree.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_xlat.h"
#include "lt_xsto.h"
#include "lt_sass.h"
#include "lt_gcn.h"
#include "lt_nv.h"
#include "lt_why.h"
#include "lt_cfg.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>

/* ---- State ---- */

static uint8_t   IMG[LT_MAX_IMG];
static lt_img_t  M;
static lt_blk_t  B;
static lt_pmod_t PM;
static char      TXT[2u * 1024u * 1024u];

static const char *DIR = "obj/ltx";

static uint32_t NFILE, NKERN, NOK, NREF, NBAD, NDISK;
static uint64_t XD = 0xCBF29CE484222325ull;
static int      KEEP;

/* ---- One kernel, four ways ---- */

static int one(const lt_xreq_t *q, const char *nm)
{
    lt_xkey_t k;
    char      path[LT_MAX_XPATH];
    uint64_t  d[4];
    uint32_t  h0;

    NKERN++;
    lt_wclr();
    if (lt_xkeyq(&k, q) != LT_OK) { NBAD++; return 1; }
    lt_xkpth(path, sizeof path, DIR, &k);
    if (!KEEP) (void)remove(path);

    (void)lt_xsini(NULL, 0u);
    if (lt_xlate(&B, q) != LT_OK) { NREF++; return 0; }
    d[0] = lt_xdig(&B);

    (void)lt_xsini(DIR, LT_XF_DISK | LT_XF_VFY);
    if (lt_xlate(&B, q) != LT_OK) { NBAD++; return 1; }
    d[1] = lt_xdig(&B);

    memset(&B, 0, sizeof B);
    if (lt_xlate(&B, q) != LT_OK) { NBAD++; return 1; }
    d[2] = lt_xdig(&B);
    if (lt_xshit() != 1u) { printf("  %-40s no memory hit\n", nm); NBAD++; return 1; }

    (void)lt_xsini(DIR, LT_XF_DISK | LT_XF_VFY);
    memset(&B, 0, sizeof B);
    if (lt_xlate(&B, q) != LT_OK) { NBAD++; return 1; }
    d[3] = lt_xdig(&B);
    h0 = lt_xshit();

    if (d[0] != d[1] || d[1] != d[2] || d[2] != d[3]) {
        printf("  %-40s DIFFERS %016llx %016llx %016llx %016llx\n", nm,
               (unsigned long long)d[0], (unsigned long long)d[1],
               (unsigned long long)d[2], (unsigned long long)d[3]);
        NBAD++;
        return 1;
    }
    XD = (XD ^ d[0]) * 0x100000001B3ull;
    if (h0 == 1u) NDISK++;
    else printf("  %-40s no disk hit\n", nm);
    NOK++;
    if (!KEEP) (void)remove(path);
    return 0;
}

/* ---- One file ---- */

static int cubin(const char *path)
{
    lt_xreq_t q;
    FILE     *f = fopen(path, "rb");
    uint32_t  n;

    if (f == NULL) { fprintf(stderr, "ltx: cannot read %s\n", path); return 1; }
    n = (uint32_t)fread(IMG, 1u, sizeof IMG, f);
    (void)fclose(f);

    lt_wclr();
    if (lt_load(&M, IMG, n) != LT_OK) return 1;
    NFILE++;

    memset(&q, 0, sizeof q);
    q.img = &M;
    if (M.isa == LT_ISA_SASS) {
        lt_stgt_t sm;

        if (lt_stgt(&M, &sm) != LT_OK) return 1;
        q.isa = LT_ISA_SASS;
        q.tgt = (uint32_t)sm;
        q.opt = LT_NV_PBASE;
        for (uint32_t i = 0; i < lt_snkr(&M); i++) {
            q.name = lt_sknm(&M, i);
            if (q.name != NULL) (void)one(&q, q.name);
        }
        return 0;
    }
    if (M.isa != LT_ISA_GCN) return 1;
    q.isa = LT_ISA_GCN;
    q.tgt = (uint32_t)lt_gtgt(M.eflags);
    for (uint32_t i = 0; i < M.nsym; i++) {
        const char *s = lt_ynam(&M, &M.syms[i]);
        size_t      l = strlen(s);

        if (l < 4u || strcmp(s + l - 3u, ".kd") != 0) continue;
        TXT[0] = '\0';
        if (l >= sizeof TXT) continue;
        memcpy(TXT, s, l - 3u);
        TXT[l - 3u] = '\0';
        q.name = TXT;
        (void)one(&q, TXT);
    }
    return 0;
}

static int ptx(const char *path)
{
    lt_xreq_t q;
    FILE     *f = fopen(path, "rb");
    size_t    n;

    if (f == NULL) { fprintf(stderr, "ltx: cannot read %s\n", path); return 1; }
    n = fread(TXT, 1u, sizeof TXT - 1u, f);
    TXT[n] = '\0';
    (void)fclose(f);

    lt_wclr();
    if (lt_pmod(&PM, TXT, (uint32_t)n) != LT_OK) return 1;
    NFILE++;

    memset(&q, 0, sizeof q);
    q.isa = LT_ISA_PTX;
    q.mod = &PM;
    for (uint32_t i = 0; i < PM.nfn && i < LT_MAX_PFN; i++) {
        q.fn = i;
        (void)one(&q, PM.fns[i].name);
    }
    return 0;
}

static int file1(const char *path)
{
    size_t n = strlen(path);

    if (n > 4u && strcmp(path + n - 4u, ".ptx") == 0) return ptx(path);
    return cubin(path);
}

/* ---- Report ---- */

int
main(int argc, char **argv)
{
    int bad = 0;

    if (lt_cfini() != LT_OK) { lt_wdump(stderr); return 2; }
    if (argc < 2) {
        fprintf(stderr, "usage: ltx [-d dir] <cubin|hsaco|ptx>...\n");
        return 2;
    }
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-d") == 0 && i + 1 < argc) { DIR = argv[++i]; continue; }
        if (strcmp(argv[i], "-k") == 0) { KEEP = 1; continue; }
        if (file1(argv[i]) != 0) bad++;
    }
    printf("\nltx: %u files, %u kernels, %u agreed, %u refused, %u DIFFERED\n",
           NFILE, NKERN, NOK, NREF, NBAD);
    printf("ltx: %u of %u came back off disk, arena %u of %u bytes, %u flushes\n",
           NDISK, NOK, (unsigned)lt_xause(), (unsigned)lt_xacap(), lt_xsfls());
    printf("ltx: digest %016llx over %u agreed kernels\n",
           (unsigned long long)XD, NOK);
    return (NBAD != 0u) ? 1 : (bad != 0 ? 1 : 0);
}
