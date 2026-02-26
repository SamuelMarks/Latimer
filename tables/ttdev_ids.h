/* Generated from spec/kfd by gen/ltgen.ml. Do not edit. */
/* Offsets, so a packet is read as bytes and never as a struct. */

#ifndef LT_TTDEV_IDS_H
#define LT_TTDEV_IDS_H

#include <stdint.h>




#define LT_TP_VENDOR_ID                 7762u
#define LT_TP_DEV_WORMHOLE             16414u
#define LT_TP_DEV_BLACKHOLE            45376u
#define LT_TP_DEV_GRENDEL              65261u
#define LT_TP_CLASS_ACCEL               4608u
#define LT_TP_HEADER_TYPE                  0u
#define LT_TP_SUBSYS_VENDOR             7762u
#define LT_TP_SUBSYS_ID                    0u
#define LT_TP_BAR_WIN                      0u
#define LT_TP_BAR_CTL                      2u
#define LT_TP_BAR_NOC                      4u
#define LT_TP_CFG_BYTES                 4096u
#define LT_TP_CAP_FIRST                   64u
#define LT_TP_CAP_PM_AT                   64u
#define LT_TP_CAP_EXP_AT                  72u
#define LT_TP_EXT_FIRST                  256u
#define LT_TP_EXP_VERS                     2u
#define LT_TP_EXP_TYPE                     0u
#define LT_TP_EXP_PAYLOAD                  0u
#define LT_TP_EXP_LNK_WIDTH               16u
#define LT_TP_WH_LNK_SPEED                 4u
#define LT_TP_BH_LNK_SPEED                 5u
#define LT_TP_PM_VERSION                   3u
#define LT_TP_MSIX_NVEC                    0u
#define LT_TP_ROM_BYTES                    0u

extern const char *const lt_tp_src;

typedef struct {
    const char *name;
    uint64_t    val;
} lt_tp_cst_t;

extern const lt_tp_cst_t lt_tp_cst[];
extern const uint32_t lt_tp_cstn;

#endif
