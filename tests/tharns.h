/*
 * tharns.h — Latimer test harness.
 *
 * Lifted from Kahu, with per-test isolation added because this one
 * generates code and then jumps into it.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef THARNS_H
#define THARNS_H

#include "lt.h"
#include "lt_blk.h"
#include "lt_lnch.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef void (*tfunc_t)(void);

typedef struct {
    const char *tname;
    const char *tfam;
    int         tnum;
    const char *tdesc;
    tfunc_t     func;
} tcase_t;

#define TH_MAXTS  4096
#define TH_BUFSZ  8192
#define TH_NAMEW  8
#define TH_DESCW  46
#define TH_TMOUT  10000

#define TH_XPASS  0
#define TH_XFAIL  1
#define TH_XSKIP  3

extern tcase_t th_list[];
extern int th_cnt, th_over;
extern int npass, nfail, nskip;

/* ---- Self-registration ---- */

#define TH_REG(fam, num, desc, fn) \
    __attribute__((constructor)) static void reg_##fn(void) { \
        if (th_cnt < TH_MAXTS) \
            th_list[th_cnt++] = (tcase_t){#fn, fam, num, desc, fn}; \
        else \
            th_over++; \
    }

/* ---- Assertions ---- */

#define CHECK(x) do { if (!(x)) { \
    printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); \
    nfail++; return; } } while(0)

#define CHEQ(a, b)   CHECK((a) == (b))
#define CHNE(a, b)   CHECK((a) != (b))
#define CHSTR(a, b)  CHECK(strcmp((a),(b)) == 0)
#define PASS()       do { npass++; } while(0)
#define SKIP(r)      do { nskip++; printf("  SKIP: %s\n", r); return; } while(0)

#define CHSUB(hay, needle) do { \
    if (strstr((hay), (needle)) == NULL) { \
        printf("  FAIL %s:%d: \"%s\" does not contain \"%s\"\n", \
               __FILE__, __LINE__, (hay), (needle)); \
        nfail++; return; \
    } } while(0)

#define CHEQX(a, b) do { \
    unsigned _a = (unsigned)(a), _b = (unsigned)(b); \
    if (_a != _b) { \
        printf("  FAIL %s:%d: 0x%08X != 0x%08X\n", __FILE__, __LINE__, _a, _b); \
        nfail++; return; \
    } } while(0)

#define CHEQI(a, b) do { \
    long _a = (long)(a), _b = (long)(b); \
    if (_a != _b) { \
        printf("  FAIL %s:%d: %ld != %ld\n", __FILE__, __LINE__, _a, _b); \
        nfail++; return; \
    } } while(0)

/* ---- Output capture ---- */

int th_cap(void (*fn)(FILE *, const void *), const void *arg,
           char *buf, int max);

/* ---- The native back end ---- */

#if defined(__x86_64__) || defined(_M_X64) || defined(__aarch64__) || defined(__riscv)
#define TH_NEEDHOST() ((void)0)
#else
#define TH_NEEDHOST() SKIP("no native back end on this host")
#endif

#if defined(__x86_64__) || defined(_M_X64)
#define TH_NEEDX86() ((void)0)
#else
#define TH_NEEDX86() SKIP("not an x86-64 host")
#endif

int th_emit(const lt_blk_t *b);
int th_go(lt_lnch_t *l);

/* ---- Synthetic images ---- */

uint32_t th_img(uint8_t *buf, uint32_t max, lt_isa_t isa, uint16_t etype,
                uint32_t eflags, const uint32_t *code, uint32_t ndw);
uint32_t th_cub(uint8_t *buf, uint32_t max, const char *kn,
                const uint8_t *code, uint32_t clen, uint32_t cb0,
                uint32_t smem, uint32_t lmem);

typedef struct {
    uint32_t off;
    uint32_t type;
    uint32_t sym;
    int64_t  add;
} th_rel_t;

typedef struct {
    const char    *kn;
    const uint8_t *code;
    uint32_t       clen;
    const char    *fnm;
    const uint8_t *fcode;
    uint32_t       flen;
    const th_rel_t *rel;
    uint32_t       nrel;
    uint32_t       cb0;
    const uint8_t  *bank;
    uint32_t       blen;
    uint32_t       bnum;
    const th_rel_t *brel;
    uint32_t       nbrel;
    const char     *unm;
    const uint8_t  *glb;
    uint32_t        glen;
    uint64_t        gval;
} th_cub2_t;

uint32_t th_cub2(uint8_t *buf, uint32_t max, const th_cub2_t *d);

/* ---- Isolation ---- */

#define TH_CRASH  (-1)
#define TH_HUNG   (-2)

int th_spawn(const char *exe, const char *name);
void th_dset(const char *set);

#endif
