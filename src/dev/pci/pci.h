/*
 * pci.h — the function's own state, shared inside src/dev/pci and nowhere
 * else. Not an interface; lt_pci.h is the interface.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_PCI_PRIV_H
#define LT_PCI_PRIV_H

#include "lt_pci.h"
#include "lt_why.h"
#include "lt_obs.h"
#include "model_ids.h"
#include "mmap_ids.h"

/* ---- One slot of the type 0 header ---- */

typedef struct {
    uint64_t size;
    uint32_t lo;
    uint8_t  apr;
    uint8_t  wide;
    uint8_t  tail;
    uint8_t  pad;
} lt_pslt_t;

/* ---- State ---- */

typedef struct {
    lt_dvst_t *dev;
    lt_pslt_t  slot[LT_MAX_PSLT];
    uint8_t    cfg[LT_PD_CFG_BYTES];
    uint8_t    wm[LT_PD_CFG_BYTES];
    uint8_t    cm[LT_PD_CFG_BYTES];
    uint8_t    rom[LT_PD_ROM_BYTES];
    uint32_t   romn;
    uint32_t   tbl[LT_MAX_PVEC * 4u];
    uint32_t   pba;
    uint32_t   pend;
    uint32_t   nflr;
    uint8_t    up;
} lt_pcst_t;

extern lt_pcst_t LT_PS;

/* ---- Inside src/dev/pci ---- */

uint32_t lt_pg32(uint32_t off, uint32_t len);
void     lt_pp32(uint32_t off, uint32_t len, uint32_t v);
void     lt_pwm(uint32_t off, uint32_t len, uint32_t w, uint32_t c);

void     lt_pslot(void);
void     lt_pbwm(void);
void     lt_pcaps(void);
lt_res_t lt_prbar(uint32_t ctl);
lt_res_t lt_prini(void);
void     lt_pmxcl(void);

#endif /* LT_PCI_PRIV_H */
