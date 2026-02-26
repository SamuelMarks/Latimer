/* Generated from spec/kfd/node.spec and spec/tt/prop.spec by gen/ltgen.ml. Do not edit. */
/* Every value a presented target carries, and where it was read. */

#ifndef LT_DEVP_IDS_H
#define LT_DEVP_IDS_H

#include <stdint.h>

#define LT_DPV_AMD    0u
#define LT_DPV_TT     1u

#define LT_DP_NODE   0u
#define LT_DP_MEM    1u
#define LT_DP_LINK   2u
#define LT_DP_TTDEV  3u
#define LT_DP_TTDRV  4u
#define LT_DP_TTSYS  5u
#define LT_DP_COUNT  6u

typedef struct {
    const char *name;
    const char *src;
    uint64_t    val;
    uint32_t    vend;
    uint32_t    tgt;
    uint32_t    kind;
    uint32_t    pad;
} lt_dpv_t;

extern const lt_dpv_t lt_dpv[];
extern const uint32_t lt_dpvn;

#endif
