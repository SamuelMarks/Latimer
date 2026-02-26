/*
 * lt_rgmm.c — the way in. A dword offset in the register BAR finds its
 * block by the bases the ASIC published, then its register by the table
 * the kernel's header gave that block, and only then does anything happen.
 *
 * (c) 2026 Zane Hambly.
 */

#include "reg.h"
#include <string.h>
#include <assert.h>

/* ---- State ---- */

lt_rgst_t LT_RG;

/* ---- Fields ---- */

uint32_t
lt_rgfld(uint32_t w, uint32_t b)
{
    uint32_t lo = b & 0xFFFFu, n = b >> 16;

    assert(n >= 1u && n <= 32u);
    assert(lo < 32u);

    if (n >= 32u) return w >> lo;
    return (w >> lo) & ((1u << n) - 1u);
}

uint32_t
lt_rgput(uint32_t w, uint32_t b, uint32_t v)
{
    uint32_t lo = b & 0xFFFFu, n = b >> 16;
    uint32_t m = (n >= 32u) ? 0xFFFFFFFFu : ((1u << n) - 1u) << lo;

    assert(n >= 1u && n <= 32u);
    assert(lo < 32u);

    return (w & ~m) | ((v << lo) & m);
}

/* ---- The blocks of the ASIC that is up ---- */

const lt_rgblk_t *
lt_rgblk(lt_rblk_t b)
{
    assert(LT_RG.asic != NULL);
    assert(LT_RG.asic->nblk <= LT_RB_COUNT);

    for (uint32_t i = 0u; i < LT_RG.asic->nblk && i < LT_RB_COUNT; i++)
        if (LT_RG.asic->blk[i].blk == b) return &LT_RG.asic->blk[i];
    return NULL;
}

static const lt_rgent_t *table(const lt_rgblk_t *b, uint32_t *n)
{
    assert(b != NULL);
    assert(n != NULL);

    *n = 0u;
    switch (b->blk) {
    case LT_RB_GC:
        if (b->maj == LT_RG_GC_MAJ && b->min == LT_RG_GC_MIN) {
            *n = lt_rg_gcn; return lt_rg_gc;
        }
        break;
    case LT_RB_IH:
        if (b->maj == LT_RG_IH_MAJ) { *n = lt_rg_ihn; return lt_rg_ih; }
        break;
    case LT_RB_NBIO:
        if (b->maj == LT_RG_NBIO_MAJ && b->min == LT_RG_NBIO_MIN) {
            *n = lt_rg_nbion; return lt_rg_nbio;
        }
        break;
    case LT_RB_MP0:
        if (b->maj == LT_RG_MP0_MAJ && b->min == LT_RG_MP0_MIN) {
            *n = lt_rg_mp0n; return lt_rg_mp0;
        }
        break;
    case LT_RB_SMUIO:
        if (b->maj == LT_RG_SMUIO_MAJ) { *n = lt_rg_smuion; return lt_rg_smuio; }
        break;
    case LT_RB_HDP:
        if (b->maj == LT_RG_HDP_MAJ) { *n = lt_rg_hdpn; return lt_rg_hdp; }
        break;
    case LT_RB_GMC:
    case LT_RB_MP1:
    case LT_RB_ATHUB:
    case LT_RB_SDMA0:
    case LT_RB_COUNT:
    default:
        break;
    }
    return NULL;
}

static const lt_rgent_t *lookup(const lt_rgent_t *t, uint32_t n, uint32_t code)
{
    uint32_t lo = 0u, hi = n;

    assert(t != NULL);
    assert(n <= 4096u);

    while (lo < hi) {
        uint32_t mid = lo + (hi - lo) / 2u;
        if (t[mid].code == code) return &t[mid];
        if (t[mid].code < code) lo = mid + 1u; else hi = mid;
    }
    return NULL;
}

static const lt_rgent_t *find(uint32_t abs, const lt_rgblk_t **bout,
                              uint32_t *code)
{
    assert(bout != NULL);
    assert(code != NULL);

    *bout = NULL;
    for (uint32_t i = 0u; i < LT_RG.asic->nblk && i < LT_RB_COUNT; i++) {
        const lt_rgblk_t *b = &LT_RG.asic->blk[i];
        uint32_t n = 0u;
        const lt_rgent_t *t = table(b, &n);
        for (uint32_t s = 0u; s < LT_RG_NSEG; s++) {
            const lt_rgent_t *e;
            if (abs < b->base[s]) continue;
            if (s > 0u && b->base[s] == 0u) continue;
            *code = (s << 28) | (abs - b->base[s]);
            if (t == NULL) continue;
            e = lookup(t, n, *code);
            if (e != NULL) { *bout = b; return e; }
        }
    }
    return NULL;
}

/* ---- Plain storage ---- */

lt_res_t
lt_rgget(uint32_t abs, uint32_t *v)
{
    assert(v != NULL);
    assert(LT_RG.nval <= LT_MAX_RVAL);

    for (uint32_t i = 0u; i < LT_RG.nval && i < LT_MAX_RVAL; i++)
        if (LT_RG.val[i].abs == abs) { *v = LT_RG.val[i].val; return LT_OK; }
    return LT_EBAD;
}

lt_res_t
lt_rgset(uint32_t abs, uint32_t v)
{
    assert(LT_RG.nval <= LT_MAX_RVAL);
    assert(LT_MAX_RVAL > 0u);

    for (uint32_t i = 0u; i < LT_RG.nval && i < LT_MAX_RVAL; i++)
        if (LT_RG.val[i].abs == abs) { LT_RG.val[i].val = v; return LT_OK; }
    if (LT_RG.nval >= LT_MAX_RVAL)
        return LT_WHY(LT_W_RNOREG, LT_EFULL, "store", 0u, abs, LT_MAX_RVAL);
    LT_RG.val[LT_RG.nval].abs = abs;
    LT_RG.val[LT_RG.nval].val = v;
    LT_RG.nval++;
    return LT_OK;
}

/* ---- Naming ---- */

const char *
lt_rgnam(uint32_t off, lt_rblk_t *blk)
{
    const lt_rgblk_t *b = NULL;
    const lt_rgent_t *e;
    uint32_t code = 0u;

    assert(LT_RG.asic != NULL);
    assert(blk != NULL);

    e = find(off, &b, &code);
    *blk = (b != NULL) ? b->blk : LT_RB_COUNT;
    return (e != NULL) ? e->name : NULL;
}

uint32_t
lt_rgabs(lt_rblk_t blk, uint32_t code)
{
    const lt_rgblk_t *b = lt_rgblk(blk);
    uint32_t seg = code >> 28;

    assert(LT_RG.asic != NULL);
    assert(seg < LT_RG_NSEG);

    if (b == NULL || seg >= LT_RG_NSEG) return 0xFFFFFFFFu;
    return b->base[seg] + (code & 0x0FFFFFFFu);
}

/* ---- Coming up ---- */

lt_res_t
lt_rgini(const char *asic)
{
    const lt_rgasic_t *a = NULL;

    assert(asic != NULL);
    assert(lt_rg_asicn > 0u);

    for (uint32_t i = 0u; i < lt_rg_asicn && i < 8u; i++)
        if (strcmp(lt_rg_asic[i].name, asic) == 0) a = &lt_rg_asic[i];
    if (a == NULL) return LT_WHY(LT_W_RNOASIC, LT_EBAD, asic, 0u, 0u, lt_rg_asicn);

    memset(&LT_RG, 0, sizeof LT_RG);
    LT_RG.asic = a;
    if (!lt_dvon(lt_dvix(0u)) && lt_dvup(asic) != LT_OK) return LT_EBAD;
    LT_RG.up = 1u;
    if (lt_rgpst() != LT_OK) return LT_EBAD;
    return lt_rgbld();
}

void
lt_rgrst(void)
{
    assert(LT_MAX_RQ > 0u);
    assert(LT_MAX_RVAL > 0u);

    memset(&LT_RG, 0, sizeof LT_RG);
}

const lt_rgasic_t *
lt_rgpck(void)
{
    assert(lt_rg_asicn > 0u);
    assert(LT_RB_COUNT > 0);
    return LT_RG.asic;
}

/* ---- One access, either way ---- */

static lt_res_t semr(const lt_rgblk_t *b, uint32_t code, uint32_t *v)
{
    assert(b != NULL);
    assert(v != NULL);

    switch (b->blk) {
    case LT_RB_GC:    return lt_rggcr(code, v);
    case LT_RB_IH:    return lt_rgihr(code, v);
    case LT_RB_NBIO:  return lt_rgnbr(code, v);
    case LT_RB_SMUIO: return lt_rgsmr(code, v);
    case LT_RB_GMC:
    case LT_RB_MP0:
    case LT_RB_MP1:
    case LT_RB_HDP:
    case LT_RB_ATHUB:
    case LT_RB_SDMA0:
    case LT_RB_COUNT:
    default:
        break;
    }
    return LT_WHY(LT_W_RBLKVER, LT_EHOLE, b->file, b->blk, code, 0u);
}

static lt_res_t semw(const lt_rgblk_t *b, uint32_t code, uint32_t v)
{
    assert(b != NULL);
    assert(LT_RG.up != 0u);

    switch (b->blk) {
    case LT_RB_GC:    return lt_rggcw(code, v);
    case LT_RB_IH:    return lt_rgihw(code, v);
    case LT_RB_NBIO:  return lt_rgnbw(code, v);
    case LT_RB_SMUIO:
    case LT_RB_GMC:
    case LT_RB_MP0:
    case LT_RB_MP1:
    case LT_RB_HDP:
    case LT_RB_ATHUB:
    case LT_RB_SDMA0:
    case LT_RB_COUNT:
    default:
        break;
    }
    return LT_WHY(LT_W_RBLKVER, LT_EHOLE, b->file, b->blk, code, v);
}

static uint32_t mmrd(uint32_t abs)
{
    const lt_rgblk_t *b = NULL;
    const lt_rgent_t *e;
    uint32_t code = 0u, v = 0u;

    assert(LT_RG.asic != NULL);
    assert(LT_RG.up != 0u);

    e = find(abs, &b, &code);
    if (e == NULL) {
        (void)LT_WHY((b != NULL || code != 0u) ? LT_W_RNOREG : LT_W_RNOBLK,
                     LT_EHOLE, "read", 0u, abs, code);
        return 0u;
    }
    if (e->kind == LT_RK_WALL) {
        (void)LT_WHY(LT_W_RWALL, LT_EHOLE, e->name, b->blk, abs, 0u);
        return 0u;
    }
    if (e->kind == LT_RK_SEM) {
        if (semr(b, code, &v) != LT_OK) return 0u;
        return v;
    }
    if (lt_rgget(abs, &v) != LT_OK) v = e->reset;
    return v;
}

uint32_t
lt_rgrd(uint32_t off)
{
    uint32_t data;

    assert(LT_MD_BAR_BYTES % 4096u == 0u);
    assert(LT_RG_NSEG == 6u);

    if (LT_RG.up == 0u) {
        (void)LT_WHY(LT_W_RNOASIC, LT_EBAD, "read", 0u, off, 0u);
        return 0u;
    }
    data = lt_rgabs(LT_RB_NBIO, LT_R_NBIO_BIF_BX_PF0_RSMU_DATA);
    if (off == data) off = LT_RG.rsmu >> 2;
    else if ((uint64_t)off * 4u >= LT_MD_BAR_BYTES) {
        (void)LT_WHY(LT_W_RNOBLK, LT_EBAD, "bar", 0u, off, LT_MD_BAR_BYTES / 4u);
        return 0u;
    }
    if (off == data)
        return (uint32_t)LT_WHY(LT_W_RNOREG, LT_EBAD, "rsmu", 0u, off, 0u) & 0u;
    return mmrd(off);
}

static lt_res_t mmwr(uint32_t abs, uint32_t v)
{
    const lt_rgblk_t *b = NULL;
    const lt_rgent_t *e;
    uint32_t code = 0u;

    assert(LT_RG.asic != NULL);
    assert(LT_RG.up != 0u);

    LT_OBS(LT_O_MMIO, abs, v, 0u);
    e = find(abs, &b, &code);
    if (e == NULL)
        return LT_WHY((b != NULL || code != 0u) ? LT_W_RNOREG : LT_W_RNOBLK,
                      LT_EHOLE, "write", 0u, abs, v);
    if (e->kind == LT_RK_WALL)
        return LT_WHY(LT_W_RWALL, LT_EHOLE, e->name, b->blk, abs, v);
    if (e->kind == LT_RK_SEM) return semw(b, code, v);
    return lt_rgset(abs, v);
}

lt_res_t
lt_rgwr(uint32_t off, uint32_t v)
{
    uint32_t data;

    assert(LT_MD_BAR_BYTES % 4096u == 0u);
    assert(LT_RG_NSEG == 6u);

    if (LT_RG.up == 0u) return LT_WHY(LT_W_RNOASIC, LT_EBAD, "write", 0u, off, v);
    data = lt_rgabs(LT_RB_NBIO, LT_R_NBIO_BIF_BX_PF0_RSMU_DATA);
    if (off == data) off = LT_RG.rsmu >> 2;
    else if ((uint64_t)off * 4u >= LT_MD_BAR_BYTES)
        return LT_WHY(LT_W_RNOBLK, LT_EBAD, "bar", 0u, off, LT_MD_BAR_BYTES / 4u);
    if (off == data) return LT_WHY(LT_W_RNOREG, LT_EBAD, "rsmu", 0u, off, v);
    return mmwr(off, v);
}

/* ---- The doorbell BAR ---- */

lt_res_t
lt_rgdb(uint32_t idx, uint64_t v)
{
    lt_rq_t *q;

    assert(LT_MAX_RQ > 0u);
    assert(LT_MAX_RSPIN > 0u);

    if (LT_RG.up == 0u) return LT_WHY(LT_W_RNOASIC, LT_EBAD, "doorbell", 0u, idx, 0u);
    LT_OBS(LT_O_DBELL, idx, v, 0u);
    if (lt_rgish(idx)) return lt_rgidb(idx, (uint32_t)v);
    q = lt_rgqat(idx);
    if (q == NULL) return LT_WHY(LT_W_RDBELL, LT_EBAD, "doorbell", 0u, idx, LT_RG.nq);
    if (q->dead) return LT_WHY(LT_W_RQDEAD, LT_EHOLE, "doorbell", 0u, idx, q->why);
    q->wr = v;
    switch (q->kind) {
    case LT_RQ_AQL:  return lt_dvqdb(lt_dvix(0u),
                                     lt_dvq(lt_dvix(0u), q->coreq)->dbell, v);
    case LT_RQ_MES:  return lt_rgmes(q, v);
    case LT_RQ_KIQ:
    case LT_RQ_GFX:
    case LT_RQ_COMP: return lt_rgcp(q, v);
    case LT_RQ_NONE:
    default: break;
    }
    return LT_WHY(LT_W_RDBELL, LT_EBAD, "doorbell", 0u, idx, q->kind);
}

uint32_t
lt_rgint(void)
{
    uint32_t n = LT_RG.irq;

    assert(LT_MAX_RQ > 0u);
    assert(LT_RG_NIV == 8u);

    LT_RG.irq = 0u;
    return n;
}
