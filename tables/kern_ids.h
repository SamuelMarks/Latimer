/* Generated from spec/kfd by gen/ltgen.ml. Do not edit. */
/* Offsets, so a packet is read as bytes and never as a struct. */

#ifndef LT_KERN_IDS_H
#define LT_KERN_IDS_H

#include <stdint.h>




#define LT_KN_LDS_BASE                 281474976710656u
#define LT_KN_LDS_LIMIT                281479271677951u
#define LT_KN_SCRATCH_BASE             562949953421312u
#define LT_KN_SCRATCH_LIMIT            562954248388607u
#define LT_KN_GPUVM_BASE                4096u
#define LT_KN_GPUVM_LIMIT              140737488355327u
#define LT_KN_VA_OFFSET                2097152u
#define LT_KN_VA_MAX                   140737488355328u
#define LT_KN_VA_HIGH_OFF_HI           4294934528u
#define LT_KN_VA_HIGH_OFF_LO               0u
#define LT_KN_VA_HIGH_MAX_HI           4294967295u
#define LT_KN_VA_HIGH_MAX_LO           4292870144u
#define LT_KN_VA_ALIGN                  4096u
#define LT_KN_GFX_TARGET_VERSION       110000u
#define LT_KN_DOORBELL_SIZE                8u
#define LT_KN_SDMA_QUEUES_PER_ENGINE       8u
#define LT_KN_WATCH_POINTS                 4u
#define LT_KN_SIMD_PER_CU                  4u
#define LT_KN_CP_QUEUES                    8u
#define LT_KN_DRM_MAJOR                    3u
#define LT_KN_DRM_MINOR                   54u
#define LT_KN_DRM_PATCH                    0u
#define LT_KN_RENDER_MINOR               128u
#define LT_KN_LINK_WEIGHT_PCIE            20u
#define LT_KN_LINK_FLAGS                   1u
#define LT_KN_SIMD_ID_BASE             2147487744u
#define LT_KN_GB_ADDR_CONFIG            1349u
#define LT_KN_CAPABILITY               500352u
#define LT_KN_DEBUG_PROP                 471u

extern const char *const lt_kn_src;

typedef struct {
    const char *name;
    uint64_t    val;
} lt_kn_cst_t;

extern const lt_kn_cst_t lt_kn_cst[];
extern const uint32_t lt_kn_cstn;

#endif
