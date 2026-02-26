/*
 * lt_tdev.h — the Tensix device.
 *
 * Dst, and the configuration a launch declares on behalf of code that ran
 * before the block being translated.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_TDEV_H
#define LT_TDEV_H

#include "lt.h"
#include "lt_lnch.h"
#include "lt_ttx.h"

/* ---- Ceilings ---- */

#define LT_MAX_TTHR  3u

/* ---- src/dev ---- */

void     lt_tdini(lt_tarch_t arch);
lt_res_t lt_tdset(uint32_t thr, uint32_t f, uint32_t v);
lt_res_t lt_tdcfg(lt_tcfg_t *out, uint32_t thr);
lt_res_t lt_tdbnd(lt_lnch_t *l);
uint16_t *lt_tddst(void);
void     lt_tdzro(void);

#endif /* LT_TDEV_H */
