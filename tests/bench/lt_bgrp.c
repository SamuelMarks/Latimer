/*
 * lt_bgrp.c — every kernel through the GPU hosts, and then onto the cards.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_bgrp.h"
#include "lt_bgpu.h"
#include "lt_bhst.h"
#include "lt_bclk.h"
#include "lt_prm.h"
#include "lt_why.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

/* ---- Ceilings ---- */

#define R_LINE  512u
#define R_NAME  176u
#define R_WARM  200u
#define R_FIRE  4u
#define R_GRID  LT_R_GRID
#define R_SORT  LT_R_MAXK

/* ---- A quantity measured twice, once each way ---- */

typedef struct {
    uint32_t a[LT_R_MAXK];
    uint32_t b[LT_R_MAXK];
    uint32_t n;
    uint32_t up;
    uint32_t dn;
} pair_t;

static pair_t NVREG, NVBYT, AMREG, AMBYT;
static pair_t FENNV, FEN42, FEN11, FENSP;
static pair_t SPSEG;

static uint32_t NKERN, NLOW, NNV, NA42, NA11, NSPV, NBAR, NFEN, NREGOK, NREGNO;
static uint32_t SPWHY[LT_SF_COUNT];
static uint32_t SORT[R_SORT];

static uint8_t SEED[LT_G_SCRAT];
static uint8_t GOT1[LT_G_SCRAT];
static uint8_t GOT2[LT_G_SCRAT];
static uint8_t PBLK[LT_G_PRM];
static uint8_t CBLK[8];

/* ---- Order statistics over whole numbers ---- */

static void padd(pair_t *p, uint32_t a, uint32_t b)
{
    assert(p != NULL);
    assert(p->n <= LT_R_MAXK);

    if (p->n >= LT_R_MAXK) return;
    p->a[p->n] = a;
    p->b[p->n] = b;
    p->n++;
    if (b > a) p->up++;
    if (b < a) p->dn++;
}

static uint32_t med(const uint32_t *v, uint32_t n)
{
    assert(v != NULL);
    assert(n <= R_SORT);

    if (n == 0u) return 0u;
    for (uint32_t i = 0; i < n; i++) SORT[i] = v[i];
    for (uint32_t i = 1; i < n; i++) {
        uint32_t x = SORT[i];
        uint32_t j = i;

        while (j > 0u && SORT[j - 1u] > x) { SORT[j] = SORT[j - 1u]; j--; }
        SORT[j] = x;
    }
    return SORT[n / 2u];
}

static void prow(const char *lbl, const pair_t *p)
{
    uint32_t ma, mb;
    double   sa = 0.0, sb = 0.0;

    assert(lbl != NULL && p != NULL);
    assert(p->n <= LT_R_MAXK);

    if (p->n == 0u) {
        (void)printf("    %-26s unmeasured, nothing of that shape got through\n",
                     lbl);
        return;
    }
    ma = med(p->a, p->n);
    mb = med(p->b, p->n);
    for (uint32_t i = 0; i < p->n; i++) { sa += p->a[i]; sb += p->b[i]; }
    (void)printf("    %-26s %5u %9u %9u %+9d %8.2fx %6u %5u %6u\n", lbl, p->n,
                 ma, mb, (int)mb - (int)ma, sa > 0.0 ? sb / sa : 0.0,
                 p->up, p->n - p->up - p->dn, p->dn);
}

static void phdr(const char *what)
{
    assert(what != NULL);
    assert(NKERN <= LT_R_MAXK);

    (void)printf("\n  %s\n", what);
    (void)printf("    %-26s %5s %9s %9s %9s %9s %6s %5s %6s\n", "quantity",
                 "n", "original", "emitted", "median", "sum", "worse",
                 "same", "better");
}

/* ---- One kernel, emitted for every GPU host ---- */

static void emits(void)
{
    lt_hem_t f, b;

    assert(NKERN <= LT_R_MAXK);
    assert(NLOW <= NKERN);

    if (lt_hnv(LT_H_FULL, &f) == LT_OK) {
        NNV++;
        padd(&NVBYT, lt_horig()->bytes, f.bytes);
        if (lt_hnfen() != 0u && lt_hnv(LT_H_BARE, &b) == LT_OK)
            padd(&FENNV, b.bytes, f.bytes);
    }
    if (lt_hamd(0u, LT_H_FULL, &f) == LT_OK) {
        NA42++;
        if (lt_hnfen() != 0u && lt_hamd(0u, LT_H_BARE, &b) == LT_OK)
            padd(&FEN42, b.bytes, f.bytes);
    }
    if (lt_hamd(1u, LT_H_FULL, &f) == LT_OK) {
        NA11++;
        if (lt_horig()->isa == (uint32_t)LT_ISA_GCN && lt_horig()->nreg != 0u) {
            padd(&AMREG, lt_horig()->nreg, f.nreg);
            padd(&AMBYT, lt_horig()->bytes, f.bytes);
        }
        if (lt_hnfen() != 0u && lt_hamd(1u, LT_H_BARE, &b) == LT_OK)
            padd(&FEN11, b.bytes, f.bytes);
    }
    if (lt_hspv(0u, LT_H_FULL, LT_R_LANES, &f) != LT_OK) return;
    NSPV++;
    padd(&SPSEG, 1u, f.nseg);
    if (f.flow != 0u) SPWHY[LT_SF_OK]++;
    else if (f.why < (uint32_t)LT_SF_COUNT) SPWHY[f.why]++;
    if (lt_hnfen() != 0u && lt_hspv(1u, LT_H_BARE, LT_R_LANES, &b) == LT_OK)
        padd(&FENSP, b.bytes, f.bytes);
}

/* ---- What the driver says each of the two images costs ---- */

static void cregs(const char *nm)
{
    const uint8_t *img;
    uint32_t       n = 0u, o, e;
    lt_hem_t       f;

    assert(nm != NULL);
    assert(NKERN <= LT_R_MAXK);

    if (lt_horig()->isa != (uint32_t)LT_ISA_SASS) return;
    img = lt_himg(&n);
    if (n == 0u || lt_gcmod(LT_G_ORIG, img, nm) != LT_OK) return;
    o = lt_gcreg(LT_G_ORIG);
    if (lt_hnv(LT_H_FULL, &f) != LT_OK) return;
    img = lt_hcub(&n);
    if (n == 0u || lt_gcmod(LT_G_OURS, img, nm) != LT_OK) return;
    e = lt_gcreg(LT_G_OURS);
    if (e == f.nreg) NREGOK++;
    else             NREGNO++;
    if (o != 0u && e != 0u) padd(&NVREG, o, e);
}

static void one(const char *nm, uint32_t card, uint32_t verb)
{
    lt_res_t rc;

    assert(nm != NULL);
    assert(card == 0u || card == 1u);

    NKERN++;
    rc = lt_hlow(nm);
    if (rc != LT_OK) {
        if (verb != 0u) (void)printf("    %-40s refused by the front end\n", nm);
        return;
    }
    NLOW++;
    NBAR += lt_hnbar();
    NFEN += lt_hnfen();
    emits();
    if (card != 0u) cregs(nm);
}

/* ---- The first pass, which never launches and so cannot fault ---- */

lt_res_t
lt_grsta(const char *lst, uint32_t verb)
{
    FILE    *h = fopen(lst, "r");
    char     ln[R_LINE];
    uint32_t card = 0u;
    uint32_t nf = 0u;

    assert(lst != NULL);
    assert(verb == 0u || verb == 1u);

    if (h == NULL) return LT_W1(LT_W_NOWORK, LT_ETRUNC, lst);
    card = (lt_gcini() == LT_OK) ? 1u : 0u;
    while (nf < LT_R_MAXK && fgets(ln, (int)sizeof ln, h) != NULL) {
        size_t k = strcspn(ln, "\r\n");

        ln[k] = '\0';
        if (k == 0u || lt_hopen(ln) != LT_OK) continue;
        nf++;
        for (uint32_t i = 0; i < lt_hnk() && i < LT_R_MAXK; i++) {
            const char *nm = lt_hnm(i);

            if (nm != NULL && nm[0] != '\0') one(nm, card, verb);
        }
    }
    (void)fclose(h);
    (void)printf("\n  %u files, %u kernels, %u lowered, %u barriers carrying "
                 "%u fences\n", nf, NKERN, NLOW, NBAR, NFEN);
    (void)printf("  emitted: %u for nv, %u for gfx942, %u for gfx1100, %u for "
                 "SPIR-V\n", NNV, NA42, NA11, NSPV);
    (void)printf("  the card is %s\n", card != 0u ? lt_gcnam()
                 : "not here, so no original register count was read");
    return LT_OK;
}

/* per probe obj/bench/nvreg.txt */
#define R_ARFILE 82u
#define R_ATHRD  39u

static void occup(void)
{
    uint32_t rf = lt_gcatt(R_ARFILE);
    uint32_t th = lt_gcatt(R_ATHRD);
    uint32_t cliff, lost = 0u;

    assert(NVREG.n <= LT_R_MAXK);
    assert(NREGOK <= LT_R_MAXK);

    if (rf == 0u || th == 0u) {
        (void)printf("    the card would not say how big its register file "
                     "is, so what those\n    registers cost in occupancy is "
                     "unmeasured\n");
        return;
    }
    cliff = rf / th;
    for (uint32_t i = 0; i < NVREG.n; i++) if (NVREG.b[i] > cliff) lost++;
    (void)printf("    %u registers a thread still fills the %u the part holds "
                 "out of a file of\n    %u, and %u of %u emitted kernels are "
                 "over that\n", cliff, th, rf, lost, NVREG.n);
}

static void jrnl(void)
{
    FILE *h = fopen("obj/bench/nvreg.txt", "w");

    assert(NREGOK <= LT_R_MAXK);
    assert(NREGNO <= LT_R_MAXK);

    if (h == NULL) return;
    (void)fprintf(h, "cuFuncGetAttribute attribute 4 against the register "
                     "count the cubin was written with\n");
    (void)fprintf(h, "device %s\n", lt_gcnam());
    (void)fprintf(h, "agreed %u disagreed %u\n", NREGOK, NREGNO);
    for (uint32_t i = 0; i < NVREG.n; i++)
        (void)fprintf(h, "%u %u\n", NVREG.a[i], NVREG.b[i]);
    (void)fclose(h);
}

void
lt_grhdr(void)
{
    assert(NKERN <= LT_R_MAXK);
    assert(NLOW <= NKERN);

    phdr("registers and instruction bytes, the guest's own against Latimer's");
    prow("nv registers", &NVREG);
    prow("nv code bytes", &NVBYT);
    prow("gfx1100 VGPRs", &AMREG);
    prow("gfx1100 code bytes", &AMBYT);
    jrnl();
    (void)printf("\n    %u emitted cubins carry the register count the "
                 "allocator settled on and\n    %u do not, which is what says "
                 "attribute 4 is the register count\n", NREGOK, NREGNO);
    occup();

    phdr("the fences a barrier's lowering adds, in emitted bytes");
    prow("nv, MEMBAR.CTA a fence", &FENNV);
    prow("gfx942, fen is scope-blind", &FEN42);
    prow("gfx1100, fen is scope-blind", &FEN11);
    prow("SPIR-V, OpMemoryBarrier", &FENSP);

    phdr("SPIR-V, how many switch cases a kernel becomes");
    prow("segments", &SPSEG);

    (void)printf("\n  which control flow each kernel got, of %u emitted\n",
                 NSPV);
    (void)printf("    %6u  %s\n", SPWHY[LT_SF_OK], lt_kfnm(LT_SF_OK));
    for (uint32_t w = 1u; w < (uint32_t)LT_SF_COUNT; w++)
        if (SPWHY[w] != 0u)
            (void)printf("    %6u  the state machine, %s\n", SPWHY[w],
                         lt_kfnm(w));
}

/* ---- The second pass, which launches, so it runs one kernel to a process ---- */

static char KNM[R_NAME];

static lt_res_t nogo(const char *step)
{
    assert(step != NULL);
    assert(KNM[R_NAME - 1u] == 0);

    (void)fprintf(stderr, "ltbench: %s is unmeasured, %s\n", KNM, step);
    lt_wdump(stderr);
    lt_wclr();
    return LT_EHOLE;
}

static void fill(void)
{
    assert(LT_G_HEAD < LT_G_SCRAT);
    assert(sizeof SEED == LT_G_SCRAT);

    for (uint32_t i = 0; i < LT_G_SCRAT; i++) SEED[i] = (uint8_t)(i * 7u + 3u);
}

static void trec(FILE *o, const char *q, uint32_t arm, double v)
{
    assert(o != NULL && q != NULL);
    assert(arm < 2u);

    if (v <= 0.0) return;
    (void)fprintf(o, "%c\t%s %.60s\t%.3f\n", arm != 0u ? 'B' : 'A', q, KNM, v);
}

static lt_res_t prep(void)
{
    const lt_kprm_t *p = lt_hprm();
    uint32_t         used = 0u;
    uint32_t         gap;
    uint64_t         d;

    assert(p != NULL);
    assert(LT_G_HEAD < LT_G_SCRAT);

    gap = lt_kgap(p, LT_G_SCRAT - LT_G_HEAD);
    if (gap == 0u) return LT_EFULL;
    memset(PBLK, 0, sizeof PBLK);
    if (lt_kfill(PBLK, (uint32_t)sizeof PBLK, &used, p, lt_gcscr(), gap)
        != LT_OK) return LT_EBAD;
    d = lt_gcprm();
    memcpy(CBLK, &d, sizeof d);
    return LT_OK;
}

static lt_res_t load1(uint32_t slot, uint32_t w)
{
    const uint8_t *cub;
    uint32_t       n = 0u;
    lt_hem_t       e;

    assert(slot < LT_G_NSLOT);
    assert(w < LT_H_NBLK);

    if (lt_hnv(w, &e) != LT_OK) return LT_EHOLE;
    cub = lt_hcub(&n);
    if (n == 0u) return LT_EBAD;
    return lt_gcmod(slot, cub, KNM);
}

static lt_res_t cfire(uint32_t slot, uint32_t rp, uint32_t grid, double *ns)
{
    assert(slot < LT_G_NSLOT && ns != NULL);
    assert(rp != 0u);

    return lt_gcgo(slot, slot == LT_G_ORIG ? (const void *)PBLK
                                           : (const void *)CBLK,
                   slot == LT_G_ORIG ? lt_hprm()->size : (uint32_t)sizeof CBLK,
                   grid, LT_R_LANES, lt_horig()->smem, rp, ns);
}

static lt_res_t cwarm(uint32_t slot)
{
    double ns = 0.0;

    assert(slot < LT_G_NSLOT);
    assert(R_WARM != 0u);

    if (lt_gcput(SEED, PBLK, (uint32_t)sizeof PBLK) != LT_OK) return LT_EBAD;
    return cfire(slot, R_WARM, R_GRID, &ns);
}

static uint32_t LANES = LT_R_LANES;

static lt_res_t cdig(uint32_t slot, uint8_t *out)
{
    double ns = 0.0;

    assert(slot < LT_G_NSLOT && out != NULL);
    assert(LANES != 0u);

    if (lt_gcput(SEED, PBLK, (uint32_t)sizeof PBLK) != LT_OK) return LT_EBAD;
    if (cfire(slot, 1u, R_GRID, &ns) != LT_OK) return LT_EBAD;
    return lt_gcget(out);
}

static uint32_t agree(uint32_t orig)
{
    assert(orig == 0u || orig == 1u);
    assert(sizeof GOT1 == sizeof GOT2);

    if (orig == 0u) return 0u;
    if (cdig(LT_G_ORIG, GOT1) != LT_OK) return 0u;
    if (cdig(LT_G_ORIG, GOT2) != LT_OK) return 0u;
    if (memcmp(GOT1, GOT2, sizeof GOT1) != 0) {
        (void)LT_W1(LT_W_GPUWOBB, LT_EBAD, KNM);
        return 0u;
    }
    if (cdig(LT_G_OURS, GOT2) != LT_OK) return 0u;
    return memcmp(GOT1, GOT2, sizeof GOT1) == 0 ? 1u : 2u;
}

static void crnd(FILE *o, uint32_t arm, uint32_t rp, uint32_t have)
{
    double nul = 0.0, o1 = 0.0, o2 = 0.0, us = 0.0, ba = 0.0, pa = 0.0;

    assert(o != NULL);
    assert(arm < 2u && rp != 0u);

    if (cfire(LT_G_NULL, rp, R_GRID, &nul) != LT_OK) {
        (void)nogo("the card refused the empty kernel");
        return;
    }
    if (arm == 0u && (have & 1u) != 0u)
        (void)cfire(LT_G_ORIG, rp, R_GRID, &o1);
    if (cfire(LT_G_OURS, rp, R_GRID, &us) != LT_OK) {
        (void)nogo("the card refused the SASS Latimer emitted");
        return;
    }
    if (arm != 0u && (have & 1u) != 0u)
        (void)cfire(LT_G_ORIG, rp, R_GRID, &o1);
    if ((have & 1u) != 0u) (void)cfire(LT_G_ORIG, rp, R_GRID, &o2);
    if ((have & 2u) != 0u) (void)cfire(LT_G_BARE, rp, R_GRID, &ba);
    if ((have & 4u) != 0u) (void)cfire(LT_G_PADD, rp, R_GRID, &pa);

    trec(o, "nvnull", 0u, nul);
    if (o1 > 0.0) { trec(o, "nv", 0u, o1); trec(o, "nv", 1u, us); }
    if (o2 > 0.0) { trec(o, "nvnoise", 0u, o1); trec(o, "nvnoise", 1u, o2); }
    if (ba > 0.0) { trec(o, "nvfen", 0u, ba); trec(o, "nvfen", 1u, us); }
    if (pa > 0.0) { trec(o, "nvpad", 0u, us); trec(o, "nvpad", 1u, pa); }
}

static const char VBAD[] = "the Vulkan device would not run it again";
static const char VPAD[] = "the Vulkan device would not run the padded one";

static lt_res_t vwarm(uint32_t sl, uint32_t rp, double *ns)
{
    double junk = 0.0;

    assert(sl < LT_H_NSPV && ns != NULL);
    assert(rp != 0u);

    if (lt_gvgo(lt_hspm(sl), R_GRID, 1u, &junk) != LT_OK) return LT_EBAD;
    return lt_gvgo(lt_hspm(sl), R_GRID, rp, ns);
}

static void vrnd(FILE *o, uint32_t arm, uint32_t rp)
{
    double a = 0.0, b = 0.0, c = 0.0;

    assert(o != NULL);
    assert(arm < 2u && rp != 0u);

    if (arm == 0u && vwarm(0u, rp, &a) != LT_OK) { (void)nogo(VBAD); return; }
    if (vwarm(1u, rp, &b) != LT_OK) { (void)nogo(VPAD); return; }
    if (arm != 0u && vwarm(0u, rp, &a) != LT_OK) { (void)nogo(VBAD); return; }
    if (vwarm(0u, rp, &c) != LT_OK) { (void)nogo(VBAD); return; }
    trec(o, "spvpad", 0u, a);
    trec(o, "spvpad", 1u, b);
    trec(o, "spvnoise", 0u, a);
    trec(o, "spvnoise", 1u, c);
}

/* ---- One kernel, warmed and then timed on whatever is here ---- */

static uint32_t setup(uint32_t *have)
{
    lt_hem_t e;
    uint32_t got = 0u;

    assert(have != NULL);
    assert(LANES != 0u);

    *have = 0u;
    if (load1(LT_G_OURS, LT_H_FULL) != LT_OK) {
        (void)nogo("the nv host would not emit it");
        return 0u;
    }
    got = 1u;
    if (lt_hnfen() != 0u && load1(LT_G_BARE, LT_H_BARE) == LT_OK) *have |= 2u;
    if (lt_hpad(LT_H_FULL, LT_R_PAD) != LT_OK) (void)nogo("it will not pad");
    else {
        if (load1(LT_G_PADD, LT_H_WORK) == LT_OK) *have |= 4u;
        else (void)nogo("the padded block would not emit");
        if (lt_hspv(1u, LT_H_WORK, LANES, &e) != LT_OK)
            (void)nogo("SPIR-V refused the padded block");
    }
    if (lt_hnull() != LT_OK || load1(LT_G_NULL, LT_H_WORK) != LT_OK) {
        (void)nogo("an empty kernel would not emit");
        return 0u;
    }
    if (lt_hspv(0u, LT_H_FULL, LANES, &e) != LT_OK)
        (void)nogo("SPIR-V refused it");
    return got;
}

static void card(FILE *o, uint32_t reps, uint32_t rp)
{
    uint32_t have = 0u;
    uint32_t n = 0u;
    uint32_t ok;

    assert(o != NULL);
    assert(reps != 0u && rp != 0u);

    if (lt_gcini() != LT_OK) { (void)nogo("no card answered"); return; }
    if (prep() != LT_OK) { (void)nogo("the parameter block would not fill");
                           return; }
    if (setup(&have) == 0u) return;
    if (lt_horig()->isa == (uint32_t)LT_ISA_SASS
        && lt_gcmod(LT_G_ORIG, lt_himg(&n), KNM) == LT_OK && n != 0u)
        have |= 1u;
    (void)cwarm(LT_G_OURS);
    (void)cwarm(LT_G_NULL);
    if ((have & 1u) != 0u) (void)cwarm(LT_G_ORIG);
    ok = agree((have & 1u) != 0u ? 1u : 0u);
    (void)fprintf(o, "A\t#%s %.60s\t1\n",
                  ok == 1u ? "nvagree" : (ok == 2u ? "nvdiffer" : "nvunseen"),
                  KNM);
    for (uint32_t r = 0; r < reps * 2u; r++)
        crnd(o, ((r + 1u) >> 1) & 1u, rp, have);
}

static void vulk(FILE *o, uint32_t reps, uint32_t rp)
{
    double one = 0.0;

    assert(o != NULL);
    assert(reps != 0u && rp != 0u);

    if (lt_gvini() != LT_OK) {
        (void)nogo("no Vulkan device answered");
        return;
    }
    if (lt_gvset(lt_hprm(), SEED) != LT_OK) {
        (void)nogo("its buffers would not bind");
        return;
    }
    if (lt_gvgo(lt_hspm(0u), R_GRID, 1u, &one) != LT_OK) {
        (void)nogo("the Vulkan dispatch refused");
        return;
    }
    for (uint32_t r = 0; r < reps * 2u; r++)
        vrnd(o, ((r + 1u) >> 1) & 1u, rp);
}

lt_res_t
lt_grone(const char *path, uint32_t k, uint32_t rp, FILE *out)
{
    const char *nm;

    assert(path != NULL && out != NULL);
    assert(rp >= 2u);

    if (lt_hopen(path) != LT_OK) return LT_ETRUNC;
    if (k >= lt_hnk()) return LT_EBAD;
    nm = lt_hnm(k);
    if (nm == NULL || nm[0] == '\0') return LT_EBAD;
    (void)snprintf(KNM, sizeof KNM, "%s", nm);
    if (lt_hlow(nm) != LT_OK) return LT_EHOLE;
    LANES = lt_hwave();
    fill();
    card(out, rp, R_FIRE);
    vulk(out, rp, R_FIRE);
    return LT_OK;
}
