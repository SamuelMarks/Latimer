# What the kernel would say about a GC 11.0.0 node when the answer is a
# formula over named constants: the process apertures (kfd_flat_memory.c),
# the DRM device info address ranges (amdgpu_kms.c over amdgpu_gmc.h,
# amdgpu_vm.h and gmc_v11_0.c), gfx_target_version and the queue counts
# (kfd_device.c, gfx_v11_0.c, amdgpu_gfx.c, amdgpu_amdkfd.c), the DRM
# driver version and render minor (amdgpu_drv.c, drm_file.h, drm_drv.c),
# the PCIe link weight and flags (kfd_crat.c, kfd_crat.h), the first GPU
# processor id (kfd_crat.c), the capability and debug words
# (kfd_topology.c over kfd_sysfs.h and kfd_topology.h), and the reset
# value of GB_ADDR_CONFIG (gc_11_0_0_default.h). Re-derived by
# gen/mkkern.py evaluating the kernel's own macros.

isa     kfd
format  aql
source  linux-v6.6-gc11.0.0-formulae

const  lds_base                 281474976710656
const  lds_limit                281479271677951
const  scratch_base             562949953421312
const  scratch_limit            562954248388607
const  gpuvm_base               4096
const  gpuvm_limit              140737488355327
const  va_offset                2097152
const  va_max                   140737488355328
const  va_high_off_hi           4294934528
const  va_high_off_lo           0
const  va_high_max_hi           4294967295
const  va_high_max_lo           4292870144
const  va_align                 4096
const  gfx_target_version       110000
const  doorbell_size            8
const  sdma_queues_per_engine   8
const  watch_points             4
const  simd_per_cu              4
const  cp_queues                8
const  drm_major                3
const  drm_minor                54
const  drm_patch                0
const  render_minor             128
const  link_weight_pcie         20
const  link_flags               1
const  simd_id_base             2147487744
const  gb_addr_config           1349
const  capability               500352
const  debug_prop               471
