/*
 * lt_bwrk.h — what a round measures, and where the answer is put.
 *
 * One round walks a corpus once and charges each kernel's time to a phase,
 * so a repeat is a whole pass rather than a phase at a time and the caches
 * a real translation warms are the ones each phase runs against.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_BWRK_H
#define LT_BWRK_H

#include "lt.h"

/* ---- Ceilings ---- */

#define LT_MAX_BFIL  512u
#define LT_MAX_BPOOL (48u * 1024u * 1024u)
#define LT_MAX_BPATH 512u

/* ---- The phases a round charges to ---- */

typedef enum {
    LT_BQ_LOAD = 0,
    LT_BQ_PARSE,
    LT_BQ_DSASS,
    LT_BQ_DGCN,
    LT_BQ_FSASS,
    LT_BQ_FGCN,
    LT_BQ_FPTX,
    LT_BQ_EMIT,
    LT_BQ_COUNT
} lt_bq_t;

typedef struct {
    double   ns;
    uint32_t nsmp;
    uint32_t thin;
    uint32_t bad;
} lt_bacc_t;

typedef struct {
    lt_bacc_t a[LT_BQ_COUNT];
    uint32_t  nfile;
    uint32_t  nkern;
    uint32_t  nref;
    uint32_t  nemit;
    uint64_t  dig;
} lt_brnd_t;

/* ---- tests/bench ---- */

void        lt_bwgpu(uint32_t on);
lt_res_t    lt_bwini(const char *lst);
lt_res_t    lt_bwrun(lt_brnd_t *r);
const char *lt_bqnm(lt_bq_t q);
uint32_t    lt_bwnf(void);

#endif /* LT_BWRK_H */
