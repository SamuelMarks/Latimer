/* Generated from spec/kfd by gen/ltgen.ml. Do not edit. */
/* Offsets, so a packet is read as bytes and never as a struct. */

#ifndef LT_PDEV_IDS_H
#define LT_PDEV_IDS_H

#include <stdint.h>




#define LT_PD_VENDOR_ID                 4098u
#define LT_PD_CLASS_DISPLAY_VGA          768u
#define LT_PD_CLASS_DISPLAY_OTHER        896u
#define LT_PD_CLASS_ACCEL               4608u
#define LT_PD_CLASS_SHIFT                  8u
#define LT_PD_CLASS_MASK               16777215u
#define LT_PD_HEADER_TYPE                  0u
#define LT_PD_BAR_VRAM                     0u
#define LT_PD_BAR_DBELL                    2u
#define LT_PD_BAR_MMIO                     5u
#define LT_PD_CFG_BYTES                 4096u
#define LT_PD_CAP_FIRST                   64u
#define LT_PD_CAP_PM_AT                   64u
#define LT_PD_CAP_EXP_AT                  72u
#define LT_PD_CAP_MSIX_AT                128u
#define LT_PD_EXT_FIRST                  256u
#define LT_PD_EXT_REBAR_AT               256u
#define LT_PD_EXP_VERS                     2u
#define LT_PD_EXP_TYPE                     0u
#define LT_PD_MSIX_NVEC                    1u
#define LT_PD_MSIX_QSIZE                   0u
#define LT_PD_DEVICE_ID                    0u
#define LT_PD_SUBSYS_VENDOR             4098u
#define LT_PD_SUBSYS_ID                    0u
#define LT_PD_BAR_MSIX                     4u
#define LT_PD_MSIX_BYTES                4096u
#define LT_PD_MSIX_TABLE_AT                0u
#define LT_PD_MSIX_PBA_AT               2048u
#define LT_PD_ROM_BYTES                 4096u
#define LT_PD_PM_VERSION                   3u
#define LT_PD_EXP_PAYLOAD                  0u
#define LT_PD_EXP_LNK_SPEED                4u
#define LT_PD_EXP_LNK_WIDTH               16u

extern const char *const lt_pd_src;

typedef struct {
    const char *name;
    uint64_t    val;
} lt_pd_cst_t;

extern const lt_pd_cst_t lt_pd_cst[];
extern const uint32_t lt_pd_cstn;

#endif
