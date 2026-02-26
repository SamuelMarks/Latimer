/*
 * lt_pbar.c — the six base address registers. Sizing falls out of the
 * writable mask: the bits a size hardwires to zero are the bits a write of
 * all ones cannot set, which is the protocol rather than a trick.
 *
 * (c) 2026 Zane Hambly.
 */

#include "pci.h"
#include <assert.h>

#define MB  (1024ull * 1024ull)

/* ---- Which slot is what ---- */

void
lt_pslot(void)
{
    lt_pslt_t *s = LT_PS.slot;

    assert(LT_PD_BAR_MMIO == LT_PC_STD_NUM_BARS - 1u);
    assert(LT_MAX_PBAR == LT_PC_STD_NUM_BARS);

    s[LT_PD_BAR_VRAM].size  = (uint64_t)LT_MD_VRAM_MB * MB;
    s[LT_PD_BAR_VRAM].lo    = LT_PC_BAR_MEM_TYPE_64 | lt_pmsk(LT_PC_B_BAR_MEM_PREFETCH);
    s[LT_PD_BAR_VRAM].apr   = (uint8_t)LT_PA_VRAM;
    s[LT_PD_BAR_VRAM].wide  = 1u;
    s[LT_PD_BAR_VRAM + 1u].tail = 1u;

    s[LT_PD_BAR_DBELL].size = LT_MM_DBELL_PAGE;
    s[LT_PD_BAR_DBELL].lo   = LT_PC_BAR_MEM_TYPE_64;
    s[LT_PD_BAR_DBELL].apr  = (uint8_t)LT_PA_DBELL;
    s[LT_PD_BAR_DBELL].wide = 1u;
    s[LT_PD_BAR_DBELL + 1u].tail = 1u;

    s[LT_PD_BAR_MSIX].size  = LT_PD_MSIX_BYTES;
    s[LT_PD_BAR_MSIX].lo    = LT_PC_BAR_MEM_TYPE_32;
    s[LT_PD_BAR_MSIX].apr   = (uint8_t)LT_PA_MSIX;

    s[LT_PD_BAR_MMIO].size  = LT_MD_BAR_BYTES;
    s[LT_PD_BAR_MMIO].lo    = LT_PC_BAR_MEM_TYPE_32;
    s[LT_PD_BAR_MMIO].apr   = (uint8_t)LT_PA_MMIO;

    s[LT_PROM].size = LT_PD_ROM_BYTES;
    s[LT_PROM].lo   = 0u;
    s[LT_PROM].apr  = (uint8_t)LT_PA_ROM;
}

/* ---- Where one slot's dword sits, and which bits of it move ---- */

static uint32_t at(uint32_t bar)
{
    assert(bar < LT_MAX_PSLT);
    assert(LT_PC_CFG0_BASE_ADDRESS_0 >> 16 == 4u);

    if (bar == LT_PROM) return LT_PC_CFG0_ROM_ADDRESS & 0xFFFFu;
    return (LT_PC_CFG0_BASE_ADDRESS_0 & 0xFFFFu) + 4u * bar;
}

static uint32_t addrm(uint64_t size)
{
    assert(size < 0x100000000ull);
    assert((size & (size - 1u)) == 0u);

    if (size == 0u) return 0u;
    return (uint32_t)(~(size - 1u)) & 0xFFFFFFF0u;
}

static uint32_t movem(uint32_t bar, uint64_t size)
{
    assert(bar < LT_MAX_PSLT);
    assert(size > 0u);

    if (bar != LT_PROM) return addrm(size);
    return (addrm(size) & lt_pmsk(LT_PC_B_ROM_ADDR))
           | lt_pmsk(LT_PC_B_ROM_ENABLE);
}

void
lt_pbwm(void)
{
    assert(LT_MAX_PBAR == 6u);
    assert(LT_PC_BAR_SPACE_MEMORY == 0u);

    for (uint32_t i = 0u; i < LT_MAX_PSLT; i++) {
        const lt_pslt_t *s = &LT_PS.slot[i];
        uint32_t m;

        if (s->tail != 0u) { lt_pwm(at(i), 4u, 0xFFFFFFFFu, 0u); continue; }
        if (s->size == 0u) { lt_pwm(at(i), 4u, 0u, 0u); lt_pp32(at(i), 4u, 0u); continue; }
        m = movem(i, s->size);
        lt_pwm(at(i), 4u, m, 0u);
        lt_pp32(at(i), 4u, (lt_pg32(at(i), 4u) & m) | s->lo);
    }
}

/* ---- What the header now says ---- */

uint64_t
lt_pbsz(uint32_t bar)
{
    assert(LT_MAX_PBAR == 6u);
    assert(LT_PD_CFG_BYTES > 0u);

    if (bar >= LT_MAX_PSLT) return 0u;
    return LT_PS.slot[bar].size;
}

uint64_t
lt_pbat(uint32_t bar)
{
    uint64_t v;

    assert(LT_MAX_PBAR == 6u);
    assert(LT_PD_CFG_BYTES > 0u);

    if (bar >= LT_MAX_PSLT || LT_PS.slot[bar].size == 0u) return 0u;
    v = lt_pg32(at(bar), 4u) & addrm(LT_PS.slot[bar].size);
    if (LT_PS.slot[bar].wide != 0u)
        v |= (uint64_t)lt_pg32(at(bar + 1u), 4u) << 32;
    return v;
}

int
lt_pmen(void)
{
    assert(LT_PC_B_CMD_MEMORY == 0x00010001u);
    assert(LT_PD_CFG_BYTES > 0u);

    return LT_PS.up != 0u
        && lt_pfld(lt_pg32(LT_PC_CFG0_COMMAND & 0xFFFFu, 2u),
                   LT_PC_B_CMD_MEMORY) != 0u;
}

int
lt_pbme(void)
{
    assert(LT_PC_B_CMD_MASTER == 0x00010002u);
    assert(LT_PD_CFG_BYTES > 0u);

    return LT_PS.up != 0u
        && lt_pfld(lt_pg32(LT_PC_CFG0_COMMAND & 0xFFFFu, 2u),
                   LT_PC_B_CMD_MASTER) != 0u;
}

/* ---- One address off the bus ---- */

lt_res_t
lt_pbdec(uint64_t addr, uint32_t len, lt_pacc_t *t)
{
    assert(t != NULL);
    assert(LT_MAX_PBAR == 6u);

    t->off = 0u;
    t->bar = LT_MAX_PSLT;
    t->len = len;
    t->apr = LT_PA_NONE;
    if (LT_PS.up == 0u)
        return LT_WHY(LT_W_PNOINIT, LT_EBAD, "decode", 0u, (uint32_t)addr, len);
    if (len == 0u || len > 8u)
        return LT_WHY(LT_W_PBARSZ, LT_EBAD, "decode", 0u, (uint32_t)addr, len);
    if (!lt_pmen())
        return LT_WHY(LT_W_PNODEC, LT_EBAD, "decode", 0u, (uint32_t)(addr >> 32),
                      (uint32_t)addr);
    for (uint32_t i = 0u; i < LT_MAX_PSLT; i++) {
        uint64_t base = lt_pbat(i);

        if (LT_PS.slot[i].size == 0u || base == 0u) continue;
        if (i == LT_PROM && !lt_prmen()) continue;
        if (addr < base || addr - base >= LT_PS.slot[i].size) continue;
        if (addr - base + len > LT_PS.slot[i].size)
            return LT_WHY(LT_W_PBARSZ, LT_EBAD, "decode", i,
                          (uint32_t)(addr - base), (uint32_t)LT_PS.slot[i].size);
        t->off = addr - base;
        t->bar = i;
        t->apr = (lt_pap_t)LT_PS.slot[i].apr;
        return LT_OK;
    }
    return LT_WHY(LT_W_PNOBAR, LT_EBAD, "decode", 0u, (uint32_t)(addr >> 32),
                  (uint32_t)addr);
}

/* ---- Resizable BAR ---- */

static uint32_t sizes(void)
{
    uint32_t cap = lt_pg32(LT_PD_EXT_REBAR_AT + 4u, 4u);

    assert(LT_PD_EXT_REBAR_AT + LT_PC_Z_REBAR <= LT_PD_CFG_BYTES);
    assert(LT_MD_VRAM_MB > 0u);

    return lt_pfld(cap, LT_PC_B_REBAR_CAP_SIZES);
}

lt_res_t
lt_prbar(uint32_t ctl)
{
    uint32_t now = lt_pg32(LT_PD_EXT_REBAR_AT + 8u, 4u);
    uint32_t k   = lt_pfld(now, LT_PC_B_REBAR_CTRL_BAR_SIZE);

    assert(LT_PD_BAR_VRAM == 0u);
    assert(LT_MAX_PBAR == 6u);

    if (k == lt_pfld(ctl, LT_PC_B_REBAR_CTRL_BAR_SIZE)) return LT_OK;
    if ((sizes() & (1u << k)) == 0u) {
        lt_pp32(LT_PD_EXT_REBAR_AT + 8u, 4u, ctl);
        return LT_WHY(LT_W_PREBARSZ, LT_EBAD, "rebar", 0u, k, sizes());
    }
    LT_PS.slot[LT_PD_BAR_VRAM].size = MB << k;
    lt_pp32(at(LT_PD_BAR_VRAM), 4u, 0u);
    lt_pp32(at(LT_PD_BAR_VRAM + 1u), 4u, 0u);
    lt_pbwm();
    return LT_OK;
}
