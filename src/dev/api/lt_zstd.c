/*
 * lt_zstd.c — the newer of the two fatbin payload schemes, a zstd frame.
 *
 * Written to RFC 8878. Every table is a fixed pool sized by the ceilings the
 * specification states, so the decoder allocates nothing and a frame that
 * asks for more than a ceiling refuses.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_zdec.h"
#include "lt_why.h"
#include <string.h>
#include <assert.h>

/* ---- Ceilings ---- */

#define Z_MAGIC   0xFD2FB528u  /* per rfc8878 3.1.1 */
#define Z_LLLOG   9u           /* per rfc8878 3.1.1.3.2.1 */
#define Z_MLLOG   9u           /* per rfc8878 3.1.1.3.2.1 */
#define Z_OFLOG   8u           /* per rfc8878 3.1.1.3.2.1 */
#define Z_WTLOG   6u           /* per rfc8878 4.2.1.2 */
#define Z_LLMAX   35u          /* per rfc8878 3.1.1.3.2.1.1 */
#define Z_MLMAX   52u          /* per rfc8878 3.1.1.3.2.1.1 */
#define Z_OFMAX   31u          /* per rfc8878 3.1.1.3.2.1.1 */
#define Z_WTMAX   12u          /* per rfc8878 4.2.1 */

/* ---- Tables ---- */

typedef struct { uint16_t base; uint8_t sym; uint8_t nb; } fse_t;

typedef struct {
    fse_t         *t;
    const int16_t *def;
    uint16_t       maxsv;
    uint16_t       dmax;
    uint8_t        dlog;
    uint8_t        maxlog;
    uint8_t        alog;
    uint8_t        ok;
} sq_t;

/* per rfc8878 3.1.1.3.2.2.1 */
static const int16_t LLDEF[36] = {
    4, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 2, 1, 1, 1, 1, 1,
   -1,-1,-1,-1
};

/* per rfc8878 3.1.1.3.2.2.2 */
static const int16_t MLDEF[53] = {
    1, 4, 3, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,-1,-1,
   -1,-1,-1,-1,-1
};

/* per rfc8878 3.1.1.3.2.2.3 */
static const int16_t OFDEF[29] = {
    1, 1, 1, 1, 1, 1, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1,-1,-1,-1,-1,-1
};

/* per rfc8878 3.1.1.3.2.1.1 */
static const uint32_t LLBAS[36] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
    16, 18, 20, 22, 24, 28, 32, 40, 48, 64, 128, 256, 512, 1024,
    2048, 4096, 8192, 16384, 32768, 65536
};
static const uint8_t LLBIT[36] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 1, 1, 1, 2, 2, 3, 3, 4, 6, 7, 8, 9, 10,
    11, 12, 13, 14, 15, 16
};

/* per rfc8878 3.1.1.3.2.1.1 */
static const uint32_t MLBAS[53] = {
    3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18,
    19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34,
    35, 37, 39, 41, 43, 47, 51, 59, 67, 83, 99, 131, 259, 515, 1027,
    2051, 4099, 8195, 16387, 32771, 65539
};
static const uint8_t MLBIT[53] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 1, 1, 1, 2, 2, 3, 3, 4, 4, 5, 7, 8, 9, 10,
    11, 12, 13, 14, 15, 16
};

/* ---- Pools ---- */

static fse_t    LLT[1u << Z_LLLOG];
static fse_t    MLT[1u << Z_MLLOG];
static fse_t    OFT[1u << Z_OFLOG];
static fse_t    WTT[1u << Z_WTLOG];
static uint8_t  HSYM[1u << LT_Z_HLOG];
static uint8_t  HNB[1u << LT_Z_HLOG];
static uint8_t  LIT[LT_Z_BLK];
static int16_t  NRM[256];
static uint16_t NXT[256];
static uint8_t  WTS[LT_Z_WMAX + 2u];
static sq_t     SQ[3];
static uint32_t LITN;
static uint32_t REP[3];
static uint8_t  HLOG;
static uint8_t  HOK;

/* ---- Little-endian reads ---- */

static uint32_t rd32(const uint8_t *p)
{
    assert(p != NULL);
    assert(sizeof(uint32_t) == 4u);

    return (uint32_t)p[0] | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint64_t rdn(const uint8_t *p, uint32_t n)
{
    uint64_t v = 0u;
    uint32_t i;

    assert(p != NULL);
    assert(n <= 8u);

    for (i = 0; i < n; i++) v |= (uint64_t)p[i] << (i * 8u);
    return v;
}

static uint32_t hbit(uint32_t v)
{
    uint32_t r = 0u, i;

    assert(v != 0u);
    assert(sizeof v == 4u);

    for (i = 0; i < 32u; i++) if ((v >> i) != 0u) r = i;
    return r;
}

/* ---- The bitstream, read backwards ---- */

typedef struct {
    const uint8_t *p;
    uint32_t       pos;
    uint64_t       acc;
    uint32_t       cnt;
    uint32_t       used;
    uint32_t       avail;
    uint8_t        bad;
} brv_t;

static lt_res_t brini(brv_t *b, const uint8_t *p, uint32_t n)
{
    uint32_t h = 0u, i;

    assert(b != NULL);
    assert(p != NULL || n == 0u);

    memset(b, 0, sizeof *b);
    if (n == 0u || p[n - 1u] == 0u) return LT_W0(LT_W_ZCORR, LT_EBAD);
    for (i = 0; i < 8u; i++) if (((p[n - 1u] >> i) & 1u) != 0u) h = i;
    b->p     = p;
    b->pos   = n - 1u;
    b->cnt   = h;
    b->avail = h + 8u * (n - 1u);
    if (h != 0u)
        b->acc = (uint64_t)((uint32_t)p[n - 1u] & ((1u << h) - 1u)) << (64u - h);
    return LT_OK;
}

static void brfil(brv_t *b)
{
    uint32_t i;

    assert(b != NULL);
    assert(b->cnt <= 64u);

    for (i = 0; i < 8u; i++) {
        if (b->cnt > 56u || b->pos == 0u) return;
        b->pos -= 1u;
        b->acc |= (uint64_t)b->p[b->pos] << (56u - b->cnt);
        b->cnt += 8u;
    }
}

static uint32_t brpk(brv_t *b, uint32_t k)
{
    assert(b != NULL);
    assert(k <= 32u);

    if (k == 0u) return 0u;
    brfil(b);
    return (uint32_t)(b->acc >> (64u - k));
}

static uint32_t brrd(brv_t *b, uint32_t k)
{
    uint32_t v;

    assert(b != NULL);
    assert(k <= 32u);

    if (k == 0u) return 0u;
    v = brpk(b, k);
    b->acc <<= k;
    b->cnt = (b->cnt >= k) ? (b->cnt - k) : 0u;
    b->used += k;
    if (b->used > b->avail) b->bad = 1u;
    return v;
}

/* ---- The table description bitstream, read forwards ---- */

typedef struct { const uint8_t *p; uint32_t n; uint32_t bit; } bfw_t;

static uint32_t bfpk(const bfw_t *b, uint32_t k)
{
    uint32_t v = 0u, i;

    assert(b != NULL);
    assert(k <= 32u);

    for (i = 0; i < k; i++) {
        uint32_t x = b->bit + i;

        if ((x >> 3) < b->n && (((uint32_t)b->p[x >> 3] >> (x & 7u)) & 1u) != 0u)
            v |= 1u << i;
    }
    return v;
}

/* ---- Normalised counts ---- */

static uint32_t nrm0(bfw_t *b)
{
    uint32_t z = 0u, v, i;

    assert(b != NULL);
    assert(b->p != NULL);

    /* per rfc8878 4.1.1 */
    for (i = 0; i < 128u; i++) {
        v = bfpk(b, 2u);
        b->bit += 2u;
        z += v;
        if (v != 3u) return z;
    }
    return z;
}

static int32_t nrm1(bfw_t *b, uint32_t rem, uint32_t thr, uint32_t nb)
{
    uint32_t max = (2u * thr - 1u) - rem, v;

    assert(b != NULL);
    assert(nb >= 1u);

    /* per rfc8878 4.1.1 */
    v = bfpk(b, nb - 1u);
    if (v < max) {
        b->bit += nb - 1u;
    } else {
        v = bfpk(b, nb);
        if (v >= thr) v -= max;
        b->bit += nb;
    }
    return (int32_t)v - 1;
}

static lt_res_t nrmrd(uint32_t maxsv, uint32_t maxlog, const uint8_t *p,
                      uint32_t n, uint32_t *alog, uint32_t *used)
{
    bfw_t    b;
    uint32_t rem, thr, nb, cn = 0u, p0 = 0u, i;

    assert(alog != NULL);
    assert(maxsv < 256u);

    memset(NRM, 0, sizeof NRM);
    if (n == 0u) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
    b.p = p; b.n = n; b.bit = 4u;
    *alog = ((uint32_t)p[0] & 15u) + 5u;  /* per rfc8878 4.1.1 */
    if (*alog > maxlog) return LT_W0(LT_W_ZCORR, LT_EBAD);
    rem = (1u << *alog) + 1u;
    thr = 1u << *alog;
    nb  = *alog + 1u;
    for (i = 0; i < 512u && rem > 1u && cn <= maxsv; i++) {
        int32_t c;

        if (p0 != 0u) { cn += nrm0(&b); p0 = 0u; continue; }
        c  = nrm1(&b, rem, thr, nb);
        if ((c > 0) && ((uint32_t)c >= rem)) return LT_W0(LT_W_ZCORR, LT_EBAD);
        rem -= (c < 0) ? 1u : (uint32_t)c;
        NRM[cn] = (int16_t)c;
        cn += 1u;
        p0 = (c == 0) ? 1u : 0u;
        while (rem < thr && nb > 0u) { nb -= 1u; thr >>= 1; }
    }
    if (rem != 1u || cn > maxsv + 1u) return LT_W0(LT_W_ZCORR, LT_EBAD);
    *used = (b.bit + 7u) / 8u;
    return (*used <= n) ? LT_OK : LT_W0(LT_W_ZTRUNC, LT_EBAD);
}

/* ---- Building a decode table ---- */

static lt_res_t fsespr(fse_t *t, uint32_t maxsv, uint32_t size, int32_t *hi)
{
    uint32_t pos = 0u, mask = size - 1u, step, s, i, g;

    assert(t != NULL);
    assert(size > 0u);

    step = (size >> 1) + (size >> 3) + 3u;
    for (s = 0; s <= maxsv; s++) {
        uint32_t k = (NRM[s] > 0) ? (uint32_t)NRM[s] : 0u;

        for (i = 0; i < k; i++) {
            t[pos].sym = (uint8_t)s;
            pos = (pos + step) & mask;
            for (g = 0; g < size && (int32_t)pos > *hi; g++)
                pos = (pos + step) & mask;
        }
    }
    return (pos == 0u) ? LT_OK : LT_W0(LT_W_ZCORR, LT_EBAD);
}

static lt_res_t fsebld(fse_t *t, uint32_t maxsv, uint32_t alog)
{
    uint32_t size = 1u << alog, s, u;
    int32_t  hi = (int32_t)size - 1;

    assert(t != NULL);
    assert(alog <= 9u);

    for (s = 0; s <= maxsv; s++) {
        if (NRM[s] == -1) {
            if (hi < 0) return LT_W0(LT_W_ZCORR, LT_EBAD);
            t[hi].sym = (uint8_t)s;
            hi -= 1;
            NXT[s] = 1u;
        } else {
            NXT[s] = (uint16_t)((NRM[s] > 0) ? NRM[s] : 0);
        }
    }
    if (fsespr(t, maxsv, size, &hi) != LT_OK) return LT_EBAD;
    for (u = 0; u < size; u++) {
        uint32_t ns = NXT[t[u].sym];
        uint32_t nb;

        NXT[t[u].sym] = (uint16_t)(ns + 1u);
        if (ns == 0u) return LT_W0(LT_W_ZCORR, LT_EBAD);
        nb = alog - hbit(ns);
        t[u].nb   = (uint8_t)nb;
        t[u].base = (uint16_t)((ns << nb) - size);
    }
    return LT_OK;
}

/* ---- Huffman weights ---- */

static uint32_t fsesym(brv_t *b, const fse_t *t, uint32_t *st)
{
    uint32_t s;

    assert(t != NULL);
    assert(st != NULL);

    /* per rfc8878 4.1 */
    s = t[*st].sym;
    *st = (uint32_t)t[*st].base + brrd(b, t[*st].nb);
    return s;
}

static lt_res_t wtfse(const uint8_t *p, uint32_t n, uint32_t *nw)
{
    uint32_t alog = 0u, used = 0u, s1, s2, k = 0u, i;
    brv_t    b;

    assert(nw != NULL);
    assert(p != NULL);

    if (nrmrd(Z_WTMAX, Z_WTLOG, p, n, &alog, &used) != LT_OK) return LT_EBAD;
    if (fsebld(WTT, Z_WTMAX, alog) != LT_OK) return LT_EBAD;
    if (brini(&b, p + used, n - used) != LT_OK) return LT_EBAD;
    s1 = brrd(&b, alog);
    s2 = brrd(&b, alog);
    /* per rfc8878 4.2.1.2 */
    for (i = 0; i < LT_Z_WMAX; i++) {
        if (k + 2u > LT_Z_WMAX) return LT_W0(LT_W_ZCORR, LT_EBAD);
        WTS[k] = (uint8_t)fsesym(&b, WTT, &s1);
        k += 1u;
        if (b.bad != 0u) { WTS[k] = WTT[s2].sym; k += 1u; break; }
        WTS[k] = (uint8_t)fsesym(&b, WTT, &s2);
        k += 1u;
        if (b.bad != 0u) { WTS[k] = WTT[s1].sym; k += 1u; break; }
    }
    *nw = k;
    return LT_OK;
}

static lt_res_t hufbld(uint32_t nw)
{
    uint32_t tot = 0u, mb, left, off[16], o = 0u, s, ww;
    uint16_t cnt[16];

    assert(nw <= LT_Z_WMAX);
    assert(sizeof cnt == 32u);

    memset(cnt, 0, sizeof cnt);
    for (s = 0; s < nw; s++) {
        if (WTS[s] > Z_WTMAX) return LT_W0(LT_W_ZCORR, LT_EBAD);
        if (WTS[s] != 0u) tot += 1u << (WTS[s] - 1u);
    }
    if (tot == 0u) return LT_W0(LT_W_ZCORR, LT_EBAD);
    mb = hbit(tot) + 1u;
    if (mb > LT_Z_HLOG) return LT_W0(LT_W_ZBIG, LT_EBAD);
    left = (1u << mb) - tot;
    if (left == 0u || (left & (left - 1u)) != 0u) return LT_W0(LT_W_ZCORR, LT_EBAD);
    WTS[nw] = (uint8_t)(hbit(left) + 1u);
    for (s = 0; s <= nw; s++) if (WTS[s] != 0u) cnt[WTS[s]] += 1u;
    for (ww = 1u; ww <= mb; ww++) { off[ww] = o; o += (uint32_t)cnt[ww] << (ww - 1u); }
    if (o != (1u << mb)) return LT_W0(LT_W_ZCORR, LT_EBAD);
    for (s = 0; s <= nw; s++) {
        uint32_t len, i;

        if (WTS[s] == 0u) continue;
        len = 1u << (WTS[s] - 1u);
        for (i = 0; i < len; i++) {
            HSYM[off[WTS[s]] + i] = (uint8_t)s;
            HNB[off[WTS[s]] + i]  = (uint8_t)(mb + 1u - WTS[s]);
        }
        off[WTS[s]] += len;
    }
    HLOG = (uint8_t)mb;
    HOK  = 1u;
    return LT_OK;
}

static lt_res_t huftre(const uint8_t *p, uint32_t n, uint32_t *used)
{
    uint32_t nw = 0u, i;

    assert(used != NULL);
    assert(p != NULL);

    if (n == 0u) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
    /* per rfc8878 4.2.1.1 */
    if (p[0] < 128u) {
        if ((uint32_t)p[0] + 1u > n) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
        if (wtfse(p + 1u, p[0], &nw) != LT_OK) return LT_EBAD;
        *used = (uint32_t)p[0] + 1u;
    } else {
        nw = (uint32_t)p[0] - 127u;
        if (1u + (nw + 1u) / 2u > n) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
        for (i = 0; i < nw; i++)
            WTS[i] = ((i & 1u) == 0u) ? (uint8_t)(p[1u + i / 2u] >> 4)
                                      : (uint8_t)(p[1u + i / 2u] & 15u);
        *used = 1u + (nw + 1u) / 2u;
    }
    if (nw == 0u || nw > LT_Z_WMAX) return LT_W0(LT_W_ZCORR, LT_EBAD);
    return hufbld(nw);
}

/* ---- Huffman streams ---- */

static lt_res_t hufstr(const uint8_t *p, uint32_t n, uint8_t *d, uint32_t cnt)
{
    brv_t    b;
    uint32_t i;

    assert(d != NULL);
    assert(HOK != 0u);

    if (brini(&b, p, n) != LT_OK) return LT_EBAD;
    /* per rfc8878 4.2.2 */
    for (i = 0; i < cnt; i++) {
        uint32_t k = brpk(&b, HLOG);

        d[i] = HSYM[k];
        (void)brrd(&b, HNB[k]);
    }
    if (b.bad != 0u || b.used != b.avail) return LT_W0(LT_W_ZCORR, LT_EBAD);
    return LT_OK;
}

static lt_res_t huf4(const uint8_t *p, uint32_t n, uint32_t reg)
{
    uint32_t sz[4], q = (reg + 3u) / 4u, at = 6u, i;

    assert(reg <= LT_Z_BLK);
    assert(p != NULL);

    /* per rfc8878 3.1.1.3.1.6 */
    if (n < 6u) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
    sz[0] = (uint32_t)p[0] | ((uint32_t)p[1] << 8);
    sz[1] = (uint32_t)p[2] | ((uint32_t)p[3] << 8);
    sz[2] = (uint32_t)p[4] | ((uint32_t)p[5] << 8);
    if (sz[0] + sz[1] + sz[2] + 6u > n) return LT_W0(LT_W_ZCORR, LT_EBAD);
    sz[3] = n - 6u - sz[0] - sz[1] - sz[2];
    if (reg < 3u * q) return LT_W0(LT_W_ZCORR, LT_EBAD);
    for (i = 0; i < 4u; i++) {
        uint32_t want = (i == 3u) ? (reg - 3u * q) : q;

        if (hufstr(p + at, sz[i], LIT + i * q, want) != LT_OK) return LT_EBAD;
        at += sz[i];
    }
    return LT_OK;
}

/* ---- The literals section ---- */

typedef struct { uint32_t ty; uint32_t reg; uint32_t csz; uint32_t hs; uint32_t ns; } lh_t;

static lt_res_t lithdr(const uint8_t *p, uint32_t n, lh_t *h)
{
    uint32_t sf, w;

    assert(h != NULL);
    assert(p != NULL);

    if (n == 0u) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
    /* per rfc8878 3.1.1.3.1.1 */
    h->ty  = (uint32_t)p[0] & 3u;
    h->csz = 0u;
    h->ns  = 1u;
    sf     = ((uint32_t)p[0] >> 2) & 3u;
    if (h->ty < 2u) {
        h->hs  = (sf == 1u) ? 2u : ((sf == 3u) ? 3u : 1u);
        if (h->hs > n) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
        h->reg = (h->hs == 1u) ? ((uint32_t)p[0] >> 3)
                               : (uint32_t)(rdn(p, h->hs) >> 4);
        return LT_OK;
    }
    h->hs = (sf < 2u) ? 3u : ((sf == 2u) ? 4u : 5u);
    if (h->hs > n) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
    w      = (h->hs == 3u) ? 10u : ((h->hs == 4u) ? 14u : 18u);
    h->reg = (uint32_t)((rdn(p, h->hs) >> 4) & ((1u << w) - 1u));
    h->csz = (uint32_t)((rdn(p, h->hs) >> (4u + w)) & ((1u << w) - 1u));
    h->ns  = (sf == 0u) ? 1u : 4u;
    return LT_OK;
}

static lt_res_t litsec(const uint8_t *p, uint32_t n, uint32_t *used)
{
    uint32_t tu = 0u;
    lh_t     h;

    assert(used != NULL);
    assert(p != NULL);

    memset(&h, 0, sizeof h);
    if (lithdr(p, n, &h) != LT_OK) return LT_EBAD;
    if (h.reg > LT_Z_BLK) return LT_W0(LT_W_ZBIG, LT_EBAD);
    LITN = h.reg;
    if (h.ty == 0u) {
        if (h.hs + h.reg > n) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
        memcpy(LIT, p + h.hs, h.reg);
        *used = h.hs + h.reg;
        return LT_OK;
    }
    if (h.ty == 1u) {
        if (h.hs + 1u > n) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
        memset(LIT, p[h.hs], h.reg);
        *used = h.hs + 1u;
        return LT_OK;
    }
    if (h.hs + h.csz > n || h.csz == 0u) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
    if (h.ty == 2u && huftre(p + h.hs, h.csz, &tu) != LT_OK) return LT_EBAD;
    if (HOK == 0u || tu >= h.csz) return LT_W0(LT_W_ZCORR, LT_EBAD);
    *used = h.hs + h.csz;
    if (h.ns == 1u) return hufstr(p + h.hs + tu, h.csz - tu, LIT, h.reg);
    return huf4(p + h.hs + tu, h.csz - tu, h.reg);
}

/* ---- The sequence tables ---- */

static lt_res_t seqtab(sq_t *q, uint32_t mode, const uint8_t *p, uint32_t n,
                       uint32_t *used)
{
    uint32_t alog = 0u;

    assert(q != NULL);
    assert(mode < 4u);

    *used = 0u;
    /* per rfc8878 3.1.1.3.2.1 */
    if (mode == 3u) return (q->ok != 0u) ? LT_OK : LT_W0(LT_W_ZCORR, LT_EBAD);
    if (mode == 0u) {
        memset(NRM, 0, sizeof NRM);
        memcpy(NRM, q->def, (size_t)q->dmax * sizeof(int16_t));
        q->alog = q->dlog;
        q->ok   = 1u;
        return fsebld(q->t, (uint32_t)q->dmax - 1u, q->dlog);
    }
    if (mode == 1u) {
        if (n == 0u) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
        if (p[0] > q->maxsv) return LT_W0(LT_W_ZCORR, LT_EBAD);
        q->t[0].sym = p[0];
        q->t[0].nb  = 0u;
        q->t[0].base = 0u;
        q->alog = 0u;
        q->ok   = 1u;
        *used   = 1u;
        return LT_OK;
    }
    if (nrmrd(q->maxsv, q->maxlog, p, n, &alog, used) != LT_OK) return LT_EBAD;
    q->alog = (uint8_t)alog;
    q->ok   = 1u;
    return fsebld(q->t, q->maxsv, alog);
}

/* ---- Sequences ---- */

static uint32_t offres(uint64_t ov, uint32_t ll)
{
    uint32_t rc, cur;

    assert(ov >= 1u);
    assert(sizeof REP == 12u);

    /* per rfc8878 3.1.1.5 */
    if (ov > 3u) {
        REP[2] = REP[1];
        REP[1] = REP[0];
        REP[0] = (uint32_t)(ov - 3u);
        return REP[0];
    }
    rc = (uint32_t)ov - 1u + ((ll == 0u) ? 1u : 0u);
    if (rc == 0u) return REP[0];
    cur = (rc == 3u) ? (REP[0] - 1u) : REP[rc];
    if (rc >= 2u) REP[2] = REP[1];
    REP[1] = REP[0];
    REP[0] = cur;
    return cur;
}

static lt_res_t seqexe(uint8_t *d, uint32_t cap, uint32_t *o, uint32_t *lp,
                       uint32_t ll, uint32_t ml, uint32_t off)
{
    uint32_t k;

    assert(o != NULL);
    assert(lp != NULL);

    /* per rfc8878 3.1.1.4 */
    if (ll > LITN - *lp || ll > cap - *o) return LT_W0(LT_W_ZROOM, LT_EBAD);
    memcpy(d + *o, LIT + *lp, ll);
    *lp += ll;
    *o  += ll;
    if (off == 0u || off > *o) return LT_W0(LT_W_ZCORR, LT_EBAD);
    if (ml > cap - *o) return LT_W0(LT_W_ZROOM, LT_EBAD);
    for (k = 0; k < ml; k++) d[*o + k] = d[*o + k - off];
    *o += ml;
    return LT_OK;
}

static lt_res_t seqrun(brv_t *b, uint32_t ns, uint8_t *d, uint32_t cap,
                       uint32_t *o)
{
    uint32_t st[3], lp = 0u, i;

    assert(b != NULL);
    assert(o != NULL);

    /* per rfc8878 3.1.1.3.2.1.2 */
    st[0] = brrd(b, SQ[0].alog);
    st[1] = brrd(b, SQ[1].alog);
    st[2] = brrd(b, SQ[2].alog);
    for (i = 0; i < ns; i++) {
        uint32_t lc = SQ[0].t[st[0]].sym, oc = SQ[1].t[st[1]].sym;
        uint32_t mc = SQ[2].t[st[2]].sym, ll, ml;
        uint64_t ov;

        if (lc > Z_LLMAX || mc > Z_MLMAX || oc > Z_OFMAX)
            return LT_W0(LT_W_ZCORR, LT_EBAD);
        ov = ((uint64_t)1u << oc) + brrd(b, oc);
        ml = MLBAS[mc] + brrd(b, MLBIT[mc]);
        ll = LLBAS[lc] + brrd(b, LLBIT[lc]);
        if (b->bad != 0u) return LT_W0(LT_W_ZCORR, LT_EBAD);
        if (seqexe(d, cap, o, &lp, ll, ml, offres(ov, ll)) != LT_OK) return LT_EBAD;
        if (i + 1u == ns) break;
        st[0] = (uint32_t)SQ[0].t[st[0]].base + brrd(b, SQ[0].t[st[0]].nb);
        st[2] = (uint32_t)SQ[2].t[st[2]].base + brrd(b, SQ[2].t[st[2]].nb);
        st[1] = (uint32_t)SQ[1].t[st[1]].base + brrd(b, SQ[1].t[st[1]].nb);
    }
    if (b->bad != 0u || b->used != b->avail) return LT_W0(LT_W_ZCORR, LT_EBAD);
    if (LITN - lp > cap - *o) return LT_W0(LT_W_ZROOM, LT_EBAD);
    memcpy(d + *o, LIT + lp, LITN - lp);
    *o += LITN - lp;
    return LT_OK;
}

static lt_res_t seqnum(const uint8_t *p, uint32_t n, uint32_t *ns, uint32_t *hs)
{
    assert(ns != NULL);
    assert(hs != NULL);

    if (n == 0u) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
    /* per rfc8878 3.1.1.3.2.1 */
    if (p[0] == 0u)        { *ns = 0u; *hs = 1u; return LT_OK; }
    if (p[0] < 128u)       { *ns = p[0]; *hs = 1u; }
    else if (p[0] < 255u)  { if (n < 2u) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
                             *ns = (((uint32_t)p[0] - 128u) << 8) + p[1]; *hs = 2u; }
    else                   { if (n < 3u) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
                             *ns = (uint32_t)p[1] + ((uint32_t)p[2] << 8) + 0x7F00u;
                             *hs = 3u; }
    return LT_OK;
}

static lt_res_t seqsec(const uint8_t *p, uint32_t n, uint8_t *d, uint32_t cap,
                       uint32_t *o)
{
    uint32_t ns = 0u, at = 0u, used = 0u, i;
    uint8_t  mb;
    brv_t    b;

    assert(o != NULL);
    assert(p != NULL || n == 0u);

    if (n == 0u) return LT_OK;
    if (seqnum(p, n, &ns, &at) != LT_OK) return LT_EBAD;
    if (ns == 0u) return (at == n) ? LT_OK : LT_W0(LT_W_ZCORR, LT_EBAD);
    if (at >= n) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
    mb = p[at];
    at += 1u;
    if ((mb & 3u) != 0u) return LT_W0(LT_W_ZCORR, LT_EBAD);
    for (i = 0; i < 3u; i++) {
        uint32_t mode = ((uint32_t)mb >> (6u - 2u * i)) & 3u;

        if (seqtab(&SQ[i], mode, p + at, n - at, &used) != LT_OK) return LT_EBAD;
        at += used;
        if (at > n) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
    }
    if (brini(&b, p + at, n - at) != LT_OK) return LT_EBAD;
    return seqrun(&b, ns, d, cap, o);
}

/* ---- Blocks ---- */

static lt_res_t blkdec(const uint8_t *p, uint32_t n, uint8_t *d, uint32_t cap,
                       uint32_t *o)
{
    uint32_t used = 0u;

    assert(o != NULL);
    assert(p != NULL);

    if (litsec(p, n, &used) != LT_OK) return LT_EBAD;
    if (used > n) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
    return seqsec(p + used, n - used, d, cap, o);
}

static lt_res_t blk1(const uint8_t *s, uint32_t sn, uint32_t ty, uint32_t bs,
                     uint8_t *d, uint32_t cap, uint32_t *o, uint32_t *step)
{
    assert(step != NULL);
    assert(ty < 3u);

    /* per rfc8878 3.1.1.2.2 */
    if (ty == 1u) {
        if (sn < 1u) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
        if (bs == 0u || bs > LT_Z_BLK) return LT_W0(LT_W_ZCORR, LT_EBAD);
        if (bs > cap - *o) return LT_W0(LT_W_ZROOM, LT_EBAD);
        memset(d + *o, s[0], bs);
        *o   += bs;
        *step = 1u;
        return LT_OK;
    }
    if (bs > sn) return LT_W0(LT_W_ZCORR, LT_EBAD);
    *step = bs;
    if (ty != 0u) return blkdec(s, bs, d, cap, o);
    if (bs > cap - *o) return LT_W0(LT_W_ZROOM, LT_EBAD);
    memcpy(d + *o, s, bs);
    *o += bs;
    return LT_OK;
}

/* ---- The frame header ---- */

typedef struct { uint32_t hs; uint8_t cks; } fh_t;

static lt_res_t fhdr(const uint8_t *p, uint32_t n, fh_t *f)
{
    uint32_t d, at = 5u;

    assert(f != NULL);
    assert(p != NULL);

    if (n < 5u) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
    /* per rfc8878 3.1.1.1.1 */
    d = p[4];
    if ((d & 8u) != 0u) return LT_W0(LT_W_ZCORR, LT_EBAD);
    f->cks = (uint8_t)((d >> 2) & 1u);
    if (((d >> 5) & 1u) == 0u) at += 1u;
    if ((d & 3u) != 0u) return LT_W1(LT_W_ZDICT, LT_EHOLE, "dictionary");
    if ((d >> 6) == 1u) at += 2u;
    else if ((d >> 6) == 2u) at += 4u;
    else if ((d >> 6) == 3u) at += 8u;
    else if (((d >> 5) & 1u) != 0u) at += 1u;
    f->hs = at;
    return (at <= n) ? LT_OK : LT_W0(LT_W_ZTRUNC, LT_EBAD);
}

/* ---- src/dev ---- */

static void zinit(void)
{
    assert(sizeof SQ == 3u * sizeof(sq_t));
    assert(sizeof REP == 12u);

    REP[0] = 1u; REP[1] = 4u; REP[2] = 8u;  /* per rfc8878 3.1.1.5 */
    HOK  = 0u;
    LITN = 0u;
    SQ[0].t = LLT; SQ[0].def = LLDEF; SQ[0].dmax = 36u;
    SQ[0].dlog = 6u; SQ[0].maxsv = Z_LLMAX; SQ[0].maxlog = Z_LLLOG; SQ[0].ok = 0u;
    SQ[1].t = OFT; SQ[1].def = OFDEF; SQ[1].dmax = 29u;
    SQ[1].dlog = 5u; SQ[1].maxsv = Z_OFMAX; SQ[1].maxlog = Z_OFLOG; SQ[1].ok = 0u;
    SQ[2].t = MLT; SQ[2].def = MLDEF; SQ[2].dmax = 53u;
    SQ[2].dlog = 6u; SQ[2].maxsv = Z_MLMAX; SQ[2].maxlog = Z_MLLOG; SQ[2].ok = 0u;
}

lt_res_t
lt_zdec(const uint8_t *src, uint32_t slen, uint8_t *dst, uint32_t cap,
        uint32_t *out)
{
    uint32_t at, o = 0u, i;
    lt_res_t r;
    fh_t     f;

    assert(out != NULL);
    assert(sizeof LIT == LT_Z_BLK);

    if (src == NULL || dst == NULL || out == NULL) return LT_EBAD;
    *out = 0u;
    if (slen < 8u || rd32(src) != Z_MAGIC) return LT_W0(LT_W_ZMAG, LT_EBAD);
    memset(&f, 0, sizeof f);
    r = fhdr(src, slen, &f);
    if (r != LT_OK) return r;
    zinit();
    at = f.hs;
    for (i = 0; i < (1u << 24) && at + 3u <= slen; i++) {
        uint32_t h = (uint32_t)src[at] | ((uint32_t)src[at + 1u] << 8)
                   | ((uint32_t)src[at + 2u] << 16);
        uint32_t ty = (h >> 1) & 3u, step = 0u;

        at += 3u;
        /* per rfc8878 3.1.1.2 */
        if (ty == 3u) return LT_W0(LT_W_ZCORR, LT_EBAD);
        if (blk1(src + at, slen - at, ty, h >> 3, dst, cap, &o, &step) != LT_OK)
            return LT_EBAD;
        at += step;
        if ((h & 1u) != 0u) break;
    }
    if (f.cks != 0u) at += 4u;
    *out = o;
    return (at == slen) ? LT_OK : LT_W0(LT_W_ZCORR, LT_EBAD);
}
