/*
 * lt_fat.c — reading the fatbin a host program hands the runtime.
 *
 * Every field is checked against the length the container states before it
 * is believed, because the image arrives from a binary we did not build.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_fat.h"
#include "lt_zdec.h"
#include "lt_why.h"
#include <string.h>
#include <assert.h>

/* ---- The container ---- */

#define F_HDRMIN  16u
#define F_EHDRMIN 64u
#define F_CLZ4    0x2000u      /* per probe obj/crt/fatcmp.jrnl */
#define F_CZSTD   0x8000u      /* per probe obj/crt/fatcmp.jrnl */

#define F_O_CSZ   16u
#define F_O_MIN   24u
#define F_O_MAJ   26u
#define F_O_ARCH  28u
#define F_O_FLAG  40u
#define F_O_DSZ   56u

static uint16_t rd16(const uint8_t *p)
{
    assert(p != NULL);
    assert(sizeof(uint16_t) == 2u);

    return (uint16_t)((uint16_t)p[0] | (uint16_t)((uint16_t)p[1] << 8));
}

static uint32_t rd32(const uint8_t *p)
{
    assert(p != NULL);
    assert(sizeof(uint32_t) == 4u);

    return (uint32_t)p[0] | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint64_t rd64(const uint8_t *p)
{
    uint64_t lo, hi;

    assert(p != NULL);
    assert(sizeof(uint64_t) == 8u);

    lo = rd32(p);
    hi = rd32(p + 4);
    return lo | (hi << 32);
}

/* ---- The header ---- */

static lt_res_t head(const uint8_t *p, uint32_t *hsz, uint64_t *fsz)
{
    assert(hsz != NULL);
    assert(fsz != NULL);

    if (p == NULL) return LT_W0(LT_W_FNOMAG, LT_EBAD);
    if (rd32(p) != LT_F_MAGIC) return LT_W0(LT_W_FNOMAG, LT_EBAD);
    *hsz = rd16(p + 6);
    *fsz = rd64(p + 8);
    if (*hsz < F_HDRMIN)     return LT_W0(LT_W_FHDRSZ, LT_EBAD);
    if (*fsz > LT_MAX_FAT)   return LT_W0(LT_W_FBIG, LT_EBAD);
    return LT_OK;
}

lt_res_t
lt_fsize(const void *fat, uint32_t *out)
{
    uint32_t hsz = 0u;
    uint64_t fsz = 0u;

    assert(out != NULL);
    assert(sizeof(uint64_t) == 8u);

    if (out == NULL) return LT_EBAD;
    *out = 0u;
    if (head((const uint8_t *)fat, &hsz, &fsz) != LT_OK) return LT_EBAD;
    *out = (uint32_t)(hsz + fsz);
    return LT_OK;
}

/* ---- One entry ---- */

static lt_res_t entry(const uint8_t *p, uint64_t room, lt_fent_t *e,
                      uint64_t *step)
{
    uint32_t ehsz, csz;
    uint64_t pad, dsz, flg;

    assert(e != NULL);
    assert(step != NULL);

    if (room < F_EHDRMIN) return LT_W0(LT_W_FENTOFF, LT_EBAD);
    ehsz = rd32(p + 4);
    pad  = rd64(p + 8);
    if (ehsz < F_EHDRMIN || ehsz > room)   return LT_W0(LT_W_FENTOFF, LT_EBAD);
    if (pad > room - ehsz)                 return LT_W0(LT_W_FENTOFF, LT_EBAD);

    csz  = rd32(p + F_O_CSZ);
    dsz  = rd64(p + F_O_DSZ);
    flg  = rd64(p + F_O_FLAG);
    e->kind = rd16(p);
    e->ver  = (uint16_t)(rd16(p + F_O_MAJ) * 10u + rd16(p + F_O_MIN));
    e->arch = rd32(p + F_O_ARCH);
    e->img  = p + ehsz;
    e->len  = (csz != 0u && csz <= pad) ? csz : (uint32_t)pad;
    e->comp = (uint8_t)((flg & F_CZSTD) != 0u ? LT_FC_ZSTD
                      : ((flg & F_CLZ4) != 0u ? LT_FC_LZ4 : LT_FC_NONE));
    e->dsz  = (e->comp == LT_FC_NONE) ? e->len
            : ((dsz <= LT_MAX_FAT) ? (uint32_t)dsz : 0u);
    *step   = ehsz + pad;
    return LT_OK;
}

/* ---- Walking the list ---- */

static lt_res_t walk(const void *fat, uint32_t want, uint32_t *n,
                     lt_fent_t *out)
{
    const uint8_t *p = (const uint8_t *)fat;
    uint32_t       hsz = 0u, i = 0u;
    uint64_t       fsz = 0u, at = 0u;

    assert(n != NULL);
    assert(out != NULL);

    if (head(p, &hsz, &fsz) != LT_OK) return LT_EBAD;
    for (i = 0u; i < LT_MAX_FENT && at < fsz; i++) {
        uint64_t step = 0u;

        if (entry(p + hsz + at, fsz - at, out, &step) != LT_OK) return LT_EBAD;
        if (step == 0u) return LT_W0(LT_W_FENTOFF, LT_EBAD);
        if (i == want) { *n = i + 1u; return LT_OK; }
        at += step;
    }
    *n = i;
    return (want == UINT32_MAX) ? LT_OK : LT_EBAD;
}

lt_res_t
lt_fnum(const void *fat, uint32_t *out)
{
    lt_fent_t e;

    assert(out != NULL);
    assert(sizeof e > 0u);

    if (out == NULL) return LT_EBAD;
    *out = 0u;
    memset(&e, 0, sizeof e);
    return walk(fat, UINT32_MAX, out, &e);
}

lt_res_t
lt_fget(const void *fat, uint32_t i, lt_fent_t *out)
{
    uint32_t n = 0u;

    assert(out != NULL);
    assert(i < LT_MAX_FENT || out != NULL);

    if (out == NULL || i >= LT_MAX_FENT) return LT_EBAD;
    memset(out, 0, sizeof *out);
    return walk(fat, i, &n, out);
}

/* ---- Choosing what to load ---- */

static int better(const lt_fent_t *c, const lt_fent_t *b, uint32_t sm,
                  uint32_t kind)
{
    assert(c != NULL);
    assert(b != NULL);

    if (c->kind != LT_FK_PTX && c->kind != LT_FK_CUB) return 0;
    if (kind != 0u && c->kind != kind)       return 0;
    if (c->arch > sm)                        return 0;
    if (b->img == NULL)                      return 1;
    if (c->kind == LT_FK_CUB && b->kind != LT_FK_CUB) return 1;
    if (c->kind != LT_FK_CUB && b->kind == LT_FK_CUB) return 0;
    return c->arch > b->arch;
}

lt_res_t
lt_fpick(const void *fat, uint32_t sm, uint32_t kind, lt_fent_t *out)
{
    lt_fent_t e;
    uint32_t  n = 0u, seen = 0u;

    assert(out != NULL);
    assert(sm > 0u);

    if (out == NULL) return LT_EBAD;
    memset(out, 0, sizeof *out);
    if (lt_fnum(fat, &n) != LT_OK) return LT_EBAD;
    for (uint32_t i = 0; i < n && i < LT_MAX_FENT; i++) {
        if (lt_fget(fat, i, &e) != LT_OK) return LT_EBAD;
        seen++;
        if (better(&e, out, sm, kind)) *out = e;
    }
    if (out->img != NULL) return LT_OK;
    return LT_WHY(LT_W_FNOENT, LT_EHOLE, NULL, 0u, seen, sm);
}

/* ---- Unpacking a payload ---- */

lt_res_t
lt_fdec(const lt_fent_t *e, uint8_t *dst, uint32_t cap, uint32_t *out)
{
    lt_res_t r;

    assert(out != NULL);
    assert(dst != NULL || cap == 0u);

    if (e == NULL || dst == NULL || out == NULL) return LT_EBAD;
    *out = 0u;
    if (e->img == NULL || e->dsz == 0u) return LT_W0(LT_W_FENTOFF, LT_EBAD);
    if (e->dsz > cap) return LT_WHY(LT_W_ZROOM, LT_EBAD, NULL, 0u, e->dsz, cap);
    if (e->comp == LT_FC_NONE) {
        memcpy(dst, e->img, e->len);
        *out = e->len;
        return LT_OK;
    }
    if (e->comp == LT_FC_ZSTD)     r = lt_zdec(e->img, e->len, dst, cap, out);
    else if (e->comp == LT_FC_LZ4) r = lt_l4dec(e->img, e->len, dst, cap, out);
    else return LT_WHY(LT_W_FCOMP, LT_EHOLE, NULL, 0u, e->comp, e->kind);
    if (r != LT_OK) return r;
    if (*out != e->dsz) return LT_WHY(LT_W_FDSIZE, LT_EBAD, NULL, 0u, *out, e->dsz);
    return LT_OK;
}
