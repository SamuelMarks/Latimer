# Layouts out of mes_v11_api_def.h, measured by gen/mkreg.py compiling a probe
# against the header, so every offset here is what the kernel's compiler
# put there. A bit line names the dword a bitfield lives in and its bits.

isa     reg
format  pkt
source  linux-mes_v11_api_def.h@7d0a66e4bb9081d75c82ec4957c50034cb0ea449

packet  hdr                      4
packet  status                  16
packet  hwrsrc                 256
packet  hwrsrc1                256
packet  addq                   256
packet  remq                   256
packet  query                  256
packet  misc                   256
packet  wreg                     8
packet  rreg                    12
packet  wrm                     20
packet  sched                  256
packet  suspend                256
packet  resume                 256
packet  reset                  256

field   hdr                  u32All                                       0   4
field   status               api_completion_fence_addr                    0   8
field   status               api_completion_fence_value                   8   8
field   hwrsrc               header                                       0   4
field   hwrsrc               vmid_mask_mmhub                              4   4
field   hwrsrc               vmid_mask_gfxhub                             8   4
field   hwrsrc               gds_size                                    12   4
field   hwrsrc               paging_vmid                                 16   4
field   hwrsrc               compute_hqd_mask                            20  32
field   hwrsrc               gfx_hqd_mask                                52   8
field   hwrsrc               sdma_hqd_mask                               60   8
field   hwrsrc               aggregated_doorbells                        68  20
field   hwrsrc               g_sch_ctx_gpu_mc_ptr                        88   8
field   hwrsrc               query_status_fence_gpu_mc_ptr               96   8
field   hwrsrc               gc_base                                    104  32
field   hwrsrc               mmhub_base                                 136  32
field   hwrsrc               osssys_base                                168  32
field   hwrsrc               api_status                                 200  16
field   hwrsrc               oversubscription_timer                     220   4
field   hwrsrc               doorbell_info                              224   8
field   hwrsrc               event_intr_history_gpu_mc_ptr              232   8
field   hwrsrc               timestamp                                  240   8
field   hwrsrc1              header                                       0   4
field   hwrsrc1              api_status                                   4  16
field   hwrsrc1              timestamp                                   20   8
field   hwrsrc1              mes_info_ctx_mc_addr                        32   8
field   hwrsrc1              mes_info_ctx_size                           40   4
field   hwrsrc1              cleaner_shader_fence_mc_addr                52   8
field   addq                 header                                       0   4
field   addq                 process_id                                   4   4
field   addq                 page_table_base_addr                         8   8
field   addq                 process_va_start                            16   8
field   addq                 process_va_end                              24   8
field   addq                 process_quantum                             32   8
field   addq                 process_context_addr                        40   8
field   addq                 gang_quantum                                48   8
field   addq                 gang_context_addr                           56   8
field   addq                 inprocess_gang_priority                     64   4
field   addq                 gang_global_priority_level                  68   4
field   addq                 doorbell_offset                             72   4
field   addq                 mqd_addr                                    76   8
field   addq                 wptr_addr                                   84   8
field   addq                 h_context                                   92   8
field   addq                 h_queue                                    100   8
field   addq                 queue_type                                 108   4
field   addq                 gds_base                                   112   4
field   addq                 gds_size                                   116   4
field   addq                 gws_base                                   120   4
field   addq                 gws_size                                   124   4
field   addq                 oa_mask                                    128   4
field   addq                 trap_handler_addr                          132   8
field   addq                 vm_context_cntl                            140   4
field   addq                 api_status                                 148  16
field   addq                 tma_addr                                   164   8
field   addq                 sch_id                                     172   4
field   addq                 timestamp                                  176   8
field   addq                 pipe_id                                    192   4
field   addq                 queue_id                                   196   4
field   remq                 header                                       0   4
field   remq                 doorbell_offset                              4   4
field   remq                 gang_context_addr                            8   8
field   remq                 api_status                                  20  16
field   remq                 pipe_id                                     36   4
field   remq                 queue_id                                    40   4
field   remq                 tf_addr                                     44   8
field   remq                 tf_data                                     52   4
field   remq                 queue_type                                  56   4
field   query                header                                       0   4
field   query                mes_healthy                                  4   1
field   query                api_status                                   8  16
field   misc                 header                                       0   4
field   misc                 opcode                                       4   4
field   misc                 api_status                                   8  16
field   misc                 write_reg                                   24   8
field   misc                 read_reg                                    24  12
field   misc                 wait_reg_mem                                24  20
field   misc                 set_shader_debugger                         24  36
field   misc                 change_config                               24  20
field   wreg                 reg_offset                                   0   4
field   wreg                 reg_value                                    4   4
field   rreg                 reg_offset                                   0   4
field   rreg                 buffer_addr                                  4   8
field   wrm                  op                                           0   4
field   wrm                  reference                                    4   4
field   wrm                  mask                                         8   4
field   wrm                  reg_offset1                                 12   4
field   wrm                  reg_offset2                                 16   4
field   sched                header                                       0   4
field   sched                grace_period_other_levels                    4  40
field   sched                process_quantum_for_level                   44  40
field   sched                process_grace_period_same_level             84  40
field   sched                normal_yield_percent                       124   4
field   sched                api_status                                 128  16
field   suspend              header                                       0   4
field   suspend              gang_context_addr                            8   8
field   suspend              suspend_fence_addr                          16   8
field   suspend              suspend_fence_value                         24   4
field   suspend              api_status                                  28  16
field   resume               header                                       0   4
field   resume               gang_context_addr                            8   8
field   resume               api_status                                  16  16
field   reset                header                                       0   4
field   reset                gang_context_addr                            8   8
field   reset                doorbell_offset                             16   4
field   reset                queue_type                                  28   4
field   reset                api_status                                  96  16
field   hdr                  type                                         0   4
field   hdr                  opcode                                       0   4
field   hdr                  dwsize                                       0   4
field   hwrsrc               disable_reset                              216   4
field   hwrsrc               use_different_vmid_compute                 216   4
field   hwrsrc               disable_mes_log                            216   4
field   hwrsrc               enable_reg_active_poll                     216   4
field   hwrsrc               enable_level_process_quantum_check         216   4
field   hwrsrc               limit_single_process                       216   4
field   hwrsrc               enable_lr_compute_wa                       216   4
field   hwrsrc               enable_mes_event_int_logging               216   4
field   hwrsrc1              enable_mes_info_ctx                         28   4
field   addq                 paging                                     144   4
field   addq                 debug_vmid                                 144   4
field   addq                 is_kfd_process                             144   4
field   addq                 trap_en                                    144   4
field   addq                 is_aql_queue                               144   4
field   addq                 skip_process_ctx_clear                     144   4
field   addq                 map_legacy_kq                              144   4
field   addq                 exclusively_scheduled                      144   4
field   addq                 map_kiq_utility_queue                      144   4
field   addq                 is_tmz_queue                               144   4
field   remq                 unmap_legacy_gfx_queue                      16   4
field   remq                 unmap_kiq_utility_queue                     16   4
field   remq                 preempt_legacy_gfx_queue                    16   4
field   remq                 unmap_legacy_queue                          16   4

bits    hdr_type                                   0   4
bits    hdr_opcode                                 4   8
bits    hdr_dwsize                                12   8
bits    hwrsrc_disable_reset                       0   1
bits    hwrsrc_use_different_vmid_compute          1   1
bits    hwrsrc_disable_mes_log                     2   1
bits    hwrsrc_enable_reg_active_poll             10   1
bits    hwrsrc_enable_level_process_quantum_check   6   1
bits    hwrsrc_limit_single_process               17   1
bits    hwrsrc_enable_lr_compute_wa               19   1
bits    hwrsrc_enable_mes_event_int_logging        9   1
bits    hwrsrc1_enable_mes_info_ctx                0   1
bits    addq_paging                                0   1
bits    addq_debug_vmid                            1   4
bits    addq_is_kfd_process                        9   1
bits    addq_trap_en                              10   1
bits    addq_is_aql_queue                         11   1
bits    addq_skip_process_ctx_clear               12   1
bits    addq_map_legacy_kq                        13   1
bits    addq_exclusively_scheduled                14   1
bits    addq_map_kiq_utility_queue                 8   1
bits    addq_is_tmz_queue                          7   1
bits    remq_unmap_legacy_gfx_queue                0   1
bits    remq_unmap_kiq_utility_queue               1   1
bits    remq_preempt_legacy_gfx_queue              2   1
bits    remq_unmap_legacy_queue                    3   1

const   mes_sch_api_set_hw_rsrc                  0
const   mes_sch_api_set_scheduling_config        1
const   mes_sch_api_add_queue                    2
const   mes_sch_api_remove_queue                 3
const   mes_sch_api_perform_yield                4
const   mes_sch_api_set_gang_priority_level      5
const   mes_sch_api_suspend                      6
const   mes_sch_api_resume                       7
const   mes_sch_api_reset                        8
const   mes_sch_api_set_log_buffer               9
const   mes_sch_api_change_gang_prority          10
const   mes_sch_api_query_scheduler_status       11
const   mes_sch_api_program_gds                  12
const   mes_sch_api_set_debug_vmid               13
const   mes_sch_api_misc                         14
const   mes_sch_api_update_root_page_table       15
const   mes_sch_api_amd_log                      16
const   mes_sch_api_set_hw_rsrc_1                19
const   mes_sch_api_max                          255
const   mesapi_misc__write_reg                   0
const   mesapi_misc__inv_gart                    1
const   mesapi_misc__query_status                2
const   mesapi_misc__read_reg                    3
const   mesapi_misc__wait_reg_mem                4
const   mesapi_misc__set_shader_debugger         5
const   mesapi_misc__notify_work_on_unmapped_queue 6
const   mesapi_misc__notify_to_unmap_processes   7
const   mesapi_misc__change_config               8
const   mesapi_misc__launch_cleaner_shader       9
const   mesapi_misc__max                         10
const   mes_queue_type_gfx                       0
const   mes_queue_type_compute                   1
const   mes_queue_type_sdma                      2
const   mes_queue_type_max                       3
const   mes_api_type_scheduler                   1
const   mes_api_type_max                         2
const   wrm_operation__wait_reg_mem              0
const   wrm_operation__wr_wait_wr_reg            1
const   wrm_operation__max                       2
const   amd_priority_level_low                   0
const   amd_priority_level_normal                1
const   amd_priority_level_medium                2
const   amd_priority_level_high                  3
const   amd_priority_level_realtime              4
const   amd_priority_num_levels                  5
const   api_frame_size_in_dwords                 64
const   mes_max_hwip_segment                     8
const   max_compute_pipes                        8
const   max_gfx_pipes                            2
const   max_sdma_pipes                           2
