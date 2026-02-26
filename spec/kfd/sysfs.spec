# Every named bit and enumerator the KFD topology tree can carry, from
# the uapi header named below, measured by gen/mksysf.py. A mask wider
# than thirty-two bits is left out; nothing here reads one.

isa     kfd
format  aql
source  linux-kfd_sysfs.h-libc-dev-6.8.0-137.137

const  cap_hot_pluggable                              0x00000001
const  cap_ats_present                                0x00000002
const  cap_shared_with_graphics                       0x00000004
const  cap_queue_size_pow2                            0x00000008
const  cap_queue_size_32bit                           0x00000010
const  cap_queue_idle_event                           0x00000020
const  cap_va_limit                                   0x00000040
const  cap_watch_points_supported                     0x00000080
const  cap_watch_points_totalbits_mask                0x00000f00
const  cap_watch_points_totalbits_shift               0x00000008
const  cap_doorbell_type_totalbits_mask               0x00003000
const  cap_doorbell_type_totalbits_shift              0x0000000c
const  cap_doorbell_type_pre_1_0                      0x00000000
const  cap_doorbell_type_1_0                          0x00000001
const  cap_doorbell_type_2_0                          0x00000002
const  cap_aql_queue_double_map                       0x00004000
const  cap_trap_debug_support                         0x00008000
const  cap_trap_debug_wave_launch_trap_override_supported 0x00010000
const  cap_trap_debug_wave_launch_mode_supported      0x00020000
const  cap_trap_debug_precise_memory_operations_supported 0x00040000
const  cap_reserved_was_sram_edcsupported             0x00080000
const  cap_mem_edcsupported                           0x00100000
const  cap_raseventnotify                             0x00200000
const  cap_asic_revision_mask                         0x03c00000
const  cap_asic_revision_shift                        0x00000016
const  cap_sram_edcsupported                          0x04000000
const  cap_svmapi_supported                           0x08000000
const  cap_flags_coherenthostaccess                   0x10000000
const  cap_trap_debug_firmware_supported              0x20000000
const  cap_reserved                                   0xe00f8000
const  dbg_watch_addr_mask_lo_bit_mask                0x0000000f
const  dbg_watch_addr_mask_lo_bit_shift               0x00000000
const  dbg_watch_addr_mask_hi_bit_mask                0x000003f0
const  dbg_watch_addr_mask_hi_bit_shift               0x00000004
const  dbg_dispatch_info_always_valid                 0x00000400
const  dbg_watchpoints_exclusive                      0x00000800
const  mem_heap_type_system                           0x00000000
const  mem_heap_type_fb_public                        0x00000001
const  mem_heap_type_fb_private                       0x00000002
const  mem_heap_type_gpu_gds                          0x00000003
const  mem_heap_type_gpu_lds                          0x00000004
const  mem_heap_type_gpu_scratch                      0x00000005
const  mem_flags_hot_pluggable                        0x00000001
const  mem_flags_non_volatile                         0x00000002
const  mem_flags_reserved                             0xfffffffc
const  cache_type_data                                0x00000001
const  cache_type_instruction                         0x00000002
const  cache_type_cpu                                 0x00000004
const  cache_type_hsacu                               0x00000008
const  cache_type_reserved                            0xfffffff0
const  iolink_type_undefined                          0x00000000
const  iolink_type_hypertransport                     0x00000001
const  iolink_type_pciexpress                         0x00000002
const  iolink_type_amba                               0x00000003
const  iolink_type_mipi                               0x00000004
const  iolink_type_qpi_1_1                            0x00000005
const  iolink_type_reserved1                          0x00000006
const  iolink_type_reserved2                          0x00000007
const  iolink_type_rapid_io                           0x00000008
const  iolink_type_infiniband                         0x00000009
const  iolink_type_reserved3                          0x0000000a
const  iolink_type_xgmi                               0x0000000b
const  iolink_type_xgop                               0x0000000c
const  iolink_type_gz                                 0x0000000d
const  iolink_type_ethernet_rdma                      0x0000000e
const  iolink_type_rdma_other                         0x0000000f
const  iolink_type_other                              0x00000010
const  iolink_flags_enabled                           0x00000001
const  iolink_flags_non_coherent                      0x00000002
const  iolink_flags_no_atomics_32_bit                 0x00000004
const  iolink_flags_no_atomics_64_bit                 0x00000008
const  iolink_flags_no_peer_to_peer_dma               0x00000010
const  iolink_flags_reserved                          0xffffffe0
