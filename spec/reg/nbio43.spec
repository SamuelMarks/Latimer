# nbio 4.3.0 registers the model names, offsets and fields read out of
# the kernel's own asic_reg headers by gen/mkreg.py. Kind s carries
# semantics, p is plain storage, w refuses by name.

isa     reg
format  reg
source  linux-nbio_4_3_0_offset.h+nbio_4_3_0_sh_mask.h@7d0a66e4bb9081d75c82ec4957c50034cb0ea449

block   nbio 4 3 0

reg     BIF_BX_PF0_MM_INDEX                                  0 0x0000 s 0x00000000
reg     BIF_BX_PF0_MM_DATA                                   0 0x0001 s 0x00000000
reg     BIF_BX_PF0_MM_INDEX_HI                               0 0x0006 s 0x00000000
reg     BIF_BX_PF0_RSMU_INDEX                                1 0x0000 s 0x00000000
reg     BIF_BX_PF0_RSMU_DATA                                 1 0x0001 s 0x00000000
reg     RCC_DEV0_EPF0_RCC_CONFIG_MEMSIZE                     2 0x00c3 s 0x00000000
reg     RCC_STRAP0_RCC_DEV0_EPF0_STRAP0                      2 0x0016 s 0x00000000
reg     RCC_DEV0_EPF0_RCC_DOORBELL_APER_EN                   2 0x00c0 p 0x00000000
reg     BIF_BX0_BIF_FB_EN                                    2 0x0100 p 0x00000000
reg     BIF_BX0_BIF_DOORBELL_INT_CNTL                        2 0x00fe p 0x00000000
reg     BIF_BX0_INTERRUPT_CNTL                               2 0x00f1 p 0x00000000
reg     BIF_BX0_INTERRUPT_CNTL2                              2 0x00f2 p 0x00000000
reg     BIF_BX0_REMAP_HDP_MEM_FLUSH_CNTL                     2 0x012d p 0x00000000
reg     BIF_BX0_REMAP_HDP_REG_FLUSH_CNTL                     2 0x012e p 0x00000000
reg     BIF_BX_DEV0_EPF0_VF0_HDP_MEM_COHERENCY_FLUSH_CNTL    2 0x00f7 p 0x00000000
reg     BIF_BX_PF0_DOORBELL_SELFRING_GPA_APER_BASE_HIGH      2 0x00f3 p 0x00000000
reg     BIF_BX_PF0_DOORBELL_SELFRING_GPA_APER_BASE_LOW       2 0x00f4 p 0x00000000
reg     BIF_BX_PF0_DOORBELL_SELFRING_GPA_APER_CNTL           2 0x00f5 p 0x00000000
reg     BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         2 0x0106 s 0x00000000
reg     BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        2 0x0107 s 0x00000000
reg     RCC_DEV0_EPF2_STRAP2                                 5 0xd102 p 0x00000000
reg     REGS_ROM_OFFSET_CTRL                                 5 0xcc23 p 0x00000000
reg     BIF_BX0_BIOS_SCRATCH_0                               1 0x0038 p 0x00000000
reg     BIF_BX0_BIOS_SCRATCH_1                               1 0x0039 p 0x00000000
reg     BIF_BX0_BIOS_SCRATCH_2                               1 0x003a p 0x00000000
reg     BIF_BX0_BIOS_SCRATCH_3                               1 0x003b p 0x00000000
reg     BIF_BX0_BIOS_SCRATCH_4                               1 0x003c p 0x00000000
reg     BIF_BX0_BIOS_SCRATCH_5                               1 0x003d p 0x00000000
reg     BIF_BX0_BIOS_SCRATCH_6                               1 0x003e p 0x00000000
reg     BIF_BX0_BIOS_SCRATCH_7                               1 0x003f p 0x00000000
reg     BIF_BX0_BIOS_SCRATCH_8                               1 0x0040 p 0x00000000
reg     BIF_BX0_BIOS_SCRATCH_9                               1 0x0041 p 0x00000000
reg     BIF_BX0_BIOS_SCRATCH_10                              1 0x0042 p 0x00000000
reg     BIF_BX0_BIOS_SCRATCH_11                              1 0x0043 p 0x00000000
reg     BIF_BX0_BIOS_SCRATCH_12                              1 0x0044 p 0x00000000
reg     BIF_BX0_BIOS_SCRATCH_13                              1 0x0045 p 0x00000000
reg     BIF_BX0_BIOS_SCRATCH_14                              1 0x0046 p 0x00000000
reg     BIF_BX0_BIOS_SCRATCH_15                              1 0x0047 p 0x00000000
reg     S2A_DOORBELL_ENTRY_0_CTRL                            3 0x4f7640 p 0x00000000
reg     S2A_DOORBELL_ENTRY_1_CTRL                            3 0x4f7641 p 0x00000000
reg     S2A_DOORBELL_ENTRY_2_CTRL                            3 0x4f7642 p 0x00000000
reg     S2A_DOORBELL_ENTRY_3_CTRL                            3 0x4f7643 p 0x00000000
reg     S2A_DOORBELL_ENTRY_4_CTRL                            3 0x4f7644 p 0x00000000
reg     S2A_DOORBELL_ENTRY_5_CTRL                            3 0x4f7645 p 0x00000000
reg     BIF_CFG_DEV0_EPF0_DEVICE_CNTL2                       5 0x10023 w 0x00000000
reg     BIF_CFG_DEV0_EPF0_PCIE_LTR_CAP                       5 0x100c9 w 0x00000000
reg     CPM_CONTROL                                          5 0x28a0118 w 0x00000000
reg     PCIE_CNTL2                                           5 0x28a001c w 0x00000000
reg     PCIE_LC_CNTL                                         5 0x28900a0 w 0x00000000
reg     PCIE_LC_CNTL3                                        5 0x28900b5 w 0x00000000
reg     PCIE_LC_CNTL4                                        5 0x28900b6 w 0x00000000
reg     PCIE_LC_CNTL7                                        5 0x28900bc w 0x00000000
reg     PCIE_LC_RXRECOVER_RXSTANDBY_CNTL                     5 0x2890102 w 0x00000000
reg     PSWUSP0_PCIE_LC_CNTL2                                5 0x28900b1 w 0x00000000
reg     RCC_EP_DEV0_0_EP_PCIE_TX_LTR_CNTL                    2 0x0049 w 0x00000000
reg     RCC_STRAP0_RCC_BIF_STRAP2                            2 0x0002 w 0x00000000
reg     RCC_STRAP0_RCC_BIF_STRAP3                            2 0x0003 w 0x00000000
reg     RCC_STRAP0_RCC_BIF_STRAP5                            2 0x0005 w 0x00000000

bits    BIF_BX_PF0_MM_INDEX                                  MM_OFFSET                                 0 31
bits    BIF_BX_PF0_MM_INDEX                                  MM_APER                                  31  1
bits    BIF_BX_PF0_MM_DATA                                   MM_DATA                                   0 32
bits    BIF_BX_PF0_MM_INDEX_HI                               MM_OFFSET_HI                              0 32
bits    RCC_DEV0_EPF0_RCC_CONFIG_MEMSIZE                     CONFIG_MEMSIZE                            0 32
bits    RCC_STRAP0_RCC_DEV0_EPF0_STRAP0                      STRAP_DEVICE_ID_DEV0_F0                   0 16
bits    RCC_STRAP0_RCC_DEV0_EPF0_STRAP0                      STRAP_MAJOR_REV_ID_DEV0_F0               16  4
bits    RCC_STRAP0_RCC_DEV0_EPF0_STRAP0                      STRAP_MINOR_REV_ID_DEV0_F0               20  4
bits    RCC_STRAP0_RCC_DEV0_EPF0_STRAP0                      STRAP_ATI_REV_ID_DEV0_F0                 24  4
bits    RCC_STRAP0_RCC_DEV0_EPF0_STRAP0                      STRAP_FUNC_EN_DEV0_F0                    28  1
bits    RCC_STRAP0_RCC_DEV0_EPF0_STRAP0                      STRAP_LEGACY_DEVICE_TYPE_EN_DEV0_F0      29  1
bits    RCC_STRAP0_RCC_DEV0_EPF0_STRAP0                      STRAP_D1_SUPPORT_DEV0_F0                 30  1
bits    RCC_STRAP0_RCC_DEV0_EPF0_STRAP0                      STRAP_D2_SUPPORT_DEV0_F0                 31  1
bits    RCC_DEV0_EPF0_RCC_DOORBELL_APER_EN                   BIF_DOORBELL_APER_EN                      0  1
bits    BIF_BX0_BIF_FB_EN                                    FB_READ_EN                                0  1
bits    BIF_BX0_BIF_FB_EN                                    FB_WRITE_EN                               1  1
bits    BIF_BX0_BIF_DOORBELL_INT_CNTL                        DOORBELL_INTERRUPT_STATUS                 0  1
bits    BIF_BX0_BIF_DOORBELL_INT_CNTL                        RAS_CNTLR_INTERRUPT_STATUS                1  1
bits    BIF_BX0_BIF_DOORBELL_INT_CNTL                        RAS_ATHUB_ERR_EVENT_INTERRUPT_STATUS      2  1
bits    BIF_BX0_BIF_DOORBELL_INT_CNTL                        DOORBELL_INTERRUPT_CLEAR                 16  1
bits    BIF_BX0_BIF_DOORBELL_INT_CNTL                        RAS_CNTLR_INTERRUPT_CLEAR                17  1
bits    BIF_BX0_BIF_DOORBELL_INT_CNTL                        RAS_ATHUB_ERR_EVENT_INTERRUPT_CLEAR      18  1
bits    BIF_BX0_BIF_DOORBELL_INT_CNTL                        RAS_CNTLR_ERR_EVENT_INTERRUPT_ENABLE     23  1
bits    BIF_BX0_BIF_DOORBELL_INT_CNTL                        DOORBELL_INTERRUPT_DISABLE               24  1
bits    BIF_BX0_BIF_DOORBELL_INT_CNTL                        RAS_CNTLR_INTERRUPT_DISABLE              25  1
bits    BIF_BX0_BIF_DOORBELL_INT_CNTL                        RAS_ATHUB_ERR_EVENT_INTERRUPT_DISABLE    26  1
bits    BIF_BX0_BIF_DOORBELL_INT_CNTL                        SET_DB_INTR_STATUS_WHEN_RB_ENABLE        28  1
bits    BIF_BX0_BIF_DOORBELL_INT_CNTL                        SET_IOH_RAS_INTR_STATUS_WHEN_RB_ENABLE   29  1
bits    BIF_BX0_BIF_DOORBELL_INT_CNTL                        SET_ATH_RAS_INTR_STATUS_WHEN_RB_ENABLE   30  1
bits    BIF_BX0_BIF_DOORBELL_INT_CNTL                        TIMEOUT_ERR_EVENT_INTERRUPT_ENABLE       31  1
bits    BIF_BX0_INTERRUPT_CNTL                               IH_DUMMY_RD_OVERRIDE                      0  1
bits    BIF_BX0_INTERRUPT_CNTL                               IH_DUMMY_RD_EN                            1  1
bits    BIF_BX0_INTERRUPT_CNTL                               IH_REQ_NONSNOOP_EN                        3  1
bits    BIF_BX0_INTERRUPT_CNTL                               IH_INTR_DLY_CNTR                          4  4
bits    BIF_BX0_INTERRUPT_CNTL                               GEN_IH_INT_EN                             8  1
bits    BIF_BX0_INTERRUPT_CNTL                               BIF_RB_REQ_NONSNOOP_EN                   15  1
bits    BIF_BX0_INTERRUPT_CNTL                               DUMMYRD_BYPASS_IN_MSI_EN                 16  1
bits    BIF_BX0_INTERRUPT_CNTL                               ALWAYS_SEND_INTPKT_AFTER_DUMMYRD_DIS     17  1
bits    BIF_BX0_INTERRUPT_CNTL                               BIF_RB_REQ_RELAX_ORDER_EN                18  1
bits    BIF_BX0_INTERRUPT_CNTL2                              IH_DUMMY_RD_ADDR                          0 32
bits    BIF_BX0_REMAP_HDP_MEM_FLUSH_CNTL                     ADDRESS                                   2 17
bits    BIF_BX0_REMAP_HDP_REG_FLUSH_CNTL                     ADDRESS                                   2 17
bits    BIF_BX_DEV0_EPF0_VF0_HDP_MEM_COHERENCY_FLUSH_CNTL    HDP_MEM_FLUSH_ADDR                        0  1
bits    BIF_BX_PF0_DOORBELL_SELFRING_GPA_APER_BASE_HIGH      DOORBELL_SELFRING_GPA_APER_BASE_HIGH      0 32
bits    BIF_BX_PF0_DOORBELL_SELFRING_GPA_APER_BASE_LOW       DOORBELL_SELFRING_GPA_APER_BASE_LOW       0 32
bits    BIF_BX_PF0_DOORBELL_SELFRING_GPA_APER_CNTL           DOORBELL_SELFRING_GPA_APER_EN             0  1
bits    BIF_BX_PF0_DOORBELL_SELFRING_GPA_APER_CNTL           DOORBELL_SELFRING_GPA_APER_MODE           1  1
bits    BIF_BX_PF0_DOORBELL_SELFRING_GPA_APER_CNTL           DOORBELL_SELFRING_GPA_APER_SIZE           8 12
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         CP0                                       0  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         CP1                                       1  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         CP2                                       2  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         CP3                                       3  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         CP4                                       4  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         CP5                                       5  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         CP6                                       6  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         CP7                                       7  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         CP8                                       8  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         CP9                                       9  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         SDMA0                                    10  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         SDMA1                                    11  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG0                                12  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG1                                13  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG2                                14  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG3                                15  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG4                                16  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG5                                17  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG6                                18  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG7                                19  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG8                                20  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG9                                21  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG10                               22  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG11                               23  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG12                               24  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG13                               25  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG14                               26  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG15                               27  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG16                               28  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG17                               29  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG18                               30  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_REQ                         RSVD_ENG19                               31  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        CP0                                       0  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        CP1                                       1  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        CP2                                       2  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        CP3                                       3  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        CP4                                       4  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        CP5                                       5  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        CP6                                       6  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        CP7                                       7  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        CP8                                       8  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        CP9                                       9  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        SDMA0                                    10  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        SDMA1                                    11  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG0                                12  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG1                                13  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG2                                14  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG3                                15  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG4                                16  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG5                                17  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG6                                18  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG7                                19  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG8                                20  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG9                                21  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG10                               22  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG11                               23  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG12                               24  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG13                               25  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG14                               26  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG15                               27  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG16                               28  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG17                               29  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG18                               30  1
bits    BIF_BX_PF0_GPU_HDP_FLUSH_DONE                        RSVD_ENG19                               31  1
bits    RCC_DEV0_EPF2_STRAP2                                 STRAP_NO_SOFT_RESET_DEV0_F2               7  1
bits    RCC_DEV0_EPF2_STRAP2                                 STRAP_RESIZE_BAR_EN_DEV0_F2               8  1
bits    RCC_DEV0_EPF2_STRAP2                                 STRAP_MAX_PASID_WIDTH_DEV0_F2             9  5
bits    RCC_DEV0_EPF2_STRAP2                                 STRAP_MSI_PERVECTOR_MASK_CAP_DEV0_F2     14  1
bits    RCC_DEV0_EPF2_STRAP2                                 STRAP_AER_EN_DEV0_F2                     16  1
bits    RCC_DEV0_EPF2_STRAP2                                 STRAP_ACS_EN_DEV0_F2                     17  1
bits    RCC_DEV0_EPF2_STRAP2                                 STRAP_CPL_ABORT_ERR_EN_DEV0_F2           20  1
bits    RCC_DEV0_EPF2_STRAP2                                 STRAP_DPA_EN_DEV0_F2                     21  1
bits    RCC_DEV0_EPF2_STRAP2                                 STRAP_VC_EN_DEV0_F2                      23  1
bits    RCC_DEV0_EPF2_STRAP2                                 STRAP_MSI_MULTI_CAP_DEV0_F2              24  3
bits    RCC_DEV0_EPF2_STRAP2                                 STRAP_PASID_EN_DEV0_F2                   28  1
bits    RCC_DEV0_EPF2_STRAP2                                 STRAP_PASID_EXE_PERMISSION_SUPPORTED_DEV0_F2 29  1
bits    RCC_DEV0_EPF2_STRAP2                                 STRAP_PASID_GLOBAL_INVALIDATE_SUPPORTED_DEV0_F2 30  1
bits    RCC_DEV0_EPF2_STRAP2                                 STRAP_PASID_PRIV_MODE_SUPPORTED_DEV0_F2  31  1
bits    REGS_ROM_OFFSET_CTRL                                 ROM_OFFSET                                0  7
bits    BIF_BX0_BIOS_SCRATCH_0                               BIOS_SCRATCH_0                            0 32
bits    BIF_BX0_BIOS_SCRATCH_1                               BIOS_SCRATCH_1                            0 32
bits    BIF_BX0_BIOS_SCRATCH_2                               BIOS_SCRATCH_2                            0 32
bits    BIF_BX0_BIOS_SCRATCH_3                               BIOS_SCRATCH_3                            0 32
bits    BIF_BX0_BIOS_SCRATCH_4                               BIOS_SCRATCH_4                            0 32
bits    BIF_BX0_BIOS_SCRATCH_5                               BIOS_SCRATCH_5                            0 32
bits    BIF_BX0_BIOS_SCRATCH_6                               BIOS_SCRATCH_6                            0 32
bits    BIF_BX0_BIOS_SCRATCH_7                               BIOS_SCRATCH_7                            0 32
bits    BIF_BX0_BIOS_SCRATCH_8                               BIOS_SCRATCH_8                            0 32
bits    BIF_BX0_BIOS_SCRATCH_9                               BIOS_SCRATCH_9                            0 32
bits    BIF_BX0_BIOS_SCRATCH_10                              BIOS_SCRATCH_10                           0 32
bits    BIF_BX0_BIOS_SCRATCH_11                              BIOS_SCRATCH_11                           0 32
bits    BIF_BX0_BIOS_SCRATCH_12                              BIOS_SCRATCH_12                           0 32
bits    BIF_BX0_BIOS_SCRATCH_13                              BIOS_SCRATCH_13                           0 32
bits    BIF_BX0_BIOS_SCRATCH_14                              BIOS_SCRATCH_14                           0 32
bits    BIF_BX0_BIOS_SCRATCH_15                              BIOS_SCRATCH_15                           0 32
bits    S2A_DOORBELL_ENTRY_0_CTRL                            S2A_DOORBELL_PORT0_ENABLE                 0  1
bits    S2A_DOORBELL_ENTRY_0_CTRL                            S2A_DOORBELL_PORT0_AWID                   1  5
bits    S2A_DOORBELL_ENTRY_0_CTRL                            S2A_DOORBELL_PORT0_FENCE_ENABLE           6  1
bits    S2A_DOORBELL_ENTRY_0_CTRL                            S2A_DOORBELL_PORT0_RANGE_OFFSET           7 10
bits    S2A_DOORBELL_ENTRY_0_CTRL                            S2A_DOORBELL_PORT0_RANGE_SIZE            17  8
bits    S2A_DOORBELL_ENTRY_0_CTRL                            S2A_DOORBELL_PORT0_64BIT_SUPPORT_DIS     25  1
bits    S2A_DOORBELL_ENTRY_0_CTRL                            S2A_DOORBELL_PORT0_NEED_DEDUCT_RANGE_OFFSET 26  1
bits    S2A_DOORBELL_ENTRY_0_CTRL                            S2A_DOORBELL_PORT0_AWADDR_31_28_VALUE    28  4
bits    S2A_DOORBELL_ENTRY_1_CTRL                            S2A_DOORBELL_PORT1_ENABLE                 0  1
bits    S2A_DOORBELL_ENTRY_1_CTRL                            S2A_DOORBELL_PORT1_AWID                   1  5
bits    S2A_DOORBELL_ENTRY_1_CTRL                            S2A_DOORBELL_PORT1_FENCE_ENABLE           6  1
bits    S2A_DOORBELL_ENTRY_1_CTRL                            S2A_DOORBELL_PORT1_RANGE_OFFSET           7 10
bits    S2A_DOORBELL_ENTRY_1_CTRL                            S2A_DOORBELL_PORT1_RANGE_SIZE            17  8
bits    S2A_DOORBELL_ENTRY_1_CTRL                            S2A_DOORBELL_PORT1_64BIT_SUPPORT_DIS     25  1
bits    S2A_DOORBELL_ENTRY_1_CTRL                            S2A_DOORBELL_PORT1_NEED_DEDUCT_RANGE_OFFSET 26  1
bits    S2A_DOORBELL_ENTRY_1_CTRL                            S2A_DOORBELL_PORT1_AWADDR_31_28_VALUE    28  4
bits    S2A_DOORBELL_ENTRY_2_CTRL                            S2A_DOORBELL_PORT2_ENABLE                 0  1
bits    S2A_DOORBELL_ENTRY_2_CTRL                            S2A_DOORBELL_PORT2_AWID                   1  5
bits    S2A_DOORBELL_ENTRY_2_CTRL                            S2A_DOORBELL_PORT2_FENCE_ENABLE           6  1
bits    S2A_DOORBELL_ENTRY_2_CTRL                            S2A_DOORBELL_PORT2_RANGE_OFFSET           7 10
bits    S2A_DOORBELL_ENTRY_2_CTRL                            S2A_DOORBELL_PORT2_RANGE_SIZE            17  8
bits    S2A_DOORBELL_ENTRY_2_CTRL                            S2A_DOORBELL_PORT2_64BIT_SUPPORT_DIS     25  1
bits    S2A_DOORBELL_ENTRY_2_CTRL                            S2A_DOORBELL_PORT2_NEED_DEDUCT_RANGE_OFFSET 26  1
bits    S2A_DOORBELL_ENTRY_2_CTRL                            S2A_DOORBELL_PORT2_AWADDR_31_28_VALUE    28  4
bits    S2A_DOORBELL_ENTRY_3_CTRL                            S2A_DOORBELL_PORT3_ENABLE                 0  1
bits    S2A_DOORBELL_ENTRY_3_CTRL                            S2A_DOORBELL_PORT3_AWID                   1  5
bits    S2A_DOORBELL_ENTRY_3_CTRL                            S2A_DOORBELL_PORT3_FENCE_ENABLE           6  1
bits    S2A_DOORBELL_ENTRY_3_CTRL                            S2A_DOORBELL_PORT3_RANGE_OFFSET           7 10
bits    S2A_DOORBELL_ENTRY_3_CTRL                            S2A_DOORBELL_PORT3_RANGE_SIZE            17  8
bits    S2A_DOORBELL_ENTRY_3_CTRL                            S2A_DOORBELL_PORT3_64BIT_SUPPORT_DIS     25  1
bits    S2A_DOORBELL_ENTRY_3_CTRL                            S2A_DOORBELL_PORT3_NEED_DEDUCT_RANGE_OFFSET 26  1
bits    S2A_DOORBELL_ENTRY_3_CTRL                            S2A_DOORBELL_PORT3_AWADDR_31_28_VALUE    28  4
bits    S2A_DOORBELL_ENTRY_4_CTRL                            S2A_DOORBELL_PORT4_ENABLE                 0  1
bits    S2A_DOORBELL_ENTRY_4_CTRL                            S2A_DOORBELL_PORT4_AWID                   1  5
bits    S2A_DOORBELL_ENTRY_4_CTRL                            S2A_DOORBELL_PORT4_FENCE_ENABLE           6  1
bits    S2A_DOORBELL_ENTRY_4_CTRL                            S2A_DOORBELL_PORT4_RANGE_OFFSET           7 10
bits    S2A_DOORBELL_ENTRY_4_CTRL                            S2A_DOORBELL_PORT4_RANGE_SIZE            17  8
bits    S2A_DOORBELL_ENTRY_4_CTRL                            S2A_DOORBELL_PORT4_64BIT_SUPPORT_DIS     25  1
bits    S2A_DOORBELL_ENTRY_4_CTRL                            S2A_DOORBELL_PORT4_NEED_DEDUCT_RANGE_OFFSET 26  1
bits    S2A_DOORBELL_ENTRY_4_CTRL                            S2A_DOORBELL_PORT4_AWADDR_31_28_VALUE    28  4
bits    S2A_DOORBELL_ENTRY_5_CTRL                            S2A_DOORBELL_PORT5_ENABLE                 0  1
bits    S2A_DOORBELL_ENTRY_5_CTRL                            S2A_DOORBELL_PORT5_AWID                   1  5
bits    S2A_DOORBELL_ENTRY_5_CTRL                            S2A_DOORBELL_PORT5_FENCE_ENABLE           6  1
bits    S2A_DOORBELL_ENTRY_5_CTRL                            S2A_DOORBELL_PORT5_RANGE_OFFSET           7 10
bits    S2A_DOORBELL_ENTRY_5_CTRL                            S2A_DOORBELL_PORT5_RANGE_SIZE            17  8
bits    S2A_DOORBELL_ENTRY_5_CTRL                            S2A_DOORBELL_PORT5_64BIT_SUPPORT_DIS     25  1
bits    S2A_DOORBELL_ENTRY_5_CTRL                            S2A_DOORBELL_PORT5_NEED_DEDUCT_RANGE_OFFSET 26  1
bits    S2A_DOORBELL_ENTRY_5_CTRL                            S2A_DOORBELL_PORT5_AWADDR_31_28_VALUE    28  4
bits    BIF_CFG_DEV0_EPF0_DEVICE_CNTL2                       CPL_TIMEOUT_VALUE                         0  4
bits    BIF_CFG_DEV0_EPF0_DEVICE_CNTL2                       CPL_TIMEOUT_DIS                           4  1
bits    BIF_CFG_DEV0_EPF0_DEVICE_CNTL2                       ARI_FORWARDING_EN                         5  1
bits    BIF_CFG_DEV0_EPF0_DEVICE_CNTL2                       ATOMICOP_REQUEST_EN                       6  1
bits    BIF_CFG_DEV0_EPF0_DEVICE_CNTL2                       ATOMICOP_EGRESS_BLOCKING                  7  1
bits    BIF_CFG_DEV0_EPF0_DEVICE_CNTL2                       IDO_REQUEST_ENABLE                        8  1
bits    BIF_CFG_DEV0_EPF0_DEVICE_CNTL2                       IDO_COMPLETION_ENABLE                     9  1
bits    BIF_CFG_DEV0_EPF0_DEVICE_CNTL2                       LTR_EN                                   10  1
bits    BIF_CFG_DEV0_EPF0_DEVICE_CNTL2                       EMER_POWER_REDUCTION_REQUEST             11  1
bits    BIF_CFG_DEV0_EPF0_DEVICE_CNTL2                       TEN_BIT_TAG_REQUESTER_ENABLE             12  1
bits    BIF_CFG_DEV0_EPF0_DEVICE_CNTL2                       OBFF_EN                                  13  2
bits    BIF_CFG_DEV0_EPF0_DEVICE_CNTL2                       END_END_TLP_PREFIX_BLOCKING              15  1
bits    BIF_CFG_DEV0_EPF0_PCIE_LTR_CAP                       LTR_MAX_S_LATENCY_VALUE                   0 10
bits    BIF_CFG_DEV0_EPF0_PCIE_LTR_CAP                       LTR_MAX_S_LATENCY_SCALE                  10  3
bits    BIF_CFG_DEV0_EPF0_PCIE_LTR_CAP                       LTR_MAX_NS_LATENCY_VALUE                 16 10
bits    BIF_CFG_DEV0_EPF0_PCIE_LTR_CAP                       LTR_MAX_NS_LATENCY_SCALE                 26  3
bits    CPM_CONTROL                                          LCLK_DYN_GATE_ENABLE                      0  1
bits    CPM_CONTROL                                          TXCLK_DYN_GATE_ENABLE                     1  1
bits    CPM_CONTROL                                          L1_PWR_GATE_ENABLE                        2  1
bits    CPM_CONTROL                                          L1_1_PWR_GATE_ENABLE                      3  1
bits    CPM_CONTROL                                          L1_2_PWR_GATE_ENABLE                      4  1
bits    CPM_CONTROL                                          TXCLK_LCNT_GATE_ENABLE                    5  1
bits    CPM_CONTROL                                          TXCLK_REGS_GATE_ENABLE                    6  1
bits    CPM_CONTROL                                          TXCLK_PRBS_GATE_ENABLE                    7  1
bits    CPM_CONTROL                                          REFCLK_REGS_GATE_ENABLE                   8  1
bits    CPM_CONTROL                                          LCLK_DYN_GATE_LATENCY                     9  2
bits    CPM_CONTROL                                          TXCLK_DYN_GATE_LATENCY                   11  2
bits    CPM_CONTROL                                          REFCLKREQ_REFCLKACK_LOOPBACK_ENABLE      13  1
bits    CPM_CONTROL                                          TXCLK_REGS_GATE_LATENCY                  14  1
bits    CPM_CONTROL                                          REFCLK_REGS_GATE_LATENCY                 15  1
bits    CPM_CONTROL                                          LCLK_GATE_TXCLK_FREE                     16  1
bits    CPM_CONTROL                                          RCVR_DET_CLK_ENABLE                      17  1
bits    CPM_CONTROL                                          FAST_TXCLK_LATENCY                       18  3
bits    CPM_CONTROL                                          IGNORE_REGS_IDLE_IN_PG                   21  1
bits    CPM_CONTROL                                          REFCLK_XSTCLK_ENABLE                     22  1
bits    CPM_CONTROL                                          REFCLK_XSTCLK_LATENCY                    23  1
bits    CPM_CONTROL                                          CLKREQb_UNGATE_TXCLK_ENABLE              24  1
bits    CPM_CONTROL                                          LCLK_GATE_ALLOW_IN_L1                    25  1
bits    CPM_CONTROL                                          PG_EARLY_WAKE_ENABLE                     26  1
bits    CPM_CONTROL                                          PCIE_CORE_IDLE                           27  1
bits    CPM_CONTROL                                          PCIE_LINK_IDLE                           28  1
bits    CPM_CONTROL                                          PCIE_BUFFER_EMPTY                        29  1
bits    CPM_CONTROL                                          REGS_IDLE_TO_PG_LATENCY                  30  2
bits    PCIE_CNTL2                                           RCB_LS_EN                                 0  1
bits    PCIE_CNTL2                                           MST_CPL_LS_EN                             1  1
bits    PCIE_CNTL2                                           SLVAER_LS_EN                              2  1
bits    PCIE_CNTL2                                           SLV_MEM_LS_EN                            16  1
bits    PCIE_CNTL2                                           SLV_MEM_AGGRESSIVE_LS_EN                 17  1
bits    PCIE_CNTL2                                           SLV_MEM_SD_EN                            20  1
bits    PCIE_CNTL2                                           SLV_MEM_AGGRESSIVE_SD_EN                 21  1
bits    PCIE_CNTL2                                           RX_NP_MEM_WRITE_ENCODING                 24  5
bits    PCIE_CNTL2                                           SLV_MEM_DS_EN                            29  1
bits    PCIE_LC_CNTL                                         LC_ADVANCE_SPEED_COMPL_ON_EVERY_COMPL_ENTRY  0  1
bits    PCIE_LC_CNTL                                         LC_DONT_ENTER_L23_IN_D0                   1  1
bits    PCIE_LC_CNTL                                         LC_RESET_L_IDLE_COUNT_EN                  2  1
bits    PCIE_LC_CNTL                                         LC_RESET_LINK                             3  1
bits    PCIE_LC_CNTL                                         LC_16X_CLEAR_TX_PIPE                      4  4
bits    PCIE_LC_CNTL                                         LC_L0S_INACTIVITY                         8  4
bits    PCIE_LC_CNTL                                         LC_L1_INACTIVITY                         12  4
bits    PCIE_LC_CNTL                                         LC_PMI_TO_L1_DIS                         16  1
bits    PCIE_LC_CNTL                                         LC_INC_N_FTS_EN                          17  1
bits    PCIE_LC_CNTL                                         LC_LOOK_FOR_IDLE_IN_L1L23                18  2
bits    PCIE_LC_CNTL                                         LC_FACTOR_IN_EXT_SYNC                    20  1
bits    PCIE_LC_CNTL                                         LC_WAIT_FOR_PM_ACK_DIS                   21  1
bits    PCIE_LC_CNTL                                         LC_WAKE_FROM_L23                         22  1
bits    PCIE_LC_CNTL                                         LC_L1_IMMEDIATE_ACK                      23  1
bits    PCIE_LC_CNTL                                         LC_ASPM_TO_L1_DIS                        24  1
bits    PCIE_LC_CNTL                                         LC_DELAY_COUNT                           25  2
bits    PCIE_LC_CNTL                                         LC_DELAY_L0S_EXIT                        27  1
bits    PCIE_LC_CNTL                                         LC_DELAY_L1_EXIT                         28  1
bits    PCIE_LC_CNTL                                         LC_EXTEND_WAIT_FOR_EL_IDLE               29  1
bits    PCIE_LC_CNTL                                         LC_ESCAPE_L1L23_EN                       30  1
bits    PCIE_LC_CNTL                                         LC_GATE_RCVR_IDLE                        31  1
bits    PCIE_LC_CNTL3                                        LC_SELECT_DEEMPHASIS                      0  1
bits    PCIE_LC_CNTL3                                        LC_SELECT_DEEMPHASIS_CNTL                 1  2
bits    PCIE_LC_CNTL3                                        LC_RCVD_DEEMPHASIS                        3  1
bits    PCIE_LC_CNTL3                                        LC_COMP_TO_DETECT                         4  1
bits    PCIE_LC_CNTL3                                        LC_RESET_TSX_CNT_IN_RLOCK_EN              5  1
bits    PCIE_LC_CNTL3                                        LC_AUTO_SPEED_CHANGE_ATTEMPTS_ALLOWED     6  2
bits    PCIE_LC_CNTL3                                        LC_AUTO_SPEED_CHANGE_ATTEMPT_FAILED       8  1
bits    PCIE_LC_CNTL3                                        LC_CLR_FAILED_AUTO_SPD_CHANGE_CNT         9  1
bits    PCIE_LC_CNTL3                                        LC_ENHANCED_HOT_PLUG_EN                  10  1
bits    PCIE_LC_CNTL3                                        LC_RCVR_DET_EN_OVERRIDE                  11  1
bits    PCIE_LC_CNTL3                                        LC_LINK_DOWN_SPD_CHG_EN                  12  1
bits    PCIE_LC_CNTL3                                        LC_CLR_DELAY_DLLP_WHEN_NO_AUTO_EQ        13  1
bits    PCIE_LC_CNTL3                                        LC_MULT_AUTO_SPD_CHG_ON_LAST_RATE        14  1
bits    PCIE_LC_CNTL3                                        LC_RST_FAILING_SPD_CHANGE_CNT_ON_SUCCESS_EN 15  1
bits    PCIE_LC_CNTL3                                        LC_L1_BLOCK_RECONFIG_EN                  17  1
bits    PCIE_LC_CNTL3                                        LC_AUTO_DISABLE_SPEED_SUPPORT_EN         18  1
bits    PCIE_LC_CNTL3                                        LC_AUTO_DISABLE_SPEED_SUPPORT_MAX_FAIL_SEL 19  2
bits    PCIE_LC_CNTL3                                        LC_FAST_L1_ENTRY_EXIT_EN                 21  1
bits    PCIE_LC_CNTL3                                        LC_POWERDOWN_P0_WAIT_FOR_REFCLKACK_ON_L1_EXIT 22  1
bits    PCIE_LC_CNTL3                                        LC_DSC_DONT_ENTER_L23_AFTER_PME_ACK      23  1
bits    PCIE_LC_CNTL3                                        LC_HW_VOLTAGE_IF_CONTROL                 24  2
bits    PCIE_LC_CNTL3                                        LC_VOLTAGE_TIMER_SEL                     26  4
bits    PCIE_LC_CNTL3                                        LC_GO_TO_RECOVERY                        30  1
bits    PCIE_LC_CNTL3                                        LC_AUTO_RECOVERY_DIS                     31  1
bits    PCIE_LC_CNTL4                                        LC_TX_ENABLE_BEHAVIOUR                    0  2
bits    PCIE_LC_CNTL4                                        LC_DIS_CONTIG_END_SET_CHECK               2  1
bits    PCIE_LC_CNTL4                                        LC_DIS_ASPM_L1_IN_SPEED_CHANGE            3  1
bits    PCIE_LC_CNTL4                                        LC_L1_POWERDOWN                           4  1
bits    PCIE_LC_CNTL4                                        LC_P2_ENTRY                               5  1
bits    PCIE_LC_CNTL4                                        LC_EXTEND_EIEOS                           6  1
bits    PCIE_LC_CNTL4                                        LC_EXTEND_EIEOS_MODE                      7  1
bits    PCIE_LC_CNTL4                                        LC_IGNORE_PARITY                          8  1
bits    PCIE_LC_CNTL4                                        LC_DSC_CHECK_COEFFS_IN_RLOCK             10  1
bits    PCIE_LC_CNTL4                                        LC_DEFER_SKIP_FOR_EIEOS_EN               11  1
bits    PCIE_LC_CNTL4                                        LC_SEND_EIEOS_IN_RCFG                    12  1
bits    PCIE_LC_CNTL4                                        LC_SET_QUIESCE                           13  1
bits    PCIE_LC_CNTL4                                        LC_QUIESCE_RCVD                          14  1
bits    PCIE_LC_CNTL4                                        LC_WAIT_FOR_TWO_EIEOS_SEQUENCE           15  1
bits    PCIE_LC_CNTL4                                        LC_DELAY_DETECTED_TSX_RCV_EN             16  1
bits    PCIE_LC_CNTL4                                        LC_DONT_CHECK_EQTS_IN_RCFG               17  1
bits    PCIE_LC_CNTL4                                        LC_DELAY_COEFF_UPDATE_DIS                18  1
bits    PCIE_LC_CNTL4                                        LC_DYNAMIC_INACTIVE_TS_SELECT            19  2
bits    PCIE_LC_CNTL4                                        LC_WAIT_FOR_EIEOS_IN_RLOCK               21  1
bits    PCIE_LC_CNTL4                                        LC_USC_DELAY_DLLPS                       22  1
bits    PCIE_LC_CNTL4                                        LC_TX_SWING                              23  1
bits    PCIE_LC_CNTL4                                        LC_EQ_WAIT_FOR_EVAL_DONE                 24  1
bits    PCIE_LC_CNTL4                                        LC_8GT_SKIP_ORDER_EN                     25  1
bits    PCIE_LC_CNTL4                                        LC_WAIT_FOR_MORE_TS_IN_RLOCK             26  6
bits    PCIE_LC_CNTL7                                        LC_EXPECTED_TS2_CFG_COMPLETE              0  1
bits    PCIE_LC_CNTL7                                        LC_IGNORE_NON_CONTIG_SETS_IN_RCFG         1  1
bits    PCIE_LC_CNTL7                                        LC_ROBUST_TRAINING_BIT_CHK_EN             2  1
bits    PCIE_LC_CNTL7                                        LC_RESET_TS_COUNT_ON_EI                   3  1
bits    PCIE_LC_CNTL7                                        LC_NBIF_ASPM_INPUT_EN                     4  1
bits    PCIE_LC_CNTL7                                        LC_CLEAR_REVERSE_ATTEMPT_IN_L0            5  1
bits    PCIE_LC_CNTL7                                        LC_LOCK_REVERSAL                          6  1
bits    PCIE_LC_CNTL7                                        LC_FORCE_RX_EQ_IN_PROGRESS                7  1
bits    PCIE_LC_CNTL7                                        LC_EVER_IDLE_TO_RLOCK                     8  1
bits    PCIE_LC_CNTL7                                        LC_RXEQEVAL_AFTER_TIMEOUT_EN              9  1
bits    PCIE_LC_CNTL7                                        LC_WAIT_FOR_LANES_IN_CONFIG              10  1
bits    PCIE_LC_CNTL7                                        LC_REQ_COEFFS_FOR_TXMARGIN_EN            11  1
bits    PCIE_LC_CNTL7                                        LC_ESM_WAIT_FOR_PLL_INIT_DONE_L1         12  1
bits    PCIE_LC_CNTL7                                        LC_SCHEDULED_RXEQEVAL_INTERVAL           13  8
bits    PCIE_LC_CNTL7                                        LC_SCHEDULED_RXEQEVAL_MODE               21  1
bits    PCIE_LC_CNTL7                                        LC_SCHEDULED_RXEQEVAL_UPCONFIG_EN        22  1
bits    PCIE_LC_CNTL7                                        LC_LINK_MANAGEMENT_EN                    23  1
bits    PCIE_LC_CNTL7                                        LC_AUTO_REJECT_AFTER_TIMEOUT             24  1
bits    PCIE_LC_CNTL7                                        LC_ESM_RATES                             25  2
bits    PCIE_LC_CNTL7                                        LC_ESM_PLL_INIT_STATE                    27  1
bits    PCIE_LC_CNTL7                                        LC_ESM_PLL_INIT_DONE                     28  1
bits    PCIE_LC_CNTL7                                        LC_ESM_REDO_INIT                         29  1
bits    PCIE_LC_CNTL7                                        LC_MULTIPORT_ESM                         30  1
bits    PCIE_LC_CNTL7                                        LC_ESM_ENTRY_MODE                        31  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_TIMED_OUT_STATE                        0  6
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_STATE_TIMED_OUT                        6  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_LOOK_FOR_BW_REDUCTION                  7  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_MORE_TS2_EN                            8  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_X12_NEGOTIATION_DIS                    9  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_LINK_UP_REVERSAL_EN                   10  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_ILLEGAL_STATE                         11  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_ILLEGAL_STATE_RESTART_EN              12  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_WAIT_FOR_OTHER_LANES_MODE             13  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_ELEC_IDLE_MODE                        14  2
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_DISABLE_INFERRED_ELEC_IDLE_DET        16  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_ALLOW_PDWN_IN_L1                      17  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_ALLOW_PDWN_IN_L23                     18  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_CONSECUTIVE_EIOS_RESET_EN             19  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_BLOCK_EL_IDLE_IN_L0                   20  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_RCV_L0_TO_RCV_L0S_DIS                 21  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_ASSERT_INACTIVE_DURING_HOLD           22  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_WAIT_FOR_LANES_IN_LW_NEG              23  2
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_PWR_DOWN_NEG_OFF_LANES                25  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_DISABLE_LOST_SYM_LOCK_ARCS            26  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_LINK_BW_NOTIFICATION_DIS              27  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_PMI_L1_WAIT_FOR_SLV_IDLE              28  1
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_TEST_TIMER_SEL                        29  2
bits    PSWUSP0_PCIE_LC_CNTL2                                LC_ENABLE_INFERRED_ELEC_IDLE_FOR_PI      31  1
bits    RCC_EP_DEV0_0_EP_PCIE_TX_LTR_CNTL                    LTR_PRIV_S_SHORT_VALUE                    0  3
bits    RCC_EP_DEV0_0_EP_PCIE_TX_LTR_CNTL                    LTR_PRIV_S_LONG_VALUE                     3  3
bits    RCC_EP_DEV0_0_EP_PCIE_TX_LTR_CNTL                    LTR_PRIV_S_REQUIREMENT                    6  1
bits    RCC_EP_DEV0_0_EP_PCIE_TX_LTR_CNTL                    LTR_PRIV_NS_SHORT_VALUE                   7  3
bits    RCC_EP_DEV0_0_EP_PCIE_TX_LTR_CNTL                    LTR_PRIV_NS_LONG_VALUE                   10  3
bits    RCC_EP_DEV0_0_EP_PCIE_TX_LTR_CNTL                    LTR_PRIV_NS_REQUIREMENT                  13  1
bits    RCC_EP_DEV0_0_EP_PCIE_TX_LTR_CNTL                    LTR_PRIV_MSG_DIS_IN_PM_NON_D0            14  1
bits    RCC_EP_DEV0_0_EP_PCIE_TX_LTR_CNTL                    LTR_PRIV_RST_LTR_IN_DL_DOWN              15  1
bits    RCC_EP_DEV0_0_EP_PCIE_TX_LTR_CNTL                    TX_CHK_FC_FOR_L1                         16  1
bits    RCC_EP_DEV0_0_EP_PCIE_TX_LTR_CNTL                    LTR_DSTATE_USING_WDATA_EN                17  1
bits    RCC_STRAP0_RCC_BIF_STRAP2                            STRAP_PCIESWUS_INDEX_APER_RANGE           0  1
bits    RCC_STRAP0_RCC_BIF_STRAP2                            STRAP_SUC_IND_ACCESS_DIS                  3  1
bits    RCC_STRAP0_RCC_BIF_STRAP2                            STRAP_SUM_IND_ACCESS_DIS                  4  1
bits    RCC_STRAP0_RCC_BIF_STRAP2                            STRAP_ENDP_LINKDOWN_DROP_DMA              5  1
bits    RCC_STRAP0_RCC_BIF_STRAP2                            STRAP_SWITCH_LINKDOWN_DROP_DMA            6  1
bits    RCC_STRAP0_RCC_BIF_STRAP2                            STRAP_GMI_DNS_SDP_CLKREQ_TOGGLE_DIS       8  1
bits    RCC_STRAP0_RCC_BIF_STRAP2                            STRAP_ACS_MSKSEV_EP_HIDE_DIS              9  1
bits    RCC_STRAP0_RCC_BIF_STRAP2                            STRAP_CFG_PG_FW_INTERLOCK_EXIT_EN        10  2
bits    RCC_STRAP0_RCC_BIF_STRAP2                            RESERVED_BIF_STRAP2                      13  1
bits    RCC_STRAP0_RCC_BIF_STRAP2                            STRAP_LTR_IN_ASPML1_DIS                  14  1
bits    RCC_STRAP0_RCC_BIF_STRAP2                            STRAP_GFXAZ_POWERSTATE_INTERLOCK_EN      15  1
bits    RCC_STRAP0_RCC_BIF_STRAP2                            STRAP_PWRBRK_DEGLITCH_CYCLE              16  8
bits    RCC_STRAP0_RCC_BIF_STRAP2                            STRAP_PWRBRK_DEGLITCH_BYPASS             24  1
bits    RCC_STRAP0_RCC_BIF_STRAP2                            STRAP_VLINK_PMETO_LDN_EXIT_BY_LNKRST_DIS 31  1
bits    RCC_STRAP0_RCC_BIF_STRAP3                            STRAP_VLINK_ASPM_IDLE_TIMER               0 16
bits    RCC_STRAP0_RCC_BIF_STRAP3                            STRAP_VLINK_PM_L1_ENTRY_TIMER            16 16
bits    RCC_STRAP0_RCC_BIF_STRAP5                            STRAP_VLINK_LDN_ENTRY_TIMER               0 16
bits    RCC_STRAP0_RCC_BIF_STRAP5                            STRAP_VLINK_LDN_ON_SWUS_LDN_EN           16  1
bits    RCC_STRAP0_RCC_BIF_STRAP5                            STRAP_VLINK_LDN_ON_SWUS_SECRST_EN        17  1
bits    RCC_STRAP0_RCC_BIF_STRAP5                            STRAP_VLINK_ENTER_COMPLIANCE_DIS         18  1
bits    RCC_STRAP0_RCC_BIF_STRAP5                            STRAP_IGNORE_PSN_ON_VDM1_DIS             19  1
bits    RCC_STRAP0_RCC_BIF_STRAP5                            STRAP_SMN_ERR_STATUS_MASK_EN_UPS         20  1
bits    RCC_STRAP0_RCC_BIF_STRAP5                            STRAP_SMN_ERRRSP_DATA_FORCE              22  2
bits    RCC_STRAP0_RCC_BIF_STRAP5                            STRAP_INTERMEDIATERSP_DATA_ALLF_DATA_FORCE 24  1
bits    RCC_STRAP0_RCC_BIF_STRAP5                            STRAP_EMER_POWER_REDUCTION_SUPPORTED     25  2
bits    RCC_STRAP0_RCC_BIF_STRAP5                            STRAP_EMER_POWER_REDUCTION_INIT_REQ      27  1
bits    RCC_STRAP0_RCC_BIF_STRAP5                            STRAP_PWRBRK_STATUS_TIMER                28  3
