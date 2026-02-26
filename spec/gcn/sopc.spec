# Generated from llvm-mc by gen/mkspec.py. Do not edit.
# AMDGCN SOPC: scalar compare, result to SCC.

isa     gcn
format  sopc
width   32
match   31:23 = 0b101111110
source  llvm-mc

field   op      22:16
field   ssrc1   15:8
field   ssrc0   7:0

insn s_cmp_eq_i32           op=0x00  in gfx900..
insn s_cmp_lg_i32           op=0x01  in gfx900..
insn s_cmp_gt_i32           op=0x02  in gfx900..
insn s_cmp_ge_i32           op=0x03  in gfx900..
insn s_cmp_lt_i32           op=0x04  in gfx900..
insn s_cmp_le_i32           op=0x05  in gfx900..
insn s_cmp_eq_u32           op=0x06  in gfx900..
insn s_cmp_lg_u32           op=0x07  in gfx900..
insn s_cmp_gt_u32           op=0x08  in gfx900..
insn s_cmp_ge_u32           op=0x09  in gfx900..
insn s_cmp_lt_u32           op=0x0A  in gfx900..
insn s_cmp_le_u32           op=0x0B  in gfx900..
insn s_bitcmp0_b32          op=0x0C  in gfx900..
insn s_bitcmp1_b32          op=0x0D  in gfx900..
insn s_bitcmp0_b64          op=0x0E  in gfx900..
insn s_bitcmp1_b64          op=0x0F  in gfx900..
insn s_setvskip             op=0x10  in gfx900..gfx942
insn s_set_gpr_idx_on       op=0x11  in gfx900..gfx942
insn s_cmp_eq_u64           op=0x12  in gfx900..gfx1030
insn s_cmp_lg_u64           op=0x13  in gfx900..gfx1030

insn s_cmp_eq_u64           op=0x10  in gfx1100..
insn s_cmp_lg_u64           op=0x11  in gfx1100..

insn s_cmp_lt_f32           op=0x41  in gfx1150..
insn s_cmp_eq_f32           op=0x42  in gfx1150..
insn s_cmp_le_f32           op=0x43  in gfx1150..
insn s_cmp_gt_f32           op=0x44  in gfx1150..
insn s_cmp_lg_f32           op=0x45  in gfx1150..
insn s_cmp_ge_f32           op=0x46  in gfx1150..
insn s_cmp_o_f32            op=0x47  in gfx1150..
insn s_cmp_u_f32            op=0x48  in gfx1150..
insn s_cmp_nge_f32          op=0x49  in gfx1150..
insn s_cmp_nlg_f32          op=0x4A  in gfx1150..
insn s_cmp_ngt_f32          op=0x4B  in gfx1150..
insn s_cmp_nle_f32          op=0x4C  in gfx1150..
insn s_cmp_neq_f32          op=0x4D  in gfx1150..
insn s_cmp_nlt_f32          op=0x4E  in gfx1150..
insn s_cmp_lt_f16           op=0x51  in gfx1150..
insn s_cmp_eq_f16           op=0x52  in gfx1150..
insn s_cmp_le_f16           op=0x53  in gfx1150..
insn s_cmp_gt_f16           op=0x54  in gfx1150..
insn s_cmp_lg_f16           op=0x55  in gfx1150..
insn s_cmp_ge_f16           op=0x56  in gfx1150..
insn s_cmp_o_f16            op=0x57  in gfx1150..
insn s_cmp_u_f16            op=0x58  in gfx1150..
insn s_cmp_nge_f16          op=0x59  in gfx1150..
insn s_cmp_nlg_f16          op=0x5A  in gfx1150..
insn s_cmp_ngt_f16          op=0x5B  in gfx1150..
insn s_cmp_nle_f16          op=0x5C  in gfx1150..
insn s_cmp_neq_f16          op=0x5D  in gfx1150..
insn s_cmp_nlt_f16          op=0x5E  in gfx1150..
