# PTX base opcodes.

isa     ptx
format  base
source  ptx-isa-8.0

insn add            class arith
insn sub            class arith
insn mul            class arith
insn mad            class arith
insn div            class arith
insn rem            class arith
insn abs            class arith
insn neg            class arith
insn min            class arith
insn max            class arith
insn fma            class arith
insn sqrt           class arith
insn rcp            class arith
insn lg2            class arith
insn ex2            class arith
insn sin            class arith
insn cos            class arith
insn popc           class arith
insn clz            class arith
insn brev           class arith
insn vote           class misc
insn shfl           class misc
insn redux          class misc
insn and            class arith
insn or             class arith
insn xor            class arith
insn not            class arith
insn shl            class arith
insn shr            class arith

insn mov            class move

insn cvt            class cvt
insn cvta           class cvt

insn setp           class cmp

insn selp           class sel

insn ld             class load
insn st             class store

insn bra            class ctrl   is branch uncond
insn call           class ctrl   is branch
insn ret            class ctrl   is branch exit
insn exit           class ctrl   is branch exit
insn trap           class ctrl   is branch exit

insn atom           class misc
insn bar            class misc
insn membar         class misc
insn fence          class misc
