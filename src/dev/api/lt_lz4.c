/*
 * lt_lz4.c — the older of the two fatbin payload schemes, LZ4 block format.
 *
 * A token per sequence, a literal run then a match copied from what has
 * already been written. Nothing framed around it and no checksum.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_zdec.h"
#include "lt_why.h"
#include <assert.h>

/* ---- Lengths ---- */

static lt_res_t vlen(const uint8_t *s, uint32_t n, uint32_t *at, uint32_t *v)
{
    uint32_t i;

    assert(at != NULL);
    assert(v != NULL);

    for (i = 0; i < n; i++) {
        uint32_t b;

        if (*at >= n) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
        b = s[*at];
        *at += 1u;
        if (*v > 0xFFFFFFFFu - b) return LT_W0(LT_W_ZCORR, LT_EBAD);
        *v += b;
        if (b != 255u) return LT_OK;
    }
    return LT_W0(LT_W_ZTRUNC, LT_EBAD);
}

/* ---- One sequence ---- */

static lt_res_t seq(const uint8_t *s, uint32_t n, uint32_t *at, uint8_t *d,
                    uint32_t cap, uint32_t *o, uint8_t tok)
{
    uint32_t ll = (uint32_t)tok >> 4, ml = ((uint32_t)tok & 15u) + 4u, off, k;

    /* per lz4-block token */

    assert(d != NULL);
    assert(o != NULL);

    if (ll == 15u && vlen(s, n, at, &ll) != LT_OK) return LT_EBAD;
    if (ll > n - *at || ll > cap - *o)   return LT_W0(LT_W_ZTRUNC, LT_EBAD);
    for (k = 0; k < ll; k++) d[*o + k] = s[*at + k];
    *at += ll;
    *o  += ll;
    if (*at == n) return LT_OK;
    if (n - *at < 2u) return LT_W0(LT_W_ZTRUNC, LT_EBAD);
    off = (uint32_t)s[*at] | ((uint32_t)s[*at + 1u] << 8);
    *at += 2u;
    if ((((uint32_t)tok & 15u) == 15u) && vlen(s, n, at, &ml) != LT_OK) return LT_EBAD;
    if (off == 0u || off > *o)  return LT_W0(LT_W_ZCORR, LT_EBAD);
    if (ml > cap - *o)          return LT_W0(LT_W_ZROOM, LT_EBAD);
    for (k = 0; k < ml; k++) d[*o + k] = d[*o + k - off];
    *o += ml;
    return LT_OK;
}

/* ---- src/dev ---- */

lt_res_t
lt_l4dec(const uint8_t *src, uint32_t slen, uint8_t *dst, uint32_t cap,
         uint32_t *out)
{
    uint32_t at = 0u, o = 0u, i;

    assert(out != NULL);
    assert(cap > 0u || dst != NULL);

    if (src == NULL || dst == NULL || out == NULL) return LT_EBAD;
    *out = 0u;
    for (i = 0; i < slen; i++) {
        uint8_t tok;

        if (at >= slen) break;
        tok = src[at];
        at += 1u;
        if (seq(src, slen, &at, dst, cap, &o, tok) != LT_OK) return LT_EBAD;
    }
    if (at != slen) return LT_W0(LT_W_ZCORR, LT_EBAD);
    *out = o;
    return LT_OK;
}
