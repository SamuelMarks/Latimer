/* Generated from spec/ir/lperm.spec by gen/ltgen.ml. Do not edit. */
/* If this is wrong then the spec is wrong. Fix that one. */

#ifndef LT_IR_LPRM_H
#define LT_IR_LPRM_H

typedef enum {
    LT_LP_QUAD,
    LT_LP_SEL8,
    LT_LP_ROWSHL,
    LT_LP_ROWSHR,
    LT_LP_ROWROR,
    LT_LP_ROWMIR,
    LT_LP_HLFMIR,
    LT_LP_ROWSHAR,
    LT_LP_ROWXMSK,
    LT_LP_WVSHL,
    LT_LP_WVROL,
    LT_LP_WVSHR,
    LT_LP_WVROR,
    LT_LP_BCAST15,
    LT_LP_BCAST31,
    LT_LP_COUNT
} lt_lpid_t;

#endif
