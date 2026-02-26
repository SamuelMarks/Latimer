/*
 * lt_evex.h — the EVEX prefix, and the bytes that follow it.
 *
 * An encoder and nothing else. It writes into a buffer the caller owns,
 * names no back end and reads no block, so an assay can drive it directly.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_EVEX_H
#define LT_EVEX_H

#include "lt.h"
#include "x86_evex.h"

/* ---- Ceilings ---- */

#define LT_MAX_EVLN  15u
#define LT_MAX_EVREG 32u
#define LT_MAX_EVMSK 8u

/* ---- Operand sentinels ---- */

#define LT_EV_NOV    32u
#define LT_EV_NOX    32u
#define LT_EV_NOB    32u

/* ---- Vector length, and the rounding modes L'L reads as ---- */

#define LT_EV_L128   0u
#define LT_EV_L256   1u
#define LT_EV_L512   2u

#define LT_EV_RNE    0u
#define LT_EV_RDN    1u
#define LT_EV_RUP    2u
#define LT_EV_RZ     3u

/* ---- Where the operand lives ---- */

typedef enum {
    LT_EA_REG,
    LT_EA_MEM,
    LT_EA_RIP
} lt_eadr_t;

/* ---- One instruction ---- */

typedef struct {
    uint8_t   map;
    uint8_t   pp;
    uint8_t   w;
    uint8_t   op;
    uint8_t   tup;
    uint8_t   ll;
    uint8_t   bc;
    uint8_t   z;
    uint8_t   aaa;
    uint8_t   reg;
    uint8_t   vvv;
    uint8_t   rm;
    uint8_t   idx;
    uint8_t   scale;
    uint8_t   adr;
    uint8_t   nimm;
    uint8_t   imm;
    int32_t   disp;
} lt_ev_t;

/* ---- src/be/x86 ---- */

void     lt_evini(lt_ev_t *e);
uint32_t lt_evtup(uint8_t tup, uint8_t w, uint8_t bc, uint8_t ll);
uint32_t lt_evenc(uint8_t *out, uint32_t cap, const lt_ev_t *e);
int      lt_evhas(void);

#endif /* LT_EVEX_H */
