# ih 6.0.0 registers the model names, offsets and fields read out of
# the kernel's own asic_reg headers by gen/mkreg.py. Kind s carries
# semantics, p is plain storage, w refuses by name.

isa     reg
format  reg
source  linux-osssys_6_0_0_offset.h+osssys_6_0_0_sh_mask.h@7d0a66e4bb9081d75c82ec4957c50034cb0ea449

block   ih 6 0 0

reg     IH_VMID_0_LUT                                        0 0x0000 s 0x00000000
reg     IH_VMID_1_LUT                                        0 0x0001 s 0x00000000
reg     IH_VMID_2_LUT                                        0 0x0002 s 0x00000000
reg     IH_VMID_3_LUT                                        0 0x0003 s 0x00000000
reg     IH_VMID_4_LUT                                        0 0x0004 s 0x00000000
reg     IH_VMID_5_LUT                                        0 0x0005 s 0x00000000
reg     IH_VMID_6_LUT                                        0 0x0006 s 0x00000000
reg     IH_VMID_7_LUT                                        0 0x0007 s 0x00000000
reg     IH_VMID_8_LUT                                        0 0x0008 s 0x00000000
reg     IH_VMID_9_LUT                                        0 0x0009 s 0x00000000
reg     IH_VMID_10_LUT                                       0 0x000a s 0x00000000
reg     IH_VMID_11_LUT                                       0 0x000b s 0x00000000
reg     IH_VMID_12_LUT                                       0 0x000c s 0x00000000
reg     IH_VMID_13_LUT                                       0 0x000d s 0x00000000
reg     IH_VMID_14_LUT                                       0 0x000e s 0x00000000
reg     IH_VMID_15_LUT                                       0 0x000f s 0x00000000
reg     IH_VMID_0_LUT_MM                                     0 0x0010 p 0x00000000
reg     IH_VMID_1_LUT_MM                                     0 0x0011 p 0x00000000
reg     IH_VMID_2_LUT_MM                                     0 0x0012 p 0x00000000
reg     IH_VMID_3_LUT_MM                                     0 0x0013 p 0x00000000
reg     IH_VMID_4_LUT_MM                                     0 0x0014 p 0x00000000
reg     IH_VMID_5_LUT_MM                                     0 0x0015 p 0x00000000
reg     IH_VMID_6_LUT_MM                                     0 0x0016 p 0x00000000
reg     IH_VMID_7_LUT_MM                                     0 0x0017 p 0x00000000
reg     IH_VMID_8_LUT_MM                                     0 0x0018 p 0x00000000
reg     IH_VMID_9_LUT_MM                                     0 0x0019 p 0x00000000
reg     IH_VMID_10_LUT_MM                                    0 0x001a p 0x00000000
reg     IH_VMID_11_LUT_MM                                    0 0x001b p 0x00000000
reg     IH_VMID_12_LUT_MM                                    0 0x001c p 0x00000000
reg     IH_VMID_13_LUT_MM                                    0 0x001d p 0x00000000
reg     IH_VMID_14_LUT_MM                                    0 0x001e p 0x00000000
reg     IH_VMID_15_LUT_MM                                    0 0x001f p 0x00000000
reg     IH_RB_BASE                                           0 0x0081 s 0x00000000
reg     IH_RB_BASE_HI                                        0 0x0082 s 0x00000000
reg     IH_RB_CNTL                                           0 0x0080 s 0x00000000
reg     IH_RB_RPTR                                           0 0x0083 s 0x00000000
reg     IH_RB_WPTR                                           0 0x0084 s 0x00000000
reg     IH_RB_WPTR_ADDR_LO                                   0 0x0086 s 0x00000000
reg     IH_RB_WPTR_ADDR_HI                                   0 0x0085 s 0x00000000
reg     IH_DOORBELL_RPTR                                     0 0x0087 s 0x00000000
reg     IH_RB_BASE_RING1                                     0 0x008d p 0x00000000
reg     IH_RB_BASE_HI_RING1                                  0 0x008e p 0x00000000
reg     IH_RB_CNTL_RING1                                     0 0x008c p 0x00000000
reg     IH_RB_RPTR_RING1                                     0 0x008f p 0x00000000
reg     IH_RB_WPTR_RING1                                     0 0x0090 p 0x00000000
reg     IH_DOORBELL_RPTR_RING1                               0 0x0093 p 0x00000000
reg     IH_CHICKEN                                           0 0x018d p 0x00000000
reg     IH_CLK_CTRL                                          0 0x00db p 0x00000000
reg     IH_CNTL2                                             0 0x00c1 p 0x00000000
reg     IH_INT_FLOOD_CNTL                                    0 0x00d5 p 0x00000000
reg     IH_MEM_POWER_CTRL                                    0 0x00e9 p 0x00000000
reg     IH_MSI_STORM_CTRL                                    0 0x00f1 p 0x00000000
reg     IH_RING1_CLIENT_CFG_INDEX                            0 0x0185 p 0x00000000
reg     IH_RING1_CLIENT_CFG_DATA                             0 0x0186 p 0x00000000
reg     IH_STORM_CLIENT_LIST_CNTL                            0 0x00da p 0x00000000

bits    IH_VMID_0_LUT                                        PASID                                     0 16
bits    IH_VMID_1_LUT                                        PASID                                     0 16
bits    IH_VMID_2_LUT                                        PASID                                     0 16
bits    IH_VMID_3_LUT                                        PASID                                     0 16
bits    IH_VMID_4_LUT                                        PASID                                     0 16
bits    IH_VMID_5_LUT                                        PASID                                     0 16
bits    IH_VMID_6_LUT                                        PASID                                     0 16
bits    IH_VMID_7_LUT                                        PASID                                     0 16
bits    IH_VMID_8_LUT                                        PASID                                     0 16
bits    IH_VMID_9_LUT                                        PASID                                     0 16
bits    IH_VMID_10_LUT                                       PASID                                     0 16
bits    IH_VMID_11_LUT                                       PASID                                     0 16
bits    IH_VMID_12_LUT                                       PASID                                     0 16
bits    IH_VMID_13_LUT                                       PASID                                     0 16
bits    IH_VMID_14_LUT                                       PASID                                     0 16
bits    IH_VMID_15_LUT                                       PASID                                     0 16
bits    IH_VMID_0_LUT_MM                                     PASID                                     0 16
bits    IH_VMID_1_LUT_MM                                     PASID                                     0 16
bits    IH_VMID_2_LUT_MM                                     PASID                                     0 16
bits    IH_VMID_3_LUT_MM                                     PASID                                     0 16
bits    IH_VMID_4_LUT_MM                                     PASID                                     0 16
bits    IH_VMID_5_LUT_MM                                     PASID                                     0 16
bits    IH_VMID_6_LUT_MM                                     PASID                                     0 16
bits    IH_VMID_7_LUT_MM                                     PASID                                     0 16
bits    IH_VMID_8_LUT_MM                                     PASID                                     0 16
bits    IH_VMID_9_LUT_MM                                     PASID                                     0 16
bits    IH_VMID_10_LUT_MM                                    PASID                                     0 16
bits    IH_VMID_11_LUT_MM                                    PASID                                     0 16
bits    IH_VMID_12_LUT_MM                                    PASID                                     0 16
bits    IH_VMID_13_LUT_MM                                    PASID                                     0 16
bits    IH_VMID_14_LUT_MM                                    PASID                                     0 16
bits    IH_VMID_15_LUT_MM                                    PASID                                     0 16
bits    IH_RB_BASE                                           ADDR                                      0 32
bits    IH_RB_BASE_HI                                        ADDR                                      0  8
bits    IH_RB_CNTL                                           RB_ENABLE                                 0  1
bits    IH_RB_CNTL                                           RB_SIZE                                   1  5
bits    IH_RB_CNTL                                           WPTR_WRITEBACK_ENABLE                     8  1
bits    IH_RB_CNTL                                           RB_FULL_DRAIN_ENABLE                      9  1
bits    IH_RB_CNTL                                           FULL_DRAIN_CLEAR                         10  1
bits    IH_RB_CNTL                                           PAGE_RB_CLEAR                            11  1
bits    IH_RB_CNTL                                           RB_USED_INT_THRESHOLD                    12  4
bits    IH_RB_CNTL                                           WPTR_OVERFLOW_ENABLE                     16  1
bits    IH_RB_CNTL                                           ENABLE_INTR                              17  1
bits    IH_RB_CNTL                                           MC_SWAP                                  18  2
bits    IH_RB_CNTL                                           MC_SNOOP                                 20  1
bits    IH_RB_CNTL                                           RPTR_REARM                               21  1
bits    IH_RB_CNTL                                           MC_RO                                    22  1
bits    IH_RB_CNTL                                           MC_VMID                                  24  4
bits    IH_RB_CNTL                                           MC_SPACE                                 28  3
bits    IH_RB_CNTL                                           WPTR_OVERFLOW_CLEAR                      31  1
bits    IH_RB_RPTR                                           OFFSET                                    2 16
bits    IH_RB_WPTR                                           RB_OVERFLOW                               0  1
bits    IH_RB_WPTR                                           OFFSET                                    2 16
bits    IH_RB_WPTR                                           RB_LEFT_NONE                             18  1
bits    IH_RB_WPTR                                           RB_MAY_OVERFLOW                          19  1
bits    IH_RB_WPTR_ADDR_LO                                   ADDR                                      2 30
bits    IH_RB_WPTR_ADDR_HI                                   ADDR                                      0 16
bits    IH_DOORBELL_RPTR                                     OFFSET                                    0 26
bits    IH_DOORBELL_RPTR                                     ENABLE                                   28  1
bits    IH_RB_BASE_RING1                                     ADDR                                      0 32
bits    IH_RB_BASE_HI_RING1                                  ADDR                                      0  8
bits    IH_RB_CNTL_RING1                                     RB_ENABLE                                 0  1
bits    IH_RB_CNTL_RING1                                     RB_SIZE                                   1  5
bits    IH_RB_CNTL_RING1                                     RB_FULL_DRAIN_ENABLE                      9  1
bits    IH_RB_CNTL_RING1                                     FULL_DRAIN_CLEAR                         10  1
bits    IH_RB_CNTL_RING1                                     PAGE_RB_CLEAR                            11  1
bits    IH_RB_CNTL_RING1                                     RB_USED_INT_THRESHOLD                    12  4
bits    IH_RB_CNTL_RING1                                     WPTR_OVERFLOW_ENABLE                     16  1
bits    IH_RB_CNTL_RING1                                     MC_SWAP                                  18  2
bits    IH_RB_CNTL_RING1                                     MC_SNOOP                                 20  1
bits    IH_RB_CNTL_RING1                                     MC_RO                                    22  1
bits    IH_RB_CNTL_RING1                                     MC_VMID                                  24  4
bits    IH_RB_CNTL_RING1                                     MC_SPACE                                 28  3
bits    IH_RB_CNTL_RING1                                     WPTR_OVERFLOW_CLEAR                      31  1
bits    IH_RB_RPTR_RING1                                     OFFSET                                    2 16
bits    IH_RB_WPTR_RING1                                     RB_OVERFLOW                               0  1
bits    IH_RB_WPTR_RING1                                     OFFSET                                    2 16
bits    IH_RB_WPTR_RING1                                     RB_LEFT_NONE                             18  1
bits    IH_RB_WPTR_RING1                                     RB_MAY_OVERFLOW                          19  1
bits    IH_DOORBELL_RPTR_RING1                               OFFSET                                    0 26
bits    IH_DOORBELL_RPTR_RING1                               ENABLE                                   28  1
bits    IH_CHICKEN                                           CROSS_TRIGGER_ENABLE                      2  1
bits    IH_CHICKEN                                           MC_SPACE_FBPA_ENABLE                      3  1
bits    IH_CHICKEN                                           MC_SPACE_GPA_ENABLE                       4  1
bits    IH_CLK_CTRL                                          IH_PASID_LUT_MEM_CLK_SOFT_OVERRIDE       23  1
bits    IH_CLK_CTRL                                          MSI_STORM_COUNTER_CLK_SOFT_OVERRIDE      24  1
bits    IH_CLK_CTRL                                          IH_RETRY_INT_CAM_MEM_CLK_SOFT_OVERRIDE   25  1
bits    IH_CLK_CTRL                                          IH_BUFFER_MEM_CLK_SOFT_OVERRIDE          26  1
bits    IH_CLK_CTRL                                          DBUS_MUX_CLK_SOFT_OVERRIDE               27  1
bits    IH_CLK_CTRL                                          OSSSYS_SHARE_CLK_SOFT_OVERRIDE           28  1
bits    IH_CLK_CTRL                                          LIMIT_SMN_CLK_SOFT_OVERRIDE              29  1
bits    IH_CLK_CTRL                                          DYN_CLK_SOFT_OVERRIDE                    30  1
bits    IH_CLK_CTRL                                          REG_CLK_SOFT_OVERRIDE                    31  1
bits    IH_CNTL2                                             SELF_IV_FORCE_WPTR_UPDATE_TIMEOUT         0  5
bits    IH_CNTL2                                             SELF_IV_FORCE_WPTR_UPDATE_ENABLE          8  1
bits    IH_INT_FLOOD_CNTL                                    HIGHWATER                                 0  3
bits    IH_INT_FLOOD_CNTL                                    FLOOD_CNTL_ENABLE                         3  1
bits    IH_INT_FLOOD_CNTL                                    CLEAR_INT_FLOOD_STATUS                    4  1
bits    IH_MEM_POWER_CTRL                                    IH_BUFFER_MEM_POWER_CTRL_EN               0  1
bits    IH_MEM_POWER_CTRL                                    IH_BUFFER_MEM_POWER_LS_EN                 1  1
bits    IH_MEM_POWER_CTRL                                    IH_BUFFER_MEM_POWER_DS_EN                 2  1
bits    IH_MEM_POWER_CTRL                                    IH_BUFFER_MEM_POWER_SD_EN                 3  1
bits    IH_MEM_POWER_CTRL                                    IH_BUFFER_MEM_IDLE_HYSTERESIS             4  3
bits    IH_MEM_POWER_CTRL                                    IH_BUFFER_MEM_POWER_UP_RECOVER_DELAY      8  6
bits    IH_MEM_POWER_CTRL                                    IH_BUFFER_MEM_POWER_DOWN_ENTER_DELAY     14  2
bits    IH_MEM_POWER_CTRL                                    IH_RETRY_INT_CAM_MEM_POWER_CTRL_EN       16  1
bits    IH_MEM_POWER_CTRL                                    IH_RETRY_INT_CAM_MEM_POWER_LS_EN         17  1
bits    IH_MEM_POWER_CTRL                                    IH_RETRY_INT_CAM_MEM_POWER_DS_EN         18  1
bits    IH_MEM_POWER_CTRL                                    IH_RETRY_INT_CAM_MEM_POWER_SD_EN         19  1
bits    IH_MEM_POWER_CTRL                                    IH_RETRY_INT_CAM_MEM_IDLE_HYSTERESIS     20  3
bits    IH_MEM_POWER_CTRL                                    IH_RETRY_INT_CAM_MEM_POWER_UP_RECOVER_DELAY 24  6
bits    IH_MEM_POWER_CTRL                                    IH_RETRY_INT_CAM_MEM_POWER_DOWN_ENTER_DELAY 30  2
bits    IH_MSI_STORM_CTRL                                    DELAY                                     0 12
bits    IH_RING1_CLIENT_CFG_INDEX                            INDEX                                     0  3
bits    IH_RING1_CLIENT_CFG_DATA                             CLIENT_ID                                 0  8
bits    IH_RING1_CLIENT_CFG_DATA                             SOURCE_ID                                 8  8
bits    IH_RING1_CLIENT_CFG_DATA                             SOURCE_ID_MATCH_ENABLE                   16  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT1_IS_STORM_CLIENT                   1  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT2_IS_STORM_CLIENT                   2  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT3_IS_STORM_CLIENT                   3  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT4_IS_STORM_CLIENT                   4  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT5_IS_STORM_CLIENT                   5  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT6_IS_STORM_CLIENT                   6  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT7_IS_STORM_CLIENT                   7  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT8_IS_STORM_CLIENT                   8  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT9_IS_STORM_CLIENT                   9  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT10_IS_STORM_CLIENT                 10  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT11_IS_STORM_CLIENT                 11  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT12_IS_STORM_CLIENT                 12  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT13_IS_STORM_CLIENT                 13  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT14_IS_STORM_CLIENT                 14  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT15_IS_STORM_CLIENT                 15  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT16_IS_STORM_CLIENT                 16  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT17_IS_STORM_CLIENT                 17  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT18_IS_STORM_CLIENT                 18  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT19_IS_STORM_CLIENT                 19  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT20_IS_STORM_CLIENT                 20  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT21_IS_STORM_CLIENT                 21  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT22_IS_STORM_CLIENT                 22  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT23_IS_STORM_CLIENT                 23  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT24_IS_STORM_CLIENT                 24  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT25_IS_STORM_CLIENT                 25  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT26_IS_STORM_CLIENT                 26  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT27_IS_STORM_CLIENT                 27  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT28_IS_STORM_CLIENT                 28  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT29_IS_STORM_CLIENT                 29  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT30_IS_STORM_CLIENT                 30  1
bits    IH_STORM_CLIENT_LIST_CNTL                            CLIENT31_IS_STORM_CLIENT                 31  1
