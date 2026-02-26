/*
 * lt_gas.h — the AMDGCN assembler.
 *
 * Text to bytes over the same tables src/fe/gcn decodes with. No IR in
 * the middle and no host anywhere.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_GAS_H
#define LT_GAS_H

#include "lt_gcn.h"

/* ---- Ceilings ---- */

#define LT_MAX_GLINE  512u
#define LT_MAX_GTOK   64u
#define LT_MAX_GTOKW  56u
#define LT_MAX_GWORD  (LT_MAX_GDW + 1u)
#define LT_MAX_GBIT   8u

/* ---- A raw bit assignment a probe made outside the tables ---- */

typedef struct {
    uint32_t hi;
    uint32_t lo;
    uint64_t v;
} lt_gbit_t;

/* ---- src/as/amd ---- */

uint32_t         lt_gansm(const char *mnem, lt_gtgt_t t);
const lt_gfmt_t *lt_gafmt(const char *name, lt_gtgt_t t);

lt_res_t lt_gaov(char *out, uint32_t n, uint32_t fid, uint32_t w, uint32_t v,
                 lt_gtgt_t t);
lt_res_t lt_gaop(uint32_t *v, uint32_t fid, uint32_t w, const char *s,
                 lt_gtgt_t t);

int      lt_gabl(const char *ln);
lt_res_t lt_gapr(char *out, uint32_t n, const lt_inst_t *i, lt_gtgt_t t);
lt_res_t lt_gapa(lt_inst_t *out, const char *ln, lt_gtgt_t t);
lt_res_t lt_gaen(uint32_t *w, uint32_t *n, const lt_inst_t *i, lt_gtgt_t t);
lt_res_t lt_gacv(uint32_t *w, uint32_t *n, const lt_inst_t *i, lt_gtgt_t t);
lt_res_t lt_gasm(uint32_t *w, uint32_t *n, const char *ln, lt_gtgt_t t);

uint32_t lt_gastr(char *ln, lt_gbit_t *b, uint32_t max);
void     lt_gaput(uint32_t *w, uint32_t n, const lt_gbit_t *b, uint32_t nb);

lt_gtgt_t lt_ganm(const char *s);

#endif
