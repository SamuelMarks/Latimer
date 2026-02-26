/*
 * tsmoke.c — the harness checking itself.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"

static void smk01(void) { CHEQ(1 + 1, 2); PASS(); }
TH_REG("smk", 1, "arithmetic still works", smk01)

static void smk02(void)
{
    CHSTR("latimer", "latimer");
    CHSUB("s_cbranch_execz +4", "execz");
    PASS();
}
TH_REG("smk", 2, "string assertions", smk02)

static void smk03(void)
{
    static uint8_t buf[4096];
    static const uint32_t code[2] = { 0xBF810000u, 0xBF800000u };

    uint32_t n = th_img(buf, sizeof buf, LT_ISA_GCN, 3, 0x41u, code, 2);
    CHNE(n, 0u);
    CHEQ(buf[0], 0x7Fu);
    CHEQ(buf[1], (uint8_t)'E');
    PASS();
}
TH_REG("smk", 3, "th_img builds something ELF-shaped", smk03)

static void smk04(void)
{
    static uint8_t buf[64];
    static const uint32_t code[1] = { 0u };

    CHEQ(th_img(buf, sizeof buf, LT_ISA_GCN, 3, 0u, code, 1), 0u);
    PASS();
}
TH_REG("smk", 4, "th_img refuses a buffer that is too small", smk04)
