/*
 * lt_pcap.c — the capability list this function offers, laid into the image
 * once at bring-up: power management, PCI Express and MSI-X on the chain at
 * 0x40, and Resizable BAR as the first extended capability at 0x100.
 *
 * (c) 2026 Zane Hambly.
 */

#include "pci.h"
#include <assert.h>

static uint32_t o8(uint32_t base, uint32_t f)
{
    assert(base < LT_PD_CFG_BYTES);
    assert((f >> 16) >= 1u);

    return base + (f & 0xFFFFu);
}

/* ---- Power management, at cap_pm_at ---- */

static void pmcap(void)
{
    uint32_t o = LT_PD_CAP_PM_AT;

    assert(LT_PD_CAP_PM_AT == LT_PD_CAP_FIRST);
    assert(LT_PD_CAP_PM_AT + LT_PC_PM_SIZEOF <= LT_PD_CAP_EXP_AT);

    lt_pp32(o8(o, LT_PC_PM_ID), 1u, LT_PC_CAP_ID_PM);
    lt_pp32(o8(o, LT_PC_PM_NEXT), 1u, LT_PD_CAP_EXP_AT);
    lt_pp32(o8(o, LT_PC_PM_PMC), 2u,
            lt_pput(0u, LT_PC_B_PM_CAP_VER, LT_PD_PM_VERSION));
    lt_pwm(o8(o, LT_PC_PM_CTRL), 2u, lt_pmsk(LT_PC_B_PM_CTRL_STATE),
           lt_pmsk(LT_PC_B_PM_CTRL_PME_STATUS));
}

/* ---- PCI Express, at cap_exp_at ---- */

static void expcap(void)
{
    uint32_t o = LT_PD_CAP_EXP_AT;
    uint32_t s = LT_PD_EXP_LNK_SPEED;
    uint32_t lnk = lt_pput(0u, LT_PC_B_EXP_LNKCAP_SLS, s);

    assert(LT_PD_CAP_EXP_AT + LT_PC_Z_EXP <= LT_PD_CAP_MSIX_AT);
    assert(LT_PD_EXP_VERS == 2u);

    lnk = lt_pput(lnk, LT_PC_B_EXP_LNKCAP_MLW, LT_PD_EXP_LNK_WIDTH);
    lt_pp32(o8(o, LT_PC_EXP_ID), 1u, LT_PC_CAP_ID_EXP);
    lt_pp32(o8(o, LT_PC_EXP_NEXT), 1u, LT_PD_CAP_MSIX_AT);
    lt_pp32(o8(o, LT_PC_EXP_FLAGS), 2u,
            lt_pput(lt_pput(0u, LT_PC_B_EXP_FLAGS_VERS, LT_PD_EXP_VERS),
                    LT_PC_B_EXP_FLAGS_TYPE, LT_PD_EXP_TYPE));
    lt_pp32(o8(o, LT_PC_EXP_DEVCAP), 4u,
            lt_pput(lt_pput(0u, LT_PC_B_EXP_DEVCAP_PAYLOAD, LT_PD_EXP_PAYLOAD),
                    LT_PC_B_EXP_DEVCAP_FLR, 1u));
    lt_pwm(o8(o, LT_PC_EXP_DEVCTL), 2u,
           ~lt_pmsk(LT_PC_B_EXP_DEVCTL_BCR_FLR) & 0xFFFFu, 0u);
    lt_pwm(o8(o, LT_PC_EXP_DEVSTA), 2u, 0u,
           lt_pmsk(LT_PC_B_EXP_DEVSTA_CED) | lt_pmsk(LT_PC_B_EXP_DEVSTA_NFED)
           | lt_pmsk(LT_PC_B_EXP_DEVSTA_FED) | lt_pmsk(LT_PC_B_EXP_DEVSTA_URD));
    lt_pp32(o8(o, LT_PC_EXP_LNKCAP), 4u, lnk);
    lt_pwm(o8(o, LT_PC_EXP_LNKCTL), 2u,
           lt_pmsk(LT_PC_B_EXP_LNKCTL_ASPMC) | lt_pmsk(LT_PC_B_EXP_LNKCTL_RCB)
           | lt_pmsk(LT_PC_B_EXP_LNKCTL_CCC) | lt_pmsk(LT_PC_B_EXP_LNKCTL_ES)
           | lt_pmsk(LT_PC_B_EXP_LNKCTL_CLKREQ_EN) | lt_pmsk(LT_PC_B_EXP_LNKCTL_HAWD)
           | lt_pmsk(LT_PC_B_EXP_LNKCTL_LBMIE) | lt_pmsk(LT_PC_B_EXP_LNKCTL_LABIE), 0u);
    lt_pp32(o8(o, LT_PC_EXP_LNKSTA), 2u,
            lt_pput(lt_pput(0u, LT_PC_B_EXP_LNKSTA_CLS, s),
                    LT_PC_B_EXP_LNKSTA_NLW, LT_PD_EXP_LNK_WIDTH));
    lt_pwm(o8(o, LT_PC_EXP_LNKSTA), 2u, 0u,
           lt_pmsk(LT_PC_B_EXP_LNKSTA_LBMS) | lt_pmsk(LT_PC_B_EXP_LNKSTA_LABS));
}

static void expcap2(void)
{
    uint32_t o = LT_PD_CAP_EXP_AT;
    uint32_t s = LT_PD_EXP_LNK_SPEED;

    assert(LT_PD_EXP_LNK_SPEED >= LT_PC_EXP_LNKCAP_SLS_2_5GB);
    assert(LT_PD_EXP_LNK_SPEED <= LT_PC_EXP_LNKCAP_SLS_64_0GB);

    lt_pwm(o8(o, LT_PC_EXP_DEVCTL2), 2u,
           lt_pmsk(LT_PC_B_EXP_DEVCTL2_COMP_TIMEOUT)
           | lt_pmsk(LT_PC_B_EXP_DEVCTL2_COMP_TMOUT_DIS), 0u);
    lt_pp32(o8(o, LT_PC_EXP_LNKCAP2), 4u,
            lt_pput(0u, LT_PC_B_EXP_LNKCAP2_SLS, (1u << s) - 1u));
    lt_pp32(o8(o, LT_PC_EXP_LNKCTL2), 2u,
            lt_pput(0u, LT_PC_B_EXP_LNKCTL2_TLS, s));
    lt_pwm(o8(o, LT_PC_EXP_LNKCTL2), 2u, lt_pmsk(LT_PC_B_EXP_LNKCTL2_TLS), 0u);
}

/* ---- MSI-X, at cap_msix_at, and it ends the chain ---- */

static void mxcap(void)
{
    uint32_t o = LT_PD_CAP_MSIX_AT;

    assert(LT_PD_CAP_MSIX_AT + LT_PC_CAP_MSIX_SIZEOF <= LT_PC_CFG_SPACE_SIZE);
    assert(LT_PD_MSIX_QSIZE == LT_PD_MSIX_NVEC - 1u);

    lt_pp32(o8(o, LT_PC_MSIX_ID), 1u, LT_PC_CAP_ID_MSIX);
    lt_pp32(o8(o, LT_PC_MSIX_NEXT), 1u, 0u);
    lt_pp32(o8(o, LT_PC_MSIX_FLAGS), 2u,
            lt_pput(0u, LT_PC_B_MSIX_QSIZE, LT_PD_MSIX_QSIZE));
    lt_pwm(o8(o, LT_PC_MSIX_FLAGS), 2u,
           lt_pmsk(LT_PC_B_MSIX_MASKALL) | lt_pmsk(LT_PC_B_MSIX_ENABLE), 0u);
    lt_pp32(o8(o, LT_PC_MSIX_TABLE), 4u,
            lt_pput(lt_pput(0u, LT_PC_B_MSIX_TABLE_BIR, LT_PD_BAR_MSIX),
                    LT_PC_B_MSIX_TABLE_OFFSET, LT_PD_MSIX_TABLE_AT >> 3));
    lt_pp32(o8(o, LT_PC_MSIX_PBA), 4u,
            lt_pput(lt_pput(0u, LT_PC_B_MSIX_PBA_BIR, LT_PD_BAR_MSIX),
                    LT_PC_B_MSIX_PBA_OFFSET, LT_PD_MSIX_PBA_AT >> 3));
}

/* ---- Resizable BAR, the first extended capability ---- */

static void rbcap(void)
{
    uint32_t o = LT_PD_EXT_REBAR_AT, k = 0u;

    assert(LT_PD_EXT_REBAR_AT == LT_PD_EXT_FIRST);
    assert(LT_MD_VRAM_MB > 0u);

    while (k < 31u && (1u << k) < LT_MD_VRAM_MB) k++;
    lt_pp32(o8(o, LT_PC_EXTCAP_HEADER), 4u,
            lt_pput(lt_pput(0u, LT_PC_B_EXT_CAP_ID, LT_PC_EXT_CAP_ID_REBAR),
                    LT_PC_B_EXT_CAP_VER, 1u));
    lt_pp32(o8(o, LT_PC_REBAR_CAP), 4u,
            lt_pput(0u, LT_PC_B_REBAR_CAP_SIZES, (1u << (k + 1u)) - 1u));
    lt_pp32(o8(o, LT_PC_REBAR_CTRL), 4u,
            lt_pput(lt_pput(lt_pput(0u, LT_PC_B_REBAR_CTRL_BAR_IDX,
                                    LT_PD_BAR_VRAM),
                            LT_PC_B_REBAR_CTRL_NBAR, 1u),
                    LT_PC_B_REBAR_CTRL_BAR_SIZE, k));
    lt_pwm(o8(o, LT_PC_REBAR_CTRL), 4u, lt_pmsk(LT_PC_B_REBAR_CTRL_BAR_SIZE), 0u);
}

void
lt_pcaps(void)
{
    assert(LT_PD_CAP_FIRST >= LT_PC_STD_HEADER_SIZEOF);
    assert(LT_PD_EXT_FIRST == LT_PC_CFG_SPACE_SIZE);

    pmcap();
    expcap();
    expcap2();
    mxcap();
    rbcap();
}
