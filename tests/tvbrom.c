/*
 * tvbrom.c — the probe path, walked the way amdgpu walks it: enumerate,
 * place the BARs, enable memory decoding, enable the ROM, read the image
 * back through the window and check it against check_atom_bios,
 * amdgpu_atom_parse and the scratch register the posted test reads.
 *
 * No kernel binds to this device, so what is proved is that everything the
 * probe path reads is there and matches the source, not that amdgpu loaded.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_pci.h"
#include "lt_reg.h"
#include "lt_why.h"
#include "reg_nbio43.h"
#include "vbios_ids.h"
#include "model_ids.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ---- What atom.h calls each of these ---- */

#define AT_MAGIC     0xAA55u
#define AT_ATI_PTR   0x30u
#define AT_ROM_PTR   0x48u
#define AT_ROM_MAGIC 4u
#define AT_CMD_PTR   0x1Eu
#define AT_DATA_PTR  0x20u
#define AT_FWI_PTR   0x0Cu
#define AT_IIO_PTR   0x32u
#define AT_S7_DONE   0x00000200u

#define TP_B0     0x0000000800000000ull
#define TP_B2     0x0000000810000000ull
#define TP_B4     0x00000000F0000000ull
#define TP_B5     0x00000000F1000000ull
#define TP_ROM    0x00000000F2000000ull

#define CFG_CMD   (LT_PC_CFG0_COMMAND & 0xFFFFu)
#define CFG_BAR   (LT_PC_CFG0_BASE_ADDRESS_0 & 0xFFFFu)
#define CFG_ROM   (LT_PC_CFG0_ROM_ADDRESS & 0xFFFFu)

static uint8_t IMG[LT_PD_ROM_BYTES];
static uint8_t REF[LT_PD_ROM_BYTES];

static uint16_t lastw(void)
{
    uint32_t n = lt_wn();
    return (n > 0u) ? lt_wat(n - 1u)->code : 0u;
}

/* ---- Enumeration, the way a bus driver does it ---- */

static int start(void)
{
    lt_wclr();
    lt_prst();
    lt_dvrst();
    lt_rgrst();
    if (lt_rgini("gfx1100") != LT_OK) return 0;
    return lt_pini(lt_dvix(0u)) == LT_OK;
}

static uint64_t bsize(uint32_t off)
{
    uint32_t old = lt_pcrd(off, 4u), lo;

    (void)lt_pcwr(off, 4u, 0xFFFFFFFFu);
    lo = lt_pcrd(off, 4u);
    (void)lt_pcwr(off, 4u, old);
    return (uint64_t)(uint32_t)(~(lo & lt_pmsk(LT_PC_B_ROM_ADDR)) + 1u);
}

static void place(void)
{
    (void)lt_pcwr(CFG_BAR + 0u, 4u, (uint32_t)TP_B0);
    (void)lt_pcwr(CFG_BAR + 4u, 4u, (uint32_t)(TP_B0 >> 32));
    (void)lt_pcwr(CFG_BAR + 8u, 4u, (uint32_t)TP_B2);
    (void)lt_pcwr(CFG_BAR + 12u, 4u, (uint32_t)(TP_B2 >> 32));
    (void)lt_pcwr(CFG_BAR + 16u, 4u, (uint32_t)TP_B4);
    (void)lt_pcwr(CFG_BAR + 20u, 4u, (uint32_t)TP_B5);
    (void)lt_pcwr(CFG_ROM, 4u, (uint32_t)TP_ROM);
    (void)lt_pcwr(CFG_CMD, 2u,
                  lt_pmsk(LT_PC_B_CMD_MEMORY) | lt_pmsk(LT_PC_B_CMD_MASTER));
}

static void romon(void)
{
    uint32_t a = lt_pcrd(CFG_ROM, 4u);

    (void)lt_pcwr(CFG_ROM, 4u, a | lt_pmsk(LT_PC_B_ROM_ENABLE));
}

/* ---- The image, fetched only through the window ---- */

static uint32_t fetch(void)
{
    lt_pacc_t t;
    uint32_t n = 0u;

    memset(IMG, 0xCC, sizeof IMG);
    if (lt_pbdec(TP_ROM, 4u, &t) != LT_OK) return 0u;
    if (t.apr != LT_PA_ROM || t.bar != LT_PROM) return 0u;
    n = (uint32_t)lt_pbsz(LT_PROM);
    if (n > sizeof IMG) return 0u;
    for (uint32_t i = 0u; i < n; i++)
        IMG[i] = (uint8_t)lt_prrd(t.off + i, 1u);
    return n;
}

static uint32_t u16at(uint32_t o)
{
    return (uint32_t)IMG[o] | ((uint32_t)IMG[o + 1u] << 8);
}

static uint32_t u32at(uint32_t o)
{
    return u16at(o) | (u16at(o + 2u) << 16);
}

static uint32_t slot(uint32_t data, uint32_t off)
{
    return u16at(data + off);
}

static uint32_t rreg(uint32_t dw)
{
    lt_pacc_t t;

    if (lt_pbdec(TP_B5 + (uint64_t)dw * 4u, 4u, &t) != LT_OK) return 0u;
    if (t.apr != LT_PA_MMIO) return 0u;
    return lt_rgrd((uint32_t)(t.off / 4u));
}

/* ---- The window itself ---- */

static void vbr01(void)
{
    CHECK(start());
    CHEQX(lt_pcrd(CFG_ROM, 4u), 0u);
    CHECK(bsize(CFG_ROM) == LT_PD_ROM_BYTES);
    CHECK(lt_pbsz(LT_PROM) == LT_PD_ROM_BYTES);
    CHECK(lt_prsz() != 0u);
    CHECK(lt_prsz() <= LT_PD_ROM_BYTES);
    PASS();
}
TH_REG("vbr", 1, "the ROM window at 0x30 sizes to what the device declares", vbr01)

static void vbr02(void)
{
    lt_pacc_t t;

    CHECK(start());
    place();
    CHECK(lt_pbat(LT_PROM) == TP_ROM);
    CHECK(!lt_prmen());
    lt_wclr();
    CHEQI(lt_pbdec(TP_ROM, 4u, &t), LT_EBAD);
    CHEQI(lastw(), LT_W_PNOBAR);
    romon();
    CHECK(lt_prmen());
    CHEQI(lt_pbdec(TP_ROM, 4u, &t), LT_OK);
    CHEQI(t.apr, LT_PA_ROM);
    CHEQI(t.bar, LT_PROM);
    CHECK(t.off == 0u);
    PASS();
}
TH_REG("vbr", 2, "nothing decodes until the enable bit is written", vbr02)

static void vbr03(void)
{
    CHECK(start());
    place();
    romon();
    CHECK(lt_pbat(LT_PROM) == TP_ROM);
    (void)lt_pcwr(CFG_ROM, 4u, lt_pmsk(LT_PC_B_ROM_ENABLE));
    CHECK(lt_prmen());
    CHECK(lt_pbat(LT_PROM) == 0u);
    (void)lt_pcwr(CFG_ROM, 4u, (uint32_t)TP_ROM | lt_pmsk(LT_PC_B_ROM_ENABLE));
    CHECK(lt_pbat(LT_PROM) == TP_ROM);
    CHEQI(lt_pfld(lt_pcrd(CFG_ROM, 4u), LT_PC_B_ROM_ENABLE), 1);
    PASS();
}
TH_REG("vbr", 3, "the address and the enable bit sit in one dword", vbr03)

/* ---- pci_get_rom_size, walking the images ---- */

static void vbr04(void)
{
    uint32_t n = 0u, pds, len, last;

    CHECK(start());
    place();
    romon();
    n = fetch();
    CHECK(n == LT_PD_ROM_BYTES);
    CHEQX(u16at(0u), AT_MAGIC);
    pds = u16at(24u);
    CHECK(pds != 0u && pds + LT_VB_Z_PCIR <= n);
    CHEQX(u32at(pds), LT_VB_PCIR_MAGIC);
    last = IMG[pds + 21u] & 0x80u;
    len = u16at(pds + 16u);
    CHECK(last != 0u);
    CHEQI(len * 512u, lt_prsz());
    CHECK(len * 512u <= n);
    PASS();
}
TH_REG("vbr", 4, "the PCI core walks one image and stops at the last", vbr04)

/* ---- check_atom_bios, through the window ---- */

static void vbr05(void)
{
    uint32_t n = 0u, hdr;

    CHECK(start());
    place();
    romon();
    n = fetch();
    CHECK(n >= 0x49u);
    CHEQI(IMG[0], 0x55);
    CHEQI(IMG[1], 0xAA);
    hdr = (uint32_t)IMG[0x48] | ((uint32_t)IMG[0x49] << 8);
    CHECK(hdr != 0u);
    CHECK(n >= hdr + 4u);
    CHECK(memcmp(IMG + hdr + 4u, "ATOM", 4) == 0);
    PASS();
}
TH_REG("vbr", 5, "check_atom_bios accepts what the window hands back", vbr05)

/* ---- amdgpu_atom_parse, field by field ---- */

static void vbr06(void)
{
    uint32_t base, cmd, data, iio, fwi;

    CHECK(start());
    place();
    romon();
    CHECK(fetch() != 0u);
    CHEQX(u16at(0u), AT_MAGIC);
    CHECK(memcmp(IMG + AT_ATI_PTR, " 761295520", 10) == 0);
    base = u16at(AT_ROM_PTR);
    CHECK(memcmp(IMG + base + AT_ROM_MAGIC, "ATOM", 4) == 0);
    cmd = u16at(base + AT_CMD_PTR);
    data = u16at(base + AT_DATA_PTR);
    CHECK(cmd != 0u && data != 0u);
    CHECK(cmd + LT_VB_Z_CTH <= lt_prsz());
    CHECK(data + LT_VB_Z_CTH <= lt_prsz());
    iio = slot(data, AT_IIO_PTR);
    CHECK(iio != 0u && iio + LT_VB_Z_CTH < lt_prsz());
    CHEQI(IMG[iio + LT_VB_Z_CTH], LT_VB_IIO_NOP);
    fwi = slot(data, AT_FWI_PTR);
    CHECK(fwi != 0u && fwi + LT_VB_Z_FWINFO <= lt_prsz());
    PASS();
}
TH_REG("vbr", 6, "amdgpu_atom_parse reaches every table it dereferences", vbr06)

static void vbr07(void)
{
    uint32_t base, data, fwi;

    CHECK(start());
    place();
    romon();
    CHECK(fetch() != 0u);
    base = u16at(AT_ROM_PTR);
    data = u16at(base + AT_DATA_PTR);
    fwi = slot(data, AT_FWI_PTR);
    CHEQI(IMG[fwi + (LT_VB_CTH_FORMAT_REVISION & 0xFFFFu)], 3);
    CHEQI(IMG[fwi + (LT_VB_CTH_CONTENT_REVISION & 0xFFFFu)], 1);
    CHEQX(u16at(fwi), LT_VB_Z_FWINFO);
    CHEQX(u32at(fwi + (LT_VB_FWINFO_FIRMWARE_CAPABILITY & 0xFFFFu)),
          LT_VB_FW_POSTED);
    CHEQX(u32at(fwi + (LT_VB_FWINFO_BIOS_SCRATCH_REG_STARTADDR & 0xFFFFu)),
          LT_MD_BIOS_SCRATCH);
    PASS();
}
TH_REG("vbr", 7, "firmwareinfo is 3.1 and names where the scratch starts", vbr07)

/* ---- What the scratch registers say through BAR 5 ---- */

static void vbr08(void)
{
    uint32_t base, data, fwi, off;

    CHECK(start());
    place();
    romon();
    CHECK(fetch() != 0u);
    base = u16at(AT_ROM_PTR);
    data = u16at(base + AT_DATA_PTR);
    fwi = slot(data, AT_FWI_PTR);
    off = u32at(fwi + (LT_VB_FWINFO_BIOS_SCRATCH_REG_STARTADDR & 0xFFFFu));
    CHEQX(off, lt_rgabs(LT_RB_NBIO, LT_R_NBIO_BIF_BX0_BIOS_SCRATCH_0));
    CHEQX(off + 7u, lt_rgabs(LT_RB_NBIO, LT_R_NBIO_BIF_BX0_BIOS_SCRATCH_7));
    CHEQX(off + 4u, lt_rgabs(LT_RB_NBIO, LT_R_NBIO_BIF_BX0_BIOS_SCRATCH_4));
    PASS();
}
TH_REG("vbr", 8, "the address the image gives is the one the register file answers", vbr08)

static void vbr09(void)
{
    uint32_t base, data, fwi, off;

    CHECK(start());
    place();
    romon();
    CHECK(fetch() != 0u);
    base = u16at(AT_ROM_PTR);
    data = u16at(base + AT_DATA_PTR);
    fwi = slot(data, AT_FWI_PTR);
    off = u32at(fwi + (LT_VB_FWINFO_BIOS_SCRATCH_REG_STARTADDR & 0xFFFFu));
    CHEQI(LT_VB_ASIC_INIT_DONE, AT_S7_DONE);
    CHEQI(LT_VB_SCRATCH_ASIC, 7);
    CHEQX(rreg(off + LT_VB_SCRATCH_ASIC) & LT_VB_ASIC_INIT_DONE,
          LT_VB_ASIC_INIT_DONE);
    CHEQX(rreg(off + 0u), 0u);
    PASS();
}
TH_REG("vbr", 9, "scratch 7 says posted, so need_post is false", vbr09)

static void vbr10(void)
{
    uint32_t off = LT_MD_BIOS_SCRATCH;
    lt_pacc_t t;

    CHECK(start());
    place();
    CHEQI(lt_pbdec(TP_B5 + (uint64_t)(off + 3u) * 4u, 4u, &t), LT_OK);
    CHEQI(lt_rgwr((uint32_t)(t.off / 4u), 0x00000040u), LT_OK);
    CHEQX(rreg(off + 3u), 0x00000040u);
    CHEQX(rreg(off + LT_VB_SCRATCH_ASIC), LT_VB_ASIC_INIT_DONE);
    CHEQI(lt_rgwr((uint32_t)(t.off / 4u), 0u), LT_OK);
    CHEQX(rreg(off + 3u), 0u);
    PASS();
}
TH_REG("vbr", 10, "the scratch registers keep what the driver writes", vbr10)

/* ---- The image is the one dev/core builds, and it does not move ---- */

static void vbr11(void)
{
    uint32_t n = 0u, m = 0u;

    CHECK(start());
    place();
    romon();
    n = fetch();
    CHECK(n != 0u);
    CHEQI(lt_vbdev(REF, (uint32_t)sizeof REF, LT_PD_SUBSYS_VENDOR,
                   LT_PD_SUBSYS_ID, &m), LT_OK);
    CHEQI(m, lt_prsz());
    CHECK(memcmp(IMG, REF, m) == 0);
    for (uint32_t i = m; i < n; i++) CHEQI(IMG[i], 0);
    CHEQX(u16at((uint32_t)(LT_VB_ROMHDR_SUBSYSTEM_VENDOR_ID & 0xFFFFu)
                + u16at(AT_ROM_PTR)), LT_PD_SUBSYS_VENDOR);
    PASS();
}
TH_REG("vbr", 11, "the window hands back what dev/core built, then zeroes", vbr11)

static void vbr12(void)
{
    uint32_t n = 0u;

    CHECK(start());
    place();
    romon();
    n = fetch();
    CHECK(n != 0u);
    memcpy(REF, IMG, n);
    CHECK(fetch() == n);
    CHECK(memcmp(IMG, REF, n) == 0);
    CHEQX(lt_prrd(0u, 2u), u16at(0u));
    CHEQX(lt_prrd(24u, 2u), u16at(24u));
    CHEQX(lt_prrd(u16at(24u), 4u), u32at(u16at(24u)));
    PASS();
}
TH_REG("vbr", 12, "two reads of the window agree, at every width", vbr12)

/* ---- What the window refuses ---- */

static void vbr13(void)
{
    lt_pacc_t t;

    lt_prst();
    lt_wclr();
    CHEQX(lt_prrd(0u, 4u), 0xFFFFFFFFu);
    CHEQI(lastw(), LT_W_PNOINIT);
    CHECK(start());
    place();
    romon();
    lt_wclr();
    CHEQX(lt_prrd(LT_PD_ROM_BYTES, 1u), 0xFFFFFFFFu);
    CHEQI(lastw(), LT_W_PBARSZ);
    CHEQX(lt_prrd(LT_PD_ROM_BYTES - 1u, 4u), 0xFFFFFFFFu);
    CHEQI(lastw(), LT_W_PBARSZ);
    CHEQI(lt_pbdec(TP_ROM + LT_PD_ROM_BYTES, 4u, &t), LT_EBAD);
    CHEQI(lastw(), LT_W_PNOBAR);
    PASS();
}
TH_REG("vbr", 13, "a read past the window is refused and says which", vbr13)

static void vbr14(void)
{
    lt_pacc_t t;

    CHECK(start());
    place();
    romon();
    CHEQI(lt_pbdec(TP_ROM, 4u, &t), LT_OK);
    (void)lt_pcwr(CFG_CMD, 2u, 0u);
    lt_wclr();
    CHEQI(lt_pbdec(TP_ROM, 4u, &t), LT_EBAD);
    CHEQI(lastw(), LT_W_PNODEC);
    CHECK(lt_prmen());
    PASS();
}
TH_REG("vbr", 14, "memory decoding gates the ROM the way it gates a BAR", vbr14)
