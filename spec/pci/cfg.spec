# Configuration space, the capability list, and the capabilities this device
# presents. Offsets are bytes from the start of the structure, so config space
# is read as bytes and never as a struct. Every mask pci_regs.h states for a
# field here is contiguous, so a bits line carries it as a position and a
# width; where the header also states a SHIFT the two agree, which is the
# check. A const is whatever the header writes, unshifted and unconverted. A
# width the header leaves unstated is the gap to the next named offset.

isa     pci
format  pkt
source  linux-pci_regs.h@7d0a66e4bb9081d75c82ec4957c50034cb0ea449

# ---- Type 0 configuration space header ----

packet  cfg0                    64
field   cfg0   vendor_id                       0   2
field   cfg0   device_id                       2   2
field   cfg0   command                         4   2
field   cfg0   status                          6   2
field   cfg0   class_revision                  8   4
field   cfg0   revision_id                     8   1
field   cfg0   class_prog                      9   1
field   cfg0   class_device                   10   2
field   cfg0   cache_line_size                12   1
field   cfg0   latency_timer                  13   1
field   cfg0   header_type                    14   1
field   cfg0   bist                           15   1
field   cfg0   base_address_0                 16   4
field   cfg0   base_address_1                 20   4
field   cfg0   base_address_2                 24   4
field   cfg0   base_address_3                 28   4
field   cfg0   base_address_4                 32   4
field   cfg0   base_address_5                 36   4
field   cfg0   cardbus_cis                    40   4
field   cfg0   subsystem_vendor_id            44   2
field   cfg0   subsystem_id                   46   2
field   cfg0   rom_address                    48   4
field   cfg0   capability_list                52   1
field   cfg0   interrupt_line                 60   1
field   cfg0   interrupt_pin                  61   1
field   cfg0   min_gnt                        62   1
field   cfg0   max_lat                        63   1

const   cfg_space_size              256
const   cfg_space_exp_size         4096
const   std_header_sizeof            64
const   std_num_bars                  6

# ---- Command, which holds the two bits that gate answering and DMA ----

bits    cmd_io                        0   1
bits    cmd_memory                    1   1
bits    cmd_master                    2   1
bits    cmd_special                   3   1
bits    cmd_invalidate                4   1
bits    cmd_vga_palette               5   1
bits    cmd_parity                    6   1
bits    cmd_wait                      7   1
bits    cmd_serr                      8   1
bits    cmd_fast_back                 9   1
bits    cmd_intx_disable             10   1

# ---- Status ----

bits    sta_imm_ready                 0   1
bits    sta_interrupt                 3   1
bits    sta_cap_list                  4   1
bits    sta_66mhz                     5   1
bits    sta_udf                       6   1
bits    sta_fast_back                 7   1
bits    sta_parity                    8   1
bits    sta_devsel                    9   2
bits    sta_sig_target_abort         11   1
bits    sta_rec_target_abort         12   1
bits    sta_rec_master_abort         13   1
bits    sta_sig_system_error         14   1
bits    sta_detected_parity          15   1

const   sta_devsel_fast           0x000
const   sta_devsel_medium         0x200
const   sta_devsel_slow           0x400

# ---- Header type and BIST ----

bits    hdr_type                      0   7
bits    hdr_mfd                       7   1

const   hdr_type_normal               0
const   hdr_type_bridge               1
const   hdr_type_cardbus              2

bits    bist_code                     0   4
bits    bist_start                    6   1
bits    bist_capable                  7   1

# ---- What the low bits of a base address register mean ----
#
# PCI_BASE_ADDRESS_MEM_MASK and PCI_BASE_ADDRESS_IO_MASK are written as the
# complement of a literal, and a 64-bit BAR carries the rest of its address in
# the dword after it, so no address field is written down here.

bits    bar_space                     0   1
bits    bar_mem_type                  1   2
bits    bar_mem_prefetch              3   1

const   bar_space_io               0x01
const   bar_space_memory           0x00
const   bar_mem_type_32            0x00
const   bar_mem_type_1m            0x02
const   bar_mem_type_64            0x04

bits    rom_enable                    0   1
bits    rom_addr                     11  21

# ---- The capability list ----

packet  cap                      4
field   cap    id                              0   1
field   cap    next                            1   1
field   cap    flags                           2   2

bits    cap_id                        0   8
bits    cap_next                      8   8

const   cap_sizeof                    4
const   cap_id_pm                  0x01
const   cap_id_vpd                 0x03
const   cap_id_msi                 0x05
const   cap_id_vndr                0x09
const   cap_id_exp                 0x10
const   cap_id_msix                0x11
const   cap_id_af                  0x13
const   cap_id_ea                  0x14
const   cap_id_max                 0x14

# ---- Power management, capability id 0x01 ----

packet  pm                       8
field   pm     id                              0   1
field   pm     next                            1   1
field   pm     pmc                             2   2
field   pm     ctrl                            4   2
field   pm     ppb_extensions                  6   1
field   pm     data_register                   7   1

const   pm_sizeof                     8

bits    pm_cap_ver                    0   3
bits    pm_cap_pme_clock              3   1
bits    pm_cap_reserved               4   1
bits    pm_cap_dsi                    5   1
bits    pm_cap_aux_power              6   3
bits    pm_cap_d1                     9   1
bits    pm_cap_d2                    10   1
bits    pm_cap_pme                   11   1
bits    pm_cap_pme_all               11   5
bits    pm_cap_pme_d1                12   1
bits    pm_cap_pme_d2                13   1
bits    pm_cap_pme_d3hot             14   1
bits    pm_cap_pme_d3cold            15   1

const   pm_cap_pme_shift             11

bits    pm_ctrl_state                 0   2
bits    pm_ctrl_no_soft_reset         3   1
bits    pm_ctrl_pme_enable            8   1
bits    pm_ctrl_data_sel              9   4
bits    pm_ctrl_data_scale           13   2
bits    pm_ctrl_pme_status           15   1

bits    pm_ppb_b2_b3                  6   1
bits    pm_bpcc_enable                7   1

# ---- PCI Express, capability id 0x10 ----
#
# pci_regs.h ends both v1 endpoint layouts at their size, 12 and 20, but
# PCI_CAP_EXP_ENDPOINT_SIZEOF_V2 is 0x32, which is where the last register
# starts rather than where the capability ends. 0x34 is the offset the header
# gives PCI_EXP_SLTCAP2, the first register an endpoint does not have, so that
# is the size here and the header's own value stands beside it.

packet  exp                  0x34
field   exp    id                              0   1
field   exp    next                            1   1
field   exp    flags                           2   2
field   exp    devcap                          4   4
field   exp    devctl                          8   2
field   exp    devsta                         10   2
field   exp    lnkcap                         12   4
field   exp    lnkctl                         16   2
field   exp    lnksta                         18   2
field   exp    sltcap                         20   4
field   exp    sltctl                         24   2
field   exp    sltsta                         26   2
field   exp    rtctl                          28   2
field   exp    rtcap                          30   2
field   exp    rtsta                          32   4
field   exp    devcap2                        36   4
field   exp    devctl2                        40   2
field   exp    devsta2                        42   2
field   exp    lnkcap2                        44   4
field   exp    lnkctl2                        48   2
field   exp    lnksta2                        50   2

const   cap_exp_rc_end_sizeof_v1     12
const   cap_exp_endpoint_sizeof_v1   20
const   cap_exp_endpoint_sizeof_v2 0x32

bits    exp_flags_vers                0   4
bits    exp_flags_type                4   4
bits    exp_flags_slot                8   1
bits    exp_flags_irq                 9   5
bits    exp_flags_flit               15   1

const   exp_type_endpoint           0x0
const   exp_type_leg_end            0x1
const   exp_type_root_port          0x4
const   exp_type_upstream           0x5
const   exp_type_downstream         0x6
const   exp_type_pci_bridge         0x7
const   exp_type_pcie_bridge        0x8
const   exp_type_rc_end             0x9
const   exp_type_rc_ec              0xa

bits    exp_devcap_payload            0   3
bits    exp_devcap_phantom            3   2
bits    exp_devcap_ext_tag            5   1
bits    exp_devcap_l0s                6   3
bits    exp_devcap_l1                 9   3
bits    exp_devcap_atn_but           12   1
bits    exp_devcap_atn_ind           13   1
bits    exp_devcap_pwr_ind           14   1
bits    exp_devcap_rber              15   1
bits    exp_devcap_pwr_val           18   8
bits    exp_devcap_pwr_scl           26   2
bits    exp_devcap_flr               28   1

bits    exp_devctl_cere               0   1
bits    exp_devctl_nfere              1   1
bits    exp_devctl_fere               2   1
bits    exp_devctl_urre               3   1
bits    exp_devctl_relax_en           4   1
bits    exp_devctl_payload            5   3
bits    exp_devctl_ext_tag            8   1
bits    exp_devctl_phantom            9   1
bits    exp_devctl_aux_pme           10   1
bits    exp_devctl_nosnoop_en        11   1
bits    exp_devctl_readrq            12   3
bits    exp_devctl_bcr_flr           15   1

bits    exp_devsta_ced                0   1
bits    exp_devsta_nfed               1   1
bits    exp_devsta_fed                2   1
bits    exp_devsta_urd                3   1
bits    exp_devsta_auxpd              4   1
bits    exp_devsta_trpnd              5   1

bits    exp_lnkcap_sls                0   4
bits    exp_lnkcap_mlw                4   6
bits    exp_lnkcap_aspms             10   2
bits    exp_lnkcap_l0sel             12   3
bits    exp_lnkcap_l1el              15   3
bits    exp_lnkcap_clkpm             18   1
bits    exp_lnkcap_sderc             19   1
bits    exp_lnkcap_dlllarc           20   1
bits    exp_lnkcap_lbnc              21   1
bits    exp_lnkcap_pn                24   8

const   exp_lnkcap_sls_2_5gb 0x00000001
const   exp_lnkcap_sls_5_0gb 0x00000002
const   exp_lnkcap_sls_8_0gb 0x00000003
const   exp_lnkcap_sls_16_0gb 0x00000004
const   exp_lnkcap_sls_32_0gb 0x00000005
const   exp_lnkcap_sls_64_0gb 0x00000006

bits    exp_lnkctl_aspmc              0   2
bits    exp_lnkctl_rcb                3   1
bits    exp_lnkctl_ld                 4   1
bits    exp_lnkctl_rl                 5   1
bits    exp_lnkctl_ccc                6   1
bits    exp_lnkctl_es                 7   1
bits    exp_lnkctl_clkreq_en          8   1
bits    exp_lnkctl_hawd               9   1
bits    exp_lnkctl_lbmie             10   1
bits    exp_lnkctl_labie             11   1

bits    exp_lnksta_cls                0   4
bits    exp_lnksta_nlw                4   6
bits    exp_lnksta_lt                11   1
bits    exp_lnksta_slc               12   1
bits    exp_lnksta_dlllat            13   1
bits    exp_lnksta_lbms              14   1
bits    exp_lnksta_labs              15   1

const   exp_lnksta_nlw_shift          4

bits    exp_devcap2_comp_tmout_dis    4   1
bits    exp_devcap2_ari               5   1
bits    exp_devcap2_atomic_route      6   1
bits    exp_devcap2_atomic_comp32     7   1
bits    exp_devcap2_atomic_comp64     8   1
bits    exp_devcap2_atomic_comp128    9   1
bits    exp_devcap2_ltr              11   1
bits    exp_devcap2_tph_comp         12   2
bits    exp_devcap2_obff             18   2
bits    exp_devcap2_ee_prefix        21   1
bits    exp_devcap2_ee_prefix_max    22   2

bits    exp_devctl2_comp_timeout      0   4
bits    exp_devctl2_comp_tmout_dis    4   1
bits    exp_devctl2_ari               5   1
bits    exp_devctl2_atomic_req        6   1
bits    exp_devctl2_atomic_egress     7   1
bits    exp_devctl2_ido_req_en        8   1
bits    exp_devctl2_ido_cmp_en        9   1
bits    exp_devctl2_ltr_en           10   1

bits    exp_lnkcap2_sls               1   7
bits    exp_lnkcap2_crosslink         8   1
bits    exp_lnkctl2_tls               0   4
bits    exp_lnkctl2_enter_comp        4   1
bits    exp_lnkctl2_hasd              5   1
bits    exp_lnkctl2_tx_margin         7   3
bits    exp_lnksta2_flit             10   1

# ---- MSI-X, capability id 0x11 ----

packet  msix                    12
field   msix   id                              0   1
field   msix   next                            1   1
field   msix   flags                           2   2
field   msix   table                           4   4
field   msix   pba                             8   4

const   cap_msix_sizeof              12

bits    msix_qsize                    0  11
bits    msix_maskall                 14   1
bits    msix_enable                  15   1
bits    msix_table_bir                0   3
bits    msix_table_offset             3  29
bits    msix_pba_bir                  0   3
bits    msix_pba_offset               3  29

# ---- One MSI-X table entry, in the memory a BAR maps ----

packet  msixe                   16
field   msixe  lower_addr                      0   4
field   msixe  upper_addr                      4   4
field   msixe  data                            8   4
field   msixe  vector_ctrl                    12   4

const   msix_entry_size              16

bits    msixe_ctrl_maskbit            0   1
bits    msixe_ctrl_st                16  16

# ---- The extended capability header, at 0x100 and above ----
#
# PCI_EXT_CAP_NEXT masks the shifted value with 0xffc rather than 0xfff, so
# the next pointer is not a plain twelve bit field and takes the header's mask
# verbatim instead of a bits line that would widen it. Id and version are
# plain fields and get both forms.

packet  extcap                   4
field   extcap header                          0   4

bits    ext_cap_id                    0  16
bits    ext_cap_ver                  16   4

const   ext_cap_id_mask          0xffff
const   ext_cap_ver_shift            16
const   ext_cap_ver_mask            0xf
const   ext_cap_next_shift           20
const   ext_cap_next_mask         0xffc

const   ext_cap_id_err             0x01
const   ext_cap_id_vndr            0x0b
const   ext_cap_id_ari             0x0e
const   ext_cap_id_ats             0x0f
const   ext_cap_id_pri             0x13
const   ext_cap_id_ltr             0x18
const   ext_cap_id_rebar           0x15
const   ext_cap_id_pasid           0x1b
const   ext_cap_id_dvsec           0x23
const   ext_cap_id_vf_rebar        0x24
const   ext_cap_id_max             0x31

# ---- Resizable BAR, extended capability id 0x15 ----
#
# Wanted and not written down: the stride from one resizable BAR's CAP and
# CTRL pair to the next. It is in drivers/pci/pci.c, in the loop
# pci_rebar_find_pos walks, and that file is not on disk. So this describes
# one entry and says nothing about where a second one would sit.

packet  rebar                   12
field   rebar  header                          0   4
field   rebar  cap                             4   4
field   rebar  ctrl                            8   4

bits    rebar_cap_sizes               4  28
bits    rebar_ctrl_bar_idx            0   3
bits    rebar_ctrl_nbar               5   3
bits    rebar_ctrl_bar_size           8   5

const   rebar_ctrl_nbar_shift         5
const   rebar_ctrl_bar_shift          8
