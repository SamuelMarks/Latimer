/*
 * lt_noc.h — the network on chip a Tenstorrent ASIC is built around.
 *
 * Level 2 for this vendor. There is no command processor and no ring to
 * drain, so what a host does is reach one tile across the NoC, and that is
 * the surface here: a grid of tiles, a route between two of them, the read
 * and write requests a transaction is made of, and the address space the
 * receiving tile answers with. The grid, the layouts and the limits are
 * generated from spec/tt/noc.spec.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_NOC_H
#define LT_NOC_H

#include "lt.h"
#include "lt_dvc.h"
#include "noc_ids.h"

/* ---- Ceilings ---- */

#define LT_MAX_NBAK  64u
#define LT_MAX_NHOP  128u
#define LT_MAX_NDST  LT_NOC_MAXT

/* ---- One tile, by the coordinates the NoC it travels on uses ---- */

typedef struct {
    uint8_t x;
    uint8_t y;
} lt_tncr_t;

/* ---- What an address inside a tile turned out to be ---- */

typedef enum {
    LT_NA_NONE = 0,
    LT_NA_L1,
    LT_NA_DRAM,
    LT_NA_NIU,
    LT_NA_MMIO,
    LT_NA_COUNT
} lt_tnac_t;

/* ---- One request, as the initiator's registers describe it ---- */

typedef struct {
    uint64_t  addr;
    uint32_t  len;
    lt_tncr_t end;
    lt_tncr_t st;
    uint8_t   noc;
    uint8_t   type;
    uint8_t   mcast;
    uint8_t   resp;
    uint8_t   be;
    uint8_t   inl;
} lt_tntx_t;

/* ---- Coming up, and going back down ---- */

lt_res_t    lt_tnini(uint32_t part);
void        lt_tnrst(void);
int         lt_tnup(void);
uint32_t    lt_tnpt(void);
const char *lt_tnsrc(void);

/* ---- The grid ---- */

uint32_t    lt_tngw(void);
uint32_t    lt_tngh(void);
uint32_t    lt_tnkin(lt_tncr_t c);
uint32_t    lt_tncnt(uint32_t kind);
lt_tncr_t   lt_tnflp(lt_tncr_t c);

/* ---- Routing ---- */

uint32_t    lt_tnhop(uint32_t noc, lt_tncr_t a, lt_tncr_t b);
lt_res_t    lt_tnrte(uint32_t noc, lt_tncr_t a, lt_tncr_t b, lt_tncr_t *p,
                    uint32_t max, uint32_t *n);
int         lt_tnspn(uint32_t s, uint32_t e, uint32_t n, uint32_t v);
lt_res_t    lt_tnbdt(const lt_tntx_t *t, lt_tncr_t *d, uint32_t max,
                     uint32_t *n);

/* ---- What a tile answers, and what is behind it ---- */

uint32_t    lt_tncls(lt_tncr_t c, uint32_t noc, uint64_t a);
lt_res_t    lt_tnbak(lt_tncr_t c, uint64_t at, uint64_t n, uint8_t *p);
lt_res_t    lt_tnfnd(lt_tncr_t c, uint64_t a, uint64_t n, uint8_t **p);

/* ---- The transactions ---- */

uint64_t    lt_tnfld(uint64_t w, uint32_t b);
lt_res_t    lt_tnchk(const lt_tntx_t *t);
lt_res_t    lt_tnrd(const lt_tntx_t *t, void *dst);
lt_res_t    lt_tnwr(const lt_tntx_t *t, const void *src);

/* ---- What the part answers when the kernel driver is asked ---- */

uint32_t          lt_tnnp(void);
const lt_dprp_t  *lt_tnpr(uint32_t i);

#endif /* LT_NOC_H */
