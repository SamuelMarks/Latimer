/* Generated from spec/tt/noc.spec by gen/ltgen.ml. Do not edit. */
/* Where each fact was read, carried into the binary beside the fact. */

#include "noc_ids.h"

const char *const lt_noc_src = "tt-isa/Diagrams/Src/NoC.lua";

const char *const lt_noc_kind[] = {
    "empty",
    "tensix",
    "dram",
    "eth",
    "pcie",
    "arc",
    "router",
    "security",
    "l2cpu",
};

const lt_ngeo_t lt_noc_geo[] = {
    { "worm", "tt-isa/Diagrams/Src/NoC.lua:TileLabel", 10u, 12u, 36u,    0u },
    { "black", "tt-isa/Diagrams/Src/NoC.lua:TileLabel_BH", 17u, 12u, 64u,  120u },
};

const uint8_t lt_noc_grid[] = {
    2u, 3u, 3u, 3u, 3u, 2u, 3u, 3u, 3u, 3u, /* worm */
    2u, 1u, 1u, 1u, 1u, 2u, 1u, 1u, 1u, 1u, /* worm */
    6u, 1u, 1u, 1u, 1u, 2u, 1u, 1u, 1u, 1u, /* worm */
    4u, 1u, 1u, 1u, 1u, 2u, 1u, 1u, 1u, 1u, /* worm */
    6u, 1u, 1u, 1u, 1u, 2u, 1u, 1u, 1u, 1u, /* worm */
    2u, 1u, 1u, 1u, 1u, 2u, 1u, 1u, 1u, 1u, /* worm */
    2u, 3u, 3u, 3u, 3u, 2u, 3u, 3u, 3u, 3u, /* worm */
    2u, 1u, 1u, 1u, 1u, 2u, 1u, 1u, 1u, 1u, /* worm */
    6u, 1u, 1u, 1u, 1u, 2u, 1u, 1u, 1u, 1u, /* worm */
    6u, 1u, 1u, 1u, 1u, 2u, 1u, 1u, 1u, 1u, /* worm */
    5u, 1u, 1u, 1u, 1u, 2u, 1u, 1u, 1u, 1u, /* worm */
    2u, 1u, 1u, 1u, 1u, 2u, 1u, 1u, 1u, 1u, /* worm */
    2u, 0u, 4u, 0u, 0u, 0u, 0u, 0u, 5u, 2u, 0u, 4u, 0u, 0u, 0u, 0u, 0u, /* black */
    2u, 3u, 3u, 3u, 3u, 3u, 3u, 3u, 0u, 2u, 3u, 3u, 3u, 3u, 3u, 3u, 3u, /* black */
    2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 7u, 2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, /* black */
    2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 8u, 2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, /* black */
    2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, /* black */
    2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 8u, 2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, /* black */
    2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, /* black */
    2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 8u, 2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, /* black */
    2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, /* black */
    2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 8u, 2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, /* black */
    2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, /* black */
    2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 2u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, /* black */
};

const uint32_t lt_noc_gridn = 324u;

const uint64_t lt_noc_size[LT_NOC_NPART][LT_NK_COUNT] = {
    { 0ull, 1499136ull, 2147483648ull, 262144ull, 0ull, 0ull, 0ull, 0ull, 0ull, },
    { 0ull, 1572864ull, 4294967296ull, 524288ull, 0ull, 0ull, 0ull, 0ull, 0ull, },
};

const uint64_t lt_noc_niu[LT_NOC_NPART][LT_NK_COUNT] = {
    { 0ull, 0x000000000ull, 0xF00000000ull, 0x000000000ull, 0xF00000000ull, 0xF00000000ull, 0xF00000000ull, 0ull, 0ull, },
    { 0x000000000ull, 0x000000000ull, 0ull, 0x000000000ull, 0xFFFFFFFF00000000ull, 0xFFFFFFFF00000000ull, 0ull, 0xFFFFFFFF00000000ull, 0xFFFFFFFF00000000ull, },
};

const uint8_t lt_noc_hniu[LT_NOC_NPART][LT_NK_COUNT] = {
    { 0u, 1u, 1u, 1u, 1u, 1u, 1u, 0u, 0u, },
    { 1u, 1u, 0u, 1u, 1u, 1u, 0u, 1u, 1u, },
};

const lt_ncst_t lt_noc_cst[] = {
    { "niu0_at", 4289855488ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "niu1_at", 4289921024ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "wh_niu_span", 4096ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "wh_cmdbuf", 1024ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "wh_ncmdbuf", 4ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "bh_niu_span", 8192ull, "tt-isa/BlackholeA0/NoC/MemoryMap.md" },
    { "bh_cmdbuf", 2048ull, "tt-isa/BlackholeA0/NoC/MemoryMap.md" },
    { "bh_ncmdbuf", 4ull, "tt-isa/BlackholeA0/NoC/MemoryMap.md" },
    { "wh_flit", 32ull, "tt-isa/WormholeB0/NoC/README.md" },
    { "wh_maxlen", 8192ull, "tt-isa/WormholeB0/NoC/README.md" },
    { "wh_belen", 32ull, "tt-isa/WormholeB0/NoC/README.md" },
    { "bh_flit", 64ull, "tt-isa/BlackholeA0/NoC/README.md" },
    { "bh_maxlen", 16384ull, "tt-isa/BlackholeA0/NoC/README.md" },
    { "bh_belen", 64ull, "tt-isa/BlackholeA0/NoC/README.md" },
    { "mmiolen", 4ull, "tt-isa/WormholeB0/NoC/Alignment.md" },
    { "wh_mmio_at", 4278190080ull, "tt-isa/WormholeB0/NoC/Alignment.md" },
    { "algn_c4", 4ull, "tt-isa/WormholeB0/NoC/Alignment.md" },
    { "algn_c16", 16ull, "tt-isa/WormholeB0/NoC/Alignment.md" },
    { "algn_c32", 32ull, "tt-isa/WormholeB0/NoC/Alignment.md" },
    { "algn_da16", 16ull, "tt-isa/WormholeB0/NoC/Alignment.md" },
    { "algn_da32", 32ull, "tt-isa/WormholeB0/NoC/Alignment.md" },
    { "noc_cmd_rd", 0ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "noc_cmd_at", 1ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "noc_cmd_wr", 2ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "noc_cmd_rsvd", 3ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "vc_uni_a", 0ull, "tt-isa/WormholeB0/NoC/README.md" },
    { "vc_uni_b", 1ull, "tt-isa/WormholeB0/NoC/README.md" },
    { "vc_brcst", 2ull, "tt-isa/WormholeB0/NoC/README.md" },
    { "vc_resp", 3ull, "tt-isa/WormholeB0/NoC/README.md" },
    { "noc_type", 0x00020000ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "noc_wr_be", 0x00010002ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "noc_wr_inl", 0x00010003ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "noc_resp", 0x00010004ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "noc_brcst", 0x00010005ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "noc_linked", 0x00010006ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "noc_vc_stat", 0x00010007ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "noc_path_rsv", 0x00010008ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "noc_drop_ack", 0x00010009ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "noc_svc_bud", 0x0001000Dull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "noc_svc_cls", 0x0002000Eull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "noc_brcst_xy", 0x00010010ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "noc_brcst_si", 0x00010011ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "noc_arb_pri", 0x0004001Bull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "bh_l1_acc", 0x0001001Full, "tt-isa/BlackholeA0/NoC/MemoryMap.md" },
    { "wh_uni_addr", 0x00240000ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "wh_uni_x", 0x00060024ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "wh_uni_y", 0x0006002Aull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "wh_bc_endx", 0x00060024ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "wh_bc_endy", 0x0006002Aull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "wh_bc_stx", 0x00060030ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "wh_bc_sty", 0x00060036ull, "tt-isa/WormholeB0/NoC/MemoryMap.md" },
    { "bh_uni_x", 0x00060000ull, "tt-isa/BlackholeA0/NoC/MemoryMap.md" },
    { "bh_uni_y", 0x00060006ull, "tt-isa/BlackholeA0/NoC/MemoryMap.md" },
    { "bh_bc_endx", 0x00060000ull, "tt-isa/BlackholeA0/NoC/MemoryMap.md" },
    { "bh_bc_endy", 0x00060006ull, "tt-isa/BlackholeA0/NoC/MemoryMap.md" },
    { "bh_bc_stx", 0x0006000Cull, "tt-isa/BlackholeA0/NoC/MemoryMap.md" },
    { "bh_bc_sty", 0x00060012ull, "tt-isa/BlackholeA0/NoC/MemoryMap.md" },
};

const uint32_t lt_noc_cstn = 57u;
