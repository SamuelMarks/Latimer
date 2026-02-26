/*
 * lt_mmk.c — a litmus test becomes one kernel that runs every thread of it.
 *
 * The lane decides which thread of the test it is, and the placement decides
 * how that choice is made, so the same test runs with its threads inside one
 * wave, inside one workgroup, or in different workgroups. Instances run side
 * by side with a stride between them, which is what turns one execution into
 * a population.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_mm.h"
#include "lt_why.h"

#include <assert.h>

/* ---- Values ---- */

static int32_t kon(lt_blk_t *b, int64_t v, uint32_t ty)
{
    int32_t d = lt_bval(b);

    if (d == LT_V_NONE) return LT_V_NONE;
    if (lt_bemit(b, (uint32_t)LT_IR_CONST, ty, &d, 1u, v, 0u) != LT_OK)
        return LT_V_NONE;
    return d;
}

static int32_t sreg(lt_blk_t *b, uint32_t r)
{
    int32_t d = lt_bval(b);

    if (d == LT_V_NONE) return LT_V_NONE;
    if (lt_bemit(b, (uint32_t)LT_IR_SREG, (uint32_t)LT_IT_U32, &d, 1u,
                 (int64_t)r, 0u) != LT_OK) return LT_V_NONE;
    return d;
}

static int32_t bin(lt_blk_t *b, uint32_t op, uint32_t ty, int32_t x, int32_t y)
{
    int32_t a[3];

    if (x == LT_V_NONE || y == LT_V_NONE) return LT_V_NONE;
    a[0] = lt_bval(b);
    a[1] = x;
    a[2] = y;
    if (a[0] == LT_V_NONE) return LT_V_NONE;
    if (lt_bemit(b, op, ty, a, 3u, 0, 0u) != LT_OK) return LT_V_NONE;
    return a[0];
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


/* ---- Where a lane sits ---- */

/* who and inst come out of the lane and the workgroup, and how depends on the
 * placement. A lane that is neither thread of the test is given a who that no
 * thread matches, so it runs none of the test. */

typedef struct {
    int32_t who;
    int32_t inst;
} lt_mplc_t;

static int32_t pick(lt_blk_t *b, int32_t c, int32_t x, int32_t y)
{
    int32_t a[4];

    if (c == LT_V_NONE || x == LT_V_NONE || y == LT_V_NONE) return LT_V_NONE;
    a[0] = lt_bval(b);
    a[1] = x;
    a[2] = y;
    a[3] = c;
    if (a[0] == LT_V_NONE) return LT_V_NONE;
    if (lt_bemit(b, (uint32_t)LT_IR_SEL, (uint32_t)LT_IT_U32, a, 4u, 0, 0u)
        != LT_OK) return LT_V_NONE;
    return a[0];
}

static int32_t iseq(lt_blk_t *b, int32_t x, int32_t y)
{
    int32_t a[3];

    if (x == LT_V_NONE || y == LT_V_NONE) return LT_V_NONE;
    a[0] = lt_bval(b);
    a[1] = x;
    a[2] = y;
    if (a[0] == LT_V_NONE) return LT_V_NONE;
    if (lt_bemit(b, (uint32_t)LT_IR_CMP, (uint32_t)LT_IT_U32, a, 3u,
                 (int64_t)LT_CM_EQ, 0u) != LT_OK) return LT_V_NONE;
    return a[0];
}

static lt_mplc_t place(lt_blk_t *b, uint32_t pl, uint32_t wave)
{
    lt_mplc_t p   = { LT_V_NONE, LT_V_NONE };
    uint32_t  u32 = (uint32_t)LT_IT_U32;
    int32_t   lid = sreg(b, (uint32_t)LT_SR_LID_X);
    int32_t   gid = sreg(b, (uint32_t)LT_SR_GID_X);
    int32_t   two = kon(b, 2, u32);
    int32_t   nil = kon(b, 0, u32);
    int32_t   out = kon(b, LT_LM_NOBODY, u32);
    int32_t   w   = kon(b, (int64_t)wave, u32);

    if (lid == LT_V_NONE || gid == LT_V_NONE) return p;

    switch (pl) {
    case 0u:
        p.who  = bin(b, (uint32_t)LT_IR_IREM, u32, lid, two);
        p.inst = bin(b, (uint32_t)LT_IR_IDIV, u32, lid, two);
        break;
    case 1u: {
        int32_t off = bin(b, (uint32_t)LT_IR_IREM, u32, lid, w);
        int32_t wv  = bin(b, (uint32_t)LT_IR_IDIV, u32, lid, w);
        int32_t in  = iseq(b, off, nil);

        p.who  = pick(b, in, pick(b, iseq(b, wv, nil), nil,
                                  pick(b, iseq(b, wv, kon(b, 1, u32)),
                                       kon(b, 1, u32), out)), out);
        p.inst = gid;
        break;
    }
    default: {
        /* The two threads of one instance sit half a grid apart rather than
         * side by side. Adjacent workgroups tend to be dispatched together and
         * in order, which serialises the very thing the test is asking about. */
        int32_t in   = iseq(b, lid, nil);
        int32_t gsz  = sreg(b, (uint32_t)LT_SR_GSZ_X);
        int32_t half = bin(b, (uint32_t)LT_IR_IDIV, u32, gsz, two);

        p.who  = pick(b, in, bin(b, (uint32_t)LT_IR_IDIV, u32, gid, half), out);
        p.inst = bin(b, (uint32_t)LT_IR_IREM, u32, gid, half);
        break;
    }
    }
    return p;
}

/* ---- Staggering the start ---- */

/* Two threads of one instance are started a different number of iterations
 * apart, and the gap sweeps the whole range as the instance index climbs, so
 * across a population some pairs meet. A rendezvous would be stronger and is
 * not available: at samewave the two threads are lanes of one wave under an
 * exec mask, so one cannot wait on the other without waiting for itself. The
 * loop is counted rather than a spin for the same reason it is bounded
 * everywhere else here. */

static lt_res_t into(lt_blk_t *b, uint32_t op, int32_t dst, int32_t x,
                     int32_t y)
{
    int32_t a[3];

    if (dst == LT_V_NONE || x == LT_V_NONE || y == LT_V_NONE) return LT_EBAD;
    a[0] = dst;
    a[1] = x;
    a[2] = y;
    return lt_bemit(b, op, (uint32_t)LT_IT_U32, a, 3u, 0, 0u);
}

static lt_res_t stagger(lt_blk_t *b, const lt_mplc_t *p)
{
    uint32_t u32 = (uint32_t)LT_IT_U32;
    int32_t  k   = kon(b, LT_LM_STEP, u32);
    int32_t  top_= kon(b, LT_LM_NINST - 1u, u32);
    int32_t  one = kon(b, 1, u32);
    int32_t  nil = kon(b, 0, u32);
    int32_t  i   = bin(b, (uint32_t)LT_IR_IMUL, u32, p->inst, k);
    int32_t  far = bin(b, (uint32_t)LT_IR_IMUL, u32,
                       bin(b, (uint32_t)LT_IR_ISUB, u32, top_, p->inst), k);
    int32_t  n   = pick(b, i, far, iseq(b, p->who, nil));
    int32_t  top = lt_bget(b, "$dtop", 5u);
    int32_t  end = lt_bget(b, "$dend", 5u);
    int32_t  a[2];

    if (n == LT_V_NONE || top == LT_L_NONE || end == LT_L_NONE)
        return LT_EFULL;
    if (lt_bmark(b, "$dtop", 5u) != LT_OK) return LT_EFULL;
    a[0] = iseq(b, n, nil);
    a[1] = end;
    if (a[0] == LT_V_NONE) return LT_EFULL;
    if (lt_bemit(b, (uint32_t)LT_IR_BRC, (uint32_t)LT_IT_NONE, a, 2u, 0, 0u)
        != LT_OK) return LT_EFULL;
    if (into(b, (uint32_t)LT_IR_ISUB, n, n, one) != LT_OK) return LT_EFULL;
    if (lt_bemit(b, (uint32_t)LT_IR_BR, (uint32_t)LT_IT_NONE, &top, 1u, 0, 0u)
        != LT_OK) return LT_EFULL;
    return lt_bmark(b, "$dend", 5u);
}

/* ---- The body ---- */

static int32_t wide(lt_blk_t *b, int32_t v)
{
    int32_t a[2];

    if (v == LT_V_NONE) return LT_V_NONE;
    a[0] = lt_bval(b);
    a[1] = v;
    if (a[0] == LT_V_NONE) return LT_V_NONE;
    if (lt_bemit(b, (uint32_t)LT_IR_CVT, (uint32_t)LT_IT_U64, a, 2u,
                 LT_CPACK(LT_RM_RNE, LT_IT_U32), 0u) != LT_OK)
        return LT_V_NONE;
    return a[0];
}

static int32_t addr(lt_blk_t *b, uint32_t loc, int32_t inst)
{
    int32_t p = argp(b, loc);
    int32_t s = kon(b, LT_LM_STRIDE, (uint32_t)LT_IT_U64);
    int32_t o = bin(b, (uint32_t)LT_IR_IMUL, (uint32_t)LT_IT_U64, inst, s);

    return bin(b, (uint32_t)LT_IR_IADD, (uint32_t)LT_IT_U64, p, o);
}

static lt_res_t one(lt_blk_t *b, const lt_mop_t *o, int32_t inst, int32_t *rv)
{
    int32_t  a[4];
    int64_t  im = LT_MPACK(o->ord, o->scp);
    int32_t  z  = kon(b, 0, (uint32_t)LT_IT_U64);
    uint32_t i32 = (uint32_t)LT_IT_I32;

    switch (o->kind) {
    case LT_MK_LD:
        a[0] = lt_bval(b);
        a[1] = addr(b, (uint32_t)o->loc, inst);
        a[2] = z;
        if (a[0] == LT_V_NONE || a[1] == LT_V_NONE) return LT_EFULL;
        if (lt_bemit(b, (uint32_t)LT_IR_LOAD, i32, a, 3u, im, 0u) != LT_OK)
            return LT_EFULL;
        rv[o->reg] = a[0];
        return LT_OK;
    case LT_MK_ST:
        a[0] = addr(b, (uint32_t)o->loc, inst);
        a[1] = z;
        a[2] = (o->reg >= 0) ? rv[o->reg] : kon(b, o->val, i32);
        if (a[0] == LT_V_NONE || a[2] == LT_V_NONE) return LT_EFULL;
        return lt_bemit(b, (uint32_t)LT_IR_STORE, i32, a, 3u, im, 0u);
    case LT_MK_RMWADD:
    case LT_MK_RMWXCH:
        a[0] = lt_bval(b);
        a[1] = addr(b, (uint32_t)o->loc, inst);
        a[2] = z;
        a[3] = kon(b, o->val, i32);
        if (a[0] == LT_V_NONE || a[1] == LT_V_NONE || a[3] == LT_V_NONE)
            return LT_EFULL;
        if (lt_bemit(b, (o->kind == LT_MK_RMWADD)
                        ? (uint32_t)LT_IR_ATOMADD : (uint32_t)LT_IR_ATOMXCH,
                     i32, a, 4u, im, 0u) != LT_OK) return LT_EFULL;
        rv[o->reg] = a[0];
        return LT_OK;
    case LT_MK_FENCE:
        return lt_bemit(b, (uint32_t)LT_IR_FENCE, (uint32_t)LT_IT_NONE, NULL,
                        0u, im, 0u);
    case LT_MK_COUNT:
    default:
        return LT_EBAD;
    }
}

static lt_res_t results(lt_blk_t *b, const lt_mtst_t *t, const lt_mplc_t *p,
                        const int32_t *rv, uint32_t th)
{
    uint32_t u64 = (uint32_t)LT_IT_U64;
    int32_t  out = argp(b, t->nloc);
    int32_t  wid = kon(b, (int64_t)t->nreg * 4, u64);
    int32_t  bse = bin(b, (uint32_t)LT_IR_IMUL, u64, p->inst, wid);

    if (out == LT_V_NONE || bse == LT_V_NONE) return LT_EFULL;
    bse = bin(b, (uint32_t)LT_IR_IADD, u64, out, bse);

    for (uint32_t r = 0; r < t->nreg; r++) {
        int32_t a[3];

        if (rv[r] == LT_V_NONE) continue;
        if (lt_lm_reg[t->ireg + r].th != th) continue;
        a[0] = bse;
        a[1] = kon(b, (int64_t)r * 4, u64);
        a[2] = rv[r];
        if (a[1] == LT_V_NONE) return LT_EFULL;
        if (lt_bemit(b, (uint32_t)LT_IR_STORE, (uint32_t)LT_IT_I32, a, 3u,
                     LT_MPACK(LT_MO_WEAK, LT_MS_LANE), 0u) != LT_OK)
            return LT_EFULL;
    }
    return LT_OK;
}

static lt_res_t thread(lt_blk_t *b, const lt_mtst_t *t, uint32_t th,
                       const lt_mplc_t *p, int32_t *rv)
{
    int32_t g = iseq(b, p->who, kon(b, (int64_t)th, (uint32_t)LT_IT_U32));

    if (g == LT_V_NONE) return LT_EFULL;
    if (lt_bemit(b, (uint32_t)LT_IR_PUSHEXEC, (uint32_t)LT_IT_NONE, NULL, 0u,
                 0, 0u) != LT_OK) return LT_EFULL;
    if (lt_bemit(b, (uint32_t)LT_IR_ANDEXEC, (uint32_t)LT_IT_PRED, &g, 1u, 0,
                 0u) != LT_OK) return LT_EFULL;

    for (uint32_t i = 0; i < t->nop; i++) {
        const lt_mop_t *o = &lt_lm_op[t->iop + i];
        lt_res_t        rc;

        if (o->th != th) continue;
        rc = one(b, o, p->inst, rv);
        if (rc != LT_OK) return rc;
    }
    if (results(b, t, p, rv, th) != LT_OK) return LT_EFULL;
    return lt_bemit(b, (uint32_t)LT_IR_POPEXEC, (uint32_t)LT_IT_NONE, NULL, 0u,
                    0, 0u);
}

/* ---- The kernel ---- */


lt_res_t
lt_mkrn(const lt_mtst_t *t, uint32_t pl, uint32_t wave, lt_blk_t *b)
{
    int32_t   rv[LT_LM_MAXREG];
    lt_mplc_t p;
    lt_res_t  rc;

    assert(t != NULL);
    assert(b != NULL);
    assert(wave > 0u);

    if (t->nreg > LT_LM_MAXREG) return LT_EBAD;
    if (t->nth > 2u)
        return LT_WHY(LT_W_TOOTHRD, LT_EHOLE, t->name, 0u, t->nth, 2u);
    lt_bini(b);
    for (uint32_t i = 0; i < LT_LM_MAXREG; i++) rv[i] = LT_V_NONE;

    p = place(b, pl, wave);
    if (p.who == LT_V_NONE || p.inst == LT_V_NONE) return LT_EFULL;
    rc = stagger(b, &p);
    if (rc != LT_OK) return rc;

    p.inst = wide(b, p.inst);
    if (p.inst == LT_V_NONE) return LT_EFULL;

    for (uint32_t th = 0; th < t->nth; th++) {
        rc = thread(b, t, th, &p, rv);
        if (rc != LT_OK) return rc;
    }

    if (lt_bemit(b, (uint32_t)LT_IR_EXIT, (uint32_t)LT_IT_NONE, NULL, 0u, 0,
                 0u) != LT_OK) return LT_EFULL;
    return lt_bfix(b);
}
