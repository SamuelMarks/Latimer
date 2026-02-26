/* Generated from spec/kfd by gen/ltgen.ml. Do not edit. */
/* Offsets, so a packet is read as bytes and never as a struct. */

#ifndef LT_MMAP_IDS_H
#define LT_MMAP_IDS_H

#include <stdint.h>



#define LT_MM_B_TYPE                   0x0002003Eu
#define LT_MM_B_GPU                    0x0010002Eu
#define LT_MM_B_PAGE                   0x002E0000u

#define LT_MM_TYPE_MMIO                    0u
#define LT_MM_TYPE_RESERVED                1u
#define LT_MM_TYPE_EVENTS                  2u
#define LT_MM_TYPE_DOORBELL                3u
#define LT_MM_DBELL_PAGE                8192u
#define LT_MM_DBELL_SIZE                   8u
#define LT_MM_DBELL_MAX                 1024u

extern const char *const lt_mm_src;

typedef struct {
    const char *name;
    uint64_t    val;
} lt_mm_cst_t;

extern const lt_mm_cst_t lt_mm_cst[];
extern const uint32_t lt_mm_cstn;

#endif
