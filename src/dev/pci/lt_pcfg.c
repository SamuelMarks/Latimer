/*
 * lt_pcfg.c — configuration space. A byte image with a writable mask and a
 * write-one-to-clear mask beside it, so a read-only field stays read-only at
 * every width and nothing has to know which register a byte belongs to.
 *
 * (c) 2026 Zane Hambly.
 */

#include "pci.h"
#include <string.h>
#include <assert.h>

/* ---- State ---- */

lt_pcst_t LT_PS;

/* ---- Fields ---- */

uint32_t
lt_pfld(uint32_t w, uint32_t b)
{
    uint32_t lo = b & 0xFFFFu, n = b >> 16;

    assert(n >= 1u && n <= 32u);
    assert(lo < 32u);

    if (n >= 32u) return w >> lo;
    return (w >> lo) & ((1u << n) - 1u);
}

uint32_t
lt_pput(uint32_t w, uint32_t b, uint32_t v)
{
    uint32_t lo = b & 0xFFFFu, n = b >> 16;
    uint32_t m = (n >= 32u) ? 0xFFFFFFFFu : ((1u << n) - 1u) << lo;

    assert(n >= 1u && n <= 32u);
    assert(lo < 32u);

    return (w & ~m) | ((v << lo) & m);
}

uint32_t
lt_pmsk(uint32_t b)
{
    assert((b >> 16) >= 1u);
    assert((b & 0xFFFFu) < 32u);

    return lt_pput(0u, b, 0xFFFFFFFFu);
}

/* ---- The image, little endian, addressed as bytes ---- */

uint32_t
lt_pg32(uint32_t off, uint32_t len)
{
    uint32_t v = 0u;

    assert(len >= 1u && len <= 4u);
    assert(off + len <= LT_PD_CFG_BYTES);

    for (uint32_t i = 0u; i < len && i < 4u; i++)
        v |= (uint32_t)LT_PS.cfg[off + i] << (8u * i);
    return v;
}

void
lt_pp32(uint32_t off, uint32_t len, uint32_t v)
{
    assert(len >= 1u && len <= 4u);
    assert(off + len <= LT_PD_CFG_BYTES);

    for (uint32_t i = 0u; i < len && i < 4u; i++)
        LT_PS.cfg[off + i] = (uint8_t)(v >> (8u * i));
}

void
lt_pwm(uint32_t off, uint32_t len, uint32_t w, uint32_t c)
{
    assert(len >= 1u && len <= 4u);
    assert(off + len <= LT_PD_CFG_BYTES);

    for (uint32_t i = 0u; i < len && i < 4u; i++) {
        LT_PS.wm[off + i] = (uint8_t)(w >> (8u * i));
        LT_PS.cm[off + i] = (uint8_t)(c >> (8u * i));
    }
}

/* ---- The type 0 header ---- */

static void header(void)
{
    uint32_t cls = ((uint32_t)LT_PD_CLASS_DISPLAY_OTHER << 16) | LT_MD_REV_ID;

    assert(LT_PD_CFG_BYTES == LT_PC_CFG_SPACE_EXP_SIZE);
    assert(LT_PD_HEADER_TYPE == LT_PC_HDR_TYPE_NORMAL);

    lt_pp32(LT_PC_CFG0_VENDOR_ID & 0xFFFFu, 2u, LT_PD_VENDOR_ID);
    lt_pp32(LT_PC_CFG0_DEVICE_ID & 0xFFFFu, 2u, LT_PD_DEVICE_ID);
    lt_pp32(LT_PC_CFG0_CLASS_REVISION & 0xFFFFu, 4u, cls);
    lt_pp32(LT_PC_CFG0_HEADER_TYPE & 0xFFFFu, 1u, LT_PD_HEADER_TYPE);
    lt_pp32(LT_PC_CFG0_SUBSYSTEM_VENDOR_ID & 0xFFFFu, 2u, LT_PD_SUBSYS_VENDOR);
    lt_pp32(LT_PC_CFG0_SUBSYSTEM_ID & 0xFFFFu, 2u, LT_PD_SUBSYS_ID);
    lt_pp32(LT_PC_CFG0_CAPABILITY_LIST & 0xFFFFu, 1u, LT_PD_CAP_FIRST);
    lt_pp32(LT_PC_CFG0_STATUS & 0xFFFFu, 2u, lt_pmsk(LT_PC_B_STA_CAP_LIST));

    lt_pwm(LT_PC_CFG0_COMMAND & 0xFFFFu, 2u,
           (lt_pmsk(LT_PC_B_CMD_MEMORY)) | (lt_pmsk(LT_PC_B_CMD_MASTER))
           | (lt_pmsk(LT_PC_B_CMD_PARITY)) | (lt_pmsk(LT_PC_B_CMD_SERR))
           | (lt_pmsk(LT_PC_B_CMD_INTX_DISABLE)), 0u);
    lt_pwm(LT_PC_CFG0_STATUS & 0xFFFFu, 2u, 0u,
           (lt_pmsk(LT_PC_B_STA_PARITY)) | (lt_pmsk(LT_PC_B_STA_SIG_TARGET_ABORT))
           | (lt_pmsk(LT_PC_B_STA_REC_TARGET_ABORT))
           | (lt_pmsk(LT_PC_B_STA_REC_MASTER_ABORT))
           | (lt_pmsk(LT_PC_B_STA_SIG_SYSTEM_ERROR))
           | (lt_pmsk(LT_PC_B_STA_DETECTED_PARITY)));
    lt_pwm(LT_PC_CFG0_CACHE_LINE_SIZE & 0xFFFFu, 1u, 0xFFu, 0u);
    lt_pwm(LT_PC_CFG0_INTERRUPT_LINE & 0xFFFFu, 1u, 0xFFu, 0u);
}

/* ---- Coming up ---- */

lt_res_t
lt_pini(lt_dvst_t *d)
{
    assert(LT_PD_VENDOR_ID == 0x1002u);
    assert(LT_MAX_PVEC >= LT_PD_MSIX_NVEC);

    if (d == NULL) return LT_WHY(LT_W_PNOINIT, LT_EBAD, "function", 0u, 0u, 0u);

    memset(&LT_PS, 0, sizeof LT_PS);
    LT_PS.dev = d;
    lt_pslot();
    header();
    lt_pbwm();
    lt_pcaps();
    lt_pmxcl();
    LT_PS.up = 1u;
    lt_dvbm(d, 1u, 0u);
    return lt_prini();
}

void
lt_prst(void)
{
    assert(LT_MAX_PBAR == 6u);
    assert(LT_PD_CFG_BYTES == 4096u);

    if (LT_PS.dev != NULL) lt_dvbm(LT_PS.dev, 0u, 0u);
    memset(&LT_PS, 0, sizeof LT_PS);
}

int
lt_pup(void)
{
    assert(LT_PD_CFG_BYTES > 0u);
    assert(LT_MAX_PBAR > 0u);

    return LT_PS.up != 0u;
}

uint32_t
lt_pnflr(void)
{
    assert(LT_MAX_PBAR == 6u);
    assert(LT_PD_CAP_FIRST >= LT_PC_STD_HEADER_SIZEOF);

    return LT_PS.nflr;
}

/* ---- One access ---- */

static int width(uint32_t off, uint32_t len)
{
    assert(len <= 4u);
    assert(LT_PD_CFG_BYTES % 4u == 0u);

    if (len != 1u && len != 2u && len != 4u) return 0;
    return (off % len) == 0u;
}

uint32_t
lt_pcrd(uint32_t off, uint32_t len)
{
    assert(LT_PD_CFG_BYTES == 4096u);
    assert(LT_MAX_PBAR == 6u);

    if (LT_PS.up == 0u) {
        (void)LT_WHY(LT_W_PNOINIT, LT_EBAD, "read", 0u, off, len);
        return 0xFFFFFFFFu;
    }
    if (!width(off, len)) {
        (void)LT_WHY(LT_W_PCFGW, LT_EBAD, "read", 0u, off, len);
        return 0xFFFFFFFFu;
    }
    if (off + len > LT_PD_CFG_BYTES) {
        (void)LT_WHY(LT_W_PCFGOFF, LT_EBAD, "read", 0u, off, LT_PD_CFG_BYTES);
        return 0xFFFFFFFFu;
    }
    return lt_pg32(off, len);
}

/* ---- What a write means once the bytes have landed ---- */

static int hits(uint32_t off, uint32_t len, uint32_t at)
{
    assert(len >= 1u && len <= 4u);
    assert(at < LT_PD_CFG_BYTES);

    return off <= at && at < off + len;
}

static lt_res_t after(uint32_t off, uint32_t len, uint32_t v, uint32_t ctl)
{
    uint32_t b  = LT_PC_B_EXP_DEVCTL_BCR_FLR & 0xFFFFu;
    uint32_t at = LT_PD_CAP_EXP_AT + (LT_PC_EXP_DEVCTL & 0xFFFFu) + b / 8u;

    assert(LT_PD_CAP_EXP_AT + LT_PC_Z_EXP <= LT_PC_CFG_SPACE_SIZE);
    assert(LT_PD_EXT_REBAR_AT + LT_PC_Z_REBAR <= LT_PD_CFG_BYTES);

    if (hits(off, len, LT_PC_CFG0_COMMAND & 0xFFFFu))
        lt_dvbm(LT_PS.dev, 1u, (uint32_t)lt_pbme());
    if (hits(off, len, at)
        && ((v >> (8u * (at - off))) & (1u << (b % 8u))) != 0u)
        return lt_pflr();
    if (hits(off, len, LT_PD_EXT_REBAR_AT + 8u)) return lt_prbar(ctl);
    return LT_OK;
}

lt_res_t
lt_pcwr(uint32_t off, uint32_t len, uint32_t v)
{
    uint32_t ctl;

    assert(LT_PD_CFG_BYTES == 4096u);
    assert(LT_MAX_PBAR == 6u);

    if (LT_PS.up == 0u)
        return LT_WHY(LT_W_PNOINIT, LT_EBAD, "write", 0u, off, len);
    if (!width(off, len))
        return LT_WHY(LT_W_PCFGW, LT_EBAD, "write", 0u, off, len);
    if (off + len > LT_PD_CFG_BYTES)
        return LT_WHY(LT_W_PCFGOFF, LT_EBAD, "write", 0u, off, LT_PD_CFG_BYTES);

    ctl = lt_pg32(LT_PD_EXT_REBAR_AT + 8u, 4u);
    for (uint32_t i = 0u; i < len && i < 4u; i++) {
        uint32_t in  = (v >> (8u * i)) & 0xFFu;
        uint32_t old = LT_PS.cfg[off + i];
        uint32_t w   = LT_PS.wm[off + i];
        uint32_t c   = LT_PS.cm[off + i];

        LT_PS.cfg[off + i] = (uint8_t)((old & ~w & ~c) | (in & w)
                                       | (old & c & ~in));
    }
    return after(off, len, v, ctl);
}
