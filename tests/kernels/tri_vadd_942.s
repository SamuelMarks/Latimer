.amdgcn_target "amdgcn-amd-amdhsa--gfx942"
.text
.globl vector_add
.p2align 8
.type vector_add,@function
vector_add:
	s_load_dwordx2 s[12:13], s[0:1], 0x20
	s_load_dwordx2 s[4:5], s[0:1], 0x0
	s_load_dwordx2 s[6:7], s[0:1], 0x8
	s_waitcnt lgkmcnt(0)
	s_mov_b32 s15, s12
	s_mov_b32 s14, s2
	s_mul_i32 s14, s14, s15
	v_mov_b32 v1, v0
	v_mov_b32 v0, s14
	v_add_u32 v4, v0, v1
	v_mov_b32 v3, 0
	v_mov_b32 v2, 0
	v_mul_lo_u32 v1, v4, 4
	v_mul_lo_u32 v0, v4, 4
	v_add_u32 v1, v2, v1
	v_add_u32 v0, v3, v0
	global_load_dword v3, v1, s[6:7]
	global_load_dword v2, v0, s[4:5]
	s_load_dwordx2 s[10:11], s[0:1], 0x18
	s_load_dwordx2 s[8:9], s[0:1], 0x10
	v_mov_b32 v1, 0
	v_mul_lo_u32 v0, v4, 4
	v_add_u32 v0, v1, v0
	s_waitcnt vmcnt(0)
	v_add_f32 v2, v2, v3
	v_mov_b32 v1, v0
	v_mov_b32 v0, 0
	s_waitcnt lgkmcnt(0)
	global_store_dword v1, v2, s[8:9]
	v_mov_b32 v0, 0
	v_mov_b32 v0, 0
	s_mov_b32 s14, s10
	s_endpgm
.Lfunc_end0:
.size vector_add, .Lfunc_end0-vector_add

.rodata
.p2align 6
.amdhsa_kernel vector_add
	.amdhsa_user_sgpr_kernarg_segment_ptr 1
	.amdhsa_system_sgpr_workgroup_id_x 1
	.amdhsa_next_free_vgpr 5
	.amdhsa_next_free_sgpr 16
	.amdhsa_accum_offset 4
.end_amdhsa_kernel
