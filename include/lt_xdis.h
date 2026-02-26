/*
 * lt_xdis.h — block discovery, the part a front end reaches down into.
 *
 * The bounded set of guest offsets a branch can land on, and the check
 * that a computed target is one of them. Every guest with addresses
 * needs both and each had written its own.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_XDIS_H
#define LT_XDIS_H

#include "lt.h"

/* ---- Ceilings ---- */

#define LT_MAX_XTGT  1024u

/* ---- Target set ---- */

typedef struct {
    uint32_t at[LT_MAX_XTGT];
    uint32_t n;
} lt_xtg_t;

typedef enum {
    LT_XT_OK = 0,
    LT_XT_RANGE,
    LT_XT_ALIGN,
    LT_XT_FULL
} lt_xts_t;

/* ---- src/xlat ---- */

void     lt_xtclr(lt_xtg_t *t);
int      lt_xthas(const lt_xtg_t *t, uint32_t at);
lt_xts_t lt_xtchk(int64_t tgt, uint32_t size, uint32_t align);
lt_xts_t lt_xtadd(lt_xtg_t *t, uint32_t at);

#endif /* LT_XDIS_H */
