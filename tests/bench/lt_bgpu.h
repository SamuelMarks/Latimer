/*
 * lt_bgpu.h — the cards, and how long they take to run something.
 *
 * CUDA through the installed driver and Vulkan through the SPIR-V back
 * end's own runtime, each opened by name at run time. A figure here is the
 * difference between N launches of a kernel and N of an empty one, so the
 * launch cost cancels rather than being estimated away.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_BGPU_H
#define LT_BGPU_H

#include "lt.h"
#include "lt_prm.h"
#include "lt_spv.h"

/* ---- Ceilings ---- */

#define LT_G_NSLOT  5u
#define LT_G_ORIG   0u
#define LT_G_OURS   1u
#define LT_G_NULL   2u
#define LT_G_BARE   3u
#define LT_G_PADD   4u

#define LT_G_SCRAT  (256u * 1024u)
#define LT_G_HEAD   (64u * 1024u)
#define LT_G_PRM    1024u
#define LT_G_VBUF   (8u * 1024u)

/* ---- The NVIDIA card, through the driver ---- */

lt_res_t    lt_gcini(void);
const char *lt_gcnam(void);
uint64_t    lt_gcscr(void);
uint64_t    lt_gcprm(void);
lt_res_t    lt_gcmod(uint32_t s, const uint8_t *img, const char *nm);
uint32_t    lt_gcreg(uint32_t s);
uint32_t    lt_gcatt(uint32_t a);
lt_res_t    lt_gcput(const uint8_t *sd, const uint8_t *pb, uint32_t pn);
lt_res_t    lt_gcgo(uint32_t s, const void *pb, uint32_t pn, uint32_t gx,
                    uint32_t bx, uint32_t sm, uint32_t rp, double *ns);
lt_res_t    lt_gcget(uint8_t *out);

/* ---- Whatever Vulkan found, which may be either vendor ---- */

lt_res_t    lt_gvini(void);
const char *lt_gvnam(void);
uint32_t    lt_gvsg(void);
lt_res_t    lt_gvset(const lt_kprm_t *p, const uint8_t *sd);
lt_res_t    lt_gvgo(const lt_kmod_t *m, uint32_t gx, uint32_t rp, double *ns);
uint64_t    lt_gvdig(void);

#endif /* LT_BGPU_H */
