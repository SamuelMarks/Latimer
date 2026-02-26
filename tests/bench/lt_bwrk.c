/*
 * lt_bwrk.c — one pass over the corpus, timed by phase.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_bwrk.h"
#include "lt_bclk.h"
#include "lt_xlat.h"
#include "lt_sass.h"
#include "lt_gcn.h"
#include "lt_ptx.h"
#include "lt_nv.h"
#include "lt_amd.h"
#include "lt_xsto.h"
#include "lt_x86.h"
#include "lt_why.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* ---- Ceilings ---- */

#define B_THIN  10.0
#define B_STEP  16u

/* ---- The corpus, read once, parsed every round ---- */

typedef struct {
    char     path[LT_MAX_BPATH];
    uint32_t at;
    uint32_t n;
    int      text;
} lt_bfil_t;

static lt_bfil_t FILES[LT_MAX_BFIL];
static uint32_t  NFILE;
static uint8_t   POOL[LT_MAX_BPOOL];
static uint32_t  USED;

static lt_img_t  M;
static lt_pmod_t PM;
static lt_blk_t  B;
static lt_skd_t  SKD;
static lt_gkd_t  GKD;
static lt_slw_t  SLW;
static lt_vmap_t VM;
static lt_xmod_t HX;
static lt_nmod_t NM;
static lt_amod_t AM;
static uint32_t  GPUD;
static char      TXT[2u * 1024u * 1024u];
static char      NAME[LT_MAX_NAME];

static lt_brnd_t *R;

/* ---- Charging time to a phase ---- */

const char *
lt_bqnm(lt_bq_t q)
{
    assert(q < LT_BQ_COUNT);
    assert(LT_BQ_COUNT == 8);

    switch (q) {
    case LT_BQ_LOAD:  return "load";
    case LT_BQ_PARSE: return "parse";
    case LT_BQ_DSASS: return "decode.sass";
    case LT_BQ_DGCN:  return "decode.gcn";
    case LT_BQ_FSASS: return "front.sass";
    case LT_BQ_FGCN:  return "front.gcn";
    case LT_BQ_FPTX:  return "front.ptx";
    case LT_BQ_EMIT:  return "emit";
    case LT_BQ_COUNT:
    default: break;
    }
    return "?";
}

static void acc(lt_bq_t q, uint64_t a, uint64_t b)
{
    double ns = 0.0;

    assert(R != NULL);
    assert(q < LT_BQ_COUNT);

    if (lt_bdur(a, b, &ns) != LT_OK) { R->a[q].bad++; return; }
    R->a[q].ns += ns;
    R->a[q].nsmp++;
    if (ns < B_THIN * lt_bgrn()) R->a[q].thin++;
}

uint32_t
lt_bwnf(void)
{
    assert(NFILE <= LT_MAX_BFIL);
    assert(USED <= LT_MAX_BPOOL);

    return NFILE;
}

/* ---- Reading the list, once ---- */

static lt_res_t slurp(const char *path)
{
    lt_bfil_t *f = &FILES[NFILE];
    FILE      *h = fopen(path, "rb");
    size_t     n;

    assert(path != NULL);
    assert(NFILE < LT_MAX_BFIL);

    if (h == NULL) return LT_ETRUNC;
    n = fread(POOL + USED, 1u, (size_t)(LT_MAX_BPOOL - USED), h);
    (void)fclose(h);
    if (n == 0u || USED + n >= LT_MAX_BPOOL) return LT_EFULL;
    (void)snprintf(f->path, sizeof f->path, "%s", path);
    f->at   = USED;
    f->n    = (uint32_t)n;
    f->text = !(n >= 4u && POOL[USED] == 0x7Fu && POOL[USED + 1u] == 'E'
                && POOL[USED + 2u] == 'L' && POOL[USED + 3u] == 'F');
    USED += (uint32_t)n;
    NFILE++;
    return LT_OK;
}

lt_res_t
lt_bwini(const char *lst)
{
    FILE *h = fopen(lst, "r");
    char  ln[LT_MAX_BPATH];

    assert(lst != NULL);
    assert(NFILE == 0u);

    if (h == NULL) return LT_W1(LT_W_NOWORK, LT_ETRUNC, lst);
    while (NFILE < LT_MAX_BFIL && fgets(ln, (int)sizeof ln, h) != NULL) {
        size_t k = strcspn(ln, "\r\n");

        ln[k] = '\0';
        if (k == 0u) continue;
        if (slurp(ln) != LT_OK)
            fprintf(stderr, "ltbench: %s will not be measured\n", ln);
    }
    (void)fclose(h);
    if (NFILE == 0u) return LT_W1(LT_W_NOWORK, LT_EBAD, lst);
    return LT_OK;
}

/* ---- The decoder alone, both passes, as the front end calls it ---- */

static void dsass(const uint8_t *p, uint32_t size)
{
    lt_sinst_t i;

    assert(p != NULL);
    assert((size & 15u) == 0u);

    for (uint32_t pass = 0; pass < 2u; pass++)
        for (uint32_t at = 0; at < size; at += B_STEP) {
            uint64_t lo, hi;

            memcpy(&lo, p + at, 8u);
            memcpy(&hi, p + at + 8u, 8u);
            if (lt_sdec(&i, lo, hi, SLW.sm) != LT_OK) return;
        }
}

static void dgcn(const uint8_t *code, uint32_t size, lt_gtgt_t tgt)
{
    lt_inst_t i;

    assert(code != NULL);
    assert((size & 3u) == 0u);

    for (uint32_t pass = 0; pass < 2u; pass++) {
        uint32_t at = 0u;

        for (uint32_t n = 0; n < size / 4u && at < size; n++) {
            uint32_t w[LT_MAX_GDW + 1u];
            uint32_t avail = (size - at) / 4u;
            uint32_t take  = avail < LT_MAX_GDW + 1u ? avail : LT_MAX_GDW + 1u;

            memcpy(w, code + at, take * 4u);
            if (lt_gdec(&i, w, take, tgt) != LT_OK) return;
            at += i.len * 4u;
        }
    }
}

/* ---- The host takes whatever lowered, and never learns whose it was ---- */

static uint32_t TGT;

void
lt_bwgpu(uint32_t on)
{
    assert(on == 0u || on == 1u);
    assert(R == NULL);

    GPUD = on;
}

static void fold(const uint8_t *c, uint32_t n)
{
    assert(c != NULL || n == 0u);
    assert(R != NULL);

    for (uint32_t i = 0; i < n; i++)
        R->dig = (R->dig ^ c[i]) * 0x100000001B3ull;
}

static void gpud(void)
{
    assert(R != NULL);
    assert(GPUD != 0u);

    lt_nini(&NM, "k", 1u);
    if (lt_nemit(&NM, &B) == LT_OK) fold(NM.code, NM.clen);
    lt_aini(&AM, LT_G_GFX942);
    if (lt_aemit(&AM, &B) == LT_OK) fold(AM.code, AM.clen);
    lt_aini(&AM, LT_G_GFX1100);
    if (lt_aemit(&AM, &B) == LT_OK) fold(AM.code, AM.clen);
}

static void emitb(void)
{
    uint64_t t0, t1;

    assert(R != NULL);
    assert(B.nins != 0u || B.nlbl != 0u);

    lt_xini(&HX);
    t0 = lt_bnow();
    if (lt_xemit(&HX, &B) != LT_OK) return;
    t1 = lt_bnow();
    acc(LT_BQ_EMIT, t0, t1);
    R->nemit++;
    R->dig = (R->dig ^ lt_xdig(&B)) * 0x100000001B3ull;
    fold(HX.code, HX.clen);
    if (GPUD != 0u) gpud();
}

static lt_res_t front(lt_bq_t q, const lt_xreq_t *rq)
{
    uint64_t t0, t1;

    assert(rq != NULL);
    assert(R != NULL);

    R->nkern++;
    t0 = lt_bnow();
    if (lt_xfrsh(&B, rq) != LT_OK) { R->nref++; return LT_EHOLE; }
    t1 = lt_bnow();
    acc(q, t0, t1);
    emitb();
    return LT_OK;
}

/* ---- One kernel of each guest ---- */

static void ksass(const char *name)
{
    lt_xreq_t q;
    uint64_t  t0 = 0u, t1 = 0u;
    int       got = 0;

    assert(name != NULL);
    assert(M.data != NULL);

    memset(&q, 0, sizeof q);
    q.isa  = LT_ISA_SASS;
    q.tgt  = TGT;
    q.img  = &M;
    q.name = name;
    q.opt  = LT_NV_PBASE;

    if (lt_skd(&SKD, &M, name, LT_NV_PBASE) == LT_OK) {
        lt_slini(&SLW, &B, &VM, (lt_stgt_t)TGT, &SKD);
        if (lt_slgrf(&SLW, &M, name) == LT_OK) {
            t0 = lt_bnow();
            for (uint32_t f = 0; f < SLW.nfn; f++)
                dsass(SLW.fn[f].p, SLW.fn[f].size);
            t1 = lt_bnow();
            got = 1;
        }
    }
    if (front(LT_BQ_FSASS, &q) == LT_OK && got) acc(LT_BQ_DSASS, t0, t1);
}

static void kgcn(const char *name)
{
    lt_xreq_t q;
    uint64_t  t0 = 0u, t1 = 0u;
    int       got = 0;

    assert(name != NULL);
    assert(M.data != NULL);

    memset(&q, 0, sizeof q);
    q.isa  = LT_ISA_GCN;
    q.tgt  = TGT;
    q.img  = &M;
    q.name = name;

    if (lt_gkd(&GKD, &M, name) == LT_OK && GKD.size != 0u
        && (GKD.size & 3u) == 0u && GKD.code <= M.size
        && GKD.size <= M.size - GKD.code) {
        t0 = lt_bnow();
        dgcn(M.data + GKD.code, GKD.size, (lt_gtgt_t)TGT);
        t1 = lt_bnow();
        got = 1;
    }
    if (front(LT_BQ_FGCN, &q) == LT_OK && got) acc(LT_BQ_DGCN, t0, t1);
}

static void kptx(uint32_t fn)
{
    lt_xreq_t q;

    assert(fn < PM.nfn);
    assert(fn < LT_MAX_PFN);

    memset(&q, 0, sizeof q);
    q.isa  = LT_ISA_PTX;
    q.mod  = &PM;
    q.fn   = fn;
    q.name = PM.fns[fn].name;
    (void)front(LT_BQ_FPTX, &q);
}

/* ---- One file ---- */

static const char *gnam(uint32_t i)
{
    const char *s = lt_ynam(&M, &M.syms[i]);
    size_t      l = strlen(s);

    assert(i < M.nsym);
    assert(s != NULL);

    if (l < 4u || l - 3u >= sizeof NAME || strcmp(s + l - 3u, ".kd") != 0)
        return NULL;
    memcpy(NAME, s, l - 3u);
    NAME[l - 3u] = '\0';
    return NAME;
}

static void oneelf(const lt_bfil_t *f)
{
    const uint8_t *p = POOL + f->at;
    lt_stgt_t      sm;
    uint64_t       t0, t1;

    assert(f != NULL);
    assert(f->n != 0u);

    t0 = lt_bnow();
    if (lt_load(&M, p, f->n) != LT_OK) { R->nref++; return; }
    t1 = lt_bnow();
    acc(LT_BQ_LOAD, t0, t1);
    R->nfile++;

    if (M.isa == LT_ISA_SASS) {
        if (lt_stgt(&M, &sm) != LT_OK) { R->nref++; return; }
        TGT = (uint32_t)sm;
        for (uint32_t i = 0; i < lt_snkr(&M); i++) {
            const char *s = lt_sknm(&M, i);

            if (s != NULL) ksass(s);
        }
        return;
    }
    if (M.isa != LT_ISA_GCN) return;
    TGT = (uint32_t)lt_gtgt(M.eflags);
    for (uint32_t i = 0; i < M.nsym; i++) {
        const char *s = gnam(i);

        if (s != NULL) kgcn(s);
    }
}

static void oneptx(const lt_bfil_t *f)
{
    uint64_t t0, t1;

    assert(f != NULL);
    assert(f->n != 0u);

    if (f->n >= sizeof TXT) return;
    memcpy(TXT, POOL + f->at, f->n);
    TXT[f->n] = '\0';

    t0 = lt_bnow();
    if (lt_pmod(&PM, TXT, f->n) != LT_OK) { R->nref++; return; }
    t1 = lt_bnow();
    acc(LT_BQ_PARSE, t0, t1);
    R->nfile++;
    for (uint32_t i = 0; i < PM.nfn && i < LT_MAX_PFN; i++) kptx(i);
}

/* ---- One round ---- */

lt_res_t
lt_bwrun(lt_brnd_t *r)
{
    assert(r != NULL);
    assert(NFILE != 0u);

    memset(r, 0, sizeof *r);
    r->dig = 0xCBF29CE484222325ull;
    R = r;
    (void)lt_xsini(NULL, 0u);
    for (uint32_t i = 0; i < NFILE; i++) {
        lt_wclr();
        if (FILES[i].text) oneptx(&FILES[i]);
        else               oneelf(&FILES[i]);
    }
    R = NULL;
    if (r->nkern == 0u) return LT_W0(LT_W_NOWORK, LT_EBAD);
    return LT_OK;
}
