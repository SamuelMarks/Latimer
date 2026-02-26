/*
 * lt_abd.h — the abend dump for a refusal.
 *
 * A record says what stopped. This is the artefact you post to somebody
 * who does not have the machine, in Booth's layout so one reader serves
 * both projects.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_ABD_H
#define LT_ABD_H

#include "lt.h"
#include "lt_blk.h"
#include "lt_why.h"
#include "abd_ids.h"
#include <stdio.h>

/* ---- Ceilings ---- */

#define LT_MAX_AFN   32u
#define LT_MAX_AMAP  32u
#define LT_MAX_ASNP  256u
#define LT_MAX_ARAW  16u
#define LT_MAX_ATAIL 8u
#define LT_MAX_ALAB  32u
#define LT_MAX_ATXT  96u
#define LT_MAX_AVAL  1024u
#define LT_MAX_ANEAR 64u

/* ---- Region flags ---- */

#define LT_ABF_RW   0x1u
#define LT_ABF_RX   0x2u
#define LT_ABF_ARG  0x4u

/* ---- Generated ---- */

typedef struct {
    uint16_t    code;
    const char *name;
    const char *stage;
    uint16_t    lo;
    uint16_t    hi;
    const char *text;
} lt_amsg_t;

extern const lt_amsg_t   lt_abd_msg[];
extern const uint32_t    lt_abd_msgn;
extern const char *const lt_abd_src;

typedef struct {
    const char *isa;
    const char *tab;
    const char *src;
} lt_pent_t;

extern const lt_pent_t lt_prov[];
extern const uint32_t  lt_provn;

/* ---- Parts ---- */

typedef struct {
    uint64_t base;
    uint64_t size;
    uint32_t fl;
    char     lab[LT_MAX_ALAB];
} lt_areg_t;

typedef struct {
    char     name[LT_MAX_NAME];
    uint32_t at;
} lt_afrm_t;

typedef struct {
    uint32_t entry;
    uint32_t size;
    uint32_t cbank;
    uint32_t cbase;
    uint32_t psize;
    uint32_t smem;
    uint32_t lmem;
} lt_akd_t;

/* ---- The dump ---- */

typedef struct {
    uint16_t  code;
    uint32_t  reason;

    char      isa[LT_MAX_ALAB];
    char      tgt[LT_MAX_ALAB];
    char      hst[LT_MAX_ALAB];
    char      kern[LT_MAX_NAME];
    char      img[LT_MAX_NAME];

    lt_wrec_t rec[LT_MAX_WHY];
    uint32_t  nrec;
    uint32_t  lost;

    uint8_t   hasat;
    uint32_t  off;
    uint8_t   raw[LT_MAX_ARAW];
    uint32_t  nraw;
    char      dis[LT_MAX_ATXT];

    lt_afrm_t fn[LT_MAX_AFN];
    uint32_t  nfn;

    uint8_t   hasblk;
    uint32_t  nins;
    uint32_t  nval;
    uint32_t  nlbl;
    uint32_t  nterm;
    uint32_t  wave;
    uint32_t  lmem;
    uint32_t  smem;
    lt_bin_t  tail[LT_MAX_ATAIL];
    uint32_t  tidx[LT_MAX_ATAIL];
    uint32_t  ntail;

    uint8_t   haskd;
    lt_akd_t  kd;

    lt_areg_t map[LT_MAX_AMAP];
    uint32_t  nmap;
    uint32_t  lostm;

    uint8_t   pth;

    uint8_t   haslan;
    uint32_t  lane;
    uint32_t  group;
    uint32_t  opat;
    uint64_t  ran;
    uint64_t  val[LT_MAX_AVAL];
    uint32_t  nvals;
    uint32_t  lostv;

    uint8_t   hastea;
    uint64_t  tea;
    uint8_t   hasnr;
    char      nrlab[LT_MAX_ALAB];
    uint64_t  nroff;
    uint64_t  nrbase;
    uint8_t   nrb[LT_MAX_ANEAR];
    uint32_t  nnear;

    uint8_t   hasdsp;
    uint32_t  grid[3];
    uint32_t  blk[3];
    uint8_t   snap[LT_MAX_ASNP];
    uint32_t  nsnap;
    uint32_t  argsz;
} lt_abd_t;

/* ---- src/why ---- */

void        lt_abini(lt_abd_t *A);
void        lt_abgst(lt_abd_t *A, const char *isa, const char *tgt,
                    const char *kern, const char *img);
void        lt_abhst(lt_abd_t *A, const char *hst);
void        lt_absnp(lt_abd_t *A);
void        lt_abat(lt_abd_t *A, uint32_t off, const void *raw, uint32_t n,
                   const char *dis);
void        lt_abfn(lt_abd_t *A, const char *name, uint32_t at);
void        lt_abblk(lt_abd_t *A, const lt_blk_t *b);
void        lt_abkd(lt_abd_t *A, const lt_akd_t *kd);
void        lt_abtrk(lt_abd_t *A, uint64_t base, uint64_t size, uint32_t fl,
                    const char *lab);
void        lt_abtea(lt_abd_t *A, uint64_t tea);
void        lt_abdsp(lt_abd_t *A, const uint32_t *grid, const uint32_t *blk,
                    const void *args, uint32_t n);
void        lt_abpth(lt_abd_t *A, const lt_blk_t *b, const uint32_t *at,
                    uint32_t n);
void        lt_ablan(lt_abd_t *A, uint32_t lane, uint32_t grp, uint32_t at,
                    uint64_t ran);
void        lt_abval(lt_abd_t *A, const uint64_t *v, uint32_t n);
void        lt_abnr(lt_abd_t *A, const char *lab, uint64_t off,
                   uint64_t base, const void *b, uint32_t n);

uint16_t    lt_abcod(uint16_t w);
const char *lt_abnam(uint16_t a);
const char *lt_abtxt(uint16_t a);
const char *lt_abstg(uint16_t a);

int         lt_abdmp(const lt_abd_t *A, FILE *f);
int         lt_abfil(const lt_abd_t *A, const char *path);

#endif /* LT_ABD_H */
