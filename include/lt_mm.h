/*
 * lt_mm.h — litmus tests and the machinery that runs them.
 *
 * A test is a small concurrent program and the outcome to look for. What a
 * machine answers is a measurement, not a fact about the machine.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_MM_H
#define LT_MM_H

#include "lt.h"
#include "lt_ir.h"
#include "lt_blk.h"
#include "mm_test.h"

#define LT_LM_MAXLOC 8u
#define LT_LM_MAXREG 16u
#define LT_LM_NOBODY 255      /* a who no thread of a test matches */
#define LT_LM_STRIDE 128      /* bytes between one instance and the next */
#define LT_LM_NINST  64u     /* instances of a test run side by side */
#define LT_LM_STEP   512u     /* iterations between one instance and the next */

/* ---- The tests, as read from spec/mm ---- */

typedef struct {
    const char *name;
    uint8_t     space;
} lt_mloc_t;

typedef struct {
    const char *name;
    uint8_t     th;
} lt_mreg_t;

typedef struct {
    uint8_t loc;
    int32_t val;
} lt_mini_t;

typedef struct {
    uint8_t     th;
    lt_mkind_t  kind;
    int8_t      loc;
    int8_t      reg;
    uint8_t     ord;
    uint8_t     scp;
    int32_t     val;
} lt_mop_t;

typedef struct {
    uint8_t reg;
    int32_t val;
} lt_mcnd_t;

typedef struct {
    const char *name;
    uint8_t     place;
    uint8_t     nth;
    uint8_t     iloc;
    uint8_t     nloc;
    uint8_t     ireg;
    uint8_t     nreg;
    uint8_t     iini;
    uint8_t     nini;
    uint8_t     iop;
    uint8_t     nop;
    uint8_t     icnd;
    uint8_t     ncnd;
} lt_mtst_t;

extern const lt_mloc_t   lt_lm_loc[];
extern const lt_mreg_t   lt_lm_reg[];
extern const lt_mini_t   lt_lm_ini[];
extern const lt_mop_t    lt_lm_op[];
extern const lt_mcnd_t   lt_lm_cnd[];
extern const lt_mtst_t   lt_lm_test[];
extern const uint32_t    lt_lm_ntest;
extern const char *const lt_lm_src;

/* ---- What the model allows, from gen/ltherd.ml ---- */

typedef struct {
    const char *model;
    const char *test;
    uint8_t     place;
    uint8_t     exists;
    uint16_t    istate;
    uint16_t    nstate;
} lt_mallow_t;

typedef struct {
    const char *name;
    const char *source;
    const char *role;
} lt_mmod_t;

typedef struct {
    const char *guest;
    const char *host;
    const char *test;
    uint8_t     place;
    uint8_t     within;
    uint8_t     exists;
    uint16_t    istate;
    uint16_t    nstate;
} lt_mlow_t;

typedef struct {
    const char *model;
    const char *target;
    const char *sect;
} lt_mgen_t;

extern const lt_mmod_t   lt_lm_model[];
extern const lt_mgen_t   lt_lm_gen[];
extern const uint32_t    lt_lm_nmodel;
extern const uint32_t    lt_lm_ngen;
extern const char *const lt_lm_astate[];
extern const lt_mallow_t lt_lm_allow[];
extern const lt_mlow_t   lt_lm_low[];
extern const uint32_t    lt_lm_allown;
extern const uint32_t    lt_lm_lown;
extern const uint32_t    lt_lm_astaten;

/* ---- src/mm ---- */

typedef enum {
    LT_MD_SAME,
    LT_MD_WEAKER,
    LT_MD_STRONGER,
    LT_MD_APART,
    LT_MD_ABSENT
} lt_mdiff_t;

lt_res_t lt_mbld(const lt_mtst_t *t, uint32_t th, lt_blk_t *b);
lt_res_t lt_mkrn(const lt_mtst_t *t, uint32_t pl, uint32_t wave,
                 lt_blk_t *b);

const char *lt_msrc(const char *model);
const char *lt_msect(const char *model, const char *target);
const lt_mallow_t *lt_mfind(const char *model, const char *test, uint32_t pl);
const lt_mlow_t *lt_mlfnd(const char *guest, const char *host,
                          const char *test, uint32_t pl);
uint32_t lt_mlout(const char *host);
lt_mdiff_t lt_mdiff(const char *from, const char *to, const char *test,
                    uint32_t pl);

#endif /* LT_MM_H */
