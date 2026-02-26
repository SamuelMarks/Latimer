/*
 * lt_reg.h — the register file, the doorbells and the command processor.
 *
 * What the amdgpu kernel driver reaches. A write lands in a block of one
 * version, and the ASIC is nothing more than a list of those blocks read
 * off the discovery table the model puts in its own VRAM.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_REG_H
#define LT_REG_H

#include "lt.h"
#include "lt_dvc.h"
#include "reg_ids.h"

/* ---- Ceilings ---- */

#define LT_MAX_RQ     16u
#define LT_MAX_RHQD   4u
#define LT_MAX_RVAL   1024u
#define LT_MAX_RPKT   256u
#define LT_MAX_RSPIN  65536u
#define LT_MAX_RPROC  8u
#define LT_MAX_RDISC  10240u

/* ---- What a hardware queue is ---- */

#define LT_RQ_NONE  0u
#define LT_RQ_KIQ   1u
#define LT_RQ_MES   2u
#define LT_RQ_GFX   3u
#define LT_RQ_COMP  4u
#define LT_RQ_AQL   5u

typedef struct {
    uint64_t ring;
    uint64_t rptr;
    uint64_t wptr;
    uint64_t mqd;
    uint64_t rd;
    uint64_t wr;
    uint32_t ndw;
    uint32_t dbidx;
    uint32_t vmid;
    uint32_t coreq;
    uint32_t kind;
    uint32_t me;
    uint32_t pipe;
    uint32_t queue;
    uint32_t nlast;
    uint16_t why;
    uint8_t  live;
    uint8_t  dead;
    uint8_t  last[LT_MAX_RPKT];
} lt_rq_t;

/* ---- A register the driver wrote and may read back ---- */

typedef struct {
    uint32_t abs;
    uint32_t val;
} lt_rval_t;

/* ---- src/dev/reg ---- */

lt_res_t           lt_rgini(const char *asic);
void               lt_rgrst(void);
const lt_rgasic_t *lt_rgpck(void);
const lt_rgblk_t  *lt_rgblk(lt_rblk_t b);
uint32_t           lt_rgrd(uint32_t off);
lt_res_t           lt_rgwr(uint32_t off, uint32_t v);
lt_res_t           lt_rgdb(uint32_t idx, uint64_t v);
lt_res_t           lt_rgirq(uint32_t client, uint32_t src, uint32_t ring,
                            uint32_t vmid, uint32_t pasid, const uint32_t *d);
uint32_t           lt_rgint(void);
const lt_rq_t     *lt_rgq(uint32_t dbidx);
uint32_t           lt_rgnq(void);
int                lt_rgabd(uint32_t dbidx, lt_abd_t *A);
const char        *lt_rgnam(uint32_t off, lt_rblk_t *blk);
uint32_t           lt_rgabs(lt_rblk_t blk, uint32_t code);
uint32_t           lt_rgfld(uint32_t w, uint32_t b);
uint32_t           lt_rgput(uint32_t w, uint32_t b, uint32_t v);
uint64_t           lt_rgdsc(void);

#endif /* LT_REG_H */
