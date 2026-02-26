/*
 * lt_ttcfg.c — the Tenstorrent function's configuration space. The same byte
 * image with a writable mask and a write-one-to-clear mask beside it that the
 * first function uses, over a different declaration.
 *
 * (c) 2026 Zane Hambly.
 */

#include "ttp.h"
#include <string.h>
#include <assert.h>

/* ---- State ---- */

lt_tpst_t LT_TS;

/* ---- Fields ---- */

uint64_t
lt_tfld(uint64_t w, uint32_t b, uint32_t base)
{
    uint32_t lo = (b & 0xFFFFu) + base, n = b >> 16;

    assert(n >= 1u && n <= 64u);
    assert(lo < 64u);

    if (lo >= 64u) return 0u;
    if (n >= 64u) return w >> lo;
    return (w >> lo) & ((1ull << n) - 1ull);
}

uint32_t
lt_tput(uint32_t w, uint32_t b, uint32_t v)
{
    uint32_t lo = b & 0xFFFFu, n = b >> 16;
    uint32_t m = (n >= 32u) ? 0xFFFFFFFFu : ((1u << n) - 1u) << lo;

    assert(n >= 1u && n <= 32u);
    assert(lo < 32u);

    return (w & ~m) | ((v << lo) & m);
}

uint32_t
lt_tmsk(uint32_t b)
{
    assert((b >> 16) >= 1u);
    assert((b & 0xFFFFu) < 32u);

    return lt_tput(0u, b, 0xFFFFFFFFu);
}

/* ---- The image, little endian, addressed as bytes ---- */

uint32_t
lt_tg32(uint32_t off, uint32_t len)
{
    uint32_t v = 0u;

    assert(len >= 1u && len <= 4u);
    assert(off + len <= LT_TP_CFG_BYTES);

    for (uint32_t i = 0u; i < len && i < 4u; i++)
        v |= (uint32_t)LT_TS.cfg[off + i] << (8u * i);
    return v;
}

void
lt_tp32(uint32_t off, uint32_t len, uint32_t v)
{
    assert(len >= 1u && len <= 4u);
    assert(off + len <= LT_TP_CFG_BYTES);

    for (uint32_t i = 0u; i < len && i < 4u; i++)
        LT_TS.cfg[off + i] = (uint8_t)(v >> (8u * i));
}

void
lt_twm(uint32_t off, uint32_t len, uint32_t w, uint32_t c)
{
    assert(len >= 1u && len <= 4u);
    assert(off + len <= LT_TP_CFG_BYTES);

    for (uint32_t i = 0u; i < len && i < 4u; i++) {
        LT_TS.wm[off + i] = (uint8_t)(w >> (8u * i));
        LT_TS.cm[off + i] = (uint8_t)(c >> (8u * i));
    }
}

/* ---- Which part this is ---- */

static uint32_t devid(lt_tprt_t p)
{
    assert(p > LT_TT_NONE && p < LT_TT_COUNT);
    assert(LT_TP_DEV_WORMHOLE != LT_TP_DEV_BLACKHOLE);

    switch (p) {
    case LT_TT_WORM:  return LT_TP_DEV_WORMHOLE;   /* per tt-umd pci_ids.h:13 */
    case LT_TT_BLACK: return LT_TP_DEV_BLACKHOLE;  /* per tt-umd pci_ids.h:14 */
    case LT_TT_NONE:
    case LT_TT_COUNT:
    default:          return 0u;
    }
}

static uint32_t speed(lt_tprt_t p)
{
    assert(p > LT_TT_NONE && p < LT_TT_COUNT);
    assert(LT_TP_WH_LNK_SPEED < LT_TP_BH_LNK_SPEED);

    switch (p) {
    case LT_TT_WORM:  return LT_TP_WH_LNK_SPEED;
    case LT_TT_BLACK: return LT_TP_BH_LNK_SPEED;
    case LT_TT_NONE:
    case LT_TT_COUNT:
    default:          return 0u;
    }
}

/* ---- The type 0 header ---- */

static void header(void)
{
    uint32_t cls = (uint32_t)LT_TP_CLASS_ACCEL << 16;

    assert(LT_TP_CFG_BYTES == LT_PC_CFG_SPACE_EXP_SIZE);
    assert(LT_TP_HEADER_TYPE == LT_PC_HDR_TYPE_NORMAL);

    lt_tp32(LT_PC_CFG0_VENDOR_ID & 0xFFFFu, 2u, LT_TP_VENDOR_ID);
    lt_tp32(LT_PC_CFG0_DEVICE_ID & 0xFFFFu, 2u, devid(LT_TS.part));
    lt_tp32(LT_PC_CFG0_CLASS_REVISION & 0xFFFFu, 4u, cls);
    lt_tp32(LT_PC_CFG0_HEADER_TYPE & 0xFFFFu, 1u, LT_TP_HEADER_TYPE);
    lt_tp32(LT_PC_CFG0_SUBSYSTEM_VENDOR_ID & 0xFFFFu, 2u, LT_TP_SUBSYS_VENDOR);
    lt_tp32(LT_PC_CFG0_SUBSYSTEM_ID & 0xFFFFu, 2u, LT_TP_SUBSYS_ID);
    lt_tp32(LT_PC_CFG0_CAPABILITY_LIST & 0xFFFFu, 1u, LT_TP_CAP_FIRST);
    lt_tp32(LT_PC_CFG0_STATUS & 0xFFFFu, 2u, lt_tmsk(LT_PC_B_STA_CAP_LIST));
    lt_tp32(LT_PC_CFG0_ROM_ADDRESS & 0xFFFFu, 4u, 0u);

    lt_twm(LT_PC_CFG0_COMMAND & 0xFFFFu, 2u,
           lt_tmsk(LT_PC_B_CMD_MEMORY) | lt_tmsk(LT_PC_B_CMD_MASTER)
           | lt_tmsk(LT_PC_B_CMD_PARITY) | lt_tmsk(LT_PC_B_CMD_SERR)
           | lt_tmsk(LT_PC_B_CMD_INTX_DISABLE), 0u);
    lt_twm(LT_PC_CFG0_STATUS & 0xFFFFu, 2u, 0u,
           lt_tmsk(LT_PC_B_STA_PARITY) | lt_tmsk(LT_PC_B_STA_SIG_TARGET_ABORT)
           | lt_tmsk(LT_PC_B_STA_REC_TARGET_ABORT)
           | lt_tmsk(LT_PC_B_STA_REC_MASTER_ABORT)
           | lt_tmsk(LT_PC_B_STA_SIG_SYSTEM_ERROR)
           | lt_tmsk(LT_PC_B_STA_DETECTED_PARITY));
    lt_twm(LT_PC_CFG0_CACHE_LINE_SIZE & 0xFFFFu, 1u, 0xFFu, 0u);
    lt_twm(LT_PC_CFG0_INTERRUPT_LINE & 0xFFFFu, 1u, 0xFFu, 0u);
}

/* ---- Coming up ---- */

lt_res_t
lt_tpini(lt_tprt_t p)
{
    lt_res_t r;

    assert(LT_TP_VENDOR_ID == 0x1e52u);   /* per tt-umd cpuset_lib.hpp:59 */
    assert(LT_TP_MSIX_NVEC == 0u);

    if (p <= LT_TT_NONE || p >= LT_TT_COUNT)
        return LT_WHY(LT_W_TNOPART, LT_EBAD, "part", 0u, (uint32_t)p, 0u);
    memset(&LT_TS, 0, sizeof LT_TS);
    LT_TS.part = p;
    r = lt_tslot();
    if (r != LT_OK) return r;
    r = lt_tmkcl();
    if (r != LT_OK) return r;
    header();
    lt_tbwm();
    lt_tcaps();
    LT_TS.up = 1u;
    return LT_OK;
}

void
lt_tprst(void)
{
    assert(LT_MAX_TBAR == 6u);
    assert(LT_TP_CFG_BYTES == 4096u);

    memset(&LT_TS, 0, sizeof LT_TS);
}

int
lt_tpup(void)
{
    assert(LT_TP_CFG_BYTES > 0u);
    assert(LT_MAX_TBAR > 0u);

    return LT_TS.up != 0u;
}

lt_tprt_t
lt_tpart(void)
{
    assert(LT_TS.part < LT_TT_COUNT);
    assert(LT_TP_CFG_BYTES == 4096u);

    return LT_TS.part;
}

uint32_t
lt_tpspd(void)
{
    assert(LT_TP_EXP_LNK_WIDTH == 16u);
    assert(LT_TP_EXP_VERS == 2u);

    return speed(LT_TS.part);
}

/* ---- One access ---- */

static int width(uint32_t off, uint32_t len)
{
    assert(len <= 4u);
    assert(LT_TP_CFG_BYTES % 4u == 0u);

    if (len != 1u && len != 2u && len != 4u) return 0;
    return (off % len) == 0u;
}

uint32_t
lt_tpcrd(uint32_t off, uint32_t len)
{
    assert(LT_TP_CFG_BYTES == 4096u);
    assert(LT_MAX_TBAR == 6u);

    if (LT_TS.up == 0u) {
        (void)LT_WHY(LT_W_PNOINIT, LT_EBAD, "read", 0u, off, len);
        return 0xFFFFFFFFu;
    }
    if (!width(off, len)) {
        (void)LT_WHY(LT_W_PCFGW, LT_EBAD, "read", 0u, off, len);
        return 0xFFFFFFFFu;
    }
    if (off + len > LT_TP_CFG_BYTES) {
        (void)LT_WHY(LT_W_PCFGOFF, LT_EBAD, "read", 0u, off, LT_TP_CFG_BYTES);
        return 0xFFFFFFFFu;
    }
    return lt_tg32(off, len);
}

lt_res_t
lt_tpcwr(uint32_t off, uint32_t len, uint32_t v)
{
    assert(LT_TP_CFG_BYTES == 4096u);
    assert(LT_MAX_TBAR == 6u);

    if (LT_TS.up == 0u)
        return LT_WHY(LT_W_PNOINIT, LT_EBAD, "write", 0u, off, len);
    if (!width(off, len))
        return LT_WHY(LT_W_PCFGW, LT_EBAD, "write", 0u, off, len);
    if (off + len > LT_TP_CFG_BYTES)
        return LT_WHY(LT_W_PCFGOFF, LT_EBAD, "write", 0u, off, LT_TP_CFG_BYTES);

    for (uint32_t i = 0u; i < len && i < 4u; i++) {
        uint32_t in  = (v >> (8u * i)) & 0xFFu;
        uint32_t old = LT_TS.cfg[off + i];
        uint32_t w   = LT_TS.wm[off + i];
        uint32_t c   = LT_TS.cm[off + i];

        LT_TS.cfg[off + i] = (uint8_t)((old & ~w & ~c) | (in & w)
                                       | (old & c & ~in));
    }
    return LT_OK;
}
