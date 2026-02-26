/*
 * lt_xdis.c — block discovery.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_xdis.h"
#include <assert.h>

/* ---- Target set ---- */

void
lt_xtclr(lt_xtg_t *t)
{
    assert(t != NULL);
    assert(LT_MAX_XTGT != 0u);

    t->n = 0u;
}

int
lt_xthas(const lt_xtg_t *t, uint32_t at)
{
    assert(t != NULL);
    assert(t->n <= LT_MAX_XTGT);

    for (uint32_t k = 0; k < t->n && k < LT_MAX_XTGT; k++)
        if (t->at[k] == at) return 1;
    return 0;
}

lt_xts_t
lt_xtchk(int64_t tgt, uint32_t size, uint32_t align)
{
    assert(align != 0u);
    assert((align & (align - 1u)) == 0u);

    if (tgt < 0 || tgt >= (int64_t)size)          return LT_XT_RANGE;
    if ((tgt & (int64_t)(align - 1u)) != 0)       return LT_XT_ALIGN;
    return LT_XT_OK;
}

lt_xts_t
lt_xtadd(lt_xtg_t *t, uint32_t at)
{
    assert(t != NULL);
    assert(t->n <= LT_MAX_XTGT);

    if (lt_xthas(t, at))     return LT_XT_OK;
    if (t->n >= LT_MAX_XTGT) return LT_XT_FULL;
    t->at[t->n++] = at;
    return LT_XT_OK;
}
