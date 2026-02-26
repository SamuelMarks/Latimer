/*
 * lt_nvd.h — the installed driver as a backing engine.
 *
 * src/be/nv turns Lingua into SASS in a cubin. This is the other half of
 * running one: the card the driver found, one slab of memory it shares with
 * the process, and a launch.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_NVD_H
#define LT_NVD_H

#include "lt.h"
#include "lt_nv.h"

/* ---- Ceilings ---- */

#define LT_MAX_NDARN (8u * 1024u * 1024u)
#define LT_MAX_NDARG 8u

/* ---- The driver's entry points ---- */

typedef int      lt_ndres_t;

typedef void       (*lt_ndany_t)(void);
typedef lt_ndres_t (*lt_ndini_t)(unsigned);
typedef lt_ndres_t (*lt_nddev_t)(int *, int);
typedef lt_ndres_t (*lt_ndnam_t)(char *, int, int);
typedef lt_ndres_t (*lt_ndatt_t)(int *, int, int);
typedef lt_ndres_t (*lt_ndctx_t)(void **, unsigned, int);
typedef lt_ndres_t (*lt_ndmod_t)(void **, const void *);
typedef lt_ndres_t (*lt_ndfun_t)(void **, void *, const char *);
typedef lt_ndres_t (*lt_ndhal_t)(void **, size_t, unsigned);
typedef lt_ndres_t (*lt_ndlch_t)(void *, unsigned, unsigned, unsigned,
                                 unsigned, unsigned, unsigned, unsigned,
                                 void *, void **, void **);
typedef lt_ndres_t (*lt_ndsyn_t)(void);

/* ---- What the card is holding ---- */

typedef struct {
    void    *mod;
    void    *fn;
    uint32_t np;
} lt_ndm_t;

/* ---- src/be/nv ---- */

int         lt_ndup(void);
lt_res_t    lt_ndbup(void);
void       *lt_ndarn(uint64_t n, uint64_t align);
void        lt_ndclr(void);
int         lt_ndown(const void *p);
lt_res_t    lt_ndld(lt_ndm_t *m, const uint8_t *cub, const lt_nvk_t *k);
lt_res_t    lt_ndrun(const lt_ndm_t *m, const uint64_t *arg, uint32_t na,
                     const uint32_t *g, const uint32_t *l, uint32_t shm);
lt_res_t    lt_ndfen(void);
const char *lt_ndnm(void);

#endif /* LT_NVD_H */
