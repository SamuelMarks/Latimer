# gfx942 as a list of blocks, the way amdgpu_discovery_set_ip_blocks reads one
# off the discovery table. The versions are the cases that file switches on;
# the register bases are the layout of navi10_ip_offset.h, which is the only
# one in the tree that the absolute constants in amdgpu_discovery.c and nvd.h
# agree with, and the model publishes it through its own discovery table.

isa     reg
format  asic
source  linux-navi10_ip_offset.h+amdgpu_discovery.c@7d0a66e4bb9081d75c82ec4957c50034cb0ea449

asic    gfx942

block   gc     gc_hwid        9   4   3 gfx_v9_4_3.c       0x00001260 0x0000a000 0x00000000 0x00000000 0x00000000 0x00000000
block   gmc    mmhub_hwid     1   8   0 mmhub_v1_8.c       0x0001a000 0x00000000 0x00000000 0x00000000 0x00000000 0x00000000
block   ih     osssys_hwid    4   4   2 vega20_ih.c        0x000010a0 0x00000000 0x00000000 0x00000000 0x00000000 0x00000000
block   nbio   nbif_hwid      7   9   0 nbio_v7_9.c        0x00000000 0x00000014 0x00000d20 0x00010400 0x00000000 0x00000000
block   mp0    mp0_hwid      13   0   6 psp_v13_0.c        0x00016000 0x00000000 0x00000000 0x00000000 0x00000000 0x00000000
block   mp1    mp1_hwid      13   0   6 smu_v13_0_6_ppt.c  0x00016000 0x00000000 0x00000000 0x00000000 0x00000000 0x00000000
block   smuio  smuio_hwid    13   0   3 smuio_v13_0_3.c    0x00016800 0x00016a00 0x00000000 0x00000000 0x00000000 0x00000000
block   hdp    hdp_hwid       4   4   2 hdp_v4_0.c         0x00000f20 0x00000000 0x00000000 0x00000000 0x00000000 0x00000000
block   athub  athub_hwid     1   8   0 athub_v1_0.c       0x00000c00 0x00000000 0x00000000 0x00000000 0x00000000 0x00000000
block   sdma0  sdma0_hwid     4   4   2 sdma_v4_4_2.c      0x00001260 0x0000a000 0x00000000 0x00000000 0x00000000 0x00000000
