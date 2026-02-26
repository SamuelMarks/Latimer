/*
 * lt_sas.h — the SASS assembler.
 *
 * Text to bytes over the same tables src/fe/sass decodes with. No IR in
 * the middle and no host anywhere.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_SAS_H
#define LT_SAS_H

#include "lt_sass.h"

/* ---- Ceilings ---- */

#define LT_MAX_SLINE  512u
#define LT_MAX_STOK   64u

/* ---- src/as/sass ---- */

int      lt_sabl(const char *ln);
lt_res_t lt_sapr(char *out, uint32_t n, const lt_sinst_t *i, lt_stgt_t sm);
lt_res_t lt_saen(uint64_t *lo, uint64_t *hi, const lt_sinst_t *i,
                 lt_stgt_t sm);
lt_res_t lt_sacv(uint64_t *lo, uint64_t *hi, const lt_sinst_t *i,
                 lt_stgt_t sm);
lt_res_t lt_sapa(lt_sinst_t *out, const char *ln, lt_stgt_t sm);
lt_res_t lt_sasm(uint64_t *lo, uint64_t *hi, const char *ln, lt_stgt_t sm);

#endif
