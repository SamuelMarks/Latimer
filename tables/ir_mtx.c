/* Generated from spec/ir/matrix.spec by gen/ltgen.ml. Do not edit. */
/* Written by something that does not take feedback. */

#include "lt_ir.h"

const lt_mtx_t lt_ir_mtx[] = {
    { "m16n16k4f32",     64u, 16u, 16u,  4u, LT_IT_F32, LT_IT_F32, LT_IT_F32,  1u,  1u,  4u,
      { 16u,  1u,  1u,  0u }, { 16u,  1u,  1u,  0u }, { 16u,  4u,  4u, 16u } },
    { "m32n32k2f32",     64u, 32u, 32u,  2u, LT_IT_F32, LT_IT_F32, LT_IT_F32,  1u,  1u, 16u,
      { 32u,  1u,  1u,  0u }, { 32u,  1u,  1u,  0u }, { 32u,  4u,  4u,  8u } },
    { "m16n16k16f16",    64u, 16u, 16u, 16u, LT_IT_F16, LT_IT_F16, LT_IT_F32,  4u,  4u,  4u,
      { 16u,  4u,  4u,  0u }, { 16u,  4u,  4u,  0u }, { 16u,  4u,  4u, 16u } },
    { "m32n32k8f16",     64u, 32u, 32u,  8u, LT_IT_F16, LT_IT_F16, LT_IT_F32,  4u,  4u, 16u,
      { 32u,  4u,  4u,  0u }, { 32u,  4u,  4u,  0u }, { 32u,  4u,  4u,  8u } },
    { "m16n16k16bf16",   64u, 16u, 16u, 16u, LT_IT_BF16, LT_IT_BF16, LT_IT_F32,  4u,  4u,  4u,
      { 16u,  4u,  4u,  0u }, { 16u,  4u,  4u,  0u }, { 16u,  4u,  4u, 16u } },
    { "m32n32k8bf16",    64u, 32u, 32u,  8u, LT_IT_BF16, LT_IT_BF16, LT_IT_F32,  4u,  4u, 16u,
      { 32u,  4u,  4u,  0u }, { 32u,  4u,  4u,  0u }, { 32u,  4u,  4u,  8u } },
    { "m16n16k32i8",     64u, 16u, 16u, 32u, LT_IT_I8, LT_IT_I8, LT_IT_I32,  8u,  8u,  4u,
      { 16u,  8u,  8u,  0u }, { 16u,  8u,  8u,  0u }, { 16u,  4u,  4u, 16u } },
    { "m32n32k16i8",     64u, 32u, 32u, 16u, LT_IT_I8, LT_IT_I8, LT_IT_I32,  8u,  8u, 16u,
      { 32u,  8u,  8u,  0u }, { 32u,  8u,  8u,  0u }, { 32u,  4u,  4u,  8u } },
    { "m16n16k16i8",     64u, 16u, 16u, 16u, LT_IT_I8, LT_IT_I8, LT_IT_I32,  4u,  4u,  4u,
      { 16u,  4u,  4u,  0u }, { 16u,  4u,  4u,  0u }, { 16u,  4u,  4u, 16u } },
    { "m32n32k8i8",      64u, 32u, 32u,  8u, LT_IT_I8, LT_IT_I8, LT_IT_I32,  4u,  4u, 16u,
      { 32u,  4u,  4u,  0u }, { 32u,  4u,  4u,  0u }, { 32u,  4u,  4u,  8u } },
    { "m16n16k16f16r32", 32u, 16u, 16u, 16u, LT_IT_F16, LT_IT_F16, LT_IT_F32, 16u, 16u,  8u,
      { 16u, 16u,  0u,  0u }, { 16u, 16u,  0u,  0u }, { 16u,  1u,  1u,  2u } },
    { "m16n16k16f16r64", 64u, 16u, 16u, 16u, LT_IT_F16, LT_IT_F16, LT_IT_F32, 16u, 16u,  4u,
      { 16u, 16u,  0u,  0u }, { 16u, 16u,  0u,  0u }, { 16u,  1u,  1u,  4u } },
    { "m16n16k16bf16r32", 32u, 16u, 16u, 16u, LT_IT_BF16, LT_IT_BF16, LT_IT_F32, 16u, 16u,  8u,
      { 16u, 16u,  0u,  0u }, { 16u, 16u,  0u,  0u }, { 16u,  1u,  1u,  2u } },
    { "m16n16k16bf16r64", 64u, 16u, 16u, 16u, LT_IT_BF16, LT_IT_BF16, LT_IT_F32, 16u, 16u,  4u,
      { 16u, 16u,  0u,  0u }, { 16u, 16u,  0u,  0u }, { 16u,  1u,  1u,  4u } },
    { "m16n16k16i8r32",  32u, 16u, 16u, 16u, LT_IT_I8, LT_IT_I8, LT_IT_I32, 16u, 16u,  8u,
      { 16u, 16u,  0u,  0u }, { 16u, 16u,  0u,  0u }, { 16u,  1u,  1u,  2u } },
    { "m16n16k16i8r64",  64u, 16u, 16u, 16u, LT_IT_I8, LT_IT_I8, LT_IT_I32, 16u, 16u,  4u,
      { 16u, 16u,  0u,  0u }, { 16u, 16u,  0u,  0u }, { 16u,  1u,  1u,  4u } },
};

const uint32_t lt_ir_mtxn =
    (uint32_t)(sizeof lt_ir_mtx / sizeof lt_ir_mtx[0]);

const char *const lt_mtx_src = "cdna3-isa+rdna3-isa+amd-matcalc";
