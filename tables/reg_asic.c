/* Generated from spec/reg by gen/ltgen.ml. Do not edit. */
/* Which blocks make an ASIC, at which versions, and where they sit. */

#include "reg_ids.h"

const char *const lt_rg_bname[] = {
    "gc",
    "gmc",
    "ih",
    "nbio",
    "mp0",
    "mp1",
    "smuio",
    "hdp",
    "athub",
    "sdma0",
};

const lt_rgasic_t lt_rg_asic[] = {
    { "gfx1100", "linux-navi10_ip_offset.h+amdgpu_discovery.c@7d0a66e4bb9081d75c82ec4957c50034cb0ea449", 10u, {
        { LT_RB_GC, 11u, 11u, 0u, 0u, "gfx_v11_0.c", { 0x00001260u, 0x0000A000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
        { LT_RB_GMC, 34u, 3u, 0u, 0u, "mmhub_v3_0.c", { 0x0001A000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
        { LT_RB_IH, 40u, 6u, 0u, 0u, "ih_v6_0.c", { 0x000010A0u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
        { LT_RB_NBIO, 108u, 4u, 3u, 0u, "nbio_v4_3.c", { 0x00000000u, 0x00000014u, 0x00000D20u, 0x00010400u, 0x00000000u, 0x00000000u } },
        { LT_RB_MP0, 255u, 13u, 0u, 0u, "psp_v13_0.c", { 0x00016000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
        { LT_RB_MP1, 1u, 13u, 0u, 0u, "smu_v13_0.c", { 0x00016000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
        { LT_RB_SMUIO, 4u, 13u, 0u, 6u, "smuio_v13_0_6.c", { 0x00016800u, 0x00016A00u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
        { LT_RB_HDP, 41u, 6u, 0u, 0u, "hdp_v6_0.c", { 0x00000F20u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
        { LT_RB_ATHUB, 35u, 3u, 0u, 0u, "athub_v3_0.c", { 0x00000C00u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
        { LT_RB_SDMA0, 42u, 6u, 0u, 0u, "sdma_v6_0.c", { 0x00001260u, 0x0000A000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
    } },
    { "gfx942", "linux-navi10_ip_offset.h+amdgpu_discovery.c@7d0a66e4bb9081d75c82ec4957c50034cb0ea449", 10u, {
        { LT_RB_GC, 11u, 9u, 4u, 3u, "gfx_v9_4_3.c", { 0x00001260u, 0x0000A000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
        { LT_RB_GMC, 34u, 1u, 8u, 0u, "mmhub_v1_8.c", { 0x0001A000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
        { LT_RB_IH, 40u, 4u, 4u, 2u, "vega20_ih.c", { 0x000010A0u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
        { LT_RB_NBIO, 108u, 7u, 9u, 0u, "nbio_v7_9.c", { 0x00000000u, 0x00000014u, 0x00000D20u, 0x00010400u, 0x00000000u, 0x00000000u } },
        { LT_RB_MP0, 255u, 13u, 0u, 6u, "psp_v13_0.c", { 0x00016000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
        { LT_RB_MP1, 1u, 13u, 0u, 6u, "smu_v13_0_6_ppt.c", { 0x00016000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
        { LT_RB_SMUIO, 4u, 13u, 0u, 3u, "smuio_v13_0_3.c", { 0x00016800u, 0x00016A00u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
        { LT_RB_HDP, 41u, 4u, 4u, 2u, "hdp_v4_0.c", { 0x00000F20u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
        { LT_RB_ATHUB, 35u, 1u, 8u, 0u, "athub_v1_0.c", { 0x00000C00u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
        { LT_RB_SDMA0, 42u, 4u, 4u, 2u, "sdma_v4_4_2.c", { 0x00001260u, 0x0000A000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u } },
    } },
};

const uint32_t lt_rg_asicn =
    (uint32_t)(sizeof lt_rg_asic / sizeof lt_rg_asic[0]);
