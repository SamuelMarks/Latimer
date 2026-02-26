/*
 * lt_bhst.h — one guest kernel, lowered once and emitted for every GPU host.
 *
 * The block is also kept a second time with the fences a barrier's own
 * lowering puts either side of it removed, and a third time padded with
 * empty basic blocks, so what a fence and what a block boundary cost are
 * differences between two emissions rather than estimates.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_BHST_H
#define LT_BHST_H

#include "lt.h"
#include "lt_blk.h"
#include "lt_prm.h"
#include "lt_spv.h"

/* ---- Ceilings ---- */

#define LT_H_MAXIMG (8u * 1024u * 1024u)
#define LT_H_NBLK   3u
#define LT_H_FULL   0u
#define LT_H_BARE   1u
#define LT_H_WORK   2u
#define LT_H_NSPV   3u
#define LT_H_MAXPAD 64u

/* ---- What one emission came to ---- */

typedef struct {
    uint32_t nreg;
    uint32_t nsreg;
    uint32_t bytes;
    uint32_t nins;
    uint32_t nseg;
    uint32_t flow;
    uint32_t why;
} lt_hem_t;

/* ---- What the guest already was ---- */

typedef struct {
    uint32_t isa;
    uint32_t tgt;
    uint32_t nreg;
    uint32_t nsreg;
    uint32_t bytes;
    uint32_t nins;
    uint32_t smem;
} lt_hor_t;

/* ---- tests/bench ---- */

lt_res_t         lt_hopen(const char *path);
uint32_t         lt_hnk(void);
const char      *lt_hnm(uint32_t i);
lt_res_t         lt_hlow(const char *nm);
uint32_t         lt_hnfen(void);
uint32_t         lt_hnbar(void);
uint32_t         lt_hwave(void);
lt_res_t         lt_hpad(uint32_t src, uint32_t k);
lt_res_t         lt_hnull(void);
const lt_hor_t  *lt_horig(void);
const lt_kprm_t *lt_hprm(void);

lt_res_t lt_hnv(uint32_t w, lt_hem_t *e);
lt_res_t lt_hamd(uint32_t t11, uint32_t w, lt_hem_t *e);
lt_res_t lt_hspv(uint32_t sl, uint32_t w, uint32_t lanes, lt_hem_t *e);

const uint8_t   *lt_hcub(uint32_t *len);
const uint8_t   *lt_himg(uint32_t *len);
const lt_kmod_t *lt_hspm(uint32_t sl);
const lt_blk_t  *lt_hblk(uint32_t w);

#endif /* LT_BHST_H */
