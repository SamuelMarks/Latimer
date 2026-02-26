# SASS names for the two IR ladders. NAK's MemScope is three rungs, and the
# value between CTA and GPU is named SM in a commented-out arm that NAK never
# emits and gives no semantics for, so it is not mapped here.
#
# There is no ordering ladder on this guest. An access carries a strength and
# a scope and nothing else, and acquire and release are separate instructions,
# so the only ordering name below is the one a membar is given.

isa     sass
format  memmap
source  nak

scp     cta       group
scp     gpu       agent
scp     sys       system

ord     sc        sc

# A membar names a scope in NAK and this is the value for one that does not,
# read the way spec/ptx/mem.spec reads its own: the widest reach, so that the
# two halves of the default agree rather than pulling against each other.

fdflt   sc      system

# ---- What the strength and scope field is worth ----
#
# The other direction of the same subject. Above is what a name means; below is
# what an encoding means, so that a load carrying .STRONG.GPU reaches the IR as
# relaxed at agent scope rather than as weak at lane.
#
# NAK writes the field two ways and this file follows the split spec/sass/sm70.
# spec already encodes. Below sm80 there are two fields, ord at 80:79 holding
# the strength and sco at 78:77 holding the scope beside it; from sm80 on there
# is one four bit ladder at 80:77 and no sco at all. set_mem_order is both.
#
# A row is an address space, the ord value, the sco value, and the pair the two
# are worth. A space with no field at all takes any for both, and so does a row
# whose strength leaves the scope meaningless.
#
# What is not here refuses, and that is the point of the file rather than a gap
# in it. Reading an unnamed value as weak would hand the IR a wrong answer in
# the one direction that cannot be recovered later: a translation that claims
# less ordering than the guest asked for is right until two threads meet.
#
# So the SM scope NAK comments out, the eleven values of the sm80 ladder nobody
# names, and mmio at both widths are all absent. mmio is the awkward one and it
# is absent on purpose rather than for want of a source: the probe in spec/sass/
# sm70p.spec settles that 12 is mmio and that ld.mmio.relaxed.sys.global is what
# reaches it, so the strength and the scope are known. What is not known is a
# word for the rest of it. An mmio access has to be performed exactly once and
# may be neither merged nor elided, the IR has no way to say so, and reading it
# as an ordinary access at system scope would drop the half that matters.

# Below sm80 the strength is ord and the scope is sco beside it. Constant is the
# read only cache and Weak is the ordinary access, and neither states an
# ordering, so each is weak at lane and the scope written beside it is not read.
#                                     nak sm70_encode.rs set_mem_order

acc global  0   any   weak     lane     in sm70..sm75
acc global  1   any   weak     lane     in sm70..sm75
acc global  2   0     relaxed  group    in sm70..sm75
acc global  2   2     relaxed  agent    in sm70..sm75
acc global  2   3     relaxed  system   in sm70..sm75

# From sm80 the two collapse into one ladder and the five NAK names are the five
# rows. The driver reaches every one of them from PTX and reaches no other, over
# fifty one instruction kernels through its own JIT.
#                                     probe obj/nvx

acc global  0x0 any   weak     lane     in sm80..
acc global  0x4 any   weak     lane     in sm80..
acc global  0x5 any   relaxed  group    in sm80..
acc global  0x7 any   relaxed  agent    in sm80..
acc global  0xa any   relaxed  system   in sm80..

# Shared and local carry no field. NAK asserts the order of both is Strong(CTA)
# where the encoders for 0x984 and 0x983 would have written one, so that is what
# the row says. Local is a thread's own stack and nothing else can reach it, so
# the work-group is wider than the space needs and wider is only slower.
#                                     nak sm70_encode.rs OpLd OpSt

acc shared  any any   relaxed  group    in sm70..
acc local   any any   relaxed  group    in sm70..
