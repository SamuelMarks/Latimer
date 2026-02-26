/*
 * lt_dvrom.c — the video BIOS the device presents. amdgpu reads one during
 * probe and will not attach without it, so this is the image it finds.
 *
 * (c) 2026 Zane Hambly.
 */

#include "dvc.h"
#include "lt_why.h"
#include "vbios_ids.h"
#include "model_ids.h"
#include <string.h>
#include <assert.h>

/* ---- Sizes the slot lists imply ---- */

#define VB_MDT   (LT_VB_SLOT_BASE + LT_VB_SLOT_WIDTH * LT_VB_NDATA)
#define VB_MCT   (LT_VB_SLOT_BASE + LT_VB_SLOT_WIDTH * LT_VB_NCMD)
#define VB_IIO   (LT_VB_Z_CTH + 1u)
#define VB_PNMAX (LT_VB_O_BUSMEM - LT_VB_O_PARTNO)
#define VB_ROMSIG  (((uint32_t)LT_VB_N_ROMSIG   << 16) | LT_VB_O_ROMSIG)
#define VB_IMGSIZE (((uint32_t)LT_VB_N_IMGSIZE  << 16) | LT_VB_O_IMGSIZE)
#define VB_PCIRPTR (((uint32_t)LT_VB_N_PCIRPTR  << 16) | LT_VB_O_PCIRPTR)
#define VB_NSTR    (((uint32_t)LT_VB_N_NSTRINGS << 16) | LT_VB_O_NSTRINGS)
#define VB_HDRPTR  (((uint32_t)LT_VB_N_HDRPTR   << 16) | LT_VB_O_HDRPTR)
#define VB_STRSTRT (((uint32_t)LT_VB_N_STRSTART << 16) | LT_VB_O_STRSTART)
#define VB_SLOT    ((uint32_t)LT_VB_SLOT_WIDTH  << 16)

typedef struct {
    uint32_t pcir;
    uint32_t cfg;
    uint32_t hdr;
    uint32_t mct;
    uint32_t mdt;
    uint32_t fwi;
    uint32_t iio;
    uint32_t end;
} vbl_t;

/* ---- Where each table lands, which is ours to choose ---- */

static uint32_t up4(uint32_t v)
{
    assert(v < 0xFFFF0000u);
    assert(LT_VB_BLOCK >= 4u);
    return (v + 3u) & ~3u;
}

static void plan(vbl_t *l)
{
    uint32_t o = up4(LT_VB_O_BUSMEM + LT_VB_N_BUSMEM);

    assert(l != NULL);
    assert(VB_PNMAX >= 2u);

    l->pcir = o;
    l->cfg  = up4(o + LT_VB_Z_PCIR);
    l->hdr  = up4(l->cfg + 2u);
    l->mct  = up4(l->hdr + LT_VB_Z_ROMHDR);
    l->mdt  = up4(l->mct + VB_MCT);
    l->fwi  = up4(l->mdt + VB_MDT);
    l->iio  = up4(l->fwi + LT_VB_Z_FWINFO);
    o = l->iio + VB_IIO;
    l->end  = ((o + LT_VB_BLOCK - 1u) / LT_VB_BLOCK) * LT_VB_BLOCK;
}

static void cth(uint8_t *b, uint32_t sz, uint32_t fr, uint32_t cr)
{
    assert(b != NULL);
    assert(sz >= LT_VB_Z_CTH);

    lt_dvp64(b, LT_VB_CTH_STRUCTURESIZE, sz);
    lt_dvp64(b, LT_VB_CTH_FORMAT_REVISION, fr);
    lt_dvp64(b, LT_VB_CTH_CONTENT_REVISION, cr);
}

/* ---- The bytes at fixed offsets ---- */

static void head(uint8_t *img, const vbl_t *l, const lt_vbp_t *p, uint32_t pn)
{
    assert(img != NULL);
    assert(pn < VB_PNMAX);

    lt_dvp64(img, VB_ROMSIG, LT_VB_ROM_MAGIC);              /* per linux amdgpu_bios.c:44 */
    lt_dvp64(img, VB_IMGSIZE, l->end / LT_VB_BLOCK);        /* per linux amdgpu_bios.c:45 */
    lt_dvp64(img, VB_PCIRPTR, l->pcir);                     /* per linux pci_rom.c:100 */
    lt_dvp64(img, VB_NSTR, 0u);
    lt_dvp64(img, VB_STRSTRT, 0u);
    lt_dvp64(img, VB_HDRPTR, l->hdr);                       /* per linux amdgpu_bios.c:66 */
    memcpy(img + LT_VB_O_ATISIG, lt_vb_lit + LT_VB_L_ATISIG,
           LT_VB_LN_ATISIG);                                /* per linux amdgpu_bios.c:40 */
    memcpy(img + LT_VB_O_VBDATE, p->date, LT_VB_N_VBDATE);
    memcpy(img + LT_VB_O_PARTNO, p->pn, pn);
}

static void tabs(uint8_t *img, const vbl_t *l, const lt_vbp_t *p)
{
    uint8_t *h = img + l->hdr;

    assert(img != NULL);
    assert(l->hdr > LT_VB_O_BUSMEM);

    lt_dvp64(img + l->pcir, LT_VB_PCIR_SIGNATURE, LT_VB_PCIR_MAGIC);
    lt_dvp64(img + l->pcir, LT_VB_PCIR_IMAGE_LENGTH, l->end / LT_VB_BLOCK);
    lt_dvp64(img + l->pcir, LT_VB_PCIR_INDICATOR, LT_VB_PCIR_LAST);

    cth(h, LT_VB_Z_ROMHDR, LT_VB_ROMHDR_FREV, LT_VB_ROMHDR_CREV);
    memcpy(h + (LT_VB_ROMHDR_ATOM_BIOS_STRING & 0xFFFFu),
           lt_vb_lit + LT_VB_L_ATOM, LT_VB_LN_ATOM);        /* per linux amdgpu_bios.c:78 */
    lt_dvp64(h, LT_VB_ROMHDR_CONFIGFILENAMEOFFSET, l->cfg);
    lt_dvp64(h, LT_VB_ROMHDR_SUBSYSTEM_VENDOR_ID, p->subvend);
    lt_dvp64(h, LT_VB_ROMHDR_SUBSYSTEM_ID, p->subid);
    lt_dvp64(h, LT_VB_ROMHDR_MASTERHWFUNCTION_OFFSET, l->mct);
    lt_dvp64(h, LT_VB_ROMHDR_MASTERDATATABLE_OFFSET, l->mdt);

    cth(img + l->mct, VB_MCT, 0u, 0u);
    cth(img + l->mdt, VB_MDT, 0u, 0u);
    lt_dvp64(img + l->mdt, VB_SLOT | LT_VB_DATA_FWI_PTR, l->fwi);
    lt_dvp64(img + l->mdt, VB_SLOT | LT_VB_DATA_IIO_PTR, l->iio);
}

static void body(uint8_t *img, const vbl_t *l, const lt_vbp_t *p)
{
    const lt_vbs_t *f = &lt_vb_data[LT_VB_D_FIRMWAREINFO];
    uint8_t *b = img + l->fwi;

    assert(img != NULL);
    assert(f->disp == LT_VB_CARRY);

    cth(b, LT_VB_Z_FWINFO, f->frev, f->crev);
    lt_dvp64(b, LT_VB_FWINFO_FIRMWARE_REVISION, p->fwrev);
    lt_dvp64(b, LT_VB_FWINFO_BOOTUP_SCLK_IN10KHZ, p->sclk);
    lt_dvp64(b, LT_VB_FWINFO_BOOTUP_MCLK_IN10KHZ, p->mclk);
    lt_dvp64(b, LT_VB_FWINFO_FIRMWARE_CAPABILITY, p->fwcap);
    lt_dvp64(b, LT_VB_FWINFO_BIOS_SCRATCH_REG_STARTADDR, p->scratch);

    cth(img + l->iio, VB_IIO, lt_vb_data[LT_VB_D_INDIRECTIOACCESS].frev,
        lt_vb_data[LT_VB_D_INDIRECTIOACCESS].crev);
    img[l->iio + LT_VB_Z_CTH] = (uint8_t)LT_VB_IIO_NOP;
}

/* ---- What the image does not carry, and what would settle it ---- */

static void holes(void)
{
    assert(LT_VB_NDATA > 0u);
    assert(LT_VB_NCMD > 0u);

    for (uint32_t i = 0u; i < LT_VB_NDATA; i++)
        if (lt_vb_data[i].disp == LT_VB_REFUSE)
            lt_wput(lt_vb_data[i].why, LT_EHOLE, lt_vb_data[i].want, i, 0u, 0u);
    for (uint32_t i = 0u; i < LT_VB_NCMD; i++)
        if (lt_vb_cmd[i].disp == LT_VB_REFUSE)
            lt_wput(lt_vb_cmd[i].why, LT_EHOLE, lt_vb_cmd[i].want, i, 0u, 0u);
}

/* ---- The image ---- */

uint32_t
lt_vbsz(void)
{
    vbl_t l;

    assert(LT_VB_BLOCK > 0u);
    plan(&l);
    assert(l.end >= LT_VB_MIN_SIZE);
    return l.end;
}

lt_res_t
lt_vbimg(uint8_t *buf, uint32_t max, const lt_vbp_t *p, uint32_t *nout)
{
    vbl_t l;
    uint32_t pn;

    assert(buf != NULL);
    assert(p != NULL);

    if (buf == NULL || p == NULL || nout == NULL)
        return LT_W0(LT_W_VSMALL, LT_EBAD);
    if (p->scratch == 0u)
        return LT_W1(LT_W_VNOSCRT, LT_EHOLE, "bios_scratch_reg_startaddr");
    if (p->pn == NULL || p->date == NULL)
        return LT_W1(LT_W_VNOSTR, LT_EBAD, "part number and build date");
    pn = (uint32_t)strlen(p->pn);
    if (pn == 0u || pn >= VB_PNMAX || pn > LT_VB_PN_MAX)
        return LT_W1(LT_W_VNOSTR, LT_EBAD, "part number");
    if (strlen(p->date) != LT_VB_N_VBDATE)
        return LT_W1(LT_W_VNOSTR, LT_EBAD, "build date");

    plan(&l);
    if (max < l.end || l.end / LT_VB_BLOCK > 255u)
        return LT_WHY(LT_W_VSMALL, LT_ETRUNC, "vbios", 0u, max, l.end);

    memset(buf, 0, l.end);
    head(buf, &l, p, pn);
    tabs(buf, &l, p);
    body(buf, &l, p);
    holes();
    *nout = l.end;
    return LT_OK;
}

/* ---- The image this device presents, out of what this device declares ---- */

lt_res_t
lt_vbdev(uint8_t *buf, uint32_t max, uint32_t sv, uint32_t sid, uint32_t *nout)
{
    lt_vbp_t p;

    assert(LT_MD_BIOS_SCRATCH != 0u);
    assert(sv <= 0xFFFFu && sid <= 0xFFFFu);

    p.pn      = LT_DV_VBPN;
    p.date    = LT_DV_VBDT;
    p.scratch = LT_MD_BIOS_SCRATCH;
    p.sclk    = LT_DV_SCLK;
    p.mclk    = LT_DV_MCLK;
    p.fwcap   = LT_VB_FW_POSTED;
    p.fwrev   = LT_DV_FWREV;
    p.subvend = (uint16_t)sv;
    p.subid   = (uint16_t)sid;
    return lt_vbimg(buf, max, &p, nout);
}

/* ---- What a slot holds, and what stopped it ---- */

uint32_t
lt_vbdsp(uint32_t kind, uint32_t slot, uint16_t *why, const char **want)
{
    const lt_vbs_t *s;

    assert(kind <= 1u);
    assert(why != NULL);

    if (why == NULL || want == NULL) return LT_VB_ZERO;
    *why = 0u;
    *want = NULL;
    if (kind == 0u && slot < LT_VB_NDATA)     s = &lt_vb_data[slot];
    else if (kind == 1u && slot < LT_VB_NCMD) s = &lt_vb_cmd[slot];
    else                                      return LT_VB_ZERO;
    *why = s->why;
    *want = s->want;
    return s->disp;
}

/* ---- The arithmetic the driver uses to reach a table ---- */

int32_t
lt_vbat(const uint8_t *img, uint32_t n, uint32_t slot)
{
    uint32_t hdr, mdt, off;

    assert(img != NULL);
    assert(LT_VB_SLOT_WIDTH == 2u);

    if (img == NULL || slot >= LT_VB_NDATA) return -1;
    if (n < LT_VB_O_HDRPTR + LT_VB_N_HDRPTR) return -1;
    hdr = lt_dvg32(img, VB_HDRPTR);                         /* per linux atom.c:1551 */
    if (hdr == 0u || hdr + LT_VB_Z_ROMHDR > n) return -1;
    mdt = lt_dvg32(img + hdr, LT_VB_ROMHDR_MASTERDATATABLE_OFFSET);
    off = LT_VB_SLOT_BASE + LT_VB_SLOT_WIDTH * slot;        /* per linux atom.c:1621 */
    if (mdt == 0u || mdt + off + LT_VB_SLOT_WIDTH > n) return -1;
    off = lt_dvg32(img + mdt, VB_SLOT | off);
    if (off == 0u || off + LT_VB_Z_CTH > n) return 0;
    return (int32_t)off;
}
