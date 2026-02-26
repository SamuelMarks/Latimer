/*
 * reg.h — the register layer's own state, shared inside src/dev/reg and
 * nowhere else. Not an interface; lt_reg.h is the interface.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_REG_PRIV_H
#define LT_REG_PRIV_H

#include "lt_reg.h"
#include "lt_why.h"
#include "lt_obs.h"
#include "reg_gc11.h"
#include "reg_ih6.h"
#include "reg_nbio43.h"
#include "reg_mp13.h"
#include "reg_smuio13.h"
#include "reg_hdp6.h"
#include "mes11_ids.h"
#include "mqd11_ids.h"
#include "disc_ids.h"
#include "pte_ids.h"
#include "pm4_ids.h"
#include "model_ids.h"
#include "vbios_ids.h"

/* ---- Ceilings ---- */

#define LT_RG_NHQD   64u
#define LT_RG_NVMREG 3u
#define LT_RG_NCTX   16u
#define LT_RG_NENG   18u
#define LT_RG_NIV    8u
#define LT_RG_NPM4   64u
#define LT_RG_NIB    2u

/* ---- One HQD window, selected through GRBM_GFX_CNTL ---- */

typedef struct {
    uint32_t me;
    uint32_t pipe;
    uint32_t queue;
    uint32_t v[LT_RG_NHQD];
    uint8_t  live;
} lt_rhqd_t;

/* ---- A process the scheduler has seen ---- */

typedef struct {
    uint64_t ctx;
    uint32_t vmid;
    uint8_t  live;
} lt_rproc_t;

/* ---- State ---- */

typedef struct {
    const lt_rgasic_t *asic;
    lt_rval_t  val[LT_MAX_RVAL];
    uint32_t   nval;
    lt_rq_t    q[LT_MAX_RQ];
    uint32_t   nq;
    uint32_t   selme;
    uint32_t   selpipe;
    uint32_t   selq;
    uint32_t   selvmid;
    uint32_t   gfxidx;
    lt_rhqd_t  hqd[LT_MAX_RHQD];
    uint32_t   vmreg[LT_MAX_DVM][LT_RG_NVMREG];
    uint32_t   rb0base;
    uint32_t   rb0hi;
    uint32_t   rb0cntl;
    uint32_t   rb0rptr;
    uint32_t   rb0rlo;
    uint32_t   rb0rhi;
    uint32_t   rb0wptr;
    uint32_t   rb0whi;
    uint32_t   rbact;
    uint32_t   rbdb;
    uint32_t   rbrng[2];
    uint32_t   mecrng[2];
    uint32_t   pollo;
    uint32_t   pollhi;
    uint32_t   ihbase;
    uint32_t   ihhi;
    uint32_t   ihcntl;
    uint32_t   ihwptr;
    uint32_t   ihrptr;
    uint32_t   ihwlo;
    uint32_t   ihwhi;
    uint32_t   ihdb;
    uint32_t   ihovf;
    uint32_t   ihlut[LT_RG_NCTX];
    uint32_t   ctl[LT_RG_NCTX];
    uint32_t   plo[LT_RG_NCTX];
    uint32_t   phi[LT_RG_NCTX];
    uint32_t   slo[LT_RG_NCTX];
    uint32_t   shi[LT_RG_NCTX];
    uint32_t   elo[LT_RG_NCTX];
    uint32_t   ehi[LT_RG_NCTX];
    uint32_t   req[LT_RG_NENG];
    uint32_t   fbbase;
    uint32_t   fbtop;
    uint32_t   fboff;
    uint32_t   aplo;
    uint32_t   aphi;
    uint32_t   pfstat;
    uint32_t   pfcntl;
    uint32_t   mmidx;
    uint32_t   mmhi;
    uint32_t   rsmu;
    uint32_t   hdpreq;
    uint32_t   mesrsc;
    uint32_t   mesvmask;
    uint64_t   messch;
    uint64_t   mesqf;
    lt_rproc_t proc[LT_MAX_RPROC];
    uint32_t   nproc;
    uint32_t   irq;
    uint32_t   pm4buf[LT_RG_NPM4];
    uint8_t    up;
} lt_rgst_t;

extern lt_rgst_t LT_RG;

/* ---- Inside src/dev/reg ---- */

lt_res_t    lt_rgget(uint32_t abs, uint32_t *v);
lt_res_t    lt_rgset(uint32_t abs, uint32_t v);

lt_res_t    lt_rggcw(uint32_t code, uint32_t v);
lt_res_t    lt_rggcr(uint32_t code, uint32_t *v);
lt_res_t    lt_rgmcw(uint32_t code, uint32_t v);
lt_res_t    lt_rgmcr(uint32_t code, uint32_t *v);
lt_res_t    lt_rgihw(uint32_t code, uint32_t v);
lt_res_t    lt_rgihr(uint32_t code, uint32_t *v);
lt_res_t    lt_rgnbw(uint32_t code, uint32_t v);
lt_res_t    lt_rgnbr(uint32_t code, uint32_t *v);
lt_res_t    lt_rgpst(void);
lt_res_t    lt_rgsmr(uint32_t code, uint32_t *v);
lt_res_t    lt_rgidb(uint32_t idx, uint32_t v);
int         lt_rgish(uint32_t idx);

lt_rq_t    *lt_rgqat(uint32_t dbidx);
lt_res_t    lt_rgqmq(uint32_t kind, uint64_t mqd, uint32_t dbidx,
                      uint32_t vmid, uint32_t me, uint32_t pipe,
                      uint32_t queue);
lt_res_t    lt_rgqhq(const lt_rhqd_t *h);
lt_res_t    lt_rgqrb(void);
lt_res_t    lt_rgqdl(uint32_t dbidx);
lt_res_t    lt_rgqkl(lt_rq_t *q, uint16_t why);
uint32_t    lt_rgqdw(const lt_rq_t *q, uint64_t i);
uint8_t    *lt_rgqmm(const lt_rq_t *q, uint64_t va, uint64_t len);

lt_res_t    lt_rgcp(lt_rq_t *q, uint64_t wr);
lt_res_t    lt_rgmes(lt_rq_t *q, uint64_t wr);
lt_res_t    lt_rgbld(void);

#endif /* LT_REG_PRIV_H */
