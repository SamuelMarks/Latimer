# What the NVIDIA host may put in the strength and scope field of a global
# access, which is one four bit field at 80:77 from sm80 on.
#
# An access carries a strength and a scope and nothing else. Acquire, release
# and sequential consistency are separate instructions on this target, so an
# ordering that asks for one has no value in this field and is refused here
# rather than flattened onto a strength.
#
# NAK names five of the sixteen values, in sm70_encode.rs set_mem_order. The
# other eleven are unnamed and are not guessed. Constant, 0x4, is the read
# only cache rather than an ordering, so the IR ladder cannot ask for it and
# it is absent. One of the eleven has been seen: spec/sass/sm70p.spec records
# a probe reading 12 out of this field for ld.mmio.relaxed.sys.global. Nothing
# below rests on that, because mmio is not an ordering the IR ladder asks for.
#
# lane and wave sit below CTA, the smallest scope NVIDIA names, and cluster
# sits between CTA and GPU with no name of its own. None of the three can be
# encoded as itself, and each is given the narrowest value that contains it
# rather than refused. A wider scope costs coherence traffic; a narrower one
# is a wrong answer, and refusing outright would put every gfx942 access out
# of reach, since a bare load there reaches only the wave.
#
# Local and shared accesses are not here. They carry no strength field, NAK
# asserts their order is Strong(CTA), and 79:78 there is the offset stride.

isa     nv
format  nvacc
source  nak-mesa-90320e129e94e2dd68868db068c7625f4054e547

acc     weak      any       0x0
acc     relaxed   lane      0x5
acc     relaxed   wave      0x5
acc     relaxed   group     0x5
acc     relaxed   cluster   0x7
acc     relaxed   agent     0x7
acc     relaxed   system    0xa

# Every global atomic NAK builds is Strong(GPU) and it never builds a weak
# one, in from_nir.rs. An atomic the IR left weak is encoded as though it had
# asked for that, rather than dropping to an access no coherence point sees.

adflt   relaxed   agent
