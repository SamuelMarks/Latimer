/*
 * tfef.c — the front end fuzzer, one sweep short enough to sit inside
 * make test.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "ltfz.h"
#include "lt_gcn.h"

static fg_cov_t FA;
static fg_cov_t FB;

static uint32_t seen(const uint8_t *v, uint32_t n)
{
    uint32_t k = 0u;

    for (uint32_t i = 0; i < n; i++) if (v[i] != 0u) k++;
    return k;
}

static void fef01(void)
{
    uint32_t n = fg_np();

    TH_NEEDHOST();
    memset(&FA, 0, sizeof FA);
    CHEQI(fg_soak(0x5EEDu, n, &FA, 0), 0);
    printf("  %llu drawn, %llu decoded, %llu exact, %llu lowered, %llu ran\n",
           (unsigned long long)FA.drew, (unsigned long long)FA.dec,
           (unsigned long long)FA.exact, (unsigned long long)FA.low,
           (unsigned long long)FA.ran);
    CHEQI(FA.drew, n);
    CHEQI(FA.dec, n);
    CHEQI(FA.exact, n);
    CHEQI(FA.deref + FA.prref + FA.paref + FA.asref, 0u);
    PASS();
}
TH_REG("fef", 1, "every table entry decodes, prints and assembles back", fef01)

static void fef02(void)
{
    uint32_t ne, nf, nr, nt;

    TH_NEEDHOST();
    memset(&FA, 0, sizeof FA);
    CHEQI(fg_soak(0x5EEDu, fg_np(), &FA, 0), 0);
    ne = seen(FA.ent, lt_gcn_insn);
    nf = seen(FA.fmt, lt_gcn_fmtn);
    nr = seen(FA.rul, lt_gcn_lrulen);
    nt = seen(FA.tgt + 1, (uint32_t)LT_G_COUNT - 1u);

    printf("  %u/%u entries, %u/%u format rows, %u/%u rules, %u/%u targets\n",
           ne, lt_gcn_insn, nf, lt_gcn_fmtn, nr, lt_gcn_lrulen, nt,
           (uint32_t)LT_G_COUNT - 1u);
    CHEQI(ne, lt_gcn_insn);
    CHEQI(nf, lt_gcn_fmtn);
    CHEQI(nt, (uint32_t)LT_G_COUNT - 1u);
    CHECK(nr >= 700u);
    PASS();
}
TH_REG("fef", 2, "one sweep reaches every entry, format and target", fef02)

static void fef03(void)
{
    TH_NEEDHOST();
    memset(&FA, 0, sizeof FA);
    memset(&FB, 0, sizeof FB);
    CHEQI(fg_soak(0x1234u, 400u, &FA, 0), 0);
    CHEQI(fg_soak(0x1234u, 400u, &FB, 0), 0);
    CHEQI(memcmp(&FA, &FB, sizeof FA), 0);
    PASS();
}
TH_REG("fef", 3, "one seed draws one instruction, every time", fef03)
