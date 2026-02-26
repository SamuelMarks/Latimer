/*
 * lt_bexe.h — one translated kernel, run on this host and timed.
 *
 * A kernel handed scalar arguments it did not expect can address anything,
 * so the timing half of this runs in a child of its own and a fault costs
 * a kernel rather than the measurement.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_BEXE_H
#define LT_BEXE_H

#include "lt.h"

/* ---- tests/bench ---- */

lt_res_t    lt_beopn(const char *path);
uint32_t    lt_benk(void);
const char *lt_benm(uint32_t i);
lt_res_t    lt_beini(const char *name, uint32_t lanes, uint32_t nblk);
lt_res_t    lt_berun(uint32_t reps, double *ns);
uint64_t    lt_bedig(void);
uint32_t    lt_belen(void);

#endif /* LT_BEXE_H */
