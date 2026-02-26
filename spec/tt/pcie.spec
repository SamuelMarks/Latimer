# The PCI Express tile of a Tenstorrent ASIC, as the tt-isa documentation
# describes it. Facts about silicon, not a declaration: every number below is
# read out of WormholeB0/PCIExpressTile/README.md and TLBs.md, or out of
# BlackholeA0/PCIExpressTile/README.md and HostToDeviceTLBs.md, and what this
# tree chooses to present is spec/pci/ttdev.spec instead.
#
# The shape does not match a GPU's and the difference is the point. There is no
# command processor draining a ring. A BAR is a window onto the address space of
# a tile on the NoC, and which tile it reaches is programmed through an array
# that lives inside BAR 0 itself. So the aperture is not a fixed register file
# the way an amdgpu BAR is: it is 186 or 210 windows whose targets move under
# software's hand, and the PCI Express tile owns the array that moves them.

isa     tt
format  pkt
source  tt-isa-documentation@9600a914b59e03ed4a8701aa22aba145a58ead6f

# ---- Wormhole B0, the apertures ----
#
# PCI Express 4.0 x16. Bar 0 is 512 MiB, bar 2 is 1 MiB and bar 4 is 32 MiB,
# and the kernel driver programs the inbound iATU so bar 4 aliases the top
# 32 MiB of bar 0. Bar 4 therefore reaches no address bar 0 does not, and it
# exists for hosts that cannot place the whole of bar 0.

const   wh_bar0_bytes         0x20000000
const   wh_bar2_bytes           0x100000
const   wh_bar4_bytes          0x2000000
const   wh_bar4_alias         0x1E000000

# ---- Wormhole B0, inside bar 0 ----
#
# The 186 TLB windows occupy the low 496 MiB, then 12 MiB is reserved, then the
# window configuration array, then the two NIUs, then the ARC window.

const   wh_tlb_span           0x1F000000
const   wh_cfg_at             0x1FC00000
const   wh_cfg_bytes              0x5D0
const   wh_niu0_at            0x1FD20000
const   wh_niu1_at            0x1FDA0000
const   wh_niu_bytes              0x1000
const   wh_arc_at             0x1FE00000
const   wh_arc_bytes            0x200000

# ---- Wormhole B0, the three classes of TLB window ----
#
# 156 of 1 MiB, then 10 of 2 MiB, then 20 of 16 MiB, in that order in both the
# aperture and the configuration array. The last 16 MiB window is the kernel
# driver's and software must leave it alone, which is a fact about who owns it
# rather than about what it decodes, so nothing below treats it differently.

const   wh_tlb_nwin                  186
const   wh_c1_n                      156
const   wh_c1_bytes             0x100000
const   wh_c2_n                       10
const   wh_c2_bytes             0x200000
const   wh_c3_n                       20
const   wh_c3_bytes            0x1000000

# ---- Wormhole B0, one window's 64 bits of configuration ----
#
# A target address inside a tile is 36 bits. The low bits come from the offset
# within the window, and the high N come from local_offset at bit 0, so N is 16
# for a 1 MiB window, 15 for a 2 MiB one and 12 for a 16 MiB one. Everything
# else sits above local_offset at a fixed distance, which is how the document
# states it, so the positions below are relative to N and the reader adds it.

const   wh_cfg_ent                     8
const   wh_addr_bits                  36
const   wh_c1_lo_n                    16
const   wh_c2_lo_n                    15
const   wh_c3_lo_n                    12
const   wh_tail_bits                  30

bits    wh_x_end                   0   6
bits    wh_y_end                   6   6
bits    wh_x_start                12   6
bits    wh_y_start                18   6
bits    wh_noc_sel                24   1
bits    wh_mcast                  25   1
bits    wh_order                  26   2
bits    wh_linked                 28   1
bits    wh_svc                    29   1

# ---- Wormhole B0, inside bar 2 ----
#
# Aligned 32-bit accesses only, which the document states as a caution to host
# software and which a model has to enforce, since a model that answers a wider
# access than the part does stops catching the sequence a driver really issues.

const   wh_dma_at                  0x000
const   wh_dma_bytes               0x200
const   wh_dmach_at                0x200
const   wh_dmach_bytes            0x1000
const   wh_dmach_n                     8
const   wh_iatu_at                0x1200
const   wh_iatu_bytes             0x2000
const   wh_bar2_gran                   4

# ---- Blackhole A0, the apertures ----
#
# PCI Express 5.0 x16. Bar 0 and bar 2 keep their Wormhole sizes and bar 4 grows
# from 32 MiB to 32 GiB, which is eight more TLB windows of 4 GiB each rather
# than an alias of anything. There is no inbound remapping: the iATU exists and
# is not configured to remap.

const   bh_bar0_bytes         0x20000000
const   bh_bar2_bytes           0x100000
const   bh_bar4_bytes         0x800000000

# ---- Blackhole A0, inside bar 0 ----
#
# 202 windows of 2 MiB occupy the low 404 MiB, then 104 MiB is reserved. The two
# NIU blocks are 8 KiB rather than Wormhole's 4 KiB and sit at different
# addresses. The 2 MiB at 0x1FE0_0000 is ARC on the PCIe 1 tile and reserved on
# the PCIe 0 tile; a p150 board wires the host to PCIe 0, so on the board this
# models that window reaches nothing and spec/pci/ttdev.spec says so.

const   bh_tlb_span           0x19400000
const   bh_cfg_at             0x1FC00000
const   bh_cfg_bytes               0xA58
const   bh_niu0_at            0x1FD04000
const   bh_niu1_at            0x1FD14000
const   bh_niu_bytes              0x2000
const   bh_arc_at             0x1FE00000
const   bh_arc_bytes            0x200000

# ---- Blackhole A0, the TLB windows ----
#
# 210 of them. Windows 0 to 31 are 2 MiB and carry an extra 32 bits of strided
# multicast configuration; 32 to 201 are 2 MiB and carry none, the last of those
# being the kernel driver's; 202 to 209 are 4 GiB and live in bar 4, not bar 0.

const   bh_tlb_nwin                  210
const   bh_c1_n                       32
const   bh_c1_bytes             0x200000
const   bh_c2_n                      170
const   bh_c2_bytes             0x200000
const   bh_c3_n                        8
const   bh_c3_bytes          0x100000000
const   bh_bar4_win                  202

# ---- Blackhole A0, one window's 96 bits of configuration ----
#
# Three 32-bit words per window, low then mid then high, and then the 32 strided
# words after all 210 of them. A target address is a full 64 bits here rather
# than Wormhole's 36, so local_offset is 43 bits for a 2 MiB window and 32 for a
# 4 GiB one. The tail is five bits longer than Wormhole's: a reserved bit sits
# between noc_sel and mcast, another above static_vc, and the static VC buddy
# and class bits the Wormhole tile does not expose finish it.

const   bh_cfg_ent                    12
const   bh_strd_ent                    4
const   bh_strd_n                     32
const   bh_addr_bits                  64
const   bh_c1_lo_n                    43
const   bh_c2_lo_n                    43
const   bh_c3_lo_n                    32
const   bh_tail_bits                  35

bits    bh_x_end                   0   6
bits    bh_y_end                   6   6
bits    bh_x_start                12   6
bits    bh_y_start                18   6
bits    bh_noc_sel                24   1
bits    bh_mcast                  26   1
bits    bh_order                  27   2
bits    bh_linked                 29   1
bits    bh_svc                    30   1
bits    bh_svc_buddy              32   1
bits    bh_svc_class              33   2

# ---- Blackhole A0, the strided word the first 32 windows carry ----

bits    bh_x_keep                  0   2
bits    bh_x_skip                  2   2
bits    bh_y_keep                  4   2
bits    bh_y_skip                  6   2
bits    bh_xexc_at                 8   5
bits    bh_yexc_at                13   4
bits    bh_xexc_dir               17   1
bits    bh_yexc_dir               18   1
bits    bh_exclude                19   1
bits    bh_exc_route              20   1
bits    bh_ndest                  21   8

# ---- The ordering modes a window may ask for ----
#
# Wormhole states three and Blackhole four. Counted writes is Blackhole only and
# the Wormhole document does not name a value 3, so a Wormhole window asking for
# it is asking for something the part does not describe.

const   tlb_ord_default                0
const   tlb_ord_strict                 1
const   tlb_ord_posted                 2
const   tlb_ord_counted                3
const   wh_ord_max                     2
const   bh_ord_max                     3
