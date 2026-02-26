/* Generated from spec/obs/events.spec by gen/ltgen.ml. Do not edit. */
/* Read only, in the moral sense. */

#include "lt_obs.h"

const lt_omsg_t lt_obs_ev[] = {
    {   1u, LT_OC_MOD,  "load",    "a module image arrived" },
    {   2u, LT_OC_MOD,  "xlate",   "a kernel was translated" },
    {   3u, LT_OC_MOD,  "drop",    "a module was unloaded" },
    {   4u, LT_OC_MOD,  "carry",   "which front end carried a kernel" },
    {  10u, LT_OC_MEM,  "alloc",   "device memory was reserved" },
    {  11u, LT_OC_MEM,  "release", "device memory was released" },
    {  12u, LT_OC_MEM,  "copyin",  "memory was copied to the device" },
    {  13u, LT_OC_MEM,  "copyout", "memory was copied from the device" },
    {  20u, LT_OC_RUN,  "launch",  "a kernel launch began" },
    {  21u, LT_OC_RUN,  "group",   "one group of the grid started" },
    {  22u, LT_OC_RUN,  "retire",  "the launch finished" },
    {  30u, LT_OC_LANE, "step",    "one operation retired" },
    {  31u, LT_OC_LANE, "read",    "a lane read memory" },
    {  32u, LT_OC_LANE, "write",   "a lane wrote memory" },
    {  33u, LT_OC_LANE, "barrier", "a lane reached a barrier" },
    {  34u, LT_OC_LANE, "branch",  "a branch was taken" },
    {  35u, LT_OC_LANE, "finish",  "a lane finished" },
    {  40u, LT_OC_WHY,  "refuse",  "a layer refused to go on" },
    {  41u, LT_OC_WHY,  "trap",    "an observation point stopped the run" },
    {  50u, LT_OC_BLAS, "blsub",   "a BLAS call was answered by a substitute kernel" },
    {  51u, LT_OC_BLAS, "blrej",   "a BLAS call found no substitute and refused" },
    {  60u, LT_OC_REG,  "mmio",    "a register was written" },
    {  61u, LT_OC_REG,  "dbell",   "a doorbell was rung" },
    {  62u, LT_OC_REG,  "irq",     "an interrupt entry was written" },
    {  63u, LT_OC_REG,  "pm4",     "a PM4 packet was consumed" },
    {  64u, LT_OC_REG,  "mes",     "a MES packet was consumed" },
};

const uint32_t lt_obs_evn =
    (uint32_t)(sizeof lt_obs_ev / sizeof lt_obs_ev[0]);

const char *const lt_obs_src = "latimer";
