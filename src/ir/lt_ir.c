/*
 * lt_ir.c Lingua's vocabulary.
 *
 * It is purposefully ISA agnostic. So yeah, nothing in here can directly reference any guest ISA or host.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_ir.h"
#include <assert.h>

const char *
lt_itnm(uint32_t t)
{
    assert(t <= (uint32_t)LT_IT_COUNT);

    if (t >= (uint32_t)LT_IT_COUNT) return "";
    return lt_ir_tys[t].name;
}

uint32_t
lt_itbits(uint32_t t)
{
    assert(t <= (uint32_t)LT_IT_COUNT);

    if (t >= (uint32_t)LT_IT_COUNT) return 0u;
    return lt_ir_tys[t].bits;
}

uint32_t
lt_mrun(uint32_t n, uint32_t t)
{
    uint32_t b = n * lt_itbits(t);

    assert(n != 0u && n <= 64u);
    assert(t < (uint32_t)LT_IT_COUNT);

    return (b <= 64u) ? 1u : (b + 63u) / 64u;
}

lt_itcls_t
lt_itcls(uint32_t t)
{
    assert(t <= (uint32_t)LT_IT_COUNT);

    if (t >= (uint32_t)LT_IT_COUNT) return LT_TC_NONE;
    return lt_ir_tys[t].cls;
}

const char *
lt_cmnm(uint32_t m)
{
    assert(m <= (uint32_t)LT_CM_COUNT);

    if (m >= (uint32_t)LT_CM_COUNT) return "";
    return lt_cm_nm[m];
}

const char *
lt_rmnm(uint32_t m)
{
    assert(m <= (uint32_t)LT_RM_COUNT);

    if (m >= (uint32_t)LT_RM_COUNT) return "";
    return lt_rm_nm[m];
}

const char *
lt_srnm(uint32_t r)
{
    assert(r <= (uint32_t)LT_SR_COUNT);

    if (r >= (uint32_t)LT_SR_COUNT) return "";
    return lt_sr_nm[r];
}

const char *
lt_monm(uint32_t m)
{
    assert(m <= (uint32_t)LT_MO_COUNT);

    if (m >= (uint32_t)LT_MO_COUNT) return "";
    return lt_mo_nm[m];
}

const char *
lt_msnm(uint32_t m)
{
    assert(m <= (uint32_t)LT_MS_COUNT);

    if (m >= (uint32_t)LT_MS_COUNT) return "";
    return lt_ms_nm[m];
}

uint32_t
lt_idty(uint32_t op, uint32_t ty)
{
    assert(op <= lt_ir_opn);
    assert(ty <= (uint32_t)LT_IT_COUNT);

    if (op >= lt_ir_opn) return ty;
    if (op == (uint32_t)LT_IR_CMP) return (uint32_t)LT_IT_PRED;
    if (op == (uint32_t)LT_IR_FCLASS) return (uint32_t)LT_IT_PRED;
    if (op == (uint32_t)LT_IR_FFREXPE) return (uint32_t)LT_IT_I32;
    return ty;
}

const char *
lt_irnm(uint32_t op)
{
    assert(lt_ir_opn == (uint32_t)LT_IR_COUNT);

    if (op >= lt_ir_opn) return "";
    return lt_ir_ops[op].name;
}

int
lt_lwtst(lt_lwop_t o, uint64_t v, uint32_t w)
{
    uint64_t r = (uint64_t)w;

    assert(o <= LT_LW_GE);
    assert(o != LT_LW_NONE);

    switch (o) {
    case LT_LW_EQ: return v == r;
    case LT_LW_NE: return v != r;
    case LT_LW_LT: return v <  r;
    case LT_LW_LE: return v <= r;
    case LT_LW_GT: return v >  r;
    case LT_LW_GE: return v >= r;
    case LT_LW_NONE: break;
    }
    return 0;
}
