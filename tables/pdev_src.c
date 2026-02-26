/* Generated from spec/kfd by gen/ltgen.ml. Do not edit. */
/* Where the layout came from, carried into the binary. */

#include "pdev_ids.h"

const char *const lt_pd_src = "freebsd-pcireg.h+latimer";

const lt_pd_cst_t lt_pd_cst[] = {
    { "vendor_id", 4098ull },
    { "class_display_vga", 768ull },
    { "class_display_other", 896ull },
    { "class_accel", 4608ull },
    { "class_shift", 8ull },
    { "class_mask", 16777215ull },
    { "header_type", 0ull },
    { "bar_vram", 0ull },
    { "bar_dbell", 2ull },
    { "bar_mmio", 5ull },
    { "cfg_bytes", 4096ull },
    { "cap_first", 64ull },
    { "cap_pm_at", 64ull },
    { "cap_exp_at", 72ull },
    { "cap_msix_at", 128ull },
    { "ext_first", 256ull },
    { "ext_rebar_at", 256ull },
    { "exp_vers", 2ull },
    { "exp_type", 0ull },
    { "msix_nvec", 1ull },
    { "msix_qsize", 0ull },
    { "device_id", 0ull },
    { "subsys_vendor", 4098ull },
    { "subsys_id", 0ull },
    { "bar_msix", 4ull },
    { "msix_bytes", 4096ull },
    { "msix_table_at", 0ull },
    { "msix_pba_at", 2048ull },
    { "rom_bytes", 4096ull },
    { "pm_version", 3ull },
    { "exp_payload", 0ull },
    { "exp_lnk_speed", 4ull },
    { "exp_lnk_width", 16ull },
};

const uint32_t lt_pd_cstn = 33u;
