/*
 * lt_mmb.c — a litmus test becomes one Lingua block per thread.
 *
 * Argument N is the pointer to location N, and the argument after the last
 * location is where a thread leaves its registers for the harness to read.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_mm.h"

#include <assert.h>

/* ---- Building ---- */

static int32_t kon(lt_blk_t *b, int64_t v, uint32_t ty)
{
    int32_t d = lt_bval(b);

    if (d == LT_V_NONE) return LT_V_NONE;
    if (lt_bemit(b, (uint32_t)LT_IR_CONST, ty, &d, 1u, v, 0u) != LT_OK)
        return LT_V_NONE;
    return d;
}

static int32_t argp(lt_blk_t *b, uint32_t n)
{
    int32_t k = kon(b, (int64_t)n, (uint32_t)LT_IT_U32);
    int32_t a[2];

    if (k == LT_V_NONE) return LT_V_NONE;
    a[0] = lt_bval(b);
    a[1] = k;
    if (a[0] == LT_V_NONE) return LT_V_NONE;
    if (lt_bemit(b, (uint32_t)LT_IR_ARG, (uint32_t)LT_IT_U64, a, 2u, 0, 0u)
        != LT_OK) return LT_V_NONE;
    return a[0];
}

static lt_res_t emit1(lt_blk_t *b, const lt_mop_t *o, int32_t zero,
                      int32_t *rv)
{
    int32_t a[3];
    int64_t im = LT_MPACK(o->ord, o->scp);

    switch (o->kind) {
    case LT_MK_LD:
        if (o->loc < 0 || o->reg < 0) return LT_EBAD;
        a[0] = lt_bval(b);
        a[1] = argp(b, (uint32_t)o->loc);
        a[2] = zero;
        if (a[0] == LT_V_NONE || a[1] == LT_V_NONE) return LT_EFULL;
        if (lt_bemit(b, (uint32_t)LT_IR_LOAD, (uint32_t)LT_IT_I32, a, 3u,
                     im, 0u) != LT_OK) return LT_EFULL;
        rv[o->reg] = a[0];
        return LT_OK;
    case LT_MK_ST:
        if (o->loc < 0) return LT_EBAD;
        a[0] = argp(b, (uint32_t)o->loc);
        a[1] = zero;
        a[2] = (o->reg >= 0) ? rv[o->reg]
                             : kon(b, o->val, (uint32_t)LT_IT_I32);
        if (a[0] == LT_V_NONE || a[2] == LT_V_NONE) return LT_EFULL;
        return lt_bemit(b, (uint32_t)LT_IR_STORE, (uint32_t)LT_IT_I32, a, 3u,
                        im, 0u);
    case LT_MK_RMWADD:
    case LT_MK_RMWXCH: {
        int32_t v[4];

        if (o->loc < 0 || o->reg < 0) return LT_EBAD;
        v[0] = lt_bval(b);
        v[1] = argp(b, (uint32_t)o->loc);
        v[2] = zero;
        v[3] = kon(b, o->val, (uint32_t)LT_IT_I32);
        if (v[0] == LT_V_NONE || v[1] == LT_V_NONE || v[3] == LT_V_NONE)
            return LT_EFULL;
        if (lt_bemit(b, (o->kind == LT_MK_RMWADD)
                        ? (uint32_t)LT_IR_ATOMADD : (uint32_t)LT_IR_ATOMXCH,
                     (uint32_t)LT_IT_I32, v, 4u, im, 0u) != LT_OK)
            return LT_EFULL;
        rv[o->reg] = v[0];
        return LT_OK;
    }
    case LT_MK_FENCE:
        return lt_bemit(b, (uint32_t)LT_IR_FENCE, (uint32_t)LT_IT_NONE, NULL,
                        0u, im, 0u);
    case LT_MK_COUNT:
    default:
        return LT_EBAD;
    }
}

static lt_res_t wrreg(lt_blk_t *b, const lt_mtst_t *t, uint32_t th,
                      const int32_t *rv)
{
    for (uint32_t r = 0; r < t->nreg; r++) {
        const lt_mreg_t *g = &lt_lm_reg[t->ireg + r];
        int32_t          a[3];

        if (g->th != th || rv[r] == LT_V_NONE) continue;
        a[0] = argp(b, (uint32_t)t->nloc);
        a[1] = kon(b, (int64_t)r * 4, (uint32_t)LT_IT_U64);
        a[2] = rv[r];
        if (a[0] == LT_V_NONE || a[1] == LT_V_NONE) return LT_EFULL;
        if (lt_bemit(b, (uint32_t)LT_IR_STORE, (uint32_t)LT_IT_I32, a, 3u,
                     LT_MPACK(LT_MO_WEAK, LT_MS_LANE), 0u) != LT_OK)
            return LT_EFULL;
    }
    return LT_OK;
}

lt_res_t
lt_mbld(const lt_mtst_t *t, uint32_t th, lt_blk_t *b)
{
    int32_t  rv[LT_LM_MAXREG];
    int32_t  zero;
    lt_res_t rc;

    assert(t != NULL);
    assert(b != NULL);
    assert(th < t->nth);

    if (t->nreg > LT_LM_MAXREG) return LT_EBAD;
    lt_bini(b);
    for (uint32_t i = 0; i < LT_LM_MAXREG; i++) rv[i] = LT_V_NONE;

    zero = kon(b, 0, (uint32_t)LT_IT_U64);
    if (zero == LT_V_NONE) return LT_EFULL;

    for (uint32_t i = 0; i < t->nop; i++) {
        const lt_mop_t *o = &lt_lm_op[t->iop + i];

        if (o->th != th) continue;
        rc = emit1(b, o, zero, rv);
        if (rc != LT_OK) return rc;
    }

    rc = wrreg(b, t, th, rv);
    if (rc != LT_OK) return rc;
    if (lt_bemit(b, (uint32_t)LT_IR_EXIT, (uint32_t)LT_IT_NONE, NULL, 0u, 0,
                 0u) != LT_OK) return LT_EFULL;
    return lt_bfix(b);
}
