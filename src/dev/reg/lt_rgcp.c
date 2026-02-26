/*
 * lt_rgcp.c — the command processor for PM4. The packets the driver
 * writes to bring the rings up and to prove they run are answered; every
 * other opcode is refused by the name nvd.h gives it.
 *
 * (c) 2026 Zane Hambly.
 */

#include "reg.h"
#include <string.h>
#include <assert.h>

/* ---- A stream of dwords, the ring or an indirect buffer ---- */

typedef struct {
    uint64_t base;
    uint64_t rd;
    uint64_t end;
    uint32_t ring;
} lt_rstm_t;

static uint32_t peek(const lt_rq_t *q, const lt_rstm_t *s, uint64_t i)
{
    const uint8_t *p;

    assert(q != NULL);
    assert(s != NULL);

    if (s->ring) return lt_rgqdw(q, i);
    p = lt_dvptr(lt_dvix(0u), q->vmid, s->base + i * 4u, 4u);
    return (p != NULL) ? lt_dvg32(p, 0x00040000u) : 0u;
}

static const char *opnam(uint32_t op)
{
    assert(lt_p4_cstn > 0u);
    assert(op < 256u);

    for (uint32_t i = 0u; i < lt_p4_cstn && i < 512u; i++)
        if (lt_p4_cst[i].val == op && strncmp(lt_p4_cst[i].name, "op_", 3u) == 0)
            return lt_p4_cst[i].name;
    return "op_unknown";
}

/* ---- Memory and registers a packet names ---- */

static uint64_t addr(const uint32_t *w, uint32_t lo, uint32_t hi)
{
    assert(w != NULL);
    assert(lo < LT_RG_NPM4 && hi < LT_RG_NPM4);
    return ((uint64_t)w[hi] << 32) | w[lo];
}

static lt_res_t wmem(const lt_rq_t *q, uint64_t va, const uint32_t *v, uint32_t n)
{
    uint8_t *p;

    assert(q != NULL);
    assert(n > 0u && n < LT_RG_NPM4);

    p = lt_rgqmm(q, va, (uint64_t)n * 4u);
    if (p == NULL) return LT_WHY(LT_W_RFENCE, LT_EBAD, "write", q->vmid,
                                 (uint32_t)(va >> 32), (uint32_t)va);
    for (uint32_t i = 0u; i < n; i++) lt_dvp64(p, 0x00040000u + 4u * i, v[i]);
    return LT_OK;
}

static int cmp(uint32_t fn, uint32_t got, uint32_t ref)
{
    assert(fn < 8u);
    assert(LT_RG.up != 0u);

    switch (fn) {
    case 0u: return 1;
    case 1u: return got < ref;
    case 2u: return got <= ref;
    case 3u: return got == ref;
    case 4u: return got != ref;
    case 5u: return got >= ref;
    case 6u: return got > ref;
    default: break;
    }
    return 0;
}

/* ---- The packets ---- */

static lt_res_t wdata(const lt_rq_t *q, const uint32_t *w, uint32_t n)
{
    uint32_t dst = lt_rgfld(w[1], LT_P4_B_WRITE_DATA__DST_SEL);
    uint32_t inc = (w[1] >> 16) & 1u;

    assert(w != NULL);
    assert(n >= 5u);

    if (dst == 0u) {
        for (uint32_t i = 0u; i + 4u < n; i++) {
            lt_res_t rc = lt_rgwr(w[2] + (inc ? 0u : i), w[4u + i]);
            if (rc != LT_OK) return rc;
        }
        return LT_OK;
    }
    if (dst == 5u || dst == 2u) return wmem(q, addr(w, 2u, 3u), w + 4u, n - 4u);
    return LT_WHY(LT_W_RPM4ARG, LT_EHOLE, "write_data", 0u, dst, w[1]);
}

static lt_res_t wait(const lt_rq_t *q, const uint32_t *w)
{
    uint32_t fn = lt_rgfld(w[1], LT_P4_B_WAIT_REG_MEM__FUNCTION);
    uint32_t mem = lt_rgfld(w[1], LT_P4_B_WAIT_REG_MEM__MEM_SPACE);
    uint32_t op = lt_rgfld(w[1], LT_P4_B_WAIT_REG_MEM__OPERATION);
    uint32_t got;
    const uint8_t *p;

    assert(w != NULL);
    assert(q != NULL);

    if (mem == 0u) {
        if (op == 1u) {
            lt_res_t rc = lt_rgwr(w[2], w[4]);
            if (rc != LT_OK) return rc;
            got = lt_rgrd(w[3]);
        } else {
            got = lt_rgrd(w[2]);
        }
    } else {
        p = lt_rgqmm(q, addr(w, 2u, 3u), 4u);
        if (p == NULL) return LT_WHY(LT_W_RFENCE, LT_EBAD, "wait", q->vmid, w[3], w[2]);
        got = lt_dvg32(p, 0x00040000u);
    }
    if (!cmp(fn, got & w[5], w[4]))
        return LT_WHY(LT_W_RWAIT, LT_EHOLE, "wait_reg_mem", mem, got, w[4]);
    return LT_OK;
}

static lt_res_t setreg(const uint32_t *w, uint32_t n, uint32_t start)
{
    assert(w != NULL);
    assert(n >= 2u);

    for (uint32_t i = 0u; i + 2u < n; i++) {
        lt_res_t rc = lt_rgset(start + (w[1] & 0xFFFFu) + i, w[2u + i]);
        if (rc != LT_OK) return rc;
    }
    return LT_OK;
}

static lt_res_t release(const lt_rq_t *q, const uint32_t *w)
{
    uint32_t dsel = lt_rgfld(w[2], LT_P4_B_RELEASE_MEM_DATA_SEL);
    uint32_t isel = lt_rgfld(w[2], LT_P4_B_RELEASE_MEM_INT_SEL);
    uint32_t d[4] = { 0u, 0u, 0u, 0u };
    lt_res_t rc = LT_OK;

    assert(w != NULL);
    assert(q != NULL);

    if (dsel == 1u) rc = wmem(q, addr(w, 3u, 4u), w + 5u, 1u);
    else if (dsel == 2u) rc = wmem(q, addr(w, 3u, 4u), w + 5u, 2u);
    if (rc != LT_OK) return rc;
    if (isel != 0u)
        return lt_rgirq(LT_DS_SOC21_IH_CLIENTID_GRBM_CP,
                        LT_DS_GFX_11_0_0__SRCID__CP_EOP_INTERRUPT,
                        (q->me << 2) | (q->pipe & 3u) | (q->queue << 4), q->vmid,
                        0u, d);
    return LT_OK;
}

static lt_res_t copy(const lt_rq_t *q, const uint32_t *w)
{
    uint32_t src = lt_rgfld(w[1], LT_P4_B_COPY_DATA__SRC_SEL);
    uint32_t dst = lt_rgfld(w[1], LT_P4_B_COPY_DATA__DST_SEL);
    uint32_t v[2] = { 0u, 0u };

    assert(w != NULL);
    assert(q != NULL);

    if (src == 0u) v[0] = lt_rgrd(w[2]);
    else if (src == 5u) v[0] = w[2];
    else return LT_WHY(LT_W_RPM4ARG, LT_EHOLE, "copy_data", 0u, src, w[1]);
    if (dst == 5u || dst == 2u)
        return wmem(q, addr(w, 4u, 5u), v,
                    lt_rgfld(w[1], LT_P4_B_COPY_DATA__COUNT_SEL) ? 2u : 1u);
    if (dst == 0u) return lt_rgwr(w[4], v[0]);
    return LT_WHY(LT_W_RPM4ARG, LT_EHOLE, "copy_data", 1u, dst, w[1]);
}

static lt_res_t mapq(const uint32_t *w)
{
    uint32_t eng = lt_rgfld(w[1], LT_P4_B_MAP_QUEUES_ENGINE_SEL);
    uint32_t kind;

    assert(w != NULL);
    assert(LT_RG.up != 0u);

    if (eng == 0u) kind = LT_RQ_COMP;
    else if (eng == 4u) kind = LT_RQ_GFX;
    else if (eng == 5u) kind = LT_RQ_MES;
    else return LT_WHY(LT_W_RPM4ARG, LT_EHOLE, "map_queues", 0u, eng, w[1]);
    return lt_rgqmq(kind, addr(w, 3u, 4u),
                     lt_rgfld(w[2], LT_P4_B_MAP_QUEUES_DOORBELL_OFFSET),
                     lt_rgfld(w[1], LT_P4_B_MAP_QUEUES_VMID) & (LT_MAX_DVM - 1u),
                     lt_rgfld(w[1], LT_P4_B_MAP_QUEUES_ME),
                     lt_rgfld(w[1], LT_P4_B_MAP_QUEUES_PIPE),
                     lt_rgfld(w[1], LT_P4_B_MAP_QUEUES_QUEUE));
}

static lt_res_t one(lt_rq_t *q, const uint32_t *w, uint32_t n, uint32_t op)
{
    assert(q != NULL);
    assert(n >= 1u);

    switch (op) {
    case LT_P4_OP_NOP:
    case LT_P4_OP_EVENT_WRITE:
    case LT_P4_OP_ACQUIRE_MEM:
    case LT_P4_OP_CONTEXT_CONTROL:
    case LT_P4_OP_PREAMBLE_CNTL:
    case LT_P4_OP_CLEAR_STATE:
    case LT_P4_OP_PFP_SYNC_ME:
    case LT_P4_OP_INVALIDATE_TLBS:
    case LT_P4_OP_SET_RESOURCES:
    case LT_P4_OP_FRAME_CONTROL:
        return LT_OK;
    case LT_P4_OP_WRITE_DATA:      return wdata(q, w, n);
    case LT_P4_OP_WAIT_REG_MEM:    return wait(q, w);
    case LT_P4_OP_RELEASE_MEM:     return release(q, w);
    case LT_P4_OP_COPY_DATA:       return copy(q, w);
    case LT_P4_OP_SET_UCONFIG_REG: return setreg(w, n, LT_P4_SET_UCONFIG_REG_START);
    case LT_P4_OP_SET_CONTEXT_REG: return setreg(w, n, LT_P4_SET_CONTEXT_REG_START);
    case LT_P4_OP_SET_SH_REG:      return setreg(w, n, LT_P4_SET_SH_REG_START);
    case LT_P4_OP_SET_CONFIG_REG:  return setreg(w, n, LT_P4_SET_CONFIG_REG_START);
    case LT_P4_OP_MAP_QUEUES:      return mapq(w);
    case LT_P4_OP_UNMAP_QUEUES:
        return lt_rgqdl(lt_rgfld(w[2], LT_P4_B_UNMAP_QUEUES_DOORBELL_OFFSET0));
    case LT_P4_OP_QUERY_STATUS:    return wmem(q, addr(w, 3u, 4u), w + 5u, 2u);
    default:
        break;
    }
    return LT_WHY(LT_W_RPM4OP, LT_EHOLE, opnam(op), 0u, op, w[0]);
}

/* ---- The stream ---- */

static lt_res_t fetch(lt_rq_t *q, lt_rstm_t *s, uint32_t *n, uint32_t *op)
{
    uint32_t h = peek(q, s, s->rd), ty = lt_rgfld(h, LT_P4_B_HDR_TYPE);

    assert(n != NULL);
    assert(op != NULL);

    if (ty == 2u) { *n = 1u; *op = LT_P4_OP_NOP; return LT_OK; }
    if (ty != 3u) return LT_WHY(LT_W_RPM4OP, LT_EHOLE, "type", ty, h, (uint32_t)s->rd);
    *n  = lt_rgfld(h, LT_P4_B_HDR_COUNT) + 2u;
    *op = lt_rgfld(h, LT_P4_B_HDR_OPCODE);
    if (*op == LT_P4_OP_NOP && *n == 0x4001u) *n = 1u;
    if (s->rd + *n > s->end)
        return LT_WHY(LT_W_RPM4LEN, LT_EBAD, opnam(*op), 0u, *n, (uint32_t)(s->end - s->rd));
    if (*n > LT_RG_NPM4 && *op != LT_P4_OP_NOP)
        return LT_WHY(LT_W_RPM4LEN, LT_EHOLE, opnam(*op), 0u, *n, LT_RG_NPM4);
    for (uint32_t i = 0u; i < *n && i < LT_RG_NPM4; i++)
        LT_RG.pm4buf[i] = peek(q, s, s->rd + i);
    return LT_OK;
}

lt_res_t
lt_rgcp(lt_rq_t *q, uint64_t wr)
{
    lt_rstm_t st[LT_RG_NIB];
    uint32_t depth = 0u, n = 0u, op = 0u;
    uint8_t *r;

    assert(q != NULL);
    assert(q->ndw > 0u);

    if (wr < q->rd) return LT_OK;
    st[0].base = q->ring; st[0].rd = q->rd; st[0].end = wr; st[0].ring = 1u;
    for (uint32_t spun = 0u; spun < LT_MAX_RSPIN; spun++) {
        lt_rstm_t *s = &st[depth];
        lt_res_t rc;
        if (s->rd >= s->end) {
            if (depth == 0u) break;
            depth--;
            continue;
        }
        rc = fetch(q, s, &n, &op);
        if (rc != LT_OK) return lt_rgqkl(q, LT_W_RPM4OP);
        q->nlast = (n * 4u < LT_MAX_RPKT) ? n * 4u : LT_MAX_RPKT;
        memcpy(q->last, LT_RG.pm4buf, q->nlast);
        LT_OBS(LT_O_PM4, q->dbidx, op, n);
        if (op == LT_P4_OP_INDIRECT_BUFFER && depth + 1u < LT_RG_NIB) {
            s->rd += n;
            depth++;
            st[depth].base = addr(LT_RG.pm4buf, 1u, 2u);
            st[depth].rd   = 0u;
            st[depth].end  = lt_rgfld(LT_RG.pm4buf[3], LT_P4_B_INDIRECT_BUFFER__IB_SIZE);
            st[depth].ring = 0u;
            continue;
        }
        if (op == LT_P4_OP_INDIRECT_BUFFER) {
            (void)LT_WHY(LT_W_RIB, LT_EHOLE, "indirect_buffer", depth, n, 0u);
            return lt_rgqkl(q, LT_W_RIB);
        }
        rc = one(q, LT_RG.pm4buf, n, op);
        if (rc != LT_OK) {
            const lt_wrec_t *w = (lt_wn() > 0u) ? lt_wat(lt_wn() - 1u) : NULL;
            return lt_rgqkl(q, (w != NULL && w->code != 0u) ? w->code : LT_W_RPM4OP);
        }
        s->rd += n;
        if (depth == 0u) q->rd = s->rd;
    }
    r = lt_rgqmm(q, q->rptr, 4u);
    if (r != NULL) lt_dvp64(r, 0x00040000u, (uint32_t)(q->rd & (q->ndw - 1u)));
    return LT_OK;
}
