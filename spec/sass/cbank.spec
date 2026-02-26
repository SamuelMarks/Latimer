# The driver's region of constant bank zero, below the kernel parameters.
#
# Derived by compiling one kernel per value through the installed driver and
# reading which offset it became, differenced against a control whose whole
# body is a bare ret. That control still loads 0x028, which is how the first
# entry was found, and a kernel whose only local operation is cvta.local is
# what separates 0x020 and 0x024 from it.
#
# zero is the one entry that is a decision rather than an observation. The
# global window base arrives as a uniform addend on a generic address, and a
# host address is already flat, so it contributes nothing.
#
# 0x018 is the base of the shared window, the sibling of the local one below
# and settled the same way. A kernel whose only shared operation is
# cvta.shared reads it, low word first, where cvta.local reads 0x020. smem is
# that base.
#
# 0x020 and 0x024 are the two words of the 64-bit base of the local window,
# low word first. lmem is the same base, so the second entry is that
# register's high word.
#
# 0x028 is not a pointer. Every prologue reads it into R1 with a 32-bit mov
# and subtracts the frame, so it is the top of the frame measured in the
# local window that 0x020 opens, and accesses land in (0x028 - stack, 0x028].
# stack is that size, spec/sass/lmem.spec says where the cubin writes it, and
# a lane's slab is exactly that many bytes, so the top of it sits at stack.
#
#   mov   R1, c[0][0x28]        R1 = stack
#   iadd3 R1, R1, -frame        R1 = stack - frame, the frame's own base
#   stl   [R1+off]              a byte offset into the lane's slab
#   iadd3 R4, R1, c[0][0x20]    and adding the base makes it generic
#   imad  R5, RZ, RZ, c[0][0x24]

isa     sass
format  cbank
source  probed-driver-sm89

cbank 0x000 -> lsz.x
cbank 0x004 -> lsz.y
cbank 0x008 -> lsz.z
cbank 0x00c -> gsz.x
cbank 0x010 -> gsz.y
cbank 0x014 -> gsz.z
cbank 0x018 -> smem
cbank 0x020 -> lmem
cbank 0x024 -> lmem
cbank 0x028 -> stack
cbank 0x118 -> zero
