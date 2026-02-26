/*
 * lt_ttbar.c — the three base address registers this function claims and what
 * an address that lands in one of them turns out to be. Bar 0 is not one
 * aperture but a row of configurable windows with the array that aims them
 * sitting above the last of them, so decoding is two steps.
 *
 * (c) 2026 Zane Hambly.
 */

#include "ttp.h"
#include <assert.h>

/* ---- Which slot is what ---- */

static uint64_t bar0sz(void)
{
    assert(LT_TE_WH_BAR0_BYTES == LT_TE_BH_BAR0_BYTES);
    assert(LT_TS.part < LT_TT_COUNT);

    return LT_TE_WH_BAR0_BYTES;   /* per tt-isa WormholeB0/PCIExpressTile/README.md */
}

static uint64_t bar4sz(void)
{
    assert(LT_TS.part > LT_TT_NONE);
    assert(LT_TS.part < LT_TT_COUNT);

    if (LT_TS.part == LT_TT_BLACK)
        return LT_TE_BH_BAR4_BYTES;   /* per tt-isa BlackholeA0/PCIExpressTile/README.md */
    return LT_TE_WH_BAR4_BYTES;       /* per tt-isa WormholeB0/PCIExpressTile/README.md */
}

lt_res_t
lt_tslot(void)
{
    lt_tslt_t *s = LT_TS.slot;
    uint32_t   pf = LT_PC_BAR_MEM_TYPE_64 | lt_tmsk(LT_PC_B_BAR_MEM_PREFETCH);

    assert(LT_MAX_TBAR == LT_PC_STD_NUM_BARS);
    assert(LT_TP_BAR_NOC + 1u < LT_MAX_TBAR);

    if (LT_TS.part <= LT_TT_NONE || LT_TS.part >= LT_TT_COUNT)
        return LT_WHY(LT_W_TNOPART, LT_EBAD, "slot", 0u,
                      (uint32_t)LT_TS.part, 0u);
    s[LT_TP_BAR_WIN].size = bar0sz();
    s[LT_TP_BAR_WIN].lo   = pf;
    s[LT_TP_BAR_WIN].wide = 1u;
    s[LT_TP_BAR_WIN + 1u].tail = 1u;

    s[LT_TP_BAR_CTL].size = LT_TE_WH_BAR2_BYTES;
    s[LT_TP_BAR_CTL].lo   = LT_PC_BAR_MEM_TYPE_64;
    s[LT_TP_BAR_CTL].wide = 1u;
    s[LT_TP_BAR_CTL + 1u].tail = 1u;

    s[LT_TP_BAR_NOC].size = bar4sz();
    s[LT_TP_BAR_NOC].lo   = pf;
    s[LT_TP_BAR_NOC].wide = 1u;
    s[LT_TP_BAR_NOC + 1u].tail = 1u;
    return LT_OK;
}

/* ---- Where one slot's dword sits, and which bits of it move ---- */

static uint32_t at(uint32_t bar)
{
    assert(bar < LT_MAX_TBAR);
    assert(LT_PC_CFG0_BASE_ADDRESS_0 >> 16 == 4u);

    return (LT_PC_CFG0_BASE_ADDRESS_0 & 0xFFFFu) + 4u * bar;
}

static uint64_t amask(uint64_t size)
{
    assert((size & (size - 1u)) == 0u);
    assert(size == 0u || size >= 16u);

    if (size == 0u) return 0u;
    return ~(size - 1ull) & ~0xFull;
}

void
lt_tbwm(void)
{
    assert(LT_MAX_TBAR == 6u);
    assert(LT_PC_BAR_SPACE_MEMORY == 0u);

    for (uint32_t i = 0u; i < LT_MAX_TBAR; i++) {
        const lt_tslt_t *s = &LT_TS.slot[i];
        uint64_t m;

        if (s->tail != 0u) {
            m = amask(LT_TS.slot[i - 1u].size);
            lt_twm(at(i), 4u, (uint32_t)(m >> 32), 0u);
            continue;
        }
        if (s->size == 0u) { lt_twm(at(i), 4u, 0u, 0u); continue; }
        m = amask(s->size);
        lt_twm(at(i), 4u, (uint32_t)m, 0u);
        lt_tp32(at(i), 4u, s->lo);
    }
}

/* ---- What the header now says ---- */

uint64_t
lt_tpbsz(uint32_t bar)
{
    assert(LT_MAX_TBAR == 6u);
    assert(LT_TP_CFG_BYTES > 0u);

    if (bar >= LT_MAX_TBAR) return 0u;
    return LT_TS.slot[bar].size;
}

uint64_t
lt_tpbat(uint32_t bar)
{
    uint64_t v;

    assert(LT_MAX_TBAR == 6u);
    assert(LT_TP_CFG_BYTES > 0u);

    if (bar >= LT_MAX_TBAR || LT_TS.slot[bar].size == 0u) return 0u;
    v = (uint64_t)lt_tg32(at(bar), 4u);
    if (LT_TS.slot[bar].wide != 0u)
        v |= (uint64_t)lt_tg32(at(bar + 1u), 4u) << 32;
    return v & amask(LT_TS.slot[bar].size);
}

int
lt_tpmen(void)
{
    assert(LT_PC_B_CMD_MEMORY == 0x00010001u);
    assert(LT_TP_CFG_BYTES > 0u);

    return LT_TS.up != 0u
        && (lt_tfld(lt_tg32(LT_PC_CFG0_COMMAND & 0xFFFFu, 2u),
                    LT_PC_B_CMD_MEMORY, 0u) != 0u);
}

int
lt_tpbme(void)
{
    assert(LT_PC_B_CMD_MASTER == 0x00010002u);
    assert(LT_TP_CFG_BYTES > 0u);

    return LT_TS.up != 0u
        && (lt_tfld(lt_tg32(LT_PC_CFG0_COMMAND & 0xFFFFu, 2u),
                    LT_PC_B_CMD_MASTER, 0u) != 0u);
}

/* ---- Inside bar 0 ---- */

static int inrng(uint64_t off, uint64_t base, uint64_t n)
{
    assert(n > 0u);
    assert(base + n > base);

    return off >= base && off - base < n;
}

static void sub0(uint64_t off, lt_tacc_t *t)
{
    uint32_t ca = LT_TS.cfgat;

    assert(t != NULL);
    assert(LT_TS.cfgn > 0u);

    t->off = off;
    if (off < LT_TS.span) { t->apr = LT_TA_WIN; return; }
    if (inrng(off, ca, LT_TS.cfgn)) {
        t->off = off - ca;
        t->apr = (LT_TS.strd != 0u && t->off >= LT_TS.strd)
                 ? LT_TA_STRD : LT_TA_TCFG;
        return;
    }
    if (LT_TS.part == LT_TT_WORM) {
        if (inrng(off, LT_TE_WH_NIU0_AT, LT_TE_WH_NIU_BYTES))
            { t->off = off - LT_TE_WH_NIU0_AT; t->apr = LT_TA_NIU0; return; }
        if (inrng(off, LT_TE_WH_NIU1_AT, LT_TE_WH_NIU_BYTES))
            { t->off = off - LT_TE_WH_NIU1_AT; t->apr = LT_TA_NIU1; return; }
        if (inrng(off, LT_TE_WH_ARC_AT, LT_TE_WH_ARC_BYTES))
            { t->off = off - LT_TE_WH_ARC_AT; t->apr = LT_TA_ARC; return; }
    } else {
        if (inrng(off, LT_TE_BH_NIU0_AT, LT_TE_BH_NIU_BYTES))
            { t->off = off - LT_TE_BH_NIU0_AT; t->apr = LT_TA_NIU0; return; }
        if (inrng(off, LT_TE_BH_NIU1_AT, LT_TE_BH_NIU_BYTES))
            { t->off = off - LT_TE_BH_NIU1_AT; t->apr = LT_TA_NIU1; return; }
    }
    t->apr = LT_TA_RSVD;
}

/* ---- Inside bar 2 ---- */

static lt_res_t sub2(uint64_t off, uint32_t len, lt_tacc_t *t)
{
    assert(t != NULL);
    assert(LT_TE_WH_BAR2_GRAN == 4u);

    t->off = off;
    t->apr = LT_TA_CTL;
    if (LT_TS.part != LT_TT_WORM) return LT_OK;
    if (len != LT_TE_WH_BAR2_GRAN || (off % LT_TE_WH_BAR2_GRAN) != 0u)
        return LT_WHY(LT_W_TBAR2W, LT_EBAD, "bar2", LT_TP_BAR_CTL,
                      (uint32_t)off, len);
    if (off < LT_TE_WH_DMA_BYTES) { t->apr = LT_TA_DMA; return LT_OK; }
    if (inrng(off, LT_TE_WH_DMACH_AT, LT_TE_WH_DMACH_BYTES)) {
        t->off = off - LT_TE_WH_DMACH_AT;
        t->apr = LT_TA_DMACH;
        return LT_OK;
    }
    if (inrng(off, LT_TE_WH_IATU_AT, LT_TE_WH_IATU_BYTES)) {
        t->off = off - LT_TE_WH_IATU_AT;
        t->apr = LT_TA_IATU;
    }
    return LT_OK;
}

/* ---- Inside bar 4 ---- */

static void sub4(uint64_t off, lt_tacc_t *t)
{
    assert(t != NULL);
    assert(LT_TE_WH_BAR4_ALIAS + LT_TE_WH_BAR4_BYTES == LT_TE_WH_BAR0_BYTES);

    if (LT_TS.part == LT_TT_WORM) {
        sub0(off + LT_TE_WH_BAR4_ALIAS, t);
        return;
    }
    t->off = off % LT_TE_BH_C3_BYTES;
    t->win = LT_TE_BH_BAR4_WIN + (uint32_t)(off / LT_TE_BH_C3_BYTES);
    t->apr = LT_TA_WIN;
}

/* ---- One address off the bus ---- */

lt_res_t
lt_tpdec(uint64_t addr, uint32_t len, lt_tacc_t *t)
{
    assert(t != NULL);
    assert(LT_MAX_TBAR == 6u);

    t->off = 0u;
    t->bar = LT_MAX_TBAR;
    t->win = LT_MAX_TWIN;
    t->len = len;
    t->apr = LT_TA_NONE;
    if (LT_TS.up == 0u)
        return LT_WHY(LT_W_PNOINIT, LT_EBAD, "decode", 0u, (uint32_t)addr, len);
    if (len == 0u || len > 8u)
        return LT_WHY(LT_W_PBARSZ, LT_EBAD, "decode", 0u, (uint32_t)addr, len);
    if (!lt_tpmen())
        return LT_WHY(LT_W_PNODEC, LT_EBAD, "decode", 0u,
                      (uint32_t)(addr >> 32), (uint32_t)addr);
    for (uint32_t i = 0u; i < LT_MAX_TBAR; i++) {
        uint64_t base = lt_tpbat(i);
        uint64_t off;

        if (LT_TS.slot[i].size == 0u || base == 0u) continue;
        if (addr < base || addr - base >= LT_TS.slot[i].size) continue;
        off = addr - base;
        if (off + len > LT_TS.slot[i].size)
            return LT_WHY(LT_W_PBARSZ, LT_EBAD, "decode", i, (uint32_t)off,
                          (uint32_t)LT_TS.slot[i].size);
        t->bar = i;
        if (i == LT_TP_BAR_CTL) return sub2(off, len, t);
        if (i == LT_TP_BAR_NOC) { sub4(off, t); return lt_twndx(t); }
        sub0(off, t);
        return lt_twndx(t);
    }
    return LT_WHY(LT_W_PNOBAR, LT_EBAD, "decode", 0u, (uint32_t)(addr >> 32),
                  (uint32_t)addr);
}
