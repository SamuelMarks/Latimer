/* Generated from spec/ptx/mem.spec by gen/ltgen.ml. Do not edit. */
/* If this is wrong then the spec is wrong. Fix that one. */

#include "lt_ir.h"

const lt_mmap_t lt_ptx_mord[] = {
    { "weak", (uint8_t)LT_MO_WEAK },
    { "relaxed", (uint8_t)LT_MO_RELAXED },
    { "acquire", (uint8_t)LT_MO_ACQUIRE },
    { "release", (uint8_t)LT_MO_RELEASE },
    { "acq_rel", (uint8_t)LT_MO_ACQREL },
    { "sc", (uint8_t)LT_MO_SC },
};

const uint32_t lt_ptx_mordn =
    (uint32_t)(sizeof lt_ptx_mord / sizeof lt_ptx_mord[0]);

const lt_mmap_t lt_ptx_mscp[] = {
    { "cta", (uint8_t)LT_MS_GROUP },
    { "cluster", (uint8_t)LT_MS_CLUSTER },
    { "gl", (uint8_t)LT_MS_AGENT },
    { "gpu", (uint8_t)LT_MS_AGENT },
    { "sys", (uint8_t)LT_MS_SYSTEM },
};

const uint32_t lt_ptx_mscpn =
    (uint32_t)(sizeof lt_ptx_mscp / sizeof lt_ptx_mscp[0]);

const uint8_t lt_ptx_mfd = (uint8_t)LT_MO_SC;
const uint8_t lt_ptx_mfs = (uint8_t)LT_MS_SYSTEM;

const char *const lt_ptx_msrc = "ptx-isa";
