# The network on chip of a Tenstorrent ASIC. Level 2 for this vendor, because
# there is no command processor and no ring: what a host does is reach an
# individual tile across the NoC, and this is the layer that carries it.
#
# Every entry below records the source in effect where it was read, so a
# `source` line is not decoration and repeats through the file. The tile map
# comes from the diagram source the documentation renders its own layout from,
# which is executable rather than prose.

isa     tt
format  noc
source  tt-isa/Diagrams/Src/NoC.lua

# ---- The kinds of tile a coordinate can hold ----

kind    .  empty
kind    t  tensix
kind    d  dram
kind    e  eth
kind    p  pcie
kind    a  arc
kind    r  router
kind    s  security
kind    l  l2cpu

# ---- Wormhole B0, the grid ----
#
# 10 by 12, and rows run in NoC #0 order, so row 0 is the top and x increases
# rightwards. 80 Tensix, 18 DRAM, 16 Ethernet, one PCI Express, one ARC and
# four router-only tiles, which is what WormholeB0/README.md counts.

source  tt-isa/Diagrams/Src/NoC.lua:TileLabel
part    worm 10 12 36
row     worm deeeedeeee
row     worm dttttdtttt
row     worm rttttdtttt
row     worm pttttdtttt
row     worm rttttdtttt
row     worm dttttdtttt
row     worm deeeedeeee
row     worm dttttdtttt
row     worm rttttdtttt
row     worm rttttdtttt
row     worm attttdtttt
row     worm dttttdtttt

# ---- Blackhole A0, the grid ----
#
# 17 by 12. 140 Tensix, 24 DRAM, 14 Ethernet, two PCI Express, one ARC, one
# security and four L2CPU tiles, and 18 coordinates that hold a router and an
# NIU and nothing else.

source  tt-isa/Diagrams/Src/NoC.lua:TileLabel_BH
part    black 17 12 64
row     black d.p.....ad.p.....
row     black deeeeeee.deeeeeee
row     black dtttttttsdttttttt
row     black dtttttttldttttttt
row     black dttttttt.dttttttt
row     black dtttttttldttttttt
row     black dttttttt.dttttttt
row     black dtttttttldttttttt
row     black dttttttt.dttttttt
row     black dtttttttldttttttt
row     black dttttttt.dttttttt
row     black dttttttt.dttttttt

# ---- What a tile answers, and where its NIU sits in that ----
#
# The data region of every tile starts at zero. A tile kind with no niu line is
# one no document on this disk gives a base for, and a request for its NIU is
# refused rather than aimed at a guess: Blackhole states the DRAM tile's base
# as 0x????_????_FFB2_0000 and leaves the high half unwritten.

source  tt-isa/WormholeB0/TensixTile/BabyRISCV/README.md
tile    worm tensix 1499136
source  tt-isa/WormholeB0/EthernetTile/README.md
tile    worm eth 262144
source  tt-isa/WormholeB0/DRAMTile/README.md
tile    worm dram 0x80000000

source  tt-isa/BlackholeA0/TensixTile/BabyRISCV/README.md
tile    black tensix 1572864
source  tt-isa/BlackholeA0/EthernetTile/README.md
tile    black eth 524288
source  tt-isa/BlackholeA0/README.md
tile    black dram 0x100000000

source  tt-isa/WormholeB0/NoC/MemoryMap.md
niu     worm tensix 0x0
niu     worm eth 0x0
niu     worm dram 0xF
niu     worm arc 0xF
niu     worm pcie 0xF
niu     worm router 0xF

source  tt-isa/BlackholeA0/NoC/MemoryMap.md
niu     black tensix 0x0
niu     black eth 0x0
niu     black empty 0x0
niu     black arc 0xFFFFFFFF
niu     black pcie 0xFFFFFFFF
niu     black security 0xFFFFFFFF
niu     black l2cpu 0xFFFFFFFF

# ---- Where an NIU sits, and how much of it there is ----

source  tt-isa/WormholeB0/NoC/MemoryMap.md
const   niu0_at                 0xFFB20000
const   niu1_at                 0xFFB30000
const   wh_niu_span                 0x1000
const   wh_cmdbuf                    0x400
const   wh_ncmdbuf                       4

source  tt-isa/BlackholeA0/NoC/MemoryMap.md
const   bh_niu_span                 0x2000
const   bh_cmdbuf                    0x800
const   bh_ncmdbuf                       4

# ---- The flit, and what one request may carry ----
#
# One header flit and up to 256 data flits, so the largest single request is
# 256 times the flit. Four bytes is the only length allowed when either end is
# an MMIO address rather than L1.

source  tt-isa/WormholeB0/NoC/README.md
const   wh_flit                         32
const   wh_maxlen                     8192
const   wh_belen                        32

source  tt-isa/BlackholeA0/NoC/README.md
const   bh_flit                         64
const   bh_maxlen                    16384
const   bh_belen                        64

source  tt-isa/WormholeB0/NoC/Alignment.md
const   mmiolen                          4
const   wh_mmio_at                0xFF000000
const   algn_c4                          4
const   algn_c16                        16
const   algn_c32                        32
const   algn_da16                       16
const   algn_da32                       32

# ---- The request types, and the flags around them ----
#
# Wormhole and Blackhole agree on NOC_CTRL bits 0 to 17. Bit 31 is reserved on
# Wormhole and is the L1 accumulate enable on Blackhole, which a hardware bug
# makes unusable, so nothing here sets it.

source  tt-isa/WormholeB0/NoC/MemoryMap.md
const   noc_cmd_rd                       0
const   noc_cmd_at                       1
const   noc_cmd_wr                       2
const   noc_cmd_rsvd                     3

bits    noc_type                   0   2
bits    noc_wr_be                  2   1
bits    noc_wr_inl                 3   1
bits    noc_resp                   4   1
bits    noc_brcst                  5   1
bits    noc_linked                 6   1
bits    noc_vc_stat                7   1
bits    noc_path_rsv               8   1
bits    noc_drop_ack               9   1
bits    noc_svc_bud               13   1
bits    noc_svc_cls               14   2
bits    noc_brcst_xy              16   1
bits    noc_brcst_si              17   1
bits    noc_arb_pri               27   4

source  tt-isa/BlackholeA0/NoC/MemoryMap.md
bits    bh_l1_acc                 31   1

# ---- The virtual channel class bits, which hardware enforces ----

source  tt-isa/WormholeB0/NoC/README.md
const   vc_uni_a                        0
const   vc_uni_b                        1
const   vc_brcst                        2
const   vc_resp                         3

# ---- Wormhole B0, one target or return address ----
#
# NOC_TARG_ADDR_LO and NOC_TARG_ADDR_MID form 64 bits, the low 36 of which are
# the address inside the tile. A broadcast spends the coordinate half on the
# two corners of a rectangle instead of one pair.

source  tt-isa/WormholeB0/NoC/MemoryMap.md
bits    wh_uni_addr                0  36
bits    wh_uni_x                  36   6
bits    wh_uni_y                  42   6
bits    wh_bc_endx                36   6
bits    wh_bc_endy                42   6
bits    wh_bc_stx                 48   6
bits    wh_bc_sty                 54   6

# ---- Blackhole A0, one target or return address ----
#
# The address is a full 64 bits and lives in LO and MID, so the coordinates get
# a word of their own in HI and start at bit zero of it.

source  tt-isa/BlackholeA0/NoC/MemoryMap.md
bits    bh_uni_x                   0   6
bits    bh_uni_y                   6   6
bits    bh_bc_endx                 0   6
bits    bh_bc_endy                 6   6
bits    bh_bc_stx                 12   6
bits    bh_bc_sty                 18   6
