/*
 * spvd.c — one generated block down the SPIR-V path and through the
 * reference interpreter, and the diff.
 *
 * The comparison surface is the two argument buffers, which is everything
 * a dispatch can be seen to have done from the host side.
 *
 * (c) 2026 Zane Hambly.
 */

#include "ltfz.h"
#include "lt_spv.h"
#include "lt_vk.h"
#include "lt_why.h"
#include "lt_ir.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/* ---- State ---- */

static lt_blk_t  B;
static fz_gen_t  G;
static fz_cov_t  C;
static fz_mac_t  M;
static fz_mac_t  R;
static lt_kmod_t S;
static lt_vk_t   V;
static lt_lnch_t LN;
static lt_vbuf_t BF[2];
static uint8_t   SEED[FZ_ADDR];
static uint8_t   GOT[FZ_ADDR];

static const uint32_t LSZ[3] = { FZ_LANE, 1u, 1u };

static char WHAT[160];

static void fill(uint64_t sd)
{
    uint64_t s = sd ^ 0xD1B54A32D192ED03ull;

    for (uint32_t i = 0; i < FZ_ADDR; i++) {
        s = s * 6364136223846793005ull + 1442695040888963407ull;
        SEED[i] = (uint8_t)(s >> 33);
    }
}

/* ---- The device ---- */

static int ongpu(void)
{
    memcpy(GOT, SEED, FZ_ADDR);
    memset(&LN, 0, sizeof LN);
    LN.lsz[0] = FZ_LANE; LN.lsz[1] = 1u; LN.lsz[2] = 1u;
    LN.gsz[0] = 1u;      LN.gsz[1] = 1u; LN.gsz[2] = 1u;

    BF[0].host = GOT;           BF[0].size = FZ_MEM;
    BF[0].arg  = 0;             BF[0].into = -1; BF[0].off = 0u;
    BF[1].host = GOT + FZ_MEM;  BF[1].size = FZ_OUT;
    BF[1].arg  = 1;             BF[1].into = -1; BF[1].off = 0u;

    return lt_vkrun(&V, &S, &LN, BF, 2u) == LT_OK;
}

/* ---- The interpreter ---- */

static void oncpu(fz_mac_t *m, uint8_t rev, uint8_t lst)
{
    memset(m, 0, sizeof *m);
    memcpy(m->mem, SEED, FZ_ADDR);
    m->arg[0] = LN.arg[0];
    m->arg[1] = LN.arg[1];
    m->lsz[0] = FZ_LANE; m->lsz[1] = 1u; m->lsz[2] = 1u;
    m->gsz[0] = 1u;      m->gsz[1] = 1u; m->gsz[2] = 1u;
    m->gid[0] = 0u;      m->gid[1] = 0u; m->gid[2] = 0u;
    m->rev = rev;
    m->lst = lst;
    fz_run(m, &B, FZ_LANE);
}

/* ---- A block with more than one answer ---- */

static int nodet(void)
{
    for (uint32_t k = 1u; k < 4u; k++) {
        oncpu(&R, (uint8_t)(k & 1u), (uint8_t)((k >> 1) & 1u));
        if (R.err != 0u) return 1;
        if (memcmp(R.mem, M.mem, FZ_ADDR) != 0) return 1;
    }
    return 0;
}

/* ---- Shared memory the module never wrote ---- */

static int sread(const lt_blk_t *b)
{
    for (uint32_t i = 0; i < b->nins; i++) {
        uint32_t op = b->ins[i].op;

        if (op == (uint32_t)LT_IR_SSTORE) return 0;
        if (op == (uint32_t)LT_IR_SLOAD)  return 1;
    }
    return 0;
}

static int apx(const lt_blk_t *b)
{
    for (uint32_t i = 0; i < b->nins; i++)
        switch (b->ins[i].op) {
        case LT_IR_FDIV: case LT_IR_FSQRT: case LT_IR_FRCP:
        case LT_IR_FLOG2: case LT_IR_FEXP2: case LT_IR_FSIN: case LT_IR_FCOS:
            return 1;
        default:
            break;
        }
    return 0;
}

/* ---- The two arms of the flag, one block at a time ---- */

static int      DIG;
static uint32_t NDUMP;
static uint32_t WHY[LT_SF_COUNT];

static uint64_t dgst(void)
{
    uint64_t h = 0xCBF29CE484222325ull;

    for (uint32_t i = 0; i < FZ_ADDR; i++) {
        h ^= (uint64_t)GOT[i];
        h *= 0x100000001B3ull;
    }
    return h;
}

static void keep(void)
{
    char  path[64];
    FILE *f;

    if (S.sflow == 0u || NDUMP >= 256u) return;
    if ((size_t)snprintf(path, sizeof path, "obj/assay/spvf/%03u.spv", NDUMP)
        >= sizeof path) return;
    f = fopen(path, "wb");
    if (f == NULL) return;
    (void)fwrite(S.word, 4u, S.nword, f);
    (void)fclose(f);
    NDUMP++;
}

static void dline(uint64_t sd)
{
    printf("%016llX %016llX\n", (unsigned long long)sd,
           (unsigned long long)dgst());
    if (S.sflow != 0u) WHY[LT_SF_OK]++;
    else if (S.sfwhy != 0u && S.sfwhy < (uint32_t)LT_SF_COUNT) WHY[S.sfwhy]++;
    keep();
}

static void dtell(uint64_t nran, uint64_t nref, uint64_t nvk)
{
    fprintf(stderr, "assay: %llu blocks reached the device, %llu refused,"
            " %llu the driver would not dispatch\n",
            (unsigned long long)nran, (unsigned long long)nref,
            (unsigned long long)nvk);
    fprintf(stderr, "assay: %u nested\n", WHY[LT_SF_OK]);
    for (uint32_t w = 1u; w < (uint32_t)LT_SF_COUNT; w++)
        if (WHY[w] != 0u)
            fprintf(stderr, "  %6u  %s\n", WHY[w], lt_kfnm(w));
}

/* ---- The comparison ---- */

static int diff(void)
{
    for (uint32_t i = 0; i < FZ_ADDR; i++)
        if (GOT[i] != M.mem[i]) {
            (void)snprintf(WHAT, sizeof WHAT,
                           "%s byte %u: spirv %02X, interp %02X",
                           (i < FZ_MEM) ? "arg0" : "arg1", i,
                           GOT[i], M.mem[i]);
            return 1;
        }
    return 0;
}

/* ---- Entry ---- */

int
main(int argc, char **argv)
{
    int      at    = (argc > 1 && strcmp(argv[1], "-d") == 0) ? 2 : 1;
    uint64_t n     = (argc > at) ? strtoull(argv[at], NULL, 0) : 20000ull;
    uint64_t nref = 0u, nran = 0u, nbad = 0u, nerr = 0u;
    uint64_t nvk = 0u, nsh = 0u, nap = 0u, nrc = 0u;
    int      shown = 0;

    DIG = (at == 2);
    if (lt_vkini(&V) != LT_OK) {
        printf("assay: no Vulkan compute device, skipping\n");
        return 0;
    }

    for (uint64_t k = 0; k < n; k++) {
        uint64_t sd = 0x9E3779B97F4A7C15ull * (k + 1u);

        fill(sd);
        memset(&C, 0, sizeof C);
        if (!fz_gen(&G, &B, &C, sd, FZ_P_DIV)) continue;
        if (sread(&B))       { nsh++; continue; }
        if (!DIG && apx(&B)) { nap++; continue; }

        lt_wclr();
        lt_kini(&S);
        if (lt_kemit(&S, &B, LSZ) != LT_OK) {
            nref++;
            if (!shown && !DIG) { lt_wdump(stdout); shown = 1; }
            continue;
        }
        if (!ongpu()) {
            nvk++;
            if (nvk == 1u && !DIG) {
                FILE *df = fopen("obj/assay/spvfail.spv", "wb");

                if (df != NULL) {
                    (void)fwrite(S.word, 4u, S.nword, df);
                    (void)fclose(df);
                    printf("  dispatch failure at seed 0x%016llX\n",
                           (unsigned long long)sd);
                }
            }
            continue;
        }
        oncpu(&M, 0u, 0u);
        if (M.err != 0u) { nerr++; continue; }
        if (nodet()) { nrc++; continue; }
        nran++;
        if (DIG) { dline(sd); continue; }
        if (diff()) {
            nbad++;
            if (nbad <= 5u)
                printf("  seed 0x%016llX  %s\n", (unsigned long long)sd, WHAT);
        }
    }

    if (DIG) {
        dtell(nran, nref, nvk);
        return (nran == 0u) ? 1 : 0;
    }
    printf("assay: %llu blocks, %llu ran, %llu refused, %llu interp stops,"
           " %llu dispatch fails\n",
           (unsigned long long)n, (unsigned long long)nran,
           (unsigned long long)nref, (unsigned long long)nerr,
           (unsigned long long)nvk);
    printf("assay: %llu set aside for reading shared memory before writing it,"
           " %llu for a divide, root or transcendental Vulkan bounds by ULP\n",
           (unsigned long long)nsh, (unsigned long long)nap);
    printf("assay: %llu set aside for an answer that changes with the"
           " lane schedule\n",
           (unsigned long long)nrc);
    if (nbad != 0u) {
        printf("assay: %llu of %llu blocks disagree\n",
               (unsigned long long)nbad, (unsigned long long)nran);
        return 1;
    }
    if (nran == 0u) {
        printf("assay: nothing ran, the differential proved nothing\n");
        return 1;
    }
    printf("assay: the SPIR-V path and the interpreter agree over %llu blocks\n",
           (unsigned long long)nran);
    return 0;
}
