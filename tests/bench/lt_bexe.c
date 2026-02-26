/*
 * lt_bexe.c — preparing one kernel and running it against the clock.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_bexe.h"
#include "lt_bclk.h"
#include "lt_xlat.h"
#include "lt_sass.h"
#include "lt_gcn.h"
#include "lt_ptx.h"
#include "lt_nv.h"
#include "lt_prm.h"
#include "lt_lnch.h"
#include "lt_x86.h"
#include "lt_why.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* ---- Ceilings ---- */

#define E_IMG   (8u * 1024u * 1024u)
#define E_TXT   (2u * 1024u * 1024u)
#define E_SCR   (1u << 20)
#define E_HEAD  (1u << 19)
#define E_PRM   512u

/* ---- State ---- */

static uint8_t   IMG[E_IMG];
static char      TXT[E_TXT];
static uint8_t   SEED[E_SCR];
static uint8_t   SCR[E_SCR];
static uint8_t   PBLK[E_PRM];

static lt_img_t  M;
static lt_pmod_t PM;
static lt_blk_t  B;
static lt_kprm_t PR;
static lt_lnch_t LN;
static lt_xmod_t HX;

static lt_isa_t  ISA;
static uint32_t  TGT, GAP, LANES, NBLK, FN;
static char      NAME[LT_MAX_NAME];

/* ---- The world the kernel sees ---- */

static void fill(void)
{
    assert(sizeof SEED == E_SCR);
    assert(E_HEAD < E_SCR);

    for (uint32_t i = 0; i < E_SCR; i++) SEED[i] = (uint8_t)(i * 7u + 3u);
}

static uint64_t fnv(const uint8_t *p, uint32_t n)
{
    uint64_t h = 0xCBF29CE484222325ull;

    assert(p != NULL);
    assert(n != 0u);

    for (uint32_t i = 0; i < n; i++) { h ^= p[i]; h *= 0x100000001B3ull; }
    return h;
}

static lt_res_t aprm(const char *name)
{
    uint32_t used = 0u;

    assert(name != NULL);
    assert(ISA != LT_ISA_PTX);

    memset(&PR, 0, sizeof PR);
    if (ISA == LT_ISA_GCN) {
        if (lt_gprm(&PR, &M, name) != LT_OK) return LT_EHOLE;
    } else if (lt_sshp(&PR, &M, name, LT_NV_PBASE) != LT_OK) {
        return LT_EHOLE;
    }
    GAP = lt_kgap(&PR, E_SCR - E_HEAD);
    if (GAP == 0u) return LT_EFULL;
    memset(PBLK, 0, sizeof PBLK);
    if (lt_kfill(PBLK, (uint32_t)sizeof PBLK, &used, &PR,
                 (uint64_t)(uintptr_t)(SCR + E_HEAD), GAP) != LT_OK)
        return LT_EBAD;
    LN.arg[0] = (uint64_t)(uintptr_t)PBLK;
    return LT_OK;
}

static lt_res_t aptx(uint32_t fn)
{
    const lt_pfn_t *f = &PM.fns[fn];
    uint32_t        nbuf = 0u;

    assert(fn < PM.nfn);
    assert(f->nparam <= LT_MAX_PPARM);

    for (uint32_t i = 0; i < f->nparam; i++) if (f->psz[i] == 8u) nbuf++;
    GAP = (nbuf <= 1u) ? (E_SCR - E_HEAD)
                       : ((E_SCR - E_HEAD) / nbuf) & ~(LT_K_ALIGN - 1u);
    if (nbuf != 0u && GAP == 0u) return LT_EFULL;
    for (uint32_t i = 0, j = 0; i < f->nparam && i < LT_MAX_KARG; i++)
        LN.arg[i] = (f->psz[i] == 8u)
            ? (uint64_t)(uintptr_t)(SCR + E_HEAD) + (uint64_t)j++ * GAP
            : LT_K_VALUE;
    return LT_OK;
}

/* ---- Finding the kernels ---- */

static lt_res_t sniff(const char *path)
{
    FILE  *h = fopen(path, "rb");
    size_t n;

    assert(path != NULL);
    assert(sizeof IMG == E_IMG);

    if (h == NULL) return LT_ETRUNC;
    n = fread(IMG, 1u, sizeof IMG, h);
    (void)fclose(h);
    if (n == 0u) return LT_ETRUNC;
    if (n >= 4u && IMG[0] == 0x7Fu && IMG[1] == 'E' && IMG[2] == 'L'
        && IMG[3] == 'F') {
        if (lt_load(&M, IMG, (uint32_t)n) != LT_OK) return LT_EBAD;
        ISA = M.isa;
        return LT_OK;
    }
    if (n >= sizeof TXT) return LT_EFULL;
    memcpy(TXT, IMG, n);
    TXT[n] = '\0';
    if (lt_pmod(&PM, TXT, (uint32_t)n) != LT_OK) return LT_EBAD;
    ISA = LT_ISA_PTX;
    return LT_OK;
}

lt_res_t
lt_beopn(const char *path)
{
    lt_stgt_t sm;
    lt_res_t  rc;

    assert(path != NULL);
    assert(E_HEAD < E_SCR);

    ISA = LT_ISA_UNK;
    TGT = 0u;
    FN  = 0u;
    rc  = sniff(path);
    if (rc != LT_OK) return rc;
    if (ISA == LT_ISA_PTX) return LT_OK;
    if (ISA == LT_ISA_GCN) { TGT = (uint32_t)lt_gtgt(M.eflags); return LT_OK; }
    if (ISA != LT_ISA_SASS) return LT_EISA;
    if (lt_stgt(&M, &sm) != LT_OK) return LT_EISA;
    TGT = (uint32_t)sm;
    return LT_OK;
}

uint32_t
lt_benk(void)
{
    assert(ISA != LT_ISA_UNK);
    assert(PM.nfn <= LT_MAX_PFN);

    if (ISA == LT_ISA_PTX)  return PM.nfn;
    if (ISA == LT_ISA_SASS) return lt_snkr(&M);
    return M.nsym;
}

const char *
lt_benm(uint32_t i)
{
    const char *s;
    size_t      l;

    assert(i < lt_benk());
    assert(ISA != LT_ISA_UNK);

    if (ISA == LT_ISA_PTX)  return PM.fns[i].name;
    if (ISA == LT_ISA_SASS) return lt_sknm(&M, i);
    s = lt_ynam(&M, &M.syms[i]);
    l = strlen(s);
    if (l < 4u || l - 3u >= sizeof NAME || strcmp(s + l - 3u, ".kd") != 0)
        return NULL;
    memcpy(NAME, s, l - 3u);
    NAME[l - 3u] = '\0';
    return NAME;
}

static lt_res_t pick(const char *name)
{
    assert(name != NULL);
    assert(ISA != LT_ISA_UNK);

    if (ISA != LT_ISA_PTX) return LT_OK;
    for (uint32_t i = 0; i < PM.nfn && i < LT_MAX_PFN; i++)
        if (strcmp(PM.fns[i].name, name) == 0) { FN = i; return LT_OK; }
    return LT_W1(LT_W_NOFUNC, LT_EBAD, name);
}

/* ---- Getting it ready, once ---- */

lt_res_t
lt_beini(const char *name, uint32_t lanes, uint32_t nblk)
{
    lt_xreq_t q;
    lt_res_t  rc;

    assert(name != NULL);
    assert(lanes != 0u && nblk != 0u);

    LANES = lanes;
    NBLK  = nblk;
    fill();
    rc = pick(name);
    if (rc != LT_OK) return rc;

    memset(&q, 0, sizeof q);
    q.isa  = ISA;
    q.tgt  = TGT;
    q.img  = (ISA == LT_ISA_PTX) ? NULL : &M;
    q.mod  = (ISA == LT_ISA_PTX) ? &PM : NULL;
    q.fn   = FN;
    q.name = name;
    if (ISA == LT_ISA_SASS) q.opt = LT_NV_PBASE;

    rc = lt_xfrsh(&B, &q);
    if (rc != LT_OK) return rc;
    lt_xini(&HX);
    rc = lt_xemit(&HX, &B);
    if (rc != LT_OK) return rc;

    memcpy(SCR, SEED, E_SCR);
    memset(&LN, 0, sizeof LN);
    GAP = 0u;
    rc = (ISA == LT_ISA_PTX) ? aptx(FN) : aprm(name);
    if (rc != LT_OK) return rc;
    LN.lsz[0] = LANES;
    LN.gsz[0] = NBLK;
    return LT_OK;
}

/* ---- One timed run ---- */

lt_res_t
lt_berun(uint32_t reps, double *ns)
{
    uint64_t t0, t1;

    assert(ns != NULL);
    assert(reps != 0u && NBLK != 0u);

    memcpy(SCR, SEED, E_SCR);
    t0 = lt_bnow();
    for (uint32_t r = 0; r < reps; r++)
        for (uint32_t g = 0; g < NBLK; g++) {
            LN.gid[0] = g;
            if (lt_xrun(&HX, &LN) != LT_OK) return LT_EHOLE;
        }
    t1 = lt_bnow();
    return lt_bdur(t0, t1, ns);
}

uint64_t
lt_bedig(void)
{
    assert(LANES != 0u);
    assert(HX.clen != 0u);

    return fnv(SCR, E_SCR);
}

uint32_t
lt_belen(void)
{
    assert(HX.clen != 0u);
    assert(HX.clen <= LT_MAX_CODE);

    return HX.clen;
}
