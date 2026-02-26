/*
 * tcor.c — what a host answers, not what it accepts.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_ir.h"
#include "lt_why.h"

/* ---- Cases ---- */

typedef struct {
    const char *tag;
    uint8_t     op;
    uint8_t     ty;
    uint8_t     sty;
    uint8_t     md;
    uint8_t     na;
    uint8_t     rw;
    uint64_t    a, b, c;
    uint64_t    want;
} cor_t;

#define NAN32   0x7FC00000ull
#define PNAN32  0x7FD55555ull
#define NAN64   0x7FF8000000000000ull
#define PNAN64  0x7FF5555555555555ull
#define INF32   0x7F800000ull
#define NZERO32 0x80000000ull
#define BIG32   0x501502F9ull
#define NBIG32  0xD01502F9ull
#define ONE32   0x3F800000ull
#define TWO32   0x40000000ull
#define FOUR32  0x40800000ull
#define M1F32   0xBF800000ull

static const cor_t COR[] = {
{ "iadd.i32",   LT_IR_IADD,  LT_IT_I32, 0, 0, 2, 0, 7, 5, 0, 12 },
{ "isub.i32",   LT_IR_ISUB,  LT_IT_I32, 0, 0, 2, 0, 5, 7, 0, 0xFFFFFFFEull },
{ "imul.i32",   LT_IR_IMUL,  LT_IT_I32, 0, 0, 2, 0, 0xFFFFFFFFull, 3, 0,
                0xFFFFFFFDull },
{ "imulh.u32",  LT_IR_IMULH, LT_IT_U32, 0, 0, 2, 0, 0xFFFFFFFFull,
                0xFFFFFFFFull, 0, 0xFFFFFFFEull },
{ "imulh.i32",  LT_IR_IMULH, LT_IT_I32, 0, 0, 2, 0, 0xFFFFFFFFull,
                0xFFFFFFFFull, 0, 0 },
{ "idiv.i32",   LT_IR_IDIV,  LT_IT_I32, 0, 0, 2, 0, 0xFFFFFFF9ull, 2, 0,
                0xFFFFFFFDull },
{ "idiv.u32",   LT_IR_IDIV,  LT_IT_U32, 0, 0, 2, 0, 0xFFFFFFFFull, 2, 0,
                0x7FFFFFFFull },
{ "idiv.zero",  LT_IR_IDIV,  LT_IT_I32, 0, 0, 2, 0, 7, 0, 0, 0 },
{ "idiv.ovf32", LT_IR_IDIV,  LT_IT_I32, 0, 0, 2, 0, 0x80000000ull,
                0xFFFFFFFFull, 0, 0x80000000ull },
{ "irem.ovf32", LT_IR_IREM,  LT_IT_I32, 0, 0, 2, 0, 0x80000000ull,
                0xFFFFFFFFull, 0, 0 },
{ "idiv.ovf64", LT_IR_IDIV,  LT_IT_I64, 0, 0, 2, 0, 0x8000000000000000ull,
                0xFFFFFFFFFFFFFFFFull, 0, 0x8000000000000000ull },
{ "irem.ovf64", LT_IR_IREM,  LT_IT_I64, 0, 0, 2, 0, 0x8000000000000000ull,
                0xFFFFFFFFFFFFFFFFull, 0, 0 },
{ "irem.i32",   LT_IR_IREM,  LT_IT_I32, 0, 0, 2, 0, 0xFFFFFFF9ull, 2, 0,
                0xFFFFFFFFull },
{ "ineg.i32",   LT_IR_INEG,  LT_IT_I32, 0, 0, 1, 0, 7, 0, 0, 0xFFFFFFF9ull },
{ "imin.i32",   LT_IR_IMIN,  LT_IT_I32, 0, 0, 2, 0, 0xFFFFFFFDull, 5, 0,
                0xFFFFFFFDull },
{ "imax.i32",   LT_IR_IMAX,  LT_IT_I32, 0, 0, 2, 0, 0xFFFFFFFDull, 5, 0, 5 },
{ "imin.u32",   LT_IR_IMIN,  LT_IT_U32, 0, 0, 2, 0, 0xFFFFFFFDull, 5, 0, 5 },
{ "imax.u32",   LT_IR_IMAX,  LT_IT_U32, 0, 0, 2, 0, 0xFFFFFFFDull, 5, 0,
                0xFFFFFFFDull },
{ "iadd.i64",   LT_IR_IADD,  LT_IT_I64, 0, 0, 2, 0, 0xFFFFFFFFull, 1, 0,
                0x100000000ull },
{ "imin.i64",   LT_IR_IMIN,  LT_IT_I64, 0, 0, 2, 0, 0xFFFFFFFFFFFFFFFDull,
                5, 0, 0xFFFFFFFFFFFFFFFDull },
{ "imax.i64",   LT_IR_IMAX,  LT_IT_I64, 0, 0, 2, 0, 0xFFFFFFFFFFFFFFFDull,
                5, 0, 5 },
{ "imin.u64",   LT_IR_IMIN,  LT_IT_U64, 0, 0, 2, 0, 0xFFFFFFFFFFFFFFFDull,
                5, 0, 5 },
{ "imax.u64",   LT_IR_IMAX,  LT_IT_U64, 0, 0, 2, 0, 0xFFFFFFFFFFFFFFFDull,
                5, 0, 0xFFFFFFFFFFFFFFFDull },

{ "bshl.b32",   LT_IR_BSHL,  LT_IT_B32, 0, 0, 2, 0, 1, 31, 0, 0x80000000ull },
{ "bshr.u32",   LT_IR_BSHR,  LT_IT_U32, 0, 0, 2, 0, 0x80000000ull, 31, 0, 1 },
{ "bsar.i32",   LT_IR_BSAR,  LT_IT_I32, 0, 0, 2, 0, 0x80000000ull, 31, 0,
                0xFFFFFFFFull },
{ "bshl.b64",   LT_IR_BSHL,  LT_IT_B64, 0, 0, 2, 0, 1, 63, 0,
                0x8000000000000000ull },
{ "band.b32",   LT_IR_BAND,  LT_IT_B32, 0, 0, 2, 0, 0xF0F0F0F0ull,
                0xCCCCCCCCull, 0, 0xC0C0C0C0ull },
{ "bor.b32",    LT_IR_BOR,   LT_IT_B32, 0, 0, 2, 0, 0xF0F0F0F0ull,
                0xCCCCCCCCull, 0, 0xFCFCFCFCull },
{ "bxor.b32",   LT_IR_BXOR,  LT_IT_B32, 0, 0, 2, 0, 0xF0F0F0F0ull,
                0xCCCCCCCCull, 0, 0x3C3C3C3Cull },
{ "bnot.b32",   LT_IR_BNOT,  LT_IT_B32, 0, 0, 1, 0, 0xF0F0F0F0ull, 0, 0,
                0x0F0F0F0Full },
{ "bpopc.b32",  LT_IR_BPOPC, LT_IT_B32, 0, 0, 1, 0, 0xFFFFFFFFull, 0, 0, 32 },
{ "bpopc.b64",  LT_IR_BPOPC, LT_IT_B64, 0, 0, 1, 0, 0xFFFFFFFF00000000ull,
                0, 0, 32 },
{ "bpopc.b64.mix", LT_IR_BPOPC, LT_IT_B64, 0, 0, 1, 0, 0x1FFFFFFFFull,
                0, 0, 33 },
{ "bclz.b32.0", LT_IR_BCLZ,  LT_IT_B32, 0, 0, 1, 0, 0, 0, 0, 32 },
{ "bclz.b32.1", LT_IR_BCLZ,  LT_IT_B32, 0, 0, 1, 0, 1, 0, 0, 31 },
{ "bclz.b64",   LT_IR_BCLZ,  LT_IT_B64, 0, 0, 1, 0, 0x100000000ull, 0, 0, 31 },
{ "bclz.b64.0", LT_IR_BCLZ,  LT_IT_B64, 0, 0, 1, 0, 0, 0, 0, 64 },
{ "bbrev.b32",  LT_IR_BBREV, LT_IT_B32, 0, 0, 1, 0, 1, 0, 0, 0x80000000ull },
{ "bbrev.b64",  LT_IR_BBREV, LT_IT_B64, 0, 0, 1, 0, 1, 0, 0,
                0x8000000000000000ull },
{ "bbrev.b64.mix", LT_IR_BBREV, LT_IT_B64, 0, 0, 1, 0, 0x0123456789ABCDEFull,
                0, 0, 0xF7B3D591E6A2C480ull },

{ "cvt.f32.i32", LT_IR_CVT, LT_IT_F32, LT_IT_I32, 0, 1, 0, 0xFFFFFFFFull,
                0, 0, M1F32 },
{ "cvt.f32.u32", LT_IR_CVT, LT_IT_F32, LT_IT_U32, 0, 1, 0, 0xFFFFFFFFull,
                0, 0, 0x4F800000ull },
{ "cvt.i32.f32", LT_IR_CVT, LT_IT_I32, LT_IT_F32, 0, 1, 0, 0xC0600000ull,
                0, 0, 0xFFFFFFFDull },
{ "cvt.u32.f32", LT_IR_CVT, LT_IT_U32, LT_IT_F32, 0, 1, 0, 0x4F32D05Eull,
                0, 0, 3000000000ull },
{ "cvt.f64.i32", LT_IR_CVT, LT_IT_F64, LT_IT_I32, 0, 1, 0, 0xFFFFFFFFull,
                0, 0, 0xBFF0000000000000ull },

{ "fadd.f32",   LT_IR_FADD,  LT_IT_F32, 0, 0, 2, 0, ONE32, TWO32, 0,
                0x40400000ull },
{ "fsub.f32",   LT_IR_FSUB,  LT_IT_F32, 0, 0, 2, 0, ONE32, TWO32, 0, M1F32 },
{ "fmul.f32",   LT_IR_FMUL,  LT_IT_F32, 0, 0, 2, 0, TWO32, FOUR32, 0,
                0x41000000ull },
{ "fdiv.f32",   LT_IR_FDIV,  LT_IT_F32, 0, 0, 2, 0, FOUR32, TWO32, 0, TWO32 },
{ "fneg.f32",   LT_IR_FNEG,  LT_IT_F32, 0, 0, 1, 0, ONE32, 0, 0, M1F32 },
{ "fabs.f32",   LT_IR_FABS,  LT_IT_F32, 0, 0, 1, 0, M1F32, 0, 0, ONE32 },
{ "fsqrt.f32",  LT_IR_FSQRT, LT_IT_F32, 0, 0, 1, 0, FOUR32, 0, 0, TWO32 },
{ "fmin.f32",   LT_IR_FMIN,  LT_IT_F32, 0, 0, 2, 0, M1F32, ONE32, 0, M1F32 },
{ "fmax.f32",   LT_IR_FMAX,  LT_IT_F32, 0, 0, 2, 0, M1F32, ONE32, 0, ONE32 },
{ "fma.f32",    LT_IR_FMA,   LT_IT_F32, 0, 0, 3, 0, TWO32, FOUR32, ONE32,
                0x41100000ull },
{ "ftrunc.f32", LT_IR_FTRUNC, LT_IT_F32, 0, 0, 1, 0, 0x40200000ull, 0, 0,
                0x40000000ull },
{ "ftrunc.f32.neg", LT_IR_FTRUNC, LT_IT_F32, 0, 0, 1, 0, 0xC0200000ull, 0, 0,
                0xC0000000ull },
{ "ftrunc.f32.half", LT_IR_FTRUNC, LT_IT_F32, 0, 0, 1, 0, 0xBF000000ull, 0, 0,
                0x80000000ull },
{ "ftrunc.f64.neg", LT_IR_FTRUNC, LT_IT_F64, 0, 0, 1, 0, 0xC004000000000000ull,
                0, 0, 0xC000000000000000ull },
{ "fftz.f32.den", LT_IR_FFTZ, LT_IT_F32, 0, 0, 1, 0, 1, 0, 0, 0 },
{ "fftz.f32.negden", LT_IR_FFTZ, LT_IT_F32, 0, 0, 1, 0, 0x80000001ull, 0, 0,
                0x80000000ull },
{ "fftz.f32.min", LT_IR_FFTZ, LT_IT_F32, 0, 0, 1, 0, 0x00800000ull, 0, 0,
                0x00800000ull },
{ "fftz.f32.norm", LT_IR_FFTZ, LT_IT_F32, 0, 0, 1, 0, M1F32, 0, 0, M1F32 },
{ "fftz.f32.nan", LT_IR_FFTZ, LT_IT_F32, 0, 0, 1, 0, NAN32, 0, 0, NAN32 },
{ "fftz.f32.inf", LT_IR_FFTZ, LT_IT_F32, 0, 0, 1, 0, 0x7F800000ull, 0, 0,
                0x7F800000ull },
{ "fftz.f64.den", LT_IR_FFTZ, LT_IT_F64, 0, 0, 1, 0, 1, 0, 0, 0 },
{ "fftz.f64.min", LT_IR_FFTZ, LT_IT_F64, 0, 0, 1, 0, 0x0010000000000000ull,
                0, 0, 0x0010000000000000ull },

{ "cmp.i32.lt", LT_IR_CMP,   LT_IT_I32, 0, LT_CM_LT, 2, 8, 0xFFFFFFFDull,
                5, 0, 1 },
{ "cmp.u32.lt", LT_IR_CMP,   LT_IT_U32, 0, LT_CM_LT, 2, 8, 0xFFFFFFFDull,
                5, 0, 0 },
{ "cmp.i32.ge", LT_IR_CMP,   LT_IT_I32, 0, LT_CM_GE, 2, 8, 5, 5, 0, 1 },
{ "cmp.f32.eq", LT_IR_CMP,   LT_IT_F32, 0, LT_CM_EQ, 2, 8, ONE32, ONE32,
                0, 1 },
{ "cmp.f32.nan.eq", LT_IR_CMP, LT_IT_F32, 0, LT_CM_EQ, 2, 8, NAN32, ONE32,
                0, 0 },
{ "cmp.f32.nan.ne", LT_IR_CMP, LT_IT_F32, 0, LT_CM_NE, 2, 8, NAN32, ONE32,
                0, 0 },
{ "cmp.f32.nan.neu", LT_IR_CMP, LT_IT_F32, 0, LT_CM_NEU, 2, 8, NAN32, ONE32,
                0, 1 },
{ "cmp.f32.nan.ltu", LT_IR_CMP, LT_IT_F32, 0, LT_CM_LTU, 2, 8, NAN32, ONE32,
                0, 1 },
{ "cmp.f32.nan.geu", LT_IR_CMP, LT_IT_F32, 0, LT_CM_GEU, 2, 8, NAN32, ONE32,
                0, 1 },
{ "cmp.f32.num", LT_IR_CMP,  LT_IT_F32, 0, LT_CM_NUM, 2, 8, NAN32, ONE32,
                0, 0 },
{ "cmp.f32.nan", LT_IR_CMP,  LT_IT_F32, 0, LT_CM_NAN, 2, 8, NAN32, ONE32,
                0, 1 },

{ "fmin.nan.a", LT_IR_FMIN,  LT_IT_F32, 0, 0, 2, 0, PNAN32, ONE32, 0, NAN32 },
{ "fmin.nan.b", LT_IR_FMIN,  LT_IT_F32, 0, 0, 2, 0, ONE32, PNAN32, 0, NAN32 },
{ "fmax.nan.a", LT_IR_FMAX,  LT_IT_F32, 0, 0, 2, 0, PNAN32, ONE32, 0, NAN32 },
{ "fmax.nan.b", LT_IR_FMAX,  LT_IT_F32, 0, 0, 2, 0, ONE32, PNAN32, 0, NAN32 },
{ "fmin.zero",  LT_IR_FMIN,  LT_IT_F32, 0, 0, 2, 0, NZERO32, 0, 0, 0 },
{ "fmax.zero",  LT_IR_FMAX,  LT_IT_F32, 0, 0, 2, 0, 0, NZERO32, 0, NZERO32 },
{ "fmin.f64.nan", LT_IR_FMIN, LT_IT_F64, 0, 0, 2, 0, PNAN64,
                0x3FF0000000000000ull, 0, NAN64 },
{ "fadd.nan",   LT_IR_FADD,  LT_IT_F32, 0, 0, 2, 0, PNAN32, ONE32, 0, NAN32 },
{ "fmul.inf0",  LT_IR_FMUL,  LT_IT_F32, 0, 0, 2, 0, INF32, 0, 0, NAN32 },
{ "fdiv.zero",  LT_IR_FDIV,  LT_IT_F32, 0, 0, 2, 0, 0, 0, 0, NAN32 },
{ "fsqrt.neg",  LT_IR_FSQRT, LT_IT_F32, 0, 0, 1, 0, M1F32, 0, 0, NAN32 },
{ "fma.nan",    LT_IR_FMA,   LT_IT_F32, 0, 0, 3, 0, PNAN32, ONE32, ONE32,
                NAN32 },
{ "fma.inf0",   LT_IR_FMA,   LT_IT_F32, 0, 0, 3, 0, INF32, 0, ONE32, NAN32 },
{ "fadd.f64.nan", LT_IR_FADD, LT_IT_F64, 0, 0, 2, 0, PNAN64,
                0x3FF0000000000000ull, 0, NAN64 },
{ "fneg.nan",   LT_IR_FNEG,  LT_IT_F32, 0, 0, 1, 0, PNAN32, 0, 0,
                0xFFD55555ull },
{ "fabs.nan",   LT_IR_FABS,  LT_IT_F32, 0, 0, 1, 0, 0xFFD55555ull, 0, 0,
                PNAN32 },

{ "cvt.i32.big",  LT_IR_CVT, LT_IT_I32, LT_IT_F32, 0, 1, 0, BIG32, 0, 0,
                0x7FFFFFFFull },
{ "cvt.i32.nbig", LT_IR_CVT, LT_IT_I32, LT_IT_F32, 0, 1, 0, NBIG32, 0, 0,
                0x80000000ull },
{ "cvt.i32.nan",  LT_IR_CVT, LT_IT_I32, LT_IT_F32, 0, 1, 0, NAN32, 0, 0, 0 },
{ "cvt.u32.big",  LT_IR_CVT, LT_IT_U32, LT_IT_F32, 0, 1, 0, BIG32, 0, 0,
                0xFFFFFFFFull },
{ "cvt.u32.neg",  LT_IR_CVT, LT_IT_U32, LT_IT_F32, 0, 1, 0, M1F32, 0, 0, 0 },
{ "cvt.u32.nan",  LT_IR_CVT, LT_IT_U32, LT_IT_F32, 0, 1, 0, NAN32, 0, 0, 0 },
{ "cvt.i8.big",   LT_IR_CVT, LT_IT_I8,  LT_IT_F32, 0, 1, 0, BIG32, 0, 0, 0x7F },
{ "cvt.i8.nbig",  LT_IR_CVT, LT_IT_I8,  LT_IT_F32, 0, 1, 0, NBIG32, 0, 0,
                0x80 },
{ "cvt.u8.neg",   LT_IR_CVT, LT_IT_U8,  LT_IT_F32, 0, 1, 0, M1F32, 0, 0, 0 },
{ "cvt.i16.big",  LT_IR_CVT, LT_IT_I16, LT_IT_F32, 0, 1, 0, BIG32, 0, 0,
                0x7FFF },
{ "cvt.i32.f64.big", LT_IR_CVT, LT_IT_I32, LT_IT_F64, 0, 1, 0,
                0x4202A1F400000000ull, 0, 0, 0x7FFFFFFFull },
{ "cvt.u64.f64",  LT_IR_CVT, LT_IT_U64, LT_IT_F64, 0, 1, 0,
                0x43F0000000000000ull, 0, 0, 0xFFFFFFFFFFFFFFFFull },
{ "cvt.u64.mid",  LT_IR_CVT, LT_IT_U64, LT_IT_F64, 0, 1, 0,
                0x43E0000000000000ull, 0, 0, 0x8000000000000000ull },
{ "cvt.u64.small", LT_IR_CVT, LT_IT_U64, LT_IT_F64, 0, 1, 0,
                0x4059000000000000ull, 0, 0, 100 },
{ "cvt.u64.neg",  LT_IR_CVT, LT_IT_U64, LT_IT_F64, 0, 1, 0,
                0xBFF0000000000000ull, 0, 0, 0 },
{ "cvt.u64.nan",  LT_IR_CVT, LT_IT_U64, LT_IT_F64, 0, 1, 0, NAN64, 0, 0, 0 },
{ "cvt.i64.f64.big", LT_IR_CVT, LT_IT_I64, LT_IT_F64, 0, 1, 0,
                0x43F0000000000000ull, 0, 0, 0x7FFFFFFFFFFFFFFFull },
{ "cvt.i64.f64.neg", LT_IR_CVT, LT_IT_I64, LT_IT_F64, 0, 1, 0,
                0xC3F0000000000000ull, 0, 0, 0x8000000000000000ull },

{ "bshl.u32.40",  LT_IR_BSHL, LT_IT_U32, 0, 0, 2, 0, 1, 40, 0, 0x100 },
{ "bshr.u32.40",  LT_IR_BSHR, LT_IT_U32, 0, 0, 2, 0, 0x80000000ull, 40, 0,
                0x800000 },
{ "bsar.i32.40",  LT_IR_BSAR, LT_IT_I32, 0, 0, 2, 0, 0x80000000ull, 40, 0,
                0xFF800000ull },
{ "bshl.u8.9",    LT_IR_BSHL, LT_IT_U8,  0, 0, 2, 0, 1, 9, 0, 2 },
{ "bshr.u8.9",    LT_IR_BSHR, LT_IT_U8,  0, 0, 2, 0, 0x80, 9, 0, 0x40 },
{ "bshr.i8.1",    LT_IR_BSHR, LT_IT_I8,  0, 0, 2, 0, 0x80, 1, 0, 0x40 },
{ "bsar.i8.1",    LT_IR_BSAR, LT_IT_I8,  0, 0, 2, 0, 0x80, 1, 0, 0xC0 },
{ "bsar.b8.1",    LT_IR_BSAR, LT_IT_B8,  0, 0, 2, 0, 0x80, 1, 0, 0xC0 },
{ "bshl.u16.17",  LT_IR_BSHL, LT_IT_U16, 0, 0, 2, 0, 1, 17, 0, 2 },

{ "bpopc.u8",     LT_IR_BPOPC, LT_IT_U8,  0, 0, 1, 0, 0xFF, 0, 0, 8 },
{ "bpopc.i8.neg", LT_IR_BPOPC, LT_IT_I8,  0, 0, 1, 0, 0x80, 0, 0, 1 },
{ "bpopc.u16",    LT_IR_BPOPC, LT_IT_U16, 0, 0, 1, 0, 0xFFFF, 0, 0, 16 },
{ "bclz.u8.1",    LT_IR_BCLZ,  LT_IT_U8,  0, 0, 1, 0, 1, 0, 0, 7 },
{ "bclz.u8.0",    LT_IR_BCLZ,  LT_IT_U8,  0, 0, 1, 0, 0, 0, 0, 8 },
{ "bclz.i8.neg",  LT_IR_BCLZ,  LT_IT_I8,  0, 0, 1, 0, 0x80, 0, 0, 0 },
{ "bclz.u16.1",   LT_IR_BCLZ,  LT_IT_U16, 0, 0, 1, 0, 1, 0, 0, 15 },
{ "bbrev.b8",     LT_IR_BBREV, LT_IT_B8,  0, 0, 1, 0, 1, 0, 0, 0x80 },
{ "bbrev.b16",    LT_IR_BBREV, LT_IT_B16, 0, 0, 1, 0, 1, 0, 0, 0x8000 },
{ "bbrev.b8.mix", LT_IR_BBREV, LT_IT_B8,  0, 0, 1, 0, 0x0F, 0, 0, 0xF0 },

{ "fadd.f16",   LT_IR_FADD,  LT_IT_F16, 0, 0, 2, 0, 0x3C00, 0x4000, 0,
                0x4200 },
{ "fsub.f16",   LT_IR_FSUB,  LT_IT_F16, 0, 0, 2, 0, 0x4200, 0x3C00, 0,
                0x4000 },
{ "fmul.f16",   LT_IR_FMUL,  LT_IT_F16, 0, 0, 2, 0, 0x4000, 0x3E00, 0,
                0x4200 },
{ "fdiv.f16",   LT_IR_FDIV,  LT_IT_F16, 0, 0, 2, 0, 0x3C00, 0x4000, 0,
                0x3800 },
{ "fdiv.f16.3", LT_IR_FDIV,  LT_IT_F16, 0, 0, 2, 0, 0x3C00, 0x4200, 0,
                0x3555 },
{ "fdiv.f16.uf", LT_IR_FDIV, LT_IT_F16, 0, 0, 2, 0, 0x0001, 0x7BFF, 0, 0 },
{ "fsqrt.f16",  LT_IR_FSQRT, LT_IT_F16, 0, 0, 1, 0, 0x4400, 0, 0, 0x4000 },
{ "fmin.f16",   LT_IR_FMIN,  LT_IT_F16, 0, 0, 2, 0, 0x3C00, 0x4000, 0,
                0x3C00 },
{ "fmax.f16",   LT_IR_FMAX,  LT_IT_F16, 0, 0, 2, 0, 0x3C00, 0x4000, 0,
                0x4000 },
{ "fadd.f16.rn", LT_IR_FADD, LT_IT_F16, 0, 0, 2, 0, 0x7BFF, 0x4B80, 0,
                0x7BFF },
{ "fadd.f16.ovf", LT_IR_FADD, LT_IT_F16, 0, 0, 2, 0, 0x7BFF, 0x7BFF, 0,
                0x7C00 },
{ "fmul.f16.sub", LT_IR_FMUL, LT_IT_F16, 0, 0, 2, 0, 0x0400, 0x3800, 0,
                0x0200 },
{ "fadd.f16.sub", LT_IR_FADD, LT_IT_F16, 0, 0, 2, 0, 0x0001, 0x0001, 0,
                0x0002 },
{ "fadd.f16.nan", LT_IR_FADD, LT_IT_F16, 0, 0, 2, 0, 0x7D55, 0x3C00, 0,
                0x7E00 },
{ "fneg.f16.nan", LT_IR_FNEG, LT_IT_F16, 0, 0, 1, 0, 0x7D55, 0, 0, 0xFD55 },
{ "fabs.f16.nan", LT_IR_FABS, LT_IT_F16, 0, 0, 1, 0, 0xFD55, 0, 0, 0x7D55 },
{ "fftz.f16",   LT_IR_FFTZ,  LT_IT_F16, 0, 0, 1, 0, 0x0200, 0, 0, 0 },
{ "fftz.f16.neg", LT_IR_FFTZ, LT_IT_F16, 0, 0, 1, 0, 0x8200, 0, 0, 0x8000 },
{ "fftz.f16.norm", LT_IR_FFTZ, LT_IT_F16, 0, 0, 1, 0, 0x0400, 0, 0, 0x0400 },
{ "ffloor.f16", LT_IR_FFLOOR, LT_IT_F16, 0, 0, 1, 0, 0x3E00, 0, 0, 0x3C00 },
{ "fceil.f16",  LT_IR_FCEIL, LT_IT_F16, 0, 0, 1, 0, 0x3E00, 0, 0, 0x4000 },
{ "frcp.f16",   LT_IR_FRCP,  LT_IT_F16, 0, 0, 1, 0, 0x4000, 0, 0, 0x3800 },

{ "cmp.f16.lt", LT_IR_CMP,   LT_IT_F16, 0, LT_CM_LT, 2, 0, 0x3C00, 0x4000,
                0, 1 },
{ "cmp.f16.gt", LT_IR_CMP,   LT_IT_F16, 0, LT_CM_GT, 2, 0, 0x3C00, 0x4000,
                0, 0 },
{ "cmp.f16.nan", LT_IR_CMP,  LT_IT_F16, 0, LT_CM_NAN, 2, 0, 0x7E00, 0x3C00,
                0, 1 },
{ "cmp.bf16.lt", LT_IR_CMP,  LT_IT_BF16, 0, LT_CM_LT, 2, 0, 0x3F80, 0x4000,
                0, 1 },

{ "fadd.bf16",  LT_IR_FADD,  LT_IT_BF16, 0, 0, 2, 0, 0x3F80, 0x4000, 0,
                0x4040 },
{ "fmul.bf16",  LT_IR_FMUL,  LT_IT_BF16, 0, 0, 2, 0, 0x4000, 0x3FC0, 0,
                0x4040 },
{ "fdiv.bf16",  LT_IR_FDIV,  LT_IT_BF16, 0, 0, 2, 0, 0x3F80, 0x4040, 0,
                0x3EAB },
{ "fadd.bf16.re", LT_IR_FADD, LT_IT_BF16, 0, 0, 2, 0, 0x3F80, 0x3B80, 0,
                0x3F80 },
{ "fadd.bf16.ro", LT_IR_FADD, LT_IT_BF16, 0, 0, 2, 0, 0x3F81, 0x3B80, 0,
                0x3F82 },
{ "fadd.bf16.sub", LT_IR_FADD, LT_IT_BF16, 0, 0, 2, 0, 0x0001, 0x0001, 0,
                0x0002 },
{ "fmul.bf16.uf", LT_IR_FMUL, LT_IT_BF16, 0, 0, 2, 0, 0x0001, 0x3F00, 0, 0 },
{ "fadd.bf16.nan", LT_IR_FADD, LT_IT_BF16, 0, 0, 2, 0, 0x7FC5, 0x3F80, 0,
                0x7FC0 },
{ "fneg.bf16.nan", LT_IR_FNEG, LT_IT_BF16, 0, 0, 1, 0, 0x7FC5, 0, 0,
                0xFFC5 },
{ "fftz.bf16",  LT_IR_FFTZ,  LT_IT_BF16, 0, 0, 1, 0, 0x0040, 0, 0, 0 },
{ "fftz.bf16.norm", LT_IR_FFTZ, LT_IT_BF16, 0, 0, 1, 0, 0x0080, 0, 0,
                0x0080 },

{ "cvt.f16.f32.e", LT_IR_CVT, LT_IT_F16, LT_IT_F32, 0, 1, 0, 0x3F801000ull,
                0, 0, 0x3C00 },
{ "cvt.f16.f32.o", LT_IR_CVT, LT_IT_F16, LT_IT_F32, 0, 1, 0, 0x3F803000ull,
                0, 0, 0x3C02 },
{ "cvt.f16.f32.z", LT_IR_CVT, LT_IT_F16, LT_IT_F32, 0, 1, 0, 0x33000000ull,
                0, 0, 0 },
{ "cvt.f16.f32.s", LT_IR_CVT, LT_IT_F16, LT_IT_F32, 0, 1, 0, 0x33C00000ull,
                0, 0, 0x0002 },
{ "cvt.f32.f16",   LT_IR_CVT, LT_IT_F32, LT_IT_F16, 0, 1, 0, 0x3C00, 0, 0,
                0x3F800000ull },
{ "cvt.f32.f16.s", LT_IR_CVT, LT_IT_F32, LT_IT_F16, 0, 1, 0, 0x0001, 0, 0,
                0x33800000ull },
{ "cvt.f64.f16",   LT_IR_CVT, LT_IT_F64, LT_IT_F16, 0, 1, 0, 0x3C00, 0, 0,
                0x3FF0000000000000ull },
{ "cvt.bf16.f32.e", LT_IR_CVT, LT_IT_BF16, LT_IT_F32, 0, 1, 0, 0x3F808000ull,
                0, 0, 0x3F80 },
{ "cvt.bf16.f32.o", LT_IR_CVT, LT_IT_BF16, LT_IT_F32, 0, 1, 0, 0x3F818000ull,
                0, 0, 0x3F82 },
{ "cvt.bf16.f32.v", LT_IR_CVT, LT_IT_BF16, LT_IT_F32, 0, 1, 0, 0x7F7FFFFFull,
                0, 0, 0x7F80 },
{ "cvt.f32.bf16",  LT_IR_CVT, LT_IT_F32, LT_IT_BF16, 0, 1, 0, 0x3F80, 0, 0,
                0x3F800000ull },
{ "cvt.bf16.f16",  LT_IR_CVT, LT_IT_BF16, LT_IT_F16, 0, 1, 0, 0x3C00, 0, 0,
                0x3F80 },
{ "cvt.f16.bf16",  LT_IR_CVT, LT_IT_F16, LT_IT_BF16, 0, 1, 0, 0x3F80, 0, 0,
                0x3C00 },
{ "cvt.f16.i32",   LT_IR_CVT, LT_IT_F16, LT_IT_I32, 0, 1, 0, 3, 0, 0,
                0x4200 },
{ "cvt.f16.i32.n", LT_IR_CVT, LT_IT_F16, LT_IT_I32, 0, 1, 0, 0xFFFFFFFDull,
                0, 0, 0xC200 },
{ "cvt.f16.i32.b", LT_IR_CVT, LT_IT_F16, LT_IT_I32, 0, 1, 0, 100000, 0, 0,
                0x7C00 },
{ "cvt.i32.f16",   LT_IR_CVT, LT_IT_I32, LT_IT_F16, 0, 1, 0, 0x4200, 0, 0,
                3 },
{ "cvt.i32.f16.i", LT_IR_CVT, LT_IT_I32, LT_IT_F16, 0, 1, 0, 0x7C00, 0, 0,
                0x7FFFFFFFull },
{ "cvt.i32.f16.n", LT_IR_CVT, LT_IT_I32, LT_IT_F16, 0, 1, 0, 0x7E00, 0, 0,
                0 },
{ "cvt.i32.bf16",  LT_IR_CVT, LT_IT_I32, LT_IT_BF16, 0, 1, 0, 0x4040, 0, 0,
                3 },

{ "mov.b32",    LT_IR_MOV,   LT_IT_B32, 0, 0, 1, 0, 0xDEADBEEFull, 0, 0,
                0xDEADBEEFull },
{ "readlane",   LT_IR_READLANE, LT_IT_U32, 0, 0, 2, 0, 0xDEADBEEFull, 0, 0,
                0xDEADBEEFull }
};

#define CORN ((uint32_t)(sizeof COR / sizeof COR[0]))

/* ---- Running one case ---- */

static lt_blk_t  B;
static lt_lnch_t LN;
static uint64_t  OUT[4];

static int32_t kon(uint32_t ty, uint64_t v)
{
    int32_t a[1];

    a[0] = lt_bval(&B);
    if (a[0] == LT_V_NONE) return LT_V_NONE;
    if (lt_bemit(&B, LT_IR_CONST, ty, a, 1u, (int64_t)v, 0u) != LT_OK)
        return LT_V_NONE;
    return a[0];
}

static int build(const cor_t *k)
{
    uint32_t st = (k->sty != 0u) ? k->sty : k->ty;
    int64_t  im = (k->op == (uint8_t)LT_IR_CVT)
                ? LT_CPACK(k->md, st) : (int64_t)k->md;
    int32_t  a[5];
    int32_t  p, r;

    lt_bini(&B);

    p = lt_bval(&B);
    a[0] = p;
    a[1] = kon(LT_IT_U32, 0u);
    if (lt_bemit(&B, LT_IR_ARG, LT_IT_U64, a, 2u, 0, 0u) != LT_OK) return 0;

    a[1] = kon(st, k->a);
    if (k->na > 1u) a[2] = kon(st, k->b);
    if (k->na > 2u) a[3] = kon(st, k->c);

    r = lt_bval(&B);
    a[0] = r;
    if (lt_bemit(&B, k->op, k->ty, a, (uint32_t)k->na + 1u, im, 0u) != LT_OK)
        return 0;

    a[0] = p;
    a[1] = kon(LT_IT_U64, 0u);
    a[2] = r;
    if (lt_bemit(&B, LT_IR_STORE, LT_IT_B64, a, 3u, 0, 0u) != LT_OK) return 0;
    return lt_bemit(&B, LT_IR_EXIT, LT_IT_NONE, a, 0u, 0, 0u) == LT_OK;
}

static uint64_t mask(const cor_t *k)
{
    uint32_t w = (k->rw != 0u) ? k->rw : lt_itbits(k->ty);

    return (w >= 64u) ? ~0ull : ((1ull << w) - 1ull);
}

/* ---- The sweep ---- */

static void cor01(void)
{
    uint32_t ran = 0, skip = 0;

    TH_NEEDHOST();

    for (uint32_t i = 0; i < CORN; i++) {
        const cor_t *k = &COR[i];

        if (!build(k))              { skip++; continue; }
        if (lt_bfix(&B) != LT_OK)   { skip++; continue; }
        if (!th_emit(&B))           { skip++; continue; }

        memset(&LN, 0, sizeof LN);
        OUT[0] = 0xA5A5A5A5A5A5A5A5ull;
        LN.arg[0] = (uint64_t)(uintptr_t)OUT;
        LN.lsz[0] = 1u;
        LN.gsz[0] = 1u;
        CHECK(th_go(&LN));

        if ((OUT[0] & mask(k)) != (k->want & mask(k))) {
            printf("  %-18s got %016llX want %016llX\n", k->tag,
                   (unsigned long long)(OUT[0] & mask(k)),
                   (unsigned long long)(k->want & mask(k)));
            nfail++;
            return;
        }
        ran++;
    }
    printf("  %u answered, %u this host will not take\n", ran, skip);
    PASS();
}
TH_REG("cor", 1, "every operation answers what it should", cor01)

static void cor02(void)
{
    for (uint32_t i = 0; i < CORN; i++) {
        CHNE(COR[i].tag, NULL);
        CHECK(COR[i].na >= 1u && COR[i].na <= 3u);
        CHECK(COR[i].op < lt_ir_opn);
        CHECK((uint32_t)COR[i].na + 1u == lt_ir_ops[COR[i].op].arity);
        for (uint32_t j = 0; j < i; j++)
            CHECK(strcmp(COR[j].tag, COR[i].tag) != 0);
    }
    PASS();
}
TH_REG("cor", 2, "every case names a real operation with the right arity", cor02)

/* ---- Local memory ---- */

static int32_t emit(uint32_t op, uint32_t ty, const int32_t *a, uint32_t na,
                    int64_t im)
{
    return lt_bemit(&B, op, ty, a, na, im, 0u) == LT_OK ? a[0] : LT_V_NONE;
}

static void cor03(void)
{
    int32_t a[3], p, z, r;

    TH_NEEDHOST();
    lt_bini(&B);
    B.lmem = 64u;

    p = lt_bval(&B);
    a[0] = p; a[1] = kon(LT_IT_U32, 0u);
    CHNE(emit(LT_IR_ARG, LT_IT_U64, a, 2u, 0), LT_V_NONE);

    z = kon(LT_IT_U64, 0u);
    a[0] = z; a[1] = kon(LT_IT_U64, 16u); a[2] = kon(LT_IT_B32, 0xDEADBEEFull);
    CHNE(emit(LT_IR_LSTORE, LT_IT_B32, a, 3u, 0), LT_V_NONE);

    r = lt_bval(&B);
    a[0] = r; a[1] = z; a[2] = kon(LT_IT_U64, 16u);
    CHNE(emit(LT_IR_LLOAD, LT_IT_B32, a, 3u, 0), LT_V_NONE);

    a[0] = p; a[1] = z; a[2] = r;
    CHNE(emit(LT_IR_STORE, LT_IT_B32, a, 3u, 0), LT_V_NONE);
    CHEQI(lt_bemit(&B, LT_IR_EXIT, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);

    CHEQI(lt_bfix(&B), LT_OK);
    CHECK(th_emit(&B));
    memset(&LN, 0, sizeof LN);
    OUT[0] = 0u;
    LN.arg[0] = (uint64_t)(uintptr_t)OUT;
    LN.lsz[0] = 1u;
    LN.gsz[0] = 1u;
    CHECK(th_go(&LN));
    CHEQX(OUT[0] & 0xFFFFFFFFull, 0xDEADBEEFull);
    PASS();
}
TH_REG("cor", 3, "a local store comes back out of the local load", cor03)

static void cor04(void)
{
    int32_t a[3], p, z, i, o, r;

    TH_NEEDHOST();
    lt_bini(&B);
    B.lmem = 64u;

    p = lt_bval(&B);
    a[0] = p; a[1] = kon(LT_IT_U32, 0u);
    CHNE(emit(LT_IR_ARG, LT_IT_U64, a, 2u, 0), LT_V_NONE);

    z = kon(LT_IT_U64, 0u);
    i = lt_bval(&B);
    a[0] = i;
    CHNE(emit(LT_IR_SREG, LT_IT_U64, a, 1u, (int64_t)LT_SR_LID_X), LT_V_NONE);

    a[0] = z; a[1] = z; a[2] = i;
    CHNE(emit(LT_IR_LSTORE, LT_IT_B32, a, 3u, 0), LT_V_NONE);
    CHEQI(lt_bemit(&B, LT_IR_BAR, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);

    r = lt_bval(&B);
    a[0] = r; a[1] = z; a[2] = z;
    CHNE(emit(LT_IR_LLOAD, LT_IT_B32, a, 3u, 0), LT_V_NONE);

    o = lt_bval(&B);
    a[0] = o; a[1] = i; a[2] = kon(LT_IT_U64, 8u);
    CHNE(emit(LT_IR_IMUL, LT_IT_U64, a, 3u, 0), LT_V_NONE);

    a[0] = p; a[1] = o; a[2] = r;
    CHNE(emit(LT_IR_STORE, LT_IT_B32, a, 3u, 0), LT_V_NONE);
    CHEQI(lt_bemit(&B, LT_IR_EXIT, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);

    CHEQI(lt_bfix(&B), LT_OK);
    CHECK(th_emit(&B));
    memset(&LN, 0, sizeof LN);
    for (uint32_t k = 0; k < 4u; k++) OUT[k] = 0xFFull;
    LN.arg[0] = (uint64_t)(uintptr_t)OUT;
    LN.lsz[0] = 4u;
    LN.gsz[0] = 1u;
    CHECK(th_go(&LN));
    for (uint32_t k = 0; k < 4u; k++) CHEQX(OUT[k] & 0xFFFFFFFFull, k);
    PASS();
}
TH_REG("cor", 4, "a barrier does not let one lane read another lane's frame", cor04)

/* ---- Half precision ---- */

static int taken(uint32_t op, uint32_t ty, uint32_t sty, uint32_t na)
{
    cor_t k;

    memset(&k, 0, sizeof k);
    k.tag = "probe";
    k.op  = (uint8_t)op;
    k.ty  = (uint8_t)ty;
    k.sty = (uint8_t)sty;
    k.na  = (uint8_t)na;
    if (!build(&k))            return 0;
    if (lt_bfix(&B) != LT_OK)  return 0;
    return th_emit(&B);
}

static void cor05(void)
{
    TH_NEEDHOST();
    CHEQI(taken(LT_IR_FADD, LT_IT_F32,  0, 2u), 1);
    CHEQI(taken(LT_IR_FADD, LT_IT_F16,  0, 2u), 1);
    CHEQI(taken(LT_IR_FADD, LT_IT_BF16, 0, 2u), 1);
    CHEQI(taken(LT_IR_FMUL, LT_IT_F16,  0, 2u), 1);
    CHEQI(taken(LT_IR_FMIN, LT_IT_F16,  0, 2u), 1);
    CHEQI(taken(LT_IR_CMP,  LT_IT_F16,  0, 2u), 1);
    CHEQI(taken(LT_IR_CVT,  LT_IT_F32,  LT_IT_F16, 1u), 1);
    CHEQI(taken(LT_IR_CVT,  LT_IT_F16,  LT_IT_F32, 1u), 1);
    CHEQI(taken(LT_IR_CVT,  LT_IT_F16,  LT_IT_I32, 1u), 1);
    CHEQI(taken(LT_IR_MOV,  LT_IT_F16,  0, 1u), 1);
    CHEQI(taken(LT_IR_FMA,  LT_IT_F16,  0, 3u), 0);
    CHEQI(taken(LT_IR_FMA,  LT_IT_BF16, 0, 3u), 0);
    CHEQI(taken(LT_IR_CVT,  LT_IT_F16,  LT_IT_F64, 1u), 0);
    CHEQI(taken(LT_IR_CVT,  LT_IT_BF16, LT_IT_F64, 1u), 0);
    CHEQI(taken(LT_IR_CVT,  LT_IT_BF16, LT_IT_I32, 1u), 0);
    PASS();
}
TH_REG("cor", 5, "half precision answers, and the holes a second rounding "
       "leaves", cor05)

/* ---- EXEC ---- */

static void cor06(void)
{
    int32_t a[3], p, z, o8, o16, good, bad, keep, other, pf;

    TH_NEEDHOST();
    lt_bini(&B);

    p = lt_bval(&B);
    a[0] = p; a[1] = kon(LT_IT_U32, 0u);
    CHNE(emit(LT_IR_ARG, LT_IT_U64, a, 2u, 0), LT_V_NONE);

    z     = kon(LT_IT_U64, 0u);
    o8    = kon(LT_IT_U64, 8u);
    o16   = kon(LT_IT_U64, 16u);
    good  = kon(LT_IT_B64, 0xCAFEull);
    bad   = kon(LT_IT_B64, 0xDEADull);
    keep  = kon(LT_IT_B64, 0x1234ull);
    other = kon(LT_IT_B64, 0xBEEFull);
    pf    = kon(LT_IT_PRED, 0u);
    CHNE(pf, LT_V_NONE);

    a[0] = p; a[1] = z; a[2] = good;
    CHNE(emit(LT_IR_STORE, LT_IT_B64, a, 3u, 0), LT_V_NONE);

    CHEQI(lt_bemit(&B, LT_IR_PUSHEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);
    a[0] = pf;
    CHEQI(lt_bemit(&B, LT_IR_ANDEXEC, LT_IT_PRED, a, 1u, 0, 0u), LT_OK);

    a[0] = p; a[1] = z; a[2] = bad;
    CHNE(emit(LT_IR_STORE, LT_IT_B64, a, 3u, 0), LT_V_NONE);
    a[0] = keep; a[1] = other;
    CHNE(emit(LT_IR_MOV, LT_IT_B64, a, 2u, 0), LT_V_NONE);

    CHEQI(lt_bemit(&B, LT_IR_POPEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);

    a[0] = p; a[1] = o8; a[2] = keep;
    CHNE(emit(LT_IR_STORE, LT_IT_B64, a, 3u, 0), LT_V_NONE);
    a[0] = p; a[1] = o16; a[2] = other;
    CHNE(emit(LT_IR_STORE, LT_IT_B64, a, 3u, 0), LT_V_NONE);
    CHEQI(lt_bemit(&B, LT_IR_EXIT, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);

    CHEQI(lt_bfix(&B), LT_OK);
    CHECK(th_emit(&B));
    memset(&LN, 0, sizeof LN);
    for (uint32_t k = 0; k < 4u; k++) OUT[k] = 0u;
    LN.arg[0] = (uint64_t)(uintptr_t)OUT;
    LN.lsz[0] = 1u;
    LN.gsz[0] = 1u;
    CHECK(th_go(&LN));
    CHEQX(OUT[0], 0xCAFEu);
    CHEQX(OUT[1], 0x1234u);
    CHEQX(OUT[2], 0xBEEFu);
    PASS();
}
TH_REG("cor", 6, "a cleared mask swallows the store and the value write",
       cor06)

static int32_t evens(int32_t *p, int32_t *off)
{
    int32_t a[3], i, lo;

    *p = lt_bval(&B);
    a[0] = *p; a[1] = kon(LT_IT_U32, 0u);
    if (emit(LT_IR_ARG, LT_IT_U64, a, 2u, 0) == LT_V_NONE) return LT_V_NONE;

    i = lt_bval(&B);
    a[0] = i;
    if (emit(LT_IR_SREG, LT_IT_U64, a, 1u, (int64_t)LT_SR_LID_X) == LT_V_NONE)
        return LT_V_NONE;

    *off = lt_bval(&B);
    a[0] = *off; a[1] = i; a[2] = kon(LT_IT_U64, 8u);
    if (emit(LT_IR_IMUL, LT_IT_U64, a, 3u, 0) == LT_V_NONE) return LT_V_NONE;

    lo = lt_bval(&B);
    a[0] = lo; a[1] = i; a[2] = kon(LT_IT_U64, 1u);
    if (emit(LT_IR_BAND, LT_IT_U64, a, 3u, 0) == LT_V_NONE) return LT_V_NONE;

    a[0] = lt_bval(&B); a[1] = lo; a[2] = kon(LT_IT_U64, 0u);
    return emit(LT_IR_CMP, LT_IT_U64, a, 3u, (int64_t)LT_CM_EQ);
}

static void four(void)
{
    memset(&LN, 0, sizeof LN);
    for (uint32_t k = 0; k < 4u; k++) OUT[k] = 0xFFull;
    LN.arg[0] = (uint64_t)(uintptr_t)OUT;
    LN.lsz[0] = 4u;
    LN.gsz[0] = 1u;
}

static void cor07(void)
{
    int32_t a[3], p = LT_V_NONE, off = LT_V_NONE, pr;

    TH_NEEDHOST();
    lt_bini(&B);

    pr = evens(&p, &off);
    CHNE(pr, LT_V_NONE);

    CHEQI(lt_bemit(&B, LT_IR_PUSHEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);
    a[0] = pr;
    CHEQI(lt_bemit(&B, LT_IR_ANDEXEC, LT_IT_PRED, a, 1u, 0, 0u), LT_OK);
    a[0] = p; a[1] = off; a[2] = kon(LT_IT_B64, 0xAAAAull);
    CHNE(emit(LT_IR_STORE, LT_IT_B64, a, 3u, 0), LT_V_NONE);

    CHEQI(lt_bemit(&B, LT_IR_ELSEEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);
    a[0] = p; a[1] = off; a[2] = kon(LT_IT_B64, 0xBBBBull);
    CHNE(emit(LT_IR_STORE, LT_IT_B64, a, 3u, 0), LT_V_NONE);

    CHEQI(lt_bemit(&B, LT_IR_POPEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);
    CHEQI(lt_bemit(&B, LT_IR_EXIT, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);

    CHEQI(lt_bfix(&B), LT_OK);
    CHECK(th_emit(&B));
    four();
    CHECK(th_go(&LN));
    CHEQX(OUT[0], 0xAAAAu);
    CHEQX(OUT[1], 0xBBBBu);
    CHEQX(OUT[2], 0xAAAAu);
    CHEQX(OUT[3], 0xBBBBu);
    PASS();
}
TH_REG("cor", 7, "the else arm runs in the lanes the if arm did not", cor07)

static void cor08(void)
{
    int32_t a[3], p = LT_V_NONE, off = LT_V_NONE, pr, m;

    TH_NEEDHOST();
    lt_bini(&B);
    B.wave = 4u;

    pr = evens(&p, &off);
    CHNE(pr, LT_V_NONE);

    CHEQI(lt_bemit(&B, LT_IR_PUSHEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);
    a[0] = pr;
    CHEQI(lt_bemit(&B, LT_IR_ANDEXEC, LT_IT_PRED, a, 1u, 0, 0u), LT_OK);

    m = lt_bval(&B);
    a[0] = m;
    CHNE(emit(LT_IR_READEXEC, LT_IT_B32, a, 1u, 0), LT_V_NONE);
    a[0] = p; a[1] = off; a[2] = m;
    CHNE(emit(LT_IR_STORE, LT_IT_B64, a, 3u, 0), LT_V_NONE);

    CHEQI(lt_bemit(&B, LT_IR_POPEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);
    CHEQI(lt_bemit(&B, LT_IR_EXIT, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);

    CHEQI(lt_bfix(&B), LT_OK);
    CHECK(th_emit(&B));
    four();
    CHECK(th_go(&LN));
    CHEQX(OUT[0], 5u);
    CHEQX(OUT[1], 0xFFu);
    CHEQX(OUT[2], 5u);
    CHEQX(OUT[3], 0xFFu);
    PASS();
}
TH_REG("cor", 8, "readexec is the mask of the lanes still running", cor08)

static int32_t shor(int32_t acc, int32_t v, uint64_t sh)
{
    int32_t a[3];

    a[0] = lt_bval(&B); a[1] = v; a[2] = kon(LT_IT_U64, sh);
    if (emit(LT_IR_BSHL, LT_IT_U64, a, 3u, 0) == LT_V_NONE) return LT_V_NONE;
    a[1] = acc; a[2] = a[0]; a[0] = lt_bval(&B);
    return emit(LT_IR_BOR, LT_IT_U64, a, 3u, 0);
}

static void cor09(void)
{
    int32_t a[3], p = LT_V_NONE, off = LT_V_NONE, pr, od, r;

    TH_NEEDHOST();
    lt_bini(&B);
    B.wave = 4u;

    pr = evens(&p, &off);
    CHNE(pr, LT_V_NONE);
    od = lt_bval(&B);
    a[0] = od; a[1] = pr;
    CHNE(emit(LT_IR_BNOT, LT_IT_PRED, a, 2u, 0), LT_V_NONE);

    CHEQI(lt_bemit(&B, LT_IR_PUSHEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);
    a[0] = pr;
    CHEQI(lt_bemit(&B, LT_IR_ANDEXEC, LT_IT_PRED, a, 1u, 0, 0u), LT_OK);

    r = lt_bval(&B);
    a[0] = r; a[1] = od;
    CHNE(emit(LT_IR_BALLOT, LT_IT_U32, a, 2u, 0), LT_V_NONE);
    a[0] = lt_bval(&B); a[1] = od;
    CHNE(emit(LT_IR_VANY, LT_IT_PRED, a, 2u, 0), LT_V_NONE);
    r = shor(r, a[0], 8u);
    a[0] = lt_bval(&B); a[1] = pr;
    CHNE(emit(LT_IR_VALL, LT_IT_PRED, a, 2u, 0), LT_V_NONE);
    r = shor(r, a[0], 16u);
    CHNE(r, LT_V_NONE);

    a[0] = p; a[1] = off; a[2] = r;
    CHNE(emit(LT_IR_STORE, LT_IT_B64, a, 3u, 0), LT_V_NONE);
    CHEQI(lt_bemit(&B, LT_IR_POPEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);
    CHEQI(lt_bemit(&B, LT_IR_EXIT, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);

    CHEQI(lt_bfix(&B), LT_OK);
    CHECK(th_emit(&B));
    four();
    CHECK(th_go(&LN));
    CHEQX(OUT[0], 0x10000u);
    CHEQX(OUT[1], 0xFFu);
    CHEQX(OUT[2], 0x10000u);
    PASS();
}
TH_REG("cor", 9, "a lane that is off casts no vote and sets no ballot bit",
       cor09)

static void cor10(void)
{
    int32_t a[1];

    TH_NEEDHOST();
    lt_bini(&B);
    lt_wclr();
    CHEQI(lt_bemit(&B, LT_IR_ELSEEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);
    CHEQI(lt_bemit(&B, LT_IR_EXIT, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);
    CHEQI(lt_bfix(&B), LT_OK);
    CHEQI(th_emit(&B), 0);
    CHSTR(lt_wname(lt_wat(0)->code), "badexec");

    lt_bini(&B);
    lt_wclr();
    CHEQI(lt_bemit(&B, LT_IR_PUSHEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);
    CHEQI(lt_bemit(&B, LT_IR_ELSEEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);
    CHEQI(lt_bemit(&B, LT_IR_POPEXEC, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);
    CHEQI(lt_bemit(&B, LT_IR_EXIT, LT_IT_NONE, a, 0u, 0, 0u), LT_OK);
    CHEQI(lt_bfix(&B), LT_OK);
    CHEQI(th_emit(&B), 1);
    PASS();
}
TH_REG("cor", 10, "an else with nothing pushed does not translate", cor10)

/* ---- Converting from a type the defining instruction does not name ---- */

typedef struct {
    uint64_t v;
    uint8_t  st;
    double   want;
} cvc_t;

static const cvc_t CVC[] = {
    { 0xFFull,               LT_IT_I8,  -1.0 },
    { 0x80ull,               LT_IT_I8,  -128.0 },
    { 0x7Full,               LT_IT_I8,  127.0 },
    { 0xFFull,               LT_IT_U8,  255.0 },
    { 0x00ull,               LT_IT_U8,  0.0 },
    { 0xFFFFull,             LT_IT_I16, -1.0 },
    { 0x8000ull,             LT_IT_I16, -32768.0 },
    { 0x7FFFull,             LT_IT_I16, 32767.0 },
    { 0xFFFFull,             LT_IT_U16, 65535.0 },
    { 0xFFFFFFFFull,         LT_IT_I32, -1.0 },
    { 0x80000000ull,         LT_IT_I32, -2147483648.0 },
    { 0x7FFFFFFFull,         LT_IT_I32, 2147483647.0 },
    { 0x00000000ull,         LT_IT_I32, 0.0 },
    { 0xFFFFFFFFull,         LT_IT_U32, 4294967295.0 },
    { 0xFFFFFFFFFFFFFFFFull, LT_IT_I64, -1.0 },
    { 0x8000000000000000ull, LT_IT_I64, -9223372036854775807.0 - 1.0 },
    { 0x7FFFFFFFFFFFFFFFull, LT_IT_I64, 9223372036854775807.0 },
    { 0xFFFFFFFFFFFFFFFFull, LT_IT_U64, 18446744073709551615.0 }
};

#define CVCN ((uint32_t)(sizeof CVC / sizeof CVC[0]))

static int cvblk(const cvc_t *k, uint32_t dt)
{
    int32_t a[3], p, x, r;

    lt_bini(&B);

    p = lt_bval(&B);
    a[0] = p;
    a[1] = kon(LT_IT_U32, 0u);
    if (lt_bemit(&B, LT_IR_ARG, LT_IT_U64, a, 2u, 0, 0u) != LT_OK) return 0;

    x = lt_bval(&B);
    a[0] = x;
    a[1] = kon(LT_IT_B64, k->v);
    a[2] = kon(LT_IT_B64, ~0ull);
    if (lt_bemit(&B, LT_IR_BAND, LT_IT_B64, a, 3u, 0, 0u) != LT_OK) return 0;

    r = lt_bval(&B);
    a[0] = r;
    a[1] = x;
    if (lt_bemit(&B, LT_IR_CVT, dt, a, 2u, LT_CPACK(LT_RM_RNE, k->st), 0u)
        != LT_OK) return 0;

    a[0] = p;
    a[1] = kon(LT_IT_U64, 0u);
    a[2] = r;
    if (lt_bemit(&B, LT_IR_STORE, dt, a, 3u, 0, 0u) != LT_OK) return 0;
    return lt_bemit(&B, LT_IR_EXIT, LT_IT_NONE, a, 0u, 0, 0u) == LT_OK;
}

static int cvrun(const cvc_t *k, uint32_t dt)
{
    if (!cvblk(k, dt))         return 0;
    if (lt_bfix(&B) != LT_OK)  return 0;
    if (!th_emit(&B))          return 0;

    memset(&LN, 0, sizeof LN);
    OUT[0] = 0u;
    LN.arg[0] = (uint64_t)(uintptr_t)OUT;
    LN.lsz[0] = 1u;
    LN.gsz[0] = 1u;
    return th_go(&LN);
}

static void cor11(void)
{
    uint32_t ran = 0;

    TH_NEEDHOST();

    for (uint32_t i = 0; i < CVCN; i++) {
        float  f;
        double d;

        CHECK(cvrun(&CVC[i], LT_IT_F32));
        memcpy(&f, &OUT[0], sizeof f);
        CHECK(cvrun(&CVC[i], LT_IT_F64));
        memcpy(&d, &OUT[0], sizeof d);

        if (f != (float)CVC[i].want || d != CVC[i].want) {
            printf("  %s of %016llX: %.9g and %.17g, want %.17g\n",
                   lt_itnm(CVC[i].st), (unsigned long long)CVC[i].v,
                   (double)f, d, CVC[i].want);
            nfail++;
            return;
        }
        ran++;
    }
    printf("  %u sources, to f32 and to f64\n", ran);
    PASS();
}
TH_REG("cor", 11, "a negative integer converts negative whatever defined it",
       cor11)
