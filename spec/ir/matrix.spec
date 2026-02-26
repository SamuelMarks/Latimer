# How a wave holds a matrix. The declared distribution matmul is defined over.
#
# A matrix product across a wave is not one number per lane. Each lane
# holds a slice of A, a slice of B and a slice of the accumulator, and
# which slice is a property of the shape rather than of the program. So
# it is declared here and queried, the way partitioned data is declared
# once and every program that touches it asks, rather than written into
# each host by hand.
#
# A shape row is the whole of it. Twelve numbers say where every element
# of A, B and D lives, so a host implements one loop that reads this and
# a new shape is a row rather than a change to seven back ends.
#
# The four numbers after a, b or d are one descriptor. Read them against
# a lane number l and an element number e, counting elements from the low
# end of the lane's first register:
#
#   inner  = l % dl
#   outer  = l / dl
#   first  = inner
#   second = cb * (e / eb) + cg * outer + (e % eb)
#
# For A the pair is (row, k) and for B it is (column, k). For D it is
# (column, row), which is the transposition the accumulator layout has
# and the reason it needs cb where A and B do not.
#
# That is AMD's own two formulae rewritten once. cdna3-isa 7.1.4.1 places
# A[b,i,k] in item k % K_L of lane i + M * (b + B * (k / K_L)), where K_L
# is K / (64 / (M * B)), so eb and cg are both K_L and cb is nought.
# 7.1.4.2 places D[b,i,j] in item (i % H) + H * (i / (H * M_I) + G * (b /
# B_I)) on lane j + N * ((i / H) % M_I + M_I * (b % B_I)), where H is 4
# for everything here, so eb and cg are 4 and cb is 4 * M_I.
#
# Only the one-block case is here, so every b term above is nought.
# The multi-block forms put several independent products in one
# instruction and give a lane elements of more than one of them, which
# the descriptor cannot say, so they are absent rather than approximated.
#
# An item is not a register. cdna3-isa 7.1.4 packs them little-endian, so
# a 16-bit element is half a register with the odd ones in bits 31:16,
# and four 8-bit elements share one. eb is the element count per lane and
# nothing else says it. It used to be derived as m * k / w, which assumes
# the wave partitions the matrix and is wrong for a shape that replicates.
#
# A lane's slice of A is one IR value where it fits in one and a run of
# them where it does not, the first named by the operand and the length
# read back out of eb and the element width. The packing does not change
# at a value boundary: element e sits at bit e * width of the run read
# little-endian, so a run of one is the old rule unaltered.
#
# Every shape here is one the MI300 document lists. gfx90a spells four of
# them differently and llvm-mc gives them the same opcodes, so the guest
# rules point two mnemonics at one row. The gfx90a-only shapes, the older
# two-item bf16 forms among them, are not here because no document on
# this disk states their layout, and they refuse by name until one does.
#
# gfx1100's WMMA is here as six rows rather than three, because the wave
# width changes the layout and a shape declares its wave. rdna3-isa 7.9
# states where every element of a fragment sits, in a figure rather than in
# a formula, and AMD's matrix instruction calculator states it again as a
# table; the two agree everywhere they overlap and the rows below were
# differenced against the second over 10752 cells with nothing disagreeing.
#
# cg at nought is the new thing and it means a lane group holds the whole
# of k rather than a slice of it. That is what replication is: lanes 16-31
# hold the same A and B as lanes 0-15, and in a wave of sixty-four so do
# 32-63. No row above this one replicates, so no row above it has a cg of
# nought.
#
# Three of the six opcodes are absent and each for its own reason.
# v_wmma_f16_16x16x16_f16 and v_wmma_bf16_16x16x16_bf16 accumulate at
# sixteen bits into the low half of a register an element, and the
# accumulator here is a whole register an element, so they refuse at
# matacc. v_wmma_i32_16x16x16_iu4 multiplies at four bits and the IR's
# narrowest type is eight, which is mattype.
#
# An mma.sync fragment cannot be a row at all, and that is about dl rather
# than about a document. ptx-isa-full 9.7.14.5 gives the mapping for every
# shape and each of them builds one index out of laneid >> 2 and the other
# out of laneid % 4. Here first is l % dl, the low bits of the lane, and
# there is no dl for which l % dl is l >> 2. On the m16n8k shapes first also
# moves with the element index, gaining eight for the second half of the
# rows, and no term in the descriptor lets an element index reach first at
# all. A descriptor that could state both vendors would be a list of digits
# over l and e with a coefficient into each index, which is a wider thing
# than these four numbers and not a widening of them.

isa     ir
format  matrix
source  cdna3-isa+rdna3-isa+amd-matcalc

shape m16n16k4f32   w 64 m 16 n 16 k 4  ta f32  tb f32  tc f32  a 16 1 1 0  b 16 1 1 0  d 16 4 4 16
shape m32n32k2f32   w 64 m 32 n 32 k 2  ta f32  tb f32  tc f32  a 32 1 1 0  b 32 1 1 0  d 32 4 4 8

shape m16n16k16f16  w 64 m 16 n 16 k 16 ta f16  tb f16  tc f32  a 16 4 4 0  b 16 4 4 0  d 16 4 4 16
shape m32n32k8f16   w 64 m 32 n 32 k 8  ta f16  tb f16  tc f32  a 32 4 4 0  b 32 4 4 0  d 32 4 4 8

shape m16n16k16bf16 w 64 m 16 n 16 k 16 ta bf16 tb bf16 tc f32  a 16 4 4 0  b 16 4 4 0  d 16 4 4 16
shape m32n32k8bf16  w 64 m 32 n 32 k 8  ta bf16 tb bf16 tc f32  a 32 4 4 0  b 32 4 4 0  d 32 4 4 8

shape m16n16k32i8   w 64 m 16 n 16 k 32 ta i8   tb i8   tc i32  a 16 8 8 0  b 16 8 8 0  d 16 4 4 16
shape m32n32k16i8   w 64 m 32 n 32 k 16 ta i8   tb i8   tc i32  a 32 8 8 0  b 32 8 8 0  d 32 4 4 8

shape m16n16k16i8   w 64 m 16 n 16 k 16 ta i8   tb i8   tc i32  a 16 4 4 0  b 16 4 4 0  d 16 4 4 16
shape m32n32k8i8    w 64 m 32 n 32 k 8  ta i8   tb i8   tc i32  a 32 4 4 0  b 32 4 4 0  d 32 4 4 8

shape m16n16k16f16r32  w 32 m 16 n 16 k 16 ta f16  tb f16  tc f32  a 16 16 0 0  b 16 16 0 0  d 16 1 1 2
shape m16n16k16f16r64  w 64 m 16 n 16 k 16 ta f16  tb f16  tc f32  a 16 16 0 0  b 16 16 0 0  d 16 1 1 4

shape m16n16k16bf16r32 w 32 m 16 n 16 k 16 ta bf16 tb bf16 tc f32  a 16 16 0 0  b 16 16 0 0  d 16 1 1 2
shape m16n16k16bf16r64 w 64 m 16 n 16 k 16 ta bf16 tb bf16 tc f32  a 16 16 0 0  b 16 16 0 0  d 16 1 1 4

shape m16n16k16i8r32   w 32 m 16 n 16 k 16 ta i8   tb i8   tc i32  a 16 16 0 0  b 16 16 0 0  d 16 1 1 2
shape m16n16k16i8r64   w 64 m 16 n 16 k 16 ta i8   tb i8   tc i32  a 16 16 0 0  b 16 16 0 0  d 16 1 1 4
