/* Generated from spec/kfd by gen/ltgen.ml. Do not edit. */
/* Offsets, so a packet is read as bytes and never as a struct. */

#ifndef LT_TTPCI_IDS_H
#define LT_TTPCI_IDS_H

#include <stdint.h>



#define LT_TE_B_WH_X_END               0x00060000u
#define LT_TE_B_WH_Y_END               0x00060006u
#define LT_TE_B_WH_X_START             0x0006000Cu
#define LT_TE_B_WH_Y_START             0x00060012u
#define LT_TE_B_WH_NOC_SEL             0x00010018u
#define LT_TE_B_WH_MCAST               0x00010019u
#define LT_TE_B_WH_ORDER               0x0002001Au
#define LT_TE_B_WH_LINKED              0x0001001Cu
#define LT_TE_B_WH_SVC                 0x0001001Du
#define LT_TE_B_BH_X_END               0x00060000u
#define LT_TE_B_BH_Y_END               0x00060006u
#define LT_TE_B_BH_X_START             0x0006000Cu
#define LT_TE_B_BH_Y_START             0x00060012u
#define LT_TE_B_BH_NOC_SEL             0x00010018u
#define LT_TE_B_BH_MCAST               0x0001001Au
#define LT_TE_B_BH_ORDER               0x0002001Bu
#define LT_TE_B_BH_LINKED              0x0001001Du
#define LT_TE_B_BH_SVC                 0x0001001Eu
#define LT_TE_B_BH_SVC_BUDDY           0x00010020u
#define LT_TE_B_BH_SVC_CLASS           0x00020021u
#define LT_TE_B_BH_X_KEEP              0x00020000u
#define LT_TE_B_BH_X_SKIP              0x00020002u
#define LT_TE_B_BH_Y_KEEP              0x00020004u
#define LT_TE_B_BH_Y_SKIP              0x00020006u
#define LT_TE_B_BH_XEXC_AT             0x00050008u
#define LT_TE_B_BH_YEXC_AT             0x0004000Du
#define LT_TE_B_BH_XEXC_DIR            0x00010011u
#define LT_TE_B_BH_YEXC_DIR            0x00010012u
#define LT_TE_B_BH_EXCLUDE             0x00010013u
#define LT_TE_B_BH_EXC_ROUTE           0x00010014u
#define LT_TE_B_BH_NDEST               0x00080015u

#define LT_TE_WH_BAR0_BYTES            536870912u
#define LT_TE_WH_BAR2_BYTES            1048576u
#define LT_TE_WH_BAR4_BYTES            33554432u
#define LT_TE_WH_BAR4_ALIAS            503316480u
#define LT_TE_WH_TLB_SPAN              520093696u
#define LT_TE_WH_CFG_AT                532676608u
#define LT_TE_WH_CFG_BYTES              1488u
#define LT_TE_WH_NIU0_AT               533856256u
#define LT_TE_WH_NIU1_AT               534380544u
#define LT_TE_WH_NIU_BYTES              4096u
#define LT_TE_WH_ARC_AT                534773760u
#define LT_TE_WH_ARC_BYTES             2097152u
#define LT_TE_WH_TLB_NWIN                186u
#define LT_TE_WH_C1_N                    156u
#define LT_TE_WH_C1_BYTES              1048576u
#define LT_TE_WH_C2_N                     10u
#define LT_TE_WH_C2_BYTES              2097152u
#define LT_TE_WH_C3_N                     20u
#define LT_TE_WH_C3_BYTES              16777216u
#define LT_TE_WH_CFG_ENT                   8u
#define LT_TE_WH_ADDR_BITS                36u
#define LT_TE_WH_C1_LO_N                  16u
#define LT_TE_WH_C2_LO_N                  15u
#define LT_TE_WH_C3_LO_N                  12u
#define LT_TE_WH_TAIL_BITS                30u
#define LT_TE_WH_DMA_AT                    0u
#define LT_TE_WH_DMA_BYTES               512u
#define LT_TE_WH_DMACH_AT                512u
#define LT_TE_WH_DMACH_BYTES            4096u
#define LT_TE_WH_DMACH_N                   8u
#define LT_TE_WH_IATU_AT                4608u
#define LT_TE_WH_IATU_BYTES             8192u
#define LT_TE_WH_BAR2_GRAN                 4u
#define LT_TE_BH_BAR0_BYTES            536870912u
#define LT_TE_BH_BAR2_BYTES            1048576u
#define LT_TE_BH_BAR4_BYTES            34359738368u
#define LT_TE_BH_TLB_SPAN              423624704u
#define LT_TE_BH_CFG_AT                532676608u
#define LT_TE_BH_CFG_BYTES              2648u
#define LT_TE_BH_NIU0_AT               533741568u
#define LT_TE_BH_NIU1_AT               533807104u
#define LT_TE_BH_NIU_BYTES              8192u
#define LT_TE_BH_ARC_AT                534773760u
#define LT_TE_BH_ARC_BYTES             2097152u
#define LT_TE_BH_TLB_NWIN                210u
#define LT_TE_BH_C1_N                     32u
#define LT_TE_BH_C1_BYTES              2097152u
#define LT_TE_BH_C2_N                    170u
#define LT_TE_BH_C2_BYTES              2097152u
#define LT_TE_BH_C3_N                      8u
#define LT_TE_BH_C3_BYTES              4294967296u
#define LT_TE_BH_BAR4_WIN                202u
#define LT_TE_BH_CFG_ENT                  12u
#define LT_TE_BH_STRD_ENT                  4u
#define LT_TE_BH_STRD_N                   32u
#define LT_TE_BH_ADDR_BITS                64u
#define LT_TE_BH_C1_LO_N                  43u
#define LT_TE_BH_C2_LO_N                  43u
#define LT_TE_BH_C3_LO_N                  32u
#define LT_TE_BH_TAIL_BITS                35u
#define LT_TE_TLB_ORD_DEFAULT              0u
#define LT_TE_TLB_ORD_STRICT               1u
#define LT_TE_TLB_ORD_POSTED               2u
#define LT_TE_TLB_ORD_COUNTED              3u
#define LT_TE_WH_ORD_MAX                   2u
#define LT_TE_BH_ORD_MAX                   3u

extern const char *const lt_te_src;

typedef struct {
    const char *name;
    uint64_t    val;
} lt_te_cst_t;

extern const lt_te_cst_t lt_te_cst[];
extern const uint32_t lt_te_cstn;

#endif
