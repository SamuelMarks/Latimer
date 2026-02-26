/* Generated from spec/x86/evex.spec by gen/ltgen.ml. Do not edit. */
/* If this is wrong then the spec is wrong. Fix that one. */

#ifndef LT_X86_EVEX_H
#define LT_X86_EVEX_H

#include <stdint.h>

typedef enum {
    LT_XT_FULL,
    LT_XT_HALF,
    LT_XT_FULL16,
    LT_XT_HALF16,
    LT_XT_FULLMEM,
    LT_XT_T1S8,
    LT_XT_T1S16,
    LT_XT_T1S,
    LT_XT_T1F32,
    LT_XT_T1F64,
    LT_XT_T2,
    LT_XT_T4,
    LT_XT_T8,
    LT_XT_HALFMEM,
    LT_XT_QUARTMEM,
    LT_XT_EIGHTHMEM,
    LT_XT_MEM128,
    LT_XT_MOVDDUP,
    LT_XT_COUNT
} lt_xtup_t;

typedef struct {
    const char *name;
    lt_xtup_t   tup;
    uint8_t     w;
    uint8_t     b;
    uint8_t     n[3];
} lt_xtupr_t;

extern const lt_xtupr_t   lt_x86_tup[];
extern const uint32_t     lt_x86_tupn;
extern const char *const  lt_x86_tsrc;

#endif
