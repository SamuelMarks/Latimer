/*
 * lt_lnch.h — the launch block every host back end receives.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_LNCH_H
#define LT_LNCH_H

#include "lt.h"

/* ---- Ceilings ---- */

#define LT_MAX_KARG  64u
#define LT_MAX_HFN   16u
#define LT_MAX_XACC  32768u
#define LT_MAX_XFEN  5u

#define LT_X_ALL 0xFFFFFFFFFFFFFFFFull

/* ---- Launch ---- */

typedef struct {
    uint64_t arg[LT_MAX_KARG];
    uint64_t fn[LT_MAX_HFN];
    uint64_t slab;
    uint64_t gmem;
    uint32_t lsz[3];
    uint32_t gsz[3];
    uint32_t gid[3];
    uint32_t lid[3];
    uint64_t ocur;
    uint64_t oend;
    int64_t  obud;
    uint64_t olane;
    uint64_t xop;
    uint64_t xsrc;
    uint64_t xlan;
    uint64_t xstr;
    uint64_t xlst;
    uint64_t xcur;
    uint64_t xty;
    uint64_t xexe;
    uint64_t xa;
    uint64_t xb;
    uint64_t xc;
    uint64_t xwid;
    uint64_t xstp;
    uint64_t acc;
    int64_t  trap;
    uint64_t xres;
    uint64_t xrnd;
    uint64_t xbar;
    uint64_t xnow;
    uint64_t oins;
    uint64_t ofen;
    uint64_t flo[LT_MAX_XFEN];
    uint64_t fhi[LT_MAX_XFEN];
    uint64_t dsh;
} lt_lnch_t;

#endif /* LT_LNCH_H */
