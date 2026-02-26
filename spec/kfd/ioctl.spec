# The KFD ioctl surface. Request numbers, struct sizes and field offsets
# were measured by gen/mkkfd.py compiling a probe against the header named
# below, so nothing here was read off a page and typed in. An ioctl whose
# argument is a union carries no field lines and cannot be answered.

isa     kfd
format  kfd
source  linux-kfd_ioctl.h-1.14

version 1 14

ioctl get_version                0x01 r        8 0x80084b01
ioctl create_queue               0x02 rw      88 0xc0584b02
ioctl destroy_queue              0x03 rw       8 0xc0084b03
ioctl set_memory_policy          0x04 w       32 0x40204b04
ioctl get_clock_counters         0x05 rw      40 0xc0284b05
ioctl get_process_apertures      0x06 r      400 0x81904b06
ioctl update_queue               0x07 w       24 0x40184b07
ioctl create_event               0x08 rw      32 0xc0204b08
ioctl destroy_event              0x09 w        8 0x40084b09
ioctl set_event                  0x0a w        8 0x40084b0a
ioctl reset_event                0x0b w        8 0x40084b0b
ioctl wait_events                0x0c rw      24 0xc0184b0c
ioctl dbg_register_deprecated    0x0d w        8 0x40084b0d
ioctl dbg_unregister_deprecated  0x0e w        8 0x40084b0e
ioctl dbg_address_watch_deprecated 0x0f w       16 0x40104b0f
ioctl dbg_wave_control_deprecated 0x10 w       16 0x40104b10
ioctl set_scratch_backing_va     0x11 rw      16 0xc0104b11
ioctl get_tile_config            0x12 rw      40 0xc0284b12
ioctl set_trap_handler           0x13 w       24 0x40184b13
ioctl get_process_apertures_new  0x14 rw      16 0xc0104b14
ioctl acquire_vm                 0x15 w        8 0x40084b15
ioctl alloc_memory_of_gpu        0x16 rw      40 0xc0284b16
ioctl free_memory_of_gpu         0x17 w        8 0x40084b17
ioctl map_memory_to_gpu          0x18 rw      24 0xc0184b18
ioctl unmap_memory_from_gpu      0x19 rw      24 0xc0184b19
ioctl set_cu_mask                0x1a w       16 0x40104b1a
ioctl get_queue_wave_state       0x1b rw      24 0xc0184b1b
ioctl get_dmabuf_info            0x1c rw      32 0xc0204b1c
ioctl import_dmabuf              0x1d rw      24 0xc0184b1d
ioctl alloc_queue_gws            0x1e rw      16 0xc0104b1e
ioctl smi_events                 0x1f rw       8 0xc0084b1f
ioctl svm                        0x20 rw      24 0xc0184b20
ioctl set_xnack_mode             0x21 rw       4 0xc0044b21
ioctl criu_op                    0x22 rw      56 0xc0384b22
ioctl available_memory           0x23 rw      16 0xc0104b23
ioctl export_dmabuf              0x24 rw      16 0xc0104b24
ioctl runtime_enable             0x25 rw      16 0xc0104b25
ioctl dbg_trap                   0x26 rw      32 0xc0204b26

field get_version                major_version                     0    4
field get_version                minor_version                     4    4
field create_queue               ring_base_address                 0    8
field create_queue               write_pointer_address             8    8
field create_queue               read_pointer_address             16    8
field create_queue               doorbell_offset                  24    8
field create_queue               ring_size                        32    4
field create_queue               gpu_id                           36    4
field create_queue               queue_type                       40    4
field create_queue               queue_percentage                 44    4
field create_queue               queue_priority                   48    4
field create_queue               queue_id                         52    4
field create_queue               eop_buffer_address               56    8
field create_queue               eop_buffer_size                  64    8
field create_queue               ctx_save_restore_address         72    8
field create_queue               ctx_save_restore_size            80    4
field create_queue               ctl_stack_size                   84    4
field destroy_queue              queue_id                          0    4
field destroy_queue              pad                               4    4
field set_memory_policy          alternate_aperture_base           0    8
field set_memory_policy          alternate_aperture_size           8    8
field set_memory_policy          gpu_id                           16    4
field set_memory_policy          default_policy                   20    4
field set_memory_policy          alternate_policy                 24    4
field set_memory_policy          pad                              28    4
field get_clock_counters         gpu_clock_counter                 0    8
field get_clock_counters         cpu_clock_counter                 8    8
field get_clock_counters         system_clock_counter             16    8
field get_clock_counters         system_clock_freq                24    8
field get_clock_counters         gpu_id                           32    4
field get_clock_counters         pad                              36    4
field get_process_apertures      process_apertures                 0  392
field get_process_apertures      num_of_nodes                    392    4
field get_process_apertures      pad                             396    4
field update_queue               ring_base_address                 0    8
field update_queue               queue_id                          8    4
field update_queue               ring_size                        12    4
field update_queue               queue_percentage                 16    4
field update_queue               queue_priority                   20    4
field create_event               event_page_offset                 0    8
field create_event               event_trigger_data                8    4
field create_event               event_type                       12    4
field create_event               auto_reset                       16    4
field create_event               node_id                          20    4
field create_event               event_id                         24    4
field create_event               event_slot_index                 28    4
field destroy_event              event_id                          0    4
field destroy_event              pad                               4    4
field set_event                  event_id                          0    4
field set_event                  pad                               4    4
field reset_event                event_id                          0    4
field reset_event                pad                               4    4
field wait_events                events_ptr                        0    8
field wait_events                num_events                        8    4
field wait_events                wait_for_all                     12    4
field wait_events                timeout                          16    4
field wait_events                wait_result                      20    4
field dbg_register_deprecated    gpu_id                            0    4
field dbg_register_deprecated    pad                               4    4
field dbg_unregister_deprecated  gpu_id                            0    4
field dbg_unregister_deprecated  pad                               4    4
field dbg_address_watch_deprecated content_ptr                       0    8
field dbg_address_watch_deprecated gpu_id                            8    4
field dbg_address_watch_deprecated buf_size_in_bytes                12    4
field dbg_wave_control_deprecated content_ptr                       0    8
field dbg_wave_control_deprecated gpu_id                            8    4
field dbg_wave_control_deprecated buf_size_in_bytes                12    4
field set_scratch_backing_va     va_addr                           0    8
field set_scratch_backing_va     gpu_id                            8    4
field set_scratch_backing_va     pad                              12    4
field get_tile_config            tile_config_ptr                   0    8
field get_tile_config            macro_tile_config_ptr             8    8
field get_tile_config            num_tile_configs                 16    4
field get_tile_config            num_macro_tile_configs           20    4
field get_tile_config            gpu_id                           24    4
field get_tile_config            gb_addr_config                   28    4
field get_tile_config            num_banks                        32    4
field get_tile_config            num_ranks                        36    4
field set_trap_handler           tba_addr                          0    8
field set_trap_handler           tma_addr                          8    8
field set_trap_handler           gpu_id                           16    4
field set_trap_handler           pad                              20    4
field get_process_apertures_new  kfd_process_device_apertures_ptr    0    8
field get_process_apertures_new  num_of_nodes                      8    4
field get_process_apertures_new  pad                              12    4
field acquire_vm                 drm_fd                            0    4
field acquire_vm                 gpu_id                            4    4
field alloc_memory_of_gpu        va_addr                           0    8
field alloc_memory_of_gpu        size                              8    8
field alloc_memory_of_gpu        handle                           16    8
field alloc_memory_of_gpu        mmap_offset                      24    8
field alloc_memory_of_gpu        gpu_id                           32    4
field alloc_memory_of_gpu        flags                            36    4
field free_memory_of_gpu         handle                            0    8
field map_memory_to_gpu          handle                            0    8
field map_memory_to_gpu          device_ids_array_ptr              8    8
field map_memory_to_gpu          n_devices                        16    4
field map_memory_to_gpu          n_success                        20    4
field unmap_memory_from_gpu      handle                            0    8
field unmap_memory_from_gpu      device_ids_array_ptr              8    8
field unmap_memory_from_gpu      n_devices                        16    4
field unmap_memory_from_gpu      n_success                        20    4
field set_cu_mask                queue_id                          0    4
field set_cu_mask                num_cu_mask                       4    4
field set_cu_mask                cu_mask_ptr                       8    8
field get_queue_wave_state       ctl_stack_address                 0    8
field get_queue_wave_state       ctl_stack_used_size               8    4
field get_queue_wave_state       save_area_used_size              12    4
field get_queue_wave_state       queue_id                         16    4
field get_queue_wave_state       pad                              20    4
field get_dmabuf_info            size                              0    8
field get_dmabuf_info            metadata_ptr                      8    8
field get_dmabuf_info            metadata_size                    16    4
field get_dmabuf_info            gpu_id                           20    4
field get_dmabuf_info            flags                            24    4
field get_dmabuf_info            dmabuf_fd                        28    4
field import_dmabuf              va_addr                           0    8
field import_dmabuf              handle                            8    8
field import_dmabuf              gpu_id                           16    4
field import_dmabuf              dmabuf_fd                        20    4
field alloc_queue_gws            queue_id                          0    4
field alloc_queue_gws            num_gws                           4    4
field alloc_queue_gws            first_gws                         8    4
field alloc_queue_gws            pad                              12    4
field smi_events                 gpuid                             0    4
field smi_events                 anon_fd                           4    4
field svm                        start_addr                        0    8
field svm                        size                              8    8
field svm                        op                               16    4
field svm                        nattr                            20    4
field svm                        attrs                            24    0
field set_xnack_mode             xnack_enabled                     0    4
field criu_op                    devices                           0    8
field criu_op                    bos                               8    8
field criu_op                    priv_data                        16    8
field criu_op                    priv_data_size                   24    8
field criu_op                    num_devices                      32    4
field criu_op                    num_bos                          36    4
field criu_op                    num_objects                      40    4
field criu_op                    pid                              44    4
field criu_op                    op                               48    4
field available_memory           available                         0    8
field available_memory           gpu_id                            8    4
field available_memory           pad                              12    4
field export_dmabuf              handle                            0    8
field export_dmabuf              flags                             8    4
field export_dmabuf              dmabuf_fd                        12    4
field runtime_enable             r_debug                           0    8
field runtime_enable             mode_mask                         8    4
field runtime_enable             capabilities_mask                12    4

const kfd_ioc_queue_type_compute             0x00000000
const kfd_ioc_queue_type_sdma                0x00000001
const kfd_ioc_queue_type_compute_aql         0x00000002
const kfd_ioc_queue_type_sdma_xgmi           0x00000003
const kfd_max_queue_percentage               0x00000064
const kfd_max_queue_priority                 0x0000000f
const kfd_ioc_cache_policy_coherent          0x00000000
const kfd_ioc_cache_policy_noncoherent       0x00000001
const kfd_ioc_event_signal                   0x00000000
const kfd_ioc_event_nodechange               0x00000001
const kfd_ioc_event_devicestatechange        0x00000002
const kfd_ioc_event_hw_exception             0x00000003
const kfd_ioc_event_system_event             0x00000004
const kfd_ioc_event_debug_event              0x00000005
const kfd_ioc_event_profile_event            0x00000006
const kfd_ioc_event_queue_event              0x00000007
const kfd_ioc_event_memory                   0x00000008
const kfd_signal_event_limit                 0x00001000
const kfd_ioc_alloc_mem_flags_vram           0x00000001
const kfd_ioc_alloc_mem_flags_gtt            0x00000002
const kfd_ioc_alloc_mem_flags_userptr        0x00000004
const kfd_ioc_alloc_mem_flags_doorbell       0x00000008
const kfd_ioc_alloc_mem_flags_mmio_remap     0x00000010
const kfd_ioc_alloc_mem_flags_writable       0x80000000
const kfd_ioc_alloc_mem_flags_executable     0x40000000
const kfd_ioc_alloc_mem_flags_public         0x20000000
const kfd_ioc_alloc_mem_flags_no_substitute  0x10000000
const kfd_ioc_alloc_mem_flags_aql_queue_mem  0x08000000
const kfd_ioc_alloc_mem_flags_coherent       0x04000000
const kfd_ioc_alloc_mem_flags_uncached       0x02000000
const kfd_ioc_alloc_mem_flags_ext_coherent   0x01000000
const kfd_runtime_enable_mode_enable_mask    0x00000001
const kfd_runtime_enable_mode_ttmp_save_mask 0x00000002
