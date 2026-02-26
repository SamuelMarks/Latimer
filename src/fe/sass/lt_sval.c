/*
 * lt_sval.c — the words a SASS field's bits go by.
 *
 * One place for the decoder, the assembler and the dumps. An instruction
 * may override the format's naming of a field, and where it does, the
 * format's names stop applying to it entirely. It also answers who named a
 * field, which is not always whoever named the instruction around it.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_sass.h"
#include <assert.h>
#include <string.h>

static int owns(const char *mn, uint32_t f)
{
    assert(f < (uint32_t)LT_SN_COUNT);

    if (mn == NULL) return 0;
    for (uint32_t k = 0; k < lt_svtbn; k++)
        if ((uint32_t)lt_svtb[k].fld == f && lt_svtb[k].mnem != NULL
            && strcmp(lt_svtb[k].mnem, mn) == 0) return 1;
    return 0;
}

lt_svk_t
lt_svkd(const char *mn, uint32_t f)
{
    assert(f < (uint32_t)LT_SN_COUNT);
    assert(LT_SV_COUNT > LT_SV_NAMED);

    if (owns(mn, f)) return LT_SV_NAMED;
    return (lt_svk_t)lt_svknd[f];
}

const char *
lt_svnm(const char *mn, uint32_t f, uint64_t v)
{
    int own = owns(mn, f);

    assert(f < (uint32_t)LT_SN_COUNT);
    assert(v < (1ull << 63));

    if (v > 255u) return NULL;
    for (uint32_t k = 0; k < lt_svtbn; k++) {
        const lt_sval_t *r = &lt_svtb[k];

        if ((uint32_t)r->fld != f || (uint64_t)r->val != v) continue;
        if (own) {
            if (r->mnem != NULL && strcmp(r->mnem, mn) == 0) return r->name;
        } else if (r->mnem == NULL) {
            return r->name;
        }
    }
    return NULL;
}

int
lt_svfv(const char *mn, uint32_t f, const char *nm, uint64_t *v)
{
    int own = owns(mn, f);

    assert(f < (uint32_t)LT_SN_COUNT);
    assert(nm != NULL && v != NULL);

    for (uint32_t k = 0; k < lt_svtbn; k++) {
        const lt_sval_t *r = &lt_svtb[k];

        if ((uint32_t)r->fld != f || strcmp(r->name, nm) != 0) continue;
        if (own) {
            if (r->mnem == NULL || strcmp(r->mnem, mn) != 0) continue;
        } else if (r->mnem != NULL) {
            continue;
        }
        *v = r->val;
        return 1;
    }
    return 0;
}

const char *
lt_sfsc(const char *mn, uint32_t f)
{
    assert(f < (uint32_t)LT_SN_COUNT);
    assert(lt_sfsrcn > 0u);

    if (mn == NULL) return NULL;
    for (uint32_t k = 0; k < lt_sinsn; k++) {
        const lt_si_t *e = &lt_sins[k];

        if (strcmp(e->mnem, mn) != 0) continue;
        for (uint32_t j = 0; j < e->fcnt; j++) {
            const lt_sfld_t g = lt_sfld[e->fbase + j];

            if ((uint32_t)g.id != f) continue;
            return g.src < lt_sfsrcn ? lt_sfsrc[g.src] : NULL;
        }
    }
    return NULL;
}
