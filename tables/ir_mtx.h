/* Generated from spec/ir/matrix.spec by gen/ltgen.ml. Do not edit. */
/* If this is wrong then the spec is wrong. Fix that one. */

#ifndef LT_IR_MTX_H
#define LT_IR_MTX_H

#define LT_MAX_MRUN 8u

typedef enum {
    LT_MX_M16N16K4F32,
    LT_MX_M32N32K2F32,
    LT_MX_M16N16K16F16,
    LT_MX_M32N32K8F16,
    LT_MX_M16N16K16BF16,
    LT_MX_M32N32K8BF16,
    LT_MX_M16N16K32I8,
    LT_MX_M32N32K16I8,
    LT_MX_M16N16K16I8,
    LT_MX_M32N32K8I8,
    LT_MX_M16N16K16F16R32,
    LT_MX_M16N16K16F16R64,
    LT_MX_M16N16K16BF16R32,
    LT_MX_M16N16K16BF16R64,
    LT_MX_M16N16K16I8R32,
    LT_MX_M16N16K16I8R64,
    LT_MX_COUNT
} lt_mshp_t;

#endif
