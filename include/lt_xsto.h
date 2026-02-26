/*
 * lt_xsto.h — the translation arena and the store over it.
 *
 * One arena mapped at init and bump-allocated forward, holding packed
 * translations in exactly the layout they take on disk, so the audit
 * trail and the cache are the same bytes.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_XSTO_H
#define LT_XSTO_H

#include "lt.h"
#include "lt_blk.h"

/* ---- Ceilings ---- */

#define LT_MAX_XARN  (32u * 1024u * 1024u)
#define LT_MAX_XENT  64u
#define LT_MAX_XDIR  192u
#define LT_MAX_XPATH 256u
#define LT_MAX_XADM  128u

/* ---- Record layout ---- */

#define LT_X_MAGIC   0x3158544Cu
#define LT_X_VER     2u
#define LT_X_HLEN    240u
#define LT_X_ILEN    36u
#define LT_X_LLEN    28u
#define LT_X_MAXREC  (LT_X_HLEN + LT_MAX_BINS * LT_X_ILEN \
                      + LT_MAX_BLBL * LT_X_LLEN)

/* ---- Store flags ---- */

#define LT_XF_DISK   0x01u
#define LT_XF_VFY    0x02u

/* ---- Identity ---- */

typedef struct {
    uint64_t h1;
    uint64_t h2;
    uint32_t clen;
    uint32_t opt;
    uint16_t isa;
    uint16_t tgt;
    uint16_t host;
    char     name[LT_MAX_NAME];
} lt_xkey_t;

typedef enum {
    LT_XS_MISS = 0,
    LT_XS_HIT  = 1
} lt_xsr_t;

/* ---- What a host said about a translation ---- */

typedef enum {
    LT_XA_NONE = 0,
    LT_XA_OK   = 1,
    LT_XA_NO   = 2
} lt_xadr_t;

/* ---- src/xlat: the arena ---- */

void     lt_xaini(void *base, size_t n);
void    *lt_xabmp(size_t n, size_t align);
void     lt_xafls(void);
size_t   lt_xause(void);
size_t   lt_xacap(void);
uint32_t lt_xagen(void);
int      lt_xaown(const void *p);

/* ---- src/xlat: identity and the record ---- */

void     lt_xkini(lt_xkey_t *k, uint32_t isa, uint32_t tgt, uint32_t host,
                  uint32_t opt, const char *name, const uint8_t *code,
                  uint32_t n);
int      lt_xkeq(const lt_xkey_t *a, const lt_xkey_t *b);
void     lt_xkpth(char *out, size_t n, const char *dir, const lt_xkey_t *k);

uint32_t lt_xflen(const lt_blk_t *b);
lt_res_t lt_xwrec(uint8_t *p, uint32_t n, const lt_xkey_t *k,
                  const lt_blk_t *b);
lt_res_t lt_xrrec(lt_blk_t *b, lt_xkey_t *k, const uint8_t *p, uint32_t n);
uint64_t lt_xdig(const lt_blk_t *b);
int      lt_xbeq(const lt_blk_t *a, const lt_blk_t *b);

/* ---- src/xlat: the store ---- */

lt_res_t lt_xsini(const char *dir, uint32_t flags);
void     lt_xsclr(void);
lt_xsr_t lt_xsget(lt_blk_t *b, const lt_xkey_t *k);
lt_res_t lt_xsput(const lt_xkey_t *k, const lt_blk_t *b);
uint32_t lt_xsn(void);
uint32_t lt_xshit(void);
uint32_t lt_xsmis(void);
uint32_t lt_xsfls(void);
int      lt_xvfyon(void);

/* ---- src/xlat: admission ---- */

void      lt_xadm(const lt_xkey_t *k, uint16_t why);
lt_xadr_t lt_xadq(const lt_xkey_t *k, uint16_t *why);
uint32_t  lt_xadn(void);

#endif /* LT_XSTO_H */
