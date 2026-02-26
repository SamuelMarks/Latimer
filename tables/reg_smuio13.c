/* Generated from spec/reg by gen/ltgen.ml. Do not edit. */
/* One row per register, in address order, so a refusal can say its name. */

#include "reg_smuio13.h"

const lt_rgent_t lt_rg_smuio[] = {
    { 0x1000002Du, 0x00000000u, 0u, "GOLDEN_TSC_COUNT_UPPER" },
    { 0x1000002Eu, 0x00000000u, 0u, "GOLDEN_TSC_COUNT_LOWER" },
};

const uint32_t lt_rg_smuion =
    (uint32_t)(sizeof lt_rg_smuio / sizeof lt_rg_smuio[0]);

const char *const lt_rg_smuiosrc = "linux-smuio_13_0_6_offset.h+smuio_13_0_6_sh_mask.h@7d0a66e4bb9081d75c82ec4957c50034cb0ea449";
