/*
 * lt_spv.h — SPIR-V host back end.
 *
 * Turns a block of Lingua into a compute module, one invocation per
 * lane, as a word stream in a fixed buffer. Emission only.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_SPV_H
#define LT_SPV_H

#include "lt_blk.h"
#include "spv_ops.h"

/* ---- Ceilings ---- */

#define LT_MAX_SWORD (256u * 1024u)
#define LT_MAX_SSEG  2048u
#define LT_MAX_SNEST  64u
#define LT_MAX_SARG  64u
#define LT_MAX_KDEP  16u
#define LT_MAX_SPOOL 96u

/* ---- Grammar ---- */

typedef struct {
    const char *name;
    uint32_t    num;
} lt_spi_t;

extern const lt_spi_t    lt_spv_ops[];
extern const uint32_t    lt_spv_opn;
extern const lt_spi_t    lt_spv_glsl[];
extern const uint32_t    lt_spv_gln;
extern const char *const lt_spv_src;

/* ---- Scalar types ---- */

typedef enum {
    LT_ST_BOOL = 0,
    LT_ST_U8,
    LT_ST_U16,
    LT_ST_U32,
    LT_ST_U64,
    LT_ST_F16,
    LT_ST_F32,
    LT_ST_F64,
    LT_ST_COUNT
} lt_stype_t;

/* ---- Why a block kept the state machine ---- */

typedef enum {
    LT_SF_OK = 0,
    LT_SF_BAR,
    LT_SF_LANE,
    LT_SF_LBL,
    LT_SF_CROSS,
    LT_SF_DEEP,
    LT_SF_EDGE,
    LT_SF_DEAD,
    LT_SF_COUNT
} lt_sfw_t;

/* ---- Capabilities ---- */

#define LT_SC_INT8    0x001u
#define LT_SC_INT16   0x002u
#define LT_SC_INT64   0x004u
#define LT_SC_F16     0x008u
#define LT_SC_F64     0x010u
#define LT_SC_ATOM64  0x020u
#define LT_SC_SUBGRP  0x040u
#define LT_SC_SB8     0x080u
#define LT_SC_SB16    0x100u
#define LT_SC_VOTE    0x200u
#define LT_SC_BALLOT  0x400u
#define LT_SC_SHUF    0x800u
#define LT_SC_RTZ     0x1000u
#define LT_SC_ARITH   0x2000u

/* ---- Module ---- */

typedef struct {
    uint32_t word[LT_MAX_SWORD];
    uint32_t nword;
    uint32_t nid;
    uint32_t full;

    uint32_t vid[LT_MAX_BVAL];
    uint8_t  dty[LT_MAX_BVAL];
    int32_t  dix[LT_MAX_BVAL];
    uint32_t kid[LT_MAX_BINS];
    uint32_t sst[LT_MAX_SSEG];
    uint32_t skid[LT_MAX_SSEG];
    uint32_t slid[LT_MAX_SSEG];
    uint32_t lst[LT_MAX_BLBL];
    uint32_t nseg;

    uint16_t sfa[LT_MAX_SSEG];
    uint16_t sfb[LT_MAX_SSEG];
    uint16_t send[LT_MAX_SSEG];
    uint16_t smrg[LT_MAX_SSEG];
    uint16_t sinl[LT_MAX_SSEG];
    uint16_t scid[LT_MAX_SSEG];
    uint16_t scni[LT_MAX_SSEG];
    uint16_t sord[LT_MAX_SSEG];
    uint16_t snew[LT_MAX_SSEG];
    uint32_t snum;
    uint32_t slpi[LT_MAX_SSEG];
    uint32_t ssmi[LT_MAX_SSEG];
    uint16_t sstk[LT_MAX_SNEST];
    uint32_t nsstk;
    uint32_t kend;
    uint32_t sflow;
    uint32_t sfwhy;
    uint32_t nlane;

    uint32_t tid[LT_ST_COUNT];
    uint32_t fpt[LT_ST_COUNT];
    uint32_t ppt[LT_ST_COUNT];
    uint32_t zid[LT_ST_COUNT];
    uint32_t oid[LT_ST_COUNT];
    uint32_t mid[LT_ST_COUNT];
    uint32_t xid[LT_ST_COUNT];
    uint32_t qnid[LT_ST_COUNT];
    uint32_t wmid[LT_ST_COUNT];
    uint32_t kws[LT_ST_COUNT];
    uint32_t fsid[LT_ST_COUNT];
    uint32_t kldx[LT_ST_COUNT][4];
    uint32_t ksc[LT_ST_COUNT];
    uint32_t kse[LT_ST_COUNT];
    uint32_t cflo[2][8];
    uint32_t cfhi[2][8];
    uint32_t cilo[8];
    uint32_t cihi[8];
    uint32_t need;
    uint32_t pneed;
    uint32_t xneed;
    uint32_t flag;
    uint32_t sr;
    uint32_t cap;

    uint32_t glsl;
    uint32_t tvoid;
    uint32_t tfn;
    uint32_t tv3;
    uint32_t tu4;
    uint32_t pv3;
    uint32_t pi32;
    uint32_t pw32;
    uint32_t main;
    uint32_t lidv;
    uint32_t gidv;
    uint32_t gszv;
    uint32_t lanev;
    uint32_t lszc;
    uint32_t argst;
    uint32_t argarr;
    uint32_t argv;
    uint32_t argep;
    uint32_t shv;
    uint32_t lmv;
    uint32_t lmp;
    uint32_t lmz;
    uint32_t livev;
    uint32_t state;
    uint32_t fin;
    uint32_t exv;
    uint32_t esv[LT_MAX_KDEP];
    uint32_t nexec;
    uint32_t edep;
    uint32_t smerge;
    uint32_t ltop;
    uint32_t lcont;
    uint32_t lexit;
    uint32_t lval;
    uint32_t kdone;
    uint32_t kn;
    uint32_t kscd;
    uint32_t kscw;
    uint32_t kscs;
    uint32_t ksemb;
    uint32_t ksem[LT_MO_COUNT];
    uint32_t kscx;
    uint32_t k31;
    uint32_t bneed;
    uint32_t fneed;
    uint32_t lneed;
    uint32_t kpm[12];
    uint32_t khi;
    uint32_t ksh2;
    uint32_t kstk;
    uint32_t kb16;
    uint32_t kb1;
    uint32_t kbbi;
    uint32_t kb3;
    uint32_t kmb;
    uint32_t kmh;
    uint32_t kpid[LT_MAX_SPOOL];
    uint64_t kpv[LT_MAX_SPOOL];
    uint8_t  kpk[LT_MAX_SPOOL];
    uint32_t nkp;
    uint32_t kmx[64];
    uint8_t  rmw[4];
    uint32_t kix[3];

    uint32_t cop;
    uint32_t cln;
    uint32_t nval;

    uint32_t nbar;
    uint32_t narg;
    uint32_t nerr;
    lt_res_t res;
    uint32_t gen;
    uint32_t wave;
} lt_kmod_t;

/* ---- src/be/spv ---- */

void        lt_kini(lt_kmod_t *s);
lt_res_t    lt_kemit(lt_kmod_t *s, const lt_blk_t *b, const uint32_t *lsz);
const char *lt_kfnm(uint32_t w);

#endif /* LT_SPV_H */
