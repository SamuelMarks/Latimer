/*
 * lt_obs.h — what Latimer saw while it ran.
 *
 * A bounded ordered stream every layer writes and anything may read.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_OBS_H
#define LT_OBS_H

#include "lt.h"
#include "obs_ids.h"
#include <stdio.h>

/* ---- Ceilings ---- */

#define LT_MAX_OBS   4096u
#define LT_MAX_OTRC  32768u

/* ---- Generated vocabulary ---- */

typedef struct {
    uint16_t    ev;
    uint32_t    cls;
    const char *name;
    const char *text;
} lt_omsg_t;

extern const lt_omsg_t   lt_obs_ev[];
extern const uint32_t    lt_obs_evn;
extern const char *const lt_obs_src;

/* ---- Record ---- */

typedef struct {
    uint16_t ev;
    uint16_t lane;
    uint32_t at;
    uint64_t a;
    uint64_t b;
} lt_orec_t;

/* ---- What emitted code writes ---- */

typedef struct {
    uint32_t w;
    uint32_t lane;
} lt_otrc_t;

/* ---- src/obs ---- */

void             lt_oclr(void);
void             lt_oarm(uint32_t cls);
uint32_t         lt_omask(void);
int              lt_oon(uint16_t ev);
void             lt_olane(uint32_t lane);
void             lt_oput(uint16_t ev, uint32_t at, uint64_t a, uint64_t b);
uint32_t         lt_on(void);
uint64_t         lt_otot(void);
uint64_t         lt_olost(void);
const lt_orec_t *lt_oat(uint32_t k);
const char      *lt_oname(uint16_t ev);
const char      *lt_otext(uint16_t ev);
uint32_t         lt_ocls(uint16_t ev);
void             lt_odrn(const lt_otrc_t *r, uint32_t n);
void             lt_olose(uint64_t n);
void             lt_odump(FILE *f);

#define LT_OBS(e, at, a, b) lt_oput((e), (at), (a), (b))

#endif /* LT_OBS_H */
