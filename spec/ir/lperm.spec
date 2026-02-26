# Which lane a lane reads. The declared permutations lperm is defined over.
#
# A cross-lane read whose source lane is a function of the reading lane is
# not a shuffle. shuffle takes the lane it wants as a value, so a rule
# using it would have to compute that value out of the lane number, and
# there is nothing in a lowering rule that can. The function is a property
# of the control code the instruction carries, so it is declared here and
# queried, the way spec/ir/matrix.spec declares where an element sits.
#
# A row is the whole of a permutation. Seven numbers say, for a lane l and
# a parameter p the instruction carries, which lane l reads:
#
#   r = l % g          the index inside the group
#   b = l - r          the group the lane is in
#
#   q = (p >> (w * r)) & ((1 << w) - 1)      when w is not nought
#   q = s * r + k + kp * p                   otherwise, then
#   q = q ^ p                                when xp is one
#
# and the lane read is b + q. bnd says what a q outside the group means.
# grp is out of range, which is the invalid case and takes the fallback.
# wrap brings q back inside by the group width. wave lets q leave the
# group and is out of range only past the ends of the wave, which is the
# broadcast of one group into the next.
#
# So w is the whole of the difference between the two shapes a permutation
# takes. A pick reads an index per lane out of the parameter, which is
# what a full permute of a small group has to be, and everything else is
# one line of arithmetic on the lane number.
#
# quad and sel8 are the picks. AMD writes the first as pix[n].srca =
# pix[(n & 0x3c) + dpp_cntl[n%4*2+1 : n%4*2]].srca, which is a two-bit
# index a lane inside a group of four, and the second as eight three-bit
# lane selects, which is the same thing a group of eight wide. cdna3-isa
# 13.3.9 and rdna2-isa 13.3.10.
#
# rowmir and halfmir are the one place the documents and the prose around
# them disagree. cdna3-isa 13.3.9 and rdna2-isa 13.3.9 both write mirror
# as pix[15-(n&f)].srca, with no group base, which would have every lane
# in a wave read one of the first sixteen. rdna4-isa 7.9.1 says DPP16
# selects one input within groups of 16 lanes and defines out of range as
# leaving that group, and the same tables write row_share's base out in
# full as (n & 0xfffffff0) + count. So the omission is the error and the
# mirror is inside the row, which is what these rows say. Neither reading
# has been put to an AMD card here.
#
# The wave-wide rows are shifts by one over the whole of a wave 64 and
# only exist where a wave is 64. bcast15 and bcast31 read the last lane
# of the group below, which is why their bound is the wave and not the
# group: q is -1 and the lane it reaches is in another group by
# construction. In a wave 32 bcast31 has one group and reaches nothing,
# which is the answer rather than a hole, and neither is encodable on a
# target whose wave can be 32.

isa     ir
format  lperm
source  rdna4-isa

#           g   w   s   k  kp  xp  bnd
perm quad     4   2   0   0   0   0  grp
perm sel8     8   3   0   0   0   0  grp
perm rowshl  16   0   1   0   1   0  grp
perm rowshr  16   0   1   0  -1   0  grp
perm rowror  16   0   1   0  -1   0  wrap
perm rowmir  16   0  -1  15   0   0  grp
perm hlfmir   8   0  -1   7   0   0  grp
perm rowshar 16   0   0   0   1   0  grp
perm rowxmsk 16   0   1   0   0   1  grp
perm wvshl   64   0   1   1   0   0  grp
perm wvrol   64   0   1   1   0   0  wrap
perm wvshr   64   0   1  -1   0   0  grp
perm wvror   64   0   1  -1   0   0  wrap
perm bcast15 16   0   0  -1   0   0  wave
perm bcast31 32   0   0  -1   0   0  wave
