# S2R indices to Lingua special registers.
#
# The indices are NAK's, from src/nouveau/compiler/nak_private.h. Block and
# grid dimensions do not appear here because SASS does not read them with
# S2R; they sit in the constant bank and reach the IR through the kernel
# descriptor.
#
# 0x39 is not here and is not missing. NAK calls it NAK_SV_LANEMASK_LT, and
# the driver agrees: mov.u32 %r, %lanemask_lt through cuLinkComplete comes
# back as one s2r asking for that index and nothing else. The IR has no word
# for a lane mask and wants none, since the mask of the lanes below this one
# is one shifted left by sreg lane, less one, which is what
# spec/gcn/lower.spec already builds v_mbcnt out of. So it is a lowering
# rather than a row and it sits in src/fe/sass/lt_slow.c beside the rest of
# s2r. Moa's one instance is anded with the ballot a voteu further up
# produced and then counted, which is a lane's rank among the active lanes
# of an aggregated atomic.

isa     sass
format  sregs
source  nak-mesa-90320e129e94e2dd68868db068c7625f4054e547

sreg    0x00  -> lane
sreg    0x21  -> lid.x
sreg    0x22  -> lid.y
sreg    0x23  -> lid.z
sreg    0x25  -> gid.x
sreg    0x26  -> gid.y
sreg    0x27  -> gid.z
