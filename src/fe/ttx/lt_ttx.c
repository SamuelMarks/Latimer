/*
 * lt_ttx.c — Tensix front end.
 *
 * One 32-bit word, opcode in the top byte, operand fields wherever the
 * table for that architecture says they are.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_ttx.h"
#include "lt_why.h"
#include <assert.h>

/* ---- Decode ---- */

lt_res_t
lt_tdec(lt_tinst_t *out, uint32_t word, lt_tarch_t arch)
{
    assert(out != NULL);
    assert(lt_ttx_insn > 0u);

    out->mnem = NULL;
    out->op   = word >> 24;
    out->nf   = 0u;

    if (arch == LT_T_UNK || (uint32_t)arch >= (uint32_t)LT_T_COUNT)
        return LT_W0(LT_W_BADTGT, LT_EISA);

    int16_t k = lt_ttx_idx[(uint32_t)arch * 256u + out->op];

    if (k < 0)
        return LT_WHY(LT_W_NODECODE, LT_EHOLE, NULL, 0u, out->op, 0u);
    if ((uint32_t)k >= lt_ttx_insn) return LT_EBAD;

    const lt_ti_t *e = &lt_ttx_ins[k];

    if (e->nf > LT_MAX_TF) return LT_EBAD;
    if ((uint32_t)e->fbase + e->nf > lt_ttx_fldn) return LT_EBAD;

    for (uint32_t i = 0; i < e->nf; i++) {
        const lt_tf_t *f = &lt_ttx_fld[e->fbase + i];

        if (f->w == 0u || (uint32_t)f->lo + f->w > 24u) return LT_EBAD;

        out->fnm[i] = f->name;
        out->fv[i]  = (word >> f->lo) & ((1u << f->w) - 1u);
    }

    out->mnem = e->mnem;
    out->nf   = e->nf;
    return LT_OK;
}
