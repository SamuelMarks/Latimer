/* Generated from spec/kfd by gen/ltgen.ml. Do not edit. */
/* Offsets, so a packet is read as bytes and never as a struct. */

#ifndef LT_SIG_IDS_H
#define LT_SIG_IDS_H

#include <stdint.h>

#define LT_SG_Z_SIGNAL                   64u

#define LT_SG_SIGNAL_KIND              0x00080000u
#define LT_SG_SIGNAL_VALUE             0x00080008u
#define LT_SG_SIGNAL_EVENT_MAILBOX_PTR 0x00080010u
#define LT_SG_SIGNAL_EVENT_ID          0x00040018u
#define LT_SG_SIGNAL_RESERVED1         0x0004001Cu
#define LT_SG_SIGNAL_START_TS          0x00080020u
#define LT_SG_SIGNAL_END_TS            0x00080028u
#define LT_SG_SIGNAL_QUEUE_PTR         0x00080030u
#define LT_SG_SIGNAL_RESERVED3         0x00080038u


#define LT_SG_KIND_INVALID                 0u
#define LT_SG_KIND_USER                    1u

extern const char *const lt_sg_src;

typedef struct {
    const char *name;
    uint64_t    val;
} lt_sg_cst_t;

extern const lt_sg_cst_t lt_sg_cst[];
extern const uint32_t lt_sg_cstn;

#endif
