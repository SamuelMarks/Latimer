# What an EVEX disp8 is multiplied by. The scale factor N of every tuple type.
#
# An EVEX instruction with a disp8 does not mean that byte. It means that byte
# times N, where N is fixed by the tuple type the instruction belongs to, the
# vector length, and whether EVEX.b is asking for a broadcast. Get N wrong and
# the instruction still assembles, still disassembles, and reads the wrong
# address, which is the whole reason this is a table rather than a guess.
#
# intel-sdm 2.7.5 states it in two tables. Table 2-34 is the tuple types
# EVEX.b affects, which is Full and Half and nothing else. Table 2-35 is
# everything else, and for those EVEX.b must be nought or the instruction is
# #UD. Both tables are transcribed here whole.
#
# A row is
#
#   tup NAME W B N128 N256 N512
#
# W and B are 0, 1 or x, where x is either. N is 0 where the SDM prints NA,
# meaning the tuple type is not defined at that vector length, and asking for
# one is a refusal rather than a value.
#
# Every tuple type in table 2-35 states B as 0 rather than x, because the SDM
# says of them that EVEX.b must be nought or the instruction is #UD. So a
# memory operand asking for a broadcast on one of those finds no row and is
# refused, which is the table doing the refusing rather than a rule beside it.
# A register to register operand never reads this table at all, which is why
# embedded rounding, which is also EVEX.b, is not caught by that.
#
# The SDM writes Tuple1 Scalar and Tuple1 Fixed as single tuple types whose
# row is picked by an input element size the encoding never carries. An
# encoder cannot read a size that is not in the bytes, so the sizes that W
# does not distinguish become tuple types of their own: t1s8 and t1s16 for
# the byte and word forms of Tuple1 Scalar, t1f32 and t1f64 for the two
# forms of Tuple1 Fixed, whose whole point is that W does not choose between
# them. t1s keeps W, because there W does choose.
#
# full16 and half16 are the same split for a sixteen bit element, and they
# are the one part of this file table 2-34 does not state. That table has a
# row for a dword input and a row for a qword input and no third row, and the
# prose above it says in as many words that EVEX.b is supported for element
# sizes which are either dword or qword. AVX512-FP16 arrived after that was
# written: VADDPH's own page gives its tuple type as Full, it broadcasts a
# sixteen bit element, and nothing in the EVEX chapter says what N is. The
# rule that settles it is in volume 1 rather than volume 2. intel-sdm 15.6.5
# states the principle the whole of table 2-34 is an instance of, that the
# number of low address bits which can be compressed is the width in bytes of
# the data element, so N is 2 for a broadcast fp16 element. llvm-mc agrees,
# and the assay holds these four rows to that.

isa     x86
format  tuple
source  intel-sdm-2.7.5-tables-2-34-and-2-35-and-1-15.6.5

# ---- Table 2-34, the tuple types embedded broadcast reaches ----

tup full       0 0   16  32  64
tup full       0 1    4   4   4
tup full       1 0   16  32  64
tup full       1 1    8   8   8
tup half       0 0    8  16  32
tup half       0 1    4   4   4
tup full16     0 0   16  32  64
tup full16     0 1    2   2   2
tup half16     0 0    8  16  32
tup half16     0 1    2   2   2

# ---- Table 2-35, the tuple types it does not ----

tup fullmem    x 0   16  32  64
tup t1s8       x 0    1   1   1
tup t1s16      x 0    2   2   2
tup t1s        0 0    4   4   4
tup t1s        1 0    8   8   8
tup t1f32      x 0    4   4   4
tup t1f64      x 0    8   8   8
tup t2         0 0    8   8   8
tup t2         1 0    0  16  16
tup t4         0 0    0  16  16
tup t4         1 0    0   0  32
tup t8         0 0    0   0  32
tup halfmem    x 0    8  16  32
tup quartmem   x 0    4   8  16
tup eighthmem  x 0    2   4   8
tup mem128     x 0   16  16  16
tup movddup    x 0    8  32  64
