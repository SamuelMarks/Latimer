/*
 * lt_elf.c — ELF64 container parsing.
 *
 * Just enough ELF to find the code, the symbols, the relocations and the
 * target, with no libelf underneath. Knows nothing about any vendor;
 * e_machine, e_flags and every relocation type are carried through raw for
 * a front end to interpret.
 *
 * Two things about relocation sections that read plausibly when wrong. The
 * section they apply to is sh_info; sh_link is the symbol table. And a
 * relocation's symbol index is relative to its own symbol table, so
 * concatenating several into one array means adding that table's base. A
 * cubin only ever has one, which is exactly why it would hide.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt.h"
#include "lt_why.h"
#include <string.h>
#include <assert.h>

/* ---- ELF64 constants ---- */

#define EI_NIDENT   16
#define ET_REL      1
#define ET_EXEC     2
#define ET_DYN      3
#define SHT_RELA    4
#define SHT_SYMTAB  2
#define SHT_STRTAB  3
#define SHT_NOBITS  8
#define SHT_REL     9
#define EM_AMDGPU   224
#define EM_CUDA     190

#define EHDR_SZ     64
#define SHDR_SZ     64
#define SYM_SZ      24
#define REL_SZ      16
#define RELA_SZ     24

/* ---- Little-endian reads ---- */

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }

static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint64_t rd64(const uint8_t *p)
{
    return (uint64_t)rd32(p) | ((uint64_t)rd32(p + 4) << 32);
}

/* ---- Bounds ---- */

static int fits(uint32_t size, uint64_t off, uint64_t len)
{
    return off <= size && len <= (uint64_t)size - off;
}

static int strok(const lt_img_t *img, uint64_t stoff, uint64_t stsz)
{
    assert(img != NULL);
    assert(img->data != NULL || img->size == 0u);

    if (stsz == 0u) return 1;
    return fits(img->size, stoff, stsz)
        && img->data[stoff + stsz - 1u] == '\0';
}

static uint32_t
nmoff(const lt_img_t *img, uint64_t stoff, uint64_t stsz, uint32_t idx)
{
    assert(img != NULL);
    assert(img->data != NULL || img->size == 0u);

    if (!fits(img->size, stoff, stsz) || stsz == 0u || idx >= stsz) return 0u;
    if (img->data[stoff + stsz - 1u] != '\0') return 0u;
    return (uint32_t)(stoff + idx);
}

static lt_isa_t isa_of(uint16_t machine)
{
    switch (machine) {
    case EM_AMDGPU: return LT_ISA_GCN;
    case EM_CUDA:   return LT_ISA_SASS;
    default:        return LT_ISA_UNK;
    }
}

/* ---- Section table ---- */

static lt_res_t
sects(lt_img_t *img, uint64_t shoff, uint32_t shnum, uint32_t shstrndx)
{
    assert(img != NULL);
    assert(img->data != NULL || img->size == 0u);

    if (shnum > LT_MAX_SECT)
        return LT_WHY(LT_W_TOOSECT, LT_EFULL, NULL, 0u, shnum, LT_MAX_SECT);
    if (!fits(img->size, shoff, (uint64_t)shnum * SHDR_SZ))
        return LT_W0(LT_W_SECTRUNC, LT_ETRUNC);
    if (shstrndx >= shnum)
        return LT_WHY(LT_W_SECTRUNC, LT_EBAD, NULL, 0u, shstrndx, shnum);

    assert(shnum <= LT_MAX_SECT);

    const uint8_t *shs = img->data + shoff;

    uint64_t stoff = rd64(shs + (uint64_t)shstrndx * SHDR_SZ + 24);
    uint64_t stsz  = rd64(shs + (uint64_t)shstrndx * SHDR_SZ + 32);

    if (!strok(img, stoff, stsz))
        return LT_WHY(LT_W_STRTAB, LT_EBAD, NULL, shstrndx,
                      (uint32_t)stoff, (uint32_t)stsz);

    for (uint32_t i = 0; i < shnum; i++) {
        const uint8_t *p = shs + (uint64_t)i * SHDR_SZ;
        lt_sect_t     *s = &img->sects[i];

        s->type  = rd32(p + 4);
        s->flags = rd64(p + 8);
        s->addr  = rd64(p + 16);
        s->off   = rd64(p + 24);
        s->size  = rd64(p + 32);
        s->link  = rd32(p + 40);
        s->align = rd64(p + 48);

        if (s->type != SHT_STRTAB && s->type != SHT_NOBITS
            && !fits(img->size, s->off, s->size))
            return LT_WHY(LT_W_SECTRUNC, LT_ETRUNC, NULL, i,
                          (uint32_t)s->off, (uint32_t)s->size);

        s->noff = nmoff(img, stoff, stsz, rd32(p));
    }
    img->nsect = shnum;
    return LT_OK;
}

/* ---- Symbol table ---- */

static lt_res_t
syms(lt_img_t *img)
{
    assert(img != NULL);
    assert(img->nsect <= LT_MAX_SECT);

    for (uint32_t i = 0; i < img->nsect; i++) {
        const lt_sect_t *sec = &img->sects[i];
        if (sec->type != SHT_SYMTAB) continue;
        if (sec->link >= img->nsect)
            return LT_WHY(LT_W_SYMTRUNC, LT_EBAD, NULL, i, sec->link,
                          img->nsect);

        const lt_sect_t *str = &img->sects[sec->link];
        uint64_t         n   = sec->size / SYM_SZ;

        if (img->nsym + n > LT_MAX_SYM)
            return LT_WHY(LT_W_TOOSYM, LT_EFULL, NULL, i,
                          img->nsym + (uint32_t)n, LT_MAX_SYM);
        if (!fits(img->size, sec->off, sec->size))
            return LT_W0(LT_W_SYMTRUNC, LT_ETRUNC);
        if (!strok(img, str->off, str->size))
            return LT_WHY(LT_W_STRTAB, LT_EBAD, NULL, sec->link,
                          (uint32_t)str->off, (uint32_t)str->size);

        for (uint64_t k = 0; k < n; k++) {
            const uint8_t *p = img->data + sec->off + k * SYM_SZ;
            assert(img->nsym < LT_MAX_SYM);

            lt_sym_t      *y = &img->syms[img->nsym];

            y->info  = p[4];
            y->other = p[5];
            y->sect  = rd16(p + 6);
            y->val   = rd64(p + 8);
            y->size  = rd64(p + 16);

            y->noff = nmoff(img, str->off, str->size, rd32(p));
            img->nsym++;
        }
    }
    return LT_OK;
}

/* ---- Relocations ---- */

static uint32_t symbase(const lt_img_t *img, uint32_t upto)
{
    uint32_t n = 0;

    assert(img != NULL);
    assert(upto <= img->nsect);

    for (uint32_t i = 0; i < upto && i < LT_MAX_SECT; i++)
        if (img->sects[i].type == SHT_SYMTAB)
            n += (uint32_t)(img->sects[i].size / SYM_SZ);
    return n;
}

static lt_res_t
rel1(lt_img_t *img, const lt_sect_t *sec, uint32_t tgt, uint32_t base)
{
    uint64_t step = sec->type == SHT_RELA ? RELA_SZ : REL_SZ;
    uint64_t n    = sec->size / step;

    assert(img != NULL && sec != NULL);
    assert(step != 0u);

    if (img->nrel + n > LT_MAX_REL)
        return LT_WHY(LT_W_TOOREL, LT_EFULL, NULL, tgt,
                      img->nrel + (uint32_t)n, LT_MAX_REL);

    for (uint64_t k = 0; k < n; k++) {
        const uint8_t *p = img->data + sec->off + k * step;
        uint64_t       info;
        lt_rel_t      *r;

        assert(img->nrel < LT_MAX_REL);
        r = &img->rels[img->nrel];

        info     = rd64(p + 8);
        r->sect  = tgt;
        r->off   = rd64(p);
        r->add   = sec->type == SHT_RELA ? (int64_t)rd64(p + 16) : 0;
        r->type  = (uint32_t)(info & 0xFFFFFFFFu);
        r->sym   = base + (uint32_t)(info >> 32);
        if (r->sym >= img->nsym)
            return LT_WHY(LT_W_SYMTRUNC, LT_EBAD, NULL, tgt, r->sym,
                          img->nsym);
        img->nrel++;
    }
    return LT_OK;
}

static lt_res_t
rels(lt_img_t *img, uint64_t shoff)
{
    const uint8_t *shs = img->data + shoff;

    assert(img != NULL);
    assert(img->nsect <= LT_MAX_SECT);

    for (uint32_t i = 0; i < img->nsect; i++) {
        const lt_sect_t *sec = &img->sects[i];
        uint32_t         tgt = rd32(shs + (uint64_t)i * SHDR_SZ + 44);
        lt_res_t         rc;

        if (sec->type != SHT_REL && sec->type != SHT_RELA) continue;
        if (sec->link >= img->nsect || tgt >= img->nsect)
            return LT_WHY(LT_W_RELTRUNC, LT_EBAD, NULL, i, tgt, img->nsect);
        if (!fits(img->size, sec->off, sec->size))
            return LT_W0(LT_W_RELTRUNC, LT_ETRUNC);

        rc = rel1(img, sec, tgt, symbase(img, sec->link));
        if (rc != LT_OK) return rc;
    }
    return LT_OK;
}

/* ---- Entry ---- */

lt_res_t
lt_load(lt_img_t *img, const uint8_t *data, uint32_t size)
{
    assert(img != NULL);
    assert(data != NULL || size == 0);

    memset(img, 0, sizeof(*img));

    if (size < EHDR_SZ || size > LT_MAX_IMG)
        return LT_WHY(LT_W_NOTELF, LT_ETRUNC, NULL, 0u, size, EHDR_SZ);
    if (memcmp(data, "\177ELF", 4) != 0)
        return LT_W1(LT_W_NOTELF, LT_EBAD, "no ELF magic");
    if (data[4] != 2 || data[5] != 1)
        return LT_W1(LT_W_NOTELF, LT_EBAD, "not 64 bit little endian");

    img->data    = data;
    img->size    = size;
    img->abi     = data[8];
    img->machine = rd16(data + 18);
    img->eflags  = rd32(data + 48);
    img->isa     = isa_of(img->machine);

    uint16_t etype = rd16(data + 16);
    if (etype != ET_REL && etype != ET_EXEC && etype != ET_DYN)
        return LT_WHY(LT_W_BADTYPE, LT_EBAD, NULL, 0u, etype, 0u);
    if (img->isa == LT_ISA_UNK)
        return LT_WHY(LT_W_BADMACH, LT_EISA, NULL, 0u, img->machine, 0u);

    lt_res_t r = sects(img, rd64(data + 40), rd16(data + 60), rd16(data + 62));
    if (r != LT_OK) return r;

    r = syms(img);
    if (r != LT_OK) return r;

    return rels(img, rd64(data + 40));
}

const char *
lt_snam(const lt_img_t *img, const lt_sect_t *s)
{
    assert(img != NULL);
    assert(s != NULL);

    if (s->noff == 0u || img->data == NULL || s->noff >= img->size) return "";
    return (const char *)img->data + s->noff;
}

const char *
lt_ynam(const lt_img_t *img, const lt_sym_t *y)
{
    assert(img != NULL);
    assert(y != NULL);

    if (y->noff == 0u || img->data == NULL || y->noff >= img->size) return "";
    return (const char *)img->data + y->noff;
}

const lt_sect_t *
lt_sect(const lt_img_t *img, const char *name)
{
    assert(img != NULL);
    assert(name != NULL);

    for (uint32_t i = 0; i < img->nsect && i < LT_MAX_SECT; i++)
        if (strcmp(lt_snam(img, &img->sects[i]), name) == 0)
            return &img->sects[i];
    return NULL;
}

const lt_sym_t *
lt_symb(const lt_img_t *img, const char *name, const char *sfx)
{
    size_t k;

    assert(img != NULL);
    assert(name != NULL && sfx != NULL);

    k = strlen(name);
    for (uint32_t i = 0; i < img->nsym && i < LT_MAX_SYM; i++) {
        const char *nm = lt_ynam(img, &img->syms[i]);

        if (strncmp(nm, name, k) == 0 && strcmp(nm + k, sfx) == 0)
            return &img->syms[i];
    }
    return NULL;
}

int32_t
lt_relat(const lt_img_t *img, uint64_t sect, uint64_t off, int32_t from)
{
    assert(img != NULL);
    assert(img->nrel <= LT_MAX_REL);

    if (from < 0) return -1;
    for (uint32_t k = (uint32_t)from; k < img->nrel; k++)
        if (img->rels[k].sect == sect && img->rels[k].off == off)
            return (int32_t)k;
    return -1;
}

int64_t
lt_foff(const lt_img_t *img, const lt_sym_t *s, uint64_t addr, uint64_t len)
{
    const lt_sect_t *sc;

    assert(img != NULL && s != NULL);

    if (s->sect == 0u || s->sect >= img->nsect || s->sect >= LT_MAX_SECT)
        return -1;

    sc = &img->sects[s->sect];
    if (addr < sc->addr || addr - sc->addr > sc->size
        || len > sc->size - (addr - sc->addr)) return -1;
    if (sc->off > img->size || sc->size > img->size - sc->off) return -1;
    return (int64_t)(sc->off + (addr - sc->addr));
}
