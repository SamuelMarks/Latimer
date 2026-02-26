/* Generated from spec/ir/lperm.spec by gen/ltgen.ml. Do not edit. */
/* Written by something that does not take feedback. */

#include "lt_ir.h"

const lt_lprm_t lt_ir_lprm[] = {
    { "quad",      4u, 2u,  0,   0,  0, 0u, LT_LB_GRP },
    { "sel8",      8u, 3u,  0,   0,  0, 0u, LT_LB_GRP },
    { "rowshl",   16u, 0u,  1,   0,  1, 0u, LT_LB_GRP },
    { "rowshr",   16u, 0u,  1,   0, -1, 0u, LT_LB_GRP },
    { "rowror",   16u, 0u,  1,   0, -1, 0u, LT_LB_WRAP },
    { "rowmir",   16u, 0u, -1,  15,  0, 0u, LT_LB_GRP },
    { "hlfmir",    8u, 0u, -1,   7,  0, 0u, LT_LB_GRP },
    { "rowshar",  16u, 0u,  0,   0,  1, 0u, LT_LB_GRP },
    { "rowxmsk",  16u, 0u,  1,   0,  0, 1u, LT_LB_GRP },
    { "wvshl",    64u, 0u,  1,   1,  0, 0u, LT_LB_GRP },
    { "wvrol",    64u, 0u,  1,   1,  0, 0u, LT_LB_WRAP },
    { "wvshr",    64u, 0u,  1,  -1,  0, 0u, LT_LB_GRP },
    { "wvror",    64u, 0u,  1,  -1,  0, 0u, LT_LB_WRAP },
    { "bcast15",  16u, 0u,  0,  -1,  0, 0u, LT_LB_WAVE },
    { "bcast31",  32u, 0u,  0,  -1,  0, 0u, LT_LB_WAVE },
};

const uint32_t lt_ir_lprmn =
    (uint32_t)(sizeof lt_ir_lprm / sizeof lt_ir_lprm[0]);

const char *const lt_lprm_src = "rdna4-isa";
