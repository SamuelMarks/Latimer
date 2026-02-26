/*
 * lt_bsta.c — order statistics over a set of repeats.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_bsta.h"
#include "lt_why.h"
#include <assert.h>

/* ---- State ---- */

static double SORT[LT_MAX_BREP];

/* ---- Collecting ---- */

void
lt_bsclr(lt_bsmp_t *s)
{
    assert(s != NULL);
    assert(LT_MIN_BREP < LT_MAX_BREP);

    for (uint32_t i = 0; i < LT_MAX_BREP; i++) s->v[i] = 0.0;
    s->n = 0u;
    s->lost = 0u;
}

lt_res_t
lt_bsadd(lt_bsmp_t *s, double x)
{
    assert(s != NULL);
    assert(s->n <= LT_MAX_BREP);

    if (s->n >= LT_MAX_BREP) { s->lost++; return LT_EFULL; }
    s->v[s->n++] = x;
    return LT_OK;
}

/* ---- Sorting, insertion, bounded by the ceiling ---- */

static void order(const lt_bsmp_t *s)
{
    assert(s != NULL);
    assert(s->n <= LT_MAX_BREP);

    for (uint32_t i = 0; i < s->n; i++) SORT[i] = s->v[i];
    for (uint32_t i = 1; i < s->n; i++) {
        double   x = SORT[i];
        uint32_t j = i;

        while (j > 0u && SORT[j - 1u] > x) { SORT[j] = SORT[j - 1u]; j--; }
        SORT[j] = x;
    }
}

/* ---- Quartiles, by linear interpolation between the two nearest ranks ---- */

lt_res_t
lt_bqrt(const lt_bsmp_t *s, double q, double *out)
{
    double   h, f;
    uint32_t lo;

    assert(s != NULL && out != NULL);
    assert(q >= 0.0 && q <= 1.0);

    if (s->n < LT_MIN_BREP)
        return LT_WHY(LT_W_FEWREPS, LT_EBAD, NULL, 0u, s->n, LT_MIN_BREP);
    order(s);
    h  = (double)(s->n - 1u) * q;
    lo = (uint32_t)h;
    f  = h - (double)lo;
    if (lo + 1u >= s->n) { *out = SORT[s->n - 1u]; return LT_OK; }
    *out = SORT[lo] + f * (SORT[lo + 1u] - SORT[lo]);
    return LT_OK;
}

lt_res_t
lt_bmed(const lt_bsmp_t *s, double *out)
{
    assert(s != NULL && out != NULL);
    assert(LT_MIN_BREP >= 2u);

    return lt_bqrt(s, 0.5, out);
}

lt_res_t
lt_biqr(const lt_bsmp_t *s, double *out)
{
    double a, b;
    lt_res_t rc;

    assert(s != NULL && out != NULL);
    assert(LT_MIN_BREP >= 2u);

    rc = lt_bqrt(s, 0.25, &a);
    if (rc != LT_OK) return rc;
    rc = lt_bqrt(s, 0.75, &b);
    if (rc != LT_OK) return rc;
    *out = b - a;
    return LT_OK;
}

/* ---- Whether a set of differences has settled on a sign ---- */

lt_res_t
lt_bstr(const lt_bsmp_t *s, int *out)
{
    double a, b;
    lt_res_t rc;

    assert(s != NULL && out != NULL);
    assert(s->n <= LT_MAX_BREP);

    rc = lt_bqrt(s, 0.10, &a);
    if (rc != LT_OK) return rc;
    rc = lt_bqrt(s, 0.90, &b);
    if (rc != LT_OK) return rc;
    *out = (a > 0.0) ? 1 : ((b < 0.0) ? -1 : 0);
    return LT_OK;
}
