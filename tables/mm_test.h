/* Generated from the litmus tests in spec/mm by gen/ltgen.ml. Do not edit. */
/* If this is wrong then the spec is wrong. Fix that one. */

#ifndef LT_LM_TEST_H
#define LT_LM_TEST_H

typedef enum {
    LT_MK_LD,
    LT_MK_ST,
    LT_MK_FENCE,
    LT_MK_RMWADD,
    LT_MK_RMWXCH,
    LT_MK_COUNT
} lt_mkind_t;

#define LT_MP_SAMEWAVE   1u
#define LT_MP_SAMEGROUP  2u
#define LT_MP_CROSSGROUP 4u

#define LT_LM_NTEST 15

#endif
