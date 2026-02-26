// The same tile on the other target, at i8, to hold the claim that a
// shape is a spec row. gfx90a spells it differently, K_L is four bytes
// rather than four halves so A and B are one register each, and the
// accumulator is integer. Nothing in C knows any of that.
//
// out[4l + e] = D[4*(l/16) + e][l%16]

.amdgcn_target "amdgcn-amd-amdhsa--gfx90a"
.text
.globl mfma_i8
.p2align 8
.type mfma_i8,@function
mfma_i8:
	s_load_dwordx2 s[4:5], s[0:1], 0x0
	s_load_dwordx2 s[6:7], s[0:1], 0x8
	s_load_dwordx2 s[8:9], s[0:1], 0x10
	v_lshlrev_b32 v1, 2, v0
	v_mov_b32 v8, 0
	v_mov_b32 v9, 0
	v_mov_b32 v10, 0
	v_mov_b32 v11, 0
	s_waitcnt lgkmcnt(0)
	global_load_dword v2, v1, s[6:7]
	global_load_dword v3, v1, s[8:9]
	s_waitcnt vmcnt(0)
	v_mfma_i32_16x16x16i8 v[8:11], v2, v3, v[8:11]
	s_nop 7
	s_nop 7
	v_lshlrev_b32 v1, 4, v0
	global_store_dword v1, v8, s[4:5]
	global_store_dword v1, v9, s[4:5] offset:4
	global_store_dword v1, v10, s[4:5] offset:8
	global_store_dword v1, v11, s[4:5] offset:12
	s_endpgm
.Lfunc_end0:
.size mfma_i8, .Lfunc_end0-mfma_i8

.rodata
.p2align 6
.amdhsa_kernel mfma_i8
	.amdhsa_user_sgpr_kernarg_segment_ptr 1
	.amdhsa_system_vgpr_workitem_id 0
	.amdhsa_next_free_vgpr 16
	.amdhsa_next_free_sgpr 16
	.amdhsa_accum_offset 16
.end_amdhsa_kernel
