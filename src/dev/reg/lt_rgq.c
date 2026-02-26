/*
 * lt_rgq.c — the hardware queues: brought up from a memory queue
 * descriptor, from the HQD window, or from the gfx ring registers, keyed
 * by the doorbell they answer to. An AQL queue is handed to dev/core the
 * moment it exists, which is where level 2 hands its own.
 *
 * (c) 2026 Zane Hambly.
 */

#include "reg.h"
#include <string.h>
#include <assert.h>

/* ---- Finding one ---- */

lt_rq_t *
lt_rgqat(uint32_t dbidx)
{
    assert(LT_MAX_RQ > 0u);
    assert(LT_RG.nq <= LT_MAX_RQ);

    for (uint32_t i = 0u; i < LT_MAX_RQ; i++)
        if (LT_RG.q[i].live != 0u && LT_RG.q[i].dbidx == dbidx) return &LT_RG.q[i];
    return NULL;
}

const lt_rq_t *
lt_rgq(uint32_t dbidx)
{
    assert(LT_MAX_RQ > 0u);
    assert(LT_RG.nq <= LT_MAX_RQ);
    return lt_rgqat(dbidx);
}

uint32_t
lt_rgnq(void)
{
    assert(LT_MAX_RQ > 0u);
    assert(LT_RG.nq <= LT_MAX_RQ);
    return LT_RG.nq;
}

/* ---- Memory a queue can reach ---- */

uint8_t *
lt_rgqmm(const lt_rq_t *q, uint64_t va, uint64_t len)
{
    assert(q != NULL);
    assert(len > 0u);
    return lt_dvptr(lt_dvix(0u), q->vmid, va, len);
}

uint32_t
lt_rgqdw(const lt_rq_t *q, uint64_t i)
{
    const uint8_t *p;

    assert(q != NULL);
    assert(q->ndw > 0u);

    p = lt_dvptr(lt_dvix(0u), q->vmid, q->ring + (i & (q->ndw - 1u)) * 4u, 4u);
    return (p != NULL) ? lt_dvg32(p, 0x00040000u) : 0u;
}

/* ---- Taking one down ---- */

lt_res_t
lt_rgqkl(lt_rq_t *q, uint16_t why)
{
    assert(q != NULL);
    assert(why != 0u);

    q->dead = 1u;
    q->why  = why;
    return LT_EHOLE;
}

lt_res_t
lt_rgqdl(uint32_t dbidx)
{
    lt_rq_t *q = lt_rgqat(dbidx);

    assert(LT_MAX_RQ > 0u);
    assert(LT_RG.nq <= LT_MAX_RQ);

    if (q == NULL) return LT_WHY(LT_W_RDBELL, LT_EBAD, "remove", 0u, dbidx, LT_RG.nq);
    if (q->kind == LT_RQ_AQL) (void)lt_dvqd(lt_dvix(0u), q->coreq);
    memset(q, 0, sizeof *q);
    LT_RG.nq--;
    return LT_OK;
}

/* ---- Bringing one up ---- */

static int inrange(uint32_t kind, uint32_t dbidx)
{
    const uint32_t *r;

    assert(kind != LT_RQ_NONE);
    assert(dbidx < 0x10000u);

    if (kind == LT_RQ_GFX) r = LT_RG.rbrng;
    else if (kind == LT_RQ_COMP || kind == LT_RQ_KIQ) r = LT_RG.mecrng;
    else return 1;
    if (r[0] == 0u && r[1] == 0u) return 1;
    return dbidx * 4u >= r[0] && dbidx * 4u <= r[1];
}

static lt_res_t newq(uint32_t kind, uint32_t dbidx, uint32_t vmid, lt_rq_t **out)
{
    lt_rq_t *q = NULL;

    assert(out != NULL);
    assert(kind != LT_RQ_NONE);

    if (lt_rgqat(dbidx) != NULL) (void)lt_rgqdl(dbidx);
    if (!inrange(kind, dbidx))
        return LT_WHY(LT_W_RDBRNG, LT_EBAD, "queue", kind, dbidx, LT_RG.mecrng[1]);
    for (uint32_t i = 0u; i < LT_MAX_RQ; i++)
        if (LT_RG.q[i].live == 0u) { q = &LT_RG.q[i]; break; }
    if (q == NULL) return LT_WHY(LT_W_RQFULL, LT_EFULL, "queue", 0u, LT_RG.nq, LT_MAX_RQ);
    memset(q, 0, sizeof *q);
    q->kind  = kind;
    q->dbidx = dbidx;
    q->vmid  = vmid;
    q->live  = 1u;
    LT_RG.nq++;
    *out = q;
    return LT_OK;
}

static lt_res_t finish(lt_rq_t *q, uint64_t base, uint32_t bufsz,
                       uint64_t rptr, uint64_t wptr)
{
    lt_res_t rc;

    assert(q != NULL);
    assert(bufsz < 32u);

    q->ring = base;
    q->ndw  = 1u << (bufsz + 1u);
    q->rptr = rptr;
    q->wptr = wptr;
    if (q->kind == LT_RQ_AQL) {
        rc = lt_dvqad(lt_dvix(0u), q->vmid, base, q->ndw * 4u, rptr, wptr,
                      &q->coreq);
        if (rc != LT_OK) { (void)lt_rgqdl(q->dbidx); return rc; }
        return LT_OK;
    }
    if (lt_dvptr(lt_dvix(0u), q->vmid, base, 4u) == NULL) {
        (void)lt_rgqdl(q->dbidx);
        return LT_WHY(LT_W_RRING, LT_EBAD, "queue", q->vmid, (uint32_t)(base >> 32),
                      (uint32_t)base);
    }
    return LT_OK;
}

static lt_res_t fromc(lt_rq_t *q, const uint8_t *m)
{
    uint64_t base = ((uint64_t)lt_dvg32(m, LT_MQ_CMQD_CP_HQD_PQ_BASE_HI) << 32)
                    | lt_dvg32(m, LT_MQ_CMQD_CP_HQD_PQ_BASE_LO);
    uint64_t rptr = ((uint64_t)lt_dvg32(m, LT_MQ_CMQD_CP_HQD_PQ_RPTR_REPORT_ADDR_HI) << 32)
                    | lt_dvg32(m, LT_MQ_CMQD_CP_HQD_PQ_RPTR_REPORT_ADDR_LO);
    uint64_t wptr = ((uint64_t)lt_dvg32(m, LT_MQ_CMQD_CP_HQD_PQ_WPTR_POLL_ADDR_HI) << 32)
                    | lt_dvg32(m, LT_MQ_CMQD_CP_HQD_PQ_WPTR_POLL_ADDR_LO);
    uint32_t ctl = lt_dvg32(m, LT_MQ_CMQD_CP_HQD_PQ_CONTROL);

    assert(q != NULL);
    assert(m != NULL);

    if (q->vmid == 0u)
        q->vmid = lt_dvg32(m, LT_MQ_CMQD_CP_HQD_VMID) & (LT_MAX_DVM - 1u);
    return finish(q, base << 8, lt_rgfld(ctl, LT_RB_GC_CP_HQD_PQ_CONTROL_QUEUE_SIZE),
                  rptr, wptr);
}

static lt_res_t fromg(lt_rq_t *q, const uint8_t *m)
{
    uint64_t base = ((uint64_t)lt_dvg32(m, LT_MQ_GMQD_CP_GFX_HQD_BASE_HI) << 32)
                    | lt_dvg32(m, LT_MQ_GMQD_CP_GFX_HQD_BASE);
    uint64_t rptr = ((uint64_t)lt_dvg32(m, LT_MQ_GMQD_CP_GFX_HQD_RPTR_ADDR_HI) << 32)
                    | lt_dvg32(m, LT_MQ_GMQD_CP_GFX_HQD_RPTR_ADDR);
    uint64_t wptr = ((uint64_t)lt_dvg32(m, LT_MQ_GMQD_CP_RB_WPTR_POLL_ADDR_HI) << 32)
                    | lt_dvg32(m, LT_MQ_GMQD_CP_RB_WPTR_POLL_ADDR_LO);
    uint32_t ctl = lt_dvg32(m, LT_MQ_GMQD_CP_GFX_HQD_CNTL);

    assert(q != NULL);
    assert(m != NULL);

    return finish(q, base << 8, lt_rgfld(ctl, LT_RB_GC_CP_GFX_HQD_CNTL_RB_BUFSZ),
                  rptr, wptr);
}

lt_res_t
lt_rgqmq(uint32_t kind, uint64_t mqd, uint32_t dbidx, uint32_t vmid,
          uint32_t me, uint32_t pipe, uint32_t queue)
{
    const uint8_t *m = lt_dvptr(lt_dvix(0u), 0u, mqd, LT_MQ_Z_CMQD);
    lt_rq_t *q = NULL;
    lt_res_t rc;

    assert(LT_MQ_Z_CMQD == LT_MQ_Z_GMQD);
    assert(kind != LT_RQ_NONE);

    if (m == NULL) return LT_WHY(LT_W_RMQD, LT_EBAD, "mqd", kind, (uint32_t)(mqd >> 32),
                                 (uint32_t)mqd);
    rc = newq(kind, dbidx, vmid, &q);
    if (rc != LT_OK) return rc;
    q->mqd = mqd; q->me = me; q->pipe = pipe; q->queue = queue;
    return (kind == LT_RQ_GFX) ? fromg(q, m) : fromc(q, m);
}

lt_res_t
lt_rgqhq(const lt_rhqd_t *h)
{
    const uint32_t *v = h->v;
    uint32_t dbc = v[LT_R_GC_CP_HQD_PQ_DOORBELL_CONTROL - LT_R_GC_CP_MQD_BASE_ADDR];
    uint64_t base = ((uint64_t)v[LT_R_GC_CP_HQD_PQ_BASE_HI - LT_R_GC_CP_MQD_BASE_ADDR] << 32)
                    | v[LT_R_GC_CP_HQD_PQ_BASE - LT_R_GC_CP_MQD_BASE_ADDR];
    uint64_t rptr = ((uint64_t)v[LT_R_GC_CP_HQD_PQ_RPTR_REPORT_ADDR_HI - LT_R_GC_CP_MQD_BASE_ADDR] << 32)
                    | v[LT_R_GC_CP_HQD_PQ_RPTR_REPORT_ADDR - LT_R_GC_CP_MQD_BASE_ADDR];
    uint64_t wptr = ((uint64_t)v[LT_R_GC_CP_HQD_PQ_WPTR_POLL_ADDR_HI - LT_R_GC_CP_MQD_BASE_ADDR] << 32)
                    | v[LT_R_GC_CP_HQD_PQ_WPTR_POLL_ADDR - LT_R_GC_CP_MQD_BASE_ADDR];
    uint32_t ctl = v[LT_R_GC_CP_HQD_PQ_CONTROL - LT_R_GC_CP_MQD_BASE_ADDR];
    lt_rq_t *q = NULL;
    lt_res_t rc;

    assert(h != NULL);
    assert(h->live != 0u);

    if (!lt_rgfld(dbc, LT_RB_GC_CP_HQD_PQ_DOORBELL_CONTROL_DOORBELL_EN))
        return LT_WHY(LT_W_RDBELL, LT_EHOLE, "hqd", h->me, h->pipe, dbc);
    rc = newq((h->me == 3u) ? LT_RQ_KIQ : LT_RQ_COMP,
              lt_rgfld(dbc, LT_RB_GC_CP_HQD_PQ_DOORBELL_CONTROL_DOORBELL_OFFSET),
              v[LT_R_GC_CP_HQD_VMID - LT_R_GC_CP_MQD_BASE_ADDR] & (LT_MAX_DVM - 1u), &q);
    if (rc != LT_OK) return rc;
    q->me = h->me; q->pipe = h->pipe; q->queue = h->queue;
    q->mqd = ((uint64_t)v[LT_R_GC_CP_MQD_BASE_ADDR_HI - LT_R_GC_CP_MQD_BASE_ADDR] << 32)
             | v[0];
    return finish(q, base << 8, lt_rgfld(ctl, LT_RB_GC_CP_HQD_PQ_CONTROL_QUEUE_SIZE),
                  rptr, wptr);
}

lt_res_t
lt_rgqrb(void)
{
    uint64_t base = ((uint64_t)LT_RG.rb0hi << 32) | LT_RG.rb0base;
    uint64_t rptr = ((uint64_t)LT_RG.rb0rhi << 32) | LT_RG.rb0rlo;
    uint64_t wptr = ((uint64_t)LT_RG.pollhi << 32) | LT_RG.pollo;
    lt_rq_t *q = NULL;
    lt_res_t rc;

    assert(LT_RG.up != 0u);
    assert(LT_MAX_RQ > 0u);

    if (!lt_rgfld(LT_RG.rbdb, LT_RB_GC_CP_RB_DOORBELL_CONTROL_DOORBELL_EN))
        return LT_WHY(LT_W_RDBELL, LT_EHOLE, "rb0", 0u, LT_RG.rbdb, 0u);
    rc = newq(LT_RQ_GFX, lt_rgfld(LT_RG.rbdb, LT_RB_GC_CP_RB_DOORBELL_CONTROL_DOORBELL_OFFSET),
              0u, &q);
    if (rc != LT_OK) return rc;
    return finish(q, base << 8, lt_rgfld(LT_RG.rb0cntl, LT_RB_GC_CP_RB0_CNTL_RB_BUFSZ),
                  rptr, wptr);
}

/* ---- What a refused packet leaves behind ---- */

int
lt_rgabd(uint32_t dbidx, lt_abd_t *A)
{
    const lt_rq_t *q = lt_rgqat(dbidx);
    uint32_t z[3] = { 0u, 0u, 0u };

    assert(A != NULL);
    assert(LT_MAX_RPKT > 0u);

    if (q == NULL || q->dead == 0u) return 0;
    lt_abini(A);
    lt_abgst(A, (q->kind == LT_RQ_MES) ? "mes" : "pm4", LT_RG.asic->name,
             lt_rg_bname[LT_RB_GC], LT_RG.asic->name);
    lt_abhst(A, lt_dvhnm());
    lt_absnp(A);
    A->code   = lt_abcod(q->why);
    A->reason = q->why;
    lt_abtrk(A, 0u, lt_dvvsz(), LT_ABF_RW, "vram");
    lt_abtrk(A, q->ring, (uint64_t)q->ndw * 4u, LT_ABF_RW, "ring");
    lt_abdsp(A, z, z, q->last, q->nlast);
    lt_abtea(A, q->ring + (q->rd & (q->ndw - 1u)) * 4u);
    return 1;
}
