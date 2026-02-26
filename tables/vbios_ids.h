/* Generated from spec/reg/vbios.spec by gen/ltgen.ml. Do not edit. */
/* Offsets, so the image is written as bytes and never as a struct. */

#ifndef LT_VBIOS_IDS_H
#define LT_VBIOS_IDS_H

#include <stddef.h>
#include <stdint.h>

#define LT_VB_O_ROMSIG                     0u
#define LT_VB_N_ROMSIG                     2u
#define LT_VB_O_IMGSIZE                    2u
#define LT_VB_N_IMGSIZE                    1u
#define LT_VB_O_PCIRPTR                   24u
#define LT_VB_N_PCIRPTR                    2u
#define LT_VB_O_NSTRINGS                  47u
#define LT_VB_N_NSTRINGS                   1u
#define LT_VB_O_ATISIG                    48u
#define LT_VB_N_ATISIG                    10u
#define LT_VB_O_HDRPTR                    72u
#define LT_VB_N_HDRPTR                     2u
#define LT_VB_O_VBDATE                    80u
#define LT_VB_N_VBDATE                    14u
#define LT_VB_O_STRSTART                 110u
#define LT_VB_N_STRSTART                   2u
#define LT_VB_O_PARTNO                   128u
#define LT_VB_N_PARTNO                    43u
#define LT_VB_O_BUSMEM                   148u
#define LT_VB_N_BUSMEM                    20u

#define LT_VB_L_ATISIG                     0u
#define LT_VB_LN_ATISIG                   10u
#define LT_VB_L_ATOM                      10u
#define LT_VB_LN_ATOM                      4u
#define LT_VB_L_PCIR                      14u
#define LT_VB_LN_PCIR                      4u

#define LT_VB_Z_CTH                        4u
#define LT_VB_Z_PCIR                      22u
#define LT_VB_Z_ROMHDR                    40u
#define LT_VB_Z_FWINFO                    72u

#define LT_VB_CTH_STRUCTURESIZE        0x00020000u
#define LT_VB_CTH_FORMAT_REVISION      0x00010002u
#define LT_VB_CTH_CONTENT_REVISION     0x00010003u
#define LT_VB_PCIR_SIGNATURE           0x00040000u
#define LT_VB_PCIR_IMAGE_LENGTH        0x00020010u
#define LT_VB_PCIR_INDICATOR           0x00010015u
#define LT_VB_ROMHDR_ATOM_BIOS_STRING  0x00040004u
#define LT_VB_ROMHDR_BIOS_SEGMENT_ADDRESS 0x00020008u
#define LT_VB_ROMHDR_PROTECTEDMODEOFFSET 0x0002000Au
#define LT_VB_ROMHDR_CONFIGFILENAMEOFFSET 0x0002000Cu
#define LT_VB_ROMHDR_CRC_BLOCK_OFFSET  0x0002000Eu
#define LT_VB_ROMHDR_VBIOS_BOOTUPMESSAGEOFFSET 0x00020010u
#define LT_VB_ROMHDR_INT10_OFFSET      0x00020012u
#define LT_VB_ROMHDR_PCIBUSDEVINITCODE 0x00020014u
#define LT_VB_ROMHDR_IOBASEADDRESS     0x00020016u
#define LT_VB_ROMHDR_SUBSYSTEM_VENDOR_ID 0x00020018u
#define LT_VB_ROMHDR_SUBSYSTEM_ID      0x0002001Au
#define LT_VB_ROMHDR_PCI_INFO_OFFSET   0x0002001Cu
#define LT_VB_ROMHDR_MASTERHWFUNCTION_OFFSET 0x0002001Eu
#define LT_VB_ROMHDR_MASTERDATATABLE_OFFSET 0x00020020u
#define LT_VB_ROMHDR_RESERVED          0x00020022u
#define LT_VB_ROMHDR_PSPDIRTABLEOFFSET 0x00040024u
#define LT_VB_FWINFO_FIRMWARE_REVISION 0x00040004u
#define LT_VB_FWINFO_BOOTUP_SCLK_IN10KHZ 0x00040008u
#define LT_VB_FWINFO_BOOTUP_MCLK_IN10KHZ 0x0004000Cu
#define LT_VB_FWINFO_FIRMWARE_CAPABILITY 0x00040010u
#define LT_VB_FWINFO_MAIN_CALL_PARSER_ENTRY 0x00040014u
#define LT_VB_FWINFO_BIOS_SCRATCH_REG_STARTADDR 0x00040018u
#define LT_VB_FWINFO_BOOTUP_VDDC_MV    0x0002001Cu
#define LT_VB_FWINFO_BOOTUP_VDDCI_MV   0x0002001Eu
#define LT_VB_FWINFO_BOOTUP_MVDDC_MV   0x00020020u
#define LT_VB_FWINFO_BOOTUP_VDDGFX_MV  0x00020022u
#define LT_VB_FWINFO_MEM_MODULE_ID     0x00010024u
#define LT_VB_FWINFO_COOLINGSOLUTION_ID 0x00010025u
#define LT_VB_FWINFO_MC_BASEADDR_HIGH  0x00040028u
#define LT_VB_FWINFO_MC_BASEADDR_LOW   0x0004002Cu

#define LT_VB_ROM_MAGIC                0x0000AA55u
#define LT_VB_PCIR_MAGIC               0x52494350u
#define LT_VB_PCIR_LAST                0x00000080u
#define LT_VB_MIN_SIZE                 0x00000049u
#define LT_VB_BLOCK                    0x00000200u
#define LT_VB_SLOT_BASE                0x00000004u
#define LT_VB_SLOT_WIDTH               0x00000002u
#define LT_VB_DATA_FWI_PTR             0x0000000Cu
#define LT_VB_DATA_IIO_PTR             0x00000032u
#define LT_VB_IIO_NOP                  0x00000000u
#define LT_VB_IIO_START                0x00000001u
#define LT_VB_PN_MAX                   0x0000002Bu
#define LT_VB_ASIC_INIT_DONE           0x00000200u
#define LT_VB_SCRATCH_ASIC             0x00000007u
#define LT_VB_FW_POSTED                0x00000001u
#define LT_VB_ROMHDR_FREV              0x00000002u
#define LT_VB_ROMHDR_CREV              0x00000002u

#define LT_VB_D_UTILITYPIPELINE            0u
#define LT_VB_D_MULTIMEDIA_INFO            1u
#define LT_VB_D_SMC_DPM_INFO               2u
#define LT_VB_D_SW_DATATABLE3              3u
#define LT_VB_D_FIRMWAREINFO               4u
#define LT_VB_D_SW_DATATABLE5              5u
#define LT_VB_D_LCD_INFO                   6u
#define LT_VB_D_SW_DATATABLE7              7u
#define LT_VB_D_SMU_INFO                   8u
#define LT_VB_D_SW_DATATABLE9              9u
#define LT_VB_D_SW_DATATABLE10            10u
#define LT_VB_D_VRAM_USAGEBYFIRMWARE      11u
#define LT_VB_D_GPIO_PIN_LUT              12u
#define LT_VB_D_SW_DATATABLE13            13u
#define LT_VB_D_GFX_INFO                  14u
#define LT_VB_D_POWERPLAYINFO             15u
#define LT_VB_D_SW_DATATABLE16            16u
#define LT_VB_D_SW_DATATABLE17            17u
#define LT_VB_D_SW_DATATABLE18            18u
#define LT_VB_D_SW_DATATABLE19            19u
#define LT_VB_D_SW_DATATABLE20            20u
#define LT_VB_D_SW_DATATABLE21            21u
#define LT_VB_D_DISPLAYOBJECTINFO         22u
#define LT_VB_D_INDIRECTIOACCESS          23u
#define LT_VB_D_UMC_INFO                  24u
#define LT_VB_D_SW_DATATABLE25            25u
#define LT_VB_D_SW_DATATABLE26            26u
#define LT_VB_D_DCE_INFO                  27u
#define LT_VB_D_VRAM_INFO                 28u
#define LT_VB_D_SW_DATATABLE29            29u
#define LT_VB_D_INTEGRATEDSYSTEMINFO      30u
#define LT_VB_D_ASIC_PROFILING_INFO       31u
#define LT_VB_D_VOLTAGEOBJECT_INFO        32u
#define LT_VB_D_SW_DATATABLE33            33u
#define LT_VB_D_SW_DATATABLE34            34u

#define LT_VB_C_ASIC_INIT                  0u
#define LT_VB_C_CMD_FUNCTION1              1u
#define LT_VB_C_CMD_FUNCTION2              2u
#define LT_VB_C_CMD_FUNCTION3              3u
#define LT_VB_C_DIGXENCODERCONTROL         4u
#define LT_VB_C_CMD_FUNCTION5              5u
#define LT_VB_C_CMD_FUNCTION6              6u
#define LT_VB_C_CMD_FUNCTION7              7u
#define LT_VB_C_CMD_FUNCTION8              8u
#define LT_VB_C_CMD_FUNCTION9              9u
#define LT_VB_C_SETENGINECLOCK            10u
#define LT_VB_C_SETMEMORYCLOCK            11u
#define LT_VB_C_SETPIXELCLOCK             12u
#define LT_VB_C_ENABLEDISPPOWERGATING     13u
#define LT_VB_C_CMD_FUNCTION14            14u
#define LT_VB_C_CMD_FUNCTION15            15u
#define LT_VB_C_CMD_FUNCTION16            16u
#define LT_VB_C_CMD_FUNCTION17            17u
#define LT_VB_C_CMD_FUNCTION18            18u
#define LT_VB_C_CMD_FUNCTION19            19u
#define LT_VB_C_CMD_FUNCTION20            20u
#define LT_VB_C_CMD_FUNCTION21            21u
#define LT_VB_C_CMD_FUNCTION22            22u
#define LT_VB_C_CMD_FUNCTION23            23u
#define LT_VB_C_CMD_FUNCTION24            24u
#define LT_VB_C_CMD_FUNCTION25            25u
#define LT_VB_C_CMD_FUNCTION26            26u
#define LT_VB_C_CMD_FUNCTION27            27u
#define LT_VB_C_CMD_FUNCTION28            28u
#define LT_VB_C_CMD_FUNCTION29            29u
#define LT_VB_C_CMD_FUNCTION30            30u
#define LT_VB_C_CMD_FUNCTION31            31u
#define LT_VB_C_CMD_FUNCTION32            32u
#define LT_VB_C_CMD_FUNCTION33            33u
#define LT_VB_C_BLANKCRTC                 34u
#define LT_VB_C_ENABLECRTC                35u
#define LT_VB_C_CMD_FUNCTION36            36u
#define LT_VB_C_CMD_FUNCTION37            37u
#define LT_VB_C_CMD_FUNCTION38            38u
#define LT_VB_C_CMD_FUNCTION39            39u
#define LT_VB_C_CMD_FUNCTION40            40u
#define LT_VB_C_GETSMUCLOCKINFO           41u
#define LT_VB_C_SELECTCRTC_SOURCE         42u
#define LT_VB_C_CMD_FUNCTION43            43u
#define LT_VB_C_CMD_FUNCTION44            44u
#define LT_VB_C_CMD_FUNCTION45            45u
#define LT_VB_C_SETDCECLOCK               46u
#define LT_VB_C_GETMEMORYCLOCK            47u
#define LT_VB_C_GETENGINECLOCK            48u
#define LT_VB_C_SETCRTC_USINGDTDTIMING    49u
#define LT_VB_C_EXTERNALENCODERCONTROL    50u
#define LT_VB_C_CMD_FUNCTION51            51u
#define LT_VB_C_CMD_FUNCTION52            52u
#define LT_VB_C_CMD_FUNCTION53            53u
#define LT_VB_C_PROCESSI2CCHANNELTRANSACTION    54u
#define LT_VB_C_CMD_FUNCTION55            55u
#define LT_VB_C_CMD_FUNCTION56            56u
#define LT_VB_C_CMD_FUNCTION57            57u
#define LT_VB_C_CMD_FUNCTION58            58u
#define LT_VB_C_CMD_FUNCTION59            59u
#define LT_VB_C_COMPUTEGPUCLOCKPARAM      60u
#define LT_VB_C_CMD_FUNCTION61            61u
#define LT_VB_C_CMD_FUNCTION62            62u
#define LT_VB_C_DYNAMICMEMORYSETTINGS     63u
#define LT_VB_C_MEMORYTRAINING            64u
#define LT_VB_C_CMD_FUNCTION65            65u
#define LT_VB_C_CMD_FUNCTION66            66u
#define LT_VB_C_SETVOLTAGE                67u
#define LT_VB_C_CMD_FUNCTION68            68u
#define LT_VB_C_READEFUSEVALUE            69u
#define LT_VB_C_CMD_FUNCTION70            70u
#define LT_VB_C_CMD_FUNCTION71            71u
#define LT_VB_C_CMD_FUNCTION72            72u
#define LT_VB_C_CMD_FUNCTION73            73u
#define LT_VB_C_CMD_FUNCTION74            74u
#define LT_VB_C_CMD_FUNCTION75            75u
#define LT_VB_C_DIG1TRANSMITTERCONTROL    76u
#define LT_VB_C_CMD_FUNCTION77            77u
#define LT_VB_C_PROCESSAUXCHANNELTRANSACTION    78u
#define LT_VB_C_CMD_FUNCTION79            79u
#define LT_VB_C_GETVOLTAGEINFO            80u

#define LT_VB_NDATA                   35u
#define LT_VB_NCMD                    81u

#define LT_VB_ZERO    0u
#define LT_VB_CARRY   1u
#define LT_VB_REFUSE  2u

typedef struct {
    const char *name;
    const char *want;
    uint16_t    why;
    uint8_t     disp;
    uint8_t     frev;
    uint8_t     crev;
    uint8_t     pad;
} lt_vbs_t;

extern const lt_vbs_t     lt_vb_data[];
extern const lt_vbs_t     lt_vb_cmd[];
extern const uint8_t      lt_vb_lit[];
extern const uint32_t     lt_vb_litn;
extern const char *const  lt_vb_src;

#endif
