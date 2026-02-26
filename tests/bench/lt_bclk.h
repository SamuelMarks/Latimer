/*
 * lt_bclk.h — the monotonic clock a measurement is allowed to read.
 *
 * QueryPerformanceCounter on Windows and clock_gettime(CLOCK_MONOTONIC)
 * everywhere else, with the tick this machine actually shows beside it so a
 * figure smaller than its own grain can be refused instead of printed.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_BCLK_H
#define LT_BCLK_H

#include "lt.h"

/* ---- tests/bench ---- */

lt_res_t    lt_bcini(void);
uint64_t    lt_bnow(void);
lt_res_t    lt_bdur(uint64_t a, uint64_t b, double *ns);
double      lt_bgrn(void);
const char *lt_bsrc(void);

#endif /* LT_BCLK_H */
