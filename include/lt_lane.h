/*
 * lt_lane.h — what a lane can see of the others.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_LANE_H
#define LT_LANE_H

#include "lt_ir.h"
#include "lt_lnch.h"

/* ---- src/ir ---- */

uint64_t lt_lane(const lt_lnch_t *l);
uint64_t lt_mmul(const lt_lnch_t *l, uint64_t b, uint64_t n);
uint64_t lt_frag(const lt_lnch_t *l, uint64_t b, uint64_t n);

#endif /* LT_LANE_H */
