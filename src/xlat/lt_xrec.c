/*
 * lt_xrec.c — what a stored translation is made of.
 *
 * Every field is written little-endian by hand rather than copied out of
 * a struct, so no padding reaches the file and the same input always
 * makes the same bytes.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_xsto.h"
#include "lt_why.h"
#include <string.h>
#include <assert.h>

/* ---- Fixed width fields ---- */

static void put16(uint8_t *p, uint32_t v)
{
    assert(p != NULL);
    assert(v <= 0xFFFFu);

    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void put32(uint8_t *p, uint32_t v)
{
    assert(p != NULL);
    assert(sizeof v == 4u);

    for (uint32_t k = 0; k < 4u; k++) p[k] = (uint8_t)((v >> (8u * k)) & 0xFFu);
}

static void put64(uint8_t *p, uint64_t v)
{
    assert(p != NULL);
    assert(sizeof v == 8u);

    for (uint32_t k = 0; k < 8u; k++) p[k] = (uint8_t)((v >> (8u * k)) & 0xFFu);
}

static uint32_t get16(const uint8_t *p)
{
    assert(p != NULL);
    assert(sizeof(uint32_t) == 4u);

    return (uint32_t)p[0] | ((uint32_t)p[1] << 8);
}

static uint32_t get32(const uint8_t *p)
{
    uint32_t v = 0u;

    assert(p != NULL);
    assert(sizeof v == 4u);

    for (uint32_t k = 0; k < 4u; k++) v |= (uint32_t)p[k] << (8u * k);
    return v;
}

static uint64_t get64(const uint8_t *p)
{
    uint64_t v = 0u;

    assert(p != NULL);
    assert(sizeof v == 8u);

    for (uint32_t k = 0; k < 8u; k++) v |= (uint64_t)p[k] << (8u * k);
    return v;
}

/* ---- Identity ---- */

#define FNV64_B1  0xCBF29CE484222325ull
#define FNV64_B2  0x9E3779B97F4A7C15ull
#define FNV64_P   0x100000001B3ull
#define FNV32_B   0x811C9DC5u
#define FNV32_P   0x01000193u

static uint64_t fnv1(const uint8_t *p, uint32_t n, uint64_t h)
{
    assert(p != NULL || n == 0u);
    assert(h != 0u);

    for (uint32_t k = 0; k < n; k++) { h ^= p[k]; h *= FNV64_P; }
    return h;
}

static uint64_t fnv2(const uint8_t *p, uint32_t n, uint64_t h)
{
    assert(p != NULL || n == 0u);
    assert(h != 0u);

    for (uint32_t k = n; k > 0u; k--) { h ^= p[k - 1u]; h *= FNV64_P; }
    return h;
}

static uint32_t fnv32(const uint8_t *p, uint32_t n)
{
    uint32_t h = FNV32_B;

    assert(p != NULL || n == 0u);
    assert(FNV32_P != 0u);

    for (uint32_t k = 0; k < n; k++) { h ^= p[k]; h *= FNV32_P; }
    return h;
}

void
lt_xkini(lt_xkey_t *k, uint32_t isa, uint32_t tgt, uint32_t host,
         uint32_t opt, const char *name, const uint8_t *code, uint32_t n)
{
    uint8_t  hd[20];
    uint32_t ln, fl;

    assert(k != NULL);
    assert(code != NULL || n == 0u);

    memset(k, 0, sizeof *k);
    k->isa  = (uint16_t)isa;
    k->tgt  = (uint16_t)tgt;
    k->host = (uint16_t)host;
    k->opt  = opt;
    k->clen = n;

    fl = 0u;
    if (name != NULL) {
        size_t z = strlen(name);

        fl = (z > (size_t)LT_MAX_IMG) ? LT_MAX_IMG : (uint32_t)z;
    }
    ln = (fl >= LT_MAX_NAME) ? LT_MAX_NAME - 1u : fl;
    if (ln != 0u) memcpy(k->name, name, ln);

    put32(hd,      isa);
    put32(hd + 4,  tgt);
    put32(hd + 8,  opt);
    put32(hd + 12, n);
    put32(hd + 16, host);

    k->h1 = fnv1(code, n, fnv1((const uint8_t *)name, fl,
                               fnv1(hd, sizeof hd, FNV64_B1)));
    k->h2 = fnv2(code, n, fnv2((const uint8_t *)name, fl,
                               fnv2(hd, sizeof hd, FNV64_B2)));
}

int
lt_xkeq(const lt_xkey_t *a, const lt_xkey_t *b)
{
    assert(a != NULL);
    assert(b != NULL);

    return a->h1 == b->h1 && a->h2 == b->h2 && a->clen == b->clen
        && a->opt == b->opt && a->isa == b->isa && a->tgt == b->tgt
        && a->host == b->host
        && memcmp(a->name, b->name, sizeof a->name) == 0;
}

void
lt_xkpth(char *out, size_t n, const char *dir, const lt_xkey_t *k)
{
    int w;

    assert(out != NULL && k != NULL);
    assert(n != 0u);

    out[0] = '\0';
    if (dir == NULL) return;
    w = snprintf(out, n, "%s/%016llx%016llx.ltx", dir,
                 (unsigned long long)k->h1, (unsigned long long)k->h2);
    if (w <= 0 || (size_t)w >= n) out[0] = '\0';
}

/* ---- Writing ---- */

uint32_t
lt_xflen(const lt_blk_t *b)
{
    assert(b != NULL);
    assert(b->nins <= LT_MAX_BINS && b->nlbl <= LT_MAX_BLBL);

    return LT_X_HLEN + b->nins * LT_X_ILEN + b->nlbl * LT_X_LLEN;
}

static void wrins(uint8_t *q, const lt_bin_t *n)
{
    assert(q != NULL && n != NULL);
    assert(n->na <= LT_MAX_LARG);

    memset(q, 0, LT_X_ILEN);
    q[0] = n->op;
    q[1] = n->ty;
    q[2] = n->na;
    for (uint32_t j = 0; j < LT_MAX_LARG; j++)
        put32(q + 4 + j * 4u, (uint32_t)n->a[j]);
    put64(q + 24, (uint64_t)n->imm);
    put32(q + 32, n->line);
}

static void wrlbl(uint8_t *q, const lt_lbl_t *l)
{
    uint32_t n = 0u;

    assert(q != NULL && l != NULL);
    assert(LT_MAX_VNAME + 4u == LT_X_LLEN);

    while (n < LT_MAX_VNAME && l->name[n] != '\0') n++;
    memset(q, 0, LT_X_LLEN);
    memcpy(q, l->name, n);
    put32(q + LT_MAX_VNAME, (uint32_t)l->at);
}

static void wrbody(uint8_t *p, const lt_blk_t *b)
{
    assert(p != NULL && b != NULL);
    assert(b->nins <= LT_MAX_BINS);

    for (uint32_t i = 0; i < b->nins && i < LT_MAX_BINS; i++)
        wrins(p + (size_t)i * LT_X_ILEN, &b->ins[i]);
    p += (size_t)b->nins * LT_X_ILEN;
    for (uint32_t i = 0; i < b->nlbl && i < LT_MAX_BLBL; i++)
        wrlbl(p + (size_t)i * LT_X_LLEN, &b->lbl[i]);
}

uint64_t
lt_xdig(const lt_blk_t *b)
{
    uint8_t  r[LT_X_ILEN];
    uint8_t  c[28];
    uint64_t h;

    assert(b != NULL);
    assert(b->nins <= LT_MAX_BINS);

    put32(c,      b->nins);  put32(c + 4,  b->nlbl);
    put32(c + 8,  b->nval);  put32(c + 12, b->nterm);
    put32(c + 16, b->lmem);  put32(c + 20, b->smem);
    put32(c + 24, b->wave);
    h = fnv1(c, sizeof c, FNV64_B1);

    for (uint32_t i = 0; i < b->nins && i < LT_MAX_BINS; i++) {
        wrins(r, &b->ins[i]);
        h = fnv1(r, LT_X_ILEN, h);
    }
    for (uint32_t i = 0; i < b->nlbl && i < LT_MAX_BLBL; i++) {
        wrlbl(c, &b->lbl[i]);
        h = fnv1(c, LT_X_LLEN, h);
    }
    return h;
}

int
lt_xbeq(const lt_blk_t *a, const lt_blk_t *b)
{
    assert(a != NULL);
    assert(b != NULL);

    if (a->nins != b->nins || a->nlbl != b->nlbl || a->nval != b->nval
        || a->nterm != b->nterm || a->lmem != b->lmem || a->smem != b->smem
        || a->wave != b->wave) return 0;
    for (uint32_t i = 0; i < a->nins && i < LT_MAX_BINS; i++) {
        const lt_bin_t *x = &a->ins[i], *y = &b->ins[i];

        if (x->op != y->op || x->ty != y->ty || x->na != y->na
            || x->imm != y->imm || x->line != y->line) return 0;
        for (uint32_t j = 0; j < LT_MAX_LARG; j++)
            if (x->a[j] != y->a[j]) return 0;
    }
    for (uint32_t i = 0; i < a->nlbl && i < LT_MAX_BLBL; i++)
        if (a->lbl[i].at != b->lbl[i].at
            || strncmp(a->lbl[i].name, b->lbl[i].name, LT_MAX_VNAME) != 0)
            return 0;
    return 1;
}

lt_res_t
lt_xwrec(uint8_t *p, uint32_t n, const lt_xkey_t *k, const lt_blk_t *b)
{
    uint32_t len = lt_xflen(b);
    uint32_t bl  = len - LT_X_HLEN;

    assert(p != NULL && k != NULL && b != NULL);
    assert(len >= LT_X_HLEN);

    if (n < len) return LT_EFULL;

    memset(p, 0, LT_X_HLEN);
    put32(p,      LT_X_MAGIC);
    put16(p + 4,  LT_X_VER);
    put16(p + 6,  LT_X_HLEN);
    put16(p + 8,  k->isa);
    put16(p + 10, k->tgt);
    put32(p + 12, k->opt);
    put32(p + 16, k->clen);
    put32(p + 20, b->nins);
    put32(p + 24, b->nlbl);
    put32(p + 28, b->nval);
    put32(p + 32, b->nterm);
    put32(p + 36, b->lmem);
    put32(p + 40, b->smem);
    put32(p + 44, b->wave);
    put64(p + 48, k->h1);
    put64(p + 56, k->h2);
    put32(p + 68, bl);
    put16(p + 72, k->host);
    memcpy(p + 80, k->name, LT_MAX_NAME);

    wrbody(p + LT_X_HLEN, b);
    put32(p + 64, fnv32(p + LT_X_HLEN, bl));
    return LT_OK;
}

/* ---- Reading ---- */

typedef struct {
    uint32_t nins;
    uint32_t nlbl;
    uint32_t nval;
    uint32_t nterm;
    uint32_t lmem;
    uint32_t smem;
    uint32_t wave;
    uint32_t bsum;
    uint32_t blen;
} xhd_t;

static lt_res_t rdhdr(xhd_t *h, lt_xkey_t *k, const uint8_t *p, uint32_t n)
{
    assert(h != NULL && k != NULL && p != NULL);
    assert(sizeof *h != 0u);

    if (n < LT_X_HLEN)          return LT_W0(LT_W_XBADFILE, LT_ETRUNC);
    if (get32(p) != LT_X_MAGIC) return LT_W0(LT_W_XBADFILE, LT_EBAD);
    if (get16(p + 4) != LT_X_VER || get16(p + 6) != LT_X_HLEN)
        return LT_WHY(LT_W_XBADVER, LT_EBAD, NULL, 0u, get16(p + 4),
                      LT_X_VER);

    h->nins  = get32(p + 20);
    h->nlbl  = get32(p + 24);
    h->nval  = get32(p + 28);
    h->nterm = get32(p + 32);
    h->lmem  = get32(p + 36);
    h->smem  = get32(p + 40);
    h->wave  = get32(p + 44);
    h->bsum  = get32(p + 64);
    h->blen  = get32(p + 68);

    if (h->nins > LT_MAX_BINS || h->nlbl > LT_MAX_BLBL
        || h->nval > LT_MAX_BVAL || h->nterm > h->nins)
        return LT_WHY(LT_W_XBADFILE, LT_EBAD, NULL, 0u, h->nins, h->nlbl);
    if (h->blen != h->nins * LT_X_ILEN + h->nlbl * LT_X_LLEN)
        return LT_WHY(LT_W_XBADFILE, LT_EBAD, NULL, 0u, h->blen, LT_X_ILEN);
    if (n < LT_X_HLEN + h->blen)
        return LT_WHY(LT_W_XBADFILE, LT_ETRUNC, NULL, 0u, n, h->blen);
    if (fnv32(p + LT_X_HLEN, h->blen) != h->bsum)
        return LT_WHY(LT_W_XBADFILE, LT_EBAD, NULL, 0u, h->bsum, 0u);

    memset(k, 0, sizeof *k);
    k->isa  = (uint16_t)get16(p + 8);
    k->tgt  = (uint16_t)get16(p + 10);
    k->opt  = get32(p + 12);
    k->clen = get32(p + 16);
    k->h1   = get64(p + 48);
    k->h2   = get64(p + 56);
    k->host = (uint16_t)get16(p + 72);
    memcpy(k->name, p + 80, LT_MAX_NAME);
    return k->name[LT_MAX_NAME - 1u] == '\0' ? LT_OK
         : LT_W0(LT_W_XBADFILE, LT_EBAD);
}

static uint32_t nlen(const uint8_t *p, uint32_t n)
{
    assert(p != NULL);
    assert(n != 0u);

    for (uint32_t k = 0; k < n; k++) if (p[k] == 0u) return k;
    return n;
}

static lt_res_t rdlbl(lt_blk_t *b, const xhd_t *h, const uint8_t *p)
{
    assert(b != NULL && h != NULL && p != NULL);
    assert(h->nlbl <= LT_MAX_BLBL);

    for (uint32_t i = 0; i < h->nlbl && i < LT_MAX_BLBL; i++) {
        const uint8_t *q  = p + (size_t)i * LT_X_LLEN;
        uint32_t       ln = nlen(q, LT_MAX_VNAME);
        int32_t        at = (int32_t)get32(q + LT_MAX_VNAME);

        if (ln == 0u || ln >= LT_MAX_VNAME)
            return LT_WHY(LT_W_XBADFILE, LT_EBAD, NULL, i, ln, LT_MAX_VNAME);
        if (lt_bget(b, (const char *)q, ln) != (int32_t)i)
            return LT_WHY(LT_W_XBADFILE, LT_EBAD, NULL, i, 0u, 0u);
        if (at < 0 || (uint32_t)at > h->nins)
            return LT_WHY(LT_W_XBADFILE, LT_EBAD, NULL, i, (uint32_t)at,
                          h->nins);
        b->lbl[i].at = at;
    }
    return b->nlbl == h->nlbl ? LT_OK : LT_W0(LT_W_XBADFILE, LT_EBAD);
}

static lt_res_t rdins(lt_blk_t *b, const xhd_t *h, const uint8_t *p)
{
    assert(b != NULL && h != NULL && p != NULL);
    assert(h->nins <= LT_MAX_BINS);

    for (uint32_t i = 0; i < h->nins && i < LT_MAX_BINS; i++) {
        const uint8_t *q = p + (size_t)i * LT_X_ILEN;
        int32_t        a[LT_MAX_LARG];
        uint32_t       op = q[0], na = q[2], lb;

        if (q[3] != 0u || na > LT_MAX_LARG || op >= lt_ir_opn)
            return LT_WHY(LT_W_XBADFILE, LT_EBAD, NULL, i, op, na);
        lb = ((lt_ir_ops[op].flags & LT_IF_LABEL) != 0u && na != 0u)
           ? na - 1u : LT_MAX_LARG;
        for (uint32_t j = 0; j < LT_MAX_LARG; j++) {
            a[j] = (int32_t)get32(q + 4 + j * 4u);
            if (j >= na) {
                if (a[j] != LT_V_NONE)
                    return LT_WHY(LT_W_XBADFILE, LT_EBAD, NULL, i, j, 0u);
            } else if (j != lb && (a[j] < 0 || (uint32_t)a[j] >= h->nval)) {
                return LT_WHY(LT_W_XBADFILE, LT_EBAD, NULL, i,
                              (uint32_t)a[j], h->nval);
            }
        }
        if (lt_bemit(b, op, q[1], a, na, (int64_t)get64(q + 24),
                     get32(q + 32)) != LT_OK)
            return LT_WHY(LT_W_XBADFILE, LT_EBAD, NULL, i, op, q[1]);
    }
    return LT_OK;
}

lt_res_t
lt_xrrec(lt_blk_t *b, lt_xkey_t *k, const uint8_t *p, uint32_t n)
{
    xhd_t    h;
    lt_res_t rc;

    assert(b != NULL && k != NULL);
    assert(p != NULL);

    rc = rdhdr(&h, k, p, n);
    if (rc != LT_OK) return rc;

    lt_bini(b);
    rc = rdlbl(b, &h, p + LT_X_HLEN + (size_t)h.nins * LT_X_ILEN);
    if (rc != LT_OK) return rc;

    b->nval = h.nval;
    rc = rdins(b, &h, p + LT_X_HLEN);
    if (rc != LT_OK) return rc;

    b->lmem = h.lmem;
    b->smem = h.smem;
    b->wave = h.wave;
    if (b->nins != h.nins || b->nterm != h.nterm || b->nval != h.nval)
        return LT_WHY(LT_W_XBADFILE, LT_EBAD, NULL, 0u, b->nterm, h.nterm);
    return lt_bfix(b);
}
