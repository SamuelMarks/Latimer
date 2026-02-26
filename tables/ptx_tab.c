/* Generated from spec/ptx/base.spec by gen/ltgen.ml. Do not edit. */
/* Go on then, edit it. It will be back next make gen. */

#include "lt_ptx.h"

const lt_pi_t lt_ptx_ins[] = {
    { "abs",       LT_PC_ARITH,   0u },
    { "add",       LT_PC_ARITH,   0u },
    { "and",       LT_PC_ARITH,   0u },
    { "atom",      LT_PC_MISC,    0u },
    { "bar",       LT_PC_MISC,    0u },
    { "bra",       LT_PC_CTRL,    LT_PF_BRANCH | LT_PF_UNCOND },
    { "brev",      LT_PC_ARITH,   0u },
    { "call",      LT_PC_CTRL,    LT_PF_BRANCH },
    { "clz",       LT_PC_ARITH,   0u },
    { "cos",       LT_PC_ARITH,   0u },
    { "cvt",       LT_PC_CVT,     0u },
    { "cvta",      LT_PC_CVT,     0u },
    { "div",       LT_PC_ARITH,   0u },
    { "ex2",       LT_PC_ARITH,   0u },
    { "exit",      LT_PC_CTRL,    LT_PF_BRANCH | LT_PF_EXIT },
    { "fence",     LT_PC_MISC,    0u },
    { "fma",       LT_PC_ARITH,   0u },
    { "ld",        LT_PC_LOAD,    0u },
    { "lg2",       LT_PC_ARITH,   0u },
    { "mad",       LT_PC_ARITH,   0u },
    { "max",       LT_PC_ARITH,   0u },
    { "membar",    LT_PC_MISC,    0u },
    { "min",       LT_PC_ARITH,   0u },
    { "mov",       LT_PC_MOVE,    0u },
    { "mul",       LT_PC_ARITH,   0u },
    { "neg",       LT_PC_ARITH,   0u },
    { "not",       LT_PC_ARITH,   0u },
    { "or",        LT_PC_ARITH,   0u },
    { "popc",      LT_PC_ARITH,   0u },
    { "rcp",       LT_PC_ARITH,   0u },
    { "redux",     LT_PC_MISC,    0u },
    { "rem",       LT_PC_ARITH,   0u },
    { "ret",       LT_PC_CTRL,    LT_PF_BRANCH | LT_PF_EXIT },
    { "selp",      LT_PC_SEL,     0u },
    { "setp",      LT_PC_CMP,     0u },
    { "shfl",      LT_PC_MISC,    0u },
    { "shl",       LT_PC_ARITH,   0u },
    { "shr",       LT_PC_ARITH,   0u },
    { "sin",       LT_PC_ARITH,   0u },
    { "sqrt",      LT_PC_ARITH,   0u },
    { "st",        LT_PC_STORE,   0u },
    { "sub",       LT_PC_ARITH,   0u },
    { "trap",      LT_PC_CTRL,    LT_PF_BRANCH | LT_PF_EXIT },
    { "vote",      LT_PC_MISC,    0u },
    { "xor",       LT_PC_ARITH,   0u },
};

const uint32_t lt_ptx_insn =
    (uint32_t)(sizeof lt_ptx_ins / sizeof lt_ptx_ins[0]);

const char *const lt_ptx_src = "ptx-isa-8.0";
