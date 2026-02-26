/*
 * tnoc.c — the network on chip: the grid both parts have, the route a
 * request takes across the torus, the broadcast rectangle, the address
 * space of a tile, and the read and write transactions themselves.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_noc.h"
#include "lt_ttp.h"
#include "lt_why.h"
#include <stdint.h>
#include <string.h>

#define TT_B0  0x0000000800000000ull
#define TT_B2  0x0000000900000000ull
#define TT_B4W 0x0000000A00000000ull

static lt_tncr_t at(uint32_t x, uint32_t y)
{
    lt_tncr_t c;

    c.x = (uint8_t)x;
    c.y = (uint8_t)y;
    return c;
}

static uint16_t lastw(void)
{
    uint32_t n = lt_wn();

    return (n > 0u) ? lt_wat(n - 1u)->code : 0u;
}

static uint32_t kindn(uint32_t part, uint32_t kind)
{
    lt_wclr();
    if (lt_tnini(part) != LT_OK) return 0xFFFFFFFFu;
    return lt_tncnt(kind);
}

/* ---- The grid ---- */

static void noc01(void)
{
    lt_wclr();
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    CHEQI(lt_tngw(), 10u);
    CHEQI(lt_tngh(), 12u);
    CHEQI(lt_tnini(LT_NP_BLACK), LT_OK);
    CHEQI(lt_tngw(), 17u);
    CHEQI(lt_tngh(), 12u);
    CHEQI(lt_tnini((uint32_t)LT_NP_COUNT), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOPART);
    PASS();
}
TH_REG("noc", 1, "each part brings up the grid its documents describe", noc01)

static void noc02(void)
{
    CHEQI(kindn(LT_NP_WORM, LT_NK_TENSIX), 80u);
    CHEQI(kindn(LT_NP_WORM, LT_NK_DRAM), 18u);
    CHEQI(kindn(LT_NP_WORM, LT_NK_ETH), 16u);
    CHEQI(kindn(LT_NP_WORM, LT_NK_PCIE), 1u);
    CHEQI(kindn(LT_NP_WORM, LT_NK_ARC), 1u);
    CHEQI(kindn(LT_NP_WORM, LT_NK_ROUTER), 4u);
    CHEQI(kindn(LT_NP_WORM, LT_NK_EMPTY), 0u);
    PASS();
}
TH_REG("noc", 2, "Wormhole counts 80 Tensix, 18 DRAM and 16 Ethernet", noc02)

static void noc03(void)
{
    CHEQI(kindn(LT_NP_BLACK, LT_NK_TENSIX), 140u);
    CHEQI(kindn(LT_NP_BLACK, LT_NK_DRAM), 24u);
    CHEQI(kindn(LT_NP_BLACK, LT_NK_ETH), 14u);
    CHEQI(kindn(LT_NP_BLACK, LT_NK_PCIE), 2u);
    CHEQI(kindn(LT_NP_BLACK, LT_NK_ARC), 1u);
    CHEQI(kindn(LT_NP_BLACK, LT_NK_SECURITY), 1u);
    CHEQI(kindn(LT_NP_BLACK, LT_NK_L2CPU), 4u);
    CHEQI(kindn(LT_NP_BLACK, LT_NK_EMPTY), 18u);
    PASS();
}
TH_REG("noc", 3, "Blackhole counts 140 Tensix, 24 DRAM and four L2CPU", noc03)

static void noc04(void)
{
    lt_wclr();
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    CHEQI(lt_tnkin(at(0u, 3u)), LT_NK_PCIE);
    CHEQI(lt_tnkin(at(0u, 10u)), LT_NK_ARC);
    CHEQI(lt_tnkin(at(5u, 5u)), LT_NK_DRAM);
    CHEQI(lt_tnkin(at(1u, 1u)), LT_NK_TENSIX);
    CHEQI(lt_tnkin(at(1u, 0u)), LT_NK_ETH);
    CHEQI(lt_tnkin(at(0u, 2u)), LT_NK_ROUTER);
    CHEQI(lt_tnkin(at(10u, 0u)), LT_NK_COUNT);
    CHEQI(lt_tnini(LT_NP_BLACK), LT_OK);
    CHEQI(lt_tnkin(at(2u, 0u)), LT_NK_PCIE);
    CHEQI(lt_tnkin(at(8u, 0u)), LT_NK_ARC);
    CHEQI(lt_tnkin(at(8u, 2u)), LT_NK_SECURITY);
    CHEQI(lt_tnkin(at(8u, 3u)), LT_NK_L2CPU);
    CHEQI(lt_tnkin(at(9u, 7u)), LT_NK_DRAM);
    CHEQI(lt_tnkin(at(8u, 4u)), LT_NK_EMPTY);
    PASS();
}
TH_REG("noc", 4, "a coordinate names the tile the layout puts there", noc04)

static void noc05(void)
{
    lt_tncr_t c;

    lt_wclr();
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    c = lt_tnflp(at(0u, 0u));
    CHEQI(c.x, 9u);
    CHEQI(c.y, 11u);
    c = lt_tnflp(lt_tnflp(at(3u, 7u)));
    CHEQI(c.x, 3u);
    CHEQI(c.y, 7u);
    CHEQI(lt_tnini(LT_NP_BLACK), LT_OK);
    c = lt_tnflp(at(0u, 0u));
    CHEQI(c.x, 16u);
    CHEQI(c.y, 11u);
    PASS();
}
TH_REG("noc", 5, "NoC 1 numbers the same tile from the other corner", noc05)

/* ---- Routing ---- */

static void noc06(void)
{
    lt_wclr();
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    CHEQI(lt_tnhop(0u, at(1u, 1u), at(4u, 5u)), 7u);
    CHEQI(lt_tnhop(0u, at(4u, 5u), at(1u, 1u)), 15u);
    CHEQI(lt_tnhop(1u, at(1u, 1u), at(4u, 5u)), 15u);
    CHEQI(lt_tnhop(0u, at(2u, 2u), at(2u, 2u)), 0u);
    CHEQI(lt_tnhop(0u, at(9u, 11u), at(0u, 0u)), 2u);
    CHEQI(lt_tnhop(2u, at(1u, 1u), at(2u, 2u)), 0u);
    PASS();
}
TH_REG("noc", 6, "a hop count wraps at the edge, because it is a torus", noc06)

static void noc07(void)
{
    lt_tncr_t p[LT_MAX_NHOP];
    uint32_t  n = 0u;

    lt_wclr();
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    CHEQI(lt_tnrte(0u, at(1u, 1u), at(3u, 2u), p, LT_MAX_NHOP, &n), LT_OK);
    CHEQI(n, 3u);
    CHEQI(p[0].x, 2u);
    CHEQI(p[0].y, 1u);
    CHEQI(p[1].x, 3u);
    CHEQI(p[1].y, 1u);
    CHEQI(p[2].x, 3u);
    CHEQI(p[2].y, 2u);
    PASS();
}
TH_REG("noc", 7, "NoC 0 goes right as far as it must, then down", noc07)

static void noc08(void)
{
    lt_tncr_t p[LT_MAX_NHOP];
    uint32_t  n = 0u;

    lt_wclr();
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    CHEQI(lt_tnrte(1u, at(3u, 2u), at(1u, 1u), p, LT_MAX_NHOP, &n), LT_OK);
    CHEQI(n, 3u);
    CHEQI(p[0].x, 3u);
    CHEQI(p[0].y, 1u);
    CHEQI(p[1].x, 2u);
    CHEQI(p[1].y, 1u);
    CHEQI(p[2].x, 1u);
    CHEQI(p[2].y, 1u);
    PASS();
}
TH_REG("noc", 8, "NoC 1 goes up as far as it must, then left", noc08)

static void noc09(void)
{
    lt_tncr_t p[4];
    uint32_t  n = 0u;

    lt_wclr();
    CHEQI(lt_tnrte(0u, at(0u, 0u), at(1u, 0u), p, 4u, &n), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOUP);
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    CHEQI(lt_tnrte(0u, at(0u, 0u), at(10u, 0u), p, 4u, &n), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOTILE);
    CHEQI(lt_tnrte(0u, at(0u, 0u), at(9u, 11u), p, 4u, &n), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOROOM);
    CHEQI(n, 0u);
    PASS();
}
TH_REG("noc", 9, "a route off the grid or past the array refuses", noc09)

/* ---- Broadcast ---- */

static void noc10(void)
{
    lt_tncr_t d[LT_MAX_NDST];
    lt_tntx_t t;
    uint32_t  n = 0u;

    lt_wclr();
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    memset(&t, 0, sizeof t);
    t.type = (uint8_t)LT_NC_NOC_CMD_WR;
    t.mcast = 1u;
    t.st = at(1u, 1u);
    t.end = at(4u, 5u);
    CHEQI(lt_tnbdt(&t, d, LT_MAX_NDST, &n), LT_OK);
    CHEQI(n, 20u);
    t.st = at(0u, 0u);
    t.end = at(9u, 11u);
    CHEQI(lt_tnbdt(&t, d, LT_MAX_NDST, &n), LT_OK);
    CHEQI(n, 80u);
    PASS();
}
TH_REG("noc", 10, "a rectangle reaches its Tensix tiles and nothing else", noc10)

static void noc11(void)
{
    lt_tncr_t d[LT_MAX_NDST];
    lt_tntx_t t;
    uint32_t  n = 0u;

    lt_wclr();
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    CHECK(lt_tnspn(1u, 4u, 10u, 3u));
    CHECK(!lt_tnspn(1u, 4u, 10u, 5u));
    CHECK(lt_tnspn(8u, 2u, 10u, 9u));
    CHECK(lt_tnspn(8u, 2u, 10u, 1u));
    CHECK(!lt_tnspn(8u, 2u, 10u, 5u));
    memset(&t, 0, sizeof t);
    t.type = (uint8_t)LT_NC_NOC_CMD_WR;
    t.mcast = 1u;
    t.st = at(8u, 1u);
    t.end = at(2u, 2u);
    CHEQI(lt_tnbdt(&t, d, LT_MAX_NDST, &n), LT_OK);
    CHEQI(n, 8u);
    PASS();
}
TH_REG("noc", 11, "a span whose start exceeds its end wraps the torus", noc11)

static void noc12(void)
{
    lt_tncr_t d[LT_MAX_NDST];
    lt_tntx_t t;
    uint32_t  n = 0u;

    lt_wclr();
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    memset(&t, 0, sizeof t);
    t.type = (uint8_t)LT_NC_NOC_CMD_RD;
    t.mcast = 1u;
    t.st = at(1u, 1u);
    t.end = at(2u, 2u);
    CHEQI(lt_tnbdt(&t, d, LT_MAX_NDST, &n), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOBCST);
    t.type = (uint8_t)LT_NC_NOC_CMD_WR;
    t.st = at(0u, 0u);
    t.end = at(0u, 0u);
    CHEQI(lt_tnbdt(&t, d, LT_MAX_NDST, &n), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOBCST);
    PASS();
}
TH_REG("noc", 12, "a read may not broadcast, nor a rectangle of DRAM", noc12)

/* ---- What a tile answers ---- */

static void noc13(void)
{
    lt_wclr();
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    CHEQI(lt_tncls(at(1u, 1u), 0u, 0u), LT_NA_L1);
    CHEQI(lt_tncls(at(1u, 1u), 0u, 1499135u), LT_NA_L1);
    CHEQI(lt_tncls(at(1u, 1u), 0u, 1499136u), LT_NA_NONE);
    CHEQI(lt_tncls(at(1u, 1u), 0u, 0xFFB20000u), LT_NA_NIU);
    CHEQI(lt_tncls(at(1u, 1u), 1u, 0xFFB30000u), LT_NA_NIU);
    CHEQI(lt_tncls(at(1u, 1u), 1u, 0xFFB20000u), LT_NA_MMIO);
    CHEQI(lt_tncls(at(5u, 5u), 0u, 0x7FFFFFFFu), LT_NA_DRAM);
    CHEQI(lt_tncls(at(5u, 5u), 0u, 0xFFFB20000ull), LT_NA_NIU);
    CHEQI(lt_tncls(at(1u, 1u), 0u, 0x1000000000ull), LT_NA_NONE);
    PASS();
}
TH_REG("noc", 13, "an address inside a tile is L1, DRAM, its NIU or nothing",
       noc13)

static void noc14(void)
{
    lt_wclr();
    CHEQI(lt_tnini(LT_NP_BLACK), LT_OK);
    CHEQI(lt_tncls(at(1u, 2u), 0u, 1572863u), LT_NA_L1);
    CHEQI(lt_tncls(at(1u, 2u), 0u, 1572864u), LT_NA_NONE);
    CHEQI(lt_tncls(at(1u, 2u), 0u, 0xFFB20000u), LT_NA_NIU);
    CHEQI(lt_tncls(at(1u, 1u), 0u, 524287u), LT_NA_L1);
    CHEQI(lt_tncls(at(8u, 0u), 0u, 0xFFFFFFFFFFB20000ull), LT_NA_NIU);
    CHEQI(lt_tncls(at(0u, 5u), 0u, 0xFFB20000u), LT_NA_DRAM);
    PASS();
}
TH_REG("noc", 14, "Blackhole answers a wider address and a bigger L1", noc14)

static void noc15(void)
{
    static uint8_t l1[256];

    lt_wclr();
    CHEQI(lt_tnbak(at(1u, 1u), 0u, sizeof l1, l1), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOUP);
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    CHEQI(lt_tnbak(at(1u, 1u), 0u, sizeof l1, l1), LT_OK);
    CHEQI(lt_tnbak(at(0u, 3u), 0u, sizeof l1, l1), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOADDR);
    CHEQI(lt_tnbak(at(1u, 1u), 1499000u, 1000u, l1), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOADDR);
    CHEQI(lt_tnbak(at(10u, 0u), 0u, sizeof l1, l1), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOTILE);
    PASS();
}
TH_REG("noc", 15, "memory attaches inside the region the tile answers", noc15)

/* ---- The transactions ---- */

static void noc16(void)
{
    static uint8_t l1[64];
    lt_tntx_t t;
    uint32_t  v = 0u;

    lt_wclr();
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    CHEQI(lt_tnbak(at(2u, 3u), 0u, sizeof l1, l1), LT_OK);
    memset(&t, 0, sizeof t);
    t.type = (uint8_t)LT_NC_NOC_CMD_WR;
    t.end = at(2u, 3u);
    t.addr = 16u;
    t.len = 4u;
    v = 0xDEADBEEFu;
    CHEQI(lt_tnwr(&t, &v), LT_OK);
    t.type = (uint8_t)LT_NC_NOC_CMD_RD;
    v = 0u;
    CHEQI(lt_tnrd(&t, &v), LT_OK);
    CHEQX(v, 0xDEADBEEFu);
    CHEQX(l1[16], 0xEFu);
    PASS();
}
TH_REG("noc", 16, "a write then a read reach the same bytes of one tile", noc16)

static void noc17(void)
{
    static uint8_t a[32];
    static uint8_t b[32];
    lt_tntx_t t;
    uint32_t  v = 0x12345678u;

    lt_wclr();
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    CHEQI(lt_tnbak(at(1u, 1u), 0u, sizeof a, a), LT_OK);
    CHEQI(lt_tnbak(at(2u, 1u), 0u, sizeof b, b), LT_OK);
    memset(&t, 0, sizeof t);
    t.type = (uint8_t)LT_NC_NOC_CMD_WR;
    t.mcast = 1u;
    t.st = at(1u, 1u);
    t.end = at(2u, 1u);
    t.addr = 0u;
    t.len = 4u;
    CHEQI(lt_tnwr(&t, &v), LT_OK);
    CHEQX(a[0], 0x78u);
    CHEQX(b[0], 0x78u);
    PASS();
}
TH_REG("noc", 17, "one broadcast write lands in every tile of the rectangle",
       noc17)

static void noc18(void)
{
    static uint8_t l1[64];
    lt_tntx_t t;
    uint32_t  v = 0u;

    lt_wclr();
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    CHEQI(lt_tnbak(at(1u, 1u), 0u, sizeof l1, l1), LT_OK);
    memset(&t, 0, sizeof t);
    t.end = at(1u, 1u);
    t.len = 4u;
    t.type = (uint8_t)LT_NC_NOC_CMD_RSVD;
    CHEQI(lt_tnchk(&t), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOTYPE);
    t.type = (uint8_t)LT_NC_NOC_CMD_AT;
    CHEQI(lt_tnchk(&t), LT_EHOLE);
    CHEQI(lastw(), LT_W_NNOATOM);
    t.type = (uint8_t)LT_NC_NOC_CMD_RD;
    t.len = 8193u;
    CHEQI(lt_tnrd(&t, &v), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOLEN);
    t.len = 8192u;
    CHEQI(lt_tnrd(&t, &v), LT_EHOLE);
    CHEQI(lastw(), LT_W_NNOBAK);
    PASS();
}
TH_REG("noc", 18, "the reserved type, the atomics and an over-long read refuse",
       noc18)

static void noc19(void)
{
    lt_tntx_t t;
    uint32_t  v = 0u;

    lt_wclr();
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    memset(&t, 0, sizeof t);
    t.type = (uint8_t)LT_NC_NOC_CMD_WR;
    t.end = at(1u, 1u);
    t.addr = 0xFFB20000u;
    t.len = 8u;
    CHEQI(lt_tnwr(&t, &v), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOLEN);
    t.len = 4u;
    CHEQI(lt_tnwr(&t, &v), LT_EHOLE);
    CHEQI(lastw(), LT_W_NNONIU);
    t.addr = 0xFFB20002u;
    CHEQI(lt_tnwr(&t, &v), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOALGN);
    t.addr = 1499136u;
    CHEQI(lt_tnwr(&t, &v), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOADDR);
    PASS();
}
TH_REG("noc", 19, "an NIU access is four aligned bytes and is not modelled",
       noc19)

static void noc20(void)
{
    lt_tntx_t t;
    uint32_t  v = 0u;

    lt_wclr();
    CHEQI(lt_tnini(LT_NP_BLACK), LT_OK);
    memset(&t, 0, sizeof t);
    t.type = (uint8_t)LT_NC_NOC_CMD_WR;
    t.end = at(1u, 2u);
    t.addr = 0u;
    t.len = 16385u;
    CHEQI(lt_tnwr(&t, &v), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOLEN);
    t.len = 4u;
    t.inl = 1u;
    CHEQI(lt_tnwr(&t, &v), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOTYPE);
    PASS();
}
TH_REG("noc", 20, "Blackhole carries 16384 bytes and no inline write to L1",
       noc20)

/* ---- The window in bar 0 reaching a tile ---- */

static void place(uint32_t bar, uint64_t a)
{
    (void)lt_tpcwr((LT_PC_CFG0_BASE_ADDRESS_0 & 0xFFFFu) + 4u * bar, 4u,
                   (uint32_t)a);
    (void)lt_tpcwr((LT_PC_CFG0_BASE_ADDRESS_0 & 0xFFFFu) + 4u * bar + 4u, 4u,
                   (uint32_t)(a >> 32));
}

static int start(void)
{
    lt_tprst();
    if (lt_tpini(LT_TT_WORM) != LT_OK) return 0;
    place(LT_TP_BAR_WIN, TT_B0);
    place(LT_TP_BAR_CTL, TT_B2);
    place(LT_TP_BAR_NOC, TT_B4W);
    (void)lt_tpcwr(LT_PC_CFG0_COMMAND & 0xFFFFu, 2u,
                   lt_tmsk(LT_PC_B_CMD_MEMORY) | lt_tmsk(LT_PC_B_CMD_MASTER));
    return lt_tpup();
}

static void aim(uint32_t win, uint32_t x, uint32_t y, uint64_t hi)
{
    uint32_t lo = (uint32_t)(hi & 0xFFFFu);

    (void)lt_twcwr(win * 8u, lo | (x << 16) | (y << 22));
    (void)lt_twcwr(win * 8u + 4u, 0u);
}

static void noc21(void)
{
    static uint8_t l1[4096];

    lt_wclr();
    lt_tnrst();
    CHECK(start());
    aim(0u, 3u, 4u, 0u);
    CHEQI(lt_tpwr(TT_B0 + 0x40u, 4u, 0x11223344u), LT_EHOLE);
    CHEQI(lastw(), LT_W_TNONOC);
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    CHEQI(lt_tnbak(at(3u, 4u), 0u, sizeof l1, l1), LT_OK);
    CHEQI(lt_tpwr(TT_B0 + 0x40u, 4u, 0x11223344u), LT_OK);
    CHEQX(lt_tprd(TT_B0 + 0x40u, 4u), 0x11223344u);
    CHEQX(l1[0x40], 0x44u);
    PASS();
}
TH_REG("noc", 21, "a bar 0 window write reaches the tile it is aimed at",
       noc21)

static void noc22(void)
{
    static uint8_t l1[4096];

    lt_wclr();
    lt_tnrst();
    CHECK(start());
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    CHEQI(lt_tnbak(at(3u, 4u), 0u, sizeof l1, l1), LT_OK);
    aim(1u, 3u, 4u, 0u);
    CHEQI(lt_tpwr(TT_B0 + 0x100000u + 0x2000u, 4u, 0x55667788u), LT_EHOLE);
    CHEQI(lastw(), LT_W_NNOBAK);
    aim(2u, 0u, 2u, 0u);
    CHEQI(lt_tpwr(TT_B0 + 0x200000u, 4u, 0u), LT_EBAD);
    CHEQI(lastw(), LT_W_NNOADDR);
    PASS();
}
TH_REG("noc", 22, "a window past the memory attached says which tile and where",
       noc22)

static void noc23(void)
{
    uint32_t n = 0u;

    lt_wclr();
    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    CHSTR(lt_tnsrc(), "tt-isa/Diagrams/Src/NoC.lua:TileLabel");
    CHEQI(lt_tnpt(), LT_NP_WORM);
    for (uint32_t i = 0u; i < lt_noc_cstn; i++)
        if (lt_noc_cst[i].src[0] != '\0') n++;
    CHEQI(n, lt_noc_cstn);
    CHEQI(lt_tnfld(0x0000000FFB20000ull, LT_NB_WH_UNI_ADDR), 0xFFB20000ull);
    CHEQI(lt_tnfld(3ull << 36, LT_NB_WH_UNI_X), 3u);
    PASS();
}
TH_REG("noc", 23, "every fact in the table names where it was read", noc23)

static const lt_dprp_t *tprop(const char *name)
{
    for (uint32_t i = 0u; i < lt_tnnp(); i++) {
        const lt_dprp_t *r = lt_tnpr(i);

        if (r != NULL && strcmp(r->name, name) == 0) return r;
    }
    return NULL;
}

static void noc24(void)
{
    const lt_dprp_t *r;

    CHEQI(lt_tnini(LT_NP_WORM), LT_OK);
    CHECK(lt_tnnp() > 0u);
    r = tprop("vendor_id");
    CHECK(r != NULL && r->known && r->kind == LT_DP_TTDEV);
    CHEQI(r->val, 0x1e52);
    r = tprop("device_id");
    CHECK(r != NULL && r->known);
    CHEQI(r->val, 0x401e);
    r = tprop("subsystem_id");
    CHECK(r != NULL && !r->known);
    CHECK(tprop("gfx_target_version") == NULL);
    CHEQI(lt_tnini(LT_NP_BLACK), LT_OK);
    r = tprop("device_id");
    CHECK(r != NULL && r->known);
    CHEQI(r->val, 0xb140);
    lt_tnrst();
    CHEQI(lt_tnnp(), 0);
    PASS();
}
TH_REG("noc", 24, "a part carries what tt-umd asks of it and refuses the rest by name", noc24)
