/* Generated from spec/kfd by gen/ltgen.ml. Do not edit. */
/* Offsets, so a packet is read as bytes and never as a struct. */

#ifndef LT_AQLV_IDS_H
#define LT_AQLV_IDS_H

#include <stdint.h>

#define LT_AV_Z_PM4IB                    64u
#define LT_AV_Z_ACQMEM                   32u

#define LT_AV_PM4IB_HEADER             0x00020000u
#define LT_AV_PM4IB_VENHDR             0x00020002u
#define LT_AV_PM4IB_IBHDR              0x00040004u
#define LT_AV_PM4IB_IBLO               0x00040008u
#define LT_AV_PM4IB_IBHI               0x0004000Cu
#define LT_AV_PM4IB_IBCTL              0x00040010u
#define LT_AV_PM4IB_REMAIN             0x00040014u
#define LT_AV_PM4IB_RESERVED0          0x00080018u
#define LT_AV_PM4IB_RESERVED1          0x00080020u
#define LT_AV_PM4IB_RESERVED2          0x00080028u
#define LT_AV_PM4IB_RESERVED3          0x00080030u
#define LT_AV_PM4IB_COMPLETION_SIGNAL  0x00080038u
#define LT_AV_ACQMEM_HEADER            0x00040000u
#define LT_AV_ACQMEM_COHER_CNTL        0x00040004u
#define LT_AV_ACQMEM_COHER_SIZE        0x00040008u
#define LT_AV_ACQMEM_COHER_SIZE_HI     0x0004000Cu
#define LT_AV_ACQMEM_COHER_BASE        0x00040010u
#define LT_AV_ACQMEM_COHER_BASE_HI     0x00040014u
#define LT_AV_ACQMEM_RESERVED6         0x00040018u
#define LT_AV_ACQMEM_GCR_CNTL          0x0004001Cu

#define LT_AV_B_IB_BASE_LO             0x001E0002u
#define LT_AV_B_IB_BASE_HI             0x00100000u
#define LT_AV_B_IB_SIZE                0x00140000u
#define LT_AV_B_IB_VALID               0x00010017u
#define LT_AV_B_SIZE_HI                0x00080000u
#define LT_AV_B_BASE_HI                0x00180000u
#define LT_AV_B_TC_WB_ACTION           0x00010012u
#define LT_AV_B_TC_ACTION              0x00010017u
#define LT_AV_B_SH_KCACHE_ACTION       0x0001001Bu
#define LT_AV_B_SH_ICACHE_ACTION       0x0001001Du
#define LT_AV_B_GLI_INV                0x00020000u
#define LT_AV_B_GLK_INV                0x00010007u
#define LT_AV_B_GLV_INV                0x00010008u
#define LT_AV_B_GL1_INV                0x00010009u
#define LT_AV_B_GL2_INV                0x0001000Eu

#define LT_AV_FMT_PM4IB                    1u
#define LT_AV_PM4_TYPE3                    3u
#define LT_AV_GRANULE_SHIFT                8u
#define LT_AV_SIZE_ALL                 4294967295u
#define LT_AV_SIZE_HI_ALL                255u
#define LT_AV_DW_COHER                     7u
#define LT_AV_DW_GCR                       8u

extern const char *const lt_av_src;

typedef struct {
    const char *name;
    uint64_t    val;
} lt_av_cst_t;

extern const lt_av_cst_t lt_av_cst[];
extern const uint32_t lt_av_cstn;

#endif
