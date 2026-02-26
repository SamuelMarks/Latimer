# The three sections the driver will not load a cubin without.
#
# Found by emptying one section at a time in a cubin the driver had
# already accepted and reloading it. These three refuse; .debug_frame,
# .nv.info at module level, .nv.callgraph and .rel.debug_frame do not.
# All three are byte identical across kernels, so they belong to the
# toolkit rather than to any kernel, and are carried verbatim.

isa     nv
format  notes
source  probed-driver-sm89

note .note.nv.tkinfo type 0x7 flags 0x2000000 info 0x0 align 1
  0c000000b3000000d00700004e564944494120436f7270007e00000000000000
  140000001e0000004d0000007d000000696e2d6d656d6f72792d454c462d696d
  616765006e764a495420415049004375646120636f6d70696c6174696f6e2074
  6f6f6c732c2072656c656173652031322e362c205631322e362e363500427569
  6c642073797374656d206d75737420646566696e6520544f4f4c535f56455253
  494f4e5f455854454e444544004a49542041504920436f6d6d616e64204c696e
  65204f7074696f6e73000a

note .note.nv.cuver type 0x7 flags 0x1000040 info 0x7 align 1
  0c0000000c000000e80300004e564944494120436f7270000100590001000000
  01000000

note .nv.rel.action type 0x7000000b flags 0x0 info 0x0 align 8
  73000000000000000000001125000536
