/*
 * xstat.c — what the x86 emitter produced, counted.
 *
 *   xstat --fuzz N [R]   N generated blocks from seed 0x1111, each run R times
 *   xstat cubin ...      every kernel in every cubin named
 *   xstat -t gfx942 cubin ...   the same through the AMD host
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_sass.h"
#include "lt_nv.h"
#include "lt_x86.h"
#include "lt_amd.h"
#include "lt_why.h"
#include "lt_dbg.h"
#include "ltfz.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <assert.h>

/* ---- Ceilings ---- */

#define XS_IMG  (8u * 1024u * 1024u)
#define XS_KERN 4096u
#define XS_GRD  4096u
#define XS_MARK 0xA5u
#define XS_SLAB (512u * 1024u)
#define XS_BUD  20000000

static uint8_t   IMG[XS_IMG];
static lt_img_t  M;
static lt_skd_t  KD;
static lt_slw_t  S;
static lt_blk_t  B;
static lt_vmap_t VM;
static lt_xmod_t X;
static fz_gen_t  G;
static fz_cov_t  C;
static lt_amod_t A;
static lt_gtgt_t HT;
static int       HAMD;

static lt_lnch_t LN;
static uint8_t   HB[XS_GRD + FZ_ADDR + XS_GRD];
static uint8_t   SEED[FZ_ADDR];
static uint64_t  SLAB[XS_SLAB / 8u];

static uint64_t NB, NOP, NBY, NLD, NST, NEX, NVL, NSK;
static uint64_t NRUN, NREP, NLOW, NHSA;
static clock_t  TICK;

#define XS_BKT 128u

typedef struct {
    uint16_t    code;
    const char *what;
    uint32_t    a;
    uint32_t    b;
    uint64_t    n;
} xbkt_t;

static xbkt_t   BK[XS_BKT];
static uint32_t NBK;

static void why1(void)
{
    const lt_wrec_t *r = (lt_wn() != 0u) ? lt_wat(0) : NULL;
    uint16_t         c = (r != NULL) ? r->code : 0u;
    const char      *w = (r != NULL) ? r->what : NULL;
    uint32_t         a = (r != NULL) ? r->a : 0u;
    uint32_t         v = (r != NULL) ? r->b : 0u;

    for (uint32_t k = 0; k < NBK; k++) {
        if (BK[k].code != c) continue;
        if ((BK[k].what == NULL) != (w == NULL)) continue;
        if (w != NULL && strcmp(BK[k].what, w) != 0) continue;
        if (a > BK[k].a) BK[k].a = a;
        if (v > BK[k].b) BK[k].b = v;
        BK[k].n++;
        return;
    }
    if (NBK >= XS_BKT) return;
    BK[NBK].code = c;
    BK[NBK].what = w;
    BK[NBK].a    = a;
    BK[NBK].b    = v;
    BK[NBK].n    = 1u;
    NBK++;
}

static void whyrep(void)
{
    for (uint32_t j = 0; j < NBK; j++) {
        uint64_t best = 0u;
        uint32_t at   = NBK;

        for (uint32_t k = 0; k < NBK; k++)
            if (BK[k].n > best) { best = BK[k].n; at = k; }
        if (at == NBK) return;
        if (BK[at].code == 0u)
            printf("  %7llu  no reason recorded\n", (unsigned long long)BK[at].n);
        else
            printf("  %7llu  W%03u %-9s %s  (%u %u)\n",
                   (unsigned long long)BK[at].n, BK[at].code,
                   lt_wname(BK[at].code),
                   BK[at].what != NULL ? BK[at].what : "", BK[at].a, BK[at].b);
        BK[at].n = 0u;
    }
}

/* ---- Tally ---- */

static void add(const lt_blk_t *b, const lt_xmod_t *x)
{
    assert(b != NULL && x != NULL);
    assert(x->clen <= LT_MAX_CODE);

    NB++;
    NOP += b->nins;
    NVL += b->nval;
    NBY += x->clen;
    NLD += x->nsld;
    NST += x->nsst;
    if (x->nexec != 0u) NEX++;
}

static void aadd(const lt_blk_t *b, const lt_amod_t *a)
{
    assert(b != NULL && a != NULL);
    assert(a->clen <= LT_MAX_ACODE);

    NB++;
    NOP += b->nins;
    NVL += b->nval;
    NBY += a->clen;
    if (a->nmask != 0u) NEX++;
}

static void rep(const char *what)
{
    double op = (NOP != 0u) ? (double)NOP : 1.0;

    assert(what != NULL);
    assert(NOP < (uint64_t)1 << 40);

    printf("%s: %llu blocks emitted, %llu refused\n", what,
           (unsigned long long)NB, (unsigned long long)NSK);
    if (NLOW != 0u)
        printf("  %llu kernels did not lower and were not offered\n",
               (unsigned long long)NLOW);
    whyrep();
    if (HAMD != 0) {
        printf("  %llu emitted and refused a code object\n",
               (unsigned long long)NHSA);
        printf("  %llu ops, %llu values, %llu bytes, %.3f per op\n",
               (unsigned long long)NOP, (unsigned long long)NVL,
               (unsigned long long)NBY, (double)NBY / op);
        return;
    }
    printf("  %llu ops, %llu values, %llu blocks under an exec mask\n",
           (unsigned long long)NOP, (unsigned long long)NVL,
           (unsigned long long)NEX);
    printf("  %llu bytes, %.3f per op\n",
           (unsigned long long)NBY, (double)NBY / op);
    printf("  %llu slot loads, %llu slot stores, %.3f per op\n",
           (unsigned long long)NLD, (unsigned long long)NST,
           (double)(NLD + NST) / op);
    if (NRUN != 0u)
        printf("  %llu blocks ran %llu times in %.3f s\n",
               (unsigned long long)NRUN, (unsigned long long)NREP,
               (double)TICK / (double)CLOCKS_PER_SEC);
}

/* ---- One block on the metal ---- */

static void fill(uint64_t sd)
{
    uint64_t s = sd ^ 0xD1B54A32D192ED03ull;

    assert(sd != 0u);
    assert(FZ_ADDR > 0u);

    for (uint32_t i = 0; i < FZ_ADDR; i++) {
        s = s * 6364136223846793005ull + 1442695040888963407ull;
        SEED[i] = (uint8_t)(s >> 33);
    }
}

static uint32_t tiled(uint32_t ln)
{
    uint32_t w = (X.wlan != 0u) ? X.wlan : 1u;

    assert(w <= 64u);
    assert(ln != 0u);

    return ((ln + w - 1u) / w) * w;
}

static void stage(void)
{
    assert(FZ_ADDR > FZ_MEM);
    assert(FZ_LANE > 0u);

    memset(HB, XS_MARK, sizeof HB);
    memset(&LN, 0, sizeof LN);
    LN.slab   = (uint64_t)(uintptr_t)SLAB;
    LN.arg[0] = (uint64_t)(uintptr_t)(HB + XS_GRD);
    LN.arg[1] = (uint64_t)(uintptr_t)(HB + XS_GRD + FZ_MEM);
    LN.lsz[0] = FZ_LANE;
    LN.lsz[1] = 1u;
    LN.lsz[2] = 1u;
    LN.gsz[0] = 3u;
    LN.gsz[1] = 2u;
    LN.gsz[2] = 1u;
    LN.gid[0] = 1u;
}

static void reset(uint32_t need)
{
    assert(need <= XS_SLAB);
    assert(FZ_ADDR > 0u);

    memset(SLAB, 0, need);
    memcpy(HB + XS_GRD, SEED, FZ_ADDR);
}

static void time1(const lt_blk_t *b, uint64_t sd, uint32_t rep)
{
    uint32_t need;
    clock_t  t0;

    assert(b != NULL);
    assert(rep > 0u);

    fill(sd);
    lt_dbarm(1);
    lt_dbbud(XS_BUD);
    lt_xini(&X);
    if (lt_xemit(&X, b) != LT_OK) { lt_dbarm(0); return; }
    need = tiled(FZ_LANE) * X.stride + X.smem;
    if (need > XS_SLAB || b->nval > FZ_MAXV) { lt_dbarm(0); return; }
    stage();
    reset(need);
    if (lt_xrun(&X, &LN) != LT_OK || lt_dbhit()) { lt_dbarm(0); return; }
    lt_dbarm(0);

    lt_xini(&X);
    if (lt_xemit(&X, b) != LT_OK) return;
    stage();
    t0 = clock();
    for (uint32_t k = 0; k < rep; k++) {
        reset(need);
        if (lt_xrun(&X, &LN) != LT_OK) break;
    }
    TICK += clock() - t0;
    NRUN++;
    NREP += rep;
}

/* ---- The generated corpus ---- */

static void fuzz(uint64_t sd, uint64_t n, uint32_t rep)
{
    assert(n > 0u);
    assert(sd != 0u);

    for (uint64_t i = 0; i < n; i++) {
        if (!fz_gen(&G, &B, &C, sd + i, FZ_P_DIV)) continue;
        lt_wclr();
        lt_xini(&X);
        if (lt_xemit(&X, &B) != LT_OK) { NSK++; continue; }
        add(&B, &X);
        if (rep != 0u) time1(&B, sd + i, rep);
    }
}

/* ---- The cubin corpus ---- */

static void kern(const char *nm, lt_stgt_t sm)
{
    assert(nm != NULL);
    assert(sm < LT_S_COUNT);

    lt_wclr();
    if (lt_skd(&KD, &M, nm, LT_NV_PBASE) != LT_OK) { NSK++; return; }
    lt_bini(&B);
    lt_vini(&VM);
    lt_slini(&S, &B, &VM, sm, &KD);
    if (lt_slimg(&S, &M, nm) != LT_OK) { NLOW++; return; }
    lt_wclr();
    if (HAMD != 0) {
        lt_aini(&A, HT);
        if (lt_aemit(&A, &B) != LT_OK) { NSK++; why1(); return; }
        if (lt_ahsa(&A, nm) != LT_OK) NHSA++;
        aadd(&B, &A);
        return;
    }
    lt_xini(&X);
    if (lt_xemit(&X, &B) != LT_OK) { NSK++; why1(); return; }
    add(&B, &X);
}

static void file(const char *p)
{
    lt_stgt_t sm;
    FILE     *f;
    uint32_t  n, nk;

    assert(p != NULL);
    assert(XS_IMG > 0u);

    f = fopen(p, "rb");
    if (f == NULL) { fprintf(stderr, "xstat: cannot read %s\n", p); return; }
    n = (uint32_t)fread(IMG, 1u, sizeof IMG, f);
    (void)fclose(f);

    lt_wclr();
    if (lt_load(&M, IMG, n) != LT_OK) return;
    if (lt_stgt(&M, &sm) != LT_OK) return;
    nk = lt_snkr(&M);
    for (uint32_t k = 0; k < nk && k < XS_KERN; k++) {
        const char *nm = lt_sknm(&M, k);

        if (nm != NULL) kern(nm, sm);
    }
}

/* ---- Entry ---- */

int
main(int argc, char **argv)
{
    int i = 1;

    if (argc >= 2 && strcmp(argv[1], "--fuzz") == 0) {
        uint64_t n = (argc >= 3) ? strtoull(argv[2], NULL, 0) : 6000u;
        uint32_t r = (argc >= 4) ? (uint32_t)strtoul(argv[3], NULL, 0) : 0u;

        fuzz(0x1111u, (n != 0u) ? n : 6000u, r);
        rep("fuzz");
        return 0;
    }
    if (argc >= 3 && strcmp(argv[1], "-t") == 0) {
        HAMD = 1;
        HT   = (strcmp(argv[2], "gfx1100") == 0) ? LT_G_GFX1100 : LT_G_GFX942;
        if (HT == LT_G_GFX942 && strcmp(argv[2], "gfx942") != 0) {
            fprintf(stderr, "xstat: -t takes gfx942 or gfx1100\n");
            return 2;
        }
        i = 3;
    }
    for (; i < argc; i++) file(argv[i]);
    rep(HAMD != 0 ? argv[2] : "corpus");
    return 0;
}
