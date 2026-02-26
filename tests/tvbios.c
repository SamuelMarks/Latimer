/*
 * tvbios.c — the video BIOS amdgpu reads during probe, checked against every
 * rule check_atom_bios applies and the index arithmetic the ATOM parser uses.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_dvc.h"
#include "lt_why.h"
#include "vbios_ids.h"
#include <string.h>

#define VB_MAX  4096u
#define VB_PN   "PASSING-GFX1100"
#define VB_DATE "09/05/26 22:04"
#define VB_SCR  0x0000C038u

static uint8_t IMG[VB_MAX];

static const lt_vbp_t PARM = {
    VB_PN, VB_DATE, VB_SCR, 200000u, 100000u, 0u, 0x00010001u, 0x1002u, 0x1E1Eu
};

static uint32_t u16at(const uint8_t *p, uint32_t o)
{
    return (uint32_t)p[o] | ((uint32_t)p[o + 1u] << 8);
}

static uint32_t u32at(const uint8_t *p, uint32_t o)
{
    return u16at(p, o) | (u16at(p, o + 2u) << 16);
}

static uint32_t build(void)
{
    uint32_t n = 0u;

    lt_wclr();
    memset(IMG, 0xCC, sizeof IMG);
    if (lt_vbimg(IMG, VB_MAX, &PARM, &n) != LT_OK) return 0u;
    return n;
}

/* ---- check_atom_bios, one rule at a time ---- */

static void vbi01(void)
{
    uint32_t n = build();

    CHECK(n != 0u);
    CHEQI(n, lt_vbsz());
    CHECK(n >= LT_VB_MIN_SIZE);
    CHEQI(n % LT_VB_BLOCK, 0);
    PASS();
}
TH_REG("vbi", 1, "the image is whole blocks and above the size floor", vbi01)

static void vbi02(void)
{
    uint32_t n = build();

    CHECK(n != 0u);
    CHEQX(u16at(IMG, LT_VB_O_ROMSIG), LT_VB_ROM_MAGIC);
    CHEQI(IMG[0], 0x55);
    CHEQI(IMG[1], 0xAA);
    PASS();
}
TH_REG("vbi", 2, "0x55 0xAA sits at offset zero", vbi02)

static void vbi03(void)
{
    uint32_t n = build();
    uint32_t hdr;

    CHECK(n != 0u);
    hdr = u16at(IMG, LT_VB_O_HDRPTR);
    CHECK(hdr != 0u);
    CHECK(n >= hdr + 4u);
    CHECK(n >= hdr + 8u);
    PASS();
}
TH_REG("vbi", 3, "the header pointer at 0x48 is set and in range", vbi03)

static void vbi04(void)
{
    uint32_t n = build();
    uint32_t hdr;

    CHECK(n != 0u);
    hdr = u16at(IMG, LT_VB_O_HDRPTR);
    CHECK(memcmp(IMG + hdr + 4u, "ATOM", 4) == 0);
    CHECK(memcmp(IMG + hdr + 4u, lt_vb_lit + LT_VB_L_ATOM, LT_VB_LN_ATOM) == 0);
    PASS();
}
TH_REG("vbi", 4, "ATOM sits four bytes past where that points", vbi04)

static void vbi05(void)
{
    uint32_t n = build();

    CHECK(n != 0u);
    CHECK(memcmp(IMG + LT_VB_O_ATISIG, " 761295520", 10) == 0);
    CHECK(memcmp(IMG + LT_VB_O_ATISIG, lt_vb_lit + LT_VB_L_ATISIG,
                 LT_VB_LN_ATISIG) == 0);
    CHEQI((uint32_t)IMG[LT_VB_O_IMGSIZE] << 9, n);
    PASS();
}
TH_REG("vbi", 5, "the ROM path finds its signature and its length", vbi05)

static void vbi06(void)
{
    uint32_t n = build();
    uint32_t pds;

    CHECK(n != 0u);
    pds = u16at(IMG, 24u);
    CHECK(pds != 0u && pds + LT_VB_Z_PCIR <= n);
    CHEQX(u32at(IMG, pds), LT_VB_PCIR_MAGIC);
    CHECK(memcmp(IMG + pds, "PCIR", 4) == 0);
    CHEQI(u16at(IMG, pds + 16u) * LT_VB_BLOCK, n);
    CHEQI(IMG[pds + 21u] & 0x80u, LT_VB_PCIR_LAST);
    PASS();
}
TH_REG("vbi", 6, "pci_get_rom_size walks one image and stops", vbi06)

/* ---- The tables, by the arithmetic the driver uses ---- */

static uint32_t slot(uint32_t i)
{
    uint32_t hdr = u16at(IMG, LT_VB_O_HDRPTR);
    uint32_t mdt = u16at(IMG, hdr + (LT_VB_ROMHDR_MASTERDATATABLE_OFFSET & 0xFFFFu));

    return u16at(IMG, mdt + LT_VB_SLOT_BASE + LT_VB_SLOT_WIDTH * i);
}

static void vbi07(void)
{
    uint32_t n = build();

    CHECK(n != 0u);
    CHEQI(LT_VB_D_FIRMWAREINFO, 4);
    CHEQI(LT_VB_D_SMU_INFO, 8);
    CHEQI(LT_VB_D_VRAM_USAGEBYFIRMWARE, 11);
    CHEQI(LT_VB_D_GFX_INFO, 14);
    CHEQI(LT_VB_D_INDIRECTIOACCESS, 23);
    CHEQI(LT_VB_D_UMC_INFO, 24);
    CHEQI(LT_VB_D_VRAM_INFO, 28);
    CHEQI(LT_VB_D_INTEGRATEDSYSTEMINFO, 30);
    CHEQI(LT_VB_NDATA, 35);
    CHEQI(LT_VB_NCMD, 81);
    PASS();
}
TH_REG("vbi", 7, "a slot index is its offset in the master list over two", vbi07)

static void vbi08(void)
{
    uint32_t n = build();

    CHECK(n != 0u);
    CHEQI(LT_VB_SLOT_BASE + LT_VB_SLOT_WIDTH * LT_VB_D_FIRMWAREINFO,
          LT_VB_DATA_FWI_PTR);
    CHEQI(LT_VB_SLOT_BASE + LT_VB_SLOT_WIDTH * LT_VB_D_INDIRECTIOACCESS,
          LT_VB_DATA_IIO_PTR);
    CHEQI(slot(LT_VB_D_FIRMWAREINFO), lt_vbat(IMG, n, LT_VB_D_FIRMWAREINFO));
    CHEQI(slot(LT_VB_D_INDIRECTIOACCESS), lt_vbat(IMG, n, LT_VB_D_INDIRECTIOACCESS));
    PASS();
}
TH_REG("vbi", 8, "the two pointers atom.c hardcodes land on the right slots", vbi08)

static void vbi09(void)
{
    uint32_t n = build();
    int32_t  o = lt_vbat(IMG, n, LT_VB_D_FIRMWAREINFO);
    uint32_t hdr;

    CHECK(n != 0u);
    CHECK(o > 0);
    hdr = (uint32_t)o;
    CHEQI(u16at(IMG, hdr), LT_VB_Z_FWINFO);
    CHEQI(IMG[hdr + 2u], 3);
    CHEQI(IMG[hdr + 3u], 1);
    CHEQX(u32at(IMG, hdr + (LT_VB_FWINFO_BIOS_SCRATCH_REG_STARTADDR & 0xFFFFu)),
          VB_SCR);
    CHEQI(u32at(IMG, hdr + (LT_VB_FWINFO_BOOTUP_SCLK_IN10KHZ & 0xFFFFu)), 200000);
    CHEQI(u32at(IMG, hdr + (LT_VB_FWINFO_BOOTUP_MCLK_IN10KHZ & 0xFFFFu)), 100000);
    PASS();
}
TH_REG("vbi", 9, "firmwareinfo is 3.1, the revision the driver's gate wants", vbi09)

static void vbi10(void)
{
    uint32_t n = build();
    uint16_t why = 0u;
    const char *want = NULL;

    CHECK(n != 0u);
    CHEQI(slot(LT_VB_D_GFX_INFO), 0);
    CHEQI(slot(LT_VB_D_VRAM_INFO), 0);
    CHEQI(slot(LT_VB_D_UMC_INFO), 0);
    CHEQI(slot(LT_VB_D_SMU_INFO), 0);
    CHEQI(slot(LT_VB_D_VRAM_USAGEBYFIRMWARE), 0);
    CHEQI(lt_vbat(IMG, n, LT_VB_D_GFX_INFO), 0);
    CHEQI(lt_vbdsp(0u, LT_VB_D_GFX_INFO, &why, &want), LT_VB_REFUSE);
    CHEQI(why, LT_W_VNOREV);
    CHSUB(want, "gfx_info");
    PASS();
}
TH_REG("vbi", 10, "a table nothing states a revision for is left out", vbi10)

static void vbi11(void)
{
    uint32_t n = build();
    uint32_t seen = 0u;

    CHECK(n != 0u);
    for (uint32_t i = 0u; i < LT_VB_NDATA; i++) {
        uint16_t why = 0u;
        const char *want = NULL;
        if (lt_vbdsp(0u, i, &why, &want) != LT_VB_REFUSE) continue;
        CHEQI(why, LT_W_VNOREV);
        CHECK(want != NULL);
        CHEQI(slot(i), 0);
        seen++;
    }
    CHEQI(seen, 5);
    PASS();
}
TH_REG("vbi", 11, "every refused slot is empty and names what was wanted", vbi11)

static void vbi12(void)
{
    uint32_t n = build();
    uint32_t hdr, mct;
    uint16_t why = 0u;
    const char *want = NULL;

    CHECK(n != 0u);
    hdr = u16at(IMG, LT_VB_O_HDRPTR);
    mct = u16at(IMG, hdr + (LT_VB_ROMHDR_MASTERHWFUNCTION_OFFSET & 0xFFFFu));
    CHECK(mct != 0u && mct + LT_VB_SLOT_BASE
                       + LT_VB_SLOT_WIDTH * LT_VB_NCMD <= n);
    CHEQI(u16at(IMG, mct + LT_VB_SLOT_BASE
                     + LT_VB_SLOT_WIDTH * LT_VB_C_ASIC_INIT), 0);
    CHEQI(lt_vbdsp(1u, LT_VB_C_ASIC_INIT, &why, &want), LT_VB_REFUSE);
    CHEQI(why, LT_W_VNOREV);
    PASS();
}
TH_REG("vbi", 12, "the command table is there and asic_init runs no bytecode", vbi12)

static void vbi13(void)
{
    uint32_t n = build();
    uint32_t iio;

    CHECK(n != 0u);
    iio = slot(LT_VB_D_INDIRECTIOACCESS);
    CHECK(iio != 0u && iio + LT_VB_Z_CTH < n);
    CHNE(IMG[iio + LT_VB_Z_CTH], LT_VB_IIO_START);
    CHEQI(IMG[iio + LT_VB_Z_CTH], LT_VB_IIO_NOP);
    PASS();
}
TH_REG("vbi", 13, "the indirect io walk stops on its first byte", vbi13)

/* ---- The string walks the parser does after that ---- */

static void vbi14(void)
{
    uint32_t n = build();
    uint32_t hdr, cfg;

    CHECK(n != 0u);
    hdr = u16at(IMG, LT_VB_O_HDRPTR);
    CHEQI(IMG[LT_VB_O_NSTRINGS], 0);
    CHNE(IMG[LT_VB_O_PARTNO], 0);
    CHECK(u16at(IMG, LT_VB_O_STRSTART) < hdr);
    cfg = u16at(IMG, hdr + (LT_VB_ROMHDR_CONFIGFILENAMEOFFSET & 0xFFFFu));
    CHECK(cfg != 0u && cfg < hdr);
    CHEQI(IMG[cfg], 0);
    CHEQI(IMG[cfg + 1u], 0);
    PASS();
}
TH_REG("vbi", 14, "every string walk atom.c does ends inside the image", vbi14)

/* ---- What the assembler refuses ---- */

static void vbi15(void)
{
    lt_vbp_t p = PARM;
    uint32_t n = 1u;

    lt_wclr();
    p.scratch = 0u;
    CHEQI(lt_vbimg(IMG, VB_MAX, &p, &n), LT_EHOLE);
    CHEQI(lt_wn(), 1);
    CHEQI(lt_wat(0)->code, LT_W_VNOSCRT);
    CHSUB(lt_wat(0)->what, "bios_scratch_reg_startaddr");
    PASS();
}
TH_REG("vbi", 15, "no scratch register address, no image", vbi15)

static void vbi16(void)
{
    lt_vbp_t p = PARM;
    uint32_t n = 1u;

    lt_wclr();
    CHEQI(lt_vbimg(IMG, LT_VB_MIN_SIZE, &PARM, &n), LT_ETRUNC);
    CHEQI(lt_wat(0)->code, LT_W_VSMALL);
    p.pn = "";
    CHEQI(lt_vbimg(IMG, VB_MAX, &p, &n), LT_EBAD);
    p.pn = "0123456789012345678901234567890123456789012345";
    CHEQI(lt_vbimg(IMG, VB_MAX, &p, &n), LT_EBAD);
    p = PARM;
    p.date = "05/09/26";
    CHEQI(lt_vbimg(IMG, VB_MAX, &p, &n), LT_EBAD);
    PASS();
}
TH_REG("vbi", 16, "a short buffer or a missing string is refused, not padded", vbi16)

static void vbi17(void)
{
    static uint8_t two[VB_MAX];
    uint32_t a = build();
    uint32_t b = 0u;

    CHECK(a != 0u);
    memcpy(two, IMG, sizeof two);
    memset(IMG, 0x77, sizeof IMG);
    CHEQI(lt_vbimg(IMG, VB_MAX, &PARM, &b), LT_OK);
    CHEQI(a, b);
    CHECK(memcmp(two, IMG, a) == 0);
    PASS();
}
TH_REG("vbi", 17, "the same parameters give the same bytes", vbi17)

static void vbi18(void)
{
    uint32_t n = build();

    CHECK(n != 0u);
    CHEQI(lt_vbat(IMG, n, LT_VB_NDATA), -1);
    CHEQI(lt_vbat(IMG, LT_VB_O_HDRPTR, LT_VB_D_FIRMWAREINFO), -1);
    CHEQI(lt_vbat(IMG, LT_VB_O_HDRPTR + 4u, LT_VB_D_FIRMWAREINFO), -1);
    CHEQI(lt_vbat(IMG, LT_VB_MIN_SIZE, LT_VB_D_FIRMWAREINFO), -1);
    PASS();
}
TH_REG("vbi", 18, "the lookup bounds-checks an image it did not write", vbi18)

static void vbi19(void)
{
    uint32_t n = build();
    uint32_t seen = 0u;

    CHECK(n != 0u);
    for (uint32_t i = 0u; i < lt_wn(); i++)
        if (lt_wat(i)->code == LT_W_VNOREV) seen++;
    CHEQI(seen, 6);
    CHSUB(lt_vb_src, "7d0a66e4bb9081d75c82ec4957c50034cb0ea449");
    CHSUB(lt_vb_src, "atomfirmware.h");
    PASS();
}
TH_REG("vbi", 19, "building one announces every table it could not source", vbi19)
