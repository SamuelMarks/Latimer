/*
 * ttp.h — the Tenstorrent function's own state, shared inside src/dev/pci and
 * nowhere else. Not an interface; lt_ttp.h is the interface.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_TTP_PRIV_H
#define LT_TTP_PRIV_H

#include "lt_ttp.h"
#include "lt_noc.h"
#include "lt_why.h"

/* ---- One slot of the type 0 header ---- */

typedef struct {
    uint64_t size;
    uint32_t lo;
    uint8_t  wide;
    uint8_t  tail;
    uint8_t  pad[2];
} lt_tslt_t;

/* ---- One class of configurable window ---- */

typedef struct {
    uint64_t bytes;
    uint64_t at;
    uint32_t n;
    uint32_t first;
    uint32_t lon;
    uint32_t bar;
} lt_tcls_t;

/* ---- State ---- */

typedef struct {
    lt_tslt_t slot[LT_MAX_TBAR];
    lt_tcls_t cls[LT_MAX_TCLS];
    uint8_t   cfg[LT_TP_CFG_BYTES];
    uint8_t   wm[LT_TP_CFG_BYTES];
    uint8_t   cm[LT_TP_CFG_BYTES];
    uint8_t   tcfg[LT_MAX_TCFG];
    uint64_t  span;
    uint32_t  cfgat;
    uint32_t  cfgn;
    uint32_t  ent;
    uint32_t  strd;
    uint32_t  nwin;
    uint32_t  nlk;
    uint32_t  addrb;
    lt_tprt_t part;
    uint8_t   up;
} lt_tpst_t;

extern lt_tpst_t LT_TS;

/* ---- Inside src/dev/pci ---- */

uint32_t lt_tg32(uint32_t off, uint32_t len);
void     lt_tp32(uint32_t off, uint32_t len, uint32_t v);
void     lt_twm(uint32_t off, uint32_t len, uint32_t w, uint32_t c);

lt_res_t lt_tslot(void);
void     lt_tbwm(void);
void     lt_tcaps(void);
lt_res_t lt_tmkcl(void);
lt_res_t lt_twndx(lt_tacc_t *t);
lt_res_t lt_ttxn(const lt_tacc_t *a, uint32_t len, lt_tntx_t *t);

#endif /* LT_TTP_PRIV_H */
