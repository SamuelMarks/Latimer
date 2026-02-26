/*
 * lt_fat.h — the fatbin container a CUDA host program carries its kernels in.
 *
 * A flat list of self describing entries, each one PTX or a cubin for one
 * sm number. Nothing here decodes an instruction.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_FAT_H
#define LT_FAT_H

#include "lt.h"

/* ---- Ceilings ---- */

#define LT_MAX_FAT   (256u * 1024u * 1024u)
#define LT_MAX_FENT  4096u

/* ---- What a wrapper holds ---- */

typedef struct {
    int         magic;
    int         version;
    const void *data;
    void       *filename;
} lt_fwrap_t;

#define LT_FW_MAGIC  0x466243b1
#define LT_F_MAGIC   0xba55ed50u  /* per probe obj/crt/fatbin.jrnl */

/* ---- One entry ---- */

#define LT_FK_PTX   1u
#define LT_FK_CUB   2u

#define LT_FC_NONE  0u
#define LT_FC_LZ4   1u
#define LT_FC_ZSTD  2u

typedef struct {
    const uint8_t *img;
    uint32_t       len;
    uint32_t       dsz;
    uint32_t       arch;
    uint16_t       kind;
    uint16_t       ver;
    uint8_t        comp;
} lt_fent_t;

/* ---- src/dev ---- */

lt_res_t lt_fsize(const void *fat, uint32_t *out);
lt_res_t lt_fnum(const void *fat, uint32_t *out);
lt_res_t lt_fget(const void *fat, uint32_t i, lt_fent_t *out);
lt_res_t lt_fpick(const void *fat, uint32_t sm, uint32_t kind,
                  lt_fent_t *out);
lt_res_t lt_fdec(const lt_fent_t *e, uint8_t *dst, uint32_t cap, uint32_t *out);

#endif /* LT_FAT_H */
