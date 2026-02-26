# Generated from a tt-llk checkout by gen/mkttx.py. Do not edit.
# Tensix instruction word, Blackhole: opcode in the top byte, operands below it.

isa     ttx
arch    blackhole
width   32
source  tt-llk@36b092e8e195f706a081e1be92e2fd75e98e50b4

field   op      31:24

insn MOP            op=0x01
  field mop_type                 23:23
  field loop_count               22:16
  field zmask_lo16_or_loop_count 15:0

insn NOP            op=0x02

insn MOP_CFG        op=0x03
  field zmask_hi16               23:0

insn REPLAY         op=0x04
  field start_idx                23:14
  field len                      13:4
  field execute_while_loading    3:1
  field load_mode                0:0

insn RESOURCEDECL   op=0x05 only
  field linger_time              23:13
  field resources                12:4
  field op_class                 3:0

insn MOVD2A         op=0x08
  field dest_32b_lo              23:23
  field src                      22:17
  field addr_mode                16:14
  field instr_mod                13:12
  field dst                      11:0

insn MOVDBGA2D      op=0x09
  field dest_32b_lo              23:23
  field src                      22:17
  field addr_mode                16:14
  field instr_mod                13:12
  field dst                      11:0

insn MOVD2B         op=0x0A
  field dest_32b_lo              23:23
  field src                      22:17
  field addr_mode                16:14
  field instr_mod                13:12
  field dst                      11:0

insn MOVB2A         op=0x0B
  field srca                     23:17
  field addr_mode                16:14
  field instr_mod                13:12
  field srcb                     11:0

insn MOVDBGB2D      op=0x0C only
  field dest_32b_lo              23:23
  field src                      22:17
  field addr_mode                16:14
  field movb2d_instr_mod         13:11
  field dst                      10:0

insn ZEROACC        op=0x10
  field clear_mode               23:19
  field use_32_bit_mode          18:18
  field clear_zero_flags         17:17
  field addr_mode                16:14
  field where                    13:0

insn ZEROSRC        op=0x11
  field zero_val                 23:4
  field write_mode               3:3
  field bank_mask                2:2
  field src_mask                 1:0

insn MOVA2D         op=0x12
  field dest_32b_lo              23:23
  field src                      22:17
  field addr_mode                16:14
  field instr_mod                13:12
  field dst                      11:0

insn MOVB2D         op=0x13
  field dest_32b_lo              23:23
  field src                      22:17
  field addr_mode                16:14
  field movb2d_instr_mod         13:11
  field dst                      10:0

insn TRNSPSRCA      op=0x14

insn RAREB          op=0x15

insn TRNSPSRCB      op=0x16

insn SHIFTXA        op=0x17
  field log2_amount2             23:2
  field shift_mode               1:0

insn SHIFTXB        op=0x18
  field addr_mode                23:14
  field rot_shift                13:10
  field shift_row                9:0

insn SETASHRMH0     op=0x1A
  field reg_mask                 23:1
  field halo_mask                0:0

insn SETASHRMH1     op=0x1B
  field reg_mask                 23:1
  field halo_mask                0:0

insn SETASHRMV      op=0x1C
  field reg_mask2                23:0

insn SETPKEDGOF     op=0x1D
  field y_end                    23:12
  field y_start                  11:8
  field x_end                    7:4
  field x_start                  3:0

insn SETASHRMH      op=0x1E
  field reg_mask                 23:1
  field halo_mask                0:0

insn CLREXPHIST     op=0x21

insn CONV3S1        op=0x22
  field clear_dvalid             23:22
  field rotate_weights           21:17
  field addr_mode                16:14
  field dst                      13:0

insn CONV3S2        op=0x23
  field clear_dvalid             23:22
  field rotate_weights           21:17
  field addr_mode                16:14
  field dst                      13:0

insn MPOOL3S1       op=0x24
  field clear_dvalid             23:22
  field pool_addr_mode           21:15
  field index_en                 14:14
  field dst                      13:0

insn APOOL3S1       op=0x25
  field clear_dvalid             23:22
  field pool_addr_mode           21:15
  field index_en                 14:14
  field dst                      13:0

insn MVMUL          op=0x26
  field clear_dvalid             23:22
  field instr_mod19              21:19
  field addr_mode                18:14
  field dst                      13:0

insn ELWMUL         op=0x27
  field clear_dvalid             23:22
  field dest_accum_en            21:21
  field instr_mod19              20:19
  field addr_mode                18:14
  field dst                      13:0

insn ELWADD         op=0x28
  field clear_dvalid             23:22
  field dest_accum_en            21:21
  field instr_mod19              20:19
  field addr_mode                18:14
  field dst                      13:0

insn DOTPV          op=0x29
  field clear_dvalid             23:22
  field dest_accum_en            21:21
  field instr_mod19              20:19
  field addr_mode                18:14
  field dst                      13:0

insn ELWSUB         op=0x30
  field clear_dvalid             23:22
  field dest_accum_en            21:21
  field instr_mod19              20:19
  field addr_mode                18:14
  field dst                      13:0

insn MPOOL3S2       op=0x31
  field clear_dvalid             23:22
  field pool_addr_mode           21:15
  field index_en                 14:14
  field dst                      13:0

insn APOOL3S2       op=0x32
  field clear_dvalid             23:22
  field pool_addr_mode           21:15
  field index_en                 14:14
  field dst                      13:0

insn GMPOOL         op=0x33
  field clear_dvalid             23:22
  field instr_mod19              21:19
  field pool_addr_mode           18:15
  field max_pool_index_en        14:14
  field dst                      13:0

insn GAPOOL         op=0x34
  field clear_dvalid             23:22
  field instr_mod19              21:19
  field pool_addr_mode           18:15
  field max_pool_index_en        14:14
  field dst                      13:0

insn GATESRCRST     op=0x35
  field reset_srcb_gate_control  23:1
  field reset_srca_gate_control  0:0

insn CLEARDVALID    op=0x36
  field cleardvalid              23:22
  field reset                    21:0

insn SETRWC         op=0x37
  field clear_ab_vld             23:22
  field rwc_cr                   21:18
  field rwc_d                    17:14
  field rwc_b                    13:10
  field rwc_a                    9:6
  field BitMask                  5:0

insn INCRWC         op=0x38
  field rwc_cr                   23:18
  field rwc_d                    17:14
  field rwc_b                    13:10
  field rwc_a                    9:6

insn SETIBRWC       op=0x39
  field rwc_cr                   23:18
  field rwc_bias                 17:6
  field set_inc_ctrl             5:0

insn MFCONV3S1      op=0x3A
  field clear_dvalid             23:22
  field rotate_weights           21:17
  field addr_mode                16:14
  field dst                      13:0

insn XMOV           op=0x40
  field Mov_block_selection      23:23
  field Last                     22:0

insn PACR           op=0x41
  field CfgContext               23:21
  field RowPadZero               20:18
  field DstAccessMode            17:17
  field AddrMode                 16:15
  field AddrCntContext           14:13
  field ZeroWrite                12:12
  field ReadIntfSel              11:8
  field OvrdThreadId             7:7
  field Concat                   6:4
  field CtxtCtrl                 3:2
  field Flush                    1:1
  field Last                     0:0

insn UNPACR         op=0x42
  field Unpack_block_selection   23:23
  field AddrMode                 22:15
  field CfgContextCntInc         14:13
  field CfgContextId             12:10
  field AddrCntContextId         9:8
  field OvrdThreadId             7:7
  field SetDatValid              6:6
  field srcb_bcast               5:5
  field ZeroWrite2               4:4
  field AutoIncContextID         3:3
  field RowSearch                2:2
  field SearchCacheFlush         1:1
  field Last                     0:0

insn UNPACR_NOP     op=0x43
  field Unpacker_Select          23:23
  field Stream_Id                22:16
  field Msg_Clr_Cnt              15:12
  field Set_Dvalid               11:8
  field Clr_to1_fmt_Ctrl         7:6
  field Stall_Clr_Cntrl          5:5
  field Bank_Clr_Ctrl            4:4
  field Src_ClrVal_Ctrl          3:2
  field Unpack_Pop               1:0

insn RSTDMA         op=0x44

insn SETDMAREG      op=0x45
  field Payload_SigSelSize       23:22
  field Payload_SigSel           21:8
  field SetSignalsMode           7:7
  field RegIndex16b              6:0

insn FLUSHDMA       op=0x46
  field FlushSpec                23:0

insn REG2FLOP       op=0x48
  field SizeSel                  23:22
  field TargetSel                21:20
  field ByteOffset               19:18
  field ContextId_2              17:16
  field FlopIndex                15:6
  field RegIndex                 5:0

insn LOADIND        op=0x49
  field SizeSel                  23:22
  field OffsetIndex              21:14
  field AutoIncSpec              13:12
  field DataRegIndex             11:6
  field AddrRegIndex             5:0

insn PACR_SETREG    op=0x4A
  field Push                     23:23
  field ModeSel                  22:22
  field Unused                   21:12
  field DisableStall             11:10
  field AddrSel                  9:8
  field StreamId                 7:2
  field Flush                    1:1
  field Last                     0:0

insn TBUFCMD        op=0x4B

insn SETADC         op=0x50
  field CntSetMask               23:21
  field ChannelIndex             20:20
  field DimensionIndex           19:18
  field Value                    17:0

insn SETADCXY       op=0x51
  field CntSetMask               23:21
  field Ch1_Y                    20:15
  field Ch1_X                    14:12
  field Ch0_Y                    11:9
  field Ch0_X                    8:6
  field BitMask                  5:0

insn INCADCXY       op=0x52
  field CntSetMask               23:21
  field Ch1_Y                    20:15
  field Ch1_X                    14:12
  field Ch0_Y                    11:9
  field Ch0_X                    8:6

insn ADDRCRXY       op=0x53
  field CntSetMask               23:21
  field Ch1_Y                    20:15
  field Ch1_X                    14:12
  field Ch0_Y                    11:9
  field Ch0_X                    8:6
  field BitMask                  5:0

insn SETADCZW       op=0x54
  field CntSetMask               23:21
  field Ch1_W                    20:15
  field Ch1_Z                    14:12
  field Ch0_W                    11:9
  field Ch0_Z                    8:6
  field BitMask                  5:0

insn INCADCZW       op=0x55
  field CntSetMask               23:21
  field Ch1_Y                    20:15
  field Ch1_X                    14:12
  field Ch0_Y                    11:9
  field Ch0_X                    8:6

insn ADDRCRZW       op=0x56
  field CntSetMask               23:21
  field Ch1_Y                    20:15
  field Ch1_X                    14:12
  field Ch0_Y                    11:9
  field Ch0_X                    8:6
  field BitMask                  5:0

insn SETDVALID      op=0x57
  field setvalid                 23:0

insn ADDDMAREG      op=0x58
  field OpBisConst               23:23
  field ResultRegIndex           22:12
  field OpBRegIndex              11:6
  field OpARegIndex              5:0

insn SUBDMAREG      op=0x59
  field OpBisConst               23:23
  field ResultRegIndex           22:12
  field OpBRegIndex              11:6
  field OpARegIndex              5:0

insn MULDMAREG      op=0x5A
  field OpBisConst               23:23
  field ResultRegIndex           22:12
  field OpBRegIndex              11:6
  field OpARegIndex              5:0

insn BITWOPDMAREG   op=0x5B
  field OpBisConst               23:23
  field OpSel                    22:18
  field ResultRegIndex           17:12
  field OpBRegIndex              11:6
  field OpARegIndex              5:0

insn SHIFTDMAREG    op=0x5C
  field OpBisConst               23:23
  field OpSel                    22:18
  field ResultRegIndex           17:12
  field OpBRegIndex              11:6
  field OpARegIndex              5:0

insn CMPDMAREG      op=0x5D
  field OpBisConst               23:23
  field OpSel                    22:18
  field ResultRegIndex           17:12
  field OpBRegIndex              11:6
  field OpARegIndex              5:0

insn SETADCXX       op=0x5E
  field CntSetMask               23:21
  field x_end2                   20:10
  field x_start                  9:0

insn DMANOP         op=0x60

insn ATINCGET       op=0x61
  field MemHierSel               23:23
  field WrapVal                  22:14
  field Sel32b                   13:12
  field DataRegIndex             11:6
  field AddrRegIndex             5:0

insn ATINCGETPTR    op=0x62
  field MemHierSel               23:23
  field NoIncr                   22:22
  field IncrVal                  21:18
  field WrapVal                  17:14
  field Sel32b                   13:12
  field DataRegIndex             11:6
  field AddrRegIndex             5:0

insn ATSWAP         op=0x63
  field MemHierSel               23:23
  field SwapMask                 22:14
  field DataRegIndex             13:6
  field AddrRegIndex             5:0

insn ATCAS          op=0x64
  field MemHierSel               23:23
  field SwapVal                  22:18
  field CmpVal                   17:14
  field Sel32b                   13:12
  field DataRegIndex             11:6
  field AddrRegIndex             5:0

insn STOREIND       op=0x66
  field MemHierSel               23:23
  field SizeSel                  22:22
  field RegSizeSel               21:21
  field OffsetIndex              20:14
  field AutoIncSpec              13:12
  field DataRegIndex             11:6
  field AddrRegIndex             5:0

insn STOREREG       op=0x67
  field TdmaDataRegIndex         23:18
  field RegAddr                  17:0

insn LOADREG        op=0x68
  field TdmaDataRegIndex         23:18
  field RegAddr                  17:0

insn SFPLOAD        op=0x70
  field lreg_ind                 23:20
  field instr_mod0               19:16
  field sfpu_addr_mode           15:13
  field dest_reg_addr            12:0

insn SFPLOADI       op=0x71
  field lreg_ind                 23:20
  field instr_mod0               19:16
  field imm16                    15:0

insn SFPSTORE       op=0x72
  field lreg_ind                 23:20
  field instr_mod0               19:16
  field sfpu_addr_mode           15:13
  field dest_reg_addr            12:0

insn SFPLUT         op=0x73
  field lreg_ind                 23:20
  field instr_mod0               19:16
  field dest_reg_addr            15:0

insn SFPMULI        op=0x74
  field imm16_math               23:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPADDI        op=0x75
  field imm16_math               23:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPDIVP2       op=0x76
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPEXEXP       op=0x77
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPEXMAN       op=0x78
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPIADD        op=0x79
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPSHFT        op=0x7A
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPSETCC       op=0x7B
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPMOV         op=0x7C
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPABS         op=0x7D
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPAND         op=0x7E
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPOR          op=0x7F
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPNOT         op=0x80
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPLZ          op=0x81
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPSETEXP      op=0x82
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPSETMAN      op=0x83
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPMAD         op=0x84
  field lreg_src_a               23:16
  field lreg_src_b               15:12
  field lreg_src_c               11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPADD         op=0x85
  field lreg_src_a               23:16
  field lreg_src_b               15:12
  field lreg_src_c               11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPMUL         op=0x86
  field lreg_src_a               23:16
  field lreg_src_b               15:12
  field lreg_src_c               11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPPUSHC       op=0x87
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPPOPC        op=0x88
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPSETSGN      op=0x89
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPENCC        op=0x8A
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPCOMPC       op=0x8B
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPTRANSP      op=0x8C
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPXOR         op=0x8D
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFP_STOCH_RND  op=0x8E
  field rnd_mode                 23:21
  field imm8_math                20:16
  field lreg_src_b               15:12
  field lreg_src_c               11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPNOP         op=0x8F

insn SFPCAST        op=0x90
  field lreg_src_c               23:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPCONFIG      op=0x91
  field imm16_math               23:8
  field config_dest              7:4
  field instr_mod1               3:0

insn SFPSWAP        op=0x92
  field imm12_math               23:12
  field lreg_src_c               11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPLOADMACRO   op=0x93
  field lreg_ind                 23:20
  field instr_mod0               19:16
  field sfpu_addr_mode           15:13
  field dest_reg_addr            12:0

insn SFPSHFT2       op=0x94
  field imm12_math               23:12
  field lreg_src_c               11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPLUTFP32     op=0x95
  field lreg_dest                23:4
  field instr_mod1               3:0

insn SFPLE          op=0x96 only
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPGT          op=0x97 only
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPMUL24       op=0x98 only
  field lreg_src_a               23:16
  field lreg_src_b               15:12
  field lreg_src_c               11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn SFPARECIP      op=0x99 only
  field imm12_math               23:12
  field lreg_c                   11:8
  field lreg_dest                7:4
  field instr_mod1               3:0

insn ATGETM         op=0xA0
  field mutex_index              23:0

insn ATRELM         op=0xA1
  field mutex_index              23:0

insn STALLWAIT      op=0xA2
  field stall_res                23:15
  field wait_res                 14:0

insn SEMINIT        op=0xA3
  field max_value                23:20
  field init_value               19:16
  field sem_sel                  15:2

insn SEMPOST        op=0xA4
  field sem_sel                  23:2

insn SEMGET         op=0xA5
  field sem_sel                  23:2

insn SEMWAIT        op=0xA6
  field stall_res                23:15
  field sem_sel                  14:2
  field wait_sem_cond            1:0

insn STREAMWAIT     op=0xA7 only
  field stall_res                23:15
  field target_value             14:4
  field target_sel               3:3
  field wait_stream_sel          2:0

insn WRCFG          op=0xB0
  field GprAddress               23:16
  field wr128b                   15:15
  field CfgReg                   14:0

insn RDCFG          op=0xB1
  field GprAddress               23:16
  field CfgReg                   15:0

insn SETC16         op=0xB2
  field setc16_reg               23:16
  field setc16_value             15:0

insn RMWCIB0        op=0xB3
  field Mask                     23:16
  field Data                     15:8
  field CfgRegAddr               7:0

insn RMWCIB1        op=0xB4
  field Mask                     23:16
  field Data                     15:8
  field CfgRegAddr               7:0

insn RMWCIB2        op=0xB5
  field Mask                     23:16
  field Data                     15:8
  field CfgRegAddr               7:0

insn RMWCIB3        op=0xB6
  field Mask                     23:16
  field Data                     15:8
  field CfgRegAddr               7:0

insn STREAMWRCFG    op=0xB7 only
  field stream_id_sel            23:21
  field StreamRegAddr            20:11
  field CfgReg                   10:0

insn CFGSHIFTMASK   op=0xB8 only
  field disable_mask_on_old_val  23:23
  field operation                22:20
  field mask_width               19:15
  field right_cshift_amt         14:10
  field scratch_sel              9:8
  field CfgReg                   7:0
