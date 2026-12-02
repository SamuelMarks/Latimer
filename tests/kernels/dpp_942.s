// Every DPP16 control gfx9 has, and SDWA on both sides of the register.
//
// One wave of sixty-four reads in[lane] and writes sixteen answers per
// lane, out[k * 64 + lane] for k from 0 to 15, each one a different
// control code applied to the same value. Slot 13 is the bound control
// off case, so v3 is preset and the lanes with no source keep it. Slots
// 14 and 15 are SDWA, the first reading a byte and a word and writing a
// whole register, the second writing the high word and preserving the
// low one.
//
// The wait states between a VALU write and a DPP read of it are not here
// because nothing assembles this for a card.

.amdgcn_target "amdgcn-amd-amdhsa--gfx942"
.text
.globl dpp_mix
.p2align 8
.type dpp_mix,@function
dpp_mix:
	s_load_dwordx2 s[4:5], s[0:1], 0x0
	s_load_dwordx2 s[6:7], s[0:1], 0x8
	v_lshlrev_b32 v1, 2, v0
	s_waitcnt lgkmcnt(0)
	global_load_dword v2, v1, s[6:7]
	s_waitcnt vmcnt(0)

	v_mov_b32_dpp v3, v2 quad_perm:[3,2,1,0] row_mask:0xf bank_mask:0xf bound_ctrl:1
	global_store_dword v1, v3, s[4:5]
	v_mov_b32_dpp v3, v2 quad_perm:[2,2,0,1] row_mask:0xf bank_mask:0xf bound_ctrl:1
	global_store_dword v1, v3, s[4:5] offset:256
	v_mov_b32_dpp v3, v2 row_shl:4 row_mask:0xf bank_mask:0xf bound_ctrl:1
	global_store_dword v1, v3, s[4:5] offset:512
	v_mov_b32_dpp v3, v2 row_shr:1 row_mask:0xf bank_mask:0xf bound_ctrl:1
	global_store_dword v1, v3, s[4:5] offset:768
	v_mov_b32_dpp v3, v2 row_ror:3 row_mask:0xf bank_mask:0xf bound_ctrl:1
	global_store_dword v1, v3, s[4:5] offset:1024
	v_mov_b32_dpp v3, v2 row_mirror row_mask:0xf bank_mask:0xf bound_ctrl:1
	global_store_dword v1, v3, s[4:5] offset:1280
	v_mov_b32_dpp v3, v2 row_half_mirror row_mask:0xf bank_mask:0xf bound_ctrl:1
	global_store_dword v1, v3, s[4:5] offset:1536
	v_mov_b32_dpp v3, v2 row_bcast:15 row_mask:0xf bank_mask:0xf bound_ctrl:1
	global_store_dword v1, v3, s[4:5] offset:1792
	v_mov_b32_dpp v3, v2 row_bcast:31 row_mask:0xf bank_mask:0xf bound_ctrl:1
	global_store_dword v1, v3, s[4:5] offset:2048
	v_mov_b32_dpp v3, v2 wave_shl:1 row_mask:0xf bank_mask:0xf bound_ctrl:1
	global_store_dword v1, v3, s[4:5] offset:2304
	v_mov_b32_dpp v3, v2 wave_shr:1 row_mask:0xf bank_mask:0xf bound_ctrl:1
	global_store_dword v1, v3, s[4:5] offset:2560
	v_mov_b32_dpp v3, v2 wave_rol:1 row_mask:0xf bank_mask:0xf bound_ctrl:1
	global_store_dword v1, v3, s[4:5] offset:2816
	v_mov_b32_dpp v3, v2 wave_ror:1 row_mask:0xf bank_mask:0xf bound_ctrl:1
	global_store_dword v1, v3, s[4:5] offset:3072

	v_mov_b32 v3, 0xdead0000
	v_or_b32 v3, v3, v0
	v_mov_b32_dpp v3, v2 row_shr:5 row_mask:0xf bank_mask:0xf
	global_store_dword v1, v3, s[4:5] offset:3328

	v_add_u32_sdwa v3, v2, v2 dst_sel:DWORD dst_unused:UNUSED_PAD src0_sel:BYTE_1 src1_sel:WORD_0
	global_store_dword v1, v3, s[4:5] offset:3584

	v_mov_b32 v3, 0x12345678
	v_add_u32_sdwa v3, v2, v2 dst_sel:WORD_1 dst_unused:UNUSED_PRESERVE src0_sel:BYTE_2 src1_sel:BYTE_3
	global_store_dword v1, v3, s[4:5] offset:3840
	s_endpgm
.Lfunc_end0:
.size dpp_mix, .Lfunc_end0-dpp_mix

.rodata
.p2align 6
.amdhsa_kernel dpp_mix
	.amdhsa_user_sgpr_kernarg_segment_ptr 1
	.amdhsa_system_vgpr_workitem_id 0
	.amdhsa_next_free_vgpr 8
	.amdhsa_next_free_sgpr 16
	.amdhsa_accum_offset 8
.end_amdhsa_kernel
