/* Generated from spec/blas/subst.spec by gen/ltgen.ml. Do not edit. */
/* What was answered, not what was translated. */

#ifndef LT_BLAS_SUB_H
#define LT_BLAS_SUB_H

#include <stdint.h>

typedef struct {
    const char *call;
    const char *kern;
    uint8_t     live;
} lt_bsub_t;

extern const lt_bsub_t    lt_blas_sub[];
extern const uint32_t     lt_blas_subn;
extern const char *const  lt_blas_src;

#endif
