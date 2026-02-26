/*
 * lt_prm.h — the shape of a kernel's parameter block.
 *
 * What a launch has to hand a kernel, read out of the guest image rather
 * than assumed. Each front end fills one of these from its own container;
 * nothing here names a guest or a host.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_PRM_H
#define LT_PRM_H

#include "lt.h"

/* ---- Ceilings ---- */

#define LT_MAX_KPRM  64u
#define LT_MAX_KBLK  1024u

/* ---- What one parameter wants ---- */

typedef enum {
    LT_KK_NONE = 0,
    LT_KK_PTR,
    LT_KK_VAL,
    LT_KK_WORD,
    LT_KK_HID,
    LT_KK_COUNT
} lt_kkind_t;

typedef struct {
    uint32_t   off;
    uint32_t   siz;
    lt_kkind_t kind;
} lt_karg_t;

typedef struct {
    lt_karg_t a[LT_MAX_KPRM];
    uint32_t  n;
    uint32_t  base;
    uint32_t  size;
} lt_kprm_t;

/* ---- What a plain value is given ---- */

#define LT_K_VALUE  64u
#define LT_K_ALIGN  256u

/* ---- src/core ---- */

const char *lt_kknm(lt_kkind_t k);
lt_res_t    lt_kchk(const lt_kprm_t *p, const char *name);
uint32_t    lt_kbufs(const lt_kprm_t *p);
uint32_t    lt_kgap(const lt_kprm_t *p, uint32_t span);
lt_res_t    lt_kfill(uint8_t *blk, uint32_t cap, uint32_t *used,
                     const lt_kprm_t *p, uint64_t buf, uint32_t stride);

#endif /* LT_PRM_H */
