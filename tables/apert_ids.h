/* Generated from spec/kfd by gen/ltgen.ml. Do not edit. */
/* Offsets, so a packet is read as bytes and never as a struct. */

#ifndef LT_APERT_IDS_H
#define LT_APERT_IDS_H

#include <stdint.h>

#define LT_AP_Z_APERT                    56u
#define LT_AP_Z_EVDATA                   48u

#define LT_AP_APERT_LDS_BASE           0x00080000u
#define LT_AP_APERT_LDS_LIMIT          0x00080008u
#define LT_AP_APERT_SCRATCH_BASE       0x00080010u
#define LT_AP_APERT_SCRATCH_LIMIT      0x00080018u
#define LT_AP_APERT_GPUVM_BASE         0x00080020u
#define LT_AP_APERT_GPUVM_LIMIT        0x00080028u
#define LT_AP_APERT_GPU_ID             0x00040030u
#define LT_AP_APERT_PAD                0x00040034u
#define LT_AP_EVDATA_DATA0             0x00080000u
#define LT_AP_EVDATA_DATA1             0x00080008u
#define LT_AP_EVDATA_DATA2             0x00080010u
#define LT_AP_EVDATA_DATA3             0x00080018u
#define LT_AP_EVDATA_EXT               0x00080020u
#define LT_AP_EVDATA_EVENT_ID          0x00040028u
#define LT_AP_EVDATA_PAD               0x0004002Cu



extern const char *const lt_ap_src;

typedef struct {
    const char *name;
    uint64_t    val;
} lt_ap_cst_t;

extern const lt_ap_cst_t lt_ap_cst[];
extern const uint32_t lt_ap_cstn;

#endif
