/*
 * lt_pmsix.c — the MSI-X table and its pending bit array, in the page BAR 4
 * maps, and the write that raising an interrupt turns into. The register
 * file raises it into dev/core; this is where it leaves the device.
 *
 * (c) 2026 Zane Hambly.
 */

#include "pci.h"
#include <string.h>
#include <assert.h>

#define TBL0  (LT_PD_MSIX_TABLE_AT)
#define TBLN  (LT_PD_MSIX_NVEC * LT_PC_MSIX_ENTRY_SIZE)
#define PBA0  (LT_PD_MSIX_PBA_AT)
#define PBAN  4u

/* ---- The table at power on, every vector masked ---- */

void
lt_pmxcl(void)
{
    assert(LT_PD_MSIX_NVEC <= LT_MAX_PVEC);
    assert(TBL0 + TBLN <= PBA0);

    memset(LT_PS.tbl, 0, sizeof LT_PS.tbl);
    for (uint32_t i = 0u; i < LT_PD_MSIX_NVEC && i < LT_MAX_PVEC; i++)
        LT_PS.tbl[i * 4u + 3u] = lt_pmsk(LT_PC_B_MSIXE_CTRL_MASKBIT);
    LT_PS.pba = 0u;
}

/* ---- The aperture ---- */

static int slot(uint64_t off, uint32_t *k)
{
    assert(k != NULL);
    assert(PBA0 + PBAN <= LT_PD_MSIX_BYTES);

    *k = 0u;
    if ((off & 3u) != 0u) return 0;
    if (off - TBL0 >= TBLN) return 0;
    *k = (uint32_t)((off - TBL0) / 4u);
    return 1;
}

uint32_t
lt_pmxr(uint64_t off)
{
    uint32_t k = 0u;

    assert(LT_PD_MSIX_NVEC <= LT_MAX_PVEC);
    assert(LT_PD_BAR_MSIX < LT_MAX_PBAR);

    if (LT_PS.up == 0u) {
        (void)LT_WHY(LT_W_PNOINIT, LT_EBAD, "msix", 0u, (uint32_t)off, 0u);
        return 0xFFFFFFFFu;
    }
    if (slot(off, &k)) return LT_PS.tbl[k];
    if ((off & 3u) == 0u && off - PBA0 < PBAN) return LT_PS.pba;
    (void)LT_WHY(LT_W_PBARSZ, LT_EBAD, "msix", LT_PD_BAR_MSIX, (uint32_t)off,
                 LT_PD_MSIX_BYTES);
    return 0xFFFFFFFFu;
}

lt_res_t
lt_pmxw(uint64_t off, uint32_t v)
{
    uint32_t k = 0u;

    assert(LT_PD_MSIX_NVEC <= LT_MAX_PVEC);
    assert(LT_PD_BAR_MSIX < LT_MAX_PBAR);

    if (LT_PS.up == 0u)
        return LT_WHY(LT_W_PNOINIT, LT_EBAD, "msix", 0u, (uint32_t)off, v);
    if (slot(off, &k)) { LT_PS.tbl[k] = v; return LT_OK; }
    return LT_WHY(LT_W_PBARSZ, LT_EBAD, "msix", LT_PD_BAR_MSIX, (uint32_t)off,
                  LT_PD_MSIX_BYTES);
}

/* ---- The message ---- */

static int masked(uint32_t vec, uint32_t ctl)
{
    assert(vec < LT_MAX_PVEC);
    assert(LT_PD_MSIX_NVEC <= LT_MAX_PVEC);

    if (lt_pfld(ctl, LT_PC_B_MSIX_MASKALL) != 0u) return 1;
    return lt_pfld(LT_PS.tbl[vec * 4u + 3u], LT_PC_B_MSIXE_CTRL_MASKBIT) != 0u;
}

static lt_res_t post(uint32_t vec, uint32_t n)
{
    uint64_t a = ((uint64_t)LT_PS.tbl[vec * 4u + 1u] << 32)
                 | LT_PS.tbl[vec * 4u];
    uint32_t d = LT_PS.tbl[vec * 4u + 2u];

    assert(vec < LT_MAX_PVEC);
    assert(n > 0u);

    for (uint32_t i = 0u; i < n && i < LT_MAX_PIRQ; i++) {
        uint8_t *p = lt_dvpa(LT_PS.dev, a, 1u, 4u);

        if (p == NULL)
            return LT_WHY(LT_W_PMSIXAD, LT_EBAD, "msix", vec,
                          (uint32_t)(a >> 32), (uint32_t)a);
        lt_dvp64(p, 0x00040000u, d);
    }
    return LT_OK;
}

uint32_t
lt_pirq(void)
{
    uint32_t ctl, n;

    assert(LT_PD_MSIX_NVEC == 1u);
    assert(LT_MAX_PIRQ > 0u);

    if (LT_PS.up == 0u) {
        (void)LT_WHY(LT_W_PNOINIT, LT_EBAD, "irq", 0u, 0u, 0u);
        return 0u;
    }
    LT_PS.pend += lt_dvirt(LT_PS.dev);
    n = (LT_PS.pend > LT_MAX_PIRQ) ? LT_MAX_PIRQ : LT_PS.pend;
    if (n == 0u) return 0u;
    ctl = lt_pg32(LT_PD_CAP_MSIX_AT + (LT_PC_MSIX_FLAGS & 0xFFFFu), 2u);
    if (lt_pfld(ctl, LT_PC_B_MSIX_ENABLE) == 0u) {
        (void)LT_WHY(LT_W_PNOINTX, LT_EHOLE, "irq", 0u, n, ctl);
        return 0u;
    }
    if (masked(0u, ctl)) {
        LT_PS.pba |= 1u;
        return 0u;
    }
    if (!lt_pbme()) {
        (void)LT_WHY(LT_W_PNOMSTR, LT_EBAD, "irq", 0u, n, ctl);
        return 0u;
    }
    if (post(0u, n) != LT_OK) return 0u;
    LT_PS.pba &= ~1u;
    LT_PS.pend -= n;
    return n;
}
