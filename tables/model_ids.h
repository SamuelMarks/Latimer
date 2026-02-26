/* Generated from spec/kfd by gen/ltgen.ml. Do not edit. */
/* Offsets, so a packet is read as bytes and never as a struct. */

#ifndef LT_MODEL_IDS_H
#define LT_MODEL_IDS_H

#include <stdint.h>




#define LT_MD_VRAM_MB                     32u
#define LT_MD_BAR_BYTES                524288u
#define LT_MD_BIOS_SCRATCH                76u
#define LT_MD_MES_VERSION                127u
#define LT_MD_MES_API_VERSION              1u
#define LT_MD_REV_ID                       0u
#define LT_MD_GC_NUM_SE                    1u
#define LT_MD_GC_NUM_SA_PER_SE             1u
#define LT_MD_GC_NUM_WGP0                  1u
#define LT_MD_GC_NUM_WGP1                  0u
#define LT_MD_GC_NUM_RB_PER_SE             1u
#define LT_MD_GC_WAVE_SIZE                32u
#define LT_MD_GC_LDS_SIZE                 64u
#define LT_MD_GC_MAX_WAVES                16u
#define LT_MD_GC_NUM_GL2C                  1u
#define LT_MD_GC_NUM_GPRS                128u
#define LT_MD_GC_NUM_GL2A                  1u
#define LT_MD_GC_NUM_SC_PER_SE             1u
#define LT_MD_GC_NUM_PACKER                1u

extern const char *const lt_md_src;

typedef struct {
    const char *name;
    uint64_t    val;
} lt_md_cst_t;

extern const lt_md_cst_t lt_md_cst[];
extern const uint32_t lt_md_cstn;

#endif
