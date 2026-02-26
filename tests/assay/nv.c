/*
 * nv.c — the NVIDIA host's own bytes, read back by the SASS front end.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_nv.h"
#include "lt_sass.h"
#include <stdio.h>
#include <string.h>

/* ---- Cases ---- */

typedef struct {
    const char *tag;
    uint8_t     op;
    uint8_t     ty;
    uint8_t     sty;
    uint32_t    md;
} cas_t;

static const cas_t CAS[] = {
    { "const.u32",    LT_IR_CONST,    LT_IT_U32,  LT_IT_U32,  0u },
    { "const.u64",    LT_IR_CONST,    LT_IT_U64,  LT_IT_U64,  0u },
    { "mov.b32",      LT_IR_MOV,      LT_IT_B32,  LT_IT_B32,  0u },
    { "mov.b64",      LT_IR_MOV,      LT_IT_B64,  LT_IT_B64,  0u },
    { "iadd.i32",     LT_IR_IADD,     LT_IT_I32,  LT_IT_I32,  0u },
    { "iadd.i64",     LT_IR_IADD,     LT_IT_I64,  LT_IT_I64,  0u },
    { "isub.i32",     LT_IR_ISUB,     LT_IT_I32,  LT_IT_I32,  0u },
    { "ineg.i32",     LT_IR_INEG,     LT_IT_I32,  LT_IT_I32,  0u },
    { "imul.i32",     LT_IR_IMUL,     LT_IT_I32,  LT_IT_I32,  0u },
    { "imul.u64",     LT_IR_IMUL,     LT_IT_U64,  LT_IT_U64,  0u },
    { "imulh.u32",    LT_IR_IMULH,    LT_IT_U32,  LT_IT_U32,  0u },
    { "imin.i32",     LT_IR_IMIN,     LT_IT_I32,  LT_IT_I32,  0u },
    { "imax.u32",     LT_IR_IMAX,     LT_IT_U32,  LT_IT_U32,  0u },
    { "imin.i64",     LT_IR_IMIN,     LT_IT_I64,  LT_IT_I64,  0u },
    { "band.b32",     LT_IR_BAND,     LT_IT_B32,  LT_IT_B32,  0u },
    { "bor.b64",      LT_IR_BOR,      LT_IT_B64,  LT_IT_B64,  0u },
    { "bnot.b32",     LT_IR_BNOT,     LT_IT_B32,  LT_IT_B32,  0u },
    { "bshl.b32",     LT_IR_BSHL,     LT_IT_B32,  LT_IT_B32,  0u },
    { "bshr.b32",     LT_IR_BSHR,     LT_IT_B32,  LT_IT_B32,  0u },
    { "bsar.i32",     LT_IR_BSAR,     LT_IT_I32,  LT_IT_I32,  0u },
    { "bshl.b64",     LT_IR_BSHL,     LT_IT_B64,  LT_IT_B64,  0u },
    { "bpopc.b32",    LT_IR_BPOPC,    LT_IT_B32,  LT_IT_B32,  0u },
    { "bpopc.b64",    LT_IR_BPOPC,    LT_IT_B64,  LT_IT_B64,  0u },
    { "bclz.b32",     LT_IR_BCLZ,     LT_IT_B32,  LT_IT_B32,  0u },
    { "bclz.b64",     LT_IR_BCLZ,     LT_IT_B64,  LT_IT_B64,  0u },
    { "bbrev.b32",    LT_IR_BBREV,    LT_IT_B32,  LT_IT_B32,  0u },
    { "bbrev.b64",    LT_IR_BBREV,    LT_IT_B64,  LT_IT_B64,  0u },
    { "cmp.i32.lt",   LT_IR_CMP,      LT_IT_I32,  LT_IT_I32,  LT_CM_LT },
    { "cmp.u64.lt",   LT_IR_CMP,      LT_IT_U64,  LT_IT_U64,  LT_CM_LT },
    { "cmp.f32.geu",  LT_IR_CMP,      LT_IT_F32,  LT_IT_F32,  LT_CM_GEU },
    { "cmp.f64.lt",   LT_IR_CMP,      LT_IT_F64,  LT_IT_F64,  LT_CM_LT },
    { "sel.i32",      LT_IR_SEL,      LT_IT_I32,  LT_IT_I32,  0u },
    { "sel.b64",      LT_IR_SEL,      LT_IT_B64,  LT_IT_B64,  0u },
    { "fadd.f32",     LT_IR_FADD,     LT_IT_F32,  LT_IT_F32,  0u },
    { "fsub.f32",     LT_IR_FSUB,     LT_IT_F32,  LT_IT_F32,  0u },
    { "fmul.f32",     LT_IR_FMUL,     LT_IT_F32,  LT_IT_F32,  LT_RM_RTZ },
    { "fma.f32",      LT_IR_FMA,      LT_IT_F32,  LT_IT_F32,  0u },
    { "fneg.f32",     LT_IR_FNEG,     LT_IT_F32,  LT_IT_F32,  0u },
    { "fabs.f32",     LT_IR_FABS,     LT_IT_F32,  LT_IT_F32,  0u },
    { "fmin.f32",     LT_IR_FMIN,     LT_IT_F32,  LT_IT_F32,  0u },
    { "fmax.f32",     LT_IR_FMAX,     LT_IT_F32,  LT_IT_F32,  0u },
    { "fsat.f32",     LT_IR_FSAT,     LT_IT_F32,  LT_IT_F32,  0u },
    { "fftz.f32",     LT_IR_FFTZ,     LT_IT_F32,  LT_IT_F32,  0u },
    { "fsqrt.f32",    LT_IR_FSQRT,    LT_IT_F32,  LT_IT_F32,  0u },
    { "frcp.f32",     LT_IR_FRCP,     LT_IT_F32,  LT_IT_F32,  0u },
    { "flog2.f32",    LT_IR_FLOG2,    LT_IT_F32,  LT_IT_F32,  0u },
    { "ffloor.f32",   LT_IR_FFLOOR,   LT_IT_F32,  LT_IT_F32,  0u },
    { "ftrunc.f32",   LT_IR_FTRUNC,   LT_IT_F32,  LT_IT_F32,  0u },
    { "fadd.f64",     LT_IR_FADD,     LT_IT_F64,  LT_IT_F64,  0u },
    { "fsub.f64",     LT_IR_FSUB,     LT_IT_F64,  LT_IT_F64,  0u },
    { "fmul.f64",     LT_IR_FMUL,     LT_IT_F64,  LT_IT_F64,  0u },
    { "fma.f64",      LT_IR_FMA,      LT_IT_F64,  LT_IT_F64,  0u },
    { "fmin.f64",     LT_IR_FMIN,     LT_IT_F64,  LT_IT_F64,  0u },
    { "fneg.f64",     LT_IR_FNEG,     LT_IT_F64,  LT_IT_F64,  0u },
    { "cvt.f32.i32",  LT_IR_CVT,      LT_IT_F32,  LT_IT_I32,  0u },
    { "cvt.i32.f32",  LT_IR_CVT,      LT_IT_I32,  LT_IT_F32,  0u },
    { "cvt.u64.u32",  LT_IR_CVT,      LT_IT_U64,  LT_IT_U32,  0u },
    { "cvt.i64.i32",  LT_IR_CVT,      LT_IT_I64,  LT_IT_I32,  0u },
    { "cvt.u32.u64",  LT_IR_CVT,      LT_IT_U32,  LT_IT_U64,  0u },
    { "cvt.u16.u32",  LT_IR_CVT,      LT_IT_U16,  LT_IT_U32,  0u },
    { "cvt.i8.i32",   LT_IR_CVT,      LT_IT_I8,   LT_IT_I32,  0u },
    { "load.b32",     LT_IR_LOAD,     LT_IT_B32,  LT_IT_B32,  0u },
    { "load.b64",     LT_IR_LOAD,     LT_IT_B64,  LT_IT_B64,  0u },
    { "store.b32",    LT_IR_STORE,    LT_IT_B32,  LT_IT_B32,  0u },
    { "sload.b32",    LT_IR_SLOAD,    LT_IT_B32,  LT_IT_B32,  0u },
    { "sstore.u16",   LT_IR_SSTORE,   LT_IT_U16,  LT_IT_U16,  0u },
    { "lload.b64",    LT_IR_LLOAD,    LT_IT_B64,  LT_IT_B64,  0u },
    { "lstore.b32",   LT_IR_LSTORE,   LT_IT_B32,  LT_IT_B32,  0u },
    { "atomadd.u32",  LT_IR_ATOMADD,  LT_IT_U32,  LT_IT_U32,  0u },
    { "atomxch.b32",  LT_IR_ATOMXCH,  LT_IT_B32,  LT_IT_B32,  0u },
    { "atommin.i32",  LT_IR_ATOMMIN,  LT_IT_I32,  LT_IT_I32,  0u },
    { "atommax.i32",  LT_IR_ATOMMAX,  LT_IT_I32,  LT_IT_I32,  0u },
    { "atommin.u32",  LT_IR_ATOMMIN,  LT_IT_U32,  LT_IT_U32,  0u },
    { "atomcas.u32",  LT_IR_ATOMCAS,  LT_IT_U32,  LT_IT_U32,  0u },
    { "redadd.u32",   LT_IR_REDADD,   LT_IT_U32,  LT_IT_U32,  0u },
    { "redmin.i32",   LT_IR_REDMIN,   LT_IT_I32,  LT_IT_I32,  0u },
    { "ballot.u32",   LT_IR_BALLOT,   LT_IT_U32,  LT_IT_PRED, 0u },
    { "readexec.u32", LT_IR_READEXEC, LT_IT_U32,  LT_IT_U32,  0u },
    { "vany.pred",    LT_IR_VANY,     LT_IT_PRED, LT_IT_PRED, 0u },
    { "vall.pred",    LT_IR_VALL,     LT_IT_PRED, LT_IT_PRED, 0u },
    { "shuffle.u32",  LT_IR_SHUFFLE,  LT_IT_U32,  LT_IT_U32,  0u },
    { "readlane.u32", LT_IR_READLANE, LT_IT_U32,  LT_IT_U32,  0u },
    { "readfrst.u32", LT_IR_READFRST, LT_IT_U32,  LT_IT_U32,  0u },
    { "redadd.i8",    LT_IR_REDADD,   LT_IT_I8,   LT_IT_I8,   0u },
    { "redand.b64",   LT_IR_REDAND,   LT_IT_B64,  LT_IT_B64,  0u },
    { "sreg.lane",    LT_IR_SREG,     LT_IT_U32,  LT_IT_U32,  LT_SR_LANE },
    { "sreg.lidx",    LT_IR_SREG,     LT_IT_U32,  LT_IT_U32,  LT_SR_LID_X },
    { "sreg.lszx",    LT_IR_SREG,     LT_IT_U32,  LT_IT_U32,  LT_SR_LSZ_X },
    { "sreg.stack",   LT_IR_SREG,     LT_IT_U32,  LT_IT_U32,  LT_SR_STACK },
    { "sreg.lmem",    LT_IR_SREG,     LT_IT_U64,  LT_IT_U64,  LT_SR_LMEM },
    { "bar",          LT_IR_BAR,      LT_IT_NONE, LT_IT_NONE, 0u },
    { "fence",        LT_IR_FENCE,    LT_IT_NONE, LT_IT_NONE,
      (uint32_t)LT_MPACK(LT_MO_ACQREL, LT_MS_LANE) },
    { "fence.group",  LT_IR_FENCE,    LT_IT_NONE, LT_IT_NONE,
      (uint32_t)LT_MPACK(LT_MO_ACQREL, LT_MS_GROUP) },
    { "fence.agent",  LT_IR_FENCE,    LT_IT_NONE, LT_IT_NONE,
      (uint32_t)LT_MPACK(LT_MO_ACQREL, LT_MS_AGENT) },
    { "fence.system", LT_IR_FENCE,    LT_IT_NONE, LT_IT_NONE,
      (uint32_t)LT_MPACK(LT_MO_SC, LT_MS_SYSTEM) },
    { "exit",         LT_IR_EXIT,     LT_IT_NONE, LT_IT_NONE, 0u },
    { "trap",         LT_IR_TRAP,     LT_IT_NONE, LT_IT_NONE, 0u },
    { "idiv.i32",     LT_IR_IDIV,     LT_IT_I32,  LT_IT_I32,  0u },
    { "irem.u32",     LT_IR_IREM,     LT_IT_U32,  LT_IT_U32,  0u },
    { "imulh.i64",    LT_IR_IMULH,    LT_IT_I64,  LT_IT_I64,  0u },
    { "fdiv.f32",     LT_IR_FDIV,     LT_IT_F32,  LT_IT_F32,  0u },
    { "fldexp.f32",   LT_IR_FLDEXP,   LT_IT_F32,  LT_IT_F32,  0u },
    { "ffrexpm.f32",  LT_IR_FFREXPM,  LT_IT_F32,  LT_IT_F32,  0u },
    { "ffrexpe.f32",  LT_IR_FFREXPE,  LT_IT_F32,  LT_IT_F32,  0u },
    { "fadd.f16",     LT_IR_FADD,     LT_IT_F16,  LT_IT_F16,  0u },
    { "fmul.bf16",    LT_IR_FMUL,     LT_IT_BF16, LT_IT_BF16, 0u },
    { "fma.f16",      LT_IR_FMA,      LT_IT_F16,  LT_IT_F16,  0u },
    { "fsqrt.f16",    LT_IR_FSQRT,    LT_IT_F16,  LT_IT_F16,  0u },
    { "cmp.f16.lt",   LT_IR_CMP,      LT_IT_F16,  LT_IT_F16,  LT_CM_LT },
    { "cmp.bf16.lt",  LT_IR_CMP,      LT_IT_BF16, LT_IT_BF16, LT_CM_LT },
    { "cvt.f16.i32",  LT_IR_CVT,      LT_IT_F16,  LT_IT_I32,  0u },
    { "cvt.f16.f32",  LT_IR_CVT,      LT_IT_F16,  LT_IT_F32,  0u },
    { "cvt.f32.f16",  LT_IR_CVT,      LT_IT_F32,  LT_IT_F16,  0u },
    { "cvt.f16.f64",  LT_IR_CVT,      LT_IT_F16,  LT_IT_F64,  0u },
    { "cvt.bf16.f32", LT_IR_CVT,      LT_IT_BF16, LT_IT_F32,  0u },
    { "brc",          LT_IR_BRC,      LT_IT_PRED, LT_IT_PRED, 0u },
    { "fdiv.f64",     LT_IR_FDIV,     LT_IT_F64,  LT_IT_F64,  0u },
    { "fsqrt.f64",    LT_IR_FSQRT,    LT_IT_F64,  LT_IT_F64,  0u },
    { "frcp.f64",     LT_IR_FRCP,     LT_IT_F64,  LT_IT_F64,  0u },
    { "flog2.f64",    LT_IR_FLOG2,    LT_IT_F64,  LT_IT_F64,  0u },
    { "fexp2.f32",    LT_IR_FEXP2,    LT_IT_F32,  LT_IT_F32,  0u },
    { "fsin.f32",     LT_IR_FSIN,     LT_IT_F32,  LT_IT_F32,  0u },
    { "idiv.i64",     LT_IR_IDIV,     LT_IT_I64,  LT_IT_I64,  0u },
    { "irem.u64",     LT_IR_IREM,     LT_IT_U64,  LT_IT_U64,  0u },
    { "redadd.u64",   LT_IR_REDADD,   LT_IT_U64,  LT_IT_U64,  0u },
    { "redmin.i64",   LT_IR_REDMIN,   LT_IT_I64,  LT_IT_I64,  0u },
    { "bperm.b32",    LT_IR_BPERM,    LT_IT_B32,  LT_IT_B32,  0u },
    { "load.wk.sys",  LT_IR_LOAD,     LT_IT_B32,  LT_IT_B32,
      (uint32_t)LT_MPACK(LT_MO_WEAK, LT_MS_SYSTEM) },
    { "load.rx.grp",  LT_IR_LOAD,     LT_IT_B32,  LT_IT_B32,
      (uint32_t)LT_MPACK(LT_MO_RELAXED, LT_MS_GROUP) },
    { "load.rx.agt",  LT_IR_LOAD,     LT_IT_B32,  LT_IT_B32,
      (uint32_t)LT_MPACK(LT_MO_RELAXED, LT_MS_AGENT) },
    { "load.rx.sys",  LT_IR_LOAD,     LT_IT_B64,  LT_IT_B64,
      (uint32_t)LT_MPACK(LT_MO_RELAXED, LT_MS_SYSTEM) },
    { "store.rx.grp", LT_IR_STORE,    LT_IT_B32,  LT_IT_B32,
      (uint32_t)LT_MPACK(LT_MO_RELAXED, LT_MS_GROUP) },
    { "store.rx.sys", LT_IR_STORE,    LT_IT_B32,  LT_IT_B32,
      (uint32_t)LT_MPACK(LT_MO_RELAXED, LT_MS_SYSTEM) },
    { "atadd.rx.grp", LT_IR_ATOMADD,  LT_IT_U32,  LT_IT_U32,
      (uint32_t)LT_MPACK(LT_MO_RELAXED, LT_MS_GROUP) },
    { "atadd.rx.sys", LT_IR_ATOMADD,  LT_IT_U32,  LT_IT_U32,
      (uint32_t)LT_MPACK(LT_MO_RELAXED, LT_MS_SYSTEM) },
    { "atcas.rx.sys", LT_IR_ATOMCAS,  LT_IT_U32,  LT_IT_U32,
      (uint32_t)LT_MPACK(LT_MO_RELAXED, LT_MS_SYSTEM) },
    { "atxch.rx.agt", LT_IR_ATOMXCH,  LT_IT_B32,  LT_IT_B32,
      (uint32_t)LT_MPACK(LT_MO_RELAXED, LT_MS_AGENT) },
    { "sload.rx.sys", LT_IR_SLOAD,    LT_IT_B32,  LT_IT_B32,
      (uint32_t)LT_MPACK(LT_MO_RELAXED, LT_MS_SYSTEM) },
    { "lstore.rx.sys", LT_IR_LSTORE,  LT_IT_B32,  LT_IT_B32,
      (uint32_t)LT_MPACK(LT_MO_RELAXED, LT_MS_SYSTEM) },
    { "fminnum.f32",  LT_IR_FMINNUM,  LT_IT_F32,  LT_IT_F32,  0u },
    { "fmaxnum.f32",  LT_IR_FMAXNUM,  LT_IT_F32,  LT_IT_F32,  0u },
    { "fclass.f32",   LT_IR_FCLASS,   LT_IT_F32,  LT_IT_F32,  0u },
    { "fclass.f16",   LT_IR_FCLASS,   LT_IT_F16,  LT_IT_F16,  0u },
    { "lperm.quad",   LT_IR_LPERM,    LT_IT_U32,  LT_IT_U32,
      (uint32_t)LT_LP_QUAD | (0x1Bu << 8) },
    { "lperm.rowshr", LT_IR_LPERM,    LT_IT_U32,  LT_IT_U32,
      (uint32_t)LT_LP_ROWSHR | (2u << 8) },
    { "lperm.rowmir", LT_IR_LPERM,    LT_IT_U32,  LT_IT_U32,
      (uint32_t)LT_LP_ROWMIR },
    { "lperm.bcast15", LT_IR_LPERM,   LT_IT_U32,  LT_IT_U32,
      (uint32_t)LT_LP_BCAST15 },
    { "hmma",         LT_IR_FRAG,     LT_IT_F32,  LT_IT_F32,
      (uint32_t)LT_FG_NV_H16816F }
};

static const cas_t MCAS[] = {
    { "load.b32.rof",   LT_IR_LOAD,    LT_IT_B32, LT_IT_B32, 0u },
    { "load.b64.rof",   LT_IR_LOAD,    LT_IT_B64, LT_IT_B64, 0u },
    { "store.b32.rof",  LT_IR_STORE,   LT_IT_B32, LT_IT_B32, 0u },
    { "sload.b32.rof",  LT_IR_SLOAD,   LT_IT_B32, LT_IT_B32, 0u },
    { "lstore.b32.rof", LT_IR_LSTORE,  LT_IT_B32, LT_IT_B32, 0u },
    { "atomadd.rof",    LT_IR_ATOMADD, LT_IT_U32, LT_IT_U32, 0u }
};

#define NCAS  (sizeof CAS / sizeof CAS[0])
#define NMCAS (sizeof MCAS / sizeof MCAS[0])

static lt_blk_t   B;
static lt_nmod_t  NM;
static lt_sinst_t I;

/* ---- Building one block ---- */

static int32_t kon(int64_t v, uint8_t t)
{
    int32_t d = lt_bval(&B);

    if (lt_bemit(&B, LT_IR_CONST, (lt_itype_t)t, &d, 1u, v, 0u) != LT_OK)
        return LT_V_NONE;
    return d;
}

static int32_t addof(int32_t of)
{
    int32_t a[LT_MAX_LARG];

    a[1] = of;
    a[2] = kon(8, LT_IT_U64);
    a[0] = lt_bval(&B);
    if (lt_bemit(&B, LT_IR_IADD, LT_IT_U64, a, 3u, 0, 0u) != LT_OK)
        return LT_V_NONE;
    return a[0];
}

static void mkmem(const cas_t *c, int cof)
{
    uint32_t na = lt_ir_ops[c->op].arity;
    int      gl = (c->op == (uint8_t)LT_IR_LOAD
                   || c->op == (uint8_t)LT_IR_STORE
                   || lt_ir_ops[c->op].cls == LT_IC_ATOM);
    int32_t  a[LT_MAX_LARG];
    int32_t  ba, of;

    ba = kon(0, LT_IT_U32);
    if (gl) {
        a[0] = lt_bval(&B);
        a[1] = ba;
        (void)lt_bemit(&B, LT_IR_ARG, LT_IT_U64, a, 2u, 0, 0u);
        ba = a[0];
    }
    of = kon(16, LT_IT_U64);
    if (cof != 0) of = addof(of);

    if ((lt_ir_ops[c->op].flags & LT_IF_SINK) != 0u) {
        a[0] = ba;
        a[1] = of;
        a[2] = kon(1, c->ty);
        (void)lt_bemit(&B, c->op, (lt_itype_t)c->ty, a, na, (int64_t)c->md,
                       0u);
        return;
    }
    a[1] = ba;
    a[2] = of;
    for (uint32_t k = 3u; k < na; k++) a[k] = kon(1, c->ty);
    a[0] = lt_bval(&B);
    (void)lt_bemit(&B, c->op, (lt_itype_t)c->ty, a, na, (int64_t)c->md, 0u);
}

static void mkblk(const cas_t *c, int cof)
{
    uint32_t na = lt_ir_ops[c->op].arity;
    int32_t  a[LT_MAX_LARG];

    lt_bini(&B);
    B.wave = 32u;
    B.smem = 256u;
    B.lmem = 256u;

    if (lt_ir_ops[c->op].cls == LT_IC_MEM
        || lt_ir_ops[c->op].cls == LT_IC_ATOM) { mkmem(c, cof); return; }
    if (na == 0u) {
        (void)lt_bemit(&B, c->op, (lt_itype_t)c->ty, NULL, 0u,
                       (int64_t)c->md, 0u);
        return;
    }
    if (c->op == (uint8_t)LT_IR_CONST) { (void)kon(7, c->ty); return; }
    if (c->op == (uint8_t)LT_IR_BRC) {
        a[0] = kon(1, LT_IT_PRED);
        a[1] = lt_bget(&B, "J", 1u);
        (void)lt_bemit(&B, c->op, LT_IT_PRED, a, 2u, 0, 0u);
        (void)kon(2, LT_IT_U32);
        (void)lt_bmark(&B, "J", 1u);
        (void)kon(3, LT_IT_U32);
        return;
    }
    if (c->op == (uint8_t)LT_IR_SREG) {
        a[0] = lt_bval(&B);
        (void)lt_bemit(&B, c->op, (lt_itype_t)c->ty, a, 1u, (int64_t)c->md,
                       0u);
        return;
    }
    if (c->op == (uint8_t)LT_IR_FRAG) {
        a[1] = kon(1, LT_IT_B32);
        a[2] = kon(1, LT_IT_B32);
        a[3] = kon(0, c->ty);
        a[0] = lt_bval(&B);
        (void)lt_bemit(&B, c->op, (lt_itype_t)c->ty, a, 4u,
                       LT_MMPACK(c->md, 0), 0u);
        return;
    }
    for (uint32_t k = 1u; k < na; k++) a[k] = kon(1, c->sty);
    if (c->op == (uint8_t)LT_IR_SEL) a[3] = kon(1, LT_IT_PRED);
    a[0] = lt_bval(&B);
    (void)lt_bemit(&B, c->op, (lt_itype_t)c->ty, a, na,
                   (c->op == (uint8_t)LT_IR_CVT)
                   ? LT_CPACK(c->md, c->sty) : (int64_t)c->md, 0u);
}

/* ---- Putting the word back together ---- */

static const lt_si_t *entry(uint32_t op, uint32_t form)
{
    for (uint32_t i = 0; i < lt_smatn; i++) {
        const lt_si_t *e;

        if ((op & lt_smat[i].mask) != lt_smat[i].sig) continue;
        if (lt_smat[i].idx >= lt_sinsn) continue;
        e = &lt_sins[lt_smat[i].idx];
        if ((uint32_t)LT_S_SM89 < e->lo || (uint32_t)LT_S_SM89 > e->hi)
            continue;
        if (e->fixed == 0u && ((e->forms >> form) & 1u) == 0u) continue;
        return e;
    }
    return NULL;
}

static void put(uint64_t *w, uint32_t hb, uint32_t lb, uint64_t v)
{
    for (uint32_t b = lb; b <= hb; b++)
        w[b >> 6] |= ((v >> (b - lb)) & 1ull) << (b & 63u);
}

static void pslot(uint64_t *w, uint32_t k, lt_skind_t kd, const lt_ssrc_t *v,
                  uint32_t mods)
{
    const lt_sslot_t *s = &lt_sslot[mods > 1u ? 1u : 0u][k];

    if (kd == LT_SK_REG && (s->has & LT_SS_REG) != 0u)
        put(w, s->reg.hi, s->reg.lo, v->reg);
    if (kd == LT_SK_IMM && (s->has & LT_SS_IMM) != 0u)
        put(w, s->imm.hi, s->imm.lo, v->imm);
    if (kd == LT_SK_UREG && (s->has & LT_SS_UR) != 0u)
        put(w, s->ur.hi, s->ur.lo, v->reg);
    if (kd == LT_SK_CB) {
        if ((s->has & LT_SS_CBO) != 0u) put(w, s->cbo.hi, s->cbo.lo, v->cbo);
        if ((s->has & LT_SS_CBI) != 0u) put(w, s->cbi.hi, s->cbi.lo, v->cbi);
        if (v->cx != 0u && (s->has & LT_SS_UR) != 0u)
            put(w, s->ur.hi, s->ur.lo, v->reg);
    }
    if (kd != LT_SK_IMM && kd != LT_SK_NONE) {
        if ((s->has & LT_SS_NEG) != 0u) put(w, s->neg, s->neg, v->neg);
        if ((s->has & LT_SS_ABS) != 0u) put(w, s->abs, s->abs, v->abs);
        if ((s->has & LT_SS_SWZ) != 0u)
            put(w, s->swz.hi, s->swz.lo, v->swz);
    }
    if ((kd == LT_SK_CB || kd == LT_SK_UREG) && (s->has & LT_SS_CX) != 0u)
        put(w, s->cx, s->cx, v->cx);
}

static void again(uint64_t *w, const lt_si_t *e, const lt_sinst_t *d)
{
    lt_sform_t fm = lt_sform[d->form];

    w[0] = 0;
    w[1] = 0;
    put(w, 11u, 0u, d->op);
    if (e->fixed == 0u) {
        if ((e->srcs & 1u) != 0u) pslot(w, 0u, LT_SK_REG, &d->src[0], e->mods);
        if (fm.bsrc < 3u && ((e->srcs >> fm.bsrc) & 1u) != 0u)
            pslot(w, 1u, fm.bkind, &d->src[fm.bsrc], e->mods);
        if (fm.csrc < 3u && ((e->srcs >> fm.csrc) & 1u) != 0u)
            pslot(w, 2u, LT_SK_REG, &d->src[fm.csrc], e->mods);
    }
    for (uint32_t k = 0; k < e->fcnt; k++) {
        const lt_sfld_t f = lt_sfld[e->fbase + k];

        if (f.id >= LT_SN_COUNT) continue;
        put(w, f.hi, f.lo, d->f[f.id]);
    }
}

/* ---- Printing ---- */

static const char *const SKIP[6] = {
    "delay", "yld", "wrb", "rdb", "wtm", "reuse"
};

static int noise(const char *n)
{
    for (uint32_t k = 0; k < 6u; k++)
        if (strcmp(SKIP[k], n) == 0) return 1;
    return 0;
}

/* A tensor op is fixed latency, so its whole run is scheduled by stall alone,
   never a scoreboard. The control word is noise everywhere else, but here it
   is the thing under test, so the tensor cases print it and nv.want pins it. */
static int istns(const char *tag)
{
    return strncmp(tag, "hmma", 4) == 0 || strncmp(tag, "imma", 4) == 0;
}

static void slots(void)
{
    for (uint32_t j = 0; j < 3u; j++) {
        const lt_ssrc_t *v = &I.src[j];

        if (v->kind == LT_SK_REG)  printf(" R%u", v->reg);
        if (v->kind == LT_SK_UREG) printf(" UR%u", v->reg);
        if (v->kind == LT_SK_IMM)  printf(" #%x", v->imm);
        if (v->kind == LT_SK_CB)   printf(" c%u[%x]", v->cbi, v->cbo);
        if (v->kind != LT_SK_NONE && v->neg != 0u) printf(" neg%u", j);
        if (v->kind != LT_SK_NONE && v->abs != 0u) printf(" abs%u", j);
    }
}

static void flds(void)
{
    for (uint32_t k = 0; k < (uint32_t)LT_SN_COUNT; k++) {
        if (I.on[k] == 0u || k == (uint32_t)LT_SN_DST
            || k == (uint32_t)LT_SN_UDST || noise(lt_sfnm[k])) continue;
        printf(" %s=%llx", lt_sfnm[k], (unsigned long long)I.f[k]);
    }
}

static void one(const char *tag, uint32_t at)
{
    const lt_si_t *e;
    uint64_t       lo, hi, w[2];

    memcpy(&lo, NM.code + at, 8u);
    memcpy(&hi, NM.code + at + 8u, 8u);
    if (lt_sdec(&I, lo, hi, LT_S_SM89) != LT_OK) {
        printf("%-14s NODECODE %03x\n", tag, (unsigned)(lo & 0xFFFu));
        return;
    }
    printf("%-14s %-6s", tag, I.mnem);
    if (I.on[LT_SN_DST])  printf(" R%u", (unsigned)I.f[LT_SN_DST]);
    if (I.on[LT_SN_UDST]) printf(" UR%u", (unsigned)I.f[LT_SN_UDST]);
    slots();
    flds();
    if (istns(tag))
        printf(" wrb=%llu rdb=%llu wtm=%llu delay=%llu yld=%llu",
               (unsigned long long)I.f[LT_SN_WRB],
               (unsigned long long)I.f[LT_SN_RDB],
               (unsigned long long)I.f[LT_SN_WTM],
               (unsigned long long)I.f[LT_SN_DELAY],
               (unsigned long long)I.f[LT_SN_YLD]);
    e = entry(I.op, I.form);
    if (e == NULL) printf(" NOENTRY");
    else {
        again(w, e, &I);
        if (w[0] != lo || w[1] != hi)
            printf(" unclaimed=%016llx%016llx",
                   (unsigned long long)(w[1] ^ hi),
                   (unsigned long long)(w[0] ^ lo));
    }
    printf("\n");
}

/* A tensor run's base must sit on a boundary of its own width or the SM
   rejects it. Prove every emitted operand does, so a future drift fails. */
static int aln(uint32_t base, uint32_t w)
{
    uint32_t a = 1u;

    while (a < w) a <<= 1;
    return (base & (a - 1u)) == 0u;
}

static void tchk(const cas_t *c)
{
    const lt_frag_t *x;
    uint32_t         nar, nbr;

    if (c->op != (uint8_t)LT_IR_FRAG || c->md >= lt_ir_fragn) return;
    x   = &lt_ir_frag[c->md];
    nar = (uint32_t)x->na * lt_itbits(x->ta) / 32u;
    nbr = (uint32_t)x->nb * lt_itbits(x->tb) / 32u;
    for (uint32_t at = 0; at + 16u <= NM.clen; at += 16u) {
        uint64_t lo, hi;

        memcpy(&lo, NM.code + at, 8u);
        memcpy(&hi, NM.code + at + 8u, 8u);
        if (lt_sdec(&I, lo, hi, LT_S_SM89) != LT_OK) continue;
        if (strcmp(I.mnem, "hmma") != 0 && strcmp(I.mnem, "imma") != 0)
            continue;
        if (!aln((uint32_t)I.f[LT_SN_RC], (uint32_t)x->nd)
            || !aln((uint32_t)I.f[LT_SN_RA], nar)
            || !aln((uint32_t)I.f[LT_SN_RB], nbr))
            printf("%-14s MISALIGN acc=R%u a=R%u b=R%u\n", c->tag,
                   (unsigned)I.f[LT_SN_RC], (unsigned)I.f[LT_SN_RA],
                   (unsigned)I.f[LT_SN_RB]);
    }
}

static void case1(const cas_t *c, int cof)
{
    mkblk(c, cof);
    lt_nini(&NM, "assay", 1u);
    if (lt_nemit(&NM, &B) != LT_OK) {
        printf("%-14s REFUSED\n", c->tag);
        return;
    }
    for (uint32_t at = 0; at + 16u <= NM.clen; at += 16u) {
        uint64_t lo;

        memcpy(&lo, NM.code + at, 8u);
        if ((lo & 0xFFFu) == 0x918u) break;
        one(c->tag, at);
    }
    tchk(c);
}

int main(void)
{
    for (uint32_t c = 0; c < NCAS; c++)  case1(&CAS[c], 0);
    for (uint32_t c = 0; c < NMCAS; c++) case1(&MCAS[c], 1);
    return 0;
}
