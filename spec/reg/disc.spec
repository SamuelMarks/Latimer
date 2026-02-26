# Layouts out of discovery.h, measured by gen/mkreg.py compiling a probe
# against the header, so every offset here is what the kernel's compiler
# put there. A bit line names the dword a bitfield lives in and its bits.

isa     reg
format  pkt
source  linux-discovery.h@7d0a66e4bb9081d75c82ec4957c50034cb0ea449

packet  tinfo                    8
packet  bhdr                    60
packet  ihdr                    80
packet  dinfo                    4
packet  dhdr                     4
packet  ipv4                    16
packet  ghdr                    12
packet  gcinfo                  88
packet  hhdr                     8
packet  hinfo                    4
packet  htab                   136

field   tinfo                offset                                       0   2
field   tinfo                checksum                                     2   2
field   tinfo                size                                         4   2
field   tinfo                padding                                      6   2
field   bhdr                 binary_signature                             0   4
field   bhdr                 version_major                                4   2
field   bhdr                 version_minor                                6   2
field   bhdr                 binary_checksum                              8   2
field   bhdr                 binary_size                                 10   2
field   bhdr                 table_list                                  12  48
field   ihdr                 signature                                    0   4
field   ihdr                 version                                      4   2
field   ihdr                 size                                         6   2
field   ihdr                 id                                           8   4
field   ihdr                 num_dies                                    12   2
field   ihdr                 die_info                                    14  64
field   dinfo                die_id                                       0   2
field   dinfo                die_offset                                   2   2
field   dhdr                 die_id                                       0   2
field   dhdr                 num_ips                                      2   2
field   ipv4                 hw_id                                        0   2
field   ipv4                 instance_number                              2   1
field   ipv4                 num_base_address                             3   1
field   ipv4                 major                                        4   1
field   ipv4                 minor                                        5   1
field   ipv4                 revision                                     6   1
field   ipv4                 base_address                                 8   4
field   ipv4                 base_address_64                              8   8
field   ghdr                 table_id                                     0   4
field   ghdr                 version_major                                4   2
field   ghdr                 version_minor                                6   2
field   ghdr                 size                                         8   4
field   gcinfo               header                                       0  12
field   gcinfo               gc_num_se                                   12   4
field   gcinfo               gc_num_wgp0_per_sa                          16   4
field   gcinfo               gc_num_wgp1_per_sa                          20   4
field   gcinfo               gc_num_rb_per_se                            24   4
field   gcinfo               gc_num_gl2c                                 28   4
field   gcinfo               gc_num_gprs                                 32   4
field   gcinfo               gc_num_max_gs_thds                          36   4
field   gcinfo               gc_gs_table_depth                           40   4
field   gcinfo               gc_gsprim_buff_depth                        44   4
field   gcinfo               gc_parameter_cache_depth                    48   4
field   gcinfo               gc_double_offchip_lds_buffer                52   4
field   gcinfo               gc_wave_size                                56   4
field   gcinfo               gc_max_waves_per_simd                       60   4
field   gcinfo               gc_max_scratch_slots_per_cu                 64   4
field   gcinfo               gc_lds_size                                 68   4
field   gcinfo               gc_num_sc_per_se                            72   4
field   gcinfo               gc_num_sa_per_se                            76   4
field   gcinfo               gc_num_packer_per_sc                        80   4
field   gcinfo               gc_num_gl2a                                 84   4
field   hhdr                 signature                                    0   4
field   hhdr                 version                                      4   4
field   hinfo                hw_id                                        0   2
field   hinfo                number_instance                              2   1
field   hinfo                reserved                                     3   1
field   htab                 header                                       0   8
field   htab                 list                                         8 128
field   ihdr                 base_addr_64_bit                            76   4
field   ipv4                 sub_revision                                 4   4
field   ipv4                 variant                                      4   4

bits    ihdr_base_addr_64_bit                     16   1
bits    ipv4_sub_revision                         24   4
bits    ipv4_variant                              28   4

const   ip_discovery                             0
const   gc                                       1
const   harvest_info                             2
const   vcn_info                                 3
const   mall_info                                4
const   nps_info                                 5
const   total_tables                             6
const   binary_signature                         673256455
const   discovery_table_signature                1396985929
const   gc_table_id                              17223
const   harvest_table_signature                  1448231240
const   discovery_tmr_size                       10240
const   discovery_tmr_offset                     65536
const   mp1_hwid                                 1
const   smuio_hwid                               4
const   gc_hwid                                  11
const   mmhub_hwid                               34
const   athub_hwid                               35
const   osssys_hwid                              40
const   hdp_hwid                                 41
const   sdma0_hwid                               42
const   df_hwid                                  46
const   nbif_hwid                                108
const   umc_hwid                                 150
const   mp0_hwid                                 255
const   soc21_ih_clientid_grbm_cp                20
const   soc21_ih_clientid_gfx                    10
const   soc21_ih_clientid_vmc                    18
const   gfx_11_0_0__srcid__cp_eop_interrupt      181
const   gfx_11_0_0__srcid__cp_bad_opcode_error   183
const   gfx_11_0_0__srcid__cp_priv_reg_fault     184
const   gfx_11_0_0__srcid__cp_priv_instr_fault   185
const   utcl2_1_0__srcid__fault                  0
