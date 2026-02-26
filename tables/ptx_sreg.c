/* Generated from tables/ptx_sreg.c by gen/ltgen.ml. Do not edit. */
/* Somewhere a spec file is doing the real work. */

#include "lt_ptx.h"

const lt_psr_t lt_ptx_sreg[] = {
    { "%tid.x",    LT_SR_LID_X },
    { "%tid.y",    LT_SR_LID_Y },
    { "%tid.z",    LT_SR_LID_Z },
    { "%ntid.x",   LT_SR_LSZ_X },
    { "%ntid.y",   LT_SR_LSZ_Y },
    { "%ntid.z",   LT_SR_LSZ_Z },
    { "%ctaid.x",  LT_SR_GID_X },
    { "%ctaid.y",  LT_SR_GID_Y },
    { "%ctaid.z",  LT_SR_GID_Z },
    { "%nctaid.x", LT_SR_GSZ_X },
    { "%nctaid.y", LT_SR_GSZ_Y },
    { "%nctaid.z", LT_SR_GSZ_Z },
    { "%laneid",   LT_SR_LANE },
};

const uint32_t lt_ptx_sregn =
    (uint32_t)(sizeof lt_ptx_sreg / sizeof lt_ptx_sreg[0]);

const char *const lt_ptx_srsrc = "ptx-isa-8.0";
