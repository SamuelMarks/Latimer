/* Generated from spec/sass/mem.spec by gen/ltgen.ml. Do not edit. */
/* If this is wrong then the spec is wrong. Fix that one. */

#include "lt_ir.h"
#include "sass_tgt.h"

const lt_mmap_t lt_sass_mord[] = {
    { "sc", (uint8_t)LT_MO_SC },
};

const uint32_t lt_sass_mordn =
    (uint32_t)(sizeof lt_sass_mord / sizeof lt_sass_mord[0]);

const lt_mmap_t lt_sass_mscp[] = {
    { "cta", (uint8_t)LT_MS_GROUP },
    { "gpu", (uint8_t)LT_MS_AGENT },
    { "sys", (uint8_t)LT_MS_SYSTEM },
};

const uint32_t lt_sass_mscpn =
    (uint32_t)(sizeof lt_sass_mscp / sizeof lt_sass_mscp[0]);

const uint8_t lt_sass_mfd = (uint8_t)LT_MO_SC;
const uint8_t lt_sass_mfs = (uint8_t)LT_MS_SYSTEM;

const lt_macc_t lt_sass_acc[] = {
    { LT_MA_GLOBAL,  0u,        LT_MA_ANY, LT_S_SM70,   LT_S_SM75,   LT_MO_WEAK,    LT_MS_LANE },
    { LT_MA_GLOBAL,  1u,        LT_MA_ANY, LT_S_SM70,   LT_S_SM75,   LT_MO_WEAK,    LT_MS_LANE },
    { LT_MA_GLOBAL,  2u,        0u,        LT_S_SM70,   LT_S_SM75,   LT_MO_RELAXED, LT_MS_GROUP },
    { LT_MA_GLOBAL,  2u,        2u,        LT_S_SM70,   LT_S_SM75,   LT_MO_RELAXED, LT_MS_AGENT },
    { LT_MA_GLOBAL,  2u,        3u,        LT_S_SM70,   LT_S_SM75,   LT_MO_RELAXED, LT_MS_SYSTEM },
    { LT_MA_GLOBAL,  0u,        LT_MA_ANY, LT_S_SM80,   LT_S_SM89,   LT_MO_WEAK,    LT_MS_LANE },
    { LT_MA_GLOBAL,  4u,        LT_MA_ANY, LT_S_SM80,   LT_S_SM89,   LT_MO_WEAK,    LT_MS_LANE },
    { LT_MA_GLOBAL,  5u,        LT_MA_ANY, LT_S_SM80,   LT_S_SM89,   LT_MO_RELAXED, LT_MS_GROUP },
    { LT_MA_GLOBAL,  7u,        LT_MA_ANY, LT_S_SM80,   LT_S_SM89,   LT_MO_RELAXED, LT_MS_AGENT },
    { LT_MA_GLOBAL,  10u,       LT_MA_ANY, LT_S_SM80,   LT_S_SM89,   LT_MO_RELAXED, LT_MS_SYSTEM },
    { LT_MA_SHARED,  LT_MA_ANY, LT_MA_ANY, LT_S_SM70,   LT_S_SM89,   LT_MO_RELAXED, LT_MS_GROUP },
    { LT_MA_LOCAL,   LT_MA_ANY, LT_MA_ANY, LT_S_SM70,   LT_S_SM89,   LT_MO_RELAXED, LT_MS_GROUP },
};

const uint32_t lt_sass_accn =
    (uint32_t)(sizeof lt_sass_acc / sizeof lt_sass_acc[0]);

const char *const lt_sass_msrc = "nak";
