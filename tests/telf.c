/*
 * telf.c — ELF64 container parsing.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"

static uint8_t  img_buf[8192];
static lt_img_t img;

static const uint32_t code2[2] = { 0xBF810000u, 0xBF800000u };

static uint32_t build(lt_isa_t isa, uint16_t etype, uint32_t eflags)
{
    return th_img(img_buf, sizeof img_buf, isa, etype, eflags, code2, 2);
}

static void elf01(void)
{
    uint32_t n = build(LT_ISA_GCN, 3, 0x41u);
    CHNE(n, 0u);
    CHEQI(lt_load(&img, img_buf, n), LT_OK);
    CHEQ(img.isa, LT_ISA_GCN);
    CHEQX(img.eflags, 0x41u);
    PASS();
}
TH_REG("elf", 1, "a well-formed gcn image loads", elf01)

static void elf02(void)
{
    uint32_t n = build(LT_ISA_GCN, 3, 0x41u);
    CHEQI(lt_load(&img, img_buf, n), LT_OK);
    CHEQ(img.nsect, 5u);
    CHNE(lt_sect(&img, ".text"), NULL);
    CHNE(lt_sect(&img, ".symtab"), NULL);
    CHEQ(lt_sect(&img, ".nope"), NULL);
    PASS();
}
TH_REG("elf", 2, "sections are found by name", elf02)

static void elf03(void)
{
    uint32_t n = build(LT_ISA_GCN, 3, 0x41u);
    CHEQI(lt_load(&img, img_buf, n), LT_OK);
    CHEQ(img.nsym, 2u);
    CHSTR(lt_ynam(&img, &img.syms[1]), "test_kernel");
    CHEQ(lt_ynam(&img, &img.syms[0])[0], '\0');
    PASS();
}
TH_REG("elf", 3, "symbol names come out of the string table", elf03)

static void elf04(void)
{
    for (uint16_t et = 1; et <= 3; et++) {
        uint32_t n = build(LT_ISA_GCN, et, 0x41u);
        CHNE(n, 0u);
        CHEQI(lt_load(&img, img_buf, n), LT_OK);
    }
    PASS();
}
TH_REG("elf", 4, "ET_REL, ET_EXEC and ET_DYN all load", elf04)

static void elf05(void)
{
    uint32_t n = build(LT_ISA_SASS, 3, 0u);
    CHEQI(lt_load(&img, img_buf, n), LT_OK);
    CHEQ(img.isa, LT_ISA_SASS);
    CHEQ(img.machine, 190u);
    PASS();
}
TH_REG("elf", 5, "e_machine picks the guest ISA", elf05)

static void elf06(void)
{
    uint32_t n = build(LT_ISA_UNK, 3, 0u);
    CHEQI(lt_load(&img, img_buf, n), LT_EISA);
    PASS();
}
TH_REG("elf", 6, "an unknown machine is refused, not guessed", elf06)
