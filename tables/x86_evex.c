/* Generated from spec/x86/evex.spec by gen/ltgen.ml. Do not edit. */
/* Written by something that does not take feedback. */

#include "x86_evex.h"

const lt_xtupr_t lt_x86_tup[] = {
    { "full",      LT_XT_FULL,      0u, 0u, { 16u, 32u, 64u } },
    { "full",      LT_XT_FULL,      0u, 1u, {  4u,  4u,  4u } },
    { "full",      LT_XT_FULL,      1u, 0u, { 16u, 32u, 64u } },
    { "full",      LT_XT_FULL,      1u, 1u, {  8u,  8u,  8u } },
    { "half",      LT_XT_HALF,      0u, 0u, {  8u, 16u, 32u } },
    { "half",      LT_XT_HALF,      0u, 1u, {  4u,  4u,  4u } },
    { "full16",    LT_XT_FULL16,    0u, 0u, { 16u, 32u, 64u } },
    { "full16",    LT_XT_FULL16,    0u, 1u, {  2u,  2u,  2u } },
    { "half16",    LT_XT_HALF16,    0u, 0u, {  8u, 16u, 32u } },
    { "half16",    LT_XT_HALF16,    0u, 1u, {  2u,  2u,  2u } },
    { "fullmem",   LT_XT_FULLMEM,   2u, 0u, { 16u, 32u, 64u } },
    { "t1s8",      LT_XT_T1S8,      2u, 0u, {  1u,  1u,  1u } },
    { "t1s16",     LT_XT_T1S16,     2u, 0u, {  2u,  2u,  2u } },
    { "t1s",       LT_XT_T1S,       0u, 0u, {  4u,  4u,  4u } },
    { "t1s",       LT_XT_T1S,       1u, 0u, {  8u,  8u,  8u } },
    { "t1f32",     LT_XT_T1F32,     2u, 0u, {  4u,  4u,  4u } },
    { "t1f64",     LT_XT_T1F64,     2u, 0u, {  8u,  8u,  8u } },
    { "t2",        LT_XT_T2,        0u, 0u, {  8u,  8u,  8u } },
    { "t2",        LT_XT_T2,        1u, 0u, {  0u, 16u, 16u } },
    { "t4",        LT_XT_T4,        0u, 0u, {  0u, 16u, 16u } },
    { "t4",        LT_XT_T4,        1u, 0u, {  0u,  0u, 32u } },
    { "t8",        LT_XT_T8,        0u, 0u, {  0u,  0u, 32u } },
    { "halfmem",   LT_XT_HALFMEM,   2u, 0u, {  8u, 16u, 32u } },
    { "quartmem",  LT_XT_QUARTMEM,  2u, 0u, {  4u,  8u, 16u } },
    { "eighthmem", LT_XT_EIGHTHMEM, 2u, 0u, {  2u,  4u,  8u } },
    { "mem128",    LT_XT_MEM128,    2u, 0u, { 16u, 16u, 16u } },
    { "movddup",   LT_XT_MOVDDUP,   2u, 0u, {  8u, 32u, 64u } },
};

const uint32_t lt_x86_tupn =
    (uint32_t)(sizeof lt_x86_tup / sizeof lt_x86_tup[0]);

const char *const lt_x86_tsrc = "intel-sdm-2.7.5-tables-2-34-and-2-35-and-1-15.6.5";
