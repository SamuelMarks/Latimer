# hdp 6.0.0 registers the model names, offsets and fields read out of
# the kernel's own asic_reg headers by gen/mkreg.py. Kind s carries
# semantics, p is plain storage, w refuses by name.

isa     reg
format  reg
source  linux-hdp_6_0_0_offset.h+hdp_6_0_0_sh_mask.h@7d0a66e4bb9081d75c82ec4957c50034cb0ea449

block   hdp 6 0 0

reg     HDP_CLK_CNTL                                         0 0x00d8 p 0x00000000
reg     HDP_MEM_POWER_CTRL                                   0 0x00d4 p 0x00000000
reg     HDP_HOST_PATH_CNTL                                   0 0x00cc p 0x00000000
reg     HDP_MISC_CNTL                                        0 0x00d3 p 0x00000000

bits    HDP_CLK_CNTL                                         REG_CLK_ENABLE_COUNT                      0  4
bits    HDP_CLK_CNTL                                         ATOMIC_MEM_CLK_SOFT_OVERRIDE             26  1
bits    HDP_CLK_CNTL                                         RC_MEM_CLK_SOFT_OVERRIDE                 27  1
bits    HDP_CLK_CNTL                                         DBUS_CLK_SOFT_OVERRIDE                   28  1
bits    HDP_CLK_CNTL                                         DYN_CLK_SOFT_OVERRIDE                    29  1
bits    HDP_CLK_CNTL                                         XDP_REG_CLK_SOFT_OVERRIDE                30  1
bits    HDP_CLK_CNTL                                         HDP_REG_CLK_SOFT_OVERRIDE                31  1
bits    HDP_MEM_POWER_CTRL                                   ATOMIC_MEM_POWER_CTRL_EN                  0  1
bits    HDP_MEM_POWER_CTRL                                   ATOMIC_MEM_POWER_LS_EN                    1  1
bits    HDP_MEM_POWER_CTRL                                   ATOMIC_MEM_POWER_DS_EN                    2  1
bits    HDP_MEM_POWER_CTRL                                   ATOMIC_MEM_POWER_SD_EN                    3  1
bits    HDP_MEM_POWER_CTRL                                   ATOMIC_MEM_IDLE_HYSTERESIS                4  3
bits    HDP_MEM_POWER_CTRL                                   ATOMIC_MEM_POWER_UP_RECOVER_DELAY         8  6
bits    HDP_MEM_POWER_CTRL                                   ATOMIC_MEM_POWER_DOWN_ENTER_DELAY        14  2
bits    HDP_MEM_POWER_CTRL                                   RC_MEM_POWER_CTRL_EN                     16  1
bits    HDP_MEM_POWER_CTRL                                   RC_MEM_POWER_LS_EN                       17  1
bits    HDP_MEM_POWER_CTRL                                   RC_MEM_POWER_DS_EN                       18  1
bits    HDP_MEM_POWER_CTRL                                   RC_MEM_POWER_SD_EN                       19  1
bits    HDP_MEM_POWER_CTRL                                   RC_MEM_IDLE_HYSTERESIS                   20  3
bits    HDP_MEM_POWER_CTRL                                   RC_MEM_POWER_UP_RECOVER_DELAY            24  6
bits    HDP_MEM_POWER_CTRL                                   RC_MEM_POWER_DOWN_ENTER_DELAY            30  2
bits    HDP_HOST_PATH_CNTL                                   WR_STALL_TIMER                            9  2
bits    HDP_HOST_PATH_CNTL                                   RD_STALL_TIMER                           11  2
bits    HDP_HOST_PATH_CNTL                                   WRITE_COMBINE_TIMER_PRELOAD_CFG          18  1
bits    HDP_HOST_PATH_CNTL                                   WRITE_COMBINE_TIMER                      19  2
bits    HDP_HOST_PATH_CNTL                                   WRITE_COMBINE_EN                         21  1
bits    HDP_HOST_PATH_CNTL                                   WRITE_COMBINE_64B_EN                     22  1
bits    HDP_HOST_PATH_CNTL                                   ALL_SURFACES_DIS                         29  1
bits    HDP_MISC_CNTL                                        IDLE_HYSTERESIS_CNTL                      2  2
bits    HDP_MISC_CNTL                                        OUTSTANDING_WRITE_COUNT_1024              5  1
bits    HDP_MISC_CNTL                                        MMHUB_EARLY_WRACK_ENABLE                  8  1
bits    HDP_MISC_CNTL                                        SIMULTANEOUS_READS_WRITES                11  1
bits    HDP_MISC_CNTL                                        READ_BUFFER_WATERMARK                    14  2
bits    HDP_MISC_CNTL                                        NACK_ENABLE                              19  1
bits    HDP_MISC_CNTL                                        ATOMIC_NACK_ENABLE                       20  1
bits    HDP_MISC_CNTL                                        FED_ENABLE                               21  1
bits    HDP_MISC_CNTL                                        ATOMIC_FED_ENABLE                        22  1
bits    HDP_MISC_CNTL                                        MMHUB_WRBURST_ENABLE                     24  1
bits    HDP_MISC_CNTL                                        MMHUB_WRBURST_SIZE                       30  1
