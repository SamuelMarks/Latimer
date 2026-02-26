/* Generated from spec/nv/mem.spec by gen/ltgen.ml. Do not edit. */
/* If this is wrong then the spec is wrong. Fix that one. */

#include "lt_nv.h"

const lt_nvac_t lt_nv_acc[] = {
    { (uint8_t)LT_MO_WEAK, LT_NV_ANYSCP, 0x0u },
    { (uint8_t)LT_MO_RELAXED, (uint8_t)LT_MS_LANE, 0x5u },
    { (uint8_t)LT_MO_RELAXED, (uint8_t)LT_MS_WAVE, 0x5u },
    { (uint8_t)LT_MO_RELAXED, (uint8_t)LT_MS_GROUP, 0x5u },
    { (uint8_t)LT_MO_RELAXED, (uint8_t)LT_MS_CLUSTER, 0x7u },
    { (uint8_t)LT_MO_RELAXED, (uint8_t)LT_MS_AGENT, 0x7u },
    { (uint8_t)LT_MO_RELAXED, (uint8_t)LT_MS_SYSTEM, 0xau },
};

const uint32_t lt_nv_accn =
    (uint32_t)(sizeof lt_nv_acc / sizeof lt_nv_acc[0]);

const uint8_t lt_nv_adfo = (uint8_t)LT_MO_RELAXED;
const uint8_t lt_nv_adfs = (uint8_t)LT_MS_AGENT;
const char *const lt_nv_acsrc = "nak-mesa-90320e129e94e2dd68868db068c7625f4054e547";
