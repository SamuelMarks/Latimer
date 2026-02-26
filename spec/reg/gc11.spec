# gc 11.0.0 registers the model names, offsets and fields read out of
# the kernel's own asic_reg headers by gen/mkreg.py. Kind s carries
# semantics, p is plain storage, w refuses by name.

isa     reg
format  reg
source  linux-gc_11_0_0_offset.h+gc_11_0_0_sh_mask.h@7d0a66e4bb9081d75c82ec4957c50034cb0ea449

reset   gc_11_0_0_default.h
block   gc 11 0 0

reg     GRBM_GFX_CNTL                                        1 0x0900 s 0x00000000
reg     GRBM_GFX_INDEX                                       1 0x2200 s 0xe0000000
reg     GRBM_CNTL                                            0 0x0da0 p 0x00000018
reg     GRBM_STATUS                                          0 0x0da4 p 0x00000000
reg     GRBM_STATUS2                                         0 0x0da2 p 0x00000000
reg     GRBM_STATUS_SE0                                      0 0x0da5 p 0x00000000
reg     GRBM_STATUS_SE1                                      0 0x0da6 p 0x00000000
reg     GRBM_STATUS3                                         0 0x0da7 p 0x00000000
reg     GRBM_SOFT_RESET                                      0 0x0da8 p 0x00000000
reg     GRBM_GFX_CLKEN_CNTL                                  0 0x0dac p 0x00000402
reg     GRBM_WAIT_IDLE_CLOCKS                                0 0x0dad p 0x00000030
reg     GRBM_STATUS_SE2                                      0 0x0dae p 0x00000000
reg     GRBM_STATUS_SE3                                      0 0x0daf p 0x00000000
reg     GRBM_STATUS_SE4                                      0 0x0db0 p 0x00000000
reg     GRBM_STATUS_SE5                                      0 0x0db1 p 0x00000000
reg     GB_ADDR_CONFIG                                       0 0x13de p 0x00000545
reg     CC_GC_SA_UNIT_DISABLE                                0 0x0fe9 p 0x00f00000
reg     GC_USER_SA_UNIT_DISABLE                              1 0x5b92 p 0x00f00000
reg     CC_RB_BACKEND_DISABLE                                0 0x13dd p 0x00000000
reg     GC_USER_RB_BACKEND_DISABLE                           1 0x5b94 p 0x00000000
reg     CC_GC_SHADER_ARRAY_CONFIG                            0 0x100f p 0xfff00000
reg     GC_USER_SHADER_ARRAY_CONFIG                          1 0x5b90 p 0x00000000
reg     CGTS_TCC_DISABLE                                     1 0x5006 p 0x00000000
reg     CGTS_USER_TCC_DISABLE                                1 0x5b96 p 0x00000000
reg     TA_CNTL2                                             0 0x12e5 p 0x00000000
reg     TA_CNTL_AUX                                          0 0x12e2 p 0x01030000
reg     TCP_CNTL                                             1 0x19a2 p 0x00000000
reg     TCP_CNTL2                                            1 0x19a3 p 0x0000200a
reg     PA_SC_TILE_STEERING_OVERRIDE                         1 0x00d7 p 0x00000000
reg     PA_SC_ENHANCE_3                                      1 0x0944 p 0x00000180
reg     PA_SC_VRS_SURFACE_CNTL_1                             1 0x0960 p 0x55488100
reg     PA_CL_CNTL_STATUS                                    0 0x1024 p 0x00000000
reg     PA_CL_ENHANCE                                        0 0x1025 p 0x00080007
reg     GL2C_CTRL3                                           1 0x2e0c p 0xc0d41988
reg     CGTT_GS_NGG_CLK_CTRL                                 1 0x5087 p 0x00018000
reg     CPF_GCR_CNTL                                         0 0x1f53 p 0x0000c000
reg     SH_MEM_CONFIG                                        1 0x09e4 s 0x0000c000
reg     SH_MEM_BASES                                         1 0x09e3 s 0x00000000
reg     SPI_GDBG_PER_VMID_CNTL                               0 0x1f72 s 0x00000000
reg     SPI_COMPUTE_QUEUE_RESET                              0 0x1f73 p 0x00000000
reg     GDS_VMID0_BASE                                       0 0x20a0 p 0x00000000
reg     GDS_VMID0_SIZE                                       0 0x20a1 p 0x00001000
reg     GDS_VMID1_BASE                                       0 0x20a2 p 0x00000000
reg     GDS_VMID1_SIZE                                       0 0x20a3 p 0x00001000
reg     GDS_VMID2_BASE                                       0 0x20a4 p 0x00000000
reg     GDS_VMID2_SIZE                                       0 0x20a5 p 0x00001000
reg     GDS_VMID3_BASE                                       0 0x20a6 p 0x00000000
reg     GDS_VMID3_SIZE                                       0 0x20a7 p 0x00001000
reg     GDS_VMID4_BASE                                       0 0x20a8 p 0x00000000
reg     GDS_VMID4_SIZE                                       0 0x20a9 p 0x00001000
reg     GDS_VMID5_BASE                                       0 0x20aa p 0x00000000
reg     GDS_VMID5_SIZE                                       0 0x20ab p 0x00001000
reg     GDS_VMID6_BASE                                       0 0x20ac p 0x00000000
reg     GDS_VMID6_SIZE                                       0 0x20ad p 0x00001000
reg     GDS_VMID7_BASE                                       0 0x20ae p 0x00000000
reg     GDS_VMID7_SIZE                                       0 0x20af p 0x00001000
reg     GDS_VMID8_BASE                                       0 0x20b0 p 0x00000000
reg     GDS_VMID8_SIZE                                       0 0x20b1 p 0x00001000
reg     GDS_VMID9_BASE                                       0 0x20b2 p 0x00000000
reg     GDS_VMID9_SIZE                                       0 0x20b3 p 0x00001000
reg     GDS_VMID10_BASE                                      0 0x20b4 p 0x00000000
reg     GDS_VMID10_SIZE                                      0 0x20b5 p 0x00001000
reg     GDS_VMID11_BASE                                      0 0x20b6 p 0x00000000
reg     GDS_VMID11_SIZE                                      0 0x20b7 p 0x00001000
reg     GDS_VMID12_BASE                                      0 0x20b8 p 0x00000000
reg     GDS_VMID12_SIZE                                      0 0x20b9 p 0x00001000
reg     GDS_VMID13_BASE                                      0 0x20ba p 0x00000000
reg     GDS_VMID13_SIZE                                      0 0x20bb p 0x00001000
reg     GDS_VMID14_BASE                                      0 0x20bc p 0x00000000
reg     GDS_VMID14_SIZE                                      0 0x20bd p 0x00001000
reg     GDS_VMID15_BASE                                      0 0x20be p 0x00000000
reg     GDS_VMID15_SIZE                                      0 0x20bf p 0x00001000
reg     GDS_GWS_VMID0                                        0 0x20c0 p 0x00400000
reg     GDS_GWS_VMID1                                        0 0x20c1 p 0x00400000
reg     GDS_GWS_VMID2                                        0 0x20c2 p 0x00400000
reg     GDS_GWS_VMID3                                        0 0x20c3 p 0x00400000
reg     GDS_GWS_VMID4                                        0 0x20c4 p 0x00400000
reg     GDS_GWS_VMID5                                        0 0x20c5 p 0x00400000
reg     GDS_GWS_VMID6                                        0 0x20c6 p 0x00400000
reg     GDS_GWS_VMID7                                        0 0x20c7 p 0x00400000
reg     GDS_GWS_VMID8                                        0 0x20c8 p 0x00400000
reg     GDS_GWS_VMID9                                        0 0x20c9 p 0x00400000
reg     GDS_GWS_VMID10                                       0 0x20ca p 0x00400000
reg     GDS_GWS_VMID11                                       0 0x20cb p 0x00400000
reg     GDS_GWS_VMID12                                       0 0x20cc p 0x00400000
reg     GDS_GWS_VMID13                                       0 0x20cd p 0x00400000
reg     GDS_GWS_VMID14                                       0 0x20ce p 0x00400000
reg     GDS_GWS_VMID15                                       0 0x20cf p 0x00400000
reg     GDS_OA_VMID0                                         0 0x20d0 p 0x00000000
reg     GDS_OA_VMID1                                         0 0x20d1 p 0x00000000
reg     GDS_OA_VMID2                                         0 0x20d2 p 0x00000000
reg     GDS_OA_VMID3                                         0 0x20d3 p 0x00000000
reg     GDS_OA_VMID4                                         0 0x20d4 p 0x00000000
reg     GDS_OA_VMID5                                         0 0x20d5 p 0x00000000
reg     GDS_OA_VMID6                                         0 0x20d6 p 0x00000000
reg     GDS_OA_VMID7                                         0 0x20d7 p 0x00000000
reg     GDS_OA_VMID8                                         0 0x20d8 p 0x00000000
reg     GDS_OA_VMID9                                         0 0x20d9 p 0x00000000
reg     GDS_OA_VMID10                                        0 0x20da p 0x00000000
reg     GDS_OA_VMID11                                        0 0x20db p 0x00000000
reg     GDS_OA_VMID12                                        0 0x20dc p 0x00000000
reg     GDS_OA_VMID13                                        0 0x20dd p 0x00000000
reg     GDS_OA_VMID14                                        0 0x20de p 0x00000000
reg     GDS_OA_VMID15                                        0 0x20df p 0x00000000
reg     GDS_COMPUTE_MAX_WAVE_ID                              0 0x20e8 p 0x00000bff
reg     GDS_PROTECTION_FAULT                                 0 0x1363 p 0x00000000
reg     GDS_VM_PROTECTION_FAULT                              0 0x1364 p 0x00000000
reg     CP_ME_CNTL                                           1 0x0803 p 0x15000000
reg     CP_MEC_CNTL                                          1 0x0802 p 0x50000000
reg     CP_MEC_RS64_CNTL                                     1 0x2904 p 0x40000000
reg     CP_MES_CNTL                                          1 0x2807 p 0x40000000
reg     CP_STAT                                              0 0x0f40 p 0x00000000
reg     CP_BUSY_STAT                                         0 0x0f3f p 0x00000000
reg     CP_STALLED_STAT1                                     0 0x0f3d p 0x00000000
reg     CP_STALLED_STAT2                                     0 0x0f3e p 0x00000000
reg     CP_STALLED_STAT3                                     0 0x0f3c p 0x00000000
reg     CP_CPF_BUSY_STAT                                     0 0x0e28 p 0x00000000
reg     CP_CPF_BUSY_STAT2                                    0 0x0e33 p 0x00000000
reg     CP_CPF_STALLED_STAT1                                 0 0x0e29 p 0x00000000
reg     CP_CPF_STATUS                                        0 0x0e27 p 0x00000000
reg     CP_CPC_BUSY_STAT                                     0 0x0e25 p 0x00000000
reg     CP_CPC_BUSY_STAT2                                    0 0x0e2a p 0x00000000
reg     CP_CPC_STALLED_STAT1                                 0 0x0e26 p 0x00000000
reg     CP_CPC_STATUS                                        0 0x0e24 p 0x00000000
reg     CP_GFX_ERROR                                         0 0x1ddb p 0x00000000
reg     CP_GFX_HPD_STATUS0                                   0 0x1e72 p 0x01000000
reg     CP_GFX_CNTL                                          1 0x2a00 p 0x00000000
reg     CP_MEC_ISA_CNTL                                      1 0x2903 p 0x00000000
reg     CP_GFX_INDEX_MUTEX                                   0 0x1e78 p 0x00000000
reg     CPC_PSP_DEBUG                                        1 0x5c11 p 0x00000000
reg     CPG_PSP_DEBUG                                        1 0x5c10 p 0x00000000
reg     CP_DEBUG                                             0 0x1e1f p 0x00400000
reg     CP_MAX_CONTEXT                                       0 0x1e4e p 0x00000007
reg     CP_DEVICE_ID                                         0 0x1deb p 0x00000000
reg     CP_SOFT_RESET_CNTL                                   0 0x1f59 p 0x00000000
reg     CP_VMID_RESET                                        0 0x1e53 p 0x00000000
reg     CPC_INT_CNTL                                         0 0x1e54 p 0x00000000
reg     CPC_INT_STATUS                                       0 0x1e55 s 0x00000000
reg     CP_INT_CNTL                                          0 0x1de9 p 0x00000000
reg     CP_INT_CNTL_RING0                                    0 0x1e0a p 0x00000000
reg     CP_INT_CNTL_RING1                                    0 0x1e0b p 0x00000000
reg     CP_ME1_PIPE0_INT_CNTL                                0 0x1e25 p 0x00000000
reg     CP_ME1_PIPE1_INT_CNTL                                0 0x1e26 p 0x00000000
reg     CP_ME1_PIPE2_INT_CNTL                                0 0x1e27 p 0x00000000
reg     CP_ME1_PIPE3_INT_CNTL                                0 0x1e28 p 0x00000000
reg     CP_PQ_WPTR_POLL_CNTL                                 0 0x1e23 p 0x00000001
reg     CP_PQ_WPTR_POLL_CNTL1                                0 0x1e24 p 0x00000000
reg     CP_PQ_STATUS                                         0 0x1e58 p 0x00000000
reg     CP_MES_GP3_LO                                        1 0x2849 s 0x00000000
reg     CP_MES_MTIME_LO                                      1 0x2828 s 0x00000000
reg     CP_MES_MTIME_HI                                      1 0x2829 s 0x00000000
reg     CP_MES_PRGRM_CNTR_START                              1 0x2800 p 0x00000800
reg     CP_MES_PRGRM_CNTR_START_HI                           1 0x289d p 0x00000000
reg     CP_MES_IC_BASE_CNTL                                  1 0x5852 p 0x00000000
reg     CP_MES_IC_BASE_LO                                    1 0x5850 p 0x00000000
reg     CP_MES_IC_BASE_HI                                    1 0x5851 p 0x00000000
reg     CP_MES_MIBOUND_LO                                    1 0x585b p 0x0000ffff
reg     CP_MES_MDBASE_LO                                     1 0x5854 p 0x00000000
reg     CP_MES_MDBASE_HI                                     1 0x5855 p 0x00000000
reg     CP_MES_MDBOUND_LO                                    1 0x585d p 0x0000ffff
reg     CP_MES_IC_OP_CNTL                                    1 0x2820 p 0x00000000
reg     CP_MES_MSCRATCH_LO                                   1 0x2815 p 0x00000000
reg     CP_MES_MSCRATCH_HI                                   1 0x2814 p 0x00000000
reg     CP_MES_INSTR_PNTR                                    1 0x2813 p 0x00000000
reg     CP_MES_DEBUG_INTERRUPT_INSTR_PNTR                    1 0x2842 p 0x00000000
reg     CP_MES_HEADER_DUMP                                   1 0x280d p 0xdef0def0
reg     CP_ME_IC_BASE_CNTL                                   1 0x5846 p 0x00000010
reg     CP_ME_IC_BASE_LO                                     1 0x5844 p 0x00000000
reg     CP_ME_IC_BASE_HI                                     1 0x5845 p 0x00000000
reg     CP_ME_IC_OP_CNTL                                     1 0x5847 p 0x00000000
reg     CP_ME_PRGRM_CNTR_START                               0 0x1e45 p 0x00000000
reg     CP_ME_PRGRM_CNTR_START_HI                            0 0x1e79 p 0x00000000
reg     CP_ME_INSTR_PNTR                                     0 0x0f46 p 0x00000000
reg     CP_ME_HEADER_DUMP                                    0 0x0f41 p 0xdef0def0
reg     CP_PFP_IC_BASE_CNTL                                  1 0x5842 p 0x00000010
reg     CP_PFP_IC_BASE_LO                                    1 0x5840 p 0x00000000
reg     CP_PFP_IC_BASE_HI                                    1 0x5841 p 0x00000000
reg     CP_PFP_IC_OP_CNTL                                    1 0x5843 p 0x00000000
reg     CP_PFP_PRGRM_CNTR_START                              0 0x1e44 p 0x00000000
reg     CP_PFP_PRGRM_CNTR_START_HI                           0 0x1e59 p 0x00000000
reg     CP_PFP_INSTR_PNTR                                    0 0x0f45 p 0x00000000
reg     CP_PFP_HEADER_DUMP                                   0 0x0f42 p 0xdef0def0
reg     CP_HYP_ME_UCODE_ADDR                                 1 0x5816 p 0x00000000
reg     CP_HYP_ME_UCODE_DATA                                 1 0x5817 p 0x00000000
reg     CP_HYP_PFP_UCODE_ADDR                                1 0x5814 p 0x00000000
reg     CP_HYP_PFP_UCODE_DATA                                1 0x5815 p 0x00000000
reg     CP_CPC_IC_BASE_CNTL                                  1 0x584e p 0x00000010
reg     CP_CPC_IC_BASE_LO                                    1 0x584c p 0x00000000
reg     CP_CPC_IC_BASE_HI                                    1 0x584d p 0x00000000
reg     CP_CPC_IC_OP_CNTL                                    1 0x297a p 0x00000000
reg     CP_MEC_DC_BASE_CNTL                                  1 0x290b p 0x00000000
reg     CP_MEC_DC_OP_CNTL                                    1 0x290c p 0x00000000
reg     CP_MEC_MDBASE_LO                                     1 0x5870 p 0x00000000
reg     CP_MEC_MDBASE_HI                                     1 0x5871 p 0x00000000
reg     CP_MEC_ME1_UCODE_ADDR                                1 0x581a p 0x00000000
reg     CP_MEC_ME1_UCODE_DATA                                1 0x581b p 0x00000000
reg     CP_MEC_ME1_HEADER_DUMP                               0 0x0e2e p 0xdef0def0
reg     CP_MEC_ME2_HEADER_DUMP                               0 0x0e2f p 0xdef0def0
reg     CP_MEC1_INSTR_PNTR                                   0 0x0f48 p 0x00000000
reg     CP_MEC_RS64_INSTR_PNTR                               1 0x2908 p 0x00000000
reg     CP_MEC_RS64_PRGRM_CNTR_START                         1 0x2900 p 0x00000800
reg     CP_MEC_RS64_PRGRM_CNTR_START_HI                      1 0x2938 p 0x00000000
reg     CP_GFX_RS64_DC_BASE_CNTL                             1 0x2a08 p 0x00000000
reg     CP_GFX_RS64_DC_OP_CNTL                               1 0x2a09 p 0x00000000
reg     CP_GFX_RS64_DC_BASE0_LO                              1 0x5863 p 0x00000000
reg     CP_GFX_RS64_DC_BASE0_HI                              1 0x5865 p 0x00000000
reg     CP_GFX_RS64_DC_BASE1_LO                              1 0x5864 p 0x00000000
reg     CP_GFX_RS64_DC_BASE1_HI                              1 0x5866 p 0x00000000
reg     CP_GFX_RS64_INSTR_PNTR1                              1 0x2a45 p 0x00000000
reg     CP_RB_DOORBELL_RANGE_LOWER                           0 0x1dfa s 0x00000000
reg     CP_RB_DOORBELL_RANGE_UPPER                           0 0x1dfb s 0x00000108
reg     CP_MEC_DOORBELL_RANGE_LOWER                          0 0x1dfc s 0x00000110
reg     CP_MEC_DOORBELL_RANGE_UPPER                          0 0x1dfd s 0x00000ffc
reg     CP_RB_DOORBELL_CONTROL                               0 0x1e8d s 0x00000000
reg     CP_RB_ACTIVE                                         0 0x1f40 s 0x00000000
reg     CP_RB_VMID                                           0 0x1df1 p 0x00000000
reg     CP_RB_WPTR_DELAY                                     0 0x0f61 p 0x00000000
reg     CP_RB_WPTR_POLL_ADDR_LO                              0 0x1e8b s 0x00000000
reg     CP_RB_WPTR_POLL_ADDR_HI                              0 0x1e8c s 0x00000000
reg     CP_RB_WPTR_POLL_CNTL                                 0 0x0f62 p 0x00400000
reg     CP_RB0_BASE                                          0 0x1de0 s 0xfedcbaef
reg     CP_RB0_BASE_HI                                       0 0x1e51 s 0x00000000
reg     CP_RB0_CNTL                                          0 0x1de1 s 0x00a00000
reg     CP_RB0_RPTR                                          0 0x0f60 s 0x00000000
reg     CP_RB0_RPTR_ADDR                                     0 0x1de3 s 0x00000000
reg     CP_RB0_RPTR_ADDR_HI                                  0 0x1de4 s 0x00000000
reg     CP_RB0_WPTR                                          0 0x1df4 s 0x00000000
reg     CP_RB0_WPTR_HI                                       0 0x1df5 s 0x00000000
reg     CP_RB1_ACTIVE                                        0 0x1f41 p 0x00000000
reg     CP_RB1_BASE                                          0 0x1e00 p 0xfedcbadf
reg     CP_RB1_BASE_HI                                       0 0x1e52 p 0x00000000
reg     CP_RB1_CNTL                                          0 0x1e01 p 0x00a00000
reg     CP_RB1_RPTR                                          0 0x0f5f p 0x00000000
reg     CP_RB1_RPTR_ADDR                                     0 0x1e02 p 0x00000000
reg     CP_RB1_RPTR_ADDR_HI                                  0 0x1e03 p 0x00000000
reg     CP_RB1_WPTR                                          0 0x1df6 p 0x00000000
reg     CP_RB1_WPTR_HI                                       0 0x1df7 p 0x00000000
reg     CP_IB1_BASE_LO                                       1 0x20cc p 0x00000000
reg     CP_IB1_BASE_HI                                       1 0x20cd p 0x00000000
reg     CP_IB1_BUFSZ                                         1 0x20ce p 0x00000000
reg     CP_IB1_CMD_BUFSZ                                     1 0x20c0 p 0x00000000
reg     CP_IB2_BASE_LO                                       1 0x20cf p 0x00000000
reg     CP_IB2_BASE_HI                                       1 0x20d0 p 0x00000000
reg     CP_IB2_BUFSZ                                         1 0x20d1 p 0x00000000
reg     CP_IB2_CMD_BUFSZ                                     1 0x20c1 p 0x00000000
reg     CP_MQD_BASE_ADDR                                     0 0x1fa9 s 0x00000000
reg     CP_MQD_BASE_ADDR_HI                                  0 0x1faa s 0x00000000
reg     CP_MQD_CONTROL                                       0 0x1fcb s 0x00000100
reg     CP_HQD_ACTIVE                                        0 0x1fab s 0x00000000
reg     CP_HQD_VMID                                          0 0x1fac s 0x00000000
reg     CP_HQD_PERSISTENT_STATE                              0 0x1fad s 0x0be05501
reg     CP_HQD_PQ_BASE                                       0 0x1fb1 s 0x00000000
reg     CP_HQD_PQ_BASE_HI                                    0 0x1fb2 s 0x00000000
reg     CP_HQD_PQ_RPTR                                       0 0x1fb3 s 0x00000000
reg     CP_HQD_PQ_RPTR_REPORT_ADDR                           0 0x1fb4 s 0x00000000
reg     CP_HQD_PQ_RPTR_REPORT_ADDR_HI                        0 0x1fb5 s 0x00000000
reg     CP_HQD_PQ_WPTR_POLL_ADDR                             0 0x1fb6 s 0x00000000
reg     CP_HQD_PQ_WPTR_POLL_ADDR_HI                          0 0x1fb7 s 0x00000000
reg     CP_HQD_PQ_DOORBELL_CONTROL                           0 0x1fb8 s 0x00000000
reg     CP_HQD_PQ_CONTROL                                    0 0x1fba s 0x00308509
reg     CP_HQD_IB_CONTROL                                    0 0x1fbe s 0x00300000
reg     CP_HQD_DEQUEUE_REQUEST                               0 0x1fc1 s 0x00000000
reg     CP_HQD_EOP_BASE_ADDR                                 0 0x1fce s 0x00000000
reg     CP_HQD_EOP_BASE_ADDR_HI                              0 0x1fcf s 0x00000000
reg     CP_HQD_EOP_CONTROL                                   0 0x1fd0 s 0x00000006
reg     CP_HQD_PQ_WPTR_LO                                    0 0x1fdf s 0x00000000
reg     CP_HQD_PQ_WPTR_HI                                    0 0x1fe0 s 0x00000000
reg     CP_HQD_EOP_RPTR                                      0 0x1fd1 p 0x40000000
reg     CP_HQD_EOP_WPTR                                      0 0x1fd2 p 0x00008000
reg     CP_HQD_EOP_WPTR_MEM                                  0 0x1fdd p 0x00000000
reg     CP_HQD_EOP_EVENTS                                    0 0x1fd3 p 0x00000000
reg     CP_HQD_ERROR                                         0 0x1fdc p 0x00000000
reg     CP_HQD_DEQUEUE_STATUS                                0 0x1fe8 p 0x00000000
reg     CP_HQD_GDS_RESOURCE_STATE                            0 0x1fdb p 0x00000000
reg     CP_HQD_IB_BASE_ADDR                                  0 0x1fbb p 0x00000000
reg     CP_HQD_IB_BASE_ADDR_HI                               0 0x1fbc p 0x00000000
reg     CP_HQD_IB_RPTR                                       0 0x1fbd p 0x00000000
reg     CP_HQD_PIPE_PRIORITY                                 0 0x1fae p 0x00000000
reg     CP_HQD_QUEUE_PRIORITY                                0 0x1faf p 0x00000000
reg     CP_HQD_QUANTUM                                       0 0x1fb0 p 0x00000000
reg     CP_HQD_CTX_SAVE_BASE_ADDR_LO                         0 0x1fd4 p 0x00000000
reg     CP_HQD_CTX_SAVE_BASE_ADDR_HI                         0 0x1fd5 p 0x00000000
reg     CP_HQD_CTX_SAVE_CONTROL                              0 0x1fd6 p 0x00000000
reg     CP_HQD_CTX_SAVE_SIZE                                 0 0x1fda p 0x00000000
reg     CP_HQD_CNTL_STACK_OFFSET                             0 0x1fd7 p 0x00000000
reg     CP_HQD_CNTL_STACK_SIZE                               0 0x1fd8 p 0x00000000
reg     CP_HQD_WG_STATE_OFFSET                               0 0x1fd9 p 0x00000000
reg     CP_HQD_SUSPEND_CNTL_STACK_OFFSET                     0 0x1fe1 p 0x00000000
reg     CP_HQD_SUSPEND_CNTL_STACK_DW_CNT                     0 0x1fe2 p 0x00000000
reg     CP_HQD_SUSPEND_WG_STATE_OFFSET                       0 0x1fe3 p 0x00000000
reg     CP_GFX_HQD_ACTIVE                                    0 0x1e80 p 0x00000000
reg     CP_GFX_HQD_BASE                                      0 0x1e86 p 0xfedcbaef
reg     CP_GFX_HQD_BASE_HI                                   0 0x1e87 p 0x00000000
reg     CP_GFX_HQD_CNTL                                      0 0x1e8f p 0x00a00000
reg     CP_GFX_HQD_CSMD_RPTR                                 0 0x1e90 p 0x00000000
reg     CP_GFX_HQD_DEQUEUE_REQUEST                           0 0x1e93 p 0x00000000
reg     CP_GFX_HQD_HQ_CONTROL0                               0 0x1e99 p 0x00000000
reg     CP_GFX_HQD_HQ_STATUS0                                0 0x1e98 p 0x40000000
reg     CP_GFX_HQD_MAPPED                                    0 0x1e94 p 0x00000000
reg     CP_GFX_HQD_OFFSET                                    0 0x1e8e p 0x00000000
reg     CP_GFX_HQD_QUANTUM                                   0 0x1e85 p 0x00000a01
reg     CP_GFX_HQD_QUEUE_PRIORITY                            0 0x1e84 p 0x00000000
reg     CP_GFX_HQD_QUE_MGR_CONTROL                           0 0x1e95 p 0x00000000
reg     CP_GFX_HQD_VMID                                      0 0x1e81 p 0x00000000
reg     CP_GFX_HQD_WPTR                                      0 0x1e91 p 0x00000000
reg     CP_GFX_HQD_WPTR_HI                                   0 0x1e92 p 0x00000000
reg     CP_GFX_MQD_BASE_ADDR                                 0 0x1e7e p 0x00000000
reg     CP_GFX_MQD_BASE_ADDR_HI                              0 0x1e7f p 0x00000000
reg     SCRATCH_REG0                                         1 0x2040 p 0x00000000
reg     SCRATCH_REG1                                         1 0x2041 p 0x00000000
reg     SCRATCH_REG2                                         1 0x2042 p 0x00000000
reg     SCRATCH_REG3                                         1 0x2043 p 0x00000000
reg     RLC_CP_SCHEDULERS                                    1 0x098a p 0x00003038
reg     RLC_CNTL                                             1 0x4c00 p 0x00000001
reg     RLC_CGCG_CGLS_CTRL                                   1 0x4c49 p 0x0001003c
reg     RLC_CGCG_CGLS_CTRL_3D                                1 0x4cc5 p 0x0001003c
reg     RLC_CGTT_MGCG_OVERRIDE                               1 0x4c48 p 0x000607ff
reg     RLC_PG_CNTL                                          1 0x4c43 p 0x00000000
reg     RLC_PG_DELAY_3                                       1 0x4c78 p 0x00000000
reg     RLC_CSIB_ADDR_HI                                     1 0x0988 p 0x00000000
reg     RLC_CSIB_ADDR_LO                                     1 0x0987 p 0x00000000
reg     RLC_CSIB_LENGTH                                      1 0x0989 p 0x00000000
reg     RLC_SRM_CNTL                                         1 0x4c80 p 0x00000002
reg     RLC_SPM_MC_CNTL                                      1 0x0982 p 0x00000000
reg     RLC_SAFE_MODE                                        1 0x0980 p 0x00000000
reg     RLC_SPARE_INT_0                                      1 0x098d p 0x00000000
reg     RLC_GPM_THREAD_ENABLE                                1 0x4c45 p 0x00000001
reg     RLC_GPM_UCODE_ADDR                                   1 0x5b60 p 0x00000000
reg     RLC_GPM_UCODE_DATA                                   1 0x5b61 p 0x00000000
reg     RLC_GPU_IOV_F32_CNTL                                 1 0x5b46 p 0x00000000
reg     RLC_GPU_IOV_UCODE_ADDR                               1 0x5b48 p 0x00000000
reg     RLC_GPU_IOV_UCODE_DATA                               1 0x5b49 p 0x00000000
reg     RLC_LX6_CNTL                                         1 0x4d80 p 0x00000001
reg     RLC_LX6_DRAM_ADDR                                    1 0x5b68 p 0x00000000
reg     RLC_LX6_DRAM_DATA                                    1 0x5b69 p 0x00000000
reg     RLC_LX6_IRAM_ADDR                                    1 0x5b6a p 0x00000000
reg     RLC_LX6_IRAM_DATA                                    1 0x5b6b p 0x00000000
reg     RLC_PACE_UCODE_ADDR                                  1 0x5b6c p 0x00000000
reg     RLC_PACE_UCODE_DATA                                  1 0x5b6d p 0x00000000
reg     RLC_RLCS_BOOTLOAD_STATUS                             1 0x4e82 w 0x00000000
reg     GFX_IMU_RLC_BOOTLOADER_ADDR_HI                       1 0x5f81 w 0x00000000
reg     GFX_IMU_RLC_BOOTLOADER_ADDR_LO                       1 0x5f82 w 0x00000000
reg     GFX_IMU_RLC_BOOTLOADER_SIZE                          1 0x5f83 w 0x00000000
reg     GFX_IMU_SCRATCH_0                                    1 0x4068 p 0x00000000
reg     SQ_IND_INDEX                                         0 0x1118 w 0x00000000
reg     SQ_IND_DATA                                          0 0x1119 w 0x00000000
reg     SQ_CMD                                               0 0x111b p 0x00000000
reg     SQC_CACHES                                           1 0x2348 p 0x00000000
reg     SQG_STATUS                                           0 0x10a4 p 0x00000000
reg     CPC_UTCL1_STATUS                                     0 0x1f55 p 0x00000000
reg     CPF_UTCL1_STATUS                                     0 0x1f56 p 0x00000000
reg     CPG_UTCL1_STATUS                                     0 0x1f54 p 0x00000000
reg     IA_UTCL1_STATUS                                      0 0x0fe7 p 0x00000000
reg     IA_UTCL1_STATUS_2                                    0 0x0fd7 p 0x00000000
reg     RLC_UTCL1_STATUS                                     1 0x4cd4 p 0x00000000
reg     RMI_UTCL1_STATUS                                     1 0x1897 p 0x00000000
reg     WD_UTCL1_STATUS                                      0 0x0fe4 p 0x00000000
reg     TCP_WATCH0_ADDR_H                                    0 0x2048 p 0x00000000
reg     TCP_WATCH0_ADDR_L                                    0 0x2049 p 0x00000000
reg     TCP_WATCH1_ADDR_H                                    0 0x204b p 0x00000000
reg     SDMA0_RLC_CGCG_CTRL                                  0 0x005c p 0x00400000
reg     SDMA1_RLC_CGCG_CTRL                                  0 0x065c p 0x00400000
reg     SDMA0_QUEUE_RESET_REQ                                0 0x007b w 0x00000000
reg     SDMA1_QUEUE_RESET_REQ                                0 0x067b w 0x00000000
reg     GCMC_VM_FB_LOCATION_BASE                             0 0x1678 s 0x00000000
reg     GCMC_VM_FB_LOCATION_TOP                              0 0x1679 s 0x00000000
reg     GCMC_VM_FB_OFFSET                                    0 0x15a7 s 0x00000000
reg     GCMC_VM_AGP_BASE                                     0 0x167c s 0x00000000
reg     GCMC_VM_AGP_BOT                                      0 0x167b s 0x00000000
reg     GCMC_VM_AGP_TOP                                      0 0x167a s 0x00000000
reg     GCMC_VM_SYSTEM_APERTURE_LOW_ADDR                     0 0x167d s 0x00000000
reg     GCMC_VM_SYSTEM_APERTURE_HIGH_ADDR                    0 0x167e s 0x00000000
reg     GCMC_VM_SYSTEM_APERTURE_DEFAULT_ADDR_LSB             0 0x15a8 s 0x00000000
reg     GCMC_VM_SYSTEM_APERTURE_DEFAULT_ADDR_MSB             0 0x15a9 s 0x00000000
reg     GCMC_VM_MX_L1_TLB_CNTL                               0 0x167f s 0x00000501
reg     GCVM_L2_CNTL                                         0 0x15bc s 0x00080602
reg     GCVM_L2_CNTL2                                        0 0x15bd s 0x00000000
reg     GCVM_L2_CNTL3                                        0 0x15be s 0x80120007
reg     GCVM_L2_CNTL4                                        0 0x15d4 s 0x000000c1
reg     GCVM_L2_CNTL5                                        0 0x15da s 0x00003fe0
reg     GCVM_L2_PROTECTION_FAULT_CNTL                        0 0x15c4 s 0x3ffffffc
reg     GCVM_L2_PROTECTION_FAULT_CNTL2                       0 0x15c5 s 0x000a0000
reg     GCVM_L2_PROTECTION_FAULT_STATUS                      0 0x15c8 s 0x00000000
reg     GCVM_L2_PROTECTION_FAULT_DEFAULT_ADDR_LO32           0 0x15cb s 0x00000000
reg     GCVM_L2_PROTECTION_FAULT_DEFAULT_ADDR_HI32           0 0x15cc s 0x00000000
reg     GCVM_L2_CONTEXT1_IDENTITY_APERTURE_LOW_ADDR_LO32     0 0x15ce s 0x00000000
reg     GCVM_L2_CONTEXT1_IDENTITY_APERTURE_LOW_ADDR_HI32     0 0x15cf s 0x00000000
reg     GCVM_L2_CONTEXT1_IDENTITY_APERTURE_HIGH_ADDR_LO32    0 0x15d0 s 0x00000000
reg     GCVM_L2_CONTEXT1_IDENTITY_APERTURE_HIGH_ADDR_HI32    0 0x15d1 s 0x00000000
reg     GCVM_L2_CONTEXT_IDENTITY_PHYSICAL_OFFSET_LO32        0 0x15d2 s 0x00000000
reg     GCVM_L2_CONTEXT_IDENTITY_PHYSICAL_OFFSET_HI32        0 0x15d3 s 0x00000000
reg     GCVM_CONTEXT0_CNTL                                   0 0x1688 s 0x01fffe00
reg     GCVM_CONTEXT1_CNTL                                   0 0x1689 s 0x01fffe00
reg     GCVM_CONTEXT2_CNTL                                   0 0x168a s 0x01fffe00
reg     GCVM_CONTEXT3_CNTL                                   0 0x168b s 0x01fffe00
reg     GCVM_CONTEXT4_CNTL                                   0 0x168c s 0x01fffe00
reg     GCVM_CONTEXT5_CNTL                                   0 0x168d s 0x01fffe00
reg     GCVM_CONTEXT6_CNTL                                   0 0x168e s 0x01fffe00
reg     GCVM_CONTEXT7_CNTL                                   0 0x168f s 0x01fffe00
reg     GCVM_CONTEXT8_CNTL                                   0 0x1690 s 0x01fffe00
reg     GCVM_CONTEXT9_CNTL                                   0 0x1691 s 0x01fffe00
reg     GCVM_CONTEXT10_CNTL                                  0 0x1692 s 0x01fffe00
reg     GCVM_CONTEXT11_CNTL                                  0 0x1693 s 0x01fffe00
reg     GCVM_CONTEXT12_CNTL                                  0 0x1694 s 0x01fffe00
reg     GCVM_CONTEXT13_CNTL                                  0 0x1695 s 0x01fffe00
reg     GCVM_CONTEXT14_CNTL                                  0 0x1696 s 0x01fffe00
reg     GCVM_CONTEXT15_CNTL                                  0 0x1697 s 0x01fffe00
reg     GCVM_CONTEXT0_PAGE_TABLE_BASE_ADDR_LO32              0 0x16f3 s 0x00000000
reg     GCVM_CONTEXT0_PAGE_TABLE_BASE_ADDR_HI32              0 0x16f4 s 0x00000000
reg     GCVM_CONTEXT1_PAGE_TABLE_BASE_ADDR_LO32              0 0x16f5 s 0x00000000
reg     GCVM_CONTEXT1_PAGE_TABLE_BASE_ADDR_HI32              0 0x16f6 s 0x00000000
reg     GCVM_CONTEXT2_PAGE_TABLE_BASE_ADDR_LO32              0 0x16f7 s 0x00000000
reg     GCVM_CONTEXT2_PAGE_TABLE_BASE_ADDR_HI32              0 0x16f8 s 0x00000000
reg     GCVM_CONTEXT3_PAGE_TABLE_BASE_ADDR_LO32              0 0x16f9 s 0x00000000
reg     GCVM_CONTEXT3_PAGE_TABLE_BASE_ADDR_HI32              0 0x16fa s 0x00000000
reg     GCVM_CONTEXT4_PAGE_TABLE_BASE_ADDR_LO32              0 0x16fb s 0x00000000
reg     GCVM_CONTEXT4_PAGE_TABLE_BASE_ADDR_HI32              0 0x16fc s 0x00000000
reg     GCVM_CONTEXT5_PAGE_TABLE_BASE_ADDR_LO32              0 0x16fd s 0x00000000
reg     GCVM_CONTEXT5_PAGE_TABLE_BASE_ADDR_HI32              0 0x16fe s 0x00000000
reg     GCVM_CONTEXT6_PAGE_TABLE_BASE_ADDR_LO32              0 0x16ff s 0x00000000
reg     GCVM_CONTEXT6_PAGE_TABLE_BASE_ADDR_HI32              0 0x1700 s 0x00000000
reg     GCVM_CONTEXT7_PAGE_TABLE_BASE_ADDR_LO32              0 0x1701 s 0x00000000
reg     GCVM_CONTEXT7_PAGE_TABLE_BASE_ADDR_HI32              0 0x1702 s 0x00000000
reg     GCVM_CONTEXT8_PAGE_TABLE_BASE_ADDR_LO32              0 0x1703 s 0x00000000
reg     GCVM_CONTEXT8_PAGE_TABLE_BASE_ADDR_HI32              0 0x1704 s 0x00000000
reg     GCVM_CONTEXT9_PAGE_TABLE_BASE_ADDR_LO32              0 0x1705 s 0x00000000
reg     GCVM_CONTEXT9_PAGE_TABLE_BASE_ADDR_HI32              0 0x1706 s 0x00000000
reg     GCVM_CONTEXT10_PAGE_TABLE_BASE_ADDR_LO32             0 0x1707 s 0x00000000
reg     GCVM_CONTEXT10_PAGE_TABLE_BASE_ADDR_HI32             0 0x1708 s 0x00000000
reg     GCVM_CONTEXT11_PAGE_TABLE_BASE_ADDR_LO32             0 0x1709 s 0x00000000
reg     GCVM_CONTEXT11_PAGE_TABLE_BASE_ADDR_HI32             0 0x170a s 0x00000000
reg     GCVM_CONTEXT12_PAGE_TABLE_BASE_ADDR_LO32             0 0x170b s 0x00000000
reg     GCVM_CONTEXT12_PAGE_TABLE_BASE_ADDR_HI32             0 0x170c s 0x00000000
reg     GCVM_CONTEXT13_PAGE_TABLE_BASE_ADDR_LO32             0 0x170d s 0x00000000
reg     GCVM_CONTEXT13_PAGE_TABLE_BASE_ADDR_HI32             0 0x170e s 0x00000000
reg     GCVM_CONTEXT14_PAGE_TABLE_BASE_ADDR_LO32             0 0x170f s 0x00000000
reg     GCVM_CONTEXT14_PAGE_TABLE_BASE_ADDR_HI32             0 0x1710 s 0x00000000
reg     GCVM_CONTEXT15_PAGE_TABLE_BASE_ADDR_LO32             0 0x1711 s 0x00000000
reg     GCVM_CONTEXT15_PAGE_TABLE_BASE_ADDR_HI32             0 0x1712 s 0x00000000
reg     GCVM_CONTEXT0_PAGE_TABLE_START_ADDR_LO32             0 0x1713 s 0x00000000
reg     GCVM_CONTEXT0_PAGE_TABLE_START_ADDR_HI32             0 0x1714 s 0x00000000
reg     GCVM_CONTEXT1_PAGE_TABLE_START_ADDR_LO32             0 0x1715 s 0x00000000
reg     GCVM_CONTEXT1_PAGE_TABLE_START_ADDR_HI32             0 0x1716 s 0x00000000
reg     GCVM_CONTEXT2_PAGE_TABLE_START_ADDR_LO32             0 0x1717 s 0x00000000
reg     GCVM_CONTEXT2_PAGE_TABLE_START_ADDR_HI32             0 0x1718 s 0x00000000
reg     GCVM_CONTEXT3_PAGE_TABLE_START_ADDR_LO32             0 0x1719 s 0x00000000
reg     GCVM_CONTEXT3_PAGE_TABLE_START_ADDR_HI32             0 0x171a s 0x00000000
reg     GCVM_CONTEXT4_PAGE_TABLE_START_ADDR_LO32             0 0x171b s 0x00000000
reg     GCVM_CONTEXT4_PAGE_TABLE_START_ADDR_HI32             0 0x171c s 0x00000000
reg     GCVM_CONTEXT5_PAGE_TABLE_START_ADDR_LO32             0 0x171d s 0x00000000
reg     GCVM_CONTEXT5_PAGE_TABLE_START_ADDR_HI32             0 0x171e s 0x00000000
reg     GCVM_CONTEXT6_PAGE_TABLE_START_ADDR_LO32             0 0x171f s 0x00000000
reg     GCVM_CONTEXT6_PAGE_TABLE_START_ADDR_HI32             0 0x1720 s 0x00000000
reg     GCVM_CONTEXT7_PAGE_TABLE_START_ADDR_LO32             0 0x1721 s 0x00000000
reg     GCVM_CONTEXT7_PAGE_TABLE_START_ADDR_HI32             0 0x1722 s 0x00000000
reg     GCVM_CONTEXT8_PAGE_TABLE_START_ADDR_LO32             0 0x1723 s 0x00000000
reg     GCVM_CONTEXT8_PAGE_TABLE_START_ADDR_HI32             0 0x1724 s 0x00000000
reg     GCVM_CONTEXT9_PAGE_TABLE_START_ADDR_LO32             0 0x1725 s 0x00000000
reg     GCVM_CONTEXT9_PAGE_TABLE_START_ADDR_HI32             0 0x1726 s 0x00000000
reg     GCVM_CONTEXT10_PAGE_TABLE_START_ADDR_LO32            0 0x1727 s 0x00000000
reg     GCVM_CONTEXT10_PAGE_TABLE_START_ADDR_HI32            0 0x1728 s 0x00000000
reg     GCVM_CONTEXT11_PAGE_TABLE_START_ADDR_LO32            0 0x1729 s 0x00000000
reg     GCVM_CONTEXT11_PAGE_TABLE_START_ADDR_HI32            0 0x172a s 0x00000000
reg     GCVM_CONTEXT12_PAGE_TABLE_START_ADDR_LO32            0 0x172b s 0x00000000
reg     GCVM_CONTEXT12_PAGE_TABLE_START_ADDR_HI32            0 0x172c s 0x00000000
reg     GCVM_CONTEXT13_PAGE_TABLE_START_ADDR_LO32            0 0x172d s 0x00000000
reg     GCVM_CONTEXT13_PAGE_TABLE_START_ADDR_HI32            0 0x172e s 0x00000000
reg     GCVM_CONTEXT14_PAGE_TABLE_START_ADDR_LO32            0 0x172f s 0x00000000
reg     GCVM_CONTEXT14_PAGE_TABLE_START_ADDR_HI32            0 0x1730 s 0x00000000
reg     GCVM_CONTEXT15_PAGE_TABLE_START_ADDR_LO32            0 0x1731 s 0x00000000
reg     GCVM_CONTEXT15_PAGE_TABLE_START_ADDR_HI32            0 0x1732 s 0x00000000
reg     GCVM_CONTEXT0_PAGE_TABLE_END_ADDR_LO32               0 0x1733 s 0x00000000
reg     GCVM_CONTEXT0_PAGE_TABLE_END_ADDR_HI32               0 0x1734 s 0x00000000
reg     GCVM_CONTEXT1_PAGE_TABLE_END_ADDR_LO32               0 0x1735 s 0x00000000
reg     GCVM_CONTEXT1_PAGE_TABLE_END_ADDR_HI32               0 0x1736 s 0x00000000
reg     GCVM_CONTEXT2_PAGE_TABLE_END_ADDR_LO32               0 0x1737 s 0x00000000
reg     GCVM_CONTEXT2_PAGE_TABLE_END_ADDR_HI32               0 0x1738 s 0x00000000
reg     GCVM_CONTEXT3_PAGE_TABLE_END_ADDR_LO32               0 0x1739 s 0x00000000
reg     GCVM_CONTEXT3_PAGE_TABLE_END_ADDR_HI32               0 0x173a s 0x00000000
reg     GCVM_CONTEXT4_PAGE_TABLE_END_ADDR_LO32               0 0x173b s 0x00000000
reg     GCVM_CONTEXT4_PAGE_TABLE_END_ADDR_HI32               0 0x173c s 0x00000000
reg     GCVM_CONTEXT5_PAGE_TABLE_END_ADDR_LO32               0 0x173d s 0x00000000
reg     GCVM_CONTEXT5_PAGE_TABLE_END_ADDR_HI32               0 0x173e s 0x00000000
reg     GCVM_CONTEXT6_PAGE_TABLE_END_ADDR_LO32               0 0x173f s 0x00000000
reg     GCVM_CONTEXT6_PAGE_TABLE_END_ADDR_HI32               0 0x1740 s 0x00000000
reg     GCVM_CONTEXT7_PAGE_TABLE_END_ADDR_LO32               0 0x1741 s 0x00000000
reg     GCVM_CONTEXT7_PAGE_TABLE_END_ADDR_HI32               0 0x1742 s 0x00000000
reg     GCVM_CONTEXT8_PAGE_TABLE_END_ADDR_LO32               0 0x1743 s 0x00000000
reg     GCVM_CONTEXT8_PAGE_TABLE_END_ADDR_HI32               0 0x1744 s 0x00000000
reg     GCVM_CONTEXT9_PAGE_TABLE_END_ADDR_LO32               0 0x1745 s 0x00000000
reg     GCVM_CONTEXT9_PAGE_TABLE_END_ADDR_HI32               0 0x1746 s 0x00000000
reg     GCVM_CONTEXT10_PAGE_TABLE_END_ADDR_LO32              0 0x1747 s 0x00000000
reg     GCVM_CONTEXT10_PAGE_TABLE_END_ADDR_HI32              0 0x1748 s 0x00000000
reg     GCVM_CONTEXT11_PAGE_TABLE_END_ADDR_LO32              0 0x1749 s 0x00000000
reg     GCVM_CONTEXT11_PAGE_TABLE_END_ADDR_HI32              0 0x174a s 0x00000000
reg     GCVM_CONTEXT12_PAGE_TABLE_END_ADDR_LO32              0 0x174b s 0x00000000
reg     GCVM_CONTEXT12_PAGE_TABLE_END_ADDR_HI32              0 0x174c s 0x00000000
reg     GCVM_CONTEXT13_PAGE_TABLE_END_ADDR_LO32              0 0x174d s 0x00000000
reg     GCVM_CONTEXT13_PAGE_TABLE_END_ADDR_HI32              0 0x174e s 0x00000000
reg     GCVM_CONTEXT14_PAGE_TABLE_END_ADDR_LO32              0 0x174f s 0x00000000
reg     GCVM_CONTEXT14_PAGE_TABLE_END_ADDR_HI32              0 0x1750 s 0x00000000
reg     GCVM_CONTEXT15_PAGE_TABLE_END_ADDR_LO32              0 0x1751 s 0x00000000
reg     GCVM_CONTEXT15_PAGE_TABLE_END_ADDR_HI32              0 0x1752 s 0x00000000
reg     GCVM_INVALIDATE_ENG0_SEM                             0 0x1699 s 0x00000000
reg     GCVM_INVALIDATE_ENG1_SEM                             0 0x169a s 0x00000000
reg     GCVM_INVALIDATE_ENG2_SEM                             0 0x169b s 0x00000000
reg     GCVM_INVALIDATE_ENG3_SEM                             0 0x169c s 0x00000000
reg     GCVM_INVALIDATE_ENG4_SEM                             0 0x169d s 0x00000000
reg     GCVM_INVALIDATE_ENG5_SEM                             0 0x169e s 0x00000000
reg     GCVM_INVALIDATE_ENG6_SEM                             0 0x169f s 0x00000000
reg     GCVM_INVALIDATE_ENG7_SEM                             0 0x16a0 s 0x00000000
reg     GCVM_INVALIDATE_ENG8_SEM                             0 0x16a1 s 0x00000000
reg     GCVM_INVALIDATE_ENG9_SEM                             0 0x16a2 s 0x00000000
reg     GCVM_INVALIDATE_ENG10_SEM                            0 0x16a3 s 0x00000000
reg     GCVM_INVALIDATE_ENG11_SEM                            0 0x16a4 s 0x00000000
reg     GCVM_INVALIDATE_ENG12_SEM                            0 0x16a5 s 0x00000000
reg     GCVM_INVALIDATE_ENG13_SEM                            0 0x16a6 s 0x00000000
reg     GCVM_INVALIDATE_ENG14_SEM                            0 0x16a7 s 0x00000000
reg     GCVM_INVALIDATE_ENG15_SEM                            0 0x16a8 s 0x00000000
reg     GCVM_INVALIDATE_ENG16_SEM                            0 0x16a9 s 0x00000000
reg     GCVM_INVALIDATE_ENG17_SEM                            0 0x16aa s 0x00000000
reg     GCVM_INVALIDATE_ENG0_REQ                             0 0x16ab s 0x02f80000
reg     GCVM_INVALIDATE_ENG1_REQ                             0 0x16ac s 0x02f80000
reg     GCVM_INVALIDATE_ENG2_REQ                             0 0x16ad s 0x02f80000
reg     GCVM_INVALIDATE_ENG3_REQ                             0 0x16ae s 0x02f80000
reg     GCVM_INVALIDATE_ENG4_REQ                             0 0x16af s 0x02f80000
reg     GCVM_INVALIDATE_ENG5_REQ                             0 0x16b0 s 0x02f80000
reg     GCVM_INVALIDATE_ENG6_REQ                             0 0x16b1 s 0x02f80000
reg     GCVM_INVALIDATE_ENG7_REQ                             0 0x16b2 s 0x02f80000
reg     GCVM_INVALIDATE_ENG8_REQ                             0 0x16b3 s 0x02f80000
reg     GCVM_INVALIDATE_ENG9_REQ                             0 0x16b4 s 0x02f80000
reg     GCVM_INVALIDATE_ENG10_REQ                            0 0x16b5 s 0x02f80000
reg     GCVM_INVALIDATE_ENG11_REQ                            0 0x16b6 s 0x02f80000
reg     GCVM_INVALIDATE_ENG12_REQ                            0 0x16b7 s 0x02f80000
reg     GCVM_INVALIDATE_ENG13_REQ                            0 0x16b8 s 0x02f80000
reg     GCVM_INVALIDATE_ENG14_REQ                            0 0x16b9 s 0x02f80000
reg     GCVM_INVALIDATE_ENG15_REQ                            0 0x16ba s 0x02f80000
reg     GCVM_INVALIDATE_ENG16_REQ                            0 0x16bb s 0x02f80000
reg     GCVM_INVALIDATE_ENG17_REQ                            0 0x16bc s 0x02f80000
reg     GCVM_INVALIDATE_ENG0_ACK                             0 0x16bd s 0x00000000
reg     GCVM_INVALIDATE_ENG1_ACK                             0 0x16be s 0x00000000
reg     GCVM_INVALIDATE_ENG2_ACK                             0 0x16bf s 0x00000000
reg     GCVM_INVALIDATE_ENG3_ACK                             0 0x16c0 s 0x00000000
reg     GCVM_INVALIDATE_ENG4_ACK                             0 0x16c1 s 0x00000000
reg     GCVM_INVALIDATE_ENG5_ACK                             0 0x16c2 s 0x00000000
reg     GCVM_INVALIDATE_ENG6_ACK                             0 0x16c3 s 0x00000000
reg     GCVM_INVALIDATE_ENG7_ACK                             0 0x16c4 s 0x00000000
reg     GCVM_INVALIDATE_ENG8_ACK                             0 0x16c5 s 0x00000000
reg     GCVM_INVALIDATE_ENG9_ACK                             0 0x16c6 s 0x00000000
reg     GCVM_INVALIDATE_ENG10_ACK                            0 0x16c7 s 0x00000000
reg     GCVM_INVALIDATE_ENG11_ACK                            0 0x16c8 s 0x00000000
reg     GCVM_INVALIDATE_ENG12_ACK                            0 0x16c9 s 0x00000000
reg     GCVM_INVALIDATE_ENG13_ACK                            0 0x16ca s 0x00000000
reg     GCVM_INVALIDATE_ENG14_ACK                            0 0x16cb s 0x00000000
reg     GCVM_INVALIDATE_ENG15_ACK                            0 0x16cc s 0x00000000
reg     GCVM_INVALIDATE_ENG16_ACK                            0 0x16cd s 0x00000000
reg     GCVM_INVALIDATE_ENG17_ACK                            0 0x16ce s 0x00000000
reg     GCVM_INVALIDATE_ENG0_ADDR_RANGE_LO32                 0 0x16cf s 0x00000000
reg     GCVM_INVALIDATE_ENG0_ADDR_RANGE_HI32                 0 0x16d0 s 0x00000000
reg     GCVM_INVALIDATE_ENG1_ADDR_RANGE_LO32                 0 0x16d1 s 0x00000000
reg     GCVM_INVALIDATE_ENG1_ADDR_RANGE_HI32                 0 0x16d2 s 0x00000000
reg     GCVM_INVALIDATE_ENG2_ADDR_RANGE_LO32                 0 0x16d3 s 0x00000000
reg     GCVM_INVALIDATE_ENG2_ADDR_RANGE_HI32                 0 0x16d4 s 0x00000000
reg     GCVM_INVALIDATE_ENG3_ADDR_RANGE_LO32                 0 0x16d5 s 0x00000000
reg     GCVM_INVALIDATE_ENG3_ADDR_RANGE_HI32                 0 0x16d6 s 0x00000000
reg     GCVM_INVALIDATE_ENG4_ADDR_RANGE_LO32                 0 0x16d7 s 0x00000000
reg     GCVM_INVALIDATE_ENG4_ADDR_RANGE_HI32                 0 0x16d8 s 0x00000000
reg     GCVM_INVALIDATE_ENG5_ADDR_RANGE_LO32                 0 0x16d9 s 0x00000000
reg     GCVM_INVALIDATE_ENG5_ADDR_RANGE_HI32                 0 0x16da s 0x00000000
reg     GCVM_INVALIDATE_ENG6_ADDR_RANGE_LO32                 0 0x16db s 0x00000000
reg     GCVM_INVALIDATE_ENG6_ADDR_RANGE_HI32                 0 0x16dc s 0x00000000
reg     GCVM_INVALIDATE_ENG7_ADDR_RANGE_LO32                 0 0x16dd s 0x00000000
reg     GCVM_INVALIDATE_ENG7_ADDR_RANGE_HI32                 0 0x16de s 0x00000000
reg     GCVM_INVALIDATE_ENG8_ADDR_RANGE_LO32                 0 0x16df s 0x00000000
reg     GCVM_INVALIDATE_ENG8_ADDR_RANGE_HI32                 0 0x16e0 s 0x00000000
reg     GCVM_INVALIDATE_ENG9_ADDR_RANGE_LO32                 0 0x16e1 s 0x00000000
reg     GCVM_INVALIDATE_ENG9_ADDR_RANGE_HI32                 0 0x16e2 s 0x00000000
reg     GCVM_INVALIDATE_ENG10_ADDR_RANGE_LO32                0 0x16e3 s 0x00000000
reg     GCVM_INVALIDATE_ENG10_ADDR_RANGE_HI32                0 0x16e4 s 0x00000000
reg     GCVM_INVALIDATE_ENG11_ADDR_RANGE_LO32                0 0x16e5 s 0x00000000
reg     GCVM_INVALIDATE_ENG11_ADDR_RANGE_HI32                0 0x16e6 s 0x00000000
reg     GCVM_INVALIDATE_ENG12_ADDR_RANGE_LO32                0 0x16e7 s 0x00000000
reg     GCVM_INVALIDATE_ENG12_ADDR_RANGE_HI32                0 0x16e8 s 0x00000000
reg     GCVM_INVALIDATE_ENG13_ADDR_RANGE_LO32                0 0x16e9 s 0x00000000
reg     GCVM_INVALIDATE_ENG13_ADDR_RANGE_HI32                0 0x16ea s 0x00000000
reg     GCVM_INVALIDATE_ENG14_ADDR_RANGE_LO32                0 0x16eb s 0x00000000
reg     GCVM_INVALIDATE_ENG14_ADDR_RANGE_HI32                0 0x16ec s 0x00000000
reg     GCVM_INVALIDATE_ENG15_ADDR_RANGE_LO32                0 0x16ed s 0x00000000
reg     GCVM_INVALIDATE_ENG15_ADDR_RANGE_HI32                0 0x16ee s 0x00000000
reg     GCVM_INVALIDATE_ENG16_ADDR_RANGE_LO32                0 0x16ef s 0x00000000
reg     GCVM_INVALIDATE_ENG16_ADDR_RANGE_HI32                0 0x16f0 s 0x00000000
reg     GCVM_INVALIDATE_ENG17_ADDR_RANGE_LO32                0 0x16f1 s 0x00000000
reg     GCVM_INVALIDATE_ENG17_ADDR_RANGE_HI32                0 0x16f2 s 0x00000000

bits    GRBM_GFX_CNTL                                        PIPEID                                    0  2
bits    GRBM_GFX_CNTL                                        MEID                                      2  2
bits    GRBM_GFX_CNTL                                        VMID                                      4  4
bits    GRBM_GFX_CNTL                                        QUEUEID                                   8  3
bits    GRBM_GFX_CNTL                                        CTXID                                    11  3
bits    GRBM_GFX_INDEX                                       INSTANCE_INDEX                            0  8
bits    GRBM_GFX_INDEX                                       SA_INDEX                                  8  8
bits    GRBM_GFX_INDEX                                       SE_INDEX                                 16  8
bits    GRBM_GFX_INDEX                                       SA_BROADCAST_WRITES                      29  1
bits    GRBM_GFX_INDEX                                       INSTANCE_BROADCAST_WRITES                30  1
bits    GRBM_GFX_INDEX                                       SE_BROADCAST_WRITES                      31  1
bits    GRBM_CNTL                                            READ_TIMEOUT                              0  8
bits    GRBM_CNTL                                            REPORT_LAST_RDERR                        31  1
bits    GRBM_STATUS                                          ME0PIPE0_CMDFIFO_AVAIL                    0  4
bits    GRBM_STATUS                                          SDMA_RQ_PENDING                           6  1
bits    GRBM_STATUS                                          ME0PIPE0_CF_RQ_PENDING                    7  1
bits    GRBM_STATUS                                          ME0PIPE0_PF_RQ_PENDING                    8  1
bits    GRBM_STATUS                                          GDS_DMA_RQ_PENDING                        9  1
bits    GRBM_STATUS                                          DB_CLEAN                                 12  1
bits    GRBM_STATUS                                          CB_CLEAN                                 13  1
bits    GRBM_STATUS                                          TA_BUSY                                  14  1
bits    GRBM_STATUS                                          GDS_BUSY                                 15  1
bits    GRBM_STATUS                                          GE_BUSY_NO_DMA                           16  1
bits    GRBM_STATUS                                          SX_BUSY                                  20  1
bits    GRBM_STATUS                                          GE_BUSY                                  21  1
bits    GRBM_STATUS                                          SPI_BUSY                                 22  1
bits    GRBM_STATUS                                          BCI_BUSY                                 23  1
bits    GRBM_STATUS                                          SC_BUSY                                  24  1
bits    GRBM_STATUS                                          PA_BUSY                                  25  1
bits    GRBM_STATUS                                          DB_BUSY                                  26  1
bits    GRBM_STATUS                                          ANY_ACTIVE                               27  1
bits    GRBM_STATUS                                          CP_COHERENCY_BUSY                        28  1
bits    GRBM_STATUS                                          CP_BUSY                                  29  1
bits    GRBM_STATUS                                          CB_BUSY                                  30  1
bits    GRBM_STATUS                                          GUI_ACTIVE                               31  1
bits    GRBM_STATUS2                                         ME0PIPE1_CMDFIFO_AVAIL                    0  4
bits    GRBM_STATUS2                                         ME0PIPE1_CF_RQ_PENDING                    4  1
bits    GRBM_STATUS2                                         ME0PIPE1_PF_RQ_PENDING                    5  1
bits    GRBM_STATUS2                                         ME1PIPE0_RQ_PENDING                       6  1
bits    GRBM_STATUS2                                         ME1PIPE1_RQ_PENDING                       7  1
bits    GRBM_STATUS2                                         ME1PIPE2_RQ_PENDING                       8  1
bits    GRBM_STATUS2                                         ME1PIPE3_RQ_PENDING                       9  1
bits    GRBM_STATUS2                                         RLC_RQ_PENDING                           14  1
bits    GRBM_STATUS2                                         UTCL2_BUSY                               15  1
bits    GRBM_STATUS2                                         EA_BUSY                                  16  1
bits    GRBM_STATUS2                                         RMI_BUSY                                 17  1
bits    GRBM_STATUS2                                         UTCL2_RQ_PENDING                         18  1
bits    GRBM_STATUS2                                         SDMA_SCH_RQ_PENDING                      19  1
bits    GRBM_STATUS2                                         EA_LINK_BUSY                             20  1
bits    GRBM_STATUS2                                         SDMA_BUSY                                21  1
bits    GRBM_STATUS2                                         SDMA0_RQ_PENDING                         22  1
bits    GRBM_STATUS2                                         SDMA1_RQ_PENDING                         23  1
bits    GRBM_STATUS2                                         RLC_BUSY                                 26  1
bits    GRBM_STATUS2                                         TCP_BUSY                                 27  1
bits    GRBM_STATUS2                                         CPF_BUSY                                 28  1
bits    GRBM_STATUS2                                         CPC_BUSY                                 29  1
bits    GRBM_STATUS2                                         CPG_BUSY                                 30  1
bits    GRBM_STATUS_SE0                                      DB_CLEAN                                  1  1
bits    GRBM_STATUS_SE0                                      CB_CLEAN                                  2  1
bits    GRBM_STATUS_SE0                                      UTCL1_BUSY                                3  1
bits    GRBM_STATUS_SE0                                      TCP_BUSY                                  4  1
bits    GRBM_STATUS_SE0                                      GL1CC_BUSY                                5  1
bits    GRBM_STATUS_SE0                                      GL1H_BUSY                                 6  1
bits    GRBM_STATUS_SE0                                      PC_BUSY                                   7  1
bits    GRBM_STATUS_SE0                                      SEDC_BUSY                                 8  1
bits    GRBM_STATUS_SE0                                      RMI_BUSY                                 21  1
bits    GRBM_STATUS_SE0                                      BCI_BUSY                                 22  1
bits    GRBM_STATUS_SE0                                      PA_BUSY                                  24  1
bits    GRBM_STATUS_SE0                                      TA_BUSY                                  25  1
bits    GRBM_STATUS_SE0                                      SX_BUSY                                  26  1
bits    GRBM_STATUS_SE0                                      SPI_BUSY                                 27  1
bits    GRBM_STATUS_SE0                                      SC_BUSY                                  29  1
bits    GRBM_STATUS_SE0                                      DB_BUSY                                  30  1
bits    GRBM_STATUS_SE0                                      CB_BUSY                                  31  1
bits    GRBM_STATUS_SE1                                      DB_CLEAN                                  1  1
bits    GRBM_STATUS_SE1                                      CB_CLEAN                                  2  1
bits    GRBM_STATUS_SE1                                      UTCL1_BUSY                                3  1
bits    GRBM_STATUS_SE1                                      TCP_BUSY                                  4  1
bits    GRBM_STATUS_SE1                                      GL1CC_BUSY                                5  1
bits    GRBM_STATUS_SE1                                      GL1H_BUSY                                 6  1
bits    GRBM_STATUS_SE1                                      PC_BUSY                                   7  1
bits    GRBM_STATUS_SE1                                      SEDC_BUSY                                 8  1
bits    GRBM_STATUS_SE1                                      RMI_BUSY                                 21  1
bits    GRBM_STATUS_SE1                                      BCI_BUSY                                 22  1
bits    GRBM_STATUS_SE1                                      PA_BUSY                                  24  1
bits    GRBM_STATUS_SE1                                      TA_BUSY                                  25  1
bits    GRBM_STATUS_SE1                                      SX_BUSY                                  26  1
bits    GRBM_STATUS_SE1                                      SPI_BUSY                                 27  1
bits    GRBM_STATUS_SE1                                      SC_BUSY                                  29  1
bits    GRBM_STATUS_SE1                                      DB_BUSY                                  30  1
bits    GRBM_STATUS_SE1                                      CB_BUSY                                  31  1
bits    GRBM_STATUS3                                         GRBM_RLC_INTR_CREDIT_PENDING              5  1
bits    GRBM_STATUS3                                         GRBM_CPF_INTR_CREDIT_PENDING              7  1
bits    GRBM_STATUS3                                         MESPIPE0_RQ_PENDING                       8  1
bits    GRBM_STATUS3                                         MESPIPE1_RQ_PENDING                       9  1
bits    GRBM_STATUS3                                         PH_BUSY                                  13  1
bits    GRBM_STATUS3                                         CH_BUSY                                  14  1
bits    GRBM_STATUS3                                         GL2CC_BUSY                               15  1
bits    GRBM_STATUS3                                         GL1CC_BUSY                               16  1
bits    GRBM_STATUS3                                         SEDC_BUSY                                25  1
bits    GRBM_STATUS3                                         PC_BUSY                                  26  1
bits    GRBM_STATUS3                                         GL1H_BUSY                                27  1
bits    GRBM_STATUS3                                         GUS_LINK_BUSY                            28  1
bits    GRBM_STATUS3                                         GUS_BUSY                                 29  1
bits    GRBM_STATUS3                                         UTCL1_BUSY                               30  1
bits    GRBM_STATUS3                                         PMM_BUSY                                 31  1
bits    GRBM_SOFT_RESET                                      SOFT_RESET_CP                             0  1
bits    GRBM_SOFT_RESET                                      SOFT_RESET_RLC                            2  1
bits    GRBM_SOFT_RESET                                      SOFT_RESET_UTCL2                         15  1
bits    GRBM_SOFT_RESET                                      SOFT_RESET_GFX                           16  1
bits    GRBM_SOFT_RESET                                      SOFT_RESET_CPF                           17  1
bits    GRBM_SOFT_RESET                                      SOFT_RESET_CPC                           18  1
bits    GRBM_SOFT_RESET                                      SOFT_RESET_CPG                           19  1
bits    GRBM_SOFT_RESET                                      SOFT_RESET_CAC                           20  1
bits    GRBM_SOFT_RESET                                      SOFT_RESET_EA                            22  1
bits    GRBM_SOFT_RESET                                      SOFT_RESET_SDMA0                         23  1
bits    GRBM_SOFT_RESET                                      SOFT_RESET_SDMA1                         24  1
bits    GRBM_GFX_CLKEN_CNTL                                  PREFIX_DELAY_CNT                          0  4
bits    GRBM_GFX_CLKEN_CNTL                                  POST_DELAY_CNT                            8  5
bits    GRBM_WAIT_IDLE_CLOCKS                                WAIT_IDLE_CLOCKS                          0  8
bits    GRBM_STATUS_SE2                                      DB_CLEAN                                  1  1
bits    GRBM_STATUS_SE2                                      CB_CLEAN                                  2  1
bits    GRBM_STATUS_SE2                                      UTCL1_BUSY                                3  1
bits    GRBM_STATUS_SE2                                      TCP_BUSY                                  4  1
bits    GRBM_STATUS_SE2                                      GL1CC_BUSY                                5  1
bits    GRBM_STATUS_SE2                                      GL1H_BUSY                                 6  1
bits    GRBM_STATUS_SE2                                      PC_BUSY                                   7  1
bits    GRBM_STATUS_SE2                                      SEDC_BUSY                                 8  1
bits    GRBM_STATUS_SE2                                      RMI_BUSY                                 21  1
bits    GRBM_STATUS_SE2                                      BCI_BUSY                                 22  1
bits    GRBM_STATUS_SE2                                      PA_BUSY                                  24  1
bits    GRBM_STATUS_SE2                                      TA_BUSY                                  25  1
bits    GRBM_STATUS_SE2                                      SX_BUSY                                  26  1
bits    GRBM_STATUS_SE2                                      SPI_BUSY                                 27  1
bits    GRBM_STATUS_SE2                                      SC_BUSY                                  29  1
bits    GRBM_STATUS_SE2                                      DB_BUSY                                  30  1
bits    GRBM_STATUS_SE2                                      CB_BUSY                                  31  1
bits    GRBM_STATUS_SE3                                      DB_CLEAN                                  1  1
bits    GRBM_STATUS_SE3                                      CB_CLEAN                                  2  1
bits    GRBM_STATUS_SE3                                      UTCL1_BUSY                                3  1
bits    GRBM_STATUS_SE3                                      TCP_BUSY                                  4  1
bits    GRBM_STATUS_SE3                                      GL1CC_BUSY                                5  1
bits    GRBM_STATUS_SE3                                      GL1H_BUSY                                 6  1
bits    GRBM_STATUS_SE3                                      PC_BUSY                                   7  1
bits    GRBM_STATUS_SE3                                      SEDC_BUSY                                 8  1
bits    GRBM_STATUS_SE3                                      RMI_BUSY                                 21  1
bits    GRBM_STATUS_SE3                                      BCI_BUSY                                 22  1
bits    GRBM_STATUS_SE3                                      PA_BUSY                                  24  1
bits    GRBM_STATUS_SE3                                      TA_BUSY                                  25  1
bits    GRBM_STATUS_SE3                                      SX_BUSY                                  26  1
bits    GRBM_STATUS_SE3                                      SPI_BUSY                                 27  1
bits    GRBM_STATUS_SE3                                      SC_BUSY                                  29  1
bits    GRBM_STATUS_SE3                                      DB_BUSY                                  30  1
bits    GRBM_STATUS_SE3                                      CB_BUSY                                  31  1
bits    GRBM_STATUS_SE4                                      DB_CLEAN                                  1  1
bits    GRBM_STATUS_SE4                                      CB_CLEAN                                  2  1
bits    GRBM_STATUS_SE4                                      UTCL1_BUSY                                3  1
bits    GRBM_STATUS_SE4                                      TCP_BUSY                                  4  1
bits    GRBM_STATUS_SE4                                      GL1CC_BUSY                                5  1
bits    GRBM_STATUS_SE4                                      GL1H_BUSY                                 6  1
bits    GRBM_STATUS_SE4                                      PC_BUSY                                   7  1
bits    GRBM_STATUS_SE4                                      SEDC_BUSY                                 8  1
bits    GRBM_STATUS_SE4                                      RMI_BUSY                                 21  1
bits    GRBM_STATUS_SE4                                      BCI_BUSY                                 22  1
bits    GRBM_STATUS_SE4                                      PA_BUSY                                  24  1
bits    GRBM_STATUS_SE4                                      TA_BUSY                                  25  1
bits    GRBM_STATUS_SE4                                      SX_BUSY                                  26  1
bits    GRBM_STATUS_SE4                                      SPI_BUSY                                 27  1
bits    GRBM_STATUS_SE4                                      SC_BUSY                                  29  1
bits    GRBM_STATUS_SE4                                      DB_BUSY                                  30  1
bits    GRBM_STATUS_SE4                                      CB_BUSY                                  31  1
bits    GRBM_STATUS_SE5                                      DB_CLEAN                                  1  1
bits    GRBM_STATUS_SE5                                      CB_CLEAN                                  2  1
bits    GRBM_STATUS_SE5                                      UTCL1_BUSY                                3  1
bits    GRBM_STATUS_SE5                                      TCP_BUSY                                  4  1
bits    GRBM_STATUS_SE5                                      GL1CC_BUSY                                5  1
bits    GRBM_STATUS_SE5                                      GL1H_BUSY                                 6  1
bits    GRBM_STATUS_SE5                                      PC_BUSY                                   7  1
bits    GRBM_STATUS_SE5                                      SEDC_BUSY                                 8  1
bits    GRBM_STATUS_SE5                                      RMI_BUSY                                 21  1
bits    GRBM_STATUS_SE5                                      BCI_BUSY                                 22  1
bits    GRBM_STATUS_SE5                                      PA_BUSY                                  24  1
bits    GRBM_STATUS_SE5                                      TA_BUSY                                  25  1
bits    GRBM_STATUS_SE5                                      SX_BUSY                                  26  1
bits    GRBM_STATUS_SE5                                      SPI_BUSY                                 27  1
bits    GRBM_STATUS_SE5                                      SC_BUSY                                  29  1
bits    GRBM_STATUS_SE5                                      DB_BUSY                                  30  1
bits    GRBM_STATUS_SE5                                      CB_BUSY                                  31  1
bits    GB_ADDR_CONFIG                                       NUM_PIPES                                 0  3
bits    GB_ADDR_CONFIG                                       PIPE_INTERLEAVE_SIZE                      3  3
bits    GB_ADDR_CONFIG                                       MAX_COMPRESSED_FRAGS                      6  2
bits    GB_ADDR_CONFIG                                       NUM_PKRS                                  8  3
bits    GB_ADDR_CONFIG                                       NUM_SHADER_ENGINES                       19  2
bits    GB_ADDR_CONFIG                                       NUM_RB_PER_SE                            26  2
bits    CC_GC_SA_UNIT_DISABLE                                SA_DISABLE                                8 16
bits    GC_USER_SA_UNIT_DISABLE                              SA_DISABLE                                8 16
bits    CC_RB_BACKEND_DISABLE                                RESERVED                                  2  2
bits    CC_RB_BACKEND_DISABLE                                BACKEND_DISABLE                           4 28
bits    GC_USER_RB_BACKEND_DISABLE                           BACKEND_DISABLE                           4 28
bits    CC_GC_SHADER_ARRAY_CONFIG                            INACTIVE_WGPS                            16 16
bits    GC_USER_SHADER_ARRAY_CONFIG                          INACTIVE_WGPS                            16 16
bits    CGTS_TCC_DISABLE                                     HI_TCC_DISABLE                            8  8
bits    CGTS_TCC_DISABLE                                     TCC_DISABLE                              16 16
bits    CGTS_USER_TCC_DISABLE                                HI_TCC_DISABLE                            8  8
bits    CGTS_USER_TCC_DISABLE                                TCC_DISABLE                              16 16
bits    TA_CNTL2                                             POINT_SAMPLE_ACCEL_DIS                   16  1
bits    TA_CNTL2                                             TRUNCATE_COORD_MODE                      18  1
bits    TA_CNTL2                                             ELIMINATE_UNLIT_QUAD_DIS                 19  1
bits    TA_CNTL_AUX                                          SCOAL_DSWIZZLE_N                          0  1
bits    TA_CNTL_AUX                                          DEPTH_AS_PITCH_DIS                        1  1
bits    TA_CNTL_AUX                                          CORNER_SAMPLES_MIN_DIM                    2  1
bits    TA_CNTL_AUX                                          OVERRIDE_QUAD_MODE_DIS                    3  1
bits    TA_CNTL_AUX                                          DERIV_ADJUST_DIS                          4  1
bits    TA_CNTL_AUX                                          TFAULT_EN_OVERRIDE                        5  1
bits    TA_CNTL_AUX                                          GATHERH_DST_SEL                           6  1
bits    TA_CNTL_AUX                                          DISABLE_GATHER4_BC_SWIZZLE                7  1
bits    TA_CNTL_AUX                                          ANISO_MAG_STEP_CLAMP                      8  1
bits    TA_CNTL_AUX                                          AUTO_ALIGN_FORMAT                         9  1
bits    TA_CNTL_AUX                                          ANISO_HALF_THRESH                        10  2
bits    TA_CNTL_AUX                                          ANISO_ERROR_FP_VBIAS                     12  1
bits    TA_CNTL_AUX                                          ANISO_STEP_ORDER                         13  1
bits    TA_CNTL_AUX                                          ANISO_STEP                               14  1
bits    TA_CNTL_AUX                                          MINMAG_UNNORM                            15  1
bits    TA_CNTL_AUX                                          ANISO_WEIGHT_MODE                        16  1
bits    TA_CNTL_AUX                                          ANISO_RATIO_LUT                          17  1
bits    TA_CNTL_AUX                                          ANISO_TAP                                18  1
bits    TA_CNTL_AUX                                          DETERMINISM_RESERVED_DISABLE             20  1
bits    TA_CNTL_AUX                                          DETERMINISM_OPCODE_STRICT_DISABLE        21  1
bits    TA_CNTL_AUX                                          DETERMINISM_MISC_DISABLE                 22  1
bits    TA_CNTL_AUX                                          DETERMINISM_SAMPLE_C_DFMT_DISABLE        23  1
bits    TA_CNTL_AUX                                          DETERMINISM_SAMPLER_MSAA_DISABLE         24  1
bits    TA_CNTL_AUX                                          DETERMINISM_WRITEOP_READFMT_DISABLE      25  1
bits    TA_CNTL_AUX                                          DETERMINISM_DFMT_NFMT_DISABLE            26  1
bits    TA_CNTL_AUX                                          CUBEMAP_SLICE_CLAMP                      28  1
bits    TA_CNTL_AUX                                          TRUNC_SMALL_NEG                          29  1
bits    TA_CNTL_AUX                                          ARRAY_ROUND_MODE                         30  2
bits    TCP_CNTL2                                            LS_DISABLE_CLOCKS                         0  8
bits    TCP_CNTL2                                            TCP_FMT_MGCG_DISABLE                      8  1
bits    TCP_CNTL2                                            TCPF_LATENCY_BYPASS_DISABLE               9  1
bits    TCP_CNTL2                                            TCP_WRITE_DATA_MGCG_DISABLE              10  1
bits    TCP_CNTL2                                            TCP_INNER_BLOCK_MGCG_DISABLE             11  1
bits    TCP_CNTL2                                            TCP_ADRS_IMG_CALC_MGCG_DISABLE           12  1
bits    TCP_CNTL2                                            V64_COMBINE_ENABLE                       13  1
bits    TCP_CNTL2                                            TAGRAM_ADDR_SWIZZLE_DISABLE              14  1
bits    TCP_CNTL2                                            RETURN_ORDER_OVERRIDE                    15  1
bits    TCP_CNTL2                                            POWER_OPT_DISABLE                        16  1
bits    TCP_CNTL2                                            GCR_RSP_FGCG_DISABLE                     17  1
bits    TCP_CNTL2                                            PERF_EN_OVERRIDE                         18  2
bits    TCP_CNTL2                                            TC_TD_RAM_CLKEN_DISABLE                  20  1
bits    TCP_CNTL2                                            TC_TD_DATA_CLKEN_DISABLE                 21  1
bits    TCP_CNTL2                                            TCP_GL1_REQ_CLKEN_DISABLE                22  1
bits    TCP_CNTL2                                            TCP_GL1R_SRC_CLKEN_DISABLE               23  1
bits    TCP_CNTL2                                            SPARE_BIT                                26  1
bits    TCP_CNTL2                                            TAGRAM_XY_BIAS_OVERRIDE                  27  2
bits    TCP_CNTL2                                            TCP_REQ_MGCG_DISABLE                     29  1
bits    TCP_CNTL2                                            TCP_MISS_MGCG_DISABLE                    30  1
bits    TCP_CNTL2                                            DISABLE_MIPMAP_PARAM_CALC_SELF_GATING    31  1
bits    PA_SC_TILE_STEERING_OVERRIDE                         ENABLE                                    0  1
bits    PA_SC_TILE_STEERING_OVERRIDE                         NUM_SC                                   12  2
bits    PA_SC_TILE_STEERING_OVERRIDE                         NUM_RB_PER_SC                            16  2
bits    PA_SC_TILE_STEERING_OVERRIDE                         NUM_PACKER_PER_SC                        20  2
bits    PA_SC_ENHANCE_3                                      FORCE_USE_OF_SC_CENTROID_DATA             0  1
bits    PA_SC_ENHANCE_3                                      DISABLE_RB_MASK_COPY_FOR_NONP2_SA_PAIR_HARVEST  2  1
bits    PA_SC_ENHANCE_3                                      FORCE_PBB_WORKLOAD_MODE_TO_ZERO           3  1
bits    PA_SC_ENHANCE_3                                      DISABLE_PKR_BCI_QUAD_NEW_PRIM_DATA_LOAD_OPTIMIZATION  4  1
bits    PA_SC_ENHANCE_3                                      DISABLE_CP_CONTEXT_DONE_PERFCOUNT_SAMPLE_EN  5  1
bits    PA_SC_ENHANCE_3                                      ENABLE_SINGLE_PA_EOPKT_FIRST_PHASE_FILTER  6  1
bits    PA_SC_ENHANCE_3                                      ENABLE_SINGLE_PA_EOPKT_LAST_PHASE_FILTER  7  1
bits    PA_SC_ENHANCE_3                                      ENABLE_SINGLE_PA_EOPKT_LAST_PHASE_FILTER_FOR_PBB_BINNED_PRIMS  8  1
bits    PA_SC_ENHANCE_3                                      DISABLE_SET_VPZ_DIRTY_EOPKT_LAST_PHASE_ONLY  9  1
bits    PA_SC_ENHANCE_3                                      DISABLE_PBB_EOP_OPTIMIZATION_WITH_SAME_CONTEXT_BATCHES 10  1
bits    PA_SC_ENHANCE_3                                      DISABLE_FAST_NULL_PRIM_OPTIMIZATION      11  1
bits    PA_SC_ENHANCE_3                                      USE_PBB_PRIM_STORAGE_WHEN_STALLED        12  1
bits    PA_SC_ENHANCE_3                                      DISABLE_LIGHT_VOLUME_RENDERING_OPTIMIZATION 13  1
bits    PA_SC_ENHANCE_3                                      DISABLE_ZPRE_PASS_OPTIMIZATION           14  1
bits    PA_SC_ENHANCE_3                                      DISABLE_EVENT_INCLUSION_IN_CONTEXT_STATES_PER_BIN 15  1
bits    PA_SC_ENHANCE_3                                      DISABLE_PIXEL_WAIT_SYNC_COUNTERS         16  1
bits    PA_SC_ENHANCE_3                                      DISABLE_SC_CPG_PSINVOC_SEDC_ISOLATION_ACCUM 17  1
bits    PA_SC_ENHANCE_3                                      DISABLE_SC_QP_VRS_RATE_FB_FINE_CLOCK_GATE 18  1
bits    PA_SC_ENHANCE_3                                      DISABLE_SC_QP_VRS_RATE_CACHE_RD_FINE_CLOCK_GATE 19  1
bits    PA_SC_ENHANCE_3                                      DISABLE_PKR_FORCE_EOV_MAX_REZ_CNT_FOR_SPI_BACKPRESSURE_ONLY 20  1
bits    PA_SC_ENHANCE_3                                      DISABLE_PKR_FORCE_EOV_MAX_CLK_CNT_FOR_SPI_BACKPRESSURE_ONLY 21  1
bits    PA_SC_ENHANCE_3                                      DO_NOT_INCLUDE_OREO_WAVEID_IN_FORCE_EOV_MAX_CNT_DISABLE 22  1
bits    PA_SC_ENHANCE_3                                      DISABLE_PWS_PRE_DEPTH_WAIT_SYNC_VPZ_INSERTION 23  1
bits    PA_SC_ENHANCE_3                                      PKR_CNT_FORCE_EOV_AT_QS_EMPTY_ONLY       24  1
bits    PA_SC_ENHANCE_3                                      PKR_S0_FORCE_EOV_STALL                   25  1
bits    PA_SC_ENHANCE_3                                      PKR_S1_FORCE_EOV_STALL                   26  1
bits    PA_SC_ENHANCE_3                                      PKR_S2_FORCE_EOV_STALL                   27  1
bits    PA_SC_ENHANCE_3                                      ECO_SPARE0                               28  1
bits    PA_SC_ENHANCE_3                                      ECO_SPARE1                               29  1
bits    PA_SC_ENHANCE_3                                      ECO_SPARE2                               30  1
bits    PA_SC_ENHANCE_3                                      ECO_SPARE3                               31  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             FORCE_SC_VRS_RATE_FINE                    0  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             FORCE_SC_VRS_RATE_FINE_SHADER_KILL_ENABLE  1  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             FORCE_SC_VRS_RATE_FINE_MASK_OPS_ENABLE    2  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             FORCE_SC_VRS_RATE_FINE_RATE_16XAA         3  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             FORCE_SC_VRS_RATE_FINE_Z_OR_STENCIL       4  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             FORCE_SC_VRS_RATE_FINE_PRE_SHADER_DEPTH_COVERAGE_ENABLED  5  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             FORCE_SC_VRS_RATE_FINE_POST_DEPTH_IMPORT  6  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             FORCE_SC_VRS_RATE_FINE_POPS               7  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             USE_ONLY_VRS_RATE_FINE_CFG                8  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             DISABLE_SSAA_VRS_RATE_NORMALIZATION      12  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             DISABLE_PS_ITER_RATE_COMBINER_PASSTHRU_OVERRIDE 15  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             DISABLE_CMASK_RATE_HINT_FORCE_ZERO_OVERRIDE 19  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             DISABLE_SSAA_DETAIL_TO_EXPOSED_RATE_CLAMPING 20  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             VRS_ECO_SPARE_0                          21  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             VRS_ECO_SPARE_1                          22  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             VRS_ECO_SPARE_2                          23  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             VRS_ECO_SPARE_3                          24  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             VRS_ECO_SPARE_4                          25  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             VRS_ECO_SPARE_5                          26  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             VRS_ECO_SPARE_6                          27  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             VRS_ECO_SPARE_7                          28  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             VRS_ECO_SPARE_8                          29  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             VRS_ECO_SPARE_9                          30  1
bits    PA_SC_VRS_SURFACE_CNTL_1                             VRS_ECO_SPARE_10                         31  1
bits    PA_CL_CNTL_STATUS                                    CL_BUSY                                  31  1
bits    PA_CL_ENHANCE                                        CLIP_VTX_REORDER_ENA                      0  1
bits    PA_CL_ENHANCE                                        NUM_CLIP_SEQ                              1  2
bits    PA_CL_ENHANCE                                        CLIPPED_PRIM_SEQ_STALL                    3  1
bits    PA_CL_ENHANCE                                        VE_NAN_PROC_DISABLE                       4  1
bits    PA_CL_ENHANCE                                        IGNORE_PIPELINE_RESET                     6  1
bits    PA_CL_ENHANCE                                        KILL_INNER_EDGE_FLAGS                     7  1
bits    PA_CL_ENHANCE                                        NGG_PA_TO_ALL_SC                          8  1
bits    PA_CL_ENHANCE                                        TC_LATENCY_TIME_STAMP_RESOLUTION          9  2
bits    PA_CL_ENHANCE                                        NGG_BYPASS_PRIM_FILTER                   11  1
bits    PA_CL_ENHANCE                                        NGG_SIDEBAND_MEMORY_DEPTH                12  2
bits    PA_CL_ENHANCE                                        NGG_PRIM_INDICES_FIFO_DEPTH              14  3
bits    PA_CL_ENHANCE                                        PROG_NEAR_CLIP_PLANE_ENABLE              17  1
bits    PA_CL_ENHANCE                                        POLY_INNER_EDGE_FLAG_DISABLE             18  1
bits    PA_CL_ENHANCE                                        TC_REQUEST_PERF_CNTR_ENABLE              19  1
bits    PA_CL_ENHANCE                                        DISABLE_PA_PH_INTF_FINE_CLOCK_GATE       20  1
bits    PA_CL_ENHANCE                                        DISABLE_PA_SX_REQ_INTF_FINE_CLOCK_GATE   21  1
bits    PA_CL_ENHANCE                                        ENABLE_PA_RATE_CNTL                      22  1
bits    PA_CL_ENHANCE                                        CLAMP_NEGATIVE_BB_TO_ZERO                23  1
bits    PA_CL_ENHANCE                                        ECO_SPARE3                               28  1
bits    PA_CL_ENHANCE                                        ECO_SPARE2                               29  1
bits    PA_CL_ENHANCE                                        ECO_SPARE1                               30  1
bits    PA_CL_ENHANCE                                        ECO_SPARE0                               31  1
bits    GL2C_CTRL3                                           METADATA_MTYPE_COHERENCY                  0  2
bits    GL2C_CTRL3                                           METADATA_NOFILL                           3  1
bits    GL2C_CTRL3                                           METADATA_NEXT_CL_PREFETCH                 4  1
bits    GL2C_CTRL3                                           BANK_LINEAR_HASH_MODE                     5  1
bits    GL2C_CTRL3                                           HTILE_TO_HI_PRIORITY                      6  1
bits    GL2C_CTRL3                                           UNCACHED_WRITE_ATOMIC_TO_UC_WRITE         7  1
bits    GL2C_CTRL3                                           IO_CHANNEL_ENABLE                         8  1
bits    GL2C_CTRL3                                           FMASK_TO_HI_PRIORITY                      9  1
bits    GL2C_CTRL3                                           DCC_CMASK_TO_HI_PRIORITY                 10  1
bits    GL2C_CTRL3                                           BANK_LINEAR_HASH_ENABLE                  11  1
bits    GL2C_CTRL3                                           HASH_256B_ENABLE                         12  1
bits    GL2C_CTRL3                                           DECOMP_NBC_IND64_DISABLE                 13  1
bits    GL2C_CTRL3                                           FORCE_READ_ON_WRITE_OP                   14  1
bits    GL2C_CTRL3                                           FGCG_OVERRIDE                            15  1
bits    GL2C_CTRL3                                           FORCE_MTYPE_UC                           16  1
bits    GL2C_CTRL3                                           DGPU_SHARED_MODE                         17  1
bits    GL2C_CTRL3                                           WRITE_SET_SECTOR_FULLY_WRITTEN           18  1
bits    GL2C_CTRL3                                           EA_READ_SIZE_LIMIT                       19  1
bits    GL2C_CTRL3                                           READ_BYPASS_AS_UC                        20  1
bits    GL2C_CTRL3                                           WB_OPT_ENABLE                            21  1
bits    GL2C_CTRL3                                           WB_OPT_BURST_MAX_COUNT                   22  2
bits    GL2C_CTRL3                                           SET_GROUP_LINEAR_HASH_ENABLE             24  1
bits    GL2C_CTRL3                                           EA_GMI_DISABLE                           25  1
bits    GL2C_CTRL3                                           SQC_TO_HI_PRIORITY                       26  1
bits    GL2C_CTRL3                                           INF_NAN_CLAMP                            27  1
bits    GL2C_CTRL3                                           SCRATCH                                  28  4
bits    CGTT_GS_NGG_CLK_CTRL                                 ON_DELAY                                  0  4
bits    CGTT_GS_NGG_CLK_CTRL                                 OFF_HYSTERESIS                            4  8
bits    CGTT_GS_NGG_CLK_CTRL                                 PERF_ENABLE                              15  1
bits    CGTT_GS_NGG_CLK_CTRL                                 SOFT_STALL_OVERRIDE6                     17  1
bits    CGTT_GS_NGG_CLK_CTRL                                 SOFT_STALL_OVERRIDE5                     18  1
bits    CGTT_GS_NGG_CLK_CTRL                                 SOFT_STALL_OVERRIDE4                     19  1
bits    CGTT_GS_NGG_CLK_CTRL                                 SOFT_STALL_OVERRIDE3                     20  1
bits    CGTT_GS_NGG_CLK_CTRL                                 SOFT_STALL_OVERRIDE2                     21  1
bits    CGTT_GS_NGG_CLK_CTRL                                 SOFT_STALL_OVERRIDE1                     22  1
bits    CGTT_GS_NGG_CLK_CTRL                                 SOFT_STALL_OVERRIDE0                     23  1
bits    CGTT_GS_NGG_CLK_CTRL                                 SOFT_OVERRIDE7                           24  1
bits    CGTT_GS_NGG_CLK_CTRL                                 SOFT_OVERRIDE6                           25  1
bits    CGTT_GS_NGG_CLK_CTRL                                 SOFT_OVERRIDE5                           26  1
bits    CGTT_GS_NGG_CLK_CTRL                                 PERF_OVERRIDE                            27  1
bits    CGTT_GS_NGG_CLK_CTRL                                 PRIMGEN_OVERRIDE                         28  1
bits    CGTT_GS_NGG_CLK_CTRL                                 REG_OVERRIDE                             31  1
bits    CPF_GCR_CNTL                                         GCR_GL_CMD                                0 19
bits    SH_MEM_CONFIG                                        ADDRESS_MODE                              0  1
bits    SH_MEM_CONFIG                                        ALIGNMENT_MODE                            2  2
bits    SH_MEM_CONFIG                                        INITIAL_INST_PREFETCH                    14  2
bits    SH_MEM_CONFIG                                        ICACHE_USE_GL1                           18  1
bits    SH_MEM_BASES                                         PRIVATE_BASE                              0 16
bits    SH_MEM_BASES                                         SHARED_BASE                              16 16
bits    SPI_GDBG_PER_VMID_CNTL                               STALL_VMID                                0  1
bits    SPI_GDBG_PER_VMID_CNTL                               LAUNCH_MODE                               1  2
bits    SPI_GDBG_PER_VMID_CNTL                               TRAP_EN                                   3  1
bits    SPI_GDBG_PER_VMID_CNTL                               EXCP_EN                                   4  9
bits    SPI_GDBG_PER_VMID_CNTL                               EXCP_REPLACE                             13  1
bits    SPI_GDBG_PER_VMID_CNTL                               TRAP_ON_START                            14  1
bits    SPI_GDBG_PER_VMID_CNTL                               TRAP_ON_END                              15  1
bits    SPI_COMPUTE_QUEUE_RESET                              RESET                                     0  1
bits    GDS_VMID0_BASE                                       BASE                                      0 16
bits    GDS_VMID0_BASE                                       UNUSED                                   16 16
bits    GDS_VMID0_SIZE                                       SIZE                                      0 17
bits    GDS_VMID0_SIZE                                       UNUSED                                   17 15
bits    GDS_VMID1_BASE                                       BASE                                      0 16
bits    GDS_VMID1_BASE                                       UNUSED                                   16 16
bits    GDS_VMID1_SIZE                                       SIZE                                      0 17
bits    GDS_VMID1_SIZE                                       UNUSED                                   17 15
bits    GDS_VMID2_BASE                                       BASE                                      0 16
bits    GDS_VMID2_BASE                                       UNUSED                                   16 16
bits    GDS_VMID2_SIZE                                       SIZE                                      0 17
bits    GDS_VMID2_SIZE                                       UNUSED                                   17 15
bits    GDS_VMID3_BASE                                       BASE                                      0 16
bits    GDS_VMID3_BASE                                       UNUSED                                   16 16
bits    GDS_VMID3_SIZE                                       SIZE                                      0 17
bits    GDS_VMID3_SIZE                                       UNUSED                                   17 15
bits    GDS_VMID4_BASE                                       BASE                                      0 16
bits    GDS_VMID4_BASE                                       UNUSED                                   16 16
bits    GDS_VMID4_SIZE                                       SIZE                                      0 17
bits    GDS_VMID4_SIZE                                       UNUSED                                   17 15
bits    GDS_VMID5_BASE                                       BASE                                      0 16
bits    GDS_VMID5_BASE                                       UNUSED                                   16 16
bits    GDS_VMID5_SIZE                                       SIZE                                      0 17
bits    GDS_VMID5_SIZE                                       UNUSED                                   17 15
bits    GDS_VMID6_BASE                                       BASE                                      0 16
bits    GDS_VMID6_BASE                                       UNUSED                                   16 16
bits    GDS_VMID6_SIZE                                       SIZE                                      0 17
bits    GDS_VMID6_SIZE                                       UNUSED                                   17 15
bits    GDS_VMID7_BASE                                       BASE                                      0 16
bits    GDS_VMID7_BASE                                       UNUSED                                   16 16
bits    GDS_VMID7_SIZE                                       SIZE                                      0 17
bits    GDS_VMID7_SIZE                                       UNUSED                                   17 15
bits    GDS_VMID8_BASE                                       BASE                                      0 16
bits    GDS_VMID8_BASE                                       UNUSED                                   16 16
bits    GDS_VMID8_SIZE                                       SIZE                                      0 17
bits    GDS_VMID8_SIZE                                       UNUSED                                   17 15
bits    GDS_VMID9_BASE                                       BASE                                      0 16
bits    GDS_VMID9_BASE                                       UNUSED                                   16 16
bits    GDS_VMID9_SIZE                                       SIZE                                      0 17
bits    GDS_VMID9_SIZE                                       UNUSED                                   17 15
bits    GDS_VMID10_BASE                                      BASE                                      0 16
bits    GDS_VMID10_BASE                                      UNUSED                                   16 16
bits    GDS_VMID10_SIZE                                      SIZE                                      0 17
bits    GDS_VMID10_SIZE                                      UNUSED                                   17 15
bits    GDS_VMID11_BASE                                      BASE                                      0 16
bits    GDS_VMID11_BASE                                      UNUSED                                   16 16
bits    GDS_VMID11_SIZE                                      SIZE                                      0 17
bits    GDS_VMID11_SIZE                                      UNUSED                                   17 15
bits    GDS_VMID12_BASE                                      BASE                                      0 16
bits    GDS_VMID12_BASE                                      UNUSED                                   16 16
bits    GDS_VMID12_SIZE                                      SIZE                                      0 17
bits    GDS_VMID12_SIZE                                      UNUSED                                   17 15
bits    GDS_VMID13_BASE                                      BASE                                      0 16
bits    GDS_VMID13_BASE                                      UNUSED                                   16 16
bits    GDS_VMID13_SIZE                                      SIZE                                      0 17
bits    GDS_VMID13_SIZE                                      UNUSED                                   17 15
bits    GDS_VMID14_BASE                                      BASE                                      0 16
bits    GDS_VMID14_BASE                                      UNUSED                                   16 16
bits    GDS_VMID14_SIZE                                      SIZE                                      0 17
bits    GDS_VMID14_SIZE                                      UNUSED                                   17 15
bits    GDS_VMID15_BASE                                      BASE                                      0 16
bits    GDS_VMID15_BASE                                      UNUSED                                   16 16
bits    GDS_VMID15_SIZE                                      SIZE                                      0 17
bits    GDS_VMID15_SIZE                                      UNUSED                                   17 15
bits    GDS_GWS_VMID0                                        BASE                                      0  6
bits    GDS_GWS_VMID0                                        UNUSED1                                   6 10
bits    GDS_GWS_VMID0                                        SIZE                                     16  7
bits    GDS_GWS_VMID0                                        UNUSED2                                  23  9
bits    GDS_GWS_VMID1                                        BASE                                      0  6
bits    GDS_GWS_VMID1                                        UNUSED1                                   6 10
bits    GDS_GWS_VMID1                                        SIZE                                     16  7
bits    GDS_GWS_VMID1                                        UNUSED2                                  23  9
bits    GDS_GWS_VMID2                                        BASE                                      0  6
bits    GDS_GWS_VMID2                                        UNUSED1                                   6 10
bits    GDS_GWS_VMID2                                        SIZE                                     16  7
bits    GDS_GWS_VMID2                                        UNUSED2                                  23  9
bits    GDS_GWS_VMID3                                        BASE                                      0  6
bits    GDS_GWS_VMID3                                        UNUSED1                                   6 10
bits    GDS_GWS_VMID3                                        SIZE                                     16  7
bits    GDS_GWS_VMID3                                        UNUSED2                                  23  9
bits    GDS_GWS_VMID4                                        BASE                                      0  6
bits    GDS_GWS_VMID4                                        UNUSED1                                   6 10
bits    GDS_GWS_VMID4                                        SIZE                                     16  7
bits    GDS_GWS_VMID4                                        UNUSED2                                  23  9
bits    GDS_GWS_VMID5                                        BASE                                      0  6
bits    GDS_GWS_VMID5                                        UNUSED1                                   6 10
bits    GDS_GWS_VMID5                                        SIZE                                     16  7
bits    GDS_GWS_VMID5                                        UNUSED2                                  23  9
bits    GDS_GWS_VMID6                                        BASE                                      0  6
bits    GDS_GWS_VMID6                                        UNUSED1                                   6 10
bits    GDS_GWS_VMID6                                        SIZE                                     16  7
bits    GDS_GWS_VMID6                                        UNUSED2                                  23  9
bits    GDS_GWS_VMID7                                        BASE                                      0  6
bits    GDS_GWS_VMID7                                        UNUSED1                                   6 10
bits    GDS_GWS_VMID7                                        SIZE                                     16  7
bits    GDS_GWS_VMID7                                        UNUSED2                                  23  9
bits    GDS_GWS_VMID8                                        BASE                                      0  6
bits    GDS_GWS_VMID8                                        UNUSED1                                   6 10
bits    GDS_GWS_VMID8                                        SIZE                                     16  7
bits    GDS_GWS_VMID8                                        UNUSED2                                  23  9
bits    GDS_GWS_VMID9                                        BASE                                      0  6
bits    GDS_GWS_VMID9                                        UNUSED1                                   6 10
bits    GDS_GWS_VMID9                                        SIZE                                     16  7
bits    GDS_GWS_VMID9                                        UNUSED2                                  23  9
bits    GDS_GWS_VMID10                                       BASE                                      0  6
bits    GDS_GWS_VMID10                                       UNUSED1                                   6 10
bits    GDS_GWS_VMID10                                       SIZE                                     16  7
bits    GDS_GWS_VMID10                                       UNUSED2                                  23  9
bits    GDS_GWS_VMID11                                       BASE                                      0  6
bits    GDS_GWS_VMID11                                       UNUSED1                                   6 10
bits    GDS_GWS_VMID11                                       SIZE                                     16  7
bits    GDS_GWS_VMID11                                       UNUSED2                                  23  9
bits    GDS_GWS_VMID12                                       BASE                                      0  6
bits    GDS_GWS_VMID12                                       UNUSED1                                   6 10
bits    GDS_GWS_VMID12                                       SIZE                                     16  7
bits    GDS_GWS_VMID12                                       UNUSED2                                  23  9
bits    GDS_GWS_VMID13                                       BASE                                      0  6
bits    GDS_GWS_VMID13                                       UNUSED1                                   6 10
bits    GDS_GWS_VMID13                                       SIZE                                     16  7
bits    GDS_GWS_VMID13                                       UNUSED2                                  23  9
bits    GDS_GWS_VMID14                                       BASE                                      0  6
bits    GDS_GWS_VMID14                                       UNUSED1                                   6 10
bits    GDS_GWS_VMID14                                       SIZE                                     16  7
bits    GDS_GWS_VMID14                                       UNUSED2                                  23  9
bits    GDS_GWS_VMID15                                       BASE                                      0  6
bits    GDS_GWS_VMID15                                       UNUSED1                                   6 10
bits    GDS_GWS_VMID15                                       SIZE                                     16  7
bits    GDS_GWS_VMID15                                       UNUSED2                                  23  9
bits    GDS_OA_VMID0                                         MASK                                      0 16
bits    GDS_OA_VMID0                                         UNUSED                                   16 16
bits    GDS_OA_VMID1                                         MASK                                      0 16
bits    GDS_OA_VMID1                                         UNUSED                                   16 16
bits    GDS_OA_VMID2                                         MASK                                      0 16
bits    GDS_OA_VMID2                                         UNUSED                                   16 16
bits    GDS_OA_VMID3                                         MASK                                      0 16
bits    GDS_OA_VMID3                                         UNUSED                                   16 16
bits    GDS_OA_VMID4                                         MASK                                      0 16
bits    GDS_OA_VMID4                                         UNUSED                                   16 16
bits    GDS_OA_VMID5                                         MASK                                      0 16
bits    GDS_OA_VMID5                                         UNUSED                                   16 16
bits    GDS_OA_VMID6                                         MASK                                      0 16
bits    GDS_OA_VMID6                                         UNUSED                                   16 16
bits    GDS_OA_VMID7                                         MASK                                      0 16
bits    GDS_OA_VMID7                                         UNUSED                                   16 16
bits    GDS_OA_VMID8                                         MASK                                      0 16
bits    GDS_OA_VMID8                                         UNUSED                                   16 16
bits    GDS_OA_VMID9                                         MASK                                      0 16
bits    GDS_OA_VMID9                                         UNUSED                                   16 16
bits    GDS_OA_VMID10                                        MASK                                      0 16
bits    GDS_OA_VMID10                                        UNUSED                                   16 16
bits    GDS_OA_VMID11                                        MASK                                      0 16
bits    GDS_OA_VMID11                                        UNUSED                                   16 16
bits    GDS_OA_VMID12                                        MASK                                      0 16
bits    GDS_OA_VMID12                                        UNUSED                                   16 16
bits    GDS_OA_VMID13                                        MASK                                      0 16
bits    GDS_OA_VMID13                                        UNUSED                                   16 16
bits    GDS_OA_VMID14                                        MASK                                      0 16
bits    GDS_OA_VMID14                                        UNUSED                                   16 16
bits    GDS_OA_VMID15                                        MASK                                      0 16
bits    GDS_OA_VMID15                                        UNUSED                                   16 16
bits    GDS_COMPUTE_MAX_WAVE_ID                              MAX_WAVE_ID                               0 12
bits    GDS_COMPUTE_MAX_WAVE_ID                              UNUSED                                   12 20
bits    GDS_PROTECTION_FAULT                                 WRITE_DIS                                 0  1
bits    GDS_PROTECTION_FAULT                                 FAULT_DETECTED                            1  1
bits    GDS_PROTECTION_FAULT                                 GRBM                                      2  1
bits    GDS_PROTECTION_FAULT                                 SE_ID                                     3  3
bits    GDS_PROTECTION_FAULT                                 SA_ID                                     6  1
bits    GDS_PROTECTION_FAULT                                 WGP_ID                                    7  4
bits    GDS_PROTECTION_FAULT                                 SIMD_ID                                  11  2
bits    GDS_PROTECTION_FAULT                                 WAVE_ID                                  13  5
bits    GDS_PROTECTION_FAULT                                 ADDRESS                                  18 14
bits    GDS_VM_PROTECTION_FAULT                              WRITE_DIS                                 0  1
bits    GDS_VM_PROTECTION_FAULT                              FAULT_DETECTED                            1  1
bits    GDS_VM_PROTECTION_FAULT                              GWS                                       2  1
bits    GDS_VM_PROTECTION_FAULT                              OA                                        3  1
bits    GDS_VM_PROTECTION_FAULT                              GRBM                                      4  1
bits    GDS_VM_PROTECTION_FAULT                              TMZ                                       5  1
bits    GDS_VM_PROTECTION_FAULT                              UNUSED1                                   6  2
bits    GDS_VM_PROTECTION_FAULT                              VMID                                      8  4
bits    GDS_VM_PROTECTION_FAULT                              UNUSED2                                  12  4
bits    GDS_VM_PROTECTION_FAULT                              ADDRESS                                  16 16
bits    CP_ME_CNTL                                           CE_INVALIDATE_ICACHE                      4  1
bits    CP_ME_CNTL                                           PFP_INVALIDATE_ICACHE                     6  1
bits    CP_ME_CNTL                                           ME_INVALIDATE_ICACHE                      8  1
bits    CP_ME_CNTL                                           PFP_PIPE0_DISABLE                        12  1
bits    CP_ME_CNTL                                           PFP_PIPE1_DISABLE                        13  1
bits    CP_ME_CNTL                                           ME_PIPE0_DISABLE                         14  1
bits    CP_ME_CNTL                                           ME_PIPE1_DISABLE                         15  1
bits    CP_ME_CNTL                                           CE_PIPE0_RESET                           16  1
bits    CP_ME_CNTL                                           CE_PIPE1_RESET                           17  1
bits    CP_ME_CNTL                                           PFP_PIPE0_RESET                          18  1
bits    CP_ME_CNTL                                           PFP_PIPE1_RESET                          19  1
bits    CP_ME_CNTL                                           ME_PIPE0_RESET                           20  1
bits    CP_ME_CNTL                                           ME_PIPE1_RESET                           21  1
bits    CP_ME_CNTL                                           CE_HALT                                  24  1
bits    CP_ME_CNTL                                           CE_STEP                                  25  1
bits    CP_ME_CNTL                                           PFP_HALT                                 26  1
bits    CP_ME_CNTL                                           PFP_STEP                                 27  1
bits    CP_ME_CNTL                                           ME_HALT                                  28  1
bits    CP_ME_CNTL                                           ME_STEP                                  29  1
bits    CP_MEC_CNTL                                          MEC_ME1_PIPE0_RESET                      16  1
bits    CP_MEC_CNTL                                          MEC_ME1_PIPE1_RESET                      17  1
bits    CP_MEC_CNTL                                          MEC_ME1_PIPE2_RESET                      18  1
bits    CP_MEC_CNTL                                          MEC_ME1_PIPE3_RESET                      19  1
bits    CP_MEC_CNTL                                          MEC_ME2_PIPE0_RESET                      20  1
bits    CP_MEC_CNTL                                          MEC_ME2_PIPE1_RESET                      21  1
bits    CP_MEC_CNTL                                          MEC_ME2_PIPE2_RESET                      22  1
bits    CP_MEC_CNTL                                          MEC_ME2_PIPE3_RESET                      23  1
bits    CP_MEC_CNTL                                          MEC_INVALIDATE_ICACHE                    27  1
bits    CP_MEC_CNTL                                          MEC_ME2_HALT                             28  1
bits    CP_MEC_CNTL                                          MEC_ME2_STEP                             29  1
bits    CP_MEC_CNTL                                          MEC_ME1_HALT                             30  1
bits    CP_MEC_CNTL                                          MEC_ME1_STEP                             31  1
bits    CP_MEC_RS64_CNTL                                     MEC_INVALIDATE_ICACHE                     4  1
bits    CP_MEC_RS64_CNTL                                     MEC_PIPE0_RESET                          16  1
bits    CP_MEC_RS64_CNTL                                     MEC_PIPE1_RESET                          17  1
bits    CP_MEC_RS64_CNTL                                     MEC_PIPE2_RESET                          18  1
bits    CP_MEC_RS64_CNTL                                     MEC_PIPE3_RESET                          19  1
bits    CP_MEC_RS64_CNTL                                     MEC_PIPE0_ACTIVE                         26  1
bits    CP_MEC_RS64_CNTL                                     MEC_PIPE1_ACTIVE                         27  1
bits    CP_MEC_RS64_CNTL                                     MEC_PIPE2_ACTIVE                         28  1
bits    CP_MEC_RS64_CNTL                                     MEC_PIPE3_ACTIVE                         29  1
bits    CP_MEC_RS64_CNTL                                     MEC_HALT                                 30  1
bits    CP_MEC_RS64_CNTL                                     MEC_STEP                                 31  1
bits    CP_MES_CNTL                                          MES_INVALIDATE_ICACHE                     4  1
bits    CP_MES_CNTL                                          MES_PIPE0_RESET                          16  1
bits    CP_MES_CNTL                                          MES_PIPE1_RESET                          17  1
bits    CP_MES_CNTL                                          MES_PIPE2_RESET                          18  1
bits    CP_MES_CNTL                                          MES_PIPE3_RESET                          19  1
bits    CP_MES_CNTL                                          MES_PIPE0_ACTIVE                         26  1
bits    CP_MES_CNTL                                          MES_PIPE1_ACTIVE                         27  1
bits    CP_MES_CNTL                                          MES_PIPE2_ACTIVE                         28  1
bits    CP_MES_CNTL                                          MES_PIPE3_ACTIVE                         29  1
bits    CP_MES_CNTL                                          MES_HALT                                 30  1
bits    CP_MES_CNTL                                          MES_STEP                                 31  1
bits    CP_STAT                                              ROQ_DB_BUSY                               5  1
bits    CP_STAT                                              ROQ_CE_DB_BUSY                            6  1
bits    CP_STAT                                              ROQ_RING_BUSY                             9  1
bits    CP_STAT                                              ROQ_INDIRECT1_BUSY                       10  1
bits    CP_STAT                                              ROQ_INDIRECT2_BUSY                       11  1
bits    CP_STAT                                              ROQ_STATE_BUSY                           12  1
bits    CP_STAT                                              DC_BUSY                                  13  1
bits    CP_STAT                                              UTCL2IU_BUSY                             14  1
bits    CP_STAT                                              PFP_BUSY                                 15  1
bits    CP_STAT                                              MEQ_BUSY                                 16  1
bits    CP_STAT                                              ME_BUSY                                  17  1
bits    CP_STAT                                              QUERY_BUSY                               18  1
bits    CP_STAT                                              SEMAPHORE_BUSY                           19  1
bits    CP_STAT                                              INTERRUPT_BUSY                           20  1
bits    CP_STAT                                              SURFACE_SYNC_BUSY                        21  1
bits    CP_STAT                                              DMA_BUSY                                 22  1
bits    CP_STAT                                              RCIU_BUSY                                23  1
bits    CP_STAT                                              SCRATCH_RAM_BUSY                         24  1
bits    CP_STAT                                              GCRIU_BUSY                               25  1
bits    CP_STAT                                              CE_BUSY                                  26  1
bits    CP_STAT                                              TCIU_BUSY                                27  1
bits    CP_STAT                                              ROQ_CE_RING_BUSY                         28  1
bits    CP_STAT                                              ROQ_CE_INDIRECT1_BUSY                    29  1
bits    CP_STAT                                              ROQ_CE_INDIRECT2_BUSY                    30  1
bits    CP_STAT                                              CP_BUSY                                  31  1
bits    CP_BUSY_STAT                                         REG_BUS_FIFO_BUSY                         0  1
bits    CP_BUSY_STAT                                         COHER_CNT_NEQ_ZERO                        6  1
bits    CP_BUSY_STAT                                         PFP_PARSING_PACKETS                       7  1
bits    CP_BUSY_STAT                                         ME_PARSING_PACKETS                        8  1
bits    CP_BUSY_STAT                                         RCIU_PFP_BUSY                             9  1
bits    CP_BUSY_STAT                                         RCIU_ME_BUSY                             10  1
bits    CP_BUSY_STAT                                         SEM_CMDFIFO_NOT_EMPTY                    12  1
bits    CP_BUSY_STAT                                         SEM_FAILED_AND_HOLDING                   13  1
bits    CP_BUSY_STAT                                         SEM_POLLING_FOR_PASS                     14  1
bits    CP_BUSY_STAT                                         GFX_CONTEXT_BUSY                         15  1
bits    CP_BUSY_STAT                                         ME_PARSER_BUSY                           17  1
bits    CP_BUSY_STAT                                         EOP_DONE_BUSY                            18  1
bits    CP_BUSY_STAT                                         STRM_OUT_BUSY                            19  1
bits    CP_BUSY_STAT                                         PIPE_STATS_BUSY                          20  1
bits    CP_BUSY_STAT                                         RCIU_CE_BUSY                             21  1
bits    CP_BUSY_STAT                                         CE_PARSING_PACKETS                       22  1
bits    CP_STALLED_STAT1                                     RBIU_TO_DMA_NOT_RDY_TO_RCV                0  1
bits    CP_STALLED_STAT1                                     RBIU_TO_SEM_NOT_RDY_TO_RCV_R0             2  1
bits    CP_STALLED_STAT1                                     RBIU_TO_SEM_NOT_RDY_TO_RCV_R1             3  1
bits    CP_STALLED_STAT1                                     RBIU_TO_MEMWR_NOT_RDY_TO_RCV_R0           4  1
bits    CP_STALLED_STAT1                                     RBIU_TO_MEMWR_NOT_RDY_TO_RCV_R1           5  1
bits    CP_STALLED_STAT1                                     ME_HAS_ACTIVE_CE_BUFFER_FLAG             10  1
bits    CP_STALLED_STAT1                                     ME_HAS_ACTIVE_DE_BUFFER_FLAG             11  1
bits    CP_STALLED_STAT1                                     ME_STALLED_ON_TC_WR_CONFIRM              12  1
bits    CP_STALLED_STAT1                                     ME_STALLED_ON_ATOMIC_RTN_DATA            13  1
bits    CP_STALLED_STAT1                                     ME_WAITING_ON_TC_READ_DATA               14  1
bits    CP_STALLED_STAT1                                     ME_WAITING_ON_REG_READ_DATA              15  1
bits    CP_STALLED_STAT1                                     RCIU_WAITING_ON_GDS_FREE                 23  1
bits    CP_STALLED_STAT1                                     RCIU_WAITING_ON_GRBM_FREE                24  1
bits    CP_STALLED_STAT1                                     RCIU_WAITING_ON_VGT_FREE                 25  1
bits    CP_STALLED_STAT1                                     RCIU_STALLED_ON_ME_READ                  26  1
bits    CP_STALLED_STAT1                                     RCIU_STALLED_ON_DMA_READ                 27  1
bits    CP_STALLED_STAT1                                     RCIU_STALLED_ON_APPEND_READ              28  1
bits    CP_STALLED_STAT1                                     RCIU_HALTED_BY_REG_VIOLATION             29  1
bits    CP_STALLED_STAT2                                     PFP_TO_CSF_NOT_RDY_TO_RCV                 0  1
bits    CP_STALLED_STAT2                                     PFP_TO_MEQ_NOT_RDY_TO_RCV                 1  1
bits    CP_STALLED_STAT2                                     PFP_TO_RCIU_NOT_RDY_TO_RCV                2  1
bits    CP_STALLED_STAT2                                     PFP_TO_VGT_WRITES_PENDING                 4  1
bits    CP_STALLED_STAT2                                     PFP_RCIU_READ_PENDING                     5  1
bits    CP_STALLED_STAT2                                     PFP_TO_MEQ_DDID_NOT_RDY_TO_RCV            6  1
bits    CP_STALLED_STAT2                                     PFP_WAITING_ON_BUFFER_DATA                8  1
bits    CP_STALLED_STAT2                                     ME_WAIT_ON_CE_COUNTER                     9  1
bits    CP_STALLED_STAT2                                     ME_WAIT_ON_AVAIL_BUFFER                  10  1
bits    CP_STALLED_STAT2                                     GFX_CNTX_NOT_AVAIL_TO_ME                 11  1
bits    CP_STALLED_STAT2                                     ME_RCIU_NOT_RDY_TO_RCV                   12  1
bits    CP_STALLED_STAT2                                     ME_TO_CONST_NOT_RDY_TO_RCV               13  1
bits    CP_STALLED_STAT2                                     ME_WAITING_DATA_FROM_PFP                 14  1
bits    CP_STALLED_STAT2                                     ME_WAITING_ON_PARTIAL_FLUSH              15  1
bits    CP_STALLED_STAT2                                     MEQ_TO_ME_NOT_RDY_TO_RCV                 16  1
bits    CP_STALLED_STAT2                                     STQ_TO_ME_NOT_RDY_TO_RCV                 17  1
bits    CP_STALLED_STAT2                                     ME_WAITING_DATA_FROM_STQ                 18  1
bits    CP_STALLED_STAT2                                     PFP_STALLED_ON_TC_WR_CONFIRM             19  1
bits    CP_STALLED_STAT2                                     PFP_STALLED_ON_ATOMIC_RTN_DATA           20  1
bits    CP_STALLED_STAT2                                     QU_STALLED_ON_EOP_DONE_PULSE             21  1
bits    CP_STALLED_STAT2                                     QU_STALLED_ON_EOP_DONE_WR_CONFIRM        22  1
bits    CP_STALLED_STAT2                                     STRMO_WR_OF_PRIM_DATA_PENDING            23  1
bits    CP_STALLED_STAT2                                     PIPE_STATS_WR_DATA_PENDING               24  1
bits    CP_STALLED_STAT2                                     APPEND_RDY_WAIT_ON_CS_DONE               25  1
bits    CP_STALLED_STAT2                                     APPEND_RDY_WAIT_ON_PS_DONE               26  1
bits    CP_STALLED_STAT2                                     APPEND_WAIT_ON_WR_CONFIRM                27  1
bits    CP_STALLED_STAT2                                     APPEND_ACTIVE_PARTITION                  28  1
bits    CP_STALLED_STAT2                                     APPEND_WAITING_TO_SEND_MEMWRITE          29  1
bits    CP_STALLED_STAT2                                     SURF_SYNC_NEEDS_IDLE_CNTXS               30  1
bits    CP_STALLED_STAT2                                     SURF_SYNC_NEEDS_ALL_CLEAN                31  1
bits    CP_STALLED_STAT3                                     CE_TO_CSF_NOT_RDY_TO_RCV                  0  1
bits    CP_STALLED_STAT3                                     CE_TO_RAM_INIT_FETCHER_NOT_RDY_TO_RCV     1  1
bits    CP_STALLED_STAT3                                     CE_WAITING_ON_DATA_FROM_RAM_INIT_FETCHER  2  1
bits    CP_STALLED_STAT3                                     CE_TO_RAM_INIT_NOT_RDY                    3  1
bits    CP_STALLED_STAT3                                     CE_TO_RAM_DUMP_NOT_RDY                    4  1
bits    CP_STALLED_STAT3                                     CE_TO_RAM_WRITE_NOT_RDY                   5  1
bits    CP_STALLED_STAT3                                     CE_TO_INC_FIFO_NOT_RDY_TO_RCV             6  1
bits    CP_STALLED_STAT3                                     CE_TO_WR_FIFO_NOT_RDY_TO_RCV              7  1
bits    CP_STALLED_STAT3                                     CE_WAITING_ON_BUFFER_DATA                10  1
bits    CP_STALLED_STAT3                                     CE_WAITING_ON_CE_BUFFER_FLAG             11  1
bits    CP_STALLED_STAT3                                     CE_WAITING_ON_DE_COUNTER                 12  1
bits    CP_STALLED_STAT3                                     CE_WAITING_ON_DE_COUNTER_UNDERFLOW       13  1
bits    CP_STALLED_STAT3                                     TCIU_WAITING_ON_FREE                     14  1
bits    CP_STALLED_STAT3                                     TCIU_WAITING_ON_TAGS                     15  1
bits    CP_STALLED_STAT3                                     CE_STALLED_ON_TC_WR_CONFIRM              16  1
bits    CP_STALLED_STAT3                                     CE_STALLED_ON_ATOMIC_RTN_DATA            17  1
bits    CP_STALLED_STAT3                                     UTCL2IU_WAITING_ON_FREE                  18  1
bits    CP_STALLED_STAT3                                     UTCL2IU_WAITING_ON_TAGS                  19  1
bits    CP_STALLED_STAT3                                     UTCL1_WAITING_ON_TRANS                   20  1
bits    CP_STALLED_STAT3                                     GCRIU_WAITING_ON_FREE                    21  1
bits    CP_CPF_BUSY_STAT                                     REG_BUS_FIFO_BUSY                         0  1
bits    CP_CPF_BUSY_STAT                                     CSF_RING_BUSY                             1  1
bits    CP_CPF_BUSY_STAT                                     CSF_INDIRECT1_BUSY                        2  1
bits    CP_CPF_BUSY_STAT                                     CSF_INDIRECT2_BUSY                        3  1
bits    CP_CPF_BUSY_STAT                                     CSF_STATE_BUSY                            4  1
bits    CP_CPF_BUSY_STAT                                     CSF_CE_INDR1_BUSY                         5  1
bits    CP_CPF_BUSY_STAT                                     CSF_CE_INDR2_BUSY                         6  1
bits    CP_CPF_BUSY_STAT                                     CSF_ARBITER_BUSY                          7  1
bits    CP_CPF_BUSY_STAT                                     CSF_INPUT_BUSY                            8  1
bits    CP_CPF_BUSY_STAT                                     CSF_DATA_BUSY                             9  1
bits    CP_CPF_BUSY_STAT                                     CSF_CE_DATA_BUSY                         10  1
bits    CP_CPF_BUSY_STAT                                     HPD_PROCESSING_EOP_BUSY                  11  1
bits    CP_CPF_BUSY_STAT                                     HQD_DISPATCH_BUSY                        12  1
bits    CP_CPF_BUSY_STAT                                     HQD_IQ_TIMER_BUSY                        13  1
bits    CP_CPF_BUSY_STAT                                     HQD_DMA_OFFLOAD_BUSY                     14  1
bits    CP_CPF_BUSY_STAT                                     HQD_WAIT_SEMAPHORE_BUSY                  15  1
bits    CP_CPF_BUSY_STAT                                     HQD_SIGNAL_SEMAPHORE_BUSY                16  1
bits    CP_CPF_BUSY_STAT                                     HQD_MESSAGE_BUSY                         17  1
bits    CP_CPF_BUSY_STAT                                     HQD_PQ_FETCHER_BUSY                      18  1
bits    CP_CPF_BUSY_STAT                                     HQD_IB_FETCHER_BUSY                      19  1
bits    CP_CPF_BUSY_STAT                                     HQD_IQ_FETCHER_BUSY                      20  1
bits    CP_CPF_BUSY_STAT                                     HQD_EOP_FETCHER_BUSY                     21  1
bits    CP_CPF_BUSY_STAT                                     HQD_CONSUMED_RPTR_BUSY                   22  1
bits    CP_CPF_BUSY_STAT                                     HQD_FETCHER_ARB_BUSY                     23  1
bits    CP_CPF_BUSY_STAT                                     HQD_ROQ_ALIGN_BUSY                       24  1
bits    CP_CPF_BUSY_STAT                                     HQD_ROQ_EOP_BUSY                         25  1
bits    CP_CPF_BUSY_STAT                                     HQD_ROQ_IQ_BUSY                          26  1
bits    CP_CPF_BUSY_STAT                                     HQD_ROQ_PQ_BUSY                          27  1
bits    CP_CPF_BUSY_STAT                                     HQD_ROQ_IB_BUSY                          28  1
bits    CP_CPF_BUSY_STAT                                     HQD_WPTR_POLL_BUSY                       29  1
bits    CP_CPF_BUSY_STAT                                     HQD_PQ_BUSY                              30  1
bits    CP_CPF_BUSY_STAT                                     HQD_IB_BUSY                              31  1
bits    CP_CPF_BUSY_STAT2                                    CP_SDMA_CPG_BUSY                          0  1
bits    CP_CPF_BUSY_STAT2                                    CP_SDMA_CPC_BUSY                          1  1
bits    CP_CPF_BUSY_STAT2                                    MES_HQD_DISPATCH_BUSY                    12  1
bits    CP_CPF_BUSY_STAT2                                    MES_HQD_DMA_OFFLOAD_BUSY                 14  1
bits    CP_CPF_BUSY_STAT2                                    MES_HQD_MESSAGE_BUSY                     17  1
bits    CP_CPF_BUSY_STAT2                                    MES_HQD_PQ_FETCHER_BUSY                  18  1
bits    CP_CPF_BUSY_STAT2                                    MES_HQD_CONSUMED_RPTR_BUSY               22  1
bits    CP_CPF_BUSY_STAT2                                    MES_HQD_FETCHER_ARB_BUSY                 23  1
bits    CP_CPF_BUSY_STAT2                                    MES_HQD_ROQ_ALIGN_BUSY                   24  1
bits    CP_CPF_BUSY_STAT2                                    MES_HQD_ROQ_PQ_BUSY                      27  1
bits    CP_CPF_BUSY_STAT2                                    MES_HQD_PQ_BUSY                          30  1
bits    CP_CPF_STALLED_STAT1                                 RING_FETCHING_DATA                        0  1
bits    CP_CPF_STALLED_STAT1                                 INDR1_FETCHING_DATA                       1  1
bits    CP_CPF_STALLED_STAT1                                 INDR2_FETCHING_DATA                       2  1
bits    CP_CPF_STALLED_STAT1                                 STATE_FETCHING_DATA                       3  1
bits    CP_CPF_STALLED_STAT1                                 TCIU_WAITING_ON_FREE                      5  1
bits    CP_CPF_STALLED_STAT1                                 TCIU_WAITING_ON_TAGS                      6  1
bits    CP_CPF_STALLED_STAT1                                 UTCL2IU_WAITING_ON_FREE                   7  1
bits    CP_CPF_STALLED_STAT1                                 UTCL2IU_WAITING_ON_TAGS                   8  1
bits    CP_CPF_STALLED_STAT1                                 GFX_UTCL1_WAITING_ON_TRANS                9  1
bits    CP_CPF_STALLED_STAT1                                 CMP_UTCL1_WAITING_ON_TRANS               10  1
bits    CP_CPF_STALLED_STAT1                                 RCIU_WAITING_ON_FREE                     11  1
bits    CP_CPF_STALLED_STAT1                                 DATA_FETCHING_DATA                       12  1
bits    CP_CPF_STALLED_STAT1                                 GCRIU_WAIT_ON_FREE                       13  1
bits    CP_CPF_STATUS                                        POST_WPTR_GFX_BUSY                        0  1
bits    CP_CPF_STATUS                                        CSF_BUSY                                  1  1
bits    CP_CPF_STATUS                                        ROQ_ALIGN_BUSY                            4  1
bits    CP_CPF_STATUS                                        ROQ_RING_BUSY                             5  1
bits    CP_CPF_STATUS                                        ROQ_INDIRECT1_BUSY                        6  1
bits    CP_CPF_STATUS                                        ROQ_INDIRECT2_BUSY                        7  1
bits    CP_CPF_STATUS                                        ROQ_STATE_BUSY                            8  1
bits    CP_CPF_STATUS                                        ROQ_CE_RING_BUSY                          9  1
bits    CP_CPF_STATUS                                        ROQ_CE_INDIRECT1_BUSY                    10  1
bits    CP_CPF_STATUS                                        ROQ_CE_INDIRECT2_BUSY                    11  1
bits    CP_CPF_STATUS                                        SEMAPHORE_BUSY                           12  1
bits    CP_CPF_STATUS                                        INTERRUPT_BUSY                           13  1
bits    CP_CPF_STATUS                                        TCIU_BUSY                                14  1
bits    CP_CPF_STATUS                                        HQD_BUSY                                 15  1
bits    CP_CPF_STATUS                                        PRT_BUSY                                 16  1
bits    CP_CPF_STATUS                                        UTCL2IU_BUSY                             17  1
bits    CP_CPF_STATUS                                        RCIU_BUSY                                18  1
bits    CP_CPF_STATUS                                        RCIU_GFX_BUSY                            19  1
bits    CP_CPF_STATUS                                        RCIU_CMP_BUSY                            20  1
bits    CP_CPF_STATUS                                        ROQ_DATA_BUSY                            21  1
bits    CP_CPF_STATUS                                        ROQ_CE_DATA_BUSY                         22  1
bits    CP_CPF_STATUS                                        GCRIU_BUSY                               23  1
bits    CP_CPF_STATUS                                        MES_HQD_BUSY                             24  1
bits    CP_CPF_STATUS                                        CPF_GFX_BUSY                             26  1
bits    CP_CPF_STATUS                                        CPF_CMP_BUSY                             27  1
bits    CP_CPF_STATUS                                        GRBM_CPF_STAT_BUSY                       28  2
bits    CP_CPF_STATUS                                        CPC_CPF_BUSY                             30  1
bits    CP_CPF_STATUS                                        CPF_BUSY                                 31  1
bits    CP_CPC_BUSY_STAT                                     MEC1_LOAD_BUSY                            0  1
bits    CP_CPC_BUSY_STAT                                     MEC1_SEMAPHORE_BUSY                       1  1
bits    CP_CPC_BUSY_STAT                                     MEC1_MUTEX_BUSY                           2  1
bits    CP_CPC_BUSY_STAT                                     MEC1_MESSAGE_BUSY                         3  1
bits    CP_CPC_BUSY_STAT                                     MEC1_EOP_QUEUE_BUSY                       4  1
bits    CP_CPC_BUSY_STAT                                     MEC1_IQ_QUEUE_BUSY                        5  1
bits    CP_CPC_BUSY_STAT                                     MEC1_IB_QUEUE_BUSY                        6  1
bits    CP_CPC_BUSY_STAT                                     MEC1_TC_BUSY                              7  1
bits    CP_CPC_BUSY_STAT                                     MEC1_DMA_BUSY                             8  1
bits    CP_CPC_BUSY_STAT                                     MEC1_PARTIAL_FLUSH_BUSY                   9  1
bits    CP_CPC_BUSY_STAT                                     MEC1_PIPE0_BUSY                          10  1
bits    CP_CPC_BUSY_STAT                                     MEC1_PIPE1_BUSY                          11  1
bits    CP_CPC_BUSY_STAT                                     MEC1_PIPE2_BUSY                          12  1
bits    CP_CPC_BUSY_STAT                                     MEC1_PIPE3_BUSY                          13  1
bits    CP_CPC_BUSY_STAT                                     MEC2_LOAD_BUSY                           16  1
bits    CP_CPC_BUSY_STAT                                     MEC2_SEMAPHORE_BUSY                      17  1
bits    CP_CPC_BUSY_STAT                                     MEC2_MUTEX_BUSY                          18  1
bits    CP_CPC_BUSY_STAT                                     MEC2_MESSAGE_BUSY                        19  1
bits    CP_CPC_BUSY_STAT                                     MEC2_EOP_QUEUE_BUSY                      20  1
bits    CP_CPC_BUSY_STAT                                     MEC2_IQ_QUEUE_BUSY                       21  1
bits    CP_CPC_BUSY_STAT                                     MEC2_IB_QUEUE_BUSY                       22  1
bits    CP_CPC_BUSY_STAT                                     MEC2_TC_BUSY                             23  1
bits    CP_CPC_BUSY_STAT                                     MEC2_DMA_BUSY                            24  1
bits    CP_CPC_BUSY_STAT                                     MEC2_PARTIAL_FLUSH_BUSY                  25  1
bits    CP_CPC_BUSY_STAT                                     MEC2_PIPE0_BUSY                          26  1
bits    CP_CPC_BUSY_STAT                                     MEC2_PIPE1_BUSY                          27  1
bits    CP_CPC_BUSY_STAT                                     MEC2_PIPE2_BUSY                          28  1
bits    CP_CPC_BUSY_STAT                                     MEC2_PIPE3_BUSY                          29  1
bits    CP_CPC_BUSY_STAT2                                    MES_LOAD_BUSY                             0  1
bits    CP_CPC_BUSY_STAT2                                    MES_MUTEX_BUSY                            2  1
bits    CP_CPC_BUSY_STAT2                                    MES_MESSAGE_BUSY                          3  1
bits    CP_CPC_BUSY_STAT2                                    MES_TC_BUSY                               7  1
bits    CP_CPC_BUSY_STAT2                                    MES_DMA_BUSY                              8  1
bits    CP_CPC_BUSY_STAT2                                    MES_PIPE0_BUSY                           10  1
bits    CP_CPC_BUSY_STAT2                                    MES_PIPE1_BUSY                           11  1
bits    CP_CPC_BUSY_STAT2                                    MES_PIPE2_BUSY                           12  1
bits    CP_CPC_BUSY_STAT2                                    MES_PIPE3_BUSY                           13  1
bits    CP_CPC_STALLED_STAT1                                 RCIU_TX_FREE_STALL                        3  1
bits    CP_CPC_STALLED_STAT1                                 RCIU_PRIV_VIOLATION                       4  1
bits    CP_CPC_STALLED_STAT1                                 TCIU_TX_FREE_STALL                        6  1
bits    CP_CPC_STALLED_STAT1                                 TCIU_WAITING_ON_TAGS                      7  1
bits    CP_CPC_STALLED_STAT1                                 MEC1_DECODING_PACKET                      8  1
bits    CP_CPC_STALLED_STAT1                                 MEC1_WAIT_ON_RCIU                         9  1
bits    CP_CPC_STALLED_STAT1                                 MEC1_WAIT_ON_RCIU_READ                   10  1
bits    CP_CPC_STALLED_STAT1                                 MEC1_WAIT_ON_ROQ_DATA                    13  1
bits    CP_CPC_STALLED_STAT1                                 MEC2_DECODING_PACKET                     16  1
bits    CP_CPC_STALLED_STAT1                                 MEC2_WAIT_ON_RCIU                        17  1
bits    CP_CPC_STALLED_STAT1                                 MEC2_WAIT_ON_RCIU_READ                   18  1
bits    CP_CPC_STALLED_STAT1                                 MEC2_WAIT_ON_ROQ_DATA                    21  1
bits    CP_CPC_STALLED_STAT1                                 UTCL2IU_WAITING_ON_FREE                  22  1
bits    CP_CPC_STALLED_STAT1                                 UTCL2IU_WAITING_ON_TAGS                  23  1
bits    CP_CPC_STALLED_STAT1                                 UTCL1_WAITING_ON_TRANS                   24  1
bits    CP_CPC_STALLED_STAT1                                 GCRIU_WAITING_ON_FREE                    25  1
bits    CP_CPC_STATUS                                        MEC1_BUSY                                 0  1
bits    CP_CPC_STATUS                                        MEC2_BUSY                                 1  1
bits    CP_CPC_STATUS                                        DC0_BUSY                                  2  1
bits    CP_CPC_STATUS                                        DC1_BUSY                                  3  1
bits    CP_CPC_STATUS                                        RCIU1_BUSY                                4  1
bits    CP_CPC_STATUS                                        RCIU2_BUSY                                5  1
bits    CP_CPC_STATUS                                        ROQ1_BUSY                                 6  1
bits    CP_CPC_STATUS                                        ROQ2_BUSY                                 7  1
bits    CP_CPC_STATUS                                        TCIU_BUSY                                10  1
bits    CP_CPC_STATUS                                        SCRATCH_RAM_BUSY                         11  1
bits    CP_CPC_STATUS                                        QU_BUSY                                  12  1
bits    CP_CPC_STATUS                                        UTCL2IU_BUSY                             13  1
bits    CP_CPC_STATUS                                        SAVE_RESTORE_BUSY                        14  1
bits    CP_CPC_STATUS                                        GCRIU_BUSY                               15  1
bits    CP_CPC_STATUS                                        MES_BUSY                                 16  1
bits    CP_CPC_STATUS                                        MES_SCRATCH_RAM_BUSY                     17  1
bits    CP_CPC_STATUS                                        RCIU3_BUSY                               18  1
bits    CP_CPC_STATUS                                        MES_INSTRUCTION_CACHE_BUSY               19  1
bits    CP_CPC_STATUS                                        MES_DATA_CACHE_BUSY                      20  1
bits    CP_CPC_STATUS                                        MEC_DATA_CACHE_BUSY                      21  1
bits    CP_CPC_STATUS                                        CPG_CPC_BUSY                             29  1
bits    CP_CPC_STATUS                                        CPF_CPC_BUSY                             30  1
bits    CP_CPC_STATUS                                        CPC_BUSY                                 31  1
bits    CP_GFX_ERROR                                         ME_INSTR_CACHE_UTCL1_ERROR                0  1
bits    CP_GFX_ERROR                                         PFP_INSTR_CACHE_UTCL1_ERROR               1  1
bits    CP_GFX_ERROR                                         DDID_DRAW_UTCL1_ERROR                     2  1
bits    CP_GFX_ERROR                                         DDID_DISPATCH_UTCL1_ERROR                 3  1
bits    CP_GFX_ERROR                                         SUA_ERROR                                 4  1
bits    CP_GFX_ERROR                                         DATA_FETCHER_UTCL1_ERROR                  6  1
bits    CP_GFX_ERROR                                         SEM_UTCL1_ERROR                           7  1
bits    CP_GFX_ERROR                                         QU_EOP_UTCL1_ERROR                        9  1
bits    CP_GFX_ERROR                                         QU_PIPE_UTCL1_ERROR                      10  1
bits    CP_GFX_ERROR                                         QU_READ_UTCL1_ERROR                      11  1
bits    CP_GFX_ERROR                                         SYNC_MEMRD_UTCL1_ERROR                   12  1
bits    CP_GFX_ERROR                                         SYNC_MEMWR_UTCL1_ERROR                   13  1
bits    CP_GFX_ERROR                                         SHADOW_UTCL1_ERROR                       14  1
bits    CP_GFX_ERROR                                         APPEND_UTCL1_ERROR                       15  1
bits    CP_GFX_ERROR                                         DMA_SRC_UTCL1_ERROR                      18  1
bits    CP_GFX_ERROR                                         DMA_DST_UTCL1_ERROR                      19  1
bits    CP_GFX_ERROR                                         PFP_TC_UTCL1_ERROR                       20  1
bits    CP_GFX_ERROR                                         ME_TC_UTCL1_ERROR                        21  1
bits    CP_GFX_ERROR                                         PRT_LOD_UTCL1_ERROR                      23  1
bits    CP_GFX_ERROR                                         RDPTR_RPT_UTCL1_ERROR                    24  1
bits    CP_GFX_ERROR                                         RB_FETCHER_UTCL1_ERROR                   25  1
bits    CP_GFX_ERROR                                         I1_FETCHER_UTCL1_ERROR                   26  1
bits    CP_GFX_ERROR                                         I2_FETCHER_UTCL1_ERROR                   27  1
bits    CP_GFX_ERROR                                         ST_FETCHER_UTCL1_ERROR                   30  1
bits    CP_GFX_ERROR                                         RESERVED                                 31  1
bits    CP_GFX_HPD_STATUS0                                   QUEUE_STATE                               0  5
bits    CP_GFX_HPD_STATUS0                                   MAPPED_QUEUE                              5  3
bits    CP_GFX_HPD_STATUS0                                   QUEUE_AVAILABLE                           8  8
bits    CP_GFX_HPD_STATUS0                                   FORCE_MAPPED_QUEUE                       16  3
bits    CP_GFX_HPD_STATUS0                                   FORCE_QUEUE_STATE                        20  5
bits    CP_GFX_HPD_STATUS0                                   SUSPEND_REQ                              28  1
bits    CP_GFX_HPD_STATUS0                                   ENABLE_OVERIDE_QUEUEID                   29  1
bits    CP_GFX_HPD_STATUS0                                   OVERIDE_QUEUEID                          30  1
bits    CP_GFX_HPD_STATUS0                                   FORCE_QUEUE                              31  1
bits    CP_GFX_CNTL                                          ENGINE_SEL                                0  1
bits    CP_GFX_CNTL                                          CONFIG                                    1  2
bits    CP_MEC_ISA_CNTL                                      ISA_MODE                                  0  1
bits    CP_GFX_INDEX_MUTEX                                   REQUEST                                   0  1
bits    CP_GFX_INDEX_MUTEX                                   CLIENTID                                  1  3
bits    CPC_PSP_DEBUG                                        PRIV_VIOLATION_CNTL                       0  2
bits    CPC_PSP_DEBUG                                        GPA_OVERRIDE                              3  1
bits    CPC_PSP_DEBUG                                        UCODE_VF_OVERRIDE                         4  1
bits    CPC_PSP_DEBUG                                        MTYPE_TMZ_OVERRIDE                        5  1
bits    CPC_PSP_DEBUG                                        SECURE_REG_OVERRIDE                       6  1
bits    CPG_PSP_DEBUG                                        PRIV_VIOLATION_CNTL                       0  2
bits    CPG_PSP_DEBUG                                        VMID_VIOLATION_CNTL                       2  1
bits    CPG_PSP_DEBUG                                        GPA_OVERRIDE                              3  1
bits    CPG_PSP_DEBUG                                        UCODE_VF_OVERRIDE                         4  1
bits    CPG_PSP_DEBUG                                        MTYPE_TMZ_OVERRIDE                        5  1
bits    CPG_PSP_DEBUG                                        SECURE_REG_OVERRIDE                       6  1
bits    CP_DEBUG                                             PERFMON_RING_SEL                          0  2
bits    CP_DEBUG                                             DEBUG_BUS_SELECT_BITS                     2  6
bits    CP_DEBUG                                             DEBUG_BUS_FLOP_EN                         8  1
bits    CP_DEBUG                                             CPG_REPEATER_FGCG_OVERRIDE                9  1
bits    CP_DEBUG                                             PACKET_FILTER_DISABLE                    10  1
bits    CP_DEBUG                                             NOT_EOP_PREEMPT_DISABLE                  11  1
bits    CP_DEBUG                                             CPG_CHIU_RO_DISABLE                      12  1
bits    CP_DEBUG                                             CPG_GCR_CNTL_BYPASS                      13  1
bits    CP_DEBUG                                             CPG_RAM_CLK_GATING_DISABLE               14  1
bits    CP_DEBUG                                             CPG_UTCL1_ERROR_HALT_DISABLE             15  1
bits    CP_DEBUG                                             SURFSYNC_CNTX_RDADDR                     16  3
bits    CP_DEBUG                                             PRIV_VIOLATION_WRITE_DISABLE             20  1
bits    CP_DEBUG                                             CPG_CHIU_GUS_DISABLE                     21  1
bits    CP_DEBUG                                             INTERRUPT_DISABLE                        22  1
bits    CP_DEBUG                                             PREDICATE_DISABLE                        23  1
bits    CP_DEBUG                                             UNDERFLOW_BUSY_DISABLE                   24  1
bits    CP_DEBUG                                             OVERFLOW_BUSY_DISABLE                    25  1
bits    CP_DEBUG                                             EVENT_FILT_DISABLE                       26  1
bits    CP_DEBUG                                             CPG_CHIU_MTYPE_OVERRIDE                  27  1
bits    CP_DEBUG                                             CPG_TC_ONE_CYCLE_WRITE_DISABLE           28  1
bits    CP_DEBUG                                             CS_STATE_FILT_DISABLE                    29  1
bits    CP_DEBUG                                             CS_PIPELINE_RESET_DISABLE                30  1
bits    CP_DEBUG                                             IB_PACKET_INJECTOR_DISABLE               31  1
bits    CP_MAX_CONTEXT                                       MAX_CONTEXT                               0  3
bits    CP_DEVICE_ID                                         DEVICE_ID                                 0  8
bits    CP_SOFT_RESET_CNTL                                   CMP_ONLY_SOFT_RESET                       0  1
bits    CP_SOFT_RESET_CNTL                                   GFX_ONLY_SOFT_RESET                       1  1
bits    CP_SOFT_RESET_CNTL                                   CMP_HQD_REG_RESET                         2  1
bits    CP_SOFT_RESET_CNTL                                   CMP_INTR_REG_RESET                        3  1
bits    CP_SOFT_RESET_CNTL                                   CMP_HQD_QUEUE_DOORBELL_RESET              4  1
bits    CP_SOFT_RESET_CNTL                                   GFX_RB_DOORBELL_RESET                     5  1
bits    CP_SOFT_RESET_CNTL                                   GFX_INTR_REG_RESET                        6  1
bits    CP_SOFT_RESET_CNTL                                   GFX_HQD_REG_RESET                         7  1
bits    CP_VMID_RESET                                        RESET_REQUEST                             0 16
bits    CP_VMID_RESET                                        PIPE0_QUEUES                             16  8
bits    CP_VMID_RESET                                        PIPE1_QUEUES                             24  8
bits    CPC_INT_CNTL                                         CMP_QUERY_STATUS_INT_ENABLE              12  1
bits    CPC_INT_CNTL                                         DEQUEUE_REQUEST_INT_ENABLE               13  1
bits    CPC_INT_CNTL                                         CP_ECC_ERROR_INT_ENABLE                  14  1
bits    CPC_INT_CNTL                                         SUA_VIOLATION_INT_ENABLE                 15  1
bits    CPC_INT_CNTL                                         GPF_INT_ENABLE                           16  1
bits    CPC_INT_CNTL                                         WRM_POLL_TIMEOUT_INT_ENABLE              17  1
bits    CPC_INT_CNTL                                         PRIV_REG_INT_ENABLE                      23  1
bits    CPC_INT_CNTL                                         OPCODE_ERROR_INT_ENABLE                  24  1
bits    CPC_INT_CNTL                                         TIME_STAMP_INT_ENABLE                    26  1
bits    CPC_INT_CNTL                                         RESERVED_BIT_ERROR_INT_ENABLE            27  1
bits    CPC_INT_CNTL                                         GENERIC2_INT_ENABLE                      29  1
bits    CPC_INT_CNTL                                         GENERIC1_INT_ENABLE                      30  1
bits    CPC_INT_CNTL                                         GENERIC0_INT_ENABLE                      31  1
bits    CPC_INT_STATUS                                       CMP_QUERY_STATUS_INT_STATUS              12  1
bits    CPC_INT_STATUS                                       DEQUEUE_REQUEST_INT_STATUS               13  1
bits    CPC_INT_STATUS                                       CP_ECC_ERROR_INT_STATUS                  14  1
bits    CPC_INT_STATUS                                       SUA_VIOLATION_INT_STATUS                 15  1
bits    CPC_INT_STATUS                                       GPF_INT_STATUS                           16  1
bits    CPC_INT_STATUS                                       WRM_POLL_TIMEOUT_INT_STATUS              17  1
bits    CPC_INT_STATUS                                       PRIV_REG_INT_STATUS                      23  1
bits    CPC_INT_STATUS                                       OPCODE_ERROR_INT_STATUS                  24  1
bits    CPC_INT_STATUS                                       TIME_STAMP_INT_STATUS                    26  1
bits    CPC_INT_STATUS                                       RESERVED_BIT_ERROR_INT_STATUS            27  1
bits    CPC_INT_STATUS                                       GENERIC2_INT_STATUS                      29  1
bits    CPC_INT_STATUS                                       GENERIC1_INT_STATUS                      30  1
bits    CPC_INT_STATUS                                       GENERIC0_INT_STATUS                      31  1
bits    CP_INT_CNTL                                          RESUME_INT_ENABLE                         8  1
bits    CP_INT_CNTL                                          SUSPEND_INT_ENABLE                        9  1
bits    CP_INT_CNTL                                          DMA_WATCH_INT_ENABLE                     10  1
bits    CP_INT_CNTL                                          CP_VM_DOORBELL_WR_INT_ENABLE             11  1
bits    CP_INT_CNTL                                          CP_ECC_ERROR_INT_ENABLE                  14  1
bits    CP_INT_CNTL                                          GPF_INT_ENABLE                           16  1
bits    CP_INT_CNTL                                          WRM_POLL_TIMEOUT_INT_ENABLE              17  1
bits    CP_INT_CNTL                                          CMP_BUSY_INT_ENABLE                      18  1
bits    CP_INT_CNTL                                          CNTX_BUSY_INT_ENABLE                     19  1
bits    CP_INT_CNTL                                          CNTX_EMPTY_INT_ENABLE                    20  1
bits    CP_INT_CNTL                                          GFX_IDLE_INT_ENABLE                      21  1
bits    CP_INT_CNTL                                          PRIV_INSTR_INT_ENABLE                    22  1
bits    CP_INT_CNTL                                          PRIV_REG_INT_ENABLE                      23  1
bits    CP_INT_CNTL                                          OPCODE_ERROR_INT_ENABLE                  24  1
bits    CP_INT_CNTL                                          TIME_STAMP_INT_ENABLE                    26  1
bits    CP_INT_CNTL                                          RESERVED_BIT_ERROR_INT_ENABLE            27  1
bits    CP_INT_CNTL                                          GENERIC2_INT_ENABLE                      29  1
bits    CP_INT_CNTL                                          GENERIC1_INT_ENABLE                      30  1
bits    CP_INT_CNTL                                          GENERIC0_INT_ENABLE                      31  1
bits    CP_INT_CNTL_RING0                                    RESUME_INT_ENABLE                         8  1
bits    CP_INT_CNTL_RING0                                    SUSPEND_INT_ENABLE                        9  1
bits    CP_INT_CNTL_RING0                                    DMA_WATCH_INT_ENABLE                     10  1
bits    CP_INT_CNTL_RING0                                    CP_VM_DOORBELL_WR_INT_ENABLE             11  1
bits    CP_INT_CNTL_RING0                                    CP_ECC_ERROR_INT_ENABLE                  14  1
bits    CP_INT_CNTL_RING0                                    GPF_INT_ENABLE                           16  1
bits    CP_INT_CNTL_RING0                                    WRM_POLL_TIMEOUT_INT_ENABLE              17  1
bits    CP_INT_CNTL_RING0                                    CMP_BUSY_INT_ENABLE                      18  1
bits    CP_INT_CNTL_RING0                                    CNTX_BUSY_INT_ENABLE                     19  1
bits    CP_INT_CNTL_RING0                                    CNTX_EMPTY_INT_ENABLE                    20  1
bits    CP_INT_CNTL_RING0                                    GFX_IDLE_INT_ENABLE                      21  1
bits    CP_INT_CNTL_RING0                                    PRIV_INSTR_INT_ENABLE                    22  1
bits    CP_INT_CNTL_RING0                                    PRIV_REG_INT_ENABLE                      23  1
bits    CP_INT_CNTL_RING0                                    OPCODE_ERROR_INT_ENABLE                  24  1
bits    CP_INT_CNTL_RING0                                    TIME_STAMP_INT_ENABLE                    26  1
bits    CP_INT_CNTL_RING0                                    RESERVED_BIT_ERROR_INT_ENABLE            27  1
bits    CP_INT_CNTL_RING0                                    GENERIC2_INT_ENABLE                      29  1
bits    CP_INT_CNTL_RING0                                    GENERIC1_INT_ENABLE                      30  1
bits    CP_INT_CNTL_RING0                                    GENERIC0_INT_ENABLE                      31  1
bits    CP_INT_CNTL_RING1                                    CP_ECC_ERROR_INT_ENABLE                  14  1
bits    CP_INT_CNTL_RING1                                    GPF_INT_ENABLE                           16  1
bits    CP_INT_CNTL_RING1                                    WRM_POLL_TIMEOUT_INT_ENABLE              17  1
bits    CP_INT_CNTL_RING1                                    PRIV_INSTR_INT_ENABLE                    22  1
bits    CP_INT_CNTL_RING1                                    PRIV_REG_INT_ENABLE                      23  1
bits    CP_INT_CNTL_RING1                                    OPCODE_ERROR_INT_ENABLE                  24  1
bits    CP_INT_CNTL_RING1                                    TIME_STAMP_INT_ENABLE                    26  1
bits    CP_INT_CNTL_RING1                                    RESERVED_BIT_ERROR_INT_ENABLE            27  1
bits    CP_INT_CNTL_RING1                                    GENERIC2_INT_ENABLE                      29  1
bits    CP_INT_CNTL_RING1                                    GENERIC1_INT_ENABLE                      30  1
bits    CP_INT_CNTL_RING1                                    GENERIC0_INT_ENABLE                      31  1
bits    CP_ME1_PIPE0_INT_CNTL                                CMP_QUERY_STATUS_INT_ENABLE              12  1
bits    CP_ME1_PIPE0_INT_CNTL                                DEQUEUE_REQUEST_INT_ENABLE               13  1
bits    CP_ME1_PIPE0_INT_CNTL                                CP_ECC_ERROR_INT_ENABLE                  14  1
bits    CP_ME1_PIPE0_INT_CNTL                                SUA_VIOLATION_INT_ENABLE                 15  1
bits    CP_ME1_PIPE0_INT_CNTL                                GPF_INT_ENABLE                           16  1
bits    CP_ME1_PIPE0_INT_CNTL                                WRM_POLL_TIMEOUT_INT_ENABLE              17  1
bits    CP_ME1_PIPE0_INT_CNTL                                PRIV_REG_INT_ENABLE                      23  1
bits    CP_ME1_PIPE0_INT_CNTL                                OPCODE_ERROR_INT_ENABLE                  24  1
bits    CP_ME1_PIPE0_INT_CNTL                                TIME_STAMP_INT_ENABLE                    26  1
bits    CP_ME1_PIPE0_INT_CNTL                                RESERVED_BIT_ERROR_INT_ENABLE            27  1
bits    CP_ME1_PIPE0_INT_CNTL                                GENERIC2_INT_ENABLE                      29  1
bits    CP_ME1_PIPE0_INT_CNTL                                GENERIC1_INT_ENABLE                      30  1
bits    CP_ME1_PIPE0_INT_CNTL                                GENERIC0_INT_ENABLE                      31  1
bits    CP_ME1_PIPE1_INT_CNTL                                CMP_QUERY_STATUS_INT_ENABLE              12  1
bits    CP_ME1_PIPE1_INT_CNTL                                DEQUEUE_REQUEST_INT_ENABLE               13  1
bits    CP_ME1_PIPE1_INT_CNTL                                CP_ECC_ERROR_INT_ENABLE                  14  1
bits    CP_ME1_PIPE1_INT_CNTL                                SUA_VIOLATION_INT_ENABLE                 15  1
bits    CP_ME1_PIPE1_INT_CNTL                                GPF_INT_ENABLE                           16  1
bits    CP_ME1_PIPE1_INT_CNTL                                WRM_POLL_TIMEOUT_INT_ENABLE              17  1
bits    CP_ME1_PIPE1_INT_CNTL                                PRIV_REG_INT_ENABLE                      23  1
bits    CP_ME1_PIPE1_INT_CNTL                                OPCODE_ERROR_INT_ENABLE                  24  1
bits    CP_ME1_PIPE1_INT_CNTL                                TIME_STAMP_INT_ENABLE                    26  1
bits    CP_ME1_PIPE1_INT_CNTL                                RESERVED_BIT_ERROR_INT_ENABLE            27  1
bits    CP_ME1_PIPE1_INT_CNTL                                GENERIC2_INT_ENABLE                      29  1
bits    CP_ME1_PIPE1_INT_CNTL                                GENERIC1_INT_ENABLE                      30  1
bits    CP_ME1_PIPE1_INT_CNTL                                GENERIC0_INT_ENABLE                      31  1
bits    CP_ME1_PIPE2_INT_CNTL                                CMP_QUERY_STATUS_INT_ENABLE              12  1
bits    CP_ME1_PIPE2_INT_CNTL                                DEQUEUE_REQUEST_INT_ENABLE               13  1
bits    CP_ME1_PIPE2_INT_CNTL                                CP_ECC_ERROR_INT_ENABLE                  14  1
bits    CP_ME1_PIPE2_INT_CNTL                                SUA_VIOLATION_INT_ENABLE                 15  1
bits    CP_ME1_PIPE2_INT_CNTL                                GPF_INT_ENABLE                           16  1
bits    CP_ME1_PIPE2_INT_CNTL                                WRM_POLL_TIMEOUT_INT_ENABLE              17  1
bits    CP_ME1_PIPE2_INT_CNTL                                PRIV_REG_INT_ENABLE                      23  1
bits    CP_ME1_PIPE2_INT_CNTL                                OPCODE_ERROR_INT_ENABLE                  24  1
bits    CP_ME1_PIPE2_INT_CNTL                                TIME_STAMP_INT_ENABLE                    26  1
bits    CP_ME1_PIPE2_INT_CNTL                                RESERVED_BIT_ERROR_INT_ENABLE            27  1
bits    CP_ME1_PIPE2_INT_CNTL                                GENERIC2_INT_ENABLE                      29  1
bits    CP_ME1_PIPE2_INT_CNTL                                GENERIC1_INT_ENABLE                      30  1
bits    CP_ME1_PIPE2_INT_CNTL                                GENERIC0_INT_ENABLE                      31  1
bits    CP_ME1_PIPE3_INT_CNTL                                CMP_QUERY_STATUS_INT_ENABLE              12  1
bits    CP_ME1_PIPE3_INT_CNTL                                DEQUEUE_REQUEST_INT_ENABLE               13  1
bits    CP_ME1_PIPE3_INT_CNTL                                CP_ECC_ERROR_INT_ENABLE                  14  1
bits    CP_ME1_PIPE3_INT_CNTL                                SUA_VIOLATION_INT_ENABLE                 15  1
bits    CP_ME1_PIPE3_INT_CNTL                                GPF_INT_ENABLE                           16  1
bits    CP_ME1_PIPE3_INT_CNTL                                WRM_POLL_TIMEOUT_INT_ENABLE              17  1
bits    CP_ME1_PIPE3_INT_CNTL                                PRIV_REG_INT_ENABLE                      23  1
bits    CP_ME1_PIPE3_INT_CNTL                                OPCODE_ERROR_INT_ENABLE                  24  1
bits    CP_ME1_PIPE3_INT_CNTL                                TIME_STAMP_INT_ENABLE                    26  1
bits    CP_ME1_PIPE3_INT_CNTL                                RESERVED_BIT_ERROR_INT_ENABLE            27  1
bits    CP_ME1_PIPE3_INT_CNTL                                GENERIC2_INT_ENABLE                      29  1
bits    CP_ME1_PIPE3_INT_CNTL                                GENERIC1_INT_ENABLE                      30  1
bits    CP_ME1_PIPE3_INT_CNTL                                GENERIC0_INT_ENABLE                      31  1
bits    CP_PQ_WPTR_POLL_CNTL                                 PERIOD                                    0  8
bits    CP_PQ_WPTR_POLL_CNTL                                 DISABLE_PEND_REQ_ONE_SHOT                29  1
bits    CP_PQ_WPTR_POLL_CNTL                                 POLL_ACTIVE                              30  1
bits    CP_PQ_WPTR_POLL_CNTL                                 EN                                       31  1
bits    CP_PQ_WPTR_POLL_CNTL1                                QUEUE_MASK                                0 32
bits    CP_PQ_STATUS                                         DOORBELL_UPDATED                          0  1
bits    CP_PQ_STATUS                                         DOORBELL_ENABLE                           1  1
bits    CP_PQ_STATUS                                         DOORBELL_UPDATED_EN                       2  1
bits    CP_PQ_STATUS                                         DOORBELL_UPDATED_MODE                     3  1
bits    CP_MES_GP3_LO                                        DATA                                      0 32
bits    CP_MES_MTIME_LO                                      TIME_LO                                   0 32
bits    CP_MES_MTIME_HI                                      TIME_HI                                   0 32
bits    CP_MES_PRGRM_CNTR_START                              IP_START                                  0 32
bits    CP_MES_PRGRM_CNTR_START_HI                           IP_START                                  0 30
bits    CP_MES_IC_BASE_CNTL                                  VMID                                      0  4
bits    CP_MES_IC_BASE_CNTL                                  EXE_DISABLE                              23  1
bits    CP_MES_IC_BASE_CNTL                                  CACHE_POLICY                             24  2
bits    CP_MES_IC_BASE_LO                                    IC_BASE_LO                               12 20
bits    CP_MES_IC_BASE_HI                                    IC_BASE_HI                                0 16
bits    CP_MES_MIBOUND_LO                                    BOUND_LO                                  0 32
bits    CP_MES_MDBASE_LO                                     BASE_LO                                  16 16
bits    CP_MES_MDBASE_HI                                     BASE_HI                                   0 16
bits    CP_MES_MDBOUND_LO                                    BOUND_LO                                  0 32
bits    CP_MES_IC_OP_CNTL                                    INVALIDATE_CACHE                          0  1
bits    CP_MES_IC_OP_CNTL                                    PRIME_ICACHE                              4  1
bits    CP_MES_IC_OP_CNTL                                    ICACHE_PRIMED                             5  1
bits    CP_MES_MSCRATCH_LO                                   DATA                                      0 32
bits    CP_MES_MSCRATCH_HI                                   DATA                                      0 32
bits    CP_MES_INSTR_PNTR                                    INSTR_PNTR                                0 20
bits    CP_MES_HEADER_DUMP                                   HEADER_DUMP                               0 32
bits    CP_ME_IC_BASE_CNTL                                   VMID                                      0  4
bits    CP_ME_IC_BASE_CNTL                                   ADDRESS_CLAMP                             4  1
bits    CP_ME_IC_BASE_CNTL                                   EXE_DISABLE                              23  1
bits    CP_ME_IC_BASE_CNTL                                   CACHE_POLICY                             24  2
bits    CP_ME_IC_BASE_LO                                     IC_BASE_LO                               12 20
bits    CP_ME_IC_BASE_HI                                     IC_BASE_HI                                0 16
bits    CP_ME_IC_OP_CNTL                                     INVALIDATE_CACHE                          0  1
bits    CP_ME_IC_OP_CNTL                                     INVALIDATE_CACHE_COMPLETE                 1  1
bits    CP_ME_IC_OP_CNTL                                     PRIME_ICACHE                              4  1
bits    CP_ME_IC_OP_CNTL                                     ICACHE_PRIMED                             5  1
bits    CP_ME_PRGRM_CNTR_START                               IP_START                                  0 32
bits    CP_ME_PRGRM_CNTR_START_HI                            IP_START                                  0 30
bits    CP_ME_INSTR_PNTR                                     INSTR_PNTR                                0 16
bits    CP_ME_HEADER_DUMP                                    ME_HEADER_DUMP                            0 32
bits    CP_PFP_IC_BASE_CNTL                                  VMID                                      0  4
bits    CP_PFP_IC_BASE_CNTL                                  ADDRESS_CLAMP                             4  1
bits    CP_PFP_IC_BASE_CNTL                                  EXE_DISABLE                              23  1
bits    CP_PFP_IC_BASE_CNTL                                  CACHE_POLICY                             24  2
bits    CP_PFP_IC_BASE_LO                                    IC_BASE_LO                               12 20
bits    CP_PFP_IC_BASE_HI                                    IC_BASE_HI                                0 16
bits    CP_PFP_IC_OP_CNTL                                    INVALIDATE_CACHE                          0  1
bits    CP_PFP_IC_OP_CNTL                                    INVALIDATE_CACHE_COMPLETE                 1  1
bits    CP_PFP_IC_OP_CNTL                                    PRIME_ICACHE                              4  1
bits    CP_PFP_IC_OP_CNTL                                    ICACHE_PRIMED                             5  1
bits    CP_PFP_PRGRM_CNTR_START                              IP_START                                  0 32
bits    CP_PFP_PRGRM_CNTR_START_HI                           IP_START                                  0 30
bits    CP_PFP_INSTR_PNTR                                    INSTR_PNTR                                0 16
bits    CP_PFP_HEADER_DUMP                                   PFP_HEADER_DUMP                           0 32
bits    CP_HYP_ME_UCODE_ADDR                                 UCODE_ADDR                                0 20
bits    CP_HYP_ME_UCODE_DATA                                 UCODE_DATA                                0 32
bits    CP_HYP_PFP_UCODE_ADDR                                UCODE_ADDR                                0 20
bits    CP_HYP_PFP_UCODE_DATA                                UCODE_DATA                                0 32
bits    CP_CPC_IC_BASE_CNTL                                  VMID                                      0  4
bits    CP_CPC_IC_BASE_CNTL                                  ADDRESS_CLAMP                             4  1
bits    CP_CPC_IC_BASE_CNTL                                  EXE_DISABLE                              23  1
bits    CP_CPC_IC_BASE_CNTL                                  CACHE_POLICY                             24  2
bits    CP_CPC_IC_BASE_LO                                    IC_BASE_LO                               12 20
bits    CP_CPC_IC_BASE_HI                                    IC_BASE_HI                                0 16
bits    CP_CPC_IC_OP_CNTL                                    INVALIDATE_CACHE                          0  1
bits    CP_CPC_IC_OP_CNTL                                    INVALIDATE_CACHE_COMPLETE                 1  1
bits    CP_CPC_IC_OP_CNTL                                    PRIME_ICACHE                              4  1
bits    CP_CPC_IC_OP_CNTL                                    ICACHE_PRIMED                             5  1
bits    CP_MEC_DC_BASE_CNTL                                  VMID                                      0  4
bits    CP_MEC_DC_BASE_CNTL                                  CACHE_POLICY                             24  2
bits    CP_MEC_DC_OP_CNTL                                    INVALIDATE_DCACHE                         0  1
bits    CP_MEC_DC_OP_CNTL                                    INVALIDATE_DCACHE_COMPLETE                1  1
bits    CP_MEC_DC_OP_CNTL                                    BYPASS_ALL                                2  1
bits    CP_MEC_MDBASE_LO                                     BASE_LO                                  16 16
bits    CP_MEC_MDBASE_HI                                     BASE_HI                                   0 16
bits    CP_MEC_ME1_UCODE_ADDR                                UCODE_ADDR                                0 20
bits    CP_MEC_ME1_UCODE_DATA                                UCODE_DATA                                0 32
bits    CP_MEC_ME1_HEADER_DUMP                               HEADER_DUMP                               0 32
bits    CP_MEC_ME2_HEADER_DUMP                               HEADER_DUMP                               0 32
bits    CP_MEC1_INSTR_PNTR                                   INSTR_PNTR                                0 16
bits    CP_MEC_RS64_INSTR_PNTR                               INSTR_PNTR                                0 20
bits    CP_MEC_RS64_PRGRM_CNTR_START                         IP_START                                  0 32
bits    CP_MEC_RS64_PRGRM_CNTR_START_HI                      IP_START                                  0 30
bits    CP_GFX_RS64_DC_BASE_CNTL                             VMID                                      0  4
bits    CP_GFX_RS64_DC_BASE_CNTL                             CACHE_POLICY                             24  2
bits    CP_GFX_RS64_DC_OP_CNTL                               INVALIDATE_DCACHE                         0  1
bits    CP_GFX_RS64_DC_OP_CNTL                               INVALIDATE_DCACHE_COMPLETE                1  1
bits    CP_GFX_RS64_DC_OP_CNTL                               BYPASS_ALL                                2  1
bits    CP_GFX_RS64_DC_OP_CNTL                               RESERVED                                  3  1
bits    CP_GFX_RS64_DC_OP_CNTL                               PRIME_DCACHE                              4  1
bits    CP_GFX_RS64_DC_OP_CNTL                               DCACHE_PRIMED                             5  1
bits    CP_GFX_RS64_DC_BASE0_LO                              DC_BASE_LO                               16 16
bits    CP_GFX_RS64_DC_BASE0_HI                              DC_BASE_HI                                0 16
bits    CP_GFX_RS64_DC_BASE1_LO                              DC_BASE_LO                               16 16
bits    CP_GFX_RS64_DC_BASE1_HI                              DC_BASE_HI                                0 16
bits    CP_GFX_RS64_INSTR_PNTR1                              INSTR_PNTR                                0 20
bits    CP_RB_DOORBELL_RANGE_LOWER                           DOORBELL_RANGE_LOWER                      2 10
bits    CP_RB_DOORBELL_RANGE_UPPER                           DOORBELL_RANGE_UPPER                      2 10
bits    CP_MEC_DOORBELL_RANGE_LOWER                          DOORBELL_RANGE_LOWER                      2 10
bits    CP_MEC_DOORBELL_RANGE_UPPER                          DOORBELL_RANGE_UPPER                      2 10
bits    CP_RB_DOORBELL_CONTROL                               DOORBELL_BIF_DROP                         1  1
bits    CP_RB_DOORBELL_CONTROL                               DOORBELL_OFFSET                           2 26
bits    CP_RB_DOORBELL_CONTROL                               DOORBELL_EN                              30  1
bits    CP_RB_DOORBELL_CONTROL                               DOORBELL_HIT                             31  1
bits    CP_RB_ACTIVE                                         ACTIVE                                    0  1
bits    CP_RB_VMID                                           RB0_VMID                                  0  4
bits    CP_RB_VMID                                           RB1_VMID                                  8  4
bits    CP_RB_VMID                                           RB2_VMID                                 16  4
bits    CP_RB_WPTR_DELAY                                     PRE_WRITE_TIMER                           0 28
bits    CP_RB_WPTR_DELAY                                     PRE_WRITE_LIMIT                          28  4
bits    CP_RB_WPTR_POLL_ADDR_LO                              RB_WPTR_POLL_ADDR_LO                      2 30
bits    CP_RB_WPTR_POLL_ADDR_HI                              RB_WPTR_POLL_ADDR_HI                      0 16
bits    CP_RB_WPTR_POLL_CNTL                                 POLL_FREQUENCY                            0 16
bits    CP_RB0_BASE                                          RB_BASE                                   0 32
bits    CP_RB0_BASE_HI                                       RB_BASE_HI                                0  8
bits    CP_RB0_CNTL                                          RB_BUFSZ                                  0  6
bits    CP_RB0_CNTL                                          TMZ_STATE                                 6  1
bits    CP_RB0_CNTL                                          TMZ_MATCH                                 7  1
bits    CP_RB0_CNTL                                          RB_BLKSZ                                  8  6
bits    CP_RB0_CNTL                                          RB_NON_PRIV                              15  1
bits    CP_RB0_CNTL                                          MIN_AVAILSZ                              20  2
bits    CP_RB0_CNTL                                          MIN_IB_AVAILSZ                           22  2
bits    CP_RB0_CNTL                                          CACHE_POLICY                             24  2
bits    CP_RB0_CNTL                                          RB_VOLATILE                              26  1
bits    CP_RB0_CNTL                                          RB_NO_UPDATE                             27  1
bits    CP_RB0_CNTL                                          RB_EXE                                   28  1
bits    CP_RB0_CNTL                                          KMD_QUEUE                                29  1
bits    CP_RB0_CNTL                                          RB_RPTR_WR_ENA                           31  1
bits    CP_RB0_RPTR                                          RB_RPTR                                   0 20
bits    CP_RB0_RPTR_ADDR                                     RB_RPTR_ADDR                              2 30
bits    CP_RB0_RPTR_ADDR_HI                                  RB_RPTR_ADDR_HI                           0 16
bits    CP_RB0_WPTR                                          RB_WPTR                                   0 32
bits    CP_RB0_WPTR_HI                                       RB_WPTR                                   0 32
bits    CP_RB1_ACTIVE                                        ACTIVE                                    0  1
bits    CP_RB1_BASE                                          RB_BASE                                   0 32
bits    CP_RB1_BASE_HI                                       RB_BASE_HI                                0  8
bits    CP_RB1_CNTL                                          RB_BUFSZ                                  0  6
bits    CP_RB1_CNTL                                          TMZ_STATE                                 6  1
bits    CP_RB1_CNTL                                          TMZ_MATCH                                 7  1
bits    CP_RB1_CNTL                                          RB_BLKSZ                                  8  6
bits    CP_RB1_CNTL                                          RB_NON_PRIV                              15  1
bits    CP_RB1_CNTL                                          MIN_AVAILSZ                              20  2
bits    CP_RB1_CNTL                                          MIN_IB_AVAILSZ                           22  2
bits    CP_RB1_CNTL                                          CACHE_POLICY                             24  2
bits    CP_RB1_CNTL                                          RB_VOLATILE                              26  1
bits    CP_RB1_CNTL                                          RB_NO_UPDATE                             27  1
bits    CP_RB1_CNTL                                          RB_EXE                                   28  1
bits    CP_RB1_CNTL                                          KMD_QUEUE                                29  1
bits    CP_RB1_CNTL                                          RB_RPTR_WR_ENA                           31  1
bits    CP_RB1_RPTR                                          RB_RPTR                                   0 20
bits    CP_RB1_RPTR_ADDR                                     RB_RPTR_ADDR                              2 30
bits    CP_RB1_RPTR_ADDR_HI                                  RB_RPTR_ADDR_HI                           0 16
bits    CP_RB1_WPTR                                          RB_WPTR                                   0 32
bits    CP_RB1_WPTR_HI                                       RB_WPTR                                   0 32
bits    CP_IB2_BASE_LO                                       IB2_BASE_LO                               2 30
bits    CP_IB2_BASE_HI                                       IB2_BASE_HI                               0 16
bits    CP_IB2_BUFSZ                                         IB2_BUFSZ                                 0 20
bits    CP_IB2_CMD_BUFSZ                                     IB2_CMD_REQSZ                             0 20
bits    CP_MQD_BASE_ADDR                                     BASE_ADDR                                 2 30
bits    CP_MQD_BASE_ADDR_HI                                  BASE_ADDR_HI                              0 16
bits    CP_MQD_CONTROL                                       VMID                                      0  4
bits    CP_MQD_CONTROL                                       PRIV_STATE                                8  1
bits    CP_MQD_CONTROL                                       PROCESSING_MQD                           12  1
bits    CP_MQD_CONTROL                                       PROCESSING_MQD_EN                        13  1
bits    CP_MQD_CONTROL                                       EXE_DISABLE                              23  1
bits    CP_MQD_CONTROL                                       CACHE_POLICY                             24  2
bits    CP_MQD_CONTROL                                       MQD_VOLATILE                             26  1
bits    CP_HQD_ACTIVE                                        ACTIVE                                    0  1
bits    CP_HQD_ACTIVE                                        BUSY_GATE                                 1  1
bits    CP_HQD_VMID                                          VMID                                      0  4
bits    CP_HQD_VMID                                          IB_VMID                                   8  4
bits    CP_HQD_VMID                                          VQID                                     16 10
bits    CP_HQD_PERSISTENT_STATE                              PRELOAD_REQ                               0  1
bits    CP_HQD_PERSISTENT_STATE                              TMZ_CONNECT_OVERRIDE                      1  1
bits    CP_HQD_PERSISTENT_STATE                              SUSPEND_STATUS                            7  1
bits    CP_HQD_PERSISTENT_STATE                              PRELOAD_SIZE                              8 10
bits    CP_HQD_PERSISTENT_STATE                              TMZ_SWITCH_EXEMPT                        18  1
bits    CP_HQD_PERSISTENT_STATE                              TMZ_MATCH_DIS                            19  1
bits    CP_HQD_PERSISTENT_STATE                              WPP_CLAMP_EN                             20  1
bits    CP_HQD_PERSISTENT_STATE                              WPP_SWITCH_QOS_EN                        21  1
bits    CP_HQD_PERSISTENT_STATE                              IQ_SWITCH_QOS_EN                         22  1
bits    CP_HQD_PERSISTENT_STATE                              IB_SWITCH_QOS_EN                         23  1
bits    CP_HQD_PERSISTENT_STATE                              EOP_SWITCH_QOS_EN                        24  1
bits    CP_HQD_PERSISTENT_STATE                              PQ_SWITCH_QOS_EN                         25  1
bits    CP_HQD_PERSISTENT_STATE                              TC_OFFLOAD_QOS_EN                        26  1
bits    CP_HQD_PERSISTENT_STATE                              CACHE_FULL_PACKET_EN                     27  1
bits    CP_HQD_PERSISTENT_STATE                              RESTORE_ACTIVE                           28  1
bits    CP_HQD_PERSISTENT_STATE                              RELAUNCH_WAVES                           29  1
bits    CP_HQD_PERSISTENT_STATE                              QSWITCH_MODE                             30  1
bits    CP_HQD_PERSISTENT_STATE                              DISP_ACTIVE                              31  1
bits    CP_HQD_PQ_BASE                                       ADDR                                      0 32
bits    CP_HQD_PQ_BASE_HI                                    ADDR_HI                                   0  8
bits    CP_HQD_PQ_RPTR                                       CONSUMED_OFFSET                           0 32
bits    CP_HQD_PQ_RPTR_REPORT_ADDR                           RPTR_REPORT_ADDR                          2 30
bits    CP_HQD_PQ_RPTR_REPORT_ADDR_HI                        RPTR_REPORT_ADDR_HI                       0 16
bits    CP_HQD_PQ_WPTR_POLL_ADDR                             WPTR_ADDR                                 3 29
bits    CP_HQD_PQ_WPTR_POLL_ADDR_HI                          WPTR_ADDR_HI                              0 16
bits    CP_HQD_PQ_DOORBELL_CONTROL                           DOORBELL_MODE                             0  1
bits    CP_HQD_PQ_DOORBELL_CONTROL                           DOORBELL_BIF_DROP                         1  1
bits    CP_HQD_PQ_DOORBELL_CONTROL                           DOORBELL_OFFSET                           2 26
bits    CP_HQD_PQ_DOORBELL_CONTROL                           DOORBELL_SOURCE                          28  1
bits    CP_HQD_PQ_DOORBELL_CONTROL                           DOORBELL_SCHD_HIT                        29  1
bits    CP_HQD_PQ_DOORBELL_CONTROL                           DOORBELL_EN                              30  1
bits    CP_HQD_PQ_DOORBELL_CONTROL                           DOORBELL_HIT                             31  1
bits    CP_HQD_PQ_CONTROL                                    QUEUE_SIZE                                0  6
bits    CP_HQD_PQ_CONTROL                                    WPTR_CARRY                                6  1
bits    CP_HQD_PQ_CONTROL                                    RPTR_CARRY                                7  1
bits    CP_HQD_PQ_CONTROL                                    RPTR_BLOCK_SIZE                           8  6
bits    CP_HQD_PQ_CONTROL                                    QUEUE_FULL_EN                            14  1
bits    CP_HQD_PQ_CONTROL                                    PQ_EMPTY                                 15  1
bits    CP_HQD_PQ_CONTROL                                    SLOT_BASED_WPTR                          18  2
bits    CP_HQD_PQ_CONTROL                                    MIN_AVAIL_SIZE                           20  2
bits    CP_HQD_PQ_CONTROL                                    TMZ                                      22  1
bits    CP_HQD_PQ_CONTROL                                    EXE_DISABLE                              23  1
bits    CP_HQD_PQ_CONTROL                                    CACHE_POLICY                             24  2
bits    CP_HQD_PQ_CONTROL                                    PQ_VOLATILE                              26  1
bits    CP_HQD_PQ_CONTROL                                    NO_UPDATE_RPTR                           27  1
bits    CP_HQD_PQ_CONTROL                                    UNORD_DISPATCH                           28  1
bits    CP_HQD_PQ_CONTROL                                    TUNNEL_DISPATCH                          29  1
bits    CP_HQD_PQ_CONTROL                                    PRIV_STATE                               30  1
bits    CP_HQD_PQ_CONTROL                                    KMD_QUEUE                                31  1
bits    CP_HQD_IB_CONTROL                                    IB_SIZE                                   0 20
bits    CP_HQD_IB_CONTROL                                    MIN_IB_AVAIL_SIZE                        20  2
bits    CP_HQD_IB_CONTROL                                    IB_EXE_DISABLE                           23  1
bits    CP_HQD_IB_CONTROL                                    IB_CACHE_POLICY                          24  2
bits    CP_HQD_IB_CONTROL                                    IB_VOLATILE                              26  1
bits    CP_HQD_IB_CONTROL                                    PROCESSING_IB                            31  1
bits    CP_HQD_DEQUEUE_REQUEST                               DEQUEUE_REQ                               0  4
bits    CP_HQD_DEQUEUE_REQUEST                               IQ_REQ_PEND                               4  1
bits    CP_HQD_DEQUEUE_REQUEST                               DEQUEUE_INT                               8  1
bits    CP_HQD_DEQUEUE_REQUEST                               IQ_REQ_PEND_EN                            9  1
bits    CP_HQD_DEQUEUE_REQUEST                               DEQUEUE_REQ_EN                           10  1
bits    CP_HQD_EOP_BASE_ADDR                                 BASE_ADDR                                 0 32
bits    CP_HQD_EOP_BASE_ADDR_HI                              BASE_ADDR_HI                              0  8
bits    CP_HQD_EOP_CONTROL                                   EOP_SIZE                                  0  6
bits    CP_HQD_EOP_CONTROL                                   PROCESSING_EOP                            8  1
bits    CP_HQD_EOP_CONTROL                                   PROCESS_EOP_EN                           12  1
bits    CP_HQD_EOP_CONTROL                                   PROCESSING_EOPIB                         13  1
bits    CP_HQD_EOP_CONTROL                                   PROCESS_EOPIB_EN                         14  1
bits    CP_HQD_EOP_CONTROL                                   HALT_FETCHER                             21  1
bits    CP_HQD_EOP_CONTROL                                   HALT_FETCHER_EN                          22  1
bits    CP_HQD_EOP_CONTROL                                   EXE_DISABLE                              23  1
bits    CP_HQD_EOP_CONTROL                                   CACHE_POLICY                             24  2
bits    CP_HQD_EOP_CONTROL                                   EOP_VOLATILE                             26  1
bits    CP_HQD_EOP_CONTROL                                   SIG_SEM_RESULT                           29  2
bits    CP_HQD_EOP_CONTROL                                   PEND_SIG_SEM                             31  1
bits    CP_HQD_PQ_WPTR_LO                                    OFFSET                                    0 32
bits    CP_HQD_PQ_WPTR_HI                                    DATA                                      0 32
bits    CP_HQD_EOP_RPTR                                      RPTR                                      0 13
bits    CP_HQD_EOP_RPTR                                      RESET_FETCHER                            28  1
bits    CP_HQD_EOP_RPTR                                      DEQUEUE_PEND                             29  1
bits    CP_HQD_EOP_RPTR                                      RPTR_EQ_CSMD_WPTR                        30  1
bits    CP_HQD_EOP_RPTR                                      INIT_FETCHER                             31  1
bits    CP_HQD_EOP_WPTR                                      WPTR                                      0 13
bits    CP_HQD_EOP_WPTR                                      EOP_EMPTY                                15  1
bits    CP_HQD_EOP_WPTR                                      EOP_AVAIL                                16 13
bits    CP_HQD_EOP_WPTR_MEM                                  WPTR                                      0 13
bits    CP_HQD_EOP_EVENTS                                    EVENT_COUNT                               0 12
bits    CP_HQD_EOP_EVENTS                                    CS_PARTIAL_FLUSH_PEND                    16  1
bits    CP_HQD_ERROR                                         EDC_ERROR_ID                              0  4
bits    CP_HQD_ERROR                                         SUA_ERROR                                 4  1
bits    CP_HQD_ERROR                                         AQL_ERROR                                 5  1
bits    CP_HQD_ERROR                                         PQ_UTCL1_ERROR                            8  1
bits    CP_HQD_ERROR                                         IB_UTCL1_ERROR                            9  1
bits    CP_HQD_ERROR                                         EOP_UTCL1_ERROR                          10  1
bits    CP_HQD_ERROR                                         IQ_UTCL1_ERROR                           11  1
bits    CP_HQD_ERROR                                         RRPT_UTCL1_ERROR                         12  1
bits    CP_HQD_ERROR                                         WPP_UTCL1_ERROR                          13  1
bits    CP_HQD_ERROR                                         SEM_UTCL1_ERROR                          14  1
bits    CP_HQD_ERROR                                         DMA_SRC_UTCL1_ERROR                      15  1
bits    CP_HQD_ERROR                                         DMA_DST_UTCL1_ERROR                      16  1
bits    CP_HQD_ERROR                                         SR_UTCL1_ERROR                           17  1
bits    CP_HQD_ERROR                                         QU_UTCL1_ERROR                           18  1
bits    CP_HQD_ERROR                                         TC_UTCL1_ERROR                           19  1
bits    CP_HQD_DEQUEUE_STATUS                                DEQUEUE_STAT                              0  4
bits    CP_HQD_DEQUEUE_STATUS                                SUSPEND_REQ_PEND                          4  1
bits    CP_HQD_DEQUEUE_STATUS                                SUSPEND_REQ_PEND_EN                       9  1
bits    CP_HQD_DEQUEUE_STATUS                                DEQUEUE_STAT_EN                          10  1
bits    CP_HQD_GDS_RESOURCE_STATE                            OA_REQUIRED                               0  1
bits    CP_HQD_GDS_RESOURCE_STATE                            OA_ACQUIRED                               1  1
bits    CP_HQD_GDS_RESOURCE_STATE                            GWS_SIZE                                  4  6
bits    CP_HQD_GDS_RESOURCE_STATE                            GWS_PNTR                                 12  6
bits    CP_HQD_IB_BASE_ADDR                                  IB_BASE_ADDR                              2 30
bits    CP_HQD_IB_BASE_ADDR_HI                               IB_BASE_ADDR_HI                           0 16
bits    CP_HQD_IB_RPTR                                       CONSUMED_OFFSET                           0 20
bits    CP_HQD_PIPE_PRIORITY                                 PIPE_PRIORITY                             0  2
bits    CP_HQD_QUEUE_PRIORITY                                PRIORITY_LEVEL                            0  4
bits    CP_HQD_QUANTUM                                       QUANTUM_EN                                0  1
bits    CP_HQD_QUANTUM                                       QUANTUM_SCALE                             4  1
bits    CP_HQD_QUANTUM                                       QUANTUM_DURATION                          8  6
bits    CP_HQD_QUANTUM                                       QUANTUM_ACTIVE                           31  1
bits    CP_HQD_CTX_SAVE_BASE_ADDR_LO                         ADDR                                     12 20
bits    CP_HQD_CTX_SAVE_BASE_ADDR_HI                         ADDR_HI                                   0 16
bits    CP_HQD_CTX_SAVE_CONTROL                              POLICY                                    3  2
bits    CP_HQD_CTX_SAVE_CONTROL                              EXE_DISABLE                              23  1
bits    CP_HQD_CTX_SAVE_SIZE                                 SIZE                                     12 14
bits    CP_HQD_CNTL_STACK_OFFSET                             OFFSET                                    2 14
bits    CP_HQD_CNTL_STACK_SIZE                               SIZE                                     12  4
bits    CP_HQD_WG_STATE_OFFSET                               OFFSET                                    2 24
bits    CP_HQD_SUSPEND_CNTL_STACK_OFFSET                     OFFSET                                    2 14
bits    CP_HQD_SUSPEND_CNTL_STACK_DW_CNT                     CNT                                       0 14
bits    CP_HQD_SUSPEND_WG_STATE_OFFSET                       OFFSET                                    2 24
bits    CP_GFX_HQD_ACTIVE                                    ACTIVE                                    0  1
bits    CP_GFX_HQD_BASE                                      RB_BASE                                   0 32
bits    CP_GFX_HQD_BASE_HI                                   RB_BASE_HI                                0  8
bits    CP_GFX_HQD_CNTL                                      RB_BUFSZ                                  0  6
bits    CP_GFX_HQD_CNTL                                      TMZ_STATE                                 6  1
bits    CP_GFX_HQD_CNTL                                      TMZ_MATCH                                 7  1
bits    CP_GFX_HQD_CNTL                                      RB_BLKSZ                                  8  6
bits    CP_GFX_HQD_CNTL                                      RB_NON_PRIV                              15  1
bits    CP_GFX_HQD_CNTL                                      BUF_SWAP                                 16  2
bits    CP_GFX_HQD_CNTL                                      MIN_AVAILSZ                              20  2
bits    CP_GFX_HQD_CNTL                                      MIN_IB_AVAILSZ                           22  2
bits    CP_GFX_HQD_CNTL                                      CACHE_POLICY                             24  2
bits    CP_GFX_HQD_CNTL                                      RB_VOLATILE                              26  1
bits    CP_GFX_HQD_CNTL                                      RB_NO_UPDATE                             27  1
bits    CP_GFX_HQD_CNTL                                      RB_EXE                                   28  1
bits    CP_GFX_HQD_CNTL                                      KMD_QUEUE                                29  1
bits    CP_GFX_HQD_CNTL                                      RB_RPTR_WR_ENA                           31  1
bits    CP_GFX_HQD_CSMD_RPTR                                 RB_RPTR                                   0 20
bits    CP_GFX_HQD_DEQUEUE_REQUEST                           DEQUEUE_REQ                               0  1
bits    CP_GFX_HQD_DEQUEUE_REQUEST                           IQ_REQ_PEND                               4  1
bits    CP_GFX_HQD_DEQUEUE_REQUEST                           IQ_REQ_PEND_EN                            9  1
bits    CP_GFX_HQD_DEQUEUE_REQUEST                           DEQUEUE_REQ_EN                           10  1
bits    CP_GFX_HQD_HQ_CONTROL0                               COMMAND                                   0  4
bits    CP_GFX_HQD_HQ_CONTROL0                               SPARES                                    4  4
bits    CP_GFX_HQD_HQ_STATUS0                                DEQUEUE_STATUS                            0  1
bits    CP_GFX_HQD_HQ_STATUS0                                OS_PREEMPT_STATUS                         4  2
bits    CP_GFX_HQD_HQ_STATUS0                                PREEMPT_ACK                               6  1
bits    CP_GFX_HQD_HQ_STATUS0                                QUEUE_IDLE                               30  1
bits    CP_GFX_HQD_MAPPED                                    MAPPED                                    0  1
bits    CP_GFX_HQD_OFFSET                                    RB_OFFSET                                 0 20
bits    CP_GFX_HQD_OFFSET                                    DISABLE_RB_OFFSET                        31  1
bits    CP_GFX_HQD_QUANTUM                                   QUANTUM_EN                                0  1
bits    CP_GFX_HQD_QUANTUM                                   QUANTUM_SCALE                             3  2
bits    CP_GFX_HQD_QUANTUM                                   QUANTUM_DURATION                          8  8
bits    CP_GFX_HQD_QUANTUM                                   QUANTUM_ACTIVE                           31  1
bits    CP_GFX_HQD_QUEUE_PRIORITY                            PRIORITY_LEVEL                            0  4
bits    CP_GFX_HQD_QUE_MGR_CONTROL                           DISABLE_IDLE_QUEUE_DISCONNECT             0  1
bits    CP_GFX_HQD_QUE_MGR_CONTROL                           DISABLE_CONNECT_HANDSHAKE                 4  1
bits    CP_GFX_HQD_QUE_MGR_CONTROL                           DISABLE_FETCHER_DISCONNECT                5  1
bits    CP_GFX_HQD_QUE_MGR_CONTROL                           FORCE_QUEUE_ACTIVE_EN                     6  1
bits    CP_GFX_HQD_QUE_MGR_CONTROL                           FORCE_ALLOW_DB_UPDATE_EN                  7  1
bits    CP_GFX_HQD_QUE_MGR_CONTROL                           FORCE_QUEUE                               8  3
bits    CP_GFX_HQD_QUE_MGR_CONTROL                           DISABLE_OFFSET_UPDATE                    11  1
bits    CP_GFX_HQD_QUE_MGR_CONTROL                           PRIORITY_PREEMPT_DISABLE                 13  1
bits    CP_GFX_HQD_QUE_MGR_CONTROL                           DISABLE_QUEUE_MGR                        15  1
bits    CP_GFX_HQD_QUE_MGR_CONTROL                           ENABLE_IDLE_MESSAGE                      16  1
bits    CP_GFX_HQD_QUE_MGR_CONTROL                           DISABLE_SWITCH_MESSAGE_IDLE              17  1
bits    CP_GFX_HQD_QUE_MGR_CONTROL                           ENABLE_SWITCH_MSG_PREEMPT                18  1
bits    CP_GFX_HQD_QUE_MGR_CONTROL                           DISABLE_MAPPED_QUEUE_IDLE_MSG            23  1
bits    CP_GFX_HQD_VMID                                      VMID                                      0  4
bits    CP_GFX_HQD_WPTR                                      RB_WPTR                                   0 32
bits    CP_GFX_HQD_WPTR_HI                                   RB_WPTR                                   0 32
bits    CP_GFX_MQD_BASE_ADDR                                 BASE_ADDR                                 2 30
bits    CP_GFX_MQD_BASE_ADDR_HI                              BASE_ADDR_HI                              0 16
bits    CP_GFX_MQD_BASE_ADDR_HI                              APP_VMID                                 28  4
bits    SCRATCH_REG0                                         SCRATCH_REG0                              0 32
bits    SCRATCH_REG1                                         SCRATCH_REG1                              0 32
bits    SCRATCH_REG2                                         SCRATCH_REG2                              0 32
bits    SCRATCH_REG3                                         SCRATCH_REG3                              0 32
bits    RLC_CP_SCHEDULERS                                    scheduler0                                0  8
bits    RLC_CP_SCHEDULERS                                    scheduler1                                8  8
bits    RLC_CNTL                                             RLC_ENABLE_F32                            0  1
bits    RLC_CNTL                                             FORCE_RETRY                               1  1
bits    RLC_CNTL                                             READ_CACHE_DISABLE                        2  1
bits    RLC_CNTL                                             RLC_STEP_F32                              3  1
bits    RLC_CNTL                                             RESERVED                                  4 28
bits    RLC_CGCG_CGLS_CTRL                                   CGCG_EN                                   0  1
bits    RLC_CGCG_CGLS_CTRL                                   CGLS_EN                                   1  1
bits    RLC_CGCG_CGLS_CTRL                                   CGLS_REP_COMPANSAT_DELAY                  2  6
bits    RLC_CGCG_CGLS_CTRL                                   CGCG_GFX_IDLE_THRESHOLD                   8 19
bits    RLC_CGCG_CGLS_CTRL                                   CGCG_CONTROLLER                          27  1
bits    RLC_CGCG_CGLS_CTRL                                   CGCG_REG_CTRL                            28  1
bits    RLC_CGCG_CGLS_CTRL                                   SLEEP_MODE                               29  2
bits    RLC_CGCG_CGLS_CTRL                                   SIM_SILICON_EN                           31  1
bits    RLC_CGCG_CGLS_CTRL_3D                                CGCG_EN                                   0  1
bits    RLC_CGCG_CGLS_CTRL_3D                                CGLS_EN                                   1  1
bits    RLC_CGCG_CGLS_CTRL_3D                                CGLS_REP_COMPANSAT_DELAY                  2  6
bits    RLC_CGCG_CGLS_CTRL_3D                                CGCG_GFX_IDLE_THRESHOLD                   8 19
bits    RLC_CGCG_CGLS_CTRL_3D                                CGCG_CONTROLLER                          27  1
bits    RLC_CGCG_CGLS_CTRL_3D                                CGCG_REG_CTRL                            28  1
bits    RLC_CGCG_CGLS_CTRL_3D                                SLEEP_MODE                               29  2
bits    RLC_CGCG_CGLS_CTRL_3D                                SIM_SILICON_EN                           31  1
bits    RLC_CGTT_MGCG_OVERRIDE                               RLC_REPEATER_FGCG_OVERRIDE                0  1
bits    RLC_CGTT_MGCG_OVERRIDE                               RLC_CGTT_SCLK_OVERRIDE                    1  1
bits    RLC_CGTT_MGCG_OVERRIDE                               GFXIP_MGCG_OVERRIDE                       2  1
bits    RLC_CGTT_MGCG_OVERRIDE                               GFXIP_CGCG_OVERRIDE                       3  1
bits    RLC_CGTT_MGCG_OVERRIDE                               GFXIP_CGLS_OVERRIDE                       4  1
bits    RLC_CGTT_MGCG_OVERRIDE                               GRBM_CGTT_SCLK_OVERRIDE                   5  1
bits    RLC_CGTT_MGCG_OVERRIDE                               GFXIP_MGLS_OVERRIDE                       6  1
bits    RLC_CGTT_MGCG_OVERRIDE                               GFXIP_GFX3D_CG_OVERRIDE                   7  1
bits    RLC_CGTT_MGCG_OVERRIDE                               GFXIP_FGCG_OVERRIDE                       8  1
bits    RLC_CGTT_MGCG_OVERRIDE                               GFXIP_REPEATER_FGCG_OVERRIDE              9  1
bits    RLC_CGTT_MGCG_OVERRIDE                               PERFMON_CLOCK_STATE                      10  1
bits    RLC_CGTT_MGCG_OVERRIDE                               RESERVED_16_11                           11  6
bits    RLC_CGTT_MGCG_OVERRIDE                               GC_CAC_MGCG_CLK_CNTL                     17  1
bits    RLC_CGTT_MGCG_OVERRIDE                               SE_CAC_MGCG_CLK_CNTL                     18  1
bits    RLC_CGTT_MGCG_OVERRIDE                               RESERVED_31_19                           19 13
bits    RLC_PG_CNTL                                          GFX_POWER_GATING_ENABLE                   0  1
bits    RLC_PG_CNTL                                          GFX_POWER_GATING_SRC                      1  1
bits    RLC_PG_CNTL                                          DYN_PER_WGP_PG_ENABLE                     2  1
bits    RLC_PG_CNTL                                          STATIC_PER_WGP_PG_ENABLE                  3  1
bits    RLC_PG_CNTL                                          GFX_PIPELINE_PG_ENABLE                    4  1
bits    RLC_PG_CNTL                                          RESERVED                                  5  8
bits    RLC_PG_CNTL                                          MEM_DS_DISABLE                           13  1
bits    RLC_PG_CNTL                                          PG_OVERRIDE                              14  1
bits    RLC_PG_CNTL                                          CP_PG_DISABLE                            15  1
bits    RLC_PG_CNTL                                          CHUB_HANDSHAKE_ENABLE                    16  1
bits    RLC_PG_CNTL                                          SMU_CLK_SLOWDOWN_ON_PU_ENABLE            17  1
bits    RLC_PG_CNTL                                          SMU_CLK_SLOWDOWN_ON_PD_ENABLE            18  1
bits    RLC_PG_CNTL                                          RESERVED1                                19  2
bits    RLC_PG_CNTL                                          Ultra_Low_Voltage_Enable                 21  1
bits    RLC_PG_CNTL                                          RESERVED2                                22  1
bits    RLC_PG_CNTL                                          SMU_HANDSHAKE_DISABLE                    23  1
bits    RLC_PG_DELAY_3                                       CGCG_ACTIVE_BEFORE_CGPG                   0  8
bits    RLC_PG_DELAY_3                                       RESERVED                                  8 24
bits    RLC_CSIB_ADDR_HI                                     ADDRESS                                   0 16
bits    RLC_CSIB_ADDR_LO                                     ADDRESS                                   0 32
bits    RLC_CSIB_LENGTH                                      LENGTH                                    0 32
bits    RLC_SRM_CNTL                                         SRM_ENABLE                                0  1
bits    RLC_SRM_CNTL                                         AUTO_INCR_ADDR                            1  1
bits    RLC_SRM_CNTL                                         RESERVED                                  2 30
bits    RLC_SPM_MC_CNTL                                      RLC_SPM_VMID                              0  4
bits    RLC_SPM_MC_CNTL                                      RLC_SPM_POLICY                            4  2
bits    RLC_SPM_MC_CNTL                                      RLC_SPM_PERF_CNTR                         6  1
bits    RLC_SPM_MC_CNTL                                      RLC_SPM_FED                               7  1
bits    RLC_SPM_MC_CNTL                                      RLC_SPM_MTYPE_OVER                        8  1
bits    RLC_SPM_MC_CNTL                                      RLC_SPM_MTYPE                             9  3
bits    RLC_SPM_MC_CNTL                                      RLC_SPM_BC                               12  1
bits    RLC_SPM_MC_CNTL                                      RLC_SPM_RO                               13  1
bits    RLC_SPM_MC_CNTL                                      RLC_SPM_VOL                              14  1
bits    RLC_SPM_MC_CNTL                                      RLC_SPM_NOFILL                           15  1
bits    RLC_SPM_MC_CNTL                                      RESERVED_3                               16  2
bits    RLC_SPM_MC_CNTL                                      RLC_SPM_LLC_NOALLOC                      18  1
bits    RLC_SPM_MC_CNTL                                      RLC_SPM_LLC_NOALLOC_OVER                 19  1
bits    RLC_SPM_MC_CNTL                                      RESERVED                                 20 12
bits    RLC_SAFE_MODE                                        CMD                                       0  1
bits    RLC_SAFE_MODE                                        MESSAGE                                   1  4
bits    RLC_SAFE_MODE                                        RESERVED1                                 5  3
bits    RLC_SAFE_MODE                                        RESPONSE                                  8  4
bits    RLC_SAFE_MODE                                        RESERVED                                 12 20
bits    RLC_SPARE_INT_0                                      DATA                                      0 30
bits    RLC_SPARE_INT_0                                      PROCESSING                               30  1
bits    RLC_SPARE_INT_0                                      COMPLETE                                 31  1
bits    RLC_GPM_THREAD_ENABLE                                THREAD0_ENABLE                            0  1
bits    RLC_GPM_THREAD_ENABLE                                THREAD1_ENABLE                            1  1
bits    RLC_GPM_THREAD_ENABLE                                THREAD2_ENABLE                            2  1
bits    RLC_GPM_THREAD_ENABLE                                THREAD3_ENABLE                            3  1
bits    RLC_GPM_THREAD_ENABLE                                RESERVED                                  4 28
bits    RLC_GPM_UCODE_ADDR                                   UCODE_ADDR                                0 14
bits    RLC_GPM_UCODE_ADDR                                   RESERVED                                 14 18
bits    RLC_GPM_UCODE_DATA                                   UCODE_DATA                                0 32
bits    RLC_GPU_IOV_F32_CNTL                                 ENABLE                                    0  1
bits    RLC_GPU_IOV_UCODE_ADDR                               UCODE_ADDR                                0 12
bits    RLC_GPU_IOV_UCODE_ADDR                               RESERVED                                 12 20
bits    RLC_GPU_IOV_UCODE_DATA                               UCODE_DATA                                0 32
bits    RLC_LX6_CNTL                                         BRESET                                    0  1
bits    RLC_LX6_CNTL                                         RUNSTALL                                  1  1
bits    RLC_LX6_CNTL                                         PDEBUG_ENABLE                             2  1
bits    RLC_LX6_CNTL                                         STAT_VECTOR_SEL                           3  1
bits    RLC_LX6_DRAM_ADDR                                    ADDR                                      0 11
bits    RLC_LX6_DRAM_DATA                                    DATA                                      0 32
bits    RLC_LX6_IRAM_ADDR                                    ADDR                                      0 12
bits    RLC_LX6_IRAM_DATA                                    DATA                                      0 32
bits    RLC_PACE_UCODE_ADDR                                  UCODE_ADDR                                0 12
bits    RLC_PACE_UCODE_ADDR                                  RESERVED                                 12 20
bits    RLC_PACE_UCODE_DATA                                  UCODE_DATA                                0 32
bits    RLC_RLCS_BOOTLOAD_STATUS                             GFX_INIT_DONE                             0  1
bits    RLC_RLCS_BOOTLOAD_STATUS                             RLC_GPM_IRAM_LOADED                       3  1
bits    RLC_RLCS_BOOTLOAD_STATUS                             RLC_GPM_IRAM_DONE                         4  1
bits    RLC_RLCS_BOOTLOAD_STATUS                             RESERVED                                  5 26
bits    RLC_RLCS_BOOTLOAD_STATUS                             BOOTLOAD_COMPLETE                        31  1
bits    GFX_IMU_SCRATCH_0                                    DATA                                      0 32
bits    SQ_IND_INDEX                                         WAVE_ID                                   0  5
bits    SQ_IND_INDEX                                         WORKITEM_ID                               5  6
bits    SQ_IND_INDEX                                         AUTO_INCR                                11  1
bits    SQ_IND_INDEX                                         INDEX                                    16 16
bits    SQ_IND_DATA                                          DATA                                      0 32
bits    SQ_CMD                                               CMD                                       0  4
bits    SQ_CMD                                               MODE                                      4  3
bits    SQ_CMD                                               CHECK_VMID                                7  1
bits    SQ_CMD                                               DATA                                      8  4
bits    SQ_CMD                                               WAVE_ID                                  16  5
bits    SQ_CMD                                               QUEUE_ID                                 24  3
bits    SQ_CMD                                               VM_ID                                    28  4
bits    SQC_CACHES                                           TARGET_INST                               0  1
bits    SQC_CACHES                                           TARGET_DATA                               1  1
bits    SQC_CACHES                                           INVALIDATE                                2  1
bits    SQC_CACHES                                           COMPLETE                                 16  1
bits    SQG_STATUS                                           REG_BUSY                                  0  1
bits    CPC_UTCL1_STATUS                                     FAULT_DETECTED                            0  1
bits    CPC_UTCL1_STATUS                                     RETRY_DETECTED                            1  1
bits    CPC_UTCL1_STATUS                                     PRT_DETECTED                              2  1
bits    CPC_UTCL1_STATUS                                     FAULT_UTCL1ID                             8  6
bits    CPC_UTCL1_STATUS                                     RETRY_UTCL1ID                            16  6
bits    CPC_UTCL1_STATUS                                     PRT_UTCL1ID                              24  6
bits    CPF_UTCL1_STATUS                                     FAULT_DETECTED                            0  1
bits    CPF_UTCL1_STATUS                                     RETRY_DETECTED                            1  1
bits    CPF_UTCL1_STATUS                                     PRT_DETECTED                              2  1
bits    CPF_UTCL1_STATUS                                     FAULT_UTCL1ID                             8  6
bits    CPF_UTCL1_STATUS                                     RETRY_UTCL1ID                            16  6
bits    CPF_UTCL1_STATUS                                     PRT_UTCL1ID                              24  6
bits    CPG_UTCL1_STATUS                                     FAULT_DETECTED                            0  1
bits    CPG_UTCL1_STATUS                                     RETRY_DETECTED                            1  1
bits    CPG_UTCL1_STATUS                                     PRT_DETECTED                              2  1
bits    CPG_UTCL1_STATUS                                     FAULT_UTCL1ID                             8  6
bits    CPG_UTCL1_STATUS                                     RETRY_UTCL1ID                            16  6
bits    CPG_UTCL1_STATUS                                     PRT_UTCL1ID                              24  6
bits    IA_UTCL1_STATUS                                      FAULT_DETECTED                            0  1
bits    IA_UTCL1_STATUS                                      RETRY_DETECTED                            1  1
bits    IA_UTCL1_STATUS                                      PRT_DETECTED                              2  1
bits    IA_UTCL1_STATUS                                      FAULT_UTCL1ID                             8  6
bits    IA_UTCL1_STATUS                                      RETRY_UTCL1ID                            16  6
bits    IA_UTCL1_STATUS                                      PRT_UTCL1ID                              24  6
bits    IA_UTCL1_STATUS_2                                    IA_BUSY                                   0  1
bits    IA_UTCL1_STATUS_2                                    IA_DMA_BUSY                               1  1
bits    IA_UTCL1_STATUS_2                                    IA_DMA_REQ_BUSY                           2  1
bits    IA_UTCL1_STATUS_2                                    IA_GRP_BUSY                               3  1
bits    IA_UTCL1_STATUS_2                                    IA_ADC_BUSY                               4  1
bits    IA_UTCL1_STATUS_2                                    FAULT_DETECTED                            5  1
bits    IA_UTCL1_STATUS_2                                    RETRY_DETECTED                            6  1
bits    IA_UTCL1_STATUS_2                                    PRT_DETECTED                              7  1
bits    IA_UTCL1_STATUS_2                                    FAULT_UTCL1ID                             8  6
bits    IA_UTCL1_STATUS_2                                    RETRY_UTCL1ID                            16  6
bits    IA_UTCL1_STATUS_2                                    PRT_UTCL1ID                              24  6
bits    RLC_UTCL1_STATUS                                     FAULT_DETECTED                            0  1
bits    RLC_UTCL1_STATUS                                     RETRY_DETECTED                            1  1
bits    RLC_UTCL1_STATUS                                     PRT_DETECTED                              2  1
bits    RLC_UTCL1_STATUS                                     RESERVED                                  3  5
bits    RLC_UTCL1_STATUS                                     FAULT_UTCL1ID                             8  6
bits    RLC_UTCL1_STATUS                                     RESERVED_1                               14  2
bits    RLC_UTCL1_STATUS                                     RETRY_UTCL1ID                            16  6
bits    RLC_UTCL1_STATUS                                     RESERVED_2                               22  2
bits    RLC_UTCL1_STATUS                                     PRT_UTCL1ID                              24  6
bits    RLC_UTCL1_STATUS                                     RESERVED_3                               30  2
bits    RMI_UTCL1_STATUS                                     FAULT_DETECTED                            0  1
bits    RMI_UTCL1_STATUS                                     RETRY_DETECTED                            1  1
bits    RMI_UTCL1_STATUS                                     PRT_DETECTED                              2  1
bits    WD_UTCL1_STATUS                                      FAULT_DETECTED                            0  1
bits    WD_UTCL1_STATUS                                      RETRY_DETECTED                            1  1
bits    WD_UTCL1_STATUS                                      PRT_DETECTED                              2  1
bits    WD_UTCL1_STATUS                                      FAULT_UTCL1ID                             8  6
bits    WD_UTCL1_STATUS                                      RETRY_UTCL1ID                            16  6
bits    WD_UTCL1_STATUS                                      PRT_UTCL1ID                              24  6
bits    TCP_WATCH0_ADDR_H                                    ADDR                                      0 16
bits    TCP_WATCH0_ADDR_L                                    ADDR                                      7 25
bits    TCP_WATCH1_ADDR_H                                    ADDR                                      0 16
bits    SDMA0_RLC_CGCG_CTRL                                  CGCG_INT_ENABLE                           1  1
bits    SDMA0_RLC_CGCG_CTRL                                  CGCG_IDLE_HYSTERESIS                     16 16
bits    SDMA1_RLC_CGCG_CTRL                                  CGCG_INT_ENABLE                           1  1
bits    SDMA1_RLC_CGCG_CTRL                                  CGCG_IDLE_HYSTERESIS                     16 16
bits    SDMA0_QUEUE_RESET_REQ                                QUEUE0_RESET                              0  1
bits    SDMA0_QUEUE_RESET_REQ                                QUEUE1_RESET                              1  1
bits    SDMA0_QUEUE_RESET_REQ                                QUEUE2_RESET                              2  1
bits    SDMA0_QUEUE_RESET_REQ                                QUEUE3_RESET                              3  1
bits    SDMA0_QUEUE_RESET_REQ                                QUEUE4_RESET                              4  1
bits    SDMA0_QUEUE_RESET_REQ                                QUEUE5_RESET                              5  1
bits    SDMA0_QUEUE_RESET_REQ                                QUEUE6_RESET                              6  1
bits    SDMA0_QUEUE_RESET_REQ                                QUEUE7_RESET                              7  1
bits    SDMA0_QUEUE_RESET_REQ                                RESERVED                                  8 24
bits    SDMA1_QUEUE_RESET_REQ                                QUEUE0_RESET                              0  1
bits    SDMA1_QUEUE_RESET_REQ                                QUEUE1_RESET                              1  1
bits    SDMA1_QUEUE_RESET_REQ                                QUEUE2_RESET                              2  1
bits    SDMA1_QUEUE_RESET_REQ                                QUEUE3_RESET                              3  1
bits    SDMA1_QUEUE_RESET_REQ                                QUEUE4_RESET                              4  1
bits    SDMA1_QUEUE_RESET_REQ                                QUEUE5_RESET                              5  1
bits    SDMA1_QUEUE_RESET_REQ                                QUEUE6_RESET                              6  1
bits    SDMA1_QUEUE_RESET_REQ                                QUEUE7_RESET                              7  1
bits    SDMA1_QUEUE_RESET_REQ                                RESERVED                                  8 24
bits    GCMC_VM_FB_LOCATION_BASE                             FB_BASE                                   0 24
bits    GCMC_VM_FB_LOCATION_TOP                              FB_TOP                                    0 24
bits    GCMC_VM_FB_OFFSET                                    FB_OFFSET                                 0 24
bits    GCMC_VM_AGP_BASE                                     AGP_BASE                                  0 24
bits    GCMC_VM_AGP_BOT                                      AGP_BOT                                   0 24
bits    GCMC_VM_AGP_TOP                                      AGP_TOP                                   0 24
bits    GCMC_VM_SYSTEM_APERTURE_LOW_ADDR                     LOGICAL_ADDR                              0 30
bits    GCMC_VM_SYSTEM_APERTURE_HIGH_ADDR                    LOGICAL_ADDR                              0 30
bits    GCMC_VM_SYSTEM_APERTURE_DEFAULT_ADDR_LSB             PHYSICAL_PAGE_NUMBER_LSB                  0 32
bits    GCMC_VM_SYSTEM_APERTURE_DEFAULT_ADDR_MSB             PHYSICAL_PAGE_NUMBER_MSB                  0  4
bits    GCMC_VM_MX_L1_TLB_CNTL                               ENABLE_L1_TLB                             0  1
bits    GCMC_VM_MX_L1_TLB_CNTL                               SYSTEM_ACCESS_MODE                        3  2
bits    GCMC_VM_MX_L1_TLB_CNTL                               SYSTEM_APERTURE_UNMAPPED_ACCESS           5  1
bits    GCMC_VM_MX_L1_TLB_CNTL                               ENABLE_ADVANCED_DRIVER_MODEL              6  1
bits    GCMC_VM_MX_L1_TLB_CNTL                               ECO_BITS                                  7  4
bits    GCMC_VM_MX_L1_TLB_CNTL                               MTYPE                                    11  3
bits    GCVM_L2_CNTL                                         ENABLE_L2_CACHE                           0  1
bits    GCVM_L2_CNTL                                         ENABLE_L2_FRAGMENT_PROCESSING             1  1
bits    GCVM_L2_CNTL                                         L2_CACHE_PTE_ENDIAN_SWAP_MODE             2  2
bits    GCVM_L2_CNTL                                         L2_CACHE_PDE_ENDIAN_SWAP_MODE             4  2
bits    GCVM_L2_CNTL                                         L2_PDE0_CACHE_TAG_GENERATION_MODE         8  1
bits    GCVM_L2_CNTL                                         ENABLE_L2_PTE_CACHE_LRU_UPDATE_BY_WRITE   9  1
bits    GCVM_L2_CNTL                                         ENABLE_L2_PDE0_CACHE_LRU_UPDATE_BY_WRITE 10  1
bits    GCVM_L2_CNTL                                         ENABLE_DEFAULT_PAGE_OUT_TO_SYSTEM_MEMORY 11  1
bits    GCVM_L2_CNTL                                         L2_PDE0_CACHE_SPLIT_MODE                 12  3
bits    GCVM_L2_CNTL                                         EFFECTIVE_L2_QUEUE_SIZE                  15  3
bits    GCVM_L2_CNTL                                         PDE_FAULT_CLASSIFICATION                 18  1
bits    GCVM_L2_CNTL                                         CONTEXT1_IDENTITY_ACCESS_MODE            19  2
bits    GCVM_L2_CNTL                                         IDENTITY_MODE_FRAGMENT_SIZE              21  5
bits    GCVM_L2_CNTL                                         L2_PTE_CACHE_ADDR_MODE                   26  2
bits    GCVM_L2_CNTL2                                        INVALIDATE_ALL_L1_TLBS                    0  1
bits    GCVM_L2_CNTL2                                        INVALIDATE_L2_CACHE                       1  1
bits    GCVM_L2_CNTL2                                        DISABLE_INVALIDATE_PER_DOMAIN            21  1
bits    GCVM_L2_CNTL2                                        DISABLE_BIGK_CACHE_OPTIMIZATION          22  1
bits    GCVM_L2_CNTL2                                        L2_PTE_CACHE_VMID_MODE                   23  3
bits    GCVM_L2_CNTL2                                        INVALIDATE_CACHE_MODE                    26  2
bits    GCVM_L2_CNTL2                                        PDE_CACHE_EFFECTIVE_SIZE                 28  3
bits    GCVM_L2_CNTL3                                        BANK_SELECT                               0  6
bits    GCVM_L2_CNTL3                                        L2_CACHE_UPDATE_MODE                      6  2
bits    GCVM_L2_CNTL3                                        L2_CACHE_UPDATE_WILDCARD_REFERENCE_VALUE  8  5
bits    GCVM_L2_CNTL3                                        L2_CACHE_BIGK_FRAGMENT_SIZE              15  5
bits    GCVM_L2_CNTL3                                        L2_CACHE_BIGK_ASSOCIATIVITY              20  1
bits    GCVM_L2_CNTL3                                        L2_CACHE_4K_EFFECTIVE_SIZE               21  3
bits    GCVM_L2_CNTL3                                        L2_CACHE_BIGK_EFFECTIVE_SIZE             24  4
bits    GCVM_L2_CNTL3                                        L2_CACHE_4K_FORCE_MISS                   28  1
bits    GCVM_L2_CNTL3                                        L2_CACHE_BIGK_FORCE_MISS                 29  1
bits    GCVM_L2_CNTL3                                        PDE_CACHE_FORCE_MISS                     30  1
bits    GCVM_L2_CNTL3                                        L2_CACHE_4K_ASSOCIATIVITY                31  1
bits    GCVM_L2_CNTL4                                        L2_CACHE_4K_PARTITION_COUNT               0  6
bits    GCVM_L2_CNTL4                                        VMC_TAP_PDE_REQUEST_PHYSICAL              6  1
bits    GCVM_L2_CNTL4                                        VMC_TAP_PTE_REQUEST_PHYSICAL              7  1
bits    GCVM_L2_CNTL4                                        MM_NONRT_IFIFO_ACTIVE_TRANSACTION_LIMIT   8 10
bits    GCVM_L2_CNTL4                                        MM_SOFTRT_IFIFO_ACTIVE_TRANSACTION_LIMIT 18 10
bits    GCVM_L2_CNTL4                                        BPM_CGCGLS_OVERRIDE                      28  1
bits    GCVM_L2_CNTL4                                        GC_CH_FGCG_OFF                           29  1
bits    GCVM_L2_CNTL4                                        VFIFO_HEAD_OF_QUEUE                      30  1
bits    GCVM_L2_CNTL4                                        VFIFO_VISIBLE_BANK_SILOS                 31  1
bits    GCVM_L2_CNTL5                                        L2_CACHE_SMALLK_FRAGMENT_SIZE             0  5
bits    GCVM_L2_CNTL5                                        WALKER_PRIORITY_CLIENT_ID                 5  9
bits    GCVM_L2_CNTL5                                        WALKER_FETCH_PDE_NOALLOC_ENABLE          14  1
bits    GCVM_L2_CNTL5                                        WALKER_FETCH_PDE_MTYPE_ENABLE            15  1
bits    GCVM_L2_CNTL5                                        UTCL2_ATC_REQ_FGCG_OFF                   16  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL                        CLEAR_PROTECTION_FAULT_STATUS_ADDR        0  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL                        ALLOW_SUBSEQUENT_PROTECTION_FAULT_STATUS_ADDR_UPDATES  1  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL                        RANGE_PROTECTION_FAULT_ENABLE_DEFAULT     2  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL                        PDE0_PROTECTION_FAULT_ENABLE_DEFAULT      3  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL                        PDE1_PROTECTION_FAULT_ENABLE_DEFAULT      4  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL                        PDE2_PROTECTION_FAULT_ENABLE_DEFAULT      5  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL                        TRANSLATE_FURTHER_PROTECTION_FAULT_ENABLE_DEFAULT  6  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL                        NACK_PROTECTION_FAULT_ENABLE_DEFAULT      7  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL                        DUMMY_PAGE_PROTECTION_FAULT_ENABLE_DEFAULT  8  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL                        VALID_PROTECTION_FAULT_ENABLE_DEFAULT     9  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL                        READ_PROTECTION_FAULT_ENABLE_DEFAULT     10  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL                        WRITE_PROTECTION_FAULT_ENABLE_DEFAULT    11  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL                        EXECUTE_PROTECTION_FAULT_ENABLE_DEFAULT  12  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL                        CLIENT_ID_NO_RETRY_FAULT_INTERRUPT       13 16
bits    GCVM_L2_PROTECTION_FAULT_CNTL                        OTHER_CLIENT_ID_NO_RETRY_FAULT_INTERRUPT 29  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL                        CRASH_ON_NO_RETRY_FAULT                  30  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL                        CRASH_ON_RETRY_FAULT                     31  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL2                       CLIENT_ID_PRT_FAULT_INTERRUPT             0 16
bits    GCVM_L2_PROTECTION_FAULT_CNTL2                       OTHER_CLIENT_ID_PRT_FAULT_INTERRUPT      16  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL2                       ACTIVE_PAGE_MIGRATION_PTE                17  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL2                       ACTIVE_PAGE_MIGRATION_PTE_READ_RETRY     18  1
bits    GCVM_L2_PROTECTION_FAULT_CNTL2                       ENABLE_RETRY_FAULT_INTERRUPT             19  1
bits    GCVM_L2_PROTECTION_FAULT_STATUS                      MORE_FAULTS                               0  1
bits    GCVM_L2_PROTECTION_FAULT_STATUS                      WALKER_ERROR                              1  3
bits    GCVM_L2_PROTECTION_FAULT_STATUS                      PERMISSION_FAULTS                         4  4
bits    GCVM_L2_PROTECTION_FAULT_STATUS                      MAPPING_ERROR                             8  1
bits    GCVM_L2_PROTECTION_FAULT_STATUS                      CID                                       9  9
bits    GCVM_L2_PROTECTION_FAULT_STATUS                      RW                                       18  1
bits    GCVM_L2_PROTECTION_FAULT_STATUS                      ATOMIC                                   19  1
bits    GCVM_L2_PROTECTION_FAULT_STATUS                      VMID                                     20  4
bits    GCVM_L2_PROTECTION_FAULT_STATUS                      VF                                       24  1
bits    GCVM_L2_PROTECTION_FAULT_STATUS                      VFID                                     25  4
bits    GCVM_L2_PROTECTION_FAULT_STATUS                      PRT                                      29  1
bits    GCVM_L2_PROTECTION_FAULT_DEFAULT_ADDR_LO32           PHYSICAL_PAGE_ADDR_LO32                   0 32
bits    GCVM_L2_PROTECTION_FAULT_DEFAULT_ADDR_HI32           PHYSICAL_PAGE_ADDR_HI4                    0  4
bits    GCVM_L2_CONTEXT1_IDENTITY_APERTURE_LOW_ADDR_LO32     LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_L2_CONTEXT1_IDENTITY_APERTURE_LOW_ADDR_HI32     LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_L2_CONTEXT1_IDENTITY_APERTURE_HIGH_ADDR_LO32    LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_L2_CONTEXT1_IDENTITY_APERTURE_HIGH_ADDR_HI32    LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_L2_CONTEXT_IDENTITY_PHYSICAL_OFFSET_LO32        PHYSICAL_PAGE_OFFSET_LO32                 0 32
bits    GCVM_L2_CONTEXT_IDENTITY_PHYSICAL_OFFSET_HI32        PHYSICAL_PAGE_OFFSET_HI4                  0  4
bits    GCVM_CONTEXT0_CNTL                                   ENABLE_CONTEXT                            0  1
bits    GCVM_CONTEXT0_CNTL                                   PAGE_TABLE_DEPTH                          1  2
bits    GCVM_CONTEXT0_CNTL                                   PAGE_TABLE_BLOCK_SIZE                     3  4
bits    GCVM_CONTEXT0_CNTL                                   RETRY_PERMISSION_OR_INVALID_PAGE_FAULT    7  1
bits    GCVM_CONTEXT0_CNTL                                   RETRY_OTHER_FAULT                         8  1
bits    GCVM_CONTEXT0_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_INTERRUPT   9  1
bits    GCVM_CONTEXT0_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_DEFAULT    10  1
bits    GCVM_CONTEXT0_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_INTERRUPT 11  1
bits    GCVM_CONTEXT0_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_DEFAULT 12  1
bits    GCVM_CONTEXT0_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_INTERRUPT   13  1
bits    GCVM_CONTEXT0_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_DEFAULT     14  1
bits    GCVM_CONTEXT0_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_INTERRUPT  15  1
bits    GCVM_CONTEXT0_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_DEFAULT    16  1
bits    GCVM_CONTEXT0_CNTL                                   READ_PROTECTION_FAULT_ENABLE_INTERRUPT   17  1
bits    GCVM_CONTEXT0_CNTL                                   READ_PROTECTION_FAULT_ENABLE_DEFAULT     18  1
bits    GCVM_CONTEXT0_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_INTERRUPT  19  1
bits    GCVM_CONTEXT0_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_DEFAULT    20  1
bits    GCVM_CONTEXT0_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_INTERRUPT 21  1
bits    GCVM_CONTEXT0_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_DEFAULT  22  1
bits    GCVM_CONTEXT1_CNTL                                   ENABLE_CONTEXT                            0  1
bits    GCVM_CONTEXT1_CNTL                                   PAGE_TABLE_DEPTH                          1  2
bits    GCVM_CONTEXT1_CNTL                                   PAGE_TABLE_BLOCK_SIZE                     3  4
bits    GCVM_CONTEXT1_CNTL                                   RETRY_PERMISSION_OR_INVALID_PAGE_FAULT    7  1
bits    GCVM_CONTEXT1_CNTL                                   RETRY_OTHER_FAULT                         8  1
bits    GCVM_CONTEXT1_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_INTERRUPT   9  1
bits    GCVM_CONTEXT1_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_DEFAULT    10  1
bits    GCVM_CONTEXT1_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_INTERRUPT 11  1
bits    GCVM_CONTEXT1_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_DEFAULT 12  1
bits    GCVM_CONTEXT1_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_INTERRUPT   13  1
bits    GCVM_CONTEXT1_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_DEFAULT     14  1
bits    GCVM_CONTEXT1_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_INTERRUPT  15  1
bits    GCVM_CONTEXT1_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_DEFAULT    16  1
bits    GCVM_CONTEXT1_CNTL                                   READ_PROTECTION_FAULT_ENABLE_INTERRUPT   17  1
bits    GCVM_CONTEXT1_CNTL                                   READ_PROTECTION_FAULT_ENABLE_DEFAULT     18  1
bits    GCVM_CONTEXT1_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_INTERRUPT  19  1
bits    GCVM_CONTEXT1_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_DEFAULT    20  1
bits    GCVM_CONTEXT1_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_INTERRUPT 21  1
bits    GCVM_CONTEXT1_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_DEFAULT  22  1
bits    GCVM_CONTEXT2_CNTL                                   ENABLE_CONTEXT                            0  1
bits    GCVM_CONTEXT2_CNTL                                   PAGE_TABLE_DEPTH                          1  2
bits    GCVM_CONTEXT2_CNTL                                   PAGE_TABLE_BLOCK_SIZE                     3  4
bits    GCVM_CONTEXT2_CNTL                                   RETRY_PERMISSION_OR_INVALID_PAGE_FAULT    7  1
bits    GCVM_CONTEXT2_CNTL                                   RETRY_OTHER_FAULT                         8  1
bits    GCVM_CONTEXT2_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_INTERRUPT   9  1
bits    GCVM_CONTEXT2_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_DEFAULT    10  1
bits    GCVM_CONTEXT2_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_INTERRUPT 11  1
bits    GCVM_CONTEXT2_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_DEFAULT 12  1
bits    GCVM_CONTEXT2_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_INTERRUPT   13  1
bits    GCVM_CONTEXT2_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_DEFAULT     14  1
bits    GCVM_CONTEXT2_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_INTERRUPT  15  1
bits    GCVM_CONTEXT2_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_DEFAULT    16  1
bits    GCVM_CONTEXT2_CNTL                                   READ_PROTECTION_FAULT_ENABLE_INTERRUPT   17  1
bits    GCVM_CONTEXT2_CNTL                                   READ_PROTECTION_FAULT_ENABLE_DEFAULT     18  1
bits    GCVM_CONTEXT2_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_INTERRUPT  19  1
bits    GCVM_CONTEXT2_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_DEFAULT    20  1
bits    GCVM_CONTEXT2_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_INTERRUPT 21  1
bits    GCVM_CONTEXT2_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_DEFAULT  22  1
bits    GCVM_CONTEXT3_CNTL                                   ENABLE_CONTEXT                            0  1
bits    GCVM_CONTEXT3_CNTL                                   PAGE_TABLE_DEPTH                          1  2
bits    GCVM_CONTEXT3_CNTL                                   PAGE_TABLE_BLOCK_SIZE                     3  4
bits    GCVM_CONTEXT3_CNTL                                   RETRY_PERMISSION_OR_INVALID_PAGE_FAULT    7  1
bits    GCVM_CONTEXT3_CNTL                                   RETRY_OTHER_FAULT                         8  1
bits    GCVM_CONTEXT3_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_INTERRUPT   9  1
bits    GCVM_CONTEXT3_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_DEFAULT    10  1
bits    GCVM_CONTEXT3_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_INTERRUPT 11  1
bits    GCVM_CONTEXT3_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_DEFAULT 12  1
bits    GCVM_CONTEXT3_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_INTERRUPT   13  1
bits    GCVM_CONTEXT3_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_DEFAULT     14  1
bits    GCVM_CONTEXT3_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_INTERRUPT  15  1
bits    GCVM_CONTEXT3_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_DEFAULT    16  1
bits    GCVM_CONTEXT3_CNTL                                   READ_PROTECTION_FAULT_ENABLE_INTERRUPT   17  1
bits    GCVM_CONTEXT3_CNTL                                   READ_PROTECTION_FAULT_ENABLE_DEFAULT     18  1
bits    GCVM_CONTEXT3_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_INTERRUPT  19  1
bits    GCVM_CONTEXT3_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_DEFAULT    20  1
bits    GCVM_CONTEXT3_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_INTERRUPT 21  1
bits    GCVM_CONTEXT3_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_DEFAULT  22  1
bits    GCVM_CONTEXT4_CNTL                                   ENABLE_CONTEXT                            0  1
bits    GCVM_CONTEXT4_CNTL                                   PAGE_TABLE_DEPTH                          1  2
bits    GCVM_CONTEXT4_CNTL                                   PAGE_TABLE_BLOCK_SIZE                     3  4
bits    GCVM_CONTEXT4_CNTL                                   RETRY_PERMISSION_OR_INVALID_PAGE_FAULT    7  1
bits    GCVM_CONTEXT4_CNTL                                   RETRY_OTHER_FAULT                         8  1
bits    GCVM_CONTEXT4_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_INTERRUPT   9  1
bits    GCVM_CONTEXT4_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_DEFAULT    10  1
bits    GCVM_CONTEXT4_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_INTERRUPT 11  1
bits    GCVM_CONTEXT4_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_DEFAULT 12  1
bits    GCVM_CONTEXT4_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_INTERRUPT   13  1
bits    GCVM_CONTEXT4_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_DEFAULT     14  1
bits    GCVM_CONTEXT4_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_INTERRUPT  15  1
bits    GCVM_CONTEXT4_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_DEFAULT    16  1
bits    GCVM_CONTEXT4_CNTL                                   READ_PROTECTION_FAULT_ENABLE_INTERRUPT   17  1
bits    GCVM_CONTEXT4_CNTL                                   READ_PROTECTION_FAULT_ENABLE_DEFAULT     18  1
bits    GCVM_CONTEXT4_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_INTERRUPT  19  1
bits    GCVM_CONTEXT4_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_DEFAULT    20  1
bits    GCVM_CONTEXT4_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_INTERRUPT 21  1
bits    GCVM_CONTEXT4_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_DEFAULT  22  1
bits    GCVM_CONTEXT5_CNTL                                   ENABLE_CONTEXT                            0  1
bits    GCVM_CONTEXT5_CNTL                                   PAGE_TABLE_DEPTH                          1  2
bits    GCVM_CONTEXT5_CNTL                                   PAGE_TABLE_BLOCK_SIZE                     3  4
bits    GCVM_CONTEXT5_CNTL                                   RETRY_PERMISSION_OR_INVALID_PAGE_FAULT    7  1
bits    GCVM_CONTEXT5_CNTL                                   RETRY_OTHER_FAULT                         8  1
bits    GCVM_CONTEXT5_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_INTERRUPT   9  1
bits    GCVM_CONTEXT5_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_DEFAULT    10  1
bits    GCVM_CONTEXT5_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_INTERRUPT 11  1
bits    GCVM_CONTEXT5_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_DEFAULT 12  1
bits    GCVM_CONTEXT5_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_INTERRUPT   13  1
bits    GCVM_CONTEXT5_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_DEFAULT     14  1
bits    GCVM_CONTEXT5_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_INTERRUPT  15  1
bits    GCVM_CONTEXT5_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_DEFAULT    16  1
bits    GCVM_CONTEXT5_CNTL                                   READ_PROTECTION_FAULT_ENABLE_INTERRUPT   17  1
bits    GCVM_CONTEXT5_CNTL                                   READ_PROTECTION_FAULT_ENABLE_DEFAULT     18  1
bits    GCVM_CONTEXT5_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_INTERRUPT  19  1
bits    GCVM_CONTEXT5_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_DEFAULT    20  1
bits    GCVM_CONTEXT5_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_INTERRUPT 21  1
bits    GCVM_CONTEXT5_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_DEFAULT  22  1
bits    GCVM_CONTEXT6_CNTL                                   ENABLE_CONTEXT                            0  1
bits    GCVM_CONTEXT6_CNTL                                   PAGE_TABLE_DEPTH                          1  2
bits    GCVM_CONTEXT6_CNTL                                   PAGE_TABLE_BLOCK_SIZE                     3  4
bits    GCVM_CONTEXT6_CNTL                                   RETRY_PERMISSION_OR_INVALID_PAGE_FAULT    7  1
bits    GCVM_CONTEXT6_CNTL                                   RETRY_OTHER_FAULT                         8  1
bits    GCVM_CONTEXT6_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_INTERRUPT   9  1
bits    GCVM_CONTEXT6_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_DEFAULT    10  1
bits    GCVM_CONTEXT6_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_INTERRUPT 11  1
bits    GCVM_CONTEXT6_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_DEFAULT 12  1
bits    GCVM_CONTEXT6_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_INTERRUPT   13  1
bits    GCVM_CONTEXT6_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_DEFAULT     14  1
bits    GCVM_CONTEXT6_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_INTERRUPT  15  1
bits    GCVM_CONTEXT6_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_DEFAULT    16  1
bits    GCVM_CONTEXT6_CNTL                                   READ_PROTECTION_FAULT_ENABLE_INTERRUPT   17  1
bits    GCVM_CONTEXT6_CNTL                                   READ_PROTECTION_FAULT_ENABLE_DEFAULT     18  1
bits    GCVM_CONTEXT6_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_INTERRUPT  19  1
bits    GCVM_CONTEXT6_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_DEFAULT    20  1
bits    GCVM_CONTEXT6_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_INTERRUPT 21  1
bits    GCVM_CONTEXT6_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_DEFAULT  22  1
bits    GCVM_CONTEXT7_CNTL                                   ENABLE_CONTEXT                            0  1
bits    GCVM_CONTEXT7_CNTL                                   PAGE_TABLE_DEPTH                          1  2
bits    GCVM_CONTEXT7_CNTL                                   PAGE_TABLE_BLOCK_SIZE                     3  4
bits    GCVM_CONTEXT7_CNTL                                   RETRY_PERMISSION_OR_INVALID_PAGE_FAULT    7  1
bits    GCVM_CONTEXT7_CNTL                                   RETRY_OTHER_FAULT                         8  1
bits    GCVM_CONTEXT7_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_INTERRUPT   9  1
bits    GCVM_CONTEXT7_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_DEFAULT    10  1
bits    GCVM_CONTEXT7_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_INTERRUPT 11  1
bits    GCVM_CONTEXT7_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_DEFAULT 12  1
bits    GCVM_CONTEXT7_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_INTERRUPT   13  1
bits    GCVM_CONTEXT7_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_DEFAULT     14  1
bits    GCVM_CONTEXT7_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_INTERRUPT  15  1
bits    GCVM_CONTEXT7_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_DEFAULT    16  1
bits    GCVM_CONTEXT7_CNTL                                   READ_PROTECTION_FAULT_ENABLE_INTERRUPT   17  1
bits    GCVM_CONTEXT7_CNTL                                   READ_PROTECTION_FAULT_ENABLE_DEFAULT     18  1
bits    GCVM_CONTEXT7_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_INTERRUPT  19  1
bits    GCVM_CONTEXT7_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_DEFAULT    20  1
bits    GCVM_CONTEXT7_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_INTERRUPT 21  1
bits    GCVM_CONTEXT7_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_DEFAULT  22  1
bits    GCVM_CONTEXT8_CNTL                                   ENABLE_CONTEXT                            0  1
bits    GCVM_CONTEXT8_CNTL                                   PAGE_TABLE_DEPTH                          1  2
bits    GCVM_CONTEXT8_CNTL                                   PAGE_TABLE_BLOCK_SIZE                     3  4
bits    GCVM_CONTEXT8_CNTL                                   RETRY_PERMISSION_OR_INVALID_PAGE_FAULT    7  1
bits    GCVM_CONTEXT8_CNTL                                   RETRY_OTHER_FAULT                         8  1
bits    GCVM_CONTEXT8_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_INTERRUPT   9  1
bits    GCVM_CONTEXT8_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_DEFAULT    10  1
bits    GCVM_CONTEXT8_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_INTERRUPT 11  1
bits    GCVM_CONTEXT8_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_DEFAULT 12  1
bits    GCVM_CONTEXT8_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_INTERRUPT   13  1
bits    GCVM_CONTEXT8_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_DEFAULT     14  1
bits    GCVM_CONTEXT8_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_INTERRUPT  15  1
bits    GCVM_CONTEXT8_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_DEFAULT    16  1
bits    GCVM_CONTEXT8_CNTL                                   READ_PROTECTION_FAULT_ENABLE_INTERRUPT   17  1
bits    GCVM_CONTEXT8_CNTL                                   READ_PROTECTION_FAULT_ENABLE_DEFAULT     18  1
bits    GCVM_CONTEXT8_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_INTERRUPT  19  1
bits    GCVM_CONTEXT8_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_DEFAULT    20  1
bits    GCVM_CONTEXT8_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_INTERRUPT 21  1
bits    GCVM_CONTEXT8_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_DEFAULT  22  1
bits    GCVM_CONTEXT9_CNTL                                   ENABLE_CONTEXT                            0  1
bits    GCVM_CONTEXT9_CNTL                                   PAGE_TABLE_DEPTH                          1  2
bits    GCVM_CONTEXT9_CNTL                                   PAGE_TABLE_BLOCK_SIZE                     3  4
bits    GCVM_CONTEXT9_CNTL                                   RETRY_PERMISSION_OR_INVALID_PAGE_FAULT    7  1
bits    GCVM_CONTEXT9_CNTL                                   RETRY_OTHER_FAULT                         8  1
bits    GCVM_CONTEXT9_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_INTERRUPT   9  1
bits    GCVM_CONTEXT9_CNTL                                   RANGE_PROTECTION_FAULT_ENABLE_DEFAULT    10  1
bits    GCVM_CONTEXT9_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_INTERRUPT 11  1
bits    GCVM_CONTEXT9_CNTL                                   DUMMY_PAGE_PROTECTION_FAULT_ENABLE_DEFAULT 12  1
bits    GCVM_CONTEXT9_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_INTERRUPT   13  1
bits    GCVM_CONTEXT9_CNTL                                   PDE0_PROTECTION_FAULT_ENABLE_DEFAULT     14  1
bits    GCVM_CONTEXT9_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_INTERRUPT  15  1
bits    GCVM_CONTEXT9_CNTL                                   VALID_PROTECTION_FAULT_ENABLE_DEFAULT    16  1
bits    GCVM_CONTEXT9_CNTL                                   READ_PROTECTION_FAULT_ENABLE_INTERRUPT   17  1
bits    GCVM_CONTEXT9_CNTL                                   READ_PROTECTION_FAULT_ENABLE_DEFAULT     18  1
bits    GCVM_CONTEXT9_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_INTERRUPT  19  1
bits    GCVM_CONTEXT9_CNTL                                   WRITE_PROTECTION_FAULT_ENABLE_DEFAULT    20  1
bits    GCVM_CONTEXT9_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_INTERRUPT 21  1
bits    GCVM_CONTEXT9_CNTL                                   EXECUTE_PROTECTION_FAULT_ENABLE_DEFAULT  22  1
bits    GCVM_CONTEXT10_CNTL                                  ENABLE_CONTEXT                            0  1
bits    GCVM_CONTEXT10_CNTL                                  PAGE_TABLE_DEPTH                          1  2
bits    GCVM_CONTEXT10_CNTL                                  PAGE_TABLE_BLOCK_SIZE                     3  4
bits    GCVM_CONTEXT10_CNTL                                  RETRY_PERMISSION_OR_INVALID_PAGE_FAULT    7  1
bits    GCVM_CONTEXT10_CNTL                                  RETRY_OTHER_FAULT                         8  1
bits    GCVM_CONTEXT10_CNTL                                  RANGE_PROTECTION_FAULT_ENABLE_INTERRUPT   9  1
bits    GCVM_CONTEXT10_CNTL                                  RANGE_PROTECTION_FAULT_ENABLE_DEFAULT    10  1
bits    GCVM_CONTEXT10_CNTL                                  DUMMY_PAGE_PROTECTION_FAULT_ENABLE_INTERRUPT 11  1
bits    GCVM_CONTEXT10_CNTL                                  DUMMY_PAGE_PROTECTION_FAULT_ENABLE_DEFAULT 12  1
bits    GCVM_CONTEXT10_CNTL                                  PDE0_PROTECTION_FAULT_ENABLE_INTERRUPT   13  1
bits    GCVM_CONTEXT10_CNTL                                  PDE0_PROTECTION_FAULT_ENABLE_DEFAULT     14  1
bits    GCVM_CONTEXT10_CNTL                                  VALID_PROTECTION_FAULT_ENABLE_INTERRUPT  15  1
bits    GCVM_CONTEXT10_CNTL                                  VALID_PROTECTION_FAULT_ENABLE_DEFAULT    16  1
bits    GCVM_CONTEXT10_CNTL                                  READ_PROTECTION_FAULT_ENABLE_INTERRUPT   17  1
bits    GCVM_CONTEXT10_CNTL                                  READ_PROTECTION_FAULT_ENABLE_DEFAULT     18  1
bits    GCVM_CONTEXT10_CNTL                                  WRITE_PROTECTION_FAULT_ENABLE_INTERRUPT  19  1
bits    GCVM_CONTEXT10_CNTL                                  WRITE_PROTECTION_FAULT_ENABLE_DEFAULT    20  1
bits    GCVM_CONTEXT10_CNTL                                  EXECUTE_PROTECTION_FAULT_ENABLE_INTERRUPT 21  1
bits    GCVM_CONTEXT10_CNTL                                  EXECUTE_PROTECTION_FAULT_ENABLE_DEFAULT  22  1
bits    GCVM_CONTEXT11_CNTL                                  ENABLE_CONTEXT                            0  1
bits    GCVM_CONTEXT11_CNTL                                  PAGE_TABLE_DEPTH                          1  2
bits    GCVM_CONTEXT11_CNTL                                  PAGE_TABLE_BLOCK_SIZE                     3  4
bits    GCVM_CONTEXT11_CNTL                                  RETRY_PERMISSION_OR_INVALID_PAGE_FAULT    7  1
bits    GCVM_CONTEXT11_CNTL                                  RETRY_OTHER_FAULT                         8  1
bits    GCVM_CONTEXT11_CNTL                                  RANGE_PROTECTION_FAULT_ENABLE_INTERRUPT   9  1
bits    GCVM_CONTEXT11_CNTL                                  RANGE_PROTECTION_FAULT_ENABLE_DEFAULT    10  1
bits    GCVM_CONTEXT11_CNTL                                  DUMMY_PAGE_PROTECTION_FAULT_ENABLE_INTERRUPT 11  1
bits    GCVM_CONTEXT11_CNTL                                  DUMMY_PAGE_PROTECTION_FAULT_ENABLE_DEFAULT 12  1
bits    GCVM_CONTEXT11_CNTL                                  PDE0_PROTECTION_FAULT_ENABLE_INTERRUPT   13  1
bits    GCVM_CONTEXT11_CNTL                                  PDE0_PROTECTION_FAULT_ENABLE_DEFAULT     14  1
bits    GCVM_CONTEXT11_CNTL                                  VALID_PROTECTION_FAULT_ENABLE_INTERRUPT  15  1
bits    GCVM_CONTEXT11_CNTL                                  VALID_PROTECTION_FAULT_ENABLE_DEFAULT    16  1
bits    GCVM_CONTEXT11_CNTL                                  READ_PROTECTION_FAULT_ENABLE_INTERRUPT   17  1
bits    GCVM_CONTEXT11_CNTL                                  READ_PROTECTION_FAULT_ENABLE_DEFAULT     18  1
bits    GCVM_CONTEXT11_CNTL                                  WRITE_PROTECTION_FAULT_ENABLE_INTERRUPT  19  1
bits    GCVM_CONTEXT11_CNTL                                  WRITE_PROTECTION_FAULT_ENABLE_DEFAULT    20  1
bits    GCVM_CONTEXT11_CNTL                                  EXECUTE_PROTECTION_FAULT_ENABLE_INTERRUPT 21  1
bits    GCVM_CONTEXT11_CNTL                                  EXECUTE_PROTECTION_FAULT_ENABLE_DEFAULT  22  1
bits    GCVM_CONTEXT12_CNTL                                  ENABLE_CONTEXT                            0  1
bits    GCVM_CONTEXT12_CNTL                                  PAGE_TABLE_DEPTH                          1  2
bits    GCVM_CONTEXT12_CNTL                                  PAGE_TABLE_BLOCK_SIZE                     3  4
bits    GCVM_CONTEXT12_CNTL                                  RETRY_PERMISSION_OR_INVALID_PAGE_FAULT    7  1
bits    GCVM_CONTEXT12_CNTL                                  RETRY_OTHER_FAULT                         8  1
bits    GCVM_CONTEXT12_CNTL                                  RANGE_PROTECTION_FAULT_ENABLE_INTERRUPT   9  1
bits    GCVM_CONTEXT12_CNTL                                  RANGE_PROTECTION_FAULT_ENABLE_DEFAULT    10  1
bits    GCVM_CONTEXT12_CNTL                                  DUMMY_PAGE_PROTECTION_FAULT_ENABLE_INTERRUPT 11  1
bits    GCVM_CONTEXT12_CNTL                                  DUMMY_PAGE_PROTECTION_FAULT_ENABLE_DEFAULT 12  1
bits    GCVM_CONTEXT12_CNTL                                  PDE0_PROTECTION_FAULT_ENABLE_INTERRUPT   13  1
bits    GCVM_CONTEXT12_CNTL                                  PDE0_PROTECTION_FAULT_ENABLE_DEFAULT     14  1
bits    GCVM_CONTEXT12_CNTL                                  VALID_PROTECTION_FAULT_ENABLE_INTERRUPT  15  1
bits    GCVM_CONTEXT12_CNTL                                  VALID_PROTECTION_FAULT_ENABLE_DEFAULT    16  1
bits    GCVM_CONTEXT12_CNTL                                  READ_PROTECTION_FAULT_ENABLE_INTERRUPT   17  1
bits    GCVM_CONTEXT12_CNTL                                  READ_PROTECTION_FAULT_ENABLE_DEFAULT     18  1
bits    GCVM_CONTEXT12_CNTL                                  WRITE_PROTECTION_FAULT_ENABLE_INTERRUPT  19  1
bits    GCVM_CONTEXT12_CNTL                                  WRITE_PROTECTION_FAULT_ENABLE_DEFAULT    20  1
bits    GCVM_CONTEXT12_CNTL                                  EXECUTE_PROTECTION_FAULT_ENABLE_INTERRUPT 21  1
bits    GCVM_CONTEXT12_CNTL                                  EXECUTE_PROTECTION_FAULT_ENABLE_DEFAULT  22  1
bits    GCVM_CONTEXT13_CNTL                                  ENABLE_CONTEXT                            0  1
bits    GCVM_CONTEXT13_CNTL                                  PAGE_TABLE_DEPTH                          1  2
bits    GCVM_CONTEXT13_CNTL                                  PAGE_TABLE_BLOCK_SIZE                     3  4
bits    GCVM_CONTEXT13_CNTL                                  RETRY_PERMISSION_OR_INVALID_PAGE_FAULT    7  1
bits    GCVM_CONTEXT13_CNTL                                  RETRY_OTHER_FAULT                         8  1
bits    GCVM_CONTEXT13_CNTL                                  RANGE_PROTECTION_FAULT_ENABLE_INTERRUPT   9  1
bits    GCVM_CONTEXT13_CNTL                                  RANGE_PROTECTION_FAULT_ENABLE_DEFAULT    10  1
bits    GCVM_CONTEXT13_CNTL                                  DUMMY_PAGE_PROTECTION_FAULT_ENABLE_INTERRUPT 11  1
bits    GCVM_CONTEXT13_CNTL                                  DUMMY_PAGE_PROTECTION_FAULT_ENABLE_DEFAULT 12  1
bits    GCVM_CONTEXT13_CNTL                                  PDE0_PROTECTION_FAULT_ENABLE_INTERRUPT   13  1
bits    GCVM_CONTEXT13_CNTL                                  PDE0_PROTECTION_FAULT_ENABLE_DEFAULT     14  1
bits    GCVM_CONTEXT13_CNTL                                  VALID_PROTECTION_FAULT_ENABLE_INTERRUPT  15  1
bits    GCVM_CONTEXT13_CNTL                                  VALID_PROTECTION_FAULT_ENABLE_DEFAULT    16  1
bits    GCVM_CONTEXT13_CNTL                                  READ_PROTECTION_FAULT_ENABLE_INTERRUPT   17  1
bits    GCVM_CONTEXT13_CNTL                                  READ_PROTECTION_FAULT_ENABLE_DEFAULT     18  1
bits    GCVM_CONTEXT13_CNTL                                  WRITE_PROTECTION_FAULT_ENABLE_INTERRUPT  19  1
bits    GCVM_CONTEXT13_CNTL                                  WRITE_PROTECTION_FAULT_ENABLE_DEFAULT    20  1
bits    GCVM_CONTEXT13_CNTL                                  EXECUTE_PROTECTION_FAULT_ENABLE_INTERRUPT 21  1
bits    GCVM_CONTEXT13_CNTL                                  EXECUTE_PROTECTION_FAULT_ENABLE_DEFAULT  22  1
bits    GCVM_CONTEXT14_CNTL                                  ENABLE_CONTEXT                            0  1
bits    GCVM_CONTEXT14_CNTL                                  PAGE_TABLE_DEPTH                          1  2
bits    GCVM_CONTEXT14_CNTL                                  PAGE_TABLE_BLOCK_SIZE                     3  4
bits    GCVM_CONTEXT14_CNTL                                  RETRY_PERMISSION_OR_INVALID_PAGE_FAULT    7  1
bits    GCVM_CONTEXT14_CNTL                                  RETRY_OTHER_FAULT                         8  1
bits    GCVM_CONTEXT14_CNTL                                  RANGE_PROTECTION_FAULT_ENABLE_INTERRUPT   9  1
bits    GCVM_CONTEXT14_CNTL                                  RANGE_PROTECTION_FAULT_ENABLE_DEFAULT    10  1
bits    GCVM_CONTEXT14_CNTL                                  DUMMY_PAGE_PROTECTION_FAULT_ENABLE_INTERRUPT 11  1
bits    GCVM_CONTEXT14_CNTL                                  DUMMY_PAGE_PROTECTION_FAULT_ENABLE_DEFAULT 12  1
bits    GCVM_CONTEXT14_CNTL                                  PDE0_PROTECTION_FAULT_ENABLE_INTERRUPT   13  1
bits    GCVM_CONTEXT14_CNTL                                  PDE0_PROTECTION_FAULT_ENABLE_DEFAULT     14  1
bits    GCVM_CONTEXT14_CNTL                                  VALID_PROTECTION_FAULT_ENABLE_INTERRUPT  15  1
bits    GCVM_CONTEXT14_CNTL                                  VALID_PROTECTION_FAULT_ENABLE_DEFAULT    16  1
bits    GCVM_CONTEXT14_CNTL                                  READ_PROTECTION_FAULT_ENABLE_INTERRUPT   17  1
bits    GCVM_CONTEXT14_CNTL                                  READ_PROTECTION_FAULT_ENABLE_DEFAULT     18  1
bits    GCVM_CONTEXT14_CNTL                                  WRITE_PROTECTION_FAULT_ENABLE_INTERRUPT  19  1
bits    GCVM_CONTEXT14_CNTL                                  WRITE_PROTECTION_FAULT_ENABLE_DEFAULT    20  1
bits    GCVM_CONTEXT14_CNTL                                  EXECUTE_PROTECTION_FAULT_ENABLE_INTERRUPT 21  1
bits    GCVM_CONTEXT14_CNTL                                  EXECUTE_PROTECTION_FAULT_ENABLE_DEFAULT  22  1
bits    GCVM_CONTEXT15_CNTL                                  ENABLE_CONTEXT                            0  1
bits    GCVM_CONTEXT15_CNTL                                  PAGE_TABLE_DEPTH                          1  2
bits    GCVM_CONTEXT15_CNTL                                  PAGE_TABLE_BLOCK_SIZE                     3  4
bits    GCVM_CONTEXT15_CNTL                                  RETRY_PERMISSION_OR_INVALID_PAGE_FAULT    7  1
bits    GCVM_CONTEXT15_CNTL                                  RETRY_OTHER_FAULT                         8  1
bits    GCVM_CONTEXT15_CNTL                                  RANGE_PROTECTION_FAULT_ENABLE_INTERRUPT   9  1
bits    GCVM_CONTEXT15_CNTL                                  RANGE_PROTECTION_FAULT_ENABLE_DEFAULT    10  1
bits    GCVM_CONTEXT15_CNTL                                  DUMMY_PAGE_PROTECTION_FAULT_ENABLE_INTERRUPT 11  1
bits    GCVM_CONTEXT15_CNTL                                  DUMMY_PAGE_PROTECTION_FAULT_ENABLE_DEFAULT 12  1
bits    GCVM_CONTEXT15_CNTL                                  PDE0_PROTECTION_FAULT_ENABLE_INTERRUPT   13  1
bits    GCVM_CONTEXT15_CNTL                                  PDE0_PROTECTION_FAULT_ENABLE_DEFAULT     14  1
bits    GCVM_CONTEXT15_CNTL                                  VALID_PROTECTION_FAULT_ENABLE_INTERRUPT  15  1
bits    GCVM_CONTEXT15_CNTL                                  VALID_PROTECTION_FAULT_ENABLE_DEFAULT    16  1
bits    GCVM_CONTEXT15_CNTL                                  READ_PROTECTION_FAULT_ENABLE_INTERRUPT   17  1
bits    GCVM_CONTEXT15_CNTL                                  READ_PROTECTION_FAULT_ENABLE_DEFAULT     18  1
bits    GCVM_CONTEXT15_CNTL                                  WRITE_PROTECTION_FAULT_ENABLE_INTERRUPT  19  1
bits    GCVM_CONTEXT15_CNTL                                  WRITE_PROTECTION_FAULT_ENABLE_DEFAULT    20  1
bits    GCVM_CONTEXT15_CNTL                                  EXECUTE_PROTECTION_FAULT_ENABLE_INTERRUPT 21  1
bits    GCVM_CONTEXT15_CNTL                                  EXECUTE_PROTECTION_FAULT_ENABLE_DEFAULT  22  1
bits    GCVM_CONTEXT0_PAGE_TABLE_BASE_ADDR_LO32              PAGE_DIRECTORY_ENTRY_LO32                 0 32
bits    GCVM_CONTEXT0_PAGE_TABLE_BASE_ADDR_HI32              PAGE_DIRECTORY_ENTRY_HI32                 0 32
bits    GCVM_CONTEXT1_PAGE_TABLE_BASE_ADDR_LO32              PAGE_DIRECTORY_ENTRY_LO32                 0 32
bits    GCVM_CONTEXT1_PAGE_TABLE_BASE_ADDR_HI32              PAGE_DIRECTORY_ENTRY_HI32                 0 32
bits    GCVM_CONTEXT2_PAGE_TABLE_BASE_ADDR_LO32              PAGE_DIRECTORY_ENTRY_LO32                 0 32
bits    GCVM_CONTEXT2_PAGE_TABLE_BASE_ADDR_HI32              PAGE_DIRECTORY_ENTRY_HI32                 0 32
bits    GCVM_CONTEXT3_PAGE_TABLE_BASE_ADDR_LO32              PAGE_DIRECTORY_ENTRY_LO32                 0 32
bits    GCVM_CONTEXT3_PAGE_TABLE_BASE_ADDR_HI32              PAGE_DIRECTORY_ENTRY_HI32                 0 32
bits    GCVM_CONTEXT4_PAGE_TABLE_BASE_ADDR_LO32              PAGE_DIRECTORY_ENTRY_LO32                 0 32
bits    GCVM_CONTEXT4_PAGE_TABLE_BASE_ADDR_HI32              PAGE_DIRECTORY_ENTRY_HI32                 0 32
bits    GCVM_CONTEXT5_PAGE_TABLE_BASE_ADDR_LO32              PAGE_DIRECTORY_ENTRY_LO32                 0 32
bits    GCVM_CONTEXT5_PAGE_TABLE_BASE_ADDR_HI32              PAGE_DIRECTORY_ENTRY_HI32                 0 32
bits    GCVM_CONTEXT6_PAGE_TABLE_BASE_ADDR_LO32              PAGE_DIRECTORY_ENTRY_LO32                 0 32
bits    GCVM_CONTEXT6_PAGE_TABLE_BASE_ADDR_HI32              PAGE_DIRECTORY_ENTRY_HI32                 0 32
bits    GCVM_CONTEXT7_PAGE_TABLE_BASE_ADDR_LO32              PAGE_DIRECTORY_ENTRY_LO32                 0 32
bits    GCVM_CONTEXT7_PAGE_TABLE_BASE_ADDR_HI32              PAGE_DIRECTORY_ENTRY_HI32                 0 32
bits    GCVM_CONTEXT8_PAGE_TABLE_BASE_ADDR_LO32              PAGE_DIRECTORY_ENTRY_LO32                 0 32
bits    GCVM_CONTEXT8_PAGE_TABLE_BASE_ADDR_HI32              PAGE_DIRECTORY_ENTRY_HI32                 0 32
bits    GCVM_CONTEXT9_PAGE_TABLE_BASE_ADDR_LO32              PAGE_DIRECTORY_ENTRY_LO32                 0 32
bits    GCVM_CONTEXT9_PAGE_TABLE_BASE_ADDR_HI32              PAGE_DIRECTORY_ENTRY_HI32                 0 32
bits    GCVM_CONTEXT10_PAGE_TABLE_BASE_ADDR_LO32             PAGE_DIRECTORY_ENTRY_LO32                 0 32
bits    GCVM_CONTEXT10_PAGE_TABLE_BASE_ADDR_HI32             PAGE_DIRECTORY_ENTRY_HI32                 0 32
bits    GCVM_CONTEXT11_PAGE_TABLE_BASE_ADDR_LO32             PAGE_DIRECTORY_ENTRY_LO32                 0 32
bits    GCVM_CONTEXT11_PAGE_TABLE_BASE_ADDR_HI32             PAGE_DIRECTORY_ENTRY_HI32                 0 32
bits    GCVM_CONTEXT12_PAGE_TABLE_BASE_ADDR_LO32             PAGE_DIRECTORY_ENTRY_LO32                 0 32
bits    GCVM_CONTEXT12_PAGE_TABLE_BASE_ADDR_HI32             PAGE_DIRECTORY_ENTRY_HI32                 0 32
bits    GCVM_CONTEXT13_PAGE_TABLE_BASE_ADDR_LO32             PAGE_DIRECTORY_ENTRY_LO32                 0 32
bits    GCVM_CONTEXT13_PAGE_TABLE_BASE_ADDR_HI32             PAGE_DIRECTORY_ENTRY_HI32                 0 32
bits    GCVM_CONTEXT14_PAGE_TABLE_BASE_ADDR_LO32             PAGE_DIRECTORY_ENTRY_LO32                 0 32
bits    GCVM_CONTEXT14_PAGE_TABLE_BASE_ADDR_HI32             PAGE_DIRECTORY_ENTRY_HI32                 0 32
bits    GCVM_CONTEXT15_PAGE_TABLE_BASE_ADDR_LO32             PAGE_DIRECTORY_ENTRY_LO32                 0 32
bits    GCVM_CONTEXT15_PAGE_TABLE_BASE_ADDR_HI32             PAGE_DIRECTORY_ENTRY_HI32                 0 32
bits    GCVM_CONTEXT0_PAGE_TABLE_START_ADDR_LO32             LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT0_PAGE_TABLE_START_ADDR_HI32             LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT1_PAGE_TABLE_START_ADDR_LO32             LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT1_PAGE_TABLE_START_ADDR_HI32             LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT2_PAGE_TABLE_START_ADDR_LO32             LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT2_PAGE_TABLE_START_ADDR_HI32             LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT3_PAGE_TABLE_START_ADDR_LO32             LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT3_PAGE_TABLE_START_ADDR_HI32             LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT4_PAGE_TABLE_START_ADDR_LO32             LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT4_PAGE_TABLE_START_ADDR_HI32             LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT5_PAGE_TABLE_START_ADDR_LO32             LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT5_PAGE_TABLE_START_ADDR_HI32             LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT6_PAGE_TABLE_START_ADDR_LO32             LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT6_PAGE_TABLE_START_ADDR_HI32             LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT7_PAGE_TABLE_START_ADDR_LO32             LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT7_PAGE_TABLE_START_ADDR_HI32             LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT8_PAGE_TABLE_START_ADDR_LO32             LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT8_PAGE_TABLE_START_ADDR_HI32             LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT9_PAGE_TABLE_START_ADDR_LO32             LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT9_PAGE_TABLE_START_ADDR_HI32             LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT10_PAGE_TABLE_START_ADDR_LO32            LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT10_PAGE_TABLE_START_ADDR_HI32            LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT11_PAGE_TABLE_START_ADDR_LO32            LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT11_PAGE_TABLE_START_ADDR_HI32            LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT12_PAGE_TABLE_START_ADDR_LO32            LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT12_PAGE_TABLE_START_ADDR_HI32            LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT13_PAGE_TABLE_START_ADDR_LO32            LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT13_PAGE_TABLE_START_ADDR_HI32            LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT14_PAGE_TABLE_START_ADDR_LO32            LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT14_PAGE_TABLE_START_ADDR_HI32            LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT15_PAGE_TABLE_START_ADDR_LO32            LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT15_PAGE_TABLE_START_ADDR_HI32            LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT0_PAGE_TABLE_END_ADDR_LO32               LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT0_PAGE_TABLE_END_ADDR_HI32               LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT1_PAGE_TABLE_END_ADDR_LO32               LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT1_PAGE_TABLE_END_ADDR_HI32               LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT2_PAGE_TABLE_END_ADDR_LO32               LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT2_PAGE_TABLE_END_ADDR_HI32               LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT3_PAGE_TABLE_END_ADDR_LO32               LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT3_PAGE_TABLE_END_ADDR_HI32               LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT4_PAGE_TABLE_END_ADDR_LO32               LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT4_PAGE_TABLE_END_ADDR_HI32               LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT5_PAGE_TABLE_END_ADDR_LO32               LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT5_PAGE_TABLE_END_ADDR_HI32               LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT6_PAGE_TABLE_END_ADDR_LO32               LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT6_PAGE_TABLE_END_ADDR_HI32               LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT7_PAGE_TABLE_END_ADDR_LO32               LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT7_PAGE_TABLE_END_ADDR_HI32               LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT8_PAGE_TABLE_END_ADDR_LO32               LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT8_PAGE_TABLE_END_ADDR_HI32               LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT9_PAGE_TABLE_END_ADDR_LO32               LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT9_PAGE_TABLE_END_ADDR_HI32               LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT10_PAGE_TABLE_END_ADDR_LO32              LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT10_PAGE_TABLE_END_ADDR_HI32              LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT11_PAGE_TABLE_END_ADDR_LO32              LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT11_PAGE_TABLE_END_ADDR_HI32              LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT12_PAGE_TABLE_END_ADDR_LO32              LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT12_PAGE_TABLE_END_ADDR_HI32              LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT13_PAGE_TABLE_END_ADDR_LO32              LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT13_PAGE_TABLE_END_ADDR_HI32              LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT14_PAGE_TABLE_END_ADDR_LO32              LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT14_PAGE_TABLE_END_ADDR_HI32              LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_CONTEXT15_PAGE_TABLE_END_ADDR_LO32              LOGICAL_PAGE_NUMBER_LO32                  0 32
bits    GCVM_CONTEXT15_PAGE_TABLE_END_ADDR_HI32              LOGICAL_PAGE_NUMBER_HI4                   0  4
bits    GCVM_INVALIDATE_ENG0_SEM                             SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG1_SEM                             SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG2_SEM                             SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG3_SEM                             SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG4_SEM                             SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG5_SEM                             SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG6_SEM                             SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG7_SEM                             SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG8_SEM                             SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG9_SEM                             SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG10_SEM                            SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG11_SEM                            SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG12_SEM                            SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG13_SEM                            SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG14_SEM                            SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG15_SEM                            SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG16_SEM                            SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG17_SEM                            SEMAPHORE                                 0  1
bits    GCVM_INVALIDATE_ENG0_REQ                             PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG0_REQ                             FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG0_REQ                             INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG0_REQ                             INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG0_REQ                             INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG0_REQ                             INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG0_REQ                             INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG0_REQ                             CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG0_REQ                             LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG0_REQ                             INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG1_REQ                             PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG1_REQ                             FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG1_REQ                             INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG1_REQ                             INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG1_REQ                             INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG1_REQ                             INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG1_REQ                             INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG1_REQ                             CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG1_REQ                             LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG1_REQ                             INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG2_REQ                             PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG2_REQ                             FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG2_REQ                             INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG2_REQ                             INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG2_REQ                             INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG2_REQ                             INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG2_REQ                             INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG2_REQ                             CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG2_REQ                             LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG2_REQ                             INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG3_REQ                             PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG3_REQ                             FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG3_REQ                             INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG3_REQ                             INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG3_REQ                             INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG3_REQ                             INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG3_REQ                             INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG3_REQ                             CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG3_REQ                             LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG3_REQ                             INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG4_REQ                             PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG4_REQ                             FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG4_REQ                             INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG4_REQ                             INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG4_REQ                             INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG4_REQ                             INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG4_REQ                             INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG4_REQ                             CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG4_REQ                             LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG4_REQ                             INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG5_REQ                             PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG5_REQ                             FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG5_REQ                             INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG5_REQ                             INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG5_REQ                             INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG5_REQ                             INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG5_REQ                             INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG5_REQ                             CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG5_REQ                             LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG5_REQ                             INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG6_REQ                             PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG6_REQ                             FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG6_REQ                             INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG6_REQ                             INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG6_REQ                             INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG6_REQ                             INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG6_REQ                             INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG6_REQ                             CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG6_REQ                             LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG6_REQ                             INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG7_REQ                             PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG7_REQ                             FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG7_REQ                             INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG7_REQ                             INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG7_REQ                             INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG7_REQ                             INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG7_REQ                             INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG7_REQ                             CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG7_REQ                             LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG7_REQ                             INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG8_REQ                             PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG8_REQ                             FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG8_REQ                             INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG8_REQ                             INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG8_REQ                             INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG8_REQ                             INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG8_REQ                             INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG8_REQ                             CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG8_REQ                             LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG8_REQ                             INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG9_REQ                             PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG9_REQ                             FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG9_REQ                             INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG9_REQ                             INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG9_REQ                             INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG9_REQ                             INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG9_REQ                             INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG9_REQ                             CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG9_REQ                             LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG9_REQ                             INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG10_REQ                            PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG10_REQ                            FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG10_REQ                            INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG10_REQ                            INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG10_REQ                            INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG10_REQ                            INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG10_REQ                            INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG10_REQ                            CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG10_REQ                            LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG10_REQ                            INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG11_REQ                            PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG11_REQ                            FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG11_REQ                            INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG11_REQ                            INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG11_REQ                            INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG11_REQ                            INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG11_REQ                            INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG11_REQ                            CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG11_REQ                            LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG11_REQ                            INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG12_REQ                            PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG12_REQ                            FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG12_REQ                            INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG12_REQ                            INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG12_REQ                            INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG12_REQ                            INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG12_REQ                            INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG12_REQ                            CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG12_REQ                            LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG12_REQ                            INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG13_REQ                            PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG13_REQ                            FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG13_REQ                            INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG13_REQ                            INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG13_REQ                            INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG13_REQ                            INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG13_REQ                            INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG13_REQ                            CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG13_REQ                            LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG13_REQ                            INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG14_REQ                            PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG14_REQ                            FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG14_REQ                            INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG14_REQ                            INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG14_REQ                            INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG14_REQ                            INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG14_REQ                            INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG14_REQ                            CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG14_REQ                            LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG14_REQ                            INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG15_REQ                            PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG15_REQ                            FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG15_REQ                            INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG15_REQ                            INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG15_REQ                            INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG15_REQ                            INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG15_REQ                            INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG15_REQ                            CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG15_REQ                            LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG15_REQ                            INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG16_REQ                            PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG16_REQ                            FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG16_REQ                            INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG16_REQ                            INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG16_REQ                            INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG16_REQ                            INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG16_REQ                            INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG16_REQ                            CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG16_REQ                            LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG16_REQ                            INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG17_REQ                            PER_VMID_INVALIDATE_REQ                   0 16
bits    GCVM_INVALIDATE_ENG17_REQ                            FLUSH_TYPE                               16  3
bits    GCVM_INVALIDATE_ENG17_REQ                            INVALIDATE_L2_PTES                       19  1
bits    GCVM_INVALIDATE_ENG17_REQ                            INVALIDATE_L2_PDE0                       20  1
bits    GCVM_INVALIDATE_ENG17_REQ                            INVALIDATE_L2_PDE1                       21  1
bits    GCVM_INVALIDATE_ENG17_REQ                            INVALIDATE_L2_PDE2                       22  1
bits    GCVM_INVALIDATE_ENG17_REQ                            INVALIDATE_L1_PTES                       23  1
bits    GCVM_INVALIDATE_ENG17_REQ                            CLEAR_PROTECTION_FAULT_STATUS_ADDR       24  1
bits    GCVM_INVALIDATE_ENG17_REQ                            LOG_REQUEST                              25  1
bits    GCVM_INVALIDATE_ENG17_REQ                            INVALIDATE_4K_PAGES_ONLY                 26  1
bits    GCVM_INVALIDATE_ENG0_ACK                             PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG0_ACK                             SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG1_ACK                             PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG1_ACK                             SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG2_ACK                             PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG2_ACK                             SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG3_ACK                             PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG3_ACK                             SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG4_ACK                             PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG4_ACK                             SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG5_ACK                             PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG5_ACK                             SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG6_ACK                             PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG6_ACK                             SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG7_ACK                             PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG7_ACK                             SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG8_ACK                             PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG8_ACK                             SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG9_ACK                             PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG9_ACK                             SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG10_ACK                            PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG10_ACK                            SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG11_ACK                            PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG11_ACK                            SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG12_ACK                            PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG12_ACK                            SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG13_ACK                            PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG13_ACK                            SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG14_ACK                            PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG14_ACK                            SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG15_ACK                            PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG15_ACK                            SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG16_ACK                            PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG16_ACK                            SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG17_ACK                            PER_VMID_INVALIDATE_ACK                   0 16
bits    GCVM_INVALIDATE_ENG17_ACK                            SEMAPHORE                                16  1
bits    GCVM_INVALIDATE_ENG0_ADDR_RANGE_LO32                 S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG0_ADDR_RANGE_LO32                 LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG0_ADDR_RANGE_HI32                 LOGI_PAGE_ADDR_RANGE_HI5                  0  5
bits    GCVM_INVALIDATE_ENG1_ADDR_RANGE_LO32                 S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG1_ADDR_RANGE_LO32                 LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG1_ADDR_RANGE_HI32                 LOGI_PAGE_ADDR_RANGE_HI5                  0  5
bits    GCVM_INVALIDATE_ENG2_ADDR_RANGE_LO32                 S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG2_ADDR_RANGE_LO32                 LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG2_ADDR_RANGE_HI32                 LOGI_PAGE_ADDR_RANGE_HI5                  0  5
bits    GCVM_INVALIDATE_ENG3_ADDR_RANGE_LO32                 S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG3_ADDR_RANGE_LO32                 LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG3_ADDR_RANGE_HI32                 LOGI_PAGE_ADDR_RANGE_HI5                  0  5
bits    GCVM_INVALIDATE_ENG4_ADDR_RANGE_LO32                 S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG4_ADDR_RANGE_LO32                 LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG4_ADDR_RANGE_HI32                 LOGI_PAGE_ADDR_RANGE_HI5                  0  5
bits    GCVM_INVALIDATE_ENG5_ADDR_RANGE_LO32                 S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG5_ADDR_RANGE_LO32                 LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG5_ADDR_RANGE_HI32                 LOGI_PAGE_ADDR_RANGE_HI5                  0  5
bits    GCVM_INVALIDATE_ENG6_ADDR_RANGE_LO32                 S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG6_ADDR_RANGE_LO32                 LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG6_ADDR_RANGE_HI32                 LOGI_PAGE_ADDR_RANGE_HI5                  0  5
bits    GCVM_INVALIDATE_ENG7_ADDR_RANGE_LO32                 S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG7_ADDR_RANGE_LO32                 LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG7_ADDR_RANGE_HI32                 LOGI_PAGE_ADDR_RANGE_HI5                  0  5
bits    GCVM_INVALIDATE_ENG8_ADDR_RANGE_LO32                 S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG8_ADDR_RANGE_LO32                 LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG8_ADDR_RANGE_HI32                 LOGI_PAGE_ADDR_RANGE_HI5                  0  5
bits    GCVM_INVALIDATE_ENG9_ADDR_RANGE_LO32                 S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG9_ADDR_RANGE_LO32                 LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG9_ADDR_RANGE_HI32                 LOGI_PAGE_ADDR_RANGE_HI5                  0  5
bits    GCVM_INVALIDATE_ENG10_ADDR_RANGE_LO32                S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG10_ADDR_RANGE_LO32                LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG10_ADDR_RANGE_HI32                LOGI_PAGE_ADDR_RANGE_HI5                  0  5
bits    GCVM_INVALIDATE_ENG11_ADDR_RANGE_LO32                S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG11_ADDR_RANGE_LO32                LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG11_ADDR_RANGE_HI32                LOGI_PAGE_ADDR_RANGE_HI5                  0  5
bits    GCVM_INVALIDATE_ENG12_ADDR_RANGE_LO32                S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG12_ADDR_RANGE_LO32                LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG12_ADDR_RANGE_HI32                LOGI_PAGE_ADDR_RANGE_HI5                  0  5
bits    GCVM_INVALIDATE_ENG13_ADDR_RANGE_LO32                S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG13_ADDR_RANGE_LO32                LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG13_ADDR_RANGE_HI32                LOGI_PAGE_ADDR_RANGE_HI5                  0  5
bits    GCVM_INVALIDATE_ENG14_ADDR_RANGE_LO32                S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG14_ADDR_RANGE_LO32                LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG14_ADDR_RANGE_HI32                LOGI_PAGE_ADDR_RANGE_HI5                  0  5
bits    GCVM_INVALIDATE_ENG15_ADDR_RANGE_LO32                S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG15_ADDR_RANGE_LO32                LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG15_ADDR_RANGE_HI32                LOGI_PAGE_ADDR_RANGE_HI5                  0  5
bits    GCVM_INVALIDATE_ENG16_ADDR_RANGE_LO32                S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG16_ADDR_RANGE_LO32                LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG16_ADDR_RANGE_HI32                LOGI_PAGE_ADDR_RANGE_HI5                  0  5
bits    GCVM_INVALIDATE_ENG17_ADDR_RANGE_LO32                S_BIT                                     0  1
bits    GCVM_INVALIDATE_ENG17_ADDR_RANGE_LO32                LOGI_PAGE_ADDR_RANGE_LO31                 1 31
bits    GCVM_INVALIDATE_ENG17_ADDR_RANGE_HI32                LOGI_PAGE_ADDR_RANGE_HI5                  0  5
