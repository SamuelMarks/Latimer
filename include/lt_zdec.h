/*
 * lt_zdec.h — the two schemes a fatbin payload arrives compressed in.
 *
 * Neither decoder allocates. The caller owns the output buffer and a payload
 * that will not fit refuses rather than truncates.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_ZDEC_H
#define LT_ZDEC_H

#include "lt.h"

/* ---- Ceilings ---- */

#define LT_Z_BLK   (128u * 1024u)
#define LT_Z_HLOG  11u
#define LT_Z_WMAX  255u

/* ---- src/dev ---- */

lt_res_t lt_l4dec(const uint8_t *src, uint32_t slen, uint8_t *dst,
                  uint32_t cap, uint32_t *out);
lt_res_t lt_zdec(const uint8_t *src, uint32_t slen, uint8_t *dst,
                 uint32_t cap, uint32_t *out);

#endif /* LT_ZDEC_H */
