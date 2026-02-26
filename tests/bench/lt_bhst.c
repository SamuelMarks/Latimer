/*
 * lt_bhst.c — lowering one kernel and putting it through the GPU hosts.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_bhst.h"
#include "lt_xlat.h"
#include "lt_sass.h"
#include "lt_gcn.h"
#include "lt_ptx.h"
#include "lt_nv.h"
#include "lt_amd.h"
#include "lt_why.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* ---- Ceilings ---- */

#define H_VGRAN 8u
#define H_SINS  16u

/* ---- State ---- */

static uint8_t   IMG[LT_H_MAXIMG];
static char      TXT[LT_H_MAXIMG / 4u];
static uint8_t   CUB[LT_MAX_NVIMG];
static uint32_t  CLEN;

static lt_img_t  M;
static lt_pmod_t PM;
static lt_gkd_t  GKD;
static lt_skd_t  SKD;
static lt_kprm_t PR;
static lt_hor_t  OR;
static char      NAME[LT_MAX_NAME];

static lt_blk_t  BK[LT_H_NBLK];
static lt_kmod_t KM[LT_H_NSPV];
static lt_nmod_t NM;
static lt_amod_t AM;

static lt_isa_t  ISA;
static uint32_t  TGT, FN, NFEN, NBAR, NIMG;
static char      CURNM[LT_MAX_NVNAME];

/* ---- Opening whatever kind of file it is ---- */

static lt_res_t sniff(const char *path)
{
    FILE  *h = fopen(path, "rb");
    size_t n;

    assert(path != NULL);
    assert(sizeof IMG == LT_H_MAXIMG);

    if (h == NULL) return LT_ETRUNC;
    n = fread(IMG, 1u, sizeof IMG, h);
    (void)fclose(h);
    if (n == 0u) return LT_ETRUNC;
    NIMG = (uint32_t)n;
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
lt_hopen(const char *path)
{
    lt_stgt_t sm;
    lt_res_t  rc;

    assert(path != NULL);
    assert(LT_H_NBLK == 3u);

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
lt_hnk(void)
{
    assert(ISA != LT_ISA_UNK);
    assert(PM.nfn <= LT_MAX_PFN);

    if (ISA == LT_ISA_PTX)  return PM.nfn;
    if (ISA == LT_ISA_SASS) return lt_snkr(&M);
    return M.nsym;
}

const char *
lt_hnm(uint32_t i)
{
    const char *s;
    size_t      l;

    assert(i < lt_hnk());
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

/* ---- What the guest's own toolchain had already decided ---- */

static void orig(const char *nm)
{
    assert(nm != NULL);
    assert(ISA != LT_ISA_UNK);

    memset(&OR, 0, sizeof OR);
    OR.isa = (uint32_t)ISA;
    OR.tgt = TGT;
    if (ISA == LT_ISA_SASS && lt_skd(&SKD, &M, nm, LT_NV_PBASE) == LT_OK) {
        OR.bytes = SKD.size;
        OR.nins  = SKD.size / H_SINS;
        OR.smem  = SKD.smem;
        return;
    }
    if (ISA != LT_ISA_GCN || lt_gkd(&GKD, &M, nm) != LT_OK) return;
    OR.bytes = GKD.size;
    OR.smem  = GKD.groupsz;
    /* per llvm-amdgpu-usage compute_pgm_rsrc1-gfx6-gfx12-table */
    OR.nreg  = ((GKD.rsrc1 & 0x3Fu) + 1u) * H_VGRAN;
    OR.nsreg = (((GKD.rsrc1 >> 6) & 0xFu) + 1u) * H_VGRAN;
}

static lt_res_t shape(const char *nm)
{
    assert(nm != NULL);
    assert(ISA != LT_ISA_UNK);

    memset(&PR, 0, sizeof PR);
    if (ISA == LT_ISA_SASS) return lt_sshp(&PR, &M, nm, LT_NV_PBASE);
    if (ISA == LT_ISA_GCN)  return lt_gprm(&PR, &M, nm);
    return LT_OK;
}

/* ---- The fences a barrier's lowering put either side of it ---- */

static int isfen(const lt_bin_t *n, uint32_t ord)
{
    assert(n != NULL);
    assert(ord < (uint32_t)LT_MO_COUNT);

    return n->op == (uint8_t)LT_IR_FENCE && LT_MORD(n->imm) == ord
        && LT_MSCP(n->imm) == (uint32_t)LT_MS_GROUP;
}

static uint32_t MAP[LT_MAX_BINS + 1u];

static void strip(void)
{
    const lt_blk_t *s = &BK[LT_H_FULL];
    lt_blk_t       *d = &BK[LT_H_BARE];

    assert(s->nins <= LT_MAX_BINS);
    assert(d != s);

    memcpy(d, s, sizeof *d);
    d->nins  = 0u;
    d->nterm = 0u;
    NFEN = 0u;
    NBAR = 0u;
    for (uint32_t i = 0; i < s->nins; i++) {
        int drop = 0;

        MAP[i] = d->nins;
        if (s->ins[i].op == (uint8_t)LT_IR_BAR) NBAR++;
        if (i + 1u < s->nins && s->ins[i + 1u].op == (uint8_t)LT_IR_BAR
            && isfen(&s->ins[i], (uint32_t)LT_MO_RELEASE)) drop = 1;
        if (i != 0u && s->ins[i - 1u].op == (uint8_t)LT_IR_BAR
            && isfen(&s->ins[i], (uint32_t)LT_MO_ACQUIRE)) drop = 1;
        if (drop != 0) { NFEN++; continue; }
        if ((lt_ir_ops[s->ins[i].op].flags & LT_IF_TERM) != 0u) d->nterm++;
        d->ins[d->nins++] = s->ins[i];
    }
    MAP[s->nins] = d->nins;
    for (uint32_t k = 0; k < d->nlbl && k < LT_MAX_BLBL; k++) {
        int32_t at = s->lbl[k].at;

        if (at >= 0 && (uint32_t)at <= s->nins)
            d->lbl[k].at = (int32_t)MAP[(uint32_t)at];
    }
}

lt_res_t
lt_hlow(const char *nm)
{
    lt_xreq_t q;
    lt_res_t  rc;

    assert(nm != NULL);
    assert(ISA != LT_ISA_UNK);

    if (ISA == LT_ISA_PTX) {
        FN = LT_MAX_PFN;
        for (uint32_t i = 0; i < PM.nfn && i < LT_MAX_PFN; i++)
            if (strcmp(PM.fns[i].name, nm) == 0) FN = i;
        if (FN >= LT_MAX_PFN) return LT_W1(LT_W_NOFUNC, LT_EBAD, nm);
    }
    memset(&q, 0, sizeof q);
    q.isa  = ISA;
    q.tgt  = TGT;
    q.img  = (ISA == LT_ISA_PTX) ? NULL : &M;
    q.mod  = (ISA == LT_ISA_PTX) ? &PM : NULL;
    q.fn   = FN;
    q.name = nm;
    if (ISA == LT_ISA_SASS) q.opt = LT_NV_PBASE;
    (void)snprintf(CURNM, sizeof CURNM, "%s", nm);
    rc = lt_xfrsh(&BK[LT_H_FULL], &q);
    if (rc != LT_OK) return rc;
    orig(nm);
    rc = shape(nm);
    if (rc != LT_OK) return rc;
    strip();
    return LT_OK;
}

uint32_t lt_hnfen(void)
{
    assert(NFEN <= LT_MAX_BINS);
    assert(NBAR <= LT_MAX_BINS);

    return NFEN;
}

uint32_t lt_hnbar(void)
{
    assert(NBAR <= LT_MAX_BINS);
    assert(NFEN <= LT_MAX_BINS);

    return NBAR;
}

uint32_t
lt_hwave(void)
{
    assert(BK[LT_H_FULL].wave <= 64u);
    assert(LT_H_FULL < LT_H_NBLK);

    return BK[LT_H_FULL].wave != 0u ? BK[LT_H_FULL].wave : 32u;
}

const lt_hor_t *
lt_horig(void)
{
    assert(OR.isa < (uint32_t)LT_ISA_COUNT);
    assert(OR.bytes <= LT_H_MAXIMG);

    return &OR;
}

const lt_kprm_t *
lt_hprm(void)
{
    assert(PR.n <= LT_MAX_KPRM);
    assert(PR.size <= LT_H_MAXIMG);

    return &PR;
}

/* ---- Padding with empty blocks, so a block boundary has a price ---- */

static uint32_t lastx(const lt_blk_t *d)
{
    uint32_t at = d->nins;

    assert(d != NULL);
    assert(d->nins <= LT_MAX_BINS);

    for (uint32_t i = 0; i < d->nins; i++)
        if (d->ins[i].op == (uint8_t)LT_IR_EXIT
            || d->ins[i].op == (uint8_t)LT_IR_RET) at = i;
    return at;
}

lt_res_t
lt_hpad(uint32_t src, uint32_t k)
{
    lt_blk_t *d = &BK[LT_H_WORK];
    char      nb[LT_MAX_VNAME];
    uint32_t  at, l0 = 0u;

    assert(src < LT_H_NBLK && src != LT_H_WORK);
    assert(k <= LT_H_MAXPAD);

    memcpy(d, &BK[src], sizeof *d);
    if (k == 0u) return LT_OK;
    at = (lastx(d) < d->nins) ? 0u : d->nins;
    if (at >= d->nins || d->nins + k > LT_MAX_BINS) return LT_EBAD;
    for (uint32_t j = 0; j < k; j++) {
        int32_t l;

        (void)snprintf(nb, sizeof nb, "ltpad%u", j);
        l = lt_bget(d, nb, (uint32_t)strlen(nb));
        if (l == LT_L_NONE) return LT_EFULL;
        if (j == 0u) l0 = (uint32_t)l;
    }
    for (uint32_t i = 0; i < d->nlbl - k; i++)
        if (d->lbl[i].at >= (int32_t)at) d->lbl[i].at += (int32_t)k;
    memmove(&d->ins[at + k], &d->ins[at],
            (size_t)(d->nins - at) * sizeof d->ins[0]);
    for (uint32_t j = 0; j < k; j++) {
        lt_bin_t *n = &d->ins[at + j];

        memset(n, 0, sizeof *n);
        n->op = (uint8_t)LT_IR_BR;
        n->ty = (uint8_t)LT_IT_NONE;
        n->na = 1u;
        n->a[0] = (int32_t)(l0 + j);
        for (uint32_t q = 1; q < LT_MAX_LARG; q++) n->a[q] = LT_V_NONE;
        d->lbl[l0 + j].at = (int32_t)(at + j + 1u);
    }
    d->nins  += k;
    d->nterm += k;
    return lt_bfix(d);
}

lt_res_t
lt_hnull(void)
{
    lt_blk_t *d = &BK[LT_H_WORK];

    assert(LT_H_WORK < LT_H_NBLK);
    assert(d != NULL);

    lt_bini(d);
    return lt_bemit(d, (uint32_t)LT_IR_EXIT, (uint32_t)LT_IT_NONE, NULL, 0u,
                    0, 0u);
}

/* ---- The three GPU hosts ---- */

lt_res_t
lt_hnv(uint32_t w, lt_hem_t *e)
{
    lt_res_t rc;

    assert(w < LT_H_NBLK && e != NULL);
    assert(BK[w].nins != 0u);

    memset(e, 0, sizeof *e);
    lt_nini(&NM, CURNM, 1u);
    rc = lt_nemit(&NM, &BK[w]);
    if (rc != LT_OK) return rc;
    CLEN = 0u;
    rc = lt_nvcub(CUB, (uint32_t)sizeof CUB, &CLEN, &NM.k, NM.code, NM.clen);
    if (rc != LT_OK) return rc;
    e->nreg  = NM.k.nreg;
    e->bytes = NM.clen;
    e->nins  = NM.clen / H_SINS;
    return LT_OK;
}

lt_res_t
lt_hamd(uint32_t t11, uint32_t w, lt_hem_t *e)
{
    lt_res_t rc;

    assert(w < LT_H_NBLK && e != NULL);
    assert(t11 == 0u || t11 == 1u);

    memset(e, 0, sizeof *e);
    lt_aini(&AM, t11 != 0u ? LT_G_GFX1100 : LT_G_GFX942);
    rc = lt_aemit(&AM, &BK[w]);
    if (rc != LT_OK) return rc;
    if (AM.nerr != 0u) return LT_EHOLE;
    e->nreg  = AM.nvgpr;
    e->nsreg = AM.nsgpr;
    e->bytes = AM.clen;
    return LT_OK;
}

lt_res_t
lt_hspv(uint32_t sl, uint32_t w, uint32_t lanes, lt_hem_t *e)
{
    uint32_t lsz[3];
    lt_res_t rc;

    assert(sl < LT_H_NSPV && w < LT_H_NBLK);
    assert(e != NULL && lanes != 0u);

    memset(e, 0, sizeof *e);
    lsz[0] = lanes;
    lsz[1] = 1u;
    lsz[2] = 1u;
    lt_kini(&KM[sl]);
    rc = lt_kemit(&KM[sl], &BK[w], lsz);
    if (rc != LT_OK) return rc;
    if (KM[sl].nerr != 0u) return LT_EHOLE;
    e->bytes = KM[sl].nword * 4u;
    e->nseg  = KM[sl].nseg;
    e->flow  = KM[sl].sflow;
    e->why   = KM[sl].sfwhy;
    return LT_OK;
}

const uint8_t *
lt_hcub(uint32_t *len)
{
    assert(len != NULL);
    assert(CLEN <= sizeof CUB);

    *len = CLEN;
    return CUB;
}

const uint8_t *
lt_himg(uint32_t *len)
{
    assert(len != NULL);
    assert(NIMG <= sizeof IMG);

    *len = NIMG;
    return IMG;
}

const lt_kmod_t *
lt_hspm(uint32_t sl)
{
    assert(sl < LT_H_NSPV);
    assert(KM[sl].nword <= LT_MAX_SWORD);

    return &KM[sl];
}

const lt_blk_t *
lt_hblk(uint32_t w)
{
    assert(w < LT_H_NBLK);
    assert(BK[w].nins <= LT_MAX_BINS);

    return &BK[w];
}
