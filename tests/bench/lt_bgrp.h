/*
 * lt_bgrp.h — the GPU arm of the benchmark.
 *
 * Two passes. The first emits every kernel for every GPU host and asks the
 * driver what the original cost, which needs no launch and so cannot fault.
 * The second launches, and runs one kernel to a process because a faulting
 * kernel poisons the context it ran in.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_BGRP_H
#define LT_BGRP_H

#include "lt.h"
#include <stdio.h>

/* ---- Ceilings ---- */

#define LT_R_MAXK   1024u
#define LT_R_LANES  32u
#define LT_R_PAD    32u
#define LT_R_GRID   65536u

/* ---- tests/bench ---- */

lt_res_t lt_grsta(const char *lst, uint32_t verb);
lt_res_t lt_grone(const char *path, uint32_t k, uint32_t rp, FILE *out);
void     lt_grhdr(void);

#endif /* LT_BGRP_H */
