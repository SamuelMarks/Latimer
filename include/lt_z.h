/*
 * lt_z.h — the z/Architecture host, which emits HLASM rather than bytes.
 *
 * Every other back end writes machine code. This one writes assembler and
 * lets z390 or HLASM finish the job, which costs speed and buys a host you
 * can read, and one that runs on a laptop through an emulator.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_Z_H
#define LT_Z_H

#include "lt.h"
#include "lt_blk.h"
#include "lt_prm.h"
#include <stdio.h>

/* ---- Ceilings ---- */

#define LT_Z_LANES  16u
#define LT_Z_WORDS  256u
#define LT_Z_BAR    30u
#define LT_Z_DEP    16u

/* ---- Module ---- */

typedef struct {
    FILE            *out;
    const lt_kprm_t *prm;
    uint32_t         nerr;
    uint32_t         seq;
    uint32_t         lanes;
    uint32_t         wave;
    uint32_t         nbar;
    uint32_t         kbar;
    uint32_t         nexec;
    uint32_t         edep;
    uint32_t         nlan;
    uint32_t         nbit;
    uint32_t         ntrap;
    uint32_t         stride;
    uint32_t         smem;
    uint32_t         reso;
    uint32_t         execo;
    uint32_t         xexo;
    uint32_t         xsno;
    uint32_t         lmo;
    uint32_t         lmbo;
    uint32_t         lmsz;
    uint32_t         lstp;
    uint32_t         pitc;
    uint32_t         wlan;
    uint32_t         wsh;
    uint32_t         vmaj;
} lt_zmod_t;

/* ---- src/be/z ---- */

void     lt_zini(lt_zmod_t *z, FILE *out, uint32_t lanes,
                 const lt_kprm_t *p);
lt_res_t lt_zemit(lt_zmod_t *z, const lt_blk_t *b, const char *name);

#endif /* LT_Z_H */
