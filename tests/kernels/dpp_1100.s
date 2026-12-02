// What RDNA has and gfx9 does not: row_share, row_xmask and DPP8.
//
// The same shape as dpp_942.s, one wave of sixty-four writing six
// answers per lane. DPP8 permutes inside a group of eight and takes its
// eight lane selects from the instruction rather than from a menu, so
// two of them are here with different selects.

.amdgcn_target "amdgcn-amd-amdhsa--gfx1100"
.text
.globl dpp_rdna
.p2align 8
.type dpp_rdna,@function
dpp_rdna:
	s_load_b64 s[4:5], s[0:1], 0x0
	s_load_b64 s[6:7], s[0:1], 0x8
	v_lshlrev_b32 v1, 2, v0
	s_waitcnt lgkmcnt(0)
	global_load_b32 v2, v1, s[6:7]
	s_waitcnt vmcnt(0)

	v_mov_b32_dpp v3, v2 row_share:5 row_mask:0xf bank_mask:0xf bound_ctrl:1
	global_store_b32 v1, v3, s[4:5]
	v_mov_b32_dpp v3, v2 row_xmask:5 row_mask:0xf bank_mask:0xf bound_ctrl:1
	global_store_b32 v1, v3, s[4:5] offset:256
	v_mov_b32_dpp v3, v2 row_share:0 row_mask:0xf bank_mask:0xf bound_ctrl:1
	global_store_b32 v1, v3, s[4:5] offset:512
	v_mov_b32_dpp v3, v2 row_xmask:15 row_mask:0xf bank_mask:0xf bound_ctrl:1
	global_store_b32 v1, v3, s[4:5] offset:768
	v_mov_b32_dpp v3, v2 dpp8:[7,6,5,4,3,2,1,0]
	global_store_b32 v1, v3, s[4:5] offset:1024
	v_mov_b32_dpp v3, v2 dpp8:[1,1,3,3,5,5,7,7]
	global_store_b32 v1, v3, s[4:5] offset:1280
	s_endpgm
.Lfunc_end0:
.size dpp_rdna, .Lfunc_end0-dpp_rdna

.rodata
.p2align 6
.amdhsa_kernel dpp_rdna
	.amdhsa_user_sgpr_kernarg_segment_ptr 1
	.amdhsa_system_vgpr_workitem_id 0
	.amdhsa_wavefront_size32 0
	.amdhsa_next_free_vgpr 8
	.amdhsa_next_free_sgpr 16
.end_amdhsa_kernel
