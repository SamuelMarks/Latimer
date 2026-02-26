# Layouts out of amdgpu_doorbell.h, measured by gen/mkreg.py compiling a probe
# against the header, so every offset here is what the kernel's compiler
# put there. A bit line names the dword a bitfield lives in and its bits.

isa     reg
format  pkt
source  linux-amdgpu_doorbell.h+amdgpu_vm.h@7d0a66e4bb9081d75c82ec4957c50034cb0ea449



bits    amdgpu_pte_valid                           0   1
bits    amdgpu_pte_system                          1   1
bits    amdgpu_pte_snooped                         2   1
bits    amdgpu_pte_tmz                             3   1
bits    amdgpu_pte_executable                      4   1
bits    amdgpu_pte_readable                        5   1
bits    amdgpu_pte_writeable                       6   1
bits    amdgpu_pte_prt                            51   1
bits    amdgpu_pde_pte                            54   1
bits    amdgpu_pte_log                            55   1
bits    amdgpu_pte_tf                             56   1
bits    amdgpu_pte_noalloc                        58   1

const   amdgpu_navi10_doorbell_kiq               0
const   amdgpu_navi10_doorbell_hiq               1
const   amdgpu_navi10_doorbell_diq               2
const   amdgpu_navi10_doorbell_mec_ring0         3
const   amdgpu_navi10_doorbell_mec_ring1         4
const   amdgpu_navi10_doorbell_mec_ring2         5
const   amdgpu_navi10_doorbell_mec_ring3         6
const   amdgpu_navi10_doorbell_mec_ring4         7
const   amdgpu_navi10_doorbell_mec_ring5         8
const   amdgpu_navi10_doorbell_mec_ring6         9
const   amdgpu_navi10_doorbell_mec_ring7         10
const   amdgpu_navi10_doorbell_mes_ring0         11
const   amdgpu_navi10_doorbell_mes_ring1         12
const   amdgpu_navi10_doorbell_userqueue_start   13
const   amdgpu_navi10_doorbell_userqueue_end     138
const   amdgpu_navi10_doorbell_gfx_ring0         139
const   amdgpu_navi10_doorbell_gfx_ring1         140
const   amdgpu_navi10_doorbell_gfx_userqueue_start 141
const   amdgpu_navi10_doorbell_gfx_userqueue_end 255
const   amdgpu_navi10_doorbell_sdma_engine0      256
const   amdgpu_navi10_doorbell_sdma_engine1      266
const   amdgpu_navi10_doorbell_sdma_engine2      276
const   amdgpu_navi10_doorbell_sdma_engine3      286
const   amdgpu_navi10_doorbell_ih                376
const   amdgpu_navi10_doorbell64_vcn0_1          392
const   amdgpu_navi10_doorbell64_vcn2_3          393
const   amdgpu_navi10_doorbell64_vcn4_5          394
const   amdgpu_navi10_doorbell64_vcn6_7          395
const   amdgpu_navi10_doorbell64_vcn8_9          396
const   amdgpu_navi10_doorbell64_vcna_b          397
const   amdgpu_navi10_doorbell64_vcnc_d          398
const   amdgpu_navi10_doorbell64_vcne_f          399
const   amdgpu_navi10_doorbell64_vpe             400
const   amdgpu_navi10_doorbell64_first_non_cp    256
const   amdgpu_navi10_doorbell64_last_non_cp     400
const   amdgpu_navi10_doorbell_max_assignment    400
const   amdgpu_navi10_doorbell_invalid           65535
