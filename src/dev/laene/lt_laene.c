/*
 * lt_laene.c — the devices a program was configured with, the memory each
 * one owns, and the copy that is the only way between two of them.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_laene.h"
#include "lt_why.h"
#include <assert.h>

void
lt_laene_reset(void)
{
    assert(LT_MAX_DEV > 0u);
    assert(LT_LAENE_ALIGN != 0u);

    lt_dvzap();
}

/* ---- Bringing one up behind the engine that will run it ---- */

lt_res_t
lt_laene_add(uint32_t gpu, uint32_t tgt, lt_laene_eng_t eng, lt_dvst_t **out)
{
    assert(out != NULL);
    assert(LT_MAX_DEV > 0u);

    return lt_dvadb(gpu, tgt, eng, out);
}

/* ---- Memory the device owns ---- */

lt_res_t
lt_laene_new(lt_dvst_t *d, uint64_t size, uint32_t flags, uint64_t *hout,
             uint64_t *vout)
{
    assert(hout != NULL);
    assert(vout != NULL);

    return lt_dvnew(d, size, flags, hout, vout);
}

/* ---- The lent copy ---- */

lt_res_t
lt_laene_copy(lt_dvst_t *s, uint64_t sva, lt_dvst_t *t, uint64_t tva,
              uint64_t n)
{
    assert(LT_MAX_DEV > 0u);
    assert(LT_LAENE_ALIGN != 0u);

    return lt_dvcpy(s, sva, t, tva, n);
}
