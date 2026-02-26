/*
 * lt_ttp.h — the Tenstorrent PCIe boundary.
 *
 * The second function this tree presents, and a different shape from the
 * first. Its apertures are windows onto the address space of a tile on the
 * NoC, and the array that says which tile a window reaches lives inside the
 * first aperture, so decoding an address is two steps rather than one.
 * Layouts and identity are generated from spec/tt and spec/pci; the function
 * that answers with them is src/dev/pci.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_TTP_H
#define LT_TTP_H

#include "lt.h"
#include "pci_ids.h"
#include "ttdev_ids.h"
#include "ttpci_ids.h"

/* ---- Ceilings ---- */

#define LT_MAX_TBAR  6u
#define LT_MAX_TWIN  210u
#define LT_MAX_TCFG  2648u
#define LT_MAX_TCLS  3u

/* ---- Which part the function is presenting ---- */

typedef enum {
    LT_TT_NONE = 0,
    LT_TT_WORM,
    LT_TT_BLACK,
    LT_TT_COUNT
} lt_tprt_t;

/* ---- What an address off the bus landed in ---- */

typedef enum {
    LT_TA_NONE = 0,
    LT_TA_WIN,
    LT_TA_TCFG,
    LT_TA_STRD,
    LT_TA_NIU0,
    LT_TA_NIU1,
    LT_TA_ARC,
    LT_TA_DMA,
    LT_TA_DMACH,
    LT_TA_IATU,
    LT_TA_CTL,
    LT_TA_RSVD,
    LT_TA_COUNT
} lt_tap_t;

typedef struct {
    uint64_t off;
    uint32_t bar;
    uint32_t win;
    uint32_t len;
    lt_tap_t apr;
} lt_tacc_t;

/* ---- Where one window points ---- */

typedef struct {
    uint64_t addr;
    uint32_t nbits;
    uint8_t  xe;
    uint8_t  ye;
    uint8_t  xs;
    uint8_t  ys;
    uint8_t  noc;
    uint8_t  mcast;
    uint8_t  order;
    uint8_t  svc;
} lt_ttgt_t;

/* ---- Fields ---- */

uint64_t  lt_tfld(uint64_t w, uint32_t b, uint32_t base);
uint32_t  lt_tput(uint32_t w, uint32_t b, uint32_t v);
uint32_t  lt_tmsk(uint32_t b);

/* ---- Coming up, and going back down ---- */

lt_res_t  lt_tpini(lt_tprt_t p);
void      lt_tprst(void);
int       lt_tpup(void);
lt_tprt_t lt_tpart(void);
uint32_t  lt_tpspd(void);

/* ---- Configuration space ---- */

uint32_t  lt_tpcrd(uint32_t off, uint32_t len);
lt_res_t  lt_tpcwr(uint32_t off, uint32_t len, uint32_t v);

/* ---- The apertures ---- */

lt_res_t  lt_tpdec(uint64_t addr, uint32_t len, lt_tacc_t *t);
uint64_t  lt_tpbat(uint32_t bar);
uint64_t  lt_tpbsz(uint32_t bar);
int       lt_tpmen(void);
int       lt_tpbme(void);

/* ---- The configurable windows ---- */

uint32_t  lt_tpnw(void);
uint64_t  lt_twsz(uint32_t win);
uint64_t  lt_twat(uint32_t win);
uint32_t  lt_twlo(uint32_t win);
uint32_t  lt_twcrd(uint32_t off);
lt_res_t  lt_twcwr(uint32_t off, uint32_t v);
lt_res_t  lt_twtgt(uint32_t win, uint64_t off, lt_ttgt_t *t);

/* ---- One access off the bus ---- */

uint32_t  lt_tprd(uint64_t addr, uint32_t len);
lt_res_t  lt_tpwr(uint64_t addr, uint32_t len, uint32_t v);

/* ---- Reset, and what a reset has to preserve ---- */

lt_res_t  lt_tplnk(void);
lt_res_t  lt_tpsav(uint8_t *b, uint32_t n);
lt_res_t  lt_tpres(const uint8_t *b, uint32_t n);
uint32_t  lt_tpnlk(void);
lt_res_t  lt_tpirq(void);

#endif /* LT_TTP_H */
