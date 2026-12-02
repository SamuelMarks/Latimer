// A wave of sixty-four that cannot answer without reading other lanes.
//
// v_readlane_b32 takes lane 40, which only exists at wave64 and sits in
// the second of the two warps an NVIDIA host has to fold together.
// s_cbranch_vccz is a fold of the whole 64-bit VCC, so the branch is
// taken only when no lane compares high.
//
// out[k] = k + in[40] + (any lane's in > 1000 ? 100 : 0)

.amdgcn_target "amdgcn-amd-amdhsa--gfx942"
.text
.globl lane_mix
.p2align 8
.type lane_mix,@function
lane_mix:
	s_load_dwordx2 s[4:5], s[0:1], 0x0
	s_load_dwordx2 s[6:7], s[0:1], 0x8
	v_lshlrev_b32 v1, 2, v0
	v_mov_b32 v3, v0
	v_mov_b32 v5, 1000
	s_waitcnt lgkmcnt(0)
	global_load_dword v2, v1, s[6:7]
	s_waitcnt vmcnt(0)
	v_readlane_b32 s8, v2, 40
	v_mov_b32 v4, s8
	v_cmp_lt_u32 vcc, v5, v2
	s_cbranch_vccz .Lskip
	v_add_u32 v3, 100, v3
.Lskip:
	v_add_u32 v3, v3, v4
	global_store_dword v1, v3, s[4:5]
	s_endpgm
.Lfunc_end0:
.size lane_mix, .Lfunc_end0-lane_mix

.rodata
.p2align 6
.amdhsa_kernel lane_mix
	.amdhsa_user_sgpr_kernarg_segment_ptr 1
	.amdhsa_system_vgpr_workitem_id 0
	.amdhsa_next_free_vgpr 6
	.amdhsa_next_free_sgpr 16
	.amdhsa_accum_offset 8
.end_amdhsa_kernel
