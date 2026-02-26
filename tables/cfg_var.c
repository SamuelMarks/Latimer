/* Generated from spec/cfg/flags.spec by gen/ltgen.ml. Do not edit. */
/* A level is a promise, and the promise is written here. */

#include "lt_cfg.h"

const lt_cflg_t lt_cfg_opt[] = {
    {   1u, "nought",  1u, 0x00000001u, 0x00000000u, 0u,
      "",
      "",
      "",
      "nothing reads it, and it is here so the check has a flag to run before the first optimisation does" },
    {   2u, "regpack", 2u, 0x00000002u, 0x00000000u, 0u,
      "",
      "",
      "ltx ltrt ltblas",
      "the scratch registers sit above the values rather than below them, and only as many of them as the lowerings reached" },
    {   3u, "spvflow", 2u, 0x00000004u, 0x00000000u, 0u,
      "",
      "",
      "ltx ltrt ltblas spvd",
      "the SPIR-V host emits structured control flow where the segment graph proves it safe, and the state machine where it does not" },
    {   4u, "valmaj",  2u, 0x00000008u, 0x00000000u, 0u,
      "",
      "",
      "ltx ltrt ltblas",
      "the frame holds a value's copies across the lanes of a wave next to each other rather than one lane's values next to each other" },
    {   5u, "wide",    2u, 0x00000010u, 0x00000008u, 1u,
      "",
      "",
      "ltx ltrt ltblas",
      "a wave's lanes run together in AVX-512 registers rather than one after another, with EXEC in a k mask, and any operation not yet vectorised falls back to the lane-at-a-time path" },
};

const uint32_t lt_cfg_optn =
    (uint32_t)(sizeof lt_cfg_opt / sizeof lt_cfg_opt[0]);

const uint32_t lt_cfg_all = 0x0000001Fu;

const uint32_t lt_cfg_lvl[LT_CFG_NLVL] = {
    0x00000000u,
    0x00000001u,
    0x0000000Fu,
    0x0000000Fu,
};

const char *const lt_cfg_lvlt[LT_CFG_NLVL] = {
    "nothing, the default",
    "it emits the same bytes",
    "it emits different bytes and computes the same answers",
    "it may change an answer, and it states its bound",
};

const lt_cknb_t lt_cfg_knb[] = {
    {  20u, "LT_TRACE",
      "every KFD ioctl the device serves is printed as it is served" },
    {  21u, "LT_TOPO",
      "fields of the device's sysfs topology, named k=v and separated by commas" },
    {  22u, "LT_VKDEV",
      "which Vulkan device the SPIR-V host runs on, matched by name" },
    {  23u, "LT_LAENE",
      "the agent set the HSA surface presents, each agent target:engine, separated by commas" },
    {  24u, "LT_NVS",
      "which of the probes in pythia/spec/probe.spec the nvs test puts to the driver" },
};

const uint32_t lt_cfg_knbn =
    (uint32_t)(sizeof lt_cfg_knb / sizeof lt_cfg_knb[0]);

const char *const lt_cfg_src = "latimer";
