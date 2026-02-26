/* Generated from spec/reg by gen/ltgen.ml. Do not edit. */
/* One row per register, in address order, so a refusal can say its name. */

#include "reg_hdp6.h"

const lt_rgent_t lt_rg_hdp[] = {
    { 0x000000CCu, 0x00000000u, 1u, "HDP_HOST_PATH_CNTL" },
    { 0x000000D3u, 0x00000000u, 1u, "HDP_MISC_CNTL" },
    { 0x000000D4u, 0x00000000u, 1u, "HDP_MEM_POWER_CTRL" },
    { 0x000000D8u, 0x00000000u, 1u, "HDP_CLK_CNTL" },
};

const uint32_t lt_rg_hdpn =
    (uint32_t)(sizeof lt_rg_hdp / sizeof lt_rg_hdp[0]);

const char *const lt_rg_hdpsrc = "linux-hdp_6_0_0_offset.h+hdp_6_0_0_sh_mask.h@7d0a66e4bb9081d75c82ec4957c50034cb0ea449";
