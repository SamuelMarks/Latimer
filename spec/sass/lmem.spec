# Where a kernel's local frame size is written in the cubin.
#
# Derived by compiling one kernel per declared .local size through the
# installed driver and reading which attribute moved, differenced against a
# control with no .local at all. obj/lmem/gen.py is the probe generator and
# obj/lmem/nvinfo.py walks the section.
#
# A .nv.info record is one byte of format, one byte of attribute, then a
# 16-bit field. Format 4 makes that field a payload length in bytes and the
# payload follows; formats 1 to 3 put the value in the field itself. Both
# attributes below are format 4 with an eight byte payload, two 32-bit words,
# the index of the kernel's symbol in .symtab then the size in bytes.
#
# frame is what the kernel's own prologue subtracts from the stack pointer.
# stack is the whole call tree, so an entry that calls nothing carries the
# same number twice and an entry with a callee carries the sum. Only stack
# sizes the slab a lane needs. Both are present at zero when a kernel has no
# local memory, so a missing attribute is a malformed cubin rather than an
# empty frame.
#
# Neither is recoverable from the instruction stream. Register spilling
# grows the frame with no .local anywhere in the PTX, so a front end that
# counted declarations would undercount and address outside the slab.

isa     sass
format  nvinfo
source  probed-driver-sm89

attr 0x11 sym 0 val 4 -> frame
attr 0x12 sym 0 val 4 -> stack
