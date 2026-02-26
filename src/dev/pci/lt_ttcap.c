/*
 * lt_ttcap.c — the capability list this function offers. Power management and
 * PCI Express, and the chain ends there: no MSI, no MSI-X, no resizable BAR
 * and no function level reset, because nothing on this disk says the part has
 * any of them and spec/pci/ttdev.spec records what would settle each.
 *
 * (c) 2026 Zane Hambly.
 */

#include "ttp.h"
#include <assert.h>

static uint32_t o8(uint32_t base, uint32_t f)
{
    assert(base < LT_TP_CFG_BYTES);
    assert((f >> 16) >= 1u);

    return base + (f & 0xFFFFu);
}

/* ---- Power management, at cap_pm_at ---- */

static void pmcap(void)
{
    uint32_t o = LT_TP_CAP_PM_AT;

    assert(LT_TP_CAP_PM_AT == LT_TP_CAP_FIRST);
    assert(LT_TP_CAP_PM_AT + LT_PC_PM_SIZEOF <= LT_TP_CAP_EXP_AT);

    lt_tp32(o8(o, LT_PC_PM_ID), 1u, LT_PC_CAP_ID_PM);
    lt_tp32(o8(o, LT_PC_PM_NEXT), 1u, LT_TP_CAP_EXP_AT);
    lt_tp32(o8(o, LT_PC_PM_PMC), 2u,
            lt_tput(0u, LT_PC_B_PM_CAP_VER, LT_TP_PM_VERSION));
    lt_twm(o8(o, LT_PC_PM_CTRL), 2u, lt_tmsk(LT_PC_B_PM_CTRL_STATE),
           lt_tmsk(LT_PC_B_PM_CTRL_PME_STATUS));
}

/* ---- PCI Express, at cap_exp_at, and it ends the chain ---- */

static void expcap(void)
{
    uint32_t o = LT_TP_CAP_EXP_AT;
    uint32_t s = lt_tpspd();
    uint32_t lnk = lt_tput(0u, LT_PC_B_EXP_LNKCAP_SLS, s);

    assert(LT_TP_CAP_EXP_AT + LT_PC_Z_EXP <= LT_PC_CFG_SPACE_SIZE);
    assert(LT_TP_EXP_VERS == 2u);

    lnk = lt_tput(lnk, LT_PC_B_EXP_LNKCAP_MLW, LT_TP_EXP_LNK_WIDTH);
    lt_tp32(o8(o, LT_PC_EXP_ID), 1u, LT_PC_CAP_ID_EXP);
    lt_tp32(o8(o, LT_PC_EXP_NEXT), 1u, 0u);
    lt_tp32(o8(o, LT_PC_EXP_FLAGS), 2u,
            lt_tput(lt_tput(0u, LT_PC_B_EXP_FLAGS_VERS, LT_TP_EXP_VERS),
                    LT_PC_B_EXP_FLAGS_TYPE, LT_TP_EXP_TYPE));
    lt_tp32(o8(o, LT_PC_EXP_DEVCAP), 4u,
            lt_tput(0u, LT_PC_B_EXP_DEVCAP_PAYLOAD, LT_TP_EXP_PAYLOAD));
    lt_twm(o8(o, LT_PC_EXP_DEVCTL), 2u,
           ~lt_tmsk(LT_PC_B_EXP_DEVCTL_BCR_FLR) & 0xFFFFu, 0u);
    lt_twm(o8(o, LT_PC_EXP_DEVSTA), 2u, 0u,
           lt_tmsk(LT_PC_B_EXP_DEVSTA_CED) | lt_tmsk(LT_PC_B_EXP_DEVSTA_NFED)
           | lt_tmsk(LT_PC_B_EXP_DEVSTA_FED) | lt_tmsk(LT_PC_B_EXP_DEVSTA_URD));
    lt_tp32(o8(o, LT_PC_EXP_LNKCAP), 4u, lnk);
    lt_twm(o8(o, LT_PC_EXP_LNKCTL), 2u,
           lt_tmsk(LT_PC_B_EXP_LNKCTL_ASPMC) | lt_tmsk(LT_PC_B_EXP_LNKCTL_RCB)
           | lt_tmsk(LT_PC_B_EXP_LNKCTL_CCC) | lt_tmsk(LT_PC_B_EXP_LNKCTL_ES)
           | lt_tmsk(LT_PC_B_EXP_LNKCTL_CLKREQ_EN)
           | lt_tmsk(LT_PC_B_EXP_LNKCTL_HAWD)
           | lt_tmsk(LT_PC_B_EXP_LNKCTL_LBMIE)
           | lt_tmsk(LT_PC_B_EXP_LNKCTL_LABIE), 0u);
    lt_tp32(o8(o, LT_PC_EXP_LNKSTA), 2u,
            lt_tput(lt_tput(0u, LT_PC_B_EXP_LNKSTA_CLS, s),
                    LT_PC_B_EXP_LNKSTA_NLW, LT_TP_EXP_LNK_WIDTH));
}

static void expcap2(void)
{
    uint32_t o = LT_TP_CAP_EXP_AT;
    uint32_t s = lt_tpspd();

    assert(s >= LT_PC_EXP_LNKCAP_SLS_2_5GB);
    assert(s <= LT_PC_EXP_LNKCAP_SLS_64_0GB);

    lt_twm(o8(o, LT_PC_EXP_LNKSTA), 2u, 0u,
           lt_tmsk(LT_PC_B_EXP_LNKSTA_LBMS) | lt_tmsk(LT_PC_B_EXP_LNKSTA_LABS));
    lt_twm(o8(o, LT_PC_EXP_DEVCTL2), 2u,
           lt_tmsk(LT_PC_B_EXP_DEVCTL2_COMP_TIMEOUT)
           | lt_tmsk(LT_PC_B_EXP_DEVCTL2_COMP_TMOUT_DIS), 0u);
    lt_tp32(o8(o, LT_PC_EXP_LNKCAP2), 4u,
            lt_tput(0u, LT_PC_B_EXP_LNKCAP2_SLS, (1u << s) - 1u));
    lt_tp32(o8(o, LT_PC_EXP_LNKCTL2), 2u,
            lt_tput(0u, LT_PC_B_EXP_LNKCTL2_TLS, s));
    lt_twm(o8(o, LT_PC_EXP_LNKCTL2), 2u, lt_tmsk(LT_PC_B_EXP_LNKCTL2_TLS), 0u);
}

void
lt_tcaps(void)
{
    assert(LT_TP_CAP_FIRST >= LT_PC_STD_HEADER_SIZEOF);
    assert(LT_TP_EXT_FIRST == LT_PC_CFG_SPACE_SIZE);

    pmcap();
    expcap();
    expcap2();
    lt_tp32(LT_TP_EXT_FIRST, 4u, 0u);
}
