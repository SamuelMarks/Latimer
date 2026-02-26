# gfx1100 as a list of blocks, the way amdgpu_discovery_set_ip_blocks reads one
# off the discovery table. The versions are the cases that file switches on;
# the register bases are the layout of navi10_ip_offset.h, which is the only
# one in the tree that the absolute constants in amdgpu_discovery.c and nvd.h
# agree with, and the model publishes it through its own discovery table.

isa     reg
format  asic
source  linux-navi10_ip_offset.h+amdgpu_discovery.c@7d0a66e4bb9081d75c82ec4957c50034cb0ea449

asic    gfx1100

block   gc     gc_hwid       11   0   0 gfx_v11_0.c        0x00001260 0x0000a000 0x00000000 0x00000000 0x00000000 0x00000000
block   gmc    mmhub_hwid     3   0   0 mmhub_v3_0.c       0x0001a000 0x00000000 0x00000000 0x00000000 0x00000000 0x00000000
block   ih     osssys_hwid    6   0   0 ih_v6_0.c          0x000010a0 0x00000000 0x00000000 0x00000000 0x00000000 0x00000000
block   nbio   nbif_hwid      4   3   0 nbio_v4_3.c        0x00000000 0x00000014 0x00000d20 0x00010400 0x00000000 0x00000000
block   mp0    mp0_hwid      13   0   0 psp_v13_0.c        0x00016000 0x00000000 0x00000000 0x00000000 0x00000000 0x00000000
block   mp1    mp1_hwid      13   0   0 smu_v13_0.c        0x00016000 0x00000000 0x00000000 0x00000000 0x00000000 0x00000000
block   smuio  smuio_hwid    13   0   6 smuio_v13_0_6.c    0x00016800 0x00016a00 0x00000000 0x00000000 0x00000000 0x00000000
block   hdp    hdp_hwid       6   0   0 hdp_v6_0.c         0x00000f20 0x00000000 0x00000000 0x00000000 0x00000000 0x00000000
block   athub  athub_hwid     3   0   0 athub_v3_0.c       0x00000c00 0x00000000 0x00000000 0x00000000 0x00000000 0x00000000
block   sdma0  sdma0_hwid     6   0   0 sdma_v6_0.c        0x00001260 0x0000a000 0x00000000 0x00000000 0x00000000 0x00000000
