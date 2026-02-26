/* Generated from spec/gcn/kinds.spec by gen/ltgen.ml. Do not edit. */
/* Guessing a kind is how a harness starts lying. */

#include "lt_gcn.h"

const lt_gkind_t lt_gcn_kind[] = {
    { "by_value",              LT_KK_VAL },
    { "global_buffer",         LT_KK_PTR },
    { "hidden_block_count_x",  LT_KK_HID },
    { "hidden_block_count_y",  LT_KK_HID },
    { "hidden_block_count_z",  LT_KK_HID },
    { "hidden_group_size_x",   LT_KK_HID },
    { "hidden_group_size_y",   LT_KK_HID },
    { "hidden_group_size_z",   LT_KK_HID },
};

const uint32_t lt_gcn_kindn =
    (uint32_t)(sizeof lt_gcn_kind / sizeof lt_gcn_kind[0]);

const char *const lt_gcn_ksrc = "amdhsa-metadata-observed";
