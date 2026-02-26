/*
 * lt_bsta.h — a set of repeats and the order statistics over it.
 *
 * Medians and quartiles only. A mean of nine wall clocks on a desktop is a
 * number about whatever else was running.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_BSTA_H
#define LT_BSTA_H

#include "lt.h"

/* ---- Ceilings ---- */

#define LT_MAX_BREP  64u
#define LT_MIN_BREP  5u

/* ---- A set of repeats ---- */

typedef struct {
    double   v[LT_MAX_BREP];
    uint32_t n;
    uint32_t lost;
} lt_bsmp_t;

/* ---- tests/bench ---- */

void     lt_bsclr(lt_bsmp_t *s);
lt_res_t lt_bsadd(lt_bsmp_t *s, double x);
lt_res_t lt_bqrt(const lt_bsmp_t *s, double q, double *out);
lt_res_t lt_bmed(const lt_bsmp_t *s, double *out);
lt_res_t lt_biqr(const lt_bsmp_t *s, double *out);
lt_res_t lt_bstr(const lt_bsmp_t *s, int *out);

#endif /* LT_BSTA_H */
