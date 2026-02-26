/* Generated from spec/kfd by gen/ltgen.ml. Do not edit. */
/* Offsets, so a packet is read as bytes and never as a struct. */

#ifndef LT_DISC_IDS_H
#define LT_DISC_IDS_H

#include <stdint.h>

#define LT_DS_Z_TINFO                     8u
#define LT_DS_Z_BHDR                     60u
#define LT_DS_Z_IHDR                     80u
#define LT_DS_Z_DINFO                     4u
#define LT_DS_Z_DHDR                      4u
#define LT_DS_Z_IPV4                     16u
#define LT_DS_Z_GHDR                     12u
#define LT_DS_Z_GCINFO                   88u
#define LT_DS_Z_HHDR                      8u
#define LT_DS_Z_HINFO                     4u
#define LT_DS_Z_HTAB                    136u

#define LT_DS_TINFO_OFFSET             0x00020000u
#define LT_DS_TINFO_CHECKSUM           0x00020002u
#define LT_DS_TINFO_SIZE               0x00020004u
#define LT_DS_TINFO_PADDING            0x00020006u
#define LT_DS_BHDR_BINARY_SIGNATURE    0x00040000u
#define LT_DS_BHDR_VERSION_MAJOR       0x00020004u
#define LT_DS_BHDR_VERSION_MINOR       0x00020006u
#define LT_DS_BHDR_BINARY_CHECKSUM     0x00020008u
#define LT_DS_BHDR_BINARY_SIZE         0x0002000Au
#define LT_DS_BHDR_TABLE_LIST          0x0030000Cu
#define LT_DS_IHDR_SIGNATURE           0x00040000u
#define LT_DS_IHDR_VERSION             0x00020004u
#define LT_DS_IHDR_SIZE                0x00020006u
#define LT_DS_IHDR_ID                  0x00040008u
#define LT_DS_IHDR_NUM_DIES            0x0002000Cu
#define LT_DS_IHDR_DIE_INFO            0x0040000Eu
#define LT_DS_DINFO_DIE_ID             0x00020000u
#define LT_DS_DINFO_DIE_OFFSET         0x00020002u
#define LT_DS_DHDR_DIE_ID              0x00020000u
#define LT_DS_DHDR_NUM_IPS             0x00020002u
#define LT_DS_IPV4_HW_ID               0x00020000u
#define LT_DS_IPV4_INSTANCE_NUMBER     0x00010002u
#define LT_DS_IPV4_NUM_BASE_ADDRESS    0x00010003u
#define LT_DS_IPV4_MAJOR               0x00010004u
#define LT_DS_IPV4_MINOR               0x00010005u
#define LT_DS_IPV4_REVISION            0x00010006u
#define LT_DS_IPV4_BASE_ADDRESS        0x00040008u
#define LT_DS_IPV4_BASE_ADDRESS_64     0x00080008u
#define LT_DS_GHDR_TABLE_ID            0x00040000u
#define LT_DS_GHDR_VERSION_MAJOR       0x00020004u
#define LT_DS_GHDR_VERSION_MINOR       0x00020006u
#define LT_DS_GHDR_SIZE                0x00040008u
#define LT_DS_GCINFO_HEADER            0x000C0000u
#define LT_DS_GCINFO_GC_NUM_SE         0x0004000Cu
#define LT_DS_GCINFO_GC_NUM_WGP0_PER_SA 0x00040010u
#define LT_DS_GCINFO_GC_NUM_WGP1_PER_SA 0x00040014u
#define LT_DS_GCINFO_GC_NUM_RB_PER_SE  0x00040018u
#define LT_DS_GCINFO_GC_NUM_GL2C       0x0004001Cu
#define LT_DS_GCINFO_GC_NUM_GPRS       0x00040020u
#define LT_DS_GCINFO_GC_NUM_MAX_GS_THDS 0x00040024u
#define LT_DS_GCINFO_GC_GS_TABLE_DEPTH 0x00040028u
#define LT_DS_GCINFO_GC_GSPRIM_BUFF_DEPTH 0x0004002Cu
#define LT_DS_GCINFO_GC_PARAMETER_CACHE_DEPTH 0x00040030u
#define LT_DS_GCINFO_GC_DOUBLE_OFFCHIP_LDS_BUFFER 0x00040034u
#define LT_DS_GCINFO_GC_WAVE_SIZE      0x00040038u
#define LT_DS_GCINFO_GC_MAX_WAVES_PER_SIMD 0x0004003Cu
#define LT_DS_GCINFO_GC_MAX_SCRATCH_SLOTS_PER_CU 0x00040040u
#define LT_DS_GCINFO_GC_LDS_SIZE       0x00040044u
#define LT_DS_GCINFO_GC_NUM_SC_PER_SE  0x00040048u
#define LT_DS_GCINFO_GC_NUM_SA_PER_SE  0x0004004Cu
#define LT_DS_GCINFO_GC_NUM_PACKER_PER_SC 0x00040050u
#define LT_DS_GCINFO_GC_NUM_GL2A       0x00040054u
#define LT_DS_HHDR_SIGNATURE           0x00040000u
#define LT_DS_HHDR_VERSION             0x00040004u
#define LT_DS_HINFO_HW_ID              0x00020000u
#define LT_DS_HINFO_NUMBER_INSTANCE    0x00010002u
#define LT_DS_HINFO_RESERVED           0x00010003u
#define LT_DS_HTAB_HEADER              0x00080000u
#define LT_DS_HTAB_LIST                0x00800008u
#define LT_DS_IHDR_BASE_ADDR_64_BIT    0x0004004Cu
#define LT_DS_IPV4_SUB_REVISION        0x00040004u
#define LT_DS_IPV4_VARIANT             0x00040004u

#define LT_DS_B_IHDR_BASE_ADDR_64_BIT  0x00010010u
#define LT_DS_B_IPV4_SUB_REVISION      0x00040018u
#define LT_DS_B_IPV4_VARIANT           0x0004001Cu

#define LT_DS_IP_DISCOVERY                 0u
#define LT_DS_GC                           1u
#define LT_DS_HARVEST_INFO                 2u
#define LT_DS_VCN_INFO                     3u
#define LT_DS_MALL_INFO                    4u
#define LT_DS_NPS_INFO                     5u
#define LT_DS_TOTAL_TABLES                 6u
#define LT_DS_BINARY_SIGNATURE         673256455u
#define LT_DS_DISCOVERY_TABLE_SIGNATURE 1396985929u
#define LT_DS_GC_TABLE_ID              17223u
#define LT_DS_HARVEST_TABLE_SIGNATURE  1448231240u
#define LT_DS_DISCOVERY_TMR_SIZE       10240u
#define LT_DS_DISCOVERY_TMR_OFFSET     65536u
#define LT_DS_MP1_HWID                     1u
#define LT_DS_SMUIO_HWID                   4u
#define LT_DS_GC_HWID                     11u
#define LT_DS_MMHUB_HWID                  34u
#define LT_DS_ATHUB_HWID                  35u
#define LT_DS_OSSSYS_HWID                 40u
#define LT_DS_HDP_HWID                    41u
#define LT_DS_SDMA0_HWID                  42u
#define LT_DS_DF_HWID                     46u
#define LT_DS_NBIF_HWID                  108u
#define LT_DS_UMC_HWID                   150u
#define LT_DS_MP0_HWID                   255u
#define LT_DS_SOC21_IH_CLIENTID_GRBM_CP    20u
#define LT_DS_SOC21_IH_CLIENTID_GFX       10u
#define LT_DS_SOC21_IH_CLIENTID_VMC       18u
#define LT_DS_GFX_11_0_0__SRCID__CP_EOP_INTERRUPT   181u
#define LT_DS_GFX_11_0_0__SRCID__CP_BAD_OPCODE_ERROR   183u
#define LT_DS_GFX_11_0_0__SRCID__CP_PRIV_REG_FAULT   184u
#define LT_DS_GFX_11_0_0__SRCID__CP_PRIV_INSTR_FAULT   185u
#define LT_DS_UTCL2_1_0__SRCID__FAULT      0u

extern const char *const lt_ds_src;

typedef struct {
    const char *name;
    uint64_t    val;
} lt_ds_cst_t;

extern const lt_ds_cst_t lt_ds_cst[];
extern const uint32_t lt_ds_cstn;

#endif
