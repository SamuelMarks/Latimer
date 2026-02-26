/*
 * lt_sapr.c — one decoded SASS instruction as the text that assembles back
 * into it.
 *
 * The shape is the spec entry's shape: the predicate the format declares,
 * the mnemonic, the slots the form fills, then every field the entry names,
 * then the scheduling control the format declares.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_sas.h"
#include "lt_why.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* ---- Appending ---- */

typedef struct {
    char    *p;
    uint32_t n;
    uint32_t at;
    int      bad;
} buf_t;

static void put(buf_t *b, const char *s)
{
    assert(b != NULL && s != NULL);
    assert(b->n > 0u);

    for (uint32_t k = 0; k < LT_MAX_SLINE && s[k] != '\0'; k++) {
        if (b->at + 1u >= b->n) { b->bad = 1; return; }
        b->p[b->at++] = s[k];
    }
    b->p[b->at] = '\0';
}

static void putx(buf_t *b, uint64_t v)
{
    char t[24];
    int  k = snprintf(t, sizeof t, "0x%llx", (unsigned long long)v);

    assert(b != NULL);
    assert(k > 0 && (size_t)k < sizeof t);

    if (k > 0) put(b, t);
}

static void putn(buf_t *b, const char *pfx, uint64_t v)
{
    char t[24];
    int  k = snprintf(t, sizeof t, "%s%llu", pfx, (unsigned long long)v);

    assert(b != NULL && pfx != NULL);
    assert(k > 0 && (size_t)k < sizeof t);

    if (k > 0) put(b, t);
}

/* ---- A field's value ---- */

static void pfile(buf_t *b, lt_svk_t k, const char *pfx, uint64_t v)
{
    assert(b != NULL && pfx != NULL);
    assert(k < LT_SV_COUNT);

    if (lt_svsnm[k] != NULL && v == (uint64_t)lt_svsnt[k]) put(b, lt_svsnm[k]);
    else putn(b, pfx, v);
}

static void pfval(buf_t *b, const char *mn, uint32_t f, uint64_t v)
{
    lt_svk_t    k = lt_svkd(mn, f);
    const char *nm;

    assert(b != NULL);
    assert(f < (uint32_t)LT_SN_COUNT);

    switch (k) {
    case LT_SV_REG:   pfile(b, k, "R", v);  break;
    case LT_SV_UREG:  pfile(b, k, "UR", v); break;
    case LT_SV_PRED:  pfile(b, k, "P", v);  break;
    case LT_SV_UPRED: pfile(b, k, "UP", v); break;
    case LT_SV_NAMED:
        nm = lt_svnm(mn, f, v);
        if (nm != NULL) put(b, nm); else putx(b, v);
        break;
    case LT_SV_NONE:
    case LT_SV_NUM:
    case LT_SV_UNNAMED:
    case LT_SV_COUNT:
    default:
        putx(b, v);
        break;
    }
}

/* ---- A slot ---- */

static void pslot(buf_t *b, const lt_ssrc_t *s)
{
    assert(b != NULL && s != NULL);
    assert(s->kind < LT_SK_COUNT);

    if (s->neg != 0u) put(b, "-");
    if (s->abs != 0u) put(b, "|");
    switch (s->kind) {
    case LT_SK_REG:
        pfile(b, LT_SV_REG, "R", s->reg);
        break;
    case LT_SK_UREG:
        pfile(b, LT_SV_UREG, "UR", s->reg);
        if (s->cx != 0u) put(b, ".cx");
        break;
    case LT_SK_IMM:
        putx(b, s->imm);
        break;
    case LT_SK_CB:
        put(b, "c[");
        if (s->cx != 0u) { putn(b, "UR", s->reg); put(b, "+"); }
        putn(b, "", s->cbi);
        put(b, "][");
        putx(b, s->cbo);
        put(b, "]");
        break;
    case LT_SK_NONE:
    case LT_SK_COUNT:
    default:
        break;
    }
    if (s->swz != 0u) putn(b, ".s", s->swz);
    if (s->abs != 0u) put(b, "|");
}

/* ---- The mnemonic and what it takes to pin one entry ---- */

static uint32_t nsame(const lt_si_t *e, uint32_t form, lt_stgt_t sm)
{
    uint32_t n = 0u;

    assert(e != NULL);
    assert(form < 8u);

    for (uint32_t k = 0; k < lt_sinsn; k++) {
        const lt_si_t *g = &lt_sins[k];

        if (strcmp(g->mnem, e->mnem) != 0) continue;
        if ((uint32_t)sm < g->lo || (uint32_t)sm > g->hi) continue;
        if ((g->fixed != 0u) != (e->fixed != 0u)) continue;
        if (g->fixed == 0u && ((g->forms >> form) & 1u) == 0u) continue;
        n++;
    }
    return n;
}

static void pmnem(buf_t *b, const lt_si_t *e, uint32_t form, lt_stgt_t sm)
{
    char t[16];

    assert(b != NULL && e != NULL);
    assert(form < 8u);

    put(b, e->mnem);
    if (e->fixed == 0u) {
        int k = snprintf(t, sizeof t, ".f%u", form);
        if (k > 0 && (size_t)k < sizeof t) put(b, t);
    }
    if (nsame(e, form, sm) > 1u) {
        int k = snprintf(t, sizeof t, ".o%03x", e->op);
        if (k > 0 && (size_t)k < sizeof t) put(b, t);
    }
}

/* ---- The three parts after the mnemonic ---- */

static void pops(buf_t *b, const lt_si_t *e, const lt_sinst_t *i)
{
    uint32_t n = 0u;

    assert(b != NULL && e != NULL && i != NULL);
    assert(e->fixed == 0u);

    for (uint32_t k = 0; k < 3u; k++) {
        if (i->src[k].kind == LT_SK_NONE) continue;
        put(b, n == 0u ? " " : ", ");
        pslot(b, &i->src[k]);
        n++;
    }
}

static void pflds(buf_t *b, const lt_si_t *e, const lt_sinst_t *i)
{
    assert(b != NULL && e != NULL && i != NULL);
    assert((uint32_t)e->fbase + e->fcnt <= lt_sfldn);

    for (uint32_t k = lt_scomn; k < e->fcnt; k++) {
        const lt_sfld_t f = lt_sfld[e->fbase + k];

        if (f.id >= LT_SN_COUNT) continue;
        put(b, " ");
        put(b, lt_sfnm[f.id]);
        put(b, "=");
        pfval(b, e->mnem, f.id, i->f[f.id]);
    }
}

static void pctl(buf_t *b, const lt_si_t *e, const lt_sinst_t *i)
{
    assert(b != NULL && e != NULL && i != NULL);
    assert(lt_sctln > 0u);

    put(b, " {");
    for (uint32_t k = 0; k < lt_sctln; k++) {
        uint32_t f = lt_sctlf[k];

        if (k != 0u) put(b, " ");
        put(b, lt_sfnm[f]);
        put(b, "=");
        pfval(b, e->mnem, f, i->f[f]);
    }
    put(b, "}");
}

/* ---- Print ---- */

lt_res_t
lt_sapr(char *out, uint32_t n, const lt_sinst_t *i, lt_stgt_t sm)
{
    const lt_si_t *e;
    buf_t          b;

    assert(out != NULL && i != NULL);
    assert(n > 1u);

    out[0] = '\0';
    e = lt_sent(i->op, sm);
    if (e == NULL)
        return LT_WHY(LT_W_NODECODE, LT_EHOLE, NULL, 0u, i->op, 0u);

    b.p = out; b.n = n; b.at = 0u; b.bad = 0;
    put(&b, i->f[lt_snotf] != 0u ? "@!" : "@");
    pfval(&b, e->mnem, lt_sprdf, i->f[lt_sprdf]);
    put(&b, " ");
    pmnem(&b, e, i->form, sm);
    if (e->fixed == 0u) pops(&b, e, i);
    pflds(&b, e, i);
    pctl(&b, e, i);
    return b.bad != 0 ? LT_ETRUNC : LT_OK;
}
