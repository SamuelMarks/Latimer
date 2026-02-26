/*
 * lt_prom.c — the expansion ROM. The window the dword at 0x30 places and
 * enables, and the video BIOS dev/core builds sitting behind it, which is
 * where amdgpu_read_bios finds an image at probe.
 *
 * (c) 2026 Zane Hambly.
 */

#include "pci.h"
#include <string.h>
#include <assert.h>

/* ---- The image, built once when the function comes up ---- */

lt_res_t
lt_prini(void)
{
    lt_res_t r;

    assert(LT_PD_ROM_BYTES % LT_PC_STD_HEADER_SIZEOF == 0u);
    assert(LT_PD_ROM_BYTES >= 2048u);

    LT_PS.romn = 0u;
    memset(LT_PS.rom, 0, sizeof LT_PS.rom);
    r = lt_vbdev(LT_PS.rom, (uint32_t)sizeof LT_PS.rom, LT_PD_SUBSYS_VENDOR,
                 LT_PD_SUBSYS_ID, &LT_PS.romn);
    if (r != LT_OK) LT_PS.romn = 0u;
    return r;
}

/* ---- Whether the window answers ---- */

int
lt_prmen(void)
{
    assert(LT_PD_ROM_BYTES > 0u);
    assert(LT_PC_CFG0_ROM_ADDRESS >> 16 == 4u);

    return LT_PS.up != 0u && LT_PS.romn != 0u
        && lt_pfld(lt_pg32(LT_PC_CFG0_ROM_ADDRESS & 0xFFFFu, 4u),
                   LT_PC_B_ROM_ENABLE) != 0u;
}

uint32_t
lt_prsz(void)
{
    assert(LT_PD_ROM_BYTES > 0u);
    assert(LT_PS.romn <= LT_PD_ROM_BYTES);

    return LT_PS.romn;
}

/* ---- One read out of the window ---- */

uint32_t
lt_prrd(uint64_t off, uint32_t len)
{
    uint32_t v = 0u;

    assert(LT_PD_ROM_BYTES > 0u);
    assert(len <= 4u);

    if (LT_PS.up == 0u) {
        (void)LT_WHY(LT_W_PNOINIT, LT_EBAD, "rom", 0u, (uint32_t)off, len);
        return 0xFFFFFFFFu;
    }
    if (len == 0u || len > 4u || off + len > LT_PD_ROM_BYTES) {
        (void)LT_WHY(LT_W_PBARSZ, LT_EBAD, "rom", LT_PROM, (uint32_t)off,
                     LT_PD_ROM_BYTES);
        return 0xFFFFFFFFu;
    }
    for (uint32_t i = 0u; i < len && i < 4u; i++)
        v |= (uint32_t)LT_PS.rom[off + i] << (8u * i);
    return v;
}
