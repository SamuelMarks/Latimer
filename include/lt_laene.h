/*
 * lt_laene.h, Læne, one workload across unlike devices.
 *
 * A device is what it presents and what runs it, and several of those share
 * nothing. 
 *
 * Her bið feoh læne, her bið freond læne. It is not lost it is lent. It comes from the poem on latimers logo.
 * 
 * This is a very 'perfidious albion' side of the codebase evidently
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_LAENE_H
#define LT_LAENE_H

#include "lt.h"
#include "lt_dvc.h"

/* ---- Ceilings ---- */

#define LT_LAENE_ALIGN 4096u

/* ---- src/dev/laene ---- */

lt_res_t lt_laene_add(uint32_t gpu, uint32_t tgt, lt_laene_eng_t eng,
                      lt_dvst_t **out);
lt_res_t lt_laene_new(lt_dvst_t *d, uint64_t size, uint32_t flags,
                      uint64_t *hout, uint64_t *vout);
lt_res_t lt_laene_copy(lt_dvst_t *s, uint64_t sva, lt_dvst_t *t,
                       uint64_t tva, uint64_t n);
void     lt_laene_reset(void);

#endif /* LT_LAENE_H */
