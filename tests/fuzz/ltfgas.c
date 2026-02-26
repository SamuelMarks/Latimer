/*
 * ltfgas.c — the AMDGCN front end fuzzed from its own tables.
 *
 * A word built from a table entry, and then the decode, the text, the
 * bytes and Lingua that follow from it.
 *
 * (c) 2026 Zane Hambly.
 */

#include "ltfz.h"
#include "lt_gas.h"
#include "lt_why.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* ---- Ceilings ---- */

#define FG_NEAR  0x100000u

/* ---- The sweep over entry and target ---- */

static int16_t  GRUL[FG_ENT];
static uint16_t PENT[FG_PAIR];
static uint8_t  PTGT[FG_PAIR];
static uint32_t NPAIR;
static uint32_t PSTEP;
static int      READY;

static uint32_t gcd(uint32_t a, uint32_t b)
{
    assert(a > 0u);
    assert(b > 0u);

    for (uint32_t k = 0; k < 64u && b != 0u; k++) {
        uint32_t t = a % b;

        a = b;
        b = t;
    }
    return a;
}

static void pairs(void)
{
    uint32_t n = 0u;

    assert(lt_gcn_insn > 0u && lt_gcn_insn <= FG_ENT);
    assert(lt_gcn_fmtn > 0u && lt_gcn_fmtn <= FG_FMTR);
    assert(lt_gcn_lrulen > 0u && lt_gcn_lrulen <= FG_RUL);

    if (READY != 0) return;
    for (uint32_t k = 0; k < lt_gcn_insn; k++) {
        const lt_gi_t *e = &lt_gcn_ins[k];

        for (uint32_t t = e->lo; t <= e->hi && n < FG_PAIR; t++) {
            PENT[n] = (uint16_t)k;
            PTGT[n] = (uint8_t)t;
            n++;
        }
    }
    for (uint32_t k = 0; k < lt_gcn_insn && k < FG_ENT; k++) {
        GRUL[k] = -1;
        for (uint32_t j = 0; j < lt_gcn_lrulen && GRUL[k] < 0; j++)
            if (lt_gcn_lrule[j].wop != LT_LW_NONE
                && strcmp(lt_gcn_lrule[j].base, lt_gcn_ins[k].mnem) == 0)
                GRUL[k] = (int16_t)j;
    }
    NPAIR = n;
    PSTEP = n / 3u + 1u;
    for (uint32_t k = 0; k < n && gcd(NPAIR, PSTEP) != 1u; k++) PSTEP++;
    READY = 1;
}

uint32_t
fg_np(void)
{
    pairs();
    assert(NPAIR > 0u);
    assert(PSTEP > 0u);

    return NPAIR;
}

/* ---- Bits ---- */

static uint64_t nxt(uint64_t *s)
{
    assert(s != NULL);
    assert(sizeof *s == 8u);

    *s = *s * 6364136223846793005ull + 1442695040888963407ull;
    return *s >> 17;
}

static void bits(uint32_t *w, uint32_t hi, uint32_t lo, uint32_t v)
{
    assert(w != NULL);
    assert(hi >= lo && hi < LT_MAX_GWORD * 32u);

    for (uint32_t b = lo; b <= hi; b++) {
        w[b / 32u] &= ~(1u << (b % 32u));
        w[b / 32u] |= ((v >> (b - lo)) & 1u) << (b % 32u);
    }
}

/* ---- Values a rule is likely to be looking for ---- */

static const uint16_t ODD[12] = { 0u, 1u, 106u, 126u, 127u, 128u, 129u, 130u,
                                  131u, 132u, 193u, 255u };

static void put1(uint32_t *w, const lt_gfmt_t *f, uint32_t fid, uint32_t v)
{
    assert(w != NULL && f != NULL);
    assert(fid < (uint32_t)LT_GF_COUNT);

    for (uint32_t k = 0; k < f->nfld; k++) {
        const lt_gfld_t *x = &lt_gcn_fld[f->fbase + k];
        uint32_t         b = (uint32_t)(x->hi - x->lo + 1u);

        if (x->id != (uint8_t)fid || x->id == (uint8_t)LT_GF_OP) continue;
        bits(w, x->hi, x->lo, (b < 32u) ? (v & ((1u << b) - 1u)) : v);
        return;
    }
}

static void spice(uint32_t *w, const lt_gfmt_t *f, uint64_t *s)
{
    uint32_t all = (uint32_t)nxt(s) & 1u;

    assert(w != NULL && f != NULL);
    assert(f->nfld > 0u);

    for (uint32_t k = 0; k < f->nfld; k++) {
        const lt_gfld_t *x = &lt_gcn_fld[f->fbase + k];

        if (x->id >= LT_GF_COUNT) continue;
        if (all == 0u && (nxt(s) & 3u) != 0u) continue;
        put1(w, f, x->id, ODD[nxt(s) % 12u]);
    }
}

static void guard(uint32_t *w, const lt_gfmt_t *f, uint32_t ent)
{
    const lt_lrule_t *r;

    assert(w != NULL && f != NULL);
    assert(ent < FG_ENT);

    if (GRUL[ent] < 0) return;
    r = &lt_gcn_lrule[GRUL[ent]];
    put1(w, f, r->wfld, r->wval);
}

static void synth(uint32_t *w, const lt_gfmt_t *f, const lt_gi_t *e,
                  uint32_t ent, uint64_t *s)
{
    assert(w != NULL && f != NULL);
    assert(e != NULL && s != NULL);

    for (uint32_t k = 0; k < LT_MAX_GWORD; k++)
        w[k] = (k < f->ndw) ? 0u : (uint32_t)nxt(s);
    w[0] = f->sig;
    for (uint32_t k = 0; k < f->nfld; k++) {
        const lt_gfld_t *x = &lt_gcn_fld[f->fbase + k];
        uint32_t         b = (uint32_t)(x->hi - x->lo + 1u);
        uint32_t         v;

        if (x->id >= LT_GF_COUNT) continue;
        v = (x->id == (uint8_t)LT_GF_OP) ? e->op : (uint32_t)nxt(s);
        if (b < 32u) v &= (1u << b) - 1u;
        bits(w, x->hi, x->lo, v);
    }
    if ((nxt(s) & 1u) != 0u) spice(w, f, s);
    if ((nxt(s) & 1u) != 0u) guard(w, f, ent);
    w[0] = (w[0] & ~f->mask) | f->sig;
    w[0] = (w[0] & ~e->pmask) | e->pval;
}

/* ---- What a refusal has to say for itself ---- */

static int esc(const char *p, const char *sp)
{
    uintptr_t a = (uintptr_t)p;
    uintptr_t b = (uintptr_t)sp;

    assert(sp != NULL);
    assert(sizeof a >= 4u);

    if (p == NULL) return 0;
    return ((a > b) ? a - b : b - a) < FG_NEAR;
}

static int named(const char *sp, char *m, uint32_t n)
{
    assert(m != NULL && sp != NULL);
    assert(n > 1u);

    if (lt_wn() == 0u) {
        (void)snprintf(m, n, "refused and recorded nothing");
        return 0;
    }
    for (uint32_t k = 0; k < lt_wn() && k < LT_MAX_WHY; k++) {
        const lt_wrec_t *r = lt_wat(k);

        if (r == NULL) return 1;
        if (lt_wname(r->code) == NULL) {
            (void)snprintf(m, n, "refusal code %u is in no manual",
                           (unsigned)r->code);
            return 0;
        }
        if (esc(r->what, sp)) {
            (void)snprintf(m, n, "%s named a pointer into the stack",
                           lt_wname(r->code));
            return 0;
        }
    }
    return 1;
}

static void tally(fg_cov_t *c)
{
    assert(c != NULL);
    assert(lt_why_msgn > 0u);

    for (uint32_t k = 0; k < lt_wn() && k < LT_MAX_WHY; k++) {
        const lt_wrec_t *r = lt_wat(k);

        if (r != NULL && r->code < FG_WHY) c->why[r->code]++;
    }
}

/* ---- Field for field ---- */

static int same(const lt_inst_t *a, const lt_inst_t *b, const char *tag,
                char *m, uint32_t n)
{
    assert(a != NULL && b != NULL);
    assert(m != NULL && n > 1u);

    if (a->mnem == NULL || b->mnem == NULL
        || strcmp(a->mnem, b->mnem) != 0) {
        (void)snprintf(m, n, "%s: mnemonic %s became %s", tag,
                       a->mnem ? a->mnem : "(none)",
                       b->mnem ? b->mnem : "(none)");
        return 0;
    }
    if (a->fmt == NULL || b->fmt == NULL || strcmp(a->fmt, b->fmt) != 0) {
        (void)snprintf(m, n, "%s: format %s became %s", tag,
                       a->fmt ? a->fmt : "(none)", b->fmt ? b->fmt : "(none)");
        return 0;
    }
    if (a->op != b->op || a->len != b->len || a->lit != b->lit) {
        (void)snprintf(m, n, "%s: op/len/lit %u/%u/%08X became %u/%u/%08X",
                       tag, a->op, a->len, a->lit, b->op, b->len, b->lit);
        return 0;
    }
    if (memcmp(a->has, b->has, sizeof a->has) != 0) {
        (void)snprintf(m, n, "%s: field set %016llX became %016llX", tag,
                       (unsigned long long)a->has[0],
                       (unsigned long long)b->has[0]);
        return 0;
    }
    for (uint32_t k = 0; k < (uint32_t)LT_GF_COUNT; k++) {
        if (!lt_ghas(a, (lt_gfid_t)k)) continue;
        if (a->f[k] == b->f[k]) continue;
        (void)snprintf(m, n, "%s: %s 0x%X became 0x%X", tag, lt_gcn_fnm[k],
                       a->f[k], b->f[k]);
        return 0;
    }
    return 1;
}

/* ---- State ---- */

static uint32_t  W[LT_MAX_GWORD];
static uint32_t  W2[LT_MAX_GWORD];
static lt_inst_t I0;
static lt_inst_t I1;
static lt_inst_t I2;
static char      TXT[LT_MAX_GLINE];
static char      MSG[192];
static char      SEEN[LT_MAX_BVAL];
static lt_blk_t  GB;
static lt_vmap_t GV;
static lt_glow_t GG;

/* ---- Which lowering rule answered ---- */

static int32_t rulix(const lt_lrule_t *r)
{
    assert(r != NULL);
    assert(lt_gcn_lrulen > 0u);

    for (uint32_t k = 0; k < lt_gcn_lrulen; k++) {
        const lt_lrule_t *q = &lt_gcn_lrule[k];

        if (q->base == r->base && q->mod == r->mod && q->step == r->step
            && q->nstep == r->nstep && q->lo == r->lo && q->hi == r->hi)
            return (int32_t)k;
    }
    return -1;
}

/* ---- Print then parse ---- */

static int ttext(lt_gtgt_t t, const char *sp, fg_cov_t *c)
{
    assert(c != NULL && sp != NULL);
    assert(t < LT_G_COUNT);

    lt_wclr();
    if (lt_gapr(TXT, (uint32_t)sizeof TXT, &I0, t) != LT_OK) {
        c->prref++;
        tally(c);
        if (named(sp, MSG, (uint32_t)sizeof MSG))
            (void)snprintf(MSG, sizeof MSG, "the printer refused a decode of its own");
        return 0;
    }
    lt_wclr();
    if (lt_gapa(&I1, TXT, t) != LT_OK) {
        c->paref++;
        tally(c);
        if (named(sp, MSG, (uint32_t)sizeof MSG))
            (void)snprintf(MSG, sizeof MSG, "the parser refused a line the printer wrote");
        return 0;
    }
    c->text++;
    if (!same(&I0, &I1, "print then parse", MSG, (uint32_t)sizeof MSG))
        return 0;
    if (I0.simm != I1.simm) {
        c->simm++;
        (void)snprintf(MSG, sizeof MSG,
                       "print then parse: simm %d became %d", I0.simm,
                       I1.simm);
        return 0;
    }
    return 1;
}

/* ---- Assemble then decode ---- */

static int tbyte(lt_gtgt_t t, const char *sp, fg_cov_t *c)
{
    uint32_t n2 = 0u;
    uint32_t cv[LT_MAX_GWORD];
    uint32_t cn = 0u;
    int      tight;

    assert(c != NULL && sp != NULL);
    assert(t < LT_G_COUNT);

    lt_wclr();
    if (lt_gasm(W2, &n2, TXT, t) != LT_OK) {
        c->asref++;
        tally(c);
        if (named(sp, MSG, (uint32_t)sizeof MSG))
            (void)snprintf(MSG, sizeof MSG, "the assembler refused a line the printer wrote");
        return 0;
    }
    c->bytes++;
    if (lt_gdec(&I2, W2, n2, t) != LT_OK) {
        (void)snprintf(MSG, sizeof MSG, "assembled bytes will not decode");
        return 0;
    }
    if (!same(&I0, &I2, "assemble then decode", MSG, (uint32_t)sizeof MSG))
        return 0;
    tight = lt_gacv(cv, &cn, &I0, t) == LT_OK && cn == I0.len;
    for (uint32_t k = 0; tight && k < I0.len; k++)
        if ((W[k] & ~cv[k]) != 0u) tight = 0;
    if (!tight) return 1;
    c->exact++;
    if (n2 == I0.len && memcmp(W2, W, n2 * 4u) == 0) return 1;
    (void)snprintf(MSG, sizeof MSG,
                   "round trip: %u words in, %u words out, first %08X vs %08X",
                   I0.len, n2, W[0], W2[0]);
    return 0;
}

/* ---- Decode then lower ---- */

static int wellf(const lt_blk_t *b, char *m, uint32_t n)
{
    assert(b != NULL && m != NULL);
    assert(n > 1u);

    for (uint32_t i = 0; i < b->nins; i++) {
        const lt_bin_t *x = &b->ins[i];
        uint32_t        fl, lb, sk;

        if (x->op >= lt_ir_opn) {
            (void)snprintf(m, n, "lowered to operation %u of %u", x->op,
                           lt_ir_opn);
            return 0;
        }
        fl = lt_ir_ops[x->op].flags;
        lb = ((fl & LT_IF_LABEL) != 0u) ? 1u : 0u;
        sk = ((fl & LT_IF_SINK) != 0u) ? 1u : 0u;
        if (x->na != lt_ir_ops[x->op].arity) {
            (void)snprintf(m, n, "lowered %s takes %u arguments, got %u",
                           lt_irnm(x->op), lt_ir_ops[x->op].arity, x->na);
            return 0;
        }
        for (uint32_t k = (sk ? 0u : 1u); k + lb < x->na; k++)
            if (x->a[k] < 0 || (uint32_t)x->a[k] >= b->nval) {
                (void)snprintf(m, n, "lowered %s reads value %d of %u",
                               lt_irnm(x->op), x->a[k], b->nval);
                return 0;
            }
        if (sk == 0u && x->na > 0u && (x->a[0] < 0
            || (uint32_t)x->a[0] >= b->nval)) {
            (void)snprintf(m, n, "lowered %s writes value %d of %u",
                           lt_irnm(x->op), x->a[0], b->nval);
            return 0;
        }
        if (lb != 0u && (x->a[x->na - 1u] < 0
            || (uint32_t)x->a[x->na - 1u] >= b->nlbl)) {
            (void)snprintf(m, n, "lowered %s names label %d of %u",
                           lt_irnm(x->op), x->a[x->na - 1u], b->nlbl);
            return 0;
        }
    }
    return 1;
}

static int tlow(lt_gtgt_t t, const char *sp, fg_cov_t *c)
{
    lt_lrule_t r;
    int32_t    k;

    assert(c != NULL && sp != NULL);
    assert(t < LT_G_COUNT);

    lt_bini(&GB);
    lt_vini(&GV);
    lt_glini(&GG, &GB, &GV, t);
    lt_wclr();
    if (lt_glowx(&GG, &I0, &r) == LT_OK) {
        k = rulix(&r);
        if (k >= 0 && (uint32_t)k < FG_RUL) c->rul[k] = 1u;
    }
    lt_wclr();
    if (lt_gemit(&GG, &I0, 0u) != LT_OK) {
        c->lowref++;
        tally(c);
        return named(sp, MSG, (uint32_t)sizeof MSG);
    }
    c->low++;
    return wellf(&GB, MSG, (uint32_t)sizeof MSG);
}

/* ---- Lower then run on both engines ---- */

static lt_blk_t RB;

static int runnab(const lt_blk_t *b)
{
    assert(b != NULL);
    assert(lt_ir_opn > 0u);

    if (b->nlbl != 0u || b->nins == 0u) return 0;
    if (b->nval == 0u || b->nval > FZ_MAXV) return 0;
    if (b->nins + b->nval + 2u > FZ_MAXI) return 0;
    for (uint32_t i = 0; i < b->nins; i++) {
        lt_iclass_t k = lt_ir_ops[b->ins[i].op].cls;
        uint8_t     o = b->ins[i].op;

        if (k == LT_IC_MEM || k == LT_IC_ATOM || k == LT_IC_CTRL
            || k == LT_IC_SYNC) return 0;
        if (o == (uint8_t)LT_IR_ARG || o == (uint8_t)LT_IR_IDIV
            || o == (uint8_t)LT_IR_IREM) return 0;
        if (o == (uint8_t)LT_IR_FMA
            && lt_itbits(b->ins[i].ty) == 64u) return -1;
    }
    return 1;
}

static void kon(lt_blk_t *d, int32_t v, uint64_t *r)
{
    assert(d != NULL && r != NULL);
    assert(v >= 0);

    if (d->nins >= LT_MAX_BINS) return;
    memset(&d->ins[d->nins], 0, sizeof d->ins[0]);
    d->ins[d->nins].op   = (uint8_t)LT_IR_CONST;
    d->ins[d->nins].ty   = (uint8_t)LT_IT_U32;
    d->ins[d->nins].na   = 1u;
    d->ins[d->nins].a[0] = v;
    d->ins[d->nins].imm  = (int64_t)(nxt(r) & 0x7FFFFFFFu);
    d->nins++;
}

static int seed1(lt_blk_t *d, const lt_blk_t *s, uint64_t *r)
{
    assert(d != NULL && s != NULL);
    assert(r != NULL);

    memset(SEEN, 0, (s->nval < sizeof SEEN) ? s->nval : sizeof SEEN);
    lt_bini(d);
    d->nval = s->nval;
    d->smem = 0u;
    d->lmem = 0u;
    for (uint32_t i = 0; i < s->nins; i++) {
        const lt_bin_t *x  = &s->ins[i];
        uint32_t        fl = lt_ir_ops[x->op].flags;
        uint32_t        sk = ((fl & LT_IF_SINK) != 0u) ? 1u : 0u;

        for (uint32_t k = (sk ? 0u : 1u); k < x->na; k++) {
            if (SEEN[x->a[k]] != 0u) continue;
            SEEN[x->a[k]] = 1u;
            kon(d, x->a[k], r);
        }
        if (sk == 0u && x->na > 0u) SEEN[x->a[0]] = 1u;
    }
    if (d->nins + s->nins > LT_MAX_BINS) return 0;
    memcpy(&d->ins[d->nins], s->ins, s->nins * sizeof s->ins[0]);
    d->nins += s->nins;
    return 1;
}

static int trun(uint64_t sd, uint64_t *r, fg_cov_t *c)
{
    int rc;

    assert(c != NULL && r != NULL);
    assert(FZ_MAXV > 0u);

    rc = runnab(&GB);
    if (rc < 0) c->dbl++;
    if (rc <= 0) return 1;
    if (!seed1(&RB, &GB, r)) return 1;
    if (lt_bfix(&RB) != LT_OK) return 1;
    rc = fz_two(&RB, sd);
    if (rc == 2) { c->stop++; return 1; }
    c->ran++;
    if (rc == 0) return 1;
    (void)snprintf(MSG, sizeof MSG, "%s", fz_what());
    return 0;
}

/* ---- Entry ---- */

static void report(uint64_t sd, lt_gtgt_t t, const lt_gi_t *e)
{
    assert(e != NULL);
    assert(t < LT_G_COUNT);

    printf("\nFRONT END  seed 0x%016llX  %s\n", (unsigned long long)sd,
           lt_gcn_tnm[t]);
    printf("  %s\n", MSG);
    printf("  drew %s@%s op 0x%X\n", e->mnem, e->fmt, e->op);
    printf("  words");
    for (uint32_t k = 0; k < LT_MAX_GWORD; k++) printf(" %08X", W[k]);
    printf("\n");
    if (TXT[0] != '\0') printf("  text  %s\n", TXT);
    lt_wdump(stdout);
    (void)fflush(stdout);
}

int
fg_one(uint64_t sd, fg_cov_t *c, int loud)
{
    char             sp = 0;
    uint64_t         s = sd ^ 0x9E3779B97F4A7C15ull;
    uint32_t         p;
    const lt_gi_t   *e;
    const lt_gfmt_t *f;
    lt_gtgt_t        t;
    int              ok;

    assert(c != NULL);
    assert(FG_PAIR >= 1u);

    pairs();
    p = (uint32_t)(((sd % NPAIR) * PSTEP) % NPAIR);
    e = &lt_gcn_ins[PENT[p]];
    t = (lt_gtgt_t)PTGT[p];
    f = lt_gafmt(e->fmt, t);
    if (f == NULL) return 0;

    c->drew++;
    if (PENT[p] < FG_ENT) c->ent[PENT[p]] = 1u;
    if ((uint32_t)t < 16u) c->tgt[t] = 1u;
    if ((size_t)(f - lt_gcn_fmt) < FG_FMTR) c->fmt[f - lt_gcn_fmt] = 1u;

    synth(W, f, e, PENT[p], &s);
    MSG[0] = '\0';
    TXT[0] = '\0';
    lt_wclr();
    if (lt_gdec(&I0, W, LT_MAX_GWORD, t) != LT_OK) {
        c->deref++;
        tally(c);
        ok = named(&sp, MSG, (uint32_t)sizeof MSG);
    } else {
        c->dec++;
        if (strcmp(I0.mnem, e->mnem) != 0) c->alias++;
        ok = ttext(t, &sp, c) && tbyte(t, &sp, c) && tlow(t, &sp, c)
             && trun(sd, &s, c);
    }
    if (ok != 0) return 0;
    if (loud != 0) report(sd, t, e);
    return 1;
}

int
fg_soak(uint64_t sd, uint64_t n, fg_cov_t *c, int loud)
{
    uint64_t bad = 0u;

    assert(c != NULL);
    assert(n > 0u);

    for (uint64_t i = 0; i < n; i++)
        if (fg_one(sd + i, c, (bad < 500u) ? loud : 0) != 0) bad++;
    return (int)((bad > 0x7FFFFFFFu) ? 0x7FFFFFFF : bad);
}

void
fg_rep(FILE *f, const fg_cov_t *c)
{
    uint32_t ne = 0u, nf = 0u, nr = 0u, nt = 0u;

    assert(f != NULL && c != NULL);
    assert(lt_gcn_insn > 0u);

    for (uint32_t i = 0; i < lt_gcn_insn && i < FG_ENT; i++)
        if (c->ent[i] != 0u) ne++;
    for (uint32_t i = 0; i < lt_gcn_fmtn && i < FG_FMTR; i++)
        if (c->fmt[i] != 0u) nf++;
    for (uint32_t i = 0; i < lt_gcn_lrulen && i < FG_RUL; i++)
        if (c->rul[i] != 0u) nr++;
    for (uint32_t i = 1; i < (uint32_t)LT_G_COUNT && i < 16u; i++)
        if (c->tgt[i] != 0u) nt++;

    (void)fprintf(f, "  reached %u/%u entries, %u/%u format rows,"
                  " %u/%u lowering rules, %u/%u targets\n", ne, lt_gcn_insn,
                  nf, lt_gcn_fmtn, nr, lt_gcn_lrulen, nt,
                  (uint32_t)LT_G_COUNT - 1u);
    (void)fprintf(f, "  %llu drawn, %llu decoded (%llu aliased),"
                  " %llu text trips, %llu byte trips, %llu byte exact\n",
                  (unsigned long long)c->drew, (unsigned long long)c->dec,
                  (unsigned long long)c->alias, (unsigned long long)c->text,
                  (unsigned long long)c->bytes,
                  (unsigned long long)c->exact);
    (void)fprintf(f, "  %llu held back, the platform fma is not an oracle"
                  " at f64\n", (unsigned long long)c->dbl);
    (void)fprintf(f, "  %llu lowered, %llu ran on both engines, %llu the"
                  " interpreter would not run\n", (unsigned long long)c->low,
                  (unsigned long long)c->ran, (unsigned long long)c->stop);
    (void)fprintf(f, "  refused: %llu decode, %llu print, %llu parse,"
                  " %llu assemble, %llu lower\n",
                  (unsigned long long)c->deref, (unsigned long long)c->prref,
                  (unsigned long long)c->paref, (unsigned long long)c->asref,
                  (unsigned long long)c->lowref);
    for (uint32_t i = 0; i < lt_gcn_lrulen && i < FG_RUL; i++)
        if (c->rul[i] == 0u)
            (void)fprintf(f, "  never reached: %s %s\n",
                          lt_gcn_lrule[i].base,
                          lt_gcn_lrule[i].mod ? lt_gcn_lrule[i].mod : "");
    for (uint32_t i = 0; i < FG_WHY; i++)
        if (c->why[i] != 0u)
            (void)fprintf(f, "    %-10s %llu\n", lt_wname((uint16_t)i),
                          (unsigned long long)c->why[i]);
}
