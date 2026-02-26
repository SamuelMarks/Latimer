/* Generated from spec/reg/smuio13.spec by gen/ltgen.ml. Do not edit. */
/* Where the kernel puts the register, so the model never has to guess. */

#ifndef LT_REG_SMUIO_H
#define LT_REG_SMUIO_H

#include "reg_ids.h"

#define LT_RG_SMUIO_MAJ 13u
#define LT_RG_SMUIO_MIN 0u
#define LT_RG_SMUIO_REV 6u

#define LT_R_SMUIO_GOLDEN_TSC_COUNT_UPPER                           0x1000002Du
#define LT_R_SMUIO_GOLDEN_TSC_COUNT_LOWER                           0x1000002Eu

#define LT_RB_SMUIO_GOLDEN_TSC_COUNT_UPPER_GOLDENTSCCOUNTUPPER       0x00180000u
#define LT_RB_SMUIO_GOLDEN_TSC_COUNT_LOWER_GOLDENTSCCOUNTLOWER       0x00200000u

extern const lt_rgent_t   lt_rg_smuio[];
extern const uint32_t     lt_rg_smuion;
extern const char *const  lt_rg_smuiosrc;

#endif
