/* Generated from tables/sass_cbank.c by gen/ltgen.ml. Do not edit. */
/* Changes here survive exactly one build. */

#include "lt_sass.h"

const lt_scb_t lt_sass_cbank[] = {
    {     0u, LT_SR_LSZ_X },
    {     4u, LT_SR_LSZ_Y },
    {     8u, LT_SR_LSZ_Z },
    {    12u, LT_SR_GSZ_X },
    {    16u, LT_SR_GSZ_Y },
    {    20u, LT_SR_GSZ_Z },
    {    24u, LT_SR_SMEM },
    {    32u, LT_SR_LMEM },
    {    36u, LT_SR_LMEM },
    {    40u, LT_SR_STACK },
    {   280u, LT_SCB_ZERO },
};

const uint32_t lt_sass_cbankn =
    (uint32_t)(sizeof lt_sass_cbank / sizeof lt_sass_cbank[0]);

const char *const lt_sass_cbsrc = "probed-driver-sm89";
