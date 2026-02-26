# PM4 as the kernel spells it, read out of nvd.h by gen/mkreg.py. Opcodes and
# masked fields carry their width from the header; a field the header gives
# only a shift for takes its width from the next field in the same dword,
# and which dword that is comes from the packets the driver writes.

isa     reg
format  pkt
source  linux-nvd.h@7d0a66e4bb9081d75c82ec4957c50034cb0ea449

packet  header                   4

field   header               word                                         0   4

bits    hdr_type                                  30   2
bits    hdr_count                                 16  14
bits    hdr_opcode                                 8   8
bits    atomic_mem__atomic                         0   7
bits    atomic_mem__command                        8   4
bits    atomic_mem__cache_policy                  25   2
bits    atomic_mem__loop_interval                  0  13
bits    write_data__dst_sel                        8   4
bits    write_data__addr_incr                     16   1
bits    write_data__wr_confirm                    20   1
bits    write_data__cache_policy                  25   2
bits    write_data__dst_mmreg_addr                 0  18
bits    write_data__dst_gds_addr                   0  16
bits    write_data__dst_mem_addr_lo                2  30
bits    write_data__mode                          21   1
bits    write_data__aid_id                        22   2
bits    write_data__temporal                      24   2
bits    write_data__dst_mmreg_addr_hi              0   8
bits    wait_reg_mem__function                     0   3
bits    wait_reg_mem__mem_space                    4   2
bits    wait_reg_mem__operation                    6   2
bits    wait_reg_mem__mes_intr_pipe               22   2
bits    wait_reg_mem__mes_action                  24   1
bits    wait_reg_mem__cache_policy                25   2
bits    wait_reg_mem__temporal                    25   2
bits    wait_reg_mem__mem_poll_addr_lo             2  30
bits    wait_reg_mem__reg_write_addr2              0  18
bits    wait_reg_mem__poll_interval                0  16
bits    wait_reg_mem__optimize_ace_offload_mode   31   1
bits    indirect_buffer__ib_base_lo                2  30
bits    indirect_buffer__ib_size                   0  20
bits    indirect_buffer__chain                    20   1
bits    indirect_buffer__offload_polling          21   1
bits    indirect_buffer__valid                    23   1
bits    indirect_buffer__vmid                     24   4
bits    indirect_buffer__cache_policy             28   2
bits    indirect_buffer__temporal                 28   2
bits    indirect_buffer__priv                     31   1
bits    copy_data__src_sel                         0   4
bits    copy_data__dst_sel                         8   4
bits    copy_data__src_cache_policy               13   2
bits    copy_data__src_temporal                   13   2
bits    copy_data__count_sel                      16   1
bits    copy_data__wr_confirm                     20   1
bits    copy_data__dst_cache_policy               25   2
bits    copy_data__pq_exe_status                  29   1
bits    copy_data__src_reg_offset                  0  18
bits    copy_data__src_32b_addr_lo                 2  30
bits    copy_data__src_64b_addr_lo                 3  29
bits    copy_data__src_gds_addr_lo                 0  16
bits    copy_data__dst_reg_offset                  0  18
bits    copy_data__dst_32b_addr_lo                 2  30
bits    copy_data__dst_64b_addr_lo                 3  29
bits    copy_data__dst_gds_addr_lo                 0  16
bits    copy_data__mode                           21   1
bits    copy_data__aid_id                         23   2
bits    copy_data__dst_temporal                   25   2
bits    copy_data__src_reg_offset_hi               0   8
bits    copy_data__dst_reg_offset_hi               0   8
bits    event_write__event_type                    0   6
bits    event_write__event_index                   8   4
bits    event_write__samp_plst_cntr_mode          29   2
bits    event_write__offload_enable                0   1
bits    event_write__address_lo                    3  29
bits    acquire_mem__coher_size_hi                 0   8
bits    acquire_mem__coher_base_hi                 0  24
bits    acquire_mem__poll_interval                 0  16
bits    acquire_mem__gcr_cntl                      0  19
bits    set_sh_reg__reg_offset                     0  16
bits    set_sh_reg__vmid_shift                    23   5
bits    set_sh_reg__index                         28   4
bits    set_uconfig_reg__reg_offset                0  16
bits    wr_one_addr                               16   1
bits    wr_confirm                                20   1
bits    sem_use_mailbox                           16   1
bits    sem_sel_signal_type                       20   1
bits    sem_sel_wait                              29   3
bits    indirect_buffer_valid                     23   1
bits    release_mem_gcr_glm_wb                    12   1
bits    release_mem_gcr_glm_inv                   13   1
bits    release_mem_gcr_glv_inv                   14   1
bits    release_mem_gcr_gl1_inv                   15   1
bits    release_mem_gcr_gl2_us                    16   1
bits    release_mem_gcr_gl2_range                 17   1
bits    release_mem_gcr_gl2_discard               19   1
bits    release_mem_gcr_gl2_inv                   20   1
bits    release_mem_gcr_gl2_wb                    21   1
bits    release_mem_gcr_seq                       22   1
bits    release_mem_execute                       28   1
bits    preamble_end_clear_state                  28   2
bits    dma_data_cp_sync                          31   1
bits    dma_data_cmd_sas                          26   1
bits    dma_data_cmd_das                          27   1
bits    dma_data_cmd_saic                         28   1
bits    dma_data_cmd_daic                         29   1
bits    dma_data_cmd_raw_wait                     30   1
bits    acquire_mem_gcr_range_is_pa               18   1
bits    frame_tmz                                  0   1
bits    set_q_preemption_mode_init_shadow_mem      0   1
bits    set_resources_vmid_mask                    0  16
bits    set_resources_unmap_latenty               16  13
bits    set_resources_queue_type                  29   3
bits    map_queues_check_disable                   1   1
bits    map_queues_doorbell_offset                 2  30
bits    map_queues_queue_sel                       4   4
bits    map_queues_vmid                            8   5
bits    map_queues_queue                          13   3
bits    map_queues_pipe                           16   2
bits    map_queues_me                             18   3
bits    map_queues_queue_type                     21   3
bits    map_queues_alloc_format                   24   2
bits    map_queues_engine_sel                     26   3
bits    map_queues_num_queues                     29   3
bits    unmap_queues_action                        0   4
bits    unmap_queues_queue_sel                     4  22
bits    unmap_queues_engine_sel                   26   3
bits    unmap_queues_num_queues                   29   3
bits    unmap_queues_doorbell_offset0              2  30
bits    query_status_context_id                    0  28
bits    query_status_interrupt_sel                28   2
bits    query_status_command                      30   2
bits    query_status_doorbell_offset               2  23
bits    query_status_eng_sel                      25   7
bits    invalidate_tlbs_dst_sel                    0   4
bits    invalidate_tlbs_all_hub                    4   1
bits    invalidate_tlbs_pasid                      5  24
bits    invalidate_tlbs_flush_type                29   3
bits    release_mem_event_type                     0   8
bits    release_mem_event_index                    8  17
bits    release_mem_cache_policy                  25   7
bits    release_mem_dst_sel                       16   8
bits    release_mem_int_sel                       24   5
bits    release_mem_data_sel                      29   3
bits    event_write_event_type                     0   8
bits    event_write_event_index                    8  24

const   op_nop                                   16
const   op_set_base                              17
const   op_clear_state                           18
const   op_index_buffer_size                     19
const   op_dispatch_direct                       21
const   op_dispatch_indirect                     22
const   op_atomic_gds                            29
const   op_atomic_mem                            30
const   op_occlusion_query                       31
const   op_set_predication                       32
const   op_reg_rmw                               33
const   op_cond_exec                             34
const   op_pred_exec                             35
const   op_draw_indirect                         36
const   op_draw_index_indirect                   37
const   op_index_base                            38
const   op_draw_index_2                          39
const   op_context_control                       40
const   op_index_type                            42
const   op_draw_indirect_multi                   44
const   op_draw_index_auto                       45
const   op_num_instances                         47
const   op_draw_index_multi_auto                 48
const   op_indirect_buffer_priv                  50
const   op_indirect_buffer_cnst                  51
const   op_cond_indirect_buffer_cnst             51
const   op_strmout_buffer_update                 52
const   op_draw_index_offset_2                   53
const   op_draw_preamble                         54
const   op_write_data                            55
const   op_draw_index_indirect_multi             56
const   op_mem_semaphore                         57
const   op_draw_index_multi_inst                 58
const   op_copy_dw                               59
const   op_wait_reg_mem                          60
const   op_indirect_buffer                       63
const   op_cond_indirect_buffer                  63
const   op_copy_data                             64
const   op_cp_dma                                65
const   op_pfp_sync_me                           66
const   op_surface_sync                          67
const   op_me_initialize                         68
const   op_cond_write                            69
const   op_event_write                           70
const   op_event_write_eop                       71
const   op_event_write_eos                       72
const   op_release_mem                           73
const   op_preamble_cntl                         74
const   op_dma_data                              80
const   op_context_reg_rmw                       81
const   op_gfx_cntx_update                       82
const   op_blk_cntx_update                       83
const   op_incr_updt_state                       85
const   op_acquire_mem                           88
const   op_rewind                                89
const   op_interrupt                             90
const   op_gen_pdepte                            91
const   op_indirect_buffer_pasid                 92
const   op_prime_utcl2                           93
const   op_load_uconfig_reg                      94
const   op_load_sh_reg                           95
const   op_load_config_reg                       96
const   op_load_context_reg                      97
const   op_load_compute_state                    98
const   op_load_sh_reg_index                     99
const   op_set_config_reg                        104
const   op_set_context_reg                       105
const   op_set_context_reg_index                 106
const   op_set_vgpr_reg_di_multi                 113
const   op_set_sh_reg_di                         114
const   op_set_context_reg_indirect              115
const   op_set_sh_reg_di_multi                   116
const   op_gfx_pipe_lock                         117
const   op_set_sh_reg                            118
const   op_set_sh_reg_offset                     119
const   op_set_queue_reg                         120
const   op_set_uconfig_reg                       121
const   op_set_uconfig_reg_index                 122
const   op_forward_header                        124
const   op_scratch_ram_write                     125
const   op_scratch_ram_read                      126
const   op_load_const_ram                        128
const   op_write_const_ram                       129
const   op_dump_const_ram                        131
const   op_increment_ce_counter                  132
const   op_increment_de_counter                  133
const   op_wait_on_ce_counter                    134
const   op_wait_on_de_counter_diff               136
const   op_switch_buffer                         139
const   op_dispatch_draw_preamble                140
const   op_dispatch_draw_preamble_ace            140
const   op_dispatch_draw                         141
const   op_dispatch_draw_ace                     141
const   op_get_lod_stats                         142
const   op_draw_multi_preamble                   143
const   op_frame_control                         144
const   op_index_attributes_indirect             145
const   op_wait_reg_mem64                        147
const   op_cond_preempt                          148
const   op_hdp_flush                             149
const   op_copy_data_rb                          150
const   op_invalidate_tlbs                       152
const   op_aql_packet                            153
const   op_dma_data_fill_multi                   154
const   op_set_sh_reg_index                      155
const   op_draw_indirect_count_multi             156
const   op_draw_index_indirect_count_multi       157
const   op_dump_const_ram_offset                 158
const   op_load_context_reg_index                159
const   op_set_resources                         160
const   op_map_process                           161
const   op_map_queues                            162
const   op_unmap_queues                          163
const   op_query_status                          164
const   op_run_list                              165
const   op_map_process_vm                        166
const   op_run_cleaner_shader                    210
const   op_set_q_preemption_mode                 240
const   indirect_buffer_end                      23
const   indirect_buffer_cnst_end                 25
const   set_config_reg_start                     8192
const   set_config_reg_end                       11264
const   set_context_reg_start                    40960
const   set_context_reg_end                      41984
const   set_sh_reg_start                         11264
const   set_sh_reg_end                           12288
const   set_uconfig_reg_start                    49152
const   set_uconfig_reg_end                      50176
