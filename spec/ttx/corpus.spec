# Tensix corpus. What ttas assembles so tscan has real Tensix to lower.
#
# A Tensix kernel is not one binary. The coprocessor fetches nothing; five
# RISC-V cores push 32-bit words into its instruction FIFOs, and the words
# reach a RISC-V object as immediates inside the TTI_* macros. So there is no
# section to point a loader at and no file on any disk holding a Tensix
# instruction stream.
#
# The unit that is a kernel here is one tt-llk header. Each one issues a fixed
# sequence of Tensix instructions in source order, which is what an LLK caller
# gets, and the whole stack is built on these. tcorpus.sh reads the TTI_* call
# sites out of a header, evaluates every operand with the host C++ compiler so
# p_stall::STALL_CFG is the number Tenstorrent's own header says it is, writes
# the result as .tts and hands that to ttas.
#
# The count is static, so a macro inside a loop appears once, and a header
# carrying two arms of a preprocessor conditional contributes both. Same
# convention as tests/tcover.sh, and for the same reason.
#
# ttas has a table for Wormhole B0 and not yet for Blackhole, so the corpus is
# Wormhole B0. Nothing here is assembled by hand.
#
# Operands that are a function parameter or a template argument are not a
# number at any one call site, and those call sites are left out rather than
# invented. The run says how many.

isa     ttx
format  corpus
arch    wormhole
source  tt-llk@36b092e8e195f706a081e1be92e2fd75e98e50b4+ttas@a59ac08

tree tt_llk_wormhole_b0  common/inc/sfpu/*.h
tree tt_llk_wormhole_b0  llk_lib/*.h
tree tt_llk_wormhole_b0  llk_lib/experimental/*.h
tree tt_llk_wormhole_b0  common/inc/*.h
