/* Generated from spec/kfd by gen/ltgen.ml. Do not edit. */
/* Offsets, so a packet is read as bytes and never as a struct. */

#ifndef LT_AQL_IDS_H
#define LT_AQL_IDS_H

#include <stdint.h>

#define LT_AQ_Z_DISPATCH                 64u
#define LT_AQ_Z_BARRIER                  64u
#define LT_AQ_Z_AGENT                    64u

#define LT_AQ_DISPATCH_HEADER          0x00020000u
#define LT_AQ_DISPATCH_SETUP           0x00020002u
#define LT_AQ_DISPATCH_WORKGROUP_SIZE_X 0x00020004u
#define LT_AQ_DISPATCH_WORKGROUP_SIZE_Y 0x00020006u
#define LT_AQ_DISPATCH_WORKGROUP_SIZE_Z 0x00020008u
#define LT_AQ_DISPATCH_RESERVED0       0x0002000Au
#define LT_AQ_DISPATCH_GRID_SIZE_X     0x0004000Cu
#define LT_AQ_DISPATCH_GRID_SIZE_Y     0x00040010u
#define LT_AQ_DISPATCH_GRID_SIZE_Z     0x00040014u
#define LT_AQ_DISPATCH_PRIVATE_SEGMENT_SIZE 0x00040018u
#define LT_AQ_DISPATCH_GROUP_SEGMENT_SIZE 0x0004001Cu
#define LT_AQ_DISPATCH_KERNEL_OBJECT   0x00080020u
#define LT_AQ_DISPATCH_KERNARG_ADDRESS 0x00080028u
#define LT_AQ_DISPATCH_RESERVED2       0x00080030u
#define LT_AQ_DISPATCH_COMPLETION_SIGNAL 0x00080038u
#define LT_AQ_BARRIER_HEADER           0x00020000u
#define LT_AQ_BARRIER_RESERVED0        0x00020002u
#define LT_AQ_BARRIER_RESERVED1        0x00040004u
#define LT_AQ_BARRIER_DEP_SIGNAL0      0x00080008u
#define LT_AQ_BARRIER_DEP_SIGNAL1      0x00080010u
#define LT_AQ_BARRIER_DEP_SIGNAL2      0x00080018u
#define LT_AQ_BARRIER_DEP_SIGNAL3      0x00080020u
#define LT_AQ_BARRIER_DEP_SIGNAL4      0x00080028u
#define LT_AQ_BARRIER_RESERVED2        0x00080030u
#define LT_AQ_BARRIER_COMPLETION_SIGNAL 0x00080038u
#define LT_AQ_AGENT_HEADER             0x00020000u
#define LT_AQ_AGENT_TYPE               0x00020002u
#define LT_AQ_AGENT_RESERVED0          0x00040004u
#define LT_AQ_AGENT_RETURN_ADDRESS     0x00080008u
#define LT_AQ_AGENT_ARG0               0x00080010u
#define LT_AQ_AGENT_ARG1               0x00080018u
#define LT_AQ_AGENT_ARG2               0x00080020u
#define LT_AQ_AGENT_ARG3               0x00080028u
#define LT_AQ_AGENT_RESERVED2          0x00080030u
#define LT_AQ_AGENT_COMPLETION_SIGNAL  0x00080038u

#define LT_AQ_B_TYPE                   0x00080000u
#define LT_AQ_B_BARRIER_BIT            0x00010008u
#define LT_AQ_B_ACQUIRE                0x00020009u
#define LT_AQ_B_RELEASE                0x0002000Bu
#define LT_AQ_B_DIMS                   0x00020000u

#define LT_AQ_PT_VENDOR                    0u
#define LT_AQ_PT_INVALID                   1u
#define LT_AQ_PT_DISPATCH                  2u
#define LT_AQ_PT_BARRIER_AND               3u
#define LT_AQ_PT_AGENT                     4u
#define LT_AQ_PT_BARRIER_OR                5u

extern const char *const lt_aq_src;

typedef struct {
    const char *name;
    uint64_t    val;
} lt_aq_cst_t;

extern const lt_aq_cst_t lt_aq_cst[];
extern const uint32_t lt_aq_cstn;

#endif
