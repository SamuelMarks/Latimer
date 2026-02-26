/*
 * lt_soft.h — the operations a host with no instruction for them borrows
 * back from the IR, over the bit patterns a value slot holds.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_SOFT_H
#define LT_SOFT_H

#include "lt_ir.h"
#include "lt_lnch.h"

/* ---- src/ir ---- */

uint64_t lt_soft(const lt_lnch_t *l);

#endif /* LT_SOFT_H */
