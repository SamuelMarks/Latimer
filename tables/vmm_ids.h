/* Generated from spec/kfd by gen/ltgen.ml. Do not edit. */
/* Offsets, so a packet is read as bytes and never as a struct. */

#ifndef LT_VMM_IDS_H
#define LT_VMM_IDS_H

#include <stdint.h>




#define LT_VM_MEM_ALLOCATION_TYPE_INVALID     0u
#define LT_VM_MEM_ALLOCATION_TYPE_PINNED     1u
#define LT_VM_MEM_LOCATION_TYPE_INVALID     0u
#define LT_VM_MEM_LOCATION_TYPE_DEVICE     1u
#define LT_VM_MEM_LOCATION_TYPE_HOST       2u
#define LT_VM_MEM_LOCATION_TYPE_HOST_NUMA     3u
#define LT_VM_MEM_HANDLE_TYPE_NONE         0u
#define LT_VM_MEM_ACCESS_FLAGS_PROT_NONE     0u
#define LT_VM_MEM_ACCESS_FLAGS_PROT_READ     1u
#define LT_VM_MEM_ACCESS_FLAGS_PROT_READWRITE     3u
#define LT_VM_MEM_ALLOC_GRANULARITY_MINIMUM     0u
#define LT_VM_MEM_ALLOC_GRANULARITY_RECOMMENDED     1u
#define LT_VM_PROP_SIZE                   32u
#define LT_VM_PROP_TYPE_OFF                0u
#define LT_VM_PROP_HANDLE_OFF              4u
#define LT_VM_PROP_LOC_TYPE_OFF            8u
#define LT_VM_PROP_LOC_ID_OFF             12u
#define LT_VM_PROP_WIN32_OFF              16u
#define LT_VM_PROP_FLAGS_OFF              24u
#define LT_VM_DESC_SIZE                   12u
#define LT_VM_DESC_LOC_TYPE_OFF            0u
#define LT_VM_DESC_LOC_ID_OFF              4u
#define LT_VM_DESC_FLAGS_OFF               8u

extern const char *const lt_vm_src;

typedef struct {
    const char *name;
    uint64_t    val;
} lt_vm_cst_t;

extern const lt_vm_cst_t lt_vm_cst[];
extern const uint32_t lt_vm_cstn;

#endif
