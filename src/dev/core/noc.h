/*
 * noc.h — the NoC's own state, shared inside src/dev/core and nowhere else.
 * Not an interface; lt_noc.h is the interface.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_NOC_PRIV_H
#define LT_NOC_PRIV_H

#include "lt_noc.h"
#include "lt_why.h"

/* ---- One range of host memory a tile answers with ---- */

typedef struct {
    uint64_t at;
    uint64_t n;
    uint8_t *p;
    uint8_t  x;
    uint8_t  y;
    uint8_t  live;
} lt_tnbk_t;

/* ---- State ---- */

typedef struct {
    lt_tnbk_t bak[LT_MAX_NBAK];
    lt_dprp_t prp[LT_MAX_DPRP];
    uint32_t  nprp;
    uint32_t  part;
    uint32_t  w;
    uint32_t  h;
    uint32_t  abits;
    uint32_t  at;
    uint32_t  nbak;
    uint64_t  niusp;
    uint64_t  maxlen;
    uint64_t  belen;
    uint8_t   up;
} lt_tnst_t;

extern lt_tnst_t LT_TN;

/* ---- Inside src/dev/core ---- */

int      lt_tnok(lt_tncr_t c);
uint64_t lt_tnmsk(void);

#endif /* LT_NOC_PRIV_H */
