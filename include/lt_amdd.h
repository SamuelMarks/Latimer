/*
 * lt_amdd.h — the installed ROCm stack as a backing engine.
 *
 * src/be/amd turns Lingua into gfx942 in a code object. This is the other
 * half of running one: the AMD card HIP found, one slab of memory mapped for
 * both host and device, and a launch through hipModuleLaunchKernel. The AMD
 * twin of lt_nvd.h.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_AMDD_H
#define LT_AMDD_H

#include "lt.h"

/* ---- Ceilings ---- */

#define LT_MAX_ADARN (2048u * 1024u * 1024u)
#define LT_MAX_ADARG 64u
#define LT_MAX_ADLDS (64u * 1024u) /* per cdna3-isa 2.2.1 */

/* ---- The runtime's entry points ---- */

typedef int lt_adres_t;

typedef void       (*lt_adany_t)(void);
typedef lt_adres_t (*lt_adini_t)(unsigned);
typedef lt_adres_t (*lt_adcnt_t)(int *);
typedef lt_adres_t (*lt_adsel_t)(int);
typedef lt_adres_t (*lt_adnam_t)(char *, int, int);
typedef lt_adres_t (*lt_adhal_t)(void **, size_t, unsigned);
typedef lt_adres_t (*lt_admod_t)(void **, const void *);
typedef lt_adres_t (*lt_adfun_t)(void **, void *, const char *);
typedef lt_adres_t (*lt_adlch_t)(void *, unsigned, unsigned, unsigned,
                                 unsigned, unsigned, unsigned, unsigned,
                                 void *, void **, void **);
typedef lt_adres_t (*lt_adsyn_t)(void);

/* ---- What the card is holding ---- */

typedef struct {
    void    *mod;
    void    *fn;
    uint32_t np;
    uint32_t smem;
    uint32_t gsz;
    void    *gp;
    uint32_t trp;
    void    *tp;
} lt_adm_t;

/* ---- src/be/amd ---- */

int         lt_adup(void);
lt_res_t    lt_adbup(void);
void       *lt_adarn(uint64_t n, uint64_t align);
void        lt_adclr(void);
int         lt_adown(const void *p);
lt_res_t    lt_adld(lt_adm_t *m, const uint8_t *obj, const char *name,
                    uint32_t np, uint32_t smem, uint32_t gsz,
                    const uint8_t *gdat, uint32_t trp);
lt_res_t    lt_adrun(const lt_adm_t *m, const uint64_t *arg, uint32_t na,
                     const uint32_t *g, const uint32_t *l, uint32_t shm);
lt_res_t    lt_adfen(void);
const char *lt_adnm(void);

#endif /* LT_AMDD_H */
