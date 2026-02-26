/*
 * tfz.c — the fuzzer, run short enough to sit inside make test.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "ltfz.h"
#include "lt_ir.h"

static lt_blk_t  FB;
static fz_gen_t  FG;
static fz_cov_t  FC;
static uint8_t   SEEN[LT_MAX_BVAL];

/* ---- Well formed ---- */

static int wellf(const lt_blk_t *b)
{
    memset(SEEN, 0, sizeof SEEN);

    if (b->nval > LT_MAX_BVAL || fz_nbar(b) > 30u) return 0;

    for (uint32_t i = 0; i < b->nins; i++) {
        const lt_bin_t *n  = &b->ins[i];
        uint32_t        fl = lt_ir_ops[n->op].flags;
        uint32_t        lb = ((fl & LT_IF_LABEL) != 0u) ? 1u : 0u;
        uint32_t        sk = ((fl & LT_IF_SINK) != 0u) ? 1u : 0u;

        if (n->na != lt_ir_ops[n->op].arity) return 0;
        for (uint32_t k = (sk ? 0u : 1u); k + lb < n->na; k++)
            if (n->a[k] < 0 || (uint32_t)n->a[k] >= b->nval
                || SEEN[n->a[k]] == 0u) return 0;
        if (lb != 0u) {
            int32_t l = n->a[n->na - 1u];

            if (l < 0 || (uint32_t)l >= b->nlbl) return 0;
            if (b->lbl[l].at < 0 || (uint32_t)b->lbl[l].at > b->nins)
                return 0;
        }
        if (sk == 0u && n->na > 0u) {
            if (n->a[0] < 0 || (uint32_t)n->a[0] >= b->nval) return 0;
            SEEN[n->a[0]] = 1u;
        }
    }
    return 1;
}

static void fz01(void)
{
    memset(&FC, 0, sizeof FC);

    for (uint64_t i = 0; i < 400u; i++) {
        CHECK(fz_gen(&FG, &FB, &FC, 0x5EEDu + i, 0u));
        CHEQI(lt_bfix(&FB), LT_OK);
        if (!wellf(&FB)) {
            printf("  seed 0x%llX is not well formed\n",
                   (unsigned long long)(0x5EEDu + i));
            nfail++;
            return;
        }
    }
    PASS();
}
TH_REG("fz", 1, "every generated block is well formed", fz01)

static void fz02(void)
{
    lt_blk_t *a = &FB;
    static lt_bin_t one[64];
    uint32_t  n;

    memset(&FC, 0, sizeof FC);
    CHECK(fz_gen(&FG, a, &FC, 0xABCDEF01u, 0u));
    n = (a->nins < 64u) ? a->nins : 64u;
    memcpy(one, a->ins, n * sizeof one[0]);

    CHECK(fz_gen(&FG, a, &FC, 0xABCDEF01u, 0u));
    CHECK(a->nins >= n);
    CHEQI(memcmp(one, a->ins, n * sizeof one[0]), 0);
    PASS();
}
TH_REG("fz", 2, "one seed builds one block, every time", fz02)

static void fz03(void)
{
    int bad;

    TH_NEEDHOST();
    memset(&FC, 0, sizeof FC);
    bad = fz_soak(0x1111u, 6000u, FZ_P_DIV, &FC, 0);
    if (bad != 0) {
        printf("  %d disagreement(s), replay with ltfuzz --seed\n", bad);
        nfail++;
        return;
    }
    printf("  %llu blocks, %llu ran, %llu operations\n",
           (unsigned long long)FC.blk, (unsigned long long)FC.ran,
           (unsigned long long)FC.ins);
    PASS();
}
TH_REG("fz", 3, "the native host and the interpreter agree over 6000 blocks", fz03)

static void fz04(void)
{
    uint32_t no = 0u, nt = 0u, nm = 0u, nr = 0u, ns = 0u;

    memset(&FC, 0, sizeof FC);
    for (uint64_t i = 0; i < 600u; i++)
        CHECK(fz_gen(&FG, &FB, &FC, 0x7000u + i, 0u));

    for (uint32_t i = 0; i < (uint32_t)LT_IR_COUNT; i++) if (FC.op[i]) no++;
    for (uint32_t i = 0; i < (uint32_t)LT_IT_COUNT; i++) if (FC.ty[i]) nt++;
    for (uint32_t i = 0; i < (uint32_t)LT_CM_COUNT; i++) if (FC.md[i]) nm++;
    for (uint32_t i = 0; i < (uint32_t)LT_RM_COUNT; i++) if (FC.rm[i]) nr++;
    for (uint32_t i = 0; i < (uint32_t)LT_SR_COUNT; i++) if (FC.sr[i]) ns++;

    printf("  %u/%u operations, %u/%u types, %u/%u modes, %u/%u roundings,"
           " %u/%u sregs\n", no, (uint32_t)LT_IR_COUNT, nt,
           (uint32_t)LT_IT_COUNT, nm, (uint32_t)LT_CM_COUNT, nr,
           (uint32_t)LT_RM_COUNT, ns, (uint32_t)LT_SR_COUNT);
    CHECK(no >= 89u);
    CHECK(FC.op[LT_IR_ELSEEXEC] != 0u);
    CHECK(FC.op[LT_IR_READEXEC] != 0u);
    CHECK(FC.op[LT_IR_READFRST] != 0u);
    CHECK(FC.op[LT_IR_TRAP] != 0u);
    CHECK(nt >= 18u);
    CHECK(nm >= 14u);
    CHECK(nr == (uint32_t)LT_RM_COUNT);
    CHECK(ns >= 13u);
    PASS();
}
TH_REG("fz", 4, "the generator reaches the whole vocabulary", fz04)
