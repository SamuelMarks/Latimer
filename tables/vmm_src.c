/* Generated from spec/kfd by gen/ltgen.ml. Do not edit. */
/* Where the layout came from, carried into the binary. */

#include "vmm_ids.h"

const char *const lt_vm_src = "probed-driver-sm89";

const lt_vm_cst_t lt_vm_cst[] = {
    { "mem_allocation_type_invalid", 0ull },
    { "mem_allocation_type_pinned", 1ull },
    { "mem_location_type_invalid", 0ull },
    { "mem_location_type_device", 1ull },
    { "mem_location_type_host", 2ull },
    { "mem_location_type_host_numa", 3ull },
    { "mem_handle_type_none", 0ull },
    { "mem_access_flags_prot_none", 0ull },
    { "mem_access_flags_prot_read", 1ull },
    { "mem_access_flags_prot_readwrite", 3ull },
    { "mem_alloc_granularity_minimum", 0ull },
    { "mem_alloc_granularity_recommended", 1ull },
    { "prop_size", 32ull },
    { "prop_type_off", 0ull },
    { "prop_handle_off", 4ull },
    { "prop_loc_type_off", 8ull },
    { "prop_loc_id_off", 12ull },
    { "prop_win32_off", 16ull },
    { "prop_flags_off", 24ull },
    { "desc_size", 12ull },
    { "desc_loc_type_off", 0ull },
    { "desc_loc_id_off", 4ull },
    { "desc_flags_off", 8ull },
};

const uint32_t lt_vm_cstn = 23u;
