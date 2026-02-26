/*
 * lt_rgmes.c — mes 11.0: the scheduler firmware's queue, one API frame at
 * a time. A queue it is asked to add becomes a hardware queue here and, if
 * it is AQL, a queue in dev/core as well.
 *
 * (c) 2026 Zane Hambly.
 */

#include "reg.h"
#include <string.h>
#include <assert.h>

/* ---- One frame ---- */

static uint8_t FRM[LT_ME_Z_ADDQ];

static const char *opnam(uint32_t op)
{
    assert(lt_me_cstn > 0u);
    assert(op < 256u);

    for (uint32_t i = 0u; i < lt_me_cstn && i < 512u; i++)
        if (lt_me_cst[i].val == op && strncmp(lt_me_cst[i].name, "mes_sch_api_", 12u) == 0)
            return lt_me_cst[i].name;
    return "mes_sch_api_unknown";
}

static lt_res_t done(const lt_rq_t *q, uint32_t stat)
{
    uint64_t fa = lt_dvg64(FRM + (stat & 0xFFFFu), LT_ME_STATUS_API_COMPLETION_FENCE_ADDR);
    uint64_t fv = lt_dvg64(FRM + (stat & 0xFFFFu), LT_ME_STATUS_API_COMPLETION_FENCE_VALUE);
    uint8_t *p;

    assert(q != NULL);
    assert((stat >> 16) == LT_ME_Z_STATUS);

    if (fa == 0u) return LT_OK;
    p = lt_dvptr(lt_dvix(0u), 0u, fa, 8u);
    if (p == NULL) return LT_WHY(LT_W_RFENCE, LT_EBAD, "api_status", 0u,
                                 (uint32_t)(fa >> 32), (uint32_t)fa);
    lt_dvp64(p, 0x00080000u, fv);
    return LT_OK;
}

/* ---- The process a queue belongs to gets a VMID once ---- */

static lt_res_t vmidof(uint64_t ctx, uint32_t *out)
{
    lt_rproc_t *p = NULL;

    assert(out != NULL);
    assert(LT_MAX_RPROC > 0u);

    for (uint32_t i = 0u; i < LT_MAX_RPROC; i++) {
        if (LT_RG.proc[i].live != 0u && LT_RG.proc[i].ctx == ctx) {
            *out = LT_RG.proc[i].vmid;
            return LT_OK;
        }
        if (LT_RG.proc[i].live == 0u && p == NULL) p = &LT_RG.proc[i];
    }
    if (p == NULL) return LT_WHY(LT_W_RVMID, LT_EFULL, "process", 0u, LT_RG.nproc,
                                 LT_MAX_RPROC);
    for (uint32_t v = 1u; v < LT_MAX_DVM; v++) {
        int used = 0;
        if (((LT_RG.mesvmask >> v) & 1u) == 0u) continue;
        for (uint32_t i = 0u; i < LT_MAX_RPROC; i++)
            if (LT_RG.proc[i].live != 0u && LT_RG.proc[i].vmid == v) used = 1;
        if (used) continue;
        p->ctx = ctx; p->vmid = v; p->live = 1u;
        LT_RG.nproc++;
        *out = v;
        return LT_OK;
    }
    return LT_WHY(LT_W_RVMID, LT_EFULL, "process", 0u, LT_RG.mesvmask, LT_MAX_DVM);
}

static lt_res_t program(uint32_t vmid)
{
    uint64_t pdb = lt_dvg64(FRM, LT_ME_ADDQ_PAGE_TABLE_BASE_ADDR);
    uint64_t va0 = lt_dvg64(FRM, LT_ME_ADDQ_PROCESS_VA_START);
    uint64_t va1 = lt_dvg64(FRM, LT_ME_ADDQ_PROCESS_VA_END);
    uint32_t cntl = lt_dvg32(FRM, LT_ME_ADDQ_VM_CONTEXT_CNTL);
    uint32_t stride = LT_R_GC_GCVM_CONTEXT1_PAGE_TABLE_BASE_ADDR_LO32
                      - LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_BASE_ADDR_LO32;
    lt_res_t rc;

    assert(vmid > 0u && vmid < LT_MAX_DVM);
    assert(stride == 2u);

    rc = lt_rgwr(lt_rgabs(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_BASE_ADDR_LO32 + stride * vmid),
                 (uint32_t)pdb);
    if (rc == LT_OK)
        rc = lt_rgwr(lt_rgabs(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_BASE_ADDR_HI32 + stride * vmid),
                     (uint32_t)(pdb >> 32));
    if (rc == LT_OK)
        rc = lt_rgwr(lt_rgabs(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_START_ADDR_LO32 + stride * vmid),
                     (uint32_t)va0);
    if (rc == LT_OK)
        rc = lt_rgwr(lt_rgabs(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_START_ADDR_HI32 + stride * vmid),
                     (uint32_t)(va0 >> 32));
    if (rc == LT_OK)
        rc = lt_rgwr(lt_rgabs(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_END_ADDR_LO32 + stride * vmid),
                     (uint32_t)va1);
    if (rc == LT_OK)
        rc = lt_rgwr(lt_rgabs(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_PAGE_TABLE_END_ADDR_HI32 + stride * vmid),
                     (uint32_t)(va1 >> 32));
    if (rc == LT_OK)
        rc = lt_rgwr(lt_rgabs(LT_RB_GC, LT_R_GC_GCVM_CONTEXT0_CNTL + vmid),
                     lt_rgput(cntl, LT_RB_GC_GCVM_CONTEXT0_CNTL_ENABLE_CONTEXT, 1u));
    return rc;
}

/* ---- ADD_QUEUE, both the legacy kernel queues and a process's own ---- */

static lt_res_t addq(void)
{
    uint32_t ty = lt_dvg32(FRM, LT_ME_ADDQ_QUEUE_TYPE);
    uint32_t db = lt_dvg32(FRM, LT_ME_ADDQ_DOORBELL_OFFSET);
    uint64_t mqd = lt_dvg64(FRM, LT_ME_ADDQ_MQD_ADDR);
    uint32_t flags = lt_dvg32(FRM, LT_ME_ADDQ_IS_AQL_QUEUE);
    uint32_t vmid = 0u, kind;
    lt_res_t rc;

    assert(LT_ME_ADDQ_IS_AQL_QUEUE == LT_ME_ADDQ_MAP_LEGACY_KQ);
    assert(LT_RG.up != 0u);

    if (LT_RG.mesrsc == 0u)
        return LT_WHY(LT_W_RMESRSC, LT_EHOLE, "add_queue", 0u, db, ty);
    if (ty == LT_ME_MES_QUEUE_TYPE_GFX) kind = LT_RQ_GFX;
    else if (ty == LT_ME_MES_QUEUE_TYPE_COMPUTE) kind = LT_RQ_COMP;
    else return LT_WHY(LT_W_RMESQ, LT_EHOLE, "add_queue", 0u, ty, db);
    if (lt_rgfld(flags, LT_ME_B_ADDQ_MAP_LEGACY_KQ))
        return lt_rgqmq(kind, mqd, db, 0u, (kind == LT_RQ_GFX) ? 0u : 1u,
                         lt_dvg32(FRM, LT_ME_ADDQ_PIPE_ID),
                         lt_dvg32(FRM, LT_ME_ADDQ_QUEUE_ID));
    if (kind == LT_RQ_GFX)
        return LT_WHY(LT_W_RMESQ, LT_EHOLE, "add_queue", 1u, ty, db);
    rc = vmidof(lt_dvg64(FRM, LT_ME_ADDQ_PROCESS_CONTEXT_ADDR), &vmid);
    if (rc != LT_OK) return rc;
    rc = program(vmid);
    if (rc != LT_OK) return rc;
    if (lt_rgfld(flags, LT_ME_B_ADDQ_IS_AQL_QUEUE)) kind = LT_RQ_AQL;
    return lt_rgqmq(kind, mqd, db, vmid, 1u, 0u, 0u);
}

/* ---- MISC ---- */

static lt_res_t misc(void)
{
    uint32_t op = lt_dvg32(FRM, LT_ME_MISC_OPCODE);
    const uint8_t *a = FRM + (LT_ME_MISC_WRITE_REG & 0xFFFFu);
    uint32_t got;
    uint8_t *p;
    lt_res_t rc;

    assert(LT_ME_MISC_WRITE_REG == LT_ME_MISC_READ_REG || (LT_ME_MISC_READ_REG & 0xFFFFu) == (LT_ME_MISC_WRITE_REG & 0xFFFFu));
    assert(LT_RG.up != 0u);

    switch (op) {
    case LT_ME_MESAPI_MISC__WRITE_REG:
        return lt_rgwr(lt_dvg32(a, LT_ME_WREG_REG_OFFSET), lt_dvg32(a, LT_ME_WREG_REG_VALUE));
    case LT_ME_MESAPI_MISC__READ_REG:
        got = lt_rgrd(lt_dvg32(a, LT_ME_RREG_REG_OFFSET));
        p = lt_dvptr(lt_dvix(0u), 0u, lt_dvg64(a, LT_ME_RREG_BUFFER_ADDR), 4u);
        if (p == NULL) return LT_WHY(LT_W_RFENCE, LT_EBAD, "read_reg", 0u, 0u, 0u);
        lt_dvp64(p, 0x00040000u, got);
        return LT_OK;
    case LT_ME_MESAPI_MISC__WAIT_REG_MEM:
        if (lt_dvg32(a, LT_ME_WRM_OP) == LT_ME_WRM_OPERATION__WR_WAIT_WR_REG) {
            rc = lt_rgwr(lt_dvg32(a, LT_ME_WRM_REG_OFFSET1), lt_dvg32(a, LT_ME_WRM_REFERENCE));
            if (rc != LT_OK) return rc;
            got = lt_rgrd(lt_dvg32(a, LT_ME_WRM_REG_OFFSET2));
        } else {
            got = lt_rgrd(lt_dvg32(a, LT_ME_WRM_REG_OFFSET1));
        }
        if ((got & lt_dvg32(a, LT_ME_WRM_MASK)) != lt_dvg32(a, LT_ME_WRM_REFERENCE))
            return LT_WHY(LT_W_RWAIT, LT_EHOLE, "wait_reg_mem", 0u, got,
                          lt_dvg32(a, LT_ME_WRM_REFERENCE));
        return LT_OK;
    case LT_ME_MESAPI_MISC__SET_SHADER_DEBUGGER:
    case LT_ME_MESAPI_MISC__CHANGE_CONFIG:
        return LT_OK;
    default:
        break;
    }
    return LT_WHY(LT_W_RMESMISC, LT_EHOLE, "misc", 0u, op, 0u);
}

/* ---- One frame of any kind ---- */

static lt_res_t one(const lt_rq_t *q, uint32_t op)
{
    assert(q != NULL);
    assert(LT_ME_Z_ADDQ == 256u);

    switch (op) {
    case LT_ME_MES_SCH_API_SET_HW_RSRC:
        LT_RG.mesrsc  = 1u;
        LT_RG.mesvmask = lt_dvg32(FRM, LT_ME_HWRSRC_VMID_MASK_GFXHUB);
        LT_RG.messch  = lt_dvg64(FRM, LT_ME_HWRSRC_G_SCH_CTX_GPU_MC_PTR);
        LT_RG.mesqf   = lt_dvg64(FRM, LT_ME_HWRSRC_QUERY_STATUS_FENCE_GPU_MC_PTR);
        return done(q, LT_ME_HWRSRC_API_STATUS);
    case LT_ME_MES_SCH_API_SET_HW_RSRC_1:
        return done(q, LT_ME_HWRSRC1_API_STATUS);
    case LT_ME_MES_SCH_API_ADD_QUEUE:
        if (addq() != LT_OK) return LT_EHOLE;
        return done(q, LT_ME_ADDQ_API_STATUS);
    case LT_ME_MES_SCH_API_REMOVE_QUEUE:
        if (lt_rgqdl(lt_dvg32(FRM, LT_ME_REMQ_DOORBELL_OFFSET)) != LT_OK) return LT_EHOLE;
        return done(q, LT_ME_REMQ_API_STATUS);
    case LT_ME_MES_SCH_API_QUERY_SCHEDULER_STATUS:
        return done(q, LT_ME_QUERY_API_STATUS);
    case LT_ME_MES_SCH_API_MISC:
        if (misc() != LT_OK) return LT_EHOLE;
        return done(q, LT_ME_MISC_API_STATUS);
    default:
        break;
    }
    return LT_WHY(LT_W_RMESOP, LT_EHOLE, opnam(op), 0u, op, 0u);
}

lt_res_t
lt_rgmes(lt_rq_t *q, uint64_t wr)
{
    uint32_t ndw = LT_ME_Z_ADDQ / 4u;

    assert(q != NULL);
    assert(q->ndw >= ndw);

    for (uint32_t spun = 0u; q->rd + ndw <= wr && spun < LT_MAX_RSPIN / ndw; spun++) {
        uint32_t h, op;
        lt_res_t rc;
        for (uint32_t i = 0u; i < ndw; i++)
            lt_dvp64(FRM, 0x00040000u + 4u * i, lt_rgqdw(q, q->rd + i));
        h  = lt_dvg32(FRM, LT_ME_HDR_U32ALL);
        op = lt_rgfld(h, LT_ME_B_HDR_OPCODE);
        memcpy(q->last, FRM, LT_MAX_RPKT);
        q->nlast = LT_MAX_RPKT;
        LT_OBS(LT_O_MES, q->dbidx, op, (uint32_t)q->rd);
        if (lt_rgfld(h, LT_ME_B_HDR_TYPE) != LT_ME_MES_API_TYPE_SCHEDULER) {
            (void)LT_WHY(LT_W_RMESOP, LT_EHOLE, "api_type", 0u, h, (uint32_t)q->rd);
            return lt_rgqkl(q, LT_W_RMESOP);
        }
        rc = one(q, op);
        if (rc != LT_OK) {
            const lt_wrec_t *w = (lt_wn() > 0u) ? lt_wat(lt_wn() - 1u) : NULL;
            return lt_rgqkl(q, (w != NULL && w->code != 0u) ? w->code : LT_W_RMESOP);
        }
        q->rd += ndw;
        if (lt_rgqmm(q, q->rptr, 8u) != NULL)
            lt_dvp64(lt_rgqmm(q, q->rptr, 8u), 0x00080000u, q->rd);
    }
    return LT_OK;
}
