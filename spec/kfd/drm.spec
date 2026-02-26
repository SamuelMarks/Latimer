# The DRM render node surface libdrm and ROCr reach: the version and
# client structs from drm.h, the amdgpu info request and its device
# answer from amdgpu_drm.h. Measured by gen/mkdrm.py compiling a probe
# against the headers named below; a gap a struct leaves is a pad field.

isa     kfd
format  aql
source  linux-drm.h+amdgpu_drm.h-libc-dev-6.8.0-137.137+libdrm-2.4.125-amdgpu_gpu_info.c

packet version     64
field  version  version_major                    0    4
field  version  version_minor                    4    4
field  version  version_patchlevel               8    4
field  version  pad0                            12    4
field  version  name_len                        16    8
field  version  name                            24    8
field  version  date_len                        32    8
field  version  date                            40    8
field  version  desc_len                        48    8
field  version  desc                            56    8

packet client      40
field  client   idx                              0    4
field  client   auth                             4    4
field  client   pid                              8    8
field  client   uid                             16    8
field  client   magic                           24    8
field  client   iocs                            32    8

packet info        32
field  info     return_pointer                   0    8
field  info     return_size                      8    4
field  info     query                           12    4
field  info     mmr_dword_offset                16    4
field  info     mmr_count                       20    4
field  info     mmr_instance                    24    4
field  info     mmr_flags                       28    4

packet device     440
field  device   device_id                        0    4
field  device   chip_rev                         4    4
field  device   external_rev                     8    4
field  device   pci_rev                         12    4
field  device   family                          16    4
field  device   num_shader_engines              20    4
field  device   num_shader_arrays_per_engine    24    4
field  device   gpu_counter_freq                28    4
field  device   max_engine_clock                32    8
field  device   max_memory_clock                40    8
field  device   cu_active_number                48    4
field  device   cu_ao_mask                      52    4
field  device   cu_bitmap_0                     56    4
field  device   cu_bitmap_1                     60    4
field  device   cu_bitmap_2                     64    4
field  device   cu_bitmap_3                     68    4
field  device   cu_bitmap_4                     72    4
field  device   cu_bitmap_5                     76    4
field  device   cu_bitmap_6                     80    4
field  device   cu_bitmap_7                     84    4
field  device   cu_bitmap_8                     88    4
field  device   cu_bitmap_9                     92    4
field  device   cu_bitmap_10                    96    4
field  device   cu_bitmap_11                   100    4
field  device   cu_bitmap_12                   104    4
field  device   cu_bitmap_13                   108    4
field  device   cu_bitmap_14                   112    4
field  device   cu_bitmap_15                   116    4
field  device   enabled_rb_pipes_mask          120    4
field  device   num_rb_pipes                   124    4
field  device   num_hw_gfx_contexts            128    4
field  device   pcie_gen                       132    4
field  device   ids_flags                      136    8
field  device   virtual_address_offset         144    8
field  device   virtual_address_max            152    8
field  device   virtual_address_alignment      160    4
field  device   pte_fragment_size              164    4
field  device   gart_page_size                 168    4
field  device   ce_ram_size                    172    4
field  device   vram_type                      176    4
field  device   vram_bit_width                 180    4
field  device   vce_harvest_config             184    4
field  device   gc_double_offchip_lds_buf      188    4
field  device   prim_buf_gpu_addr              192    8
field  device   pos_buf_gpu_addr               200    8
field  device   cntl_sb_buf_gpu_addr           208    8
field  device   param_buf_gpu_addr             216    8
field  device   prim_buf_size                  224    4
field  device   pos_buf_size                   228    4
field  device   cntl_sb_buf_size               232    4
field  device   param_buf_size                 236    4
field  device   wave_front_size                240    4
field  device   num_shader_visible_vgprs       244    4
field  device   num_cu_per_sh                  248    4
field  device   num_tcc_blocks                 252    4
field  device   gs_vgt_table_depth             256    4
field  device   gs_prim_buffer_depth           260    4
field  device   max_gs_waves_per_vgt           264    4
field  device   pcie_num_lanes                 268    4
field  device   cu_ao_bitmap_0                 272    4
field  device   cu_ao_bitmap_1                 276    4
field  device   cu_ao_bitmap_2                 280    4
field  device   cu_ao_bitmap_3                 284    4
field  device   cu_ao_bitmap_4                 288    4
field  device   cu_ao_bitmap_5                 292    4
field  device   cu_ao_bitmap_6                 296    4
field  device   cu_ao_bitmap_7                 300    4
field  device   cu_ao_bitmap_8                 304    4
field  device   cu_ao_bitmap_9                 308    4
field  device   cu_ao_bitmap_10                312    4
field  device   cu_ao_bitmap_11                316    4
field  device   cu_ao_bitmap_12                320    4
field  device   cu_ao_bitmap_13                324    4
field  device   cu_ao_bitmap_14                328    4
field  device   cu_ao_bitmap_15                332    4
field  device   high_va_offset                 336    8
field  device   high_va_max                    344    8
field  device   pa_sc_tile_steering_override   352    4
field  device   pad0                           356    4
field  device   tcc_disabled_mask              360    8
field  device   min_engine_clock               368    8
field  device   min_memory_clock               376    8
field  device   tcp_cache_size                 384    4
field  device   num_sqc_per_wgp                388    4
field  device   sqc_data_cache_size            392    4
field  device   sqc_inst_cache_size            396    4
field  device   gl1c_cache_size                400    4
field  device   gl2c_cache_size                404    4
field  device   mall_size                      408    8
field  device   enabled_rb_pipes_mask_hi       416    4
field  device   shadow_size                    420    4
field  device   shadow_alignment               424    4
field  device   csa_size                       428    4
field  device   csa_alignment                  432    4
field  device   pad1                           436    4

const  ioctl_base                           0x00000064
const  ioctl_version                        0xc0406400
const  ioctl_get_client                     0xc0286405
const  command_base                         0x00000040
const  amdgpu_gem_create                    0x00000000
const  amdgpu_gem_mmap                      0x00000001
const  amdgpu_ctx                           0x00000002
const  amdgpu_bo_list                       0x00000003
const  amdgpu_cs                            0x00000004
const  amdgpu_info                          0x00000005
const  amdgpu_gem_metadata                  0x00000006
const  amdgpu_gem_wait_idle                 0x00000007
const  amdgpu_gem_va                        0x00000008
const  amdgpu_wait_cs                       0x00000009
const  amdgpu_gem_op                        0x00000010
const  amdgpu_gem_userptr                   0x00000011
const  amdgpu_wait_fences                   0x00000012
const  amdgpu_vm                            0x00000013
const  amdgpu_fence_to_handle               0x00000014
const  amdgpu_sched                         0x00000015
const  ioctl_amdgpu_info                    0x40206445
const  info_accel_working                   0x00000000
const  info_crtc_from_id                    0x00000001
const  info_hw_ip_info                      0x00000002
const  info_hw_ip_count                     0x00000003
const  info_timestamp                       0x00000005
const  info_fw_version                      0x0000000e
const  info_fw_vce                          0x00000001
const  info_fw_uvd                          0x00000002
const  info_fw_gmc                          0x00000003
const  info_fw_gfx_me                       0x00000004
const  info_fw_gfx_pfp                      0x00000005
const  info_fw_gfx_ce                       0x00000006
const  info_fw_gfx_rlc                      0x00000007
const  info_fw_gfx_mec                      0x00000008
const  info_fw_smc                          0x0000000a
const  info_fw_sdma                         0x0000000b
const  info_fw_sos                          0x0000000c
const  info_fw_asd                          0x0000000d
const  info_fw_vcn                          0x0000000e
const  info_fw_gfx_rlc_restore_list_cntl    0x0000000f
const  info_fw_gfx_rlc_restore_list_gpm_mem 0x00000010
const  info_fw_gfx_rlc_restore_list_srm_mem 0x00000011
const  info_fw_dmcu                         0x00000012
const  info_fw_ta                           0x00000013
const  info_fw_dmcub                        0x00000014
const  info_fw_toc                          0x00000015
const  info_fw_cap                          0x00000016
const  info_fw_gfx_rlcp                     0x00000017
const  info_fw_gfx_rlcv                     0x00000018
const  info_fw_mes_kiq                      0x00000019
const  info_fw_mes                          0x0000001a
const  info_fw_imu                          0x0000001b
const  info_fw_vpe                          0x0000001c
const  info_num_bytes_moved                 0x0000000f
const  info_vram_usage                      0x00000010
const  info_gtt_usage                       0x00000011
const  info_gds_config                      0x00000013
const  info_vram_gtt                        0x00000014
const  info_read_mmr_reg                    0x00000015
const  info_dev_info                        0x00000016
const  info_vis_vram_usage                  0x00000017
const  info_num_evictions                   0x00000018
const  info_memory                          0x00000019
const  info_vce_clock_table                 0x0000001a
const  info_vbios                           0x0000001b
const  info_vbios_size                      0x00000001
const  info_vbios_image                     0x00000002
const  info_vbios_info                      0x00000003
const  info_num_handles                     0x0000001c
const  info_sensor                          0x0000001d
const  info_sensor_gfx_sclk                 0x00000001
const  info_sensor_gfx_mclk                 0x00000002
const  info_sensor_gpu_temp                 0x00000003
const  info_sensor_gpu_load                 0x00000004
const  info_sensor_gpu_avg_power            0x00000005
const  info_sensor_vddnb                    0x00000006
const  info_sensor_vddgfx                   0x00000007
const  info_sensor_stable_pstate_gfx_sclk   0x00000008
const  info_sensor_stable_pstate_gfx_mclk   0x00000009
const  info_sensor_peak_pstate_gfx_sclk     0x0000000a
const  info_sensor_peak_pstate_gfx_mclk     0x0000000b
const  info_num_vram_cpu_page_faults        0x0000001e
const  info_vram_lost_counter               0x0000001f
const  info_ras_enabled_features            0x00000020
const  info_video_caps                      0x00000021
const  info_max_ibs                         0x00000022
const  info_gpuvm_fault                     0x00000023
const  info_mmr_se_index_mask               0x000000ff
const  info_mmr_sh_index_mask               0x000000ff
const  info_mmr_se_index_shift              0x00000000
const  info_mmr_sh_index_shift              0x00000008
const  family_unknown                       0x00000000
const  family_si                            0x0000006e
const  family_ci                            0x00000078
const  family_kv                            0x0000007d
const  family_vi                            0x00000082
const  family_cz                            0x00000087
const  family_ai                            0x0000008d
const  family_rv                            0x0000008e
const  family_nv                            0x0000008f
const  family_vgh                           0x00000090
const  family_gc_11_0_0                     0x00000091
const  family_yc                            0x00000092
const  family_gc_11_0_1                     0x00000094
const  family_gc_10_3_6                     0x00000095
const  family_gc_10_3_7                     0x00000097
const  family_gc_11_5_0                     0x00000096
const  ids_flags_fusion                     0x00000001
const  ids_flags_preemption                 0x00000002
const  ids_flags_tmz                        0x00000004
const  ids_flags_conformant_trunc_coord     0x00000008
const  mmr_gb_addr_config                   0x263e
