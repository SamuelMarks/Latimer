/* Generated from spec/reg by gen/ltgen.ml. Do not edit. */
/* A block is a version of a register file; an ASIC is a list of them. */

#ifndef LT_REG_IDS_H
#define LT_REG_IDS_H

#include <stdint.h>

#define LT_RK_SEM   0u
#define LT_RK_PLAIN 1u
#define LT_RK_WALL  2u
#define LT_RG_NSEG  6u

typedef enum {
    LT_RB_GC       =  0,
    LT_RB_GMC      =  1,
    LT_RB_IH       =  2,
    LT_RB_NBIO     =  3,
    LT_RB_MP0      =  4,
    LT_RB_MP1      =  5,
    LT_RB_SMUIO    =  6,
    LT_RB_HDP      =  7,
    LT_RB_ATHUB    =  8,
    LT_RB_SDMA0    =  9,
    LT_RB_COUNT    = 10
} lt_rblk_t;

typedef struct {
    uint32_t    code;
    uint32_t    reset;
    uint8_t     kind;
    const char *name;
} lt_rgent_t;

typedef struct {
    lt_rblk_t   blk;
    uint16_t    hwid;
    uint8_t     maj;
    uint8_t     min;
    uint8_t     rev;
    const char *file;
    uint32_t    base[LT_RG_NSEG];
} lt_rgblk_t;

typedef struct {
    const char *name;
    const char *src;
    uint32_t    nblk;
    lt_rgblk_t  blk[LT_RB_COUNT];
} lt_rgasic_t;

extern const lt_rgasic_t lt_rg_asic[];
extern const uint32_t    lt_rg_asicn;
extern const char *const lt_rg_bname[];

#endif
