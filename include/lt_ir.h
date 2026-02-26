/*
 * lt_ir.h — Lingua's vocabulary.
 *
 * The only names a front end and a back end are both allowed to use. A
 * front end never mentions a host, a back end never mentions a guest.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_IR_H
#define LT_IR_H

#include "lt.h"
#include "ir_ops.h"
#include "ir_mtx.h"
#include "ir_frag.h"
#include "ir_lprm.h"

/* ---- Operation table ---- */

typedef enum {
    LT_IC_MISC = 0,
    LT_IC_ARITH,
    LT_IC_BIT,
    LT_IC_MOVE,
    LT_IC_CVT,
    LT_IC_CMP,
    LT_IC_SEL,
    LT_IC_MEM,
    LT_IC_CTRL,
    LT_IC_SYNC,
    LT_IC_LANE,
    LT_IC_EXEC,
    LT_IC_ATOM,
    LT_IC_COUNT
} lt_iclass_t;

#define LT_IF_TERM   0x01u
#define LT_IF_MODE   0x02u
#define LT_IF_LABEL  0x04u
#define LT_IF_IMM    0x08u
#define LT_IF_SYSREG 0x10u
#define LT_IF_SINK   0x20u
#define LT_IF_RND    0x40u
#define LT_IF_MEMORD 0x80u
#define LT_IF_UNIF   0x100u
#define LT_IF_SHAPE  0x200u
#define LT_IF_STY    0x400u

#define LT_MORD(i)   ((uint32_t)((i) & 0xFF))
#define LT_MSCP(i)   ((uint32_t)(((i) >> 8) & 0xFF))
#define LT_MPACK(o, s) ((int64_t)(o) | ((int64_t)(s) << 8))
#define LT_MNAMED    0x8000u

#define LT_CRND(i)     ((uint32_t)((i) & 0xFFu))
#define LT_CSTY(i)     ((uint32_t)(((i) >> 8) & 0xFFu))
#define LT_CPACK(r, s) ((int64_t)(r) | ((int64_t)(s) << 8))

#define LT_MSHP(i)   ((uint32_t)((i) & 0xFF))
#define LT_MIDX(i)   ((uint32_t)(((i) >> 8) & 0xFF))
#define LT_MMPACK(s, g) ((int64_t)(s) | ((int64_t)(g) << 8))

#define LT_LPRM(i)   ((uint32_t)((i) & 0xFFu))
#define LT_LPAR(i)   ((uint32_t)(((i) >> 8) & 0xFFFFFFu))
#define LT_LPPACK(p, v) ((int64_t)(p) | ((int64_t)(v) << 8))

typedef struct {
    const char *name;
    uint8_t     arity;
    lt_iclass_t cls;
    uint32_t    flags;
} lt_iri_t;

typedef enum {
    LT_TC_NONE = 0,
    LT_TC_PRED,
    LT_TC_SINT,
    LT_TC_UINT,
    LT_TC_BITS,
    LT_TC_FLOAT,
    LT_TC_COUNT
} lt_itcls_t;

typedef struct {
    const char *name;
    uint8_t     bits;
    lt_itcls_t  cls;
} lt_iti_t;

extern const lt_iri_t  lt_ir_ops[];
extern const uint32_t  lt_ir_opn;
extern const char *const lt_ir_src;
extern const lt_iti_t   lt_ir_tys[];
extern const char *const lt_cm_nm[];
extern const char *const lt_rm_nm[];
extern const char *const lt_sr_nm[];
typedef struct {
    const char *name;
    uint8_t     val;
} lt_mmap_t;

#define LT_MA_ANY 255u

typedef enum {
    LT_MA_GLOBAL = 0,
    LT_MA_SHARED,
    LT_MA_LOCAL
} lt_maspc_t;

typedef struct {
    uint8_t space;
    uint8_t ord;
    uint8_t sco;
    uint8_t lo;
    uint8_t hi;
    uint8_t o;
    uint8_t s;
} lt_macc_t;

extern const char *const lt_mo_nm[];
extern const char *const lt_ms_nm[];

/* ---- How a wave holds a matrix ---- */

typedef struct {
    uint8_t dl;
    uint8_t eb;
    uint8_t cg;
    uint8_t cb;
} lt_mlay_t;

typedef struct {
    const char *name;
    uint8_t     w;
    uint8_t     m;
    uint8_t     n;
    uint8_t     k;
    uint8_t     ta;
    uint8_t     tb;
    uint8_t     tc;
    uint8_t     na;
    uint8_t     nb;
    uint8_t     nd;
    lt_mlay_t   la;
    lt_mlay_t   lb;
    lt_mlay_t   ld;
} lt_mtx_t;

extern const lt_mtx_t    lt_ir_mtx[];
extern const uint32_t    lt_ir_mtxn;
extern const char *const lt_mtx_src;

/* ---- A fragment as a mixed radix map ---- */

#define LT_FG_LANE 0u
#define LT_FG_ITEM 1u

typedef struct {
    uint8_t src;      /* LT_FG_LANE reads the lane, LT_FG_ITEM the item */
    uint8_t sh;       /* the field starts at this bit of the source */
    uint8_t w;        /* it is this many bits wide */
    uint8_t idx;      /* and lands in index 0 or 1 of the matrix */
    uint8_t at;       /* at this bit, so its coefficient is 1 << at */
} lt_fterm_t;

typedef struct {
    uint8_t    nt;
    lt_fterm_t t[LT_FRAG_MAXT];
} lt_fmap_t;

typedef struct {
    const char *name;
    uint8_t     w;
    uint8_t     m;
    uint8_t     n;
    uint8_t     k;
    uint8_t     ta;
    uint8_t     tb;
    uint8_t     tc;
    uint8_t     rw;
    uint8_t     cw;
    uint8_t     na;
    uint8_t     nb;
    uint8_t     nd;
    lt_fmap_t   a;
    lt_fmap_t   b;
    lt_fmap_t   d;
} lt_frag_t;

extern const lt_frag_t   lt_ir_frag[];
extern const uint32_t    lt_ir_fragn;
extern const char *const lt_frag_src;

typedef enum {
    LT_LB_GRP = 0,
    LT_LB_WRAP,
    LT_LB_WAVE
} lt_lbnd_t;

typedef struct {
    const char *name;
    uint8_t     g;
    uint8_t     w;
    int8_t      s;
    int8_t      k;
    int8_t      kp;
    uint8_t     xp;
    lt_lbnd_t   bnd;
} lt_lprm_t;

extern const lt_lprm_t   lt_ir_lprm[];
extern const uint32_t    lt_ir_lprmn;
extern const char *const lt_lprm_src;

/* ---- Lowering rules ---- */

#define LT_LA_NONE  (-1)
#define LT_LA_TEMP  (-2)
#define LT_LA_MASK  (-3)
#define LT_LA_BASE  (-4)
#define LT_LA_OFF   (-5)
#define LT_LA_TMP2  (-6)
#define LT_LA_VCC   (-7)
#define LT_LA_SCC   (-8)
#define LT_LA_XM    (-9)
#define LT_LA_OFF0  (-10)
#define LT_LA_OFF1  (-11)
#define LT_LA_LIT   (-64)
#define LT_LA_FLD   32
#define LT_LA_NFLD  512
#define LT_LA_HFLD  1024
#define LT_LA_SFLD  1536
#define LT_LA_LFLD  2048
#define LT_LA_UFLD  2560
#define LT_LA_LSLOT 3072
#define LT_LA_HSLOT 3080

#define LT_LA_ISBASE(a) ((a) >= 8 && (a) < 16)
#define LT_LA_ISOFF(a)  ((a) >= 16 && (a) < 24)
#define LT_LA_ISARG(a)  ((a) >= 24 && (a) < 32)
#define LT_LA_ISLIT(a)  ((a) <= LT_LA_LIT)
#define LT_LA_ISNFLD(a) ((a) >= LT_LA_NFLD && (a) < LT_LA_HFLD)
#define LT_LA_ISHFLD(a) ((a) >= LT_LA_HFLD && (a) < LT_LA_SFLD)
#define LT_LA_ISSFLD(a) ((a) >= LT_LA_SFLD && (a) < LT_LA_LFLD)
#define LT_LA_ISLFLD(a) ((a) >= LT_LA_LFLD && (a) < LT_LA_UFLD)
#define LT_LA_ISUFLD(a) ((a) >= LT_LA_UFLD && (a) < LT_LA_LSLOT)
#define LT_LA_ISLSLT(a) ((a) >= LT_LA_LSLOT && (a) < LT_LA_HSLOT)
#define LT_LA_ISHSLT(a) ((a) >= LT_LA_HSLOT && (a) < LT_LA_HSLOT + 8)
#define LT_LA_WFLD  4096
#define LT_LA_ISWFLD(a) ((a) >= LT_LA_WFLD && (a) < LT_LA_WFLD + (16 << 9))
#define LT_LA_WFID(a)   ((uint32_t)((a) - LT_LA_WFLD) & 511u)
#define LT_LA_WUP(a)    ((uint32_t)((a) - LT_LA_WFLD) >> 9)
#define LT_LA_LITV(a)   ((int64_t)LT_LA_LIT - (int64_t)(a))
#define LT_LA_IDX(a)    ((a) & 7)

#define LT_MAX_LSTEP  16u
#define LT_MAX_LARG   5u
#define LT_MAX_LTMP   2u

typedef enum {
    LT_LT_ANY = 0,
    LT_LT_INT,
    LT_LT_FLOAT
} lt_ltype_t;

typedef enum {
    LT_LW_NONE = 0,
    LT_LW_EQ,
    LT_LW_NE,
    LT_LW_LT,
    LT_LW_LE,
    LT_LW_GT,
    LT_LW_GE
} lt_lwop_t;

typedef struct {
    uint8_t  op;
    int16_t  a[LT_MAX_LARG];
    uint8_t  na;
    uint16_t mode;
    uint8_t  ty;
} lt_lstep_t;

typedef struct {
    const char *base;
    const char *mod;
    lt_ltype_t  ty;
    uint8_t     ity;
    uint16_t    step;
    uint8_t     nstep;
    uint16_t    why;
    uint8_t     lo;
    uint8_t     hi;
    uint8_t     wfld;
    lt_lwop_t   wop;
    uint32_t    wval;
    uint8_t     onfmt;
} lt_lrule_t;

/* ---- src/ir ---- */

int         lt_lwtst(lt_lwop_t o, uint64_t v, uint32_t w);
const char *lt_irnm(uint32_t op);
uint32_t    lt_idty(uint32_t op, uint32_t ty);
const char *lt_itnm(uint32_t t);
uint32_t    lt_itbits(uint32_t t);
uint32_t    lt_mrun(uint32_t n, uint32_t t);
lt_itcls_t  lt_itcls(uint32_t t);
const char *lt_cmnm(uint32_t m);
const char *lt_rmnm(uint32_t m);
const char *lt_srnm(uint32_t r);
const char *lt_monm(uint32_t m);
const char *lt_msnm(uint32_t m);

#endif /* LT_IR_H */
