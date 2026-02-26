/*
 * tttp.c — the Tenstorrent PCIe boundary: what the function declares, the
 * three apertures, the configurable windows behind bar 0 and bar 4, and the
 * reset the stack asks for.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_ttp.h"
#include "lt_why.h"
#include <stdint.h>

#define CFG_CMD   (LT_PC_CFG0_COMMAND & 0xFFFFu)
#define CFG_BAR   (LT_PC_CFG0_BASE_ADDRESS_0 & 0xFFFFu)
#define CFG_CAP   (LT_PC_CFG0_CAPABILITY_LIST & 0xFFFFu)
#define CFG_ROM   (LT_PC_CFG0_ROM_ADDRESS & 0xFFFFu)

#define TT_B0     0x0000000800000000ull
#define TT_B2     0x0000000900000000ull
#define TT_B4W    0x0000000A00000000ull
#define TT_B4B    0x0000001000000000ull

/* ---- Bringing the function up and placing it ---- */

static uint16_t lastw(void)
{
    uint32_t n = lt_wn();
    return (n > 0u) ? lt_wat(n - 1u)->code : 0u;
}

static void place(uint32_t bar, uint64_t a)
{
    (void)lt_tpcwr(CFG_BAR + 4u * bar, 4u, (uint32_t)a);
    (void)lt_tpcwr(CFG_BAR + 4u * bar + 4u, 4u, (uint32_t)(a >> 32));
}

static int start(lt_tprt_t p)
{
    lt_wclr();
    lt_tprst();
    if (lt_tpini(p) != LT_OK) return 0;
    place(LT_TP_BAR_WIN, TT_B0);
    place(LT_TP_BAR_CTL, TT_B2);
    place(LT_TP_BAR_NOC, p == LT_TT_BLACK ? TT_B4B : TT_B4W);
    (void)lt_tpcwr(CFG_CMD, 2u, lt_tmsk(LT_PC_B_CMD_MEMORY)
                   | lt_tmsk(LT_PC_B_CMD_MASTER));
    lt_wclr();
    return lt_tpup();
}

static uint32_t capat(uint32_t id)
{
    uint32_t o = lt_tpcrd(CFG_CAP, 1u);

    for (uint32_t i = 0u; i < 48u && o >= 0x40u && o < 0x100u; i++) {
        if (lt_tpcrd(o, 1u) == id) return o;
        o = lt_tpcrd(o + 1u, 1u);
    }
    return 0u;
}

static void setf(uint64_t *lo, uint64_t *hi, uint32_t p, uint32_t n, uint64_t v)
{
    for (uint32_t i = 0u; i < n; i++) {
        uint64_t bit = (v >> i) & 1u;

        if (p + i < 64u) *lo |= bit << (p + i);
        else *hi |= bit << (p + i - 64u);
    }
}

/* ---- Who it says it is ---- */

static void ttp01(void)
{
    CHECK(start(LT_TT_WORM));
    CHEQX(lt_tpcrd(LT_PC_CFG0_VENDOR_ID & 0xFFFFu, 2u), LT_TP_VENDOR_ID);
    CHEQX(lt_tpcrd(LT_PC_CFG0_DEVICE_ID & 0xFFFFu, 2u), LT_TP_DEV_WORMHOLE);
    CHEQX(lt_tpcrd(LT_PC_CFG0_CLASS_DEVICE & 0xFFFFu, 2u), LT_TP_CLASS_ACCEL);
    CHEQX(lt_tpcrd(LT_PC_CFG0_HEADER_TYPE & 0xFFFFu, 1u), LT_PC_HDR_TYPE_NORMAL);
    CHEQX(lt_tpcrd(LT_PC_CFG0_SUBSYSTEM_VENDOR_ID & 0xFFFFu, 2u),
          LT_TP_SUBSYS_VENDOR);
    CHEQI(lt_tpart(), LT_TT_WORM);
    PASS();
}
TH_REG("ttp", 1, "an accelerator of Tenstorrent's, and which part", ttp01)

static void ttp02(void)
{
    CHECK(start(LT_TT_BLACK));
    CHEQX(lt_tpcrd(LT_PC_CFG0_DEVICE_ID & 0xFFFFu, 2u), LT_TP_DEV_BLACKHOLE);
    CHEQX(lt_tpcrd(LT_PC_CFG0_VENDOR_ID & 0xFFFFu, 2u), LT_TP_VENDOR_ID);
    CHEQX(lt_tpcrd(LT_PC_CFG0_CLASS_DEVICE & 0xFFFFu, 2u), LT_TP_CLASS_ACCEL);
    CHEQI(lt_tpspd(), LT_TP_BH_LNK_SPEED);
    CHECK(start(LT_TT_WORM));
    CHEQI(lt_tpspd(), LT_TP_WH_LNK_SPEED);
    PASS();
}
TH_REG("ttp", 2, "the two parts differ by device id and link speed", ttp02)

static void ttp03(void)
{
    lt_wclr();
    lt_tprst();
    CHEQI(lt_tpini(LT_TT_NONE), LT_EBAD);
    CHEQI(lastw(), LT_W_TNOPART);
    CHEQI(lt_tpini(LT_TT_COUNT), LT_EBAD);
    CHEQI(lastw(), LT_W_TNOPART);
    CHEQI(lt_tpup(), 0);
    CHECK(LT_TP_DEV_GRENDEL != LT_TP_DEV_WORMHOLE);
    CHECK(LT_TP_DEV_GRENDEL != LT_TP_DEV_BLACKHOLE);
    PASS();
}
TH_REG("ttp", 3, "a part with no documented tile is refused, Grendel included",
       ttp03)

/* ---- The capability list, and what is not in it ---- */

static void ttp04(void)
{
    CHECK(start(LT_TT_WORM));
    CHEQX(lt_tpcrd(CFG_CAP, 1u), LT_TP_CAP_PM_AT);
    CHEQX(capat(LT_PC_CAP_ID_PM), LT_TP_CAP_PM_AT);
    CHEQX(capat(LT_PC_CAP_ID_EXP), LT_TP_CAP_EXP_AT);
    CHEQX(lt_tpcrd(LT_TP_CAP_EXP_AT + 1u, 1u), 0u);
    CHEQX(capat(LT_PC_CAP_ID_MSI), 0u);
    CHEQX(capat(LT_PC_CAP_ID_MSIX), 0u);
    CHEQX(lt_tpcrd(LT_TP_EXT_FIRST, 4u), 0u);
    PASS();
}
TH_REG("ttp", 4, "power management then PCI Express, and the chain ends", ttp04)

static void ttp05(void)
{
    uint32_t o = LT_TP_CAP_EXP_AT, f, c, l;

    CHECK(start(LT_TT_WORM));
    f = lt_tpcrd(o + (LT_PC_EXP_FLAGS & 0xFFFFu), 2u);
    c = lt_tpcrd(o + (LT_PC_EXP_DEVCAP & 0xFFFFu), 4u);
    l = lt_tpcrd(o + (LT_PC_EXP_LNKCAP & 0xFFFFu), 4u);

    CHEQI(lt_tfld(f, LT_PC_B_EXP_FLAGS_VERS, 0u), LT_TP_EXP_VERS);
    CHEQI(lt_tfld(f, LT_PC_B_EXP_FLAGS_TYPE, 0u), LT_TP_EXP_TYPE);
    CHEQI(lt_tfld(c, LT_PC_B_EXP_DEVCAP_FLR, 0u), 0);
    CHEQI(lt_tfld(l, LT_PC_B_EXP_LNKCAP_MLW, 0u), LT_TP_EXP_LNK_WIDTH);
    CHEQI(lt_tfld(l, LT_PC_B_EXP_LNKCAP_SLS, 0u), LT_TP_WH_LNK_SPEED);
    PASS();
}
TH_REG("ttp", 5, "a version two endpoint at sixteen lanes, and no FLR bit",
       ttp05)

static void ttp06(void)
{
    CHECK(start(LT_TT_WORM));
    CHEQX(lt_tpcrd(CFG_ROM, 4u), 0u);
    CHEQI(lt_tpcwr(CFG_ROM, 4u, 0xFFFFFFFFu), LT_OK);
    CHEQX(lt_tpcrd(CFG_ROM, 4u), 0u);
    CHEQI(LT_TP_ROM_BYTES, 0);
    CHEQI(LT_TP_MSIX_NVEC, 0);
    PASS();
}
TH_REG("ttp", 6, "no expansion ROM, so the window at 0x30 stays zero", ttp06)

/* ---- The three apertures ---- */

static void ttp07(void)
{
    CHECK(start(LT_TT_WORM));
    CHEQI(lt_tpbsz(LT_TP_BAR_WIN), (long)LT_TE_WH_BAR0_BYTES);
    CHEQI(lt_tpbsz(LT_TP_BAR_CTL), (long)LT_TE_WH_BAR2_BYTES);
    CHEQI(lt_tpbsz(LT_TP_BAR_NOC), (long)LT_TE_WH_BAR4_BYTES);
    CHECK(start(LT_TT_BLACK));
    CHEQI(lt_tpbsz(LT_TP_BAR_WIN), (long)LT_TE_BH_BAR0_BYTES);
    CHECK(lt_tpbsz(LT_TP_BAR_NOC) == LT_TE_BH_BAR4_BYTES);
    PASS();
}
TH_REG("ttp", 7, "512 MiB, 1 MiB and 32 MiB, and 32 GiB on Blackhole", ttp07)

static void ttp08(void)
{
    uint32_t lo, hi;

    CHECK(start(LT_TT_BLACK));
    CHEQI(lt_tpcwr(CFG_BAR + 4u * LT_TP_BAR_NOC, 4u, 0xFFFFFFFFu), LT_OK);
    CHEQI(lt_tpcwr(CFG_BAR + 4u * LT_TP_BAR_NOC + 4u, 4u, 0xFFFFFFFFu), LT_OK);
    lo = lt_tpcrd(CFG_BAR + 4u * LT_TP_BAR_NOC, 4u);
    hi = lt_tpcrd(CFG_BAR + 4u * LT_TP_BAR_NOC + 4u, 4u);
    CHEQI(lt_tfld(lo, LT_PC_B_BAR_SPACE, 0u), LT_PC_BAR_SPACE_MEMORY);
    CHEQI(lt_tfld(lo, LT_PC_B_BAR_MEM_TYPE, 0u) << 1, LT_PC_BAR_MEM_TYPE_64);
    CHEQI(lt_tfld(lo, LT_PC_B_BAR_MEM_PREFETCH, 0u), 1);
    CHEQX(hi, 0xFFFFFFF8u);
    PASS();
}
TH_REG("ttp", 8, "sizing bar 4 on Blackhole answers 32 GiB, 64-bit", ttp08)

static void ttp09(void)
{
    lt_tacc_t t;

    CHECK(start(LT_TT_WORM));
    CHEQI(lt_tpcwr(CFG_CMD, 2u, 0u), LT_OK);
    CHEQI(lt_tpmen(), 0);
    CHEQI(lt_tpdec(TT_B0, 4u, &t), LT_EBAD);
    CHEQI(lastw(), LT_W_PNODEC);
    CHEQI(lt_tpcwr(CFG_CMD, 2u, lt_tmsk(LT_PC_B_CMD_MEMORY)), LT_OK);
    CHEQI(lt_tpdec(TT_B0, 4u, &t), LT_OK);
    CHEQI(lt_tpbme(), 0);
    PASS();
}
TH_REG("ttp", 9, "nothing decodes until memory decoding is on", ttp09)

/* ---- The configurable windows ---- */

static void ttp10(void)
{
    lt_tacc_t t;

    CHECK(start(LT_TT_WORM));
    CHEQI(lt_tpnw(), LT_TE_WH_TLB_NWIN);
    CHEQI(lt_tpdec(TT_B0, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_TA_WIN);
    CHEQI(t.win, 0);
    CHEQI(lt_tpdec(TT_B0 + LT_TE_WH_C1_BYTES, 4u, &t), LT_OK);
    CHEQI(t.win, 1);
    CHEQI(t.off, 0);
    CHEQI(lt_tpdec(TT_B0 + 0x9BFFFFCu, 4u, &t), LT_OK);
    CHEQI(t.win, LT_TE_WH_C1_N - 1u);
    CHEQI(t.off, 0xFFFFCu);
    PASS();
}
TH_REG("ttp", 10, "an offset in bar 0 is a window index and an offset in it",
       ttp10)

static void ttp11(void)
{
    lt_tacc_t t;

    CHECK(start(LT_TT_WORM));
    CHEQI(lt_tpdec(TT_B0 + 0x9C00000u, 4u, &t), LT_OK);
    CHEQI(t.win, LT_TE_WH_C1_N);
    CHEQI(lt_tpdec(TT_B0 + 0xB000000u, 4u, &t), LT_OK);
    CHEQI(t.win, LT_TE_WH_C1_N + LT_TE_WH_C2_N);
    CHEQI(lt_tpdec(TT_B0 + LT_TE_WH_TLB_SPAN - 4u, 4u, &t), LT_OK);
    CHEQI(t.win, LT_TE_WH_TLB_NWIN - 1u);
    CHEQI(t.off, LT_TE_WH_C3_BYTES - 4u);
    CHEQI(lt_twsz(LT_TE_WH_TLB_NWIN - 1u), (long)LT_TE_WH_C3_BYTES);
    CHEQI(lt_twlo(LT_TE_WH_TLB_NWIN - 1u), LT_TE_WH_C3_LO_N);
    PASS();
}
TH_REG("ttp", 11, "the three Wormhole classes meet where the map says", ttp11)

static void ttp12(void)
{
    lt_tacc_t t;

    CHECK(start(LT_TT_WORM));
    CHEQI(lt_tpdec(TT_B0 + LT_TE_WH_CFG_AT, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_TA_TCFG);
    CHEQI(t.off, 0);
    CHEQI(lt_tpdec(TT_B0 + LT_TE_WH_NIU0_AT, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_TA_NIU0);
    CHEQI(lt_tpdec(TT_B0 + LT_TE_WH_NIU1_AT, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_TA_NIU1);
    CHEQI(lt_tpdec(TT_B0 + LT_TE_WH_ARC_AT, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_TA_ARC);
    CHEQI(lt_tpdec(TT_B0 + LT_TE_WH_TLB_SPAN, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_TA_RSVD);
    PASS();
}
TH_REG("ttp", 12, "the array, the two NIUs and ARC sit where bar 0 says",
       ttp12)

static void ttp13(void)
{
    lt_tacc_t t;

    CHECK(start(LT_TT_BLACK));
    CHEQI(lt_tpnw(), LT_TE_BH_TLB_NWIN);
    CHEQI(lt_tpdec(TT_B0 + LT_TE_BH_NIU0_AT, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_TA_NIU0);
    CHEQI(lt_tpdec(TT_B0 + LT_TE_BH_NIU1_AT + LT_TE_BH_NIU_BYTES - 4u, 4u, &t),
          LT_OK);
    CHEQI(t.apr, LT_TA_NIU1);
    CHEQI(lt_tpdec(TT_B0 + LT_TE_BH_ARC_AT, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_TA_RSVD);
    CHEQI(lt_tpdec(TT_B0 + LT_TE_BH_CFG_AT + LT_TE_BH_CFG_BYTES - 4u, 4u, &t),
          LT_OK);
    CHEQI(t.apr, LT_TA_STRD);
    PASS();
}
TH_REG("ttp", 13, "on a p150 the ARC window is reserved, and PCIe 0 is the host's",
       ttp13)

static void ttp14(void)
{
    lt_tacc_t t;

    CHECK(start(LT_TT_WORM));
    CHEQI(lt_tpdec(TT_B2, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_TA_DMA);
    CHEQI(lt_tpdec(TT_B2 + LT_TE_WH_DMACH_AT, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_TA_DMACH);
    CHEQI(lt_tpdec(TT_B2 + LT_TE_WH_IATU_AT, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_TA_IATU);
    CHEQI(lt_tpdec(TT_B2 + 2u, 4u, &t), LT_EBAD);
    CHEQI(lastw(), LT_W_TBAR2W);
    CHEQI(lt_tpdec(TT_B2, 8u, &t), LT_EBAD);
    CHEQI(lastw(), LT_W_TBAR2W);
    PASS();
}
TH_REG("ttp", 14, "bar 2 takes aligned 32-bit accesses and nothing else",
       ttp14)

static void ttp15(void)
{
    lt_tacc_t t;

    CHECK(start(LT_TT_WORM));
    CHEQI(lt_tpdec(TT_B4W, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_TA_WIN);
    CHEQI(t.win, LT_TE_WH_TLB_NWIN - 1u);
    CHEQI(t.off, 0);
    CHEQI(lt_tpdec(TT_B4W + LT_TE_WH_CFG_AT - LT_TE_WH_BAR4_ALIAS, 4u, &t),
          LT_OK);
    CHEQI(t.apr, LT_TA_TCFG);
    CHEQI(t.off, 0);
    PASS();
}
TH_REG("ttp", 15, "Wormhole bar 4 is the top of bar 0 under another name",
       ttp15)

static void ttp16(void)
{
    lt_tacc_t t;

    CHECK(start(LT_TT_BLACK));
    CHEQI(lt_tpdec(TT_B4B, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_TA_WIN);
    CHEQI(t.win, LT_TE_BH_BAR4_WIN);
    CHEQI(t.off, 0);
    CHECK(lt_tpdec(TT_B4B + LT_TE_BH_C3_BYTES, 4u, &t) == LT_OK);
    CHEQI(t.win, LT_TE_BH_BAR4_WIN + 1u);
    CHECK(lt_tpdec(TT_B4B + LT_TE_BH_BAR4_BYTES - 4u, 4u, &t) == LT_OK);
    CHEQI(t.win, LT_TE_BH_TLB_NWIN - 1u);
    PASS();
}
TH_REG("ttp", 16, "Blackhole bar 4 is eight 4 GiB windows, 202 through 209",
       ttp16)

/* ---- Where a window points ---- */

static void ttp17(void)
{
    lt_ttgt_t g;
    uint64_t  lo = 0u, hi = 0u;

    CHECK(start(LT_TT_WORM));
    setf(&lo, &hi, 0u, LT_TE_WH_C1_LO_N, 0x0042u);
    setf(&lo, &hi, LT_TE_WH_C1_LO_N, LT_TE_WH_TAIL_BITS,
         3u | (5u << 6) | (1ull << 24) | ((uint64_t)LT_TE_TLB_ORD_POSTED << 26)
         | (1ull << 29));
    CHEQI(lt_twcwr(0u, (uint32_t)lo), LT_OK);
    CHEQI(lt_twcwr(4u, (uint32_t)(lo >> 32)), LT_OK);
    CHEQI(lt_twtgt(0u, 0x1234u, &g), LT_OK);
    CHECK(g.addr == ((0x42ull << 20) | 0x1234u));
    CHEQI(g.nbits, LT_TE_WH_ADDR_BITS);
    CHEQI(g.xe, 3);
    CHEQI(g.ye, 5);
    CHEQI(g.noc, 1);
    CHEQI(g.order, LT_TE_TLB_ORD_POSTED);
    CHEQI(g.svc, 1);
    PASS();
}
TH_REG("ttp", 17, "a Wormhole window aims at one tile and a 36-bit address",
       ttp17)

static void ttp18(void)
{
    lt_ttgt_t g;
    uint64_t  lo = 0u, hi = 0u;
    uint32_t  e = 40u * LT_TE_BH_CFG_ENT;

    CHECK(start(LT_TT_BLACK));
    setf(&lo, &hi, 0u, LT_TE_BH_C2_LO_N, 0x1234567u);
    setf(&lo, &hi, LT_TE_BH_C2_LO_N, 6u, 6u);
    setf(&lo, &hi, LT_TE_BH_C2_LO_N + 6u, 6u, 7u);
    setf(&lo, &hi, LT_TE_BH_C2_LO_N + 18u, 6u, 0x2Au);
    setf(&lo, &hi, LT_TE_BH_C2_LO_N + 26u, 1u, 1u);
    CHEQI(lt_twcwr(e, (uint32_t)lo), LT_OK);
    CHEQI(lt_twcwr(e + 4u, (uint32_t)(lo >> 32)), LT_OK);
    CHEQI(lt_twcwr(e + 8u, (uint32_t)hi), LT_OK);
    CHEQI(lt_twtgt(40u, 0x1000u, &g), LT_OK);
    CHECK(g.addr == ((0x1234567ull << 21) | 0x1000u));
    CHEQI(g.nbits, LT_TE_BH_ADDR_BITS);
    CHEQI(g.xe, 6);
    CHEQI(g.ye, 7);
    CHEQI(g.ys, 0x2A);
    CHEQI(g.mcast, 1);
    PASS();
}
TH_REG("ttp", 18, "a Blackhole window is 96 bits and y_start straddles a word",
       ttp18)

static void ttp19(void)
{
    CHECK(start(LT_TT_WORM));
    CHEQI(lt_twcwr(4u, 0xDEADBEEFu), LT_OK);
    CHEQX(lt_twcrd(4u), 0xDEADBEEFu);
    CHEQX(lt_tprd(TT_B0 + LT_TE_WH_CFG_AT + 4u, 4u), 0xDEADBEEFu);
    CHEQI(lt_tpwr(TT_B0 + LT_TE_WH_CFG_AT, 4u, 0x11223344u), LT_OK);
    CHEQX(lt_twcrd(0u), 0x11223344u);
    CHEQX(lt_twcrd(LT_TE_WH_CFG_BYTES), 0xFFFFFFFFu);
    CHEQI(lastw(), LT_W_PBARSZ);
    CHEQX(lt_tprd(TT_B0 + LT_TE_WH_CFG_AT, 2u), 0xFFFFFFFFu);
    CHEQI(lastw(), LT_W_PBARSZ);
    PASS();
}
TH_REG("ttp", 19, "the array in bar 0 is what this level answers", ttp19)

static void ttp20(void)
{
    CHECK(start(LT_TT_WORM));
    CHEQX(lt_tprd(TT_B0, 4u), 0xFFFFFFFFu);
    CHEQI(lastw(), LT_W_TNONOC);
    CHEQI(lt_tpwr(TT_B0 + LT_TE_WH_C1_BYTES, 4u, 1u), LT_EHOLE);
    CHEQI(lastw(), LT_W_TNONOC);
    CHEQX(lt_tprd(TT_B0 + LT_TE_WH_NIU0_AT, 4u), 0xFFFFFFFFu);
    CHEQI(lastw(), LT_W_TNOCTL);
    CHEQI(lt_tpirq(), LT_EHOLE);
    CHEQI(lastw(), LT_W_TNOIRQ);
    PASS();
}
TH_REG("ttp", 20, "past the array it refuses, and says which door it was",
       ttp20)

/* ---- Reset ---- */

static void ttp21(void)
{
    static uint8_t sv[LT_TP_CFG_BYTES];

    CHECK(start(LT_TT_WORM));
    CHEQI(lt_twcwr(0u, 0xA5A5A5A5u), LT_OK);
    CHEQI(lt_tpsav(sv, sizeof sv), LT_OK);
    CHEQI(lt_tplnk(), LT_OK);
    CHEQI(lt_tpnlk(), 1);
    CHEQI(lt_tpmen(), 0);
    CHEQI(lt_tpbat(LT_TP_BAR_WIN), 0);
    CHEQX(lt_twcrd(0u), 0u);
    CHEQI(lt_tpres(sv, sizeof sv), LT_OK);
    CHECK(lt_tpbat(LT_TP_BAR_WIN) == TT_B0);
    CHEQI(lt_tpmen(), 1);
    PASS();
}
TH_REG("ttp", 21, "a link reset clears it and the saved state puts it back",
       ttp21)

static void ttp22(void)
{
    static uint8_t sv[8];
    lt_tacc_t t;
    lt_ttgt_t g;

    lt_tprst();
    lt_wclr();
    CHEQX(lt_tpcrd(0u, 4u), 0xFFFFFFFFu);
    CHEQI(lastw(), LT_W_PNOINIT);
    CHEQI(lt_tpdec(TT_B0, 4u, &t), LT_EBAD);
    CHEQI(lastw(), LT_W_PNOINIT);
    CHECK(start(LT_TT_WORM));
    CHEQI(lt_tpsav(sv, sizeof sv), LT_EBAD);
    CHEQI(lastw(), LT_W_TSTATE);
    CHEQI(lt_tpres(sv, sizeof sv), LT_EBAD);
    CHEQI(lastw(), LT_W_TSTATE);
    CHEQI(lt_tpdec(TT_B0 - 4u, 4u, &t), LT_EBAD);
    CHEQI(lastw(), LT_W_PNOBAR);
    CHEQI(lt_twtgt(LT_TE_WH_TLB_NWIN, 0u, &g), LT_EBAD);
    CHEQI(lastw(), LT_W_TTLBWIN);
    CHEQI(lt_twtgt(0u, LT_TE_WH_C1_BYTES, &g), LT_EBAD);
    CHEQI(lastw(), LT_W_TTLBWIN);
    PASS();
}
TH_REG("ttp", 22, "a function that was never brought up refuses and says so",
       ttp22)
