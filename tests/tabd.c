/*
 * tabd.c — the abend dump.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_abd.h"
#include "lt_why.h"

static uint8_t  IMG[8192];
static lt_img_t M;
static lt_abd_t A;
static lt_blk_t B;
static char     BUF[16384];
static char     BUF2[16384];
static char     BIG[65536];
static uint64_t VBIG[LT_MAX_AVAL + 5u];

static void writeit(FILE *f, const void *a)
{
    (void)a;
    (void)lt_abdmp(&A, f);
}

/* ---- The band table ---- */

static void abd01(void)
{
    CHNE(lt_abd_src, NULL);
    CHNE(lt_abd_msgn, 0u);

    for (uint32_t k = 0; k < lt_abd_msgn; k++) {
        const lt_amsg_t *m = &lt_abd_msg[k];

        CHECK(m->code >= 0x100u && m->code <= 0xFFFu);
        CHNE(m->name, NULL);
        CHNE(m->stage, NULL);
        CHNE(m->text, NULL);
        CHECK(m->lo <= m->hi);
        for (uint32_t j = 0; j < k; j++) {
            CHNE(lt_abd_msg[j].code, m->code);
            CHECK(strcmp(lt_abd_msg[j].name, m->name) != 0);
            if (m->lo == 0u || lt_abd_msg[j].lo == 0u) continue;
            CHECK(m->hi < lt_abd_msg[j].lo || lt_abd_msg[j].hi < m->lo);
        }
    }
    PASS();
}
TH_REG("abd", 1, "every band is unique and no two cover one code", abd01)

static void abd02(void)
{
    for (uint32_t k = 0; k < lt_why_msgn; k++) {
        uint16_t a = lt_abcod(lt_why_msg[k].code);

        CHNE(a, LT_AB_UNKNOWN);
        CHNE(lt_abnam(a), NULL);
        CHECK(lt_abnam(a)[0] == 'A');
    }
    CHEQI(lt_abcod(60000u), LT_AB_UNKNOWN);
    CHSTR(lt_abnam(LT_AB_UNKNOWN), "A1FF");
    CHSTR(lt_abstg(LT_AB_LOWERING), "lowering");
    CHSTR(lt_abnam(0x999u), "A1FF");
    PASS();
}
TH_REG("abd", 2, "every refusal code lands in a band and a stray one says A1FF", abd02)

static void abd03(void)
{
    CHEQI(lt_abcod(LT_W_NOTELF), LT_AB_IMAGE);
    CHEQI(lt_abcod(LT_W_BLKFULL), LT_AB_BLOCK);
    CHEQI(lt_abcod(LT_W_NODECODE), LT_AB_DECODE);
    CHEQI(lt_abcod(LT_W_NORULE), LT_AB_LOWERING);
    CHEQI(lt_abcod(LT_W_NOOP), LT_AB_HOST);
    CHEQI(lt_abcod(LT_W_NOMODULE), LT_AB_RUNTIME);
    CHEQI(lt_abcod(LT_W_NOSUBST), LT_AB_LIBRARY);
    PASS();
}
TH_REG("abd", 3, "each layer's codes reach that layer's band", abd03)

/* ---- The shape of a dump ---- */

static void abd04(void)
{
    int n;

    lt_wclr();
    lt_abini(&A);
    n = th_cap(writeit, NULL, BUF, (int)sizeof BUF);
    CHECK(n > 0);

    CHSUB(BUF, " ABEND ");
    CHSUB(BUF, " COMPLETION:");
    CHSUB(BUF, " FAULT ADDRESS:");
    CHSUB(BUF, " KERNEL DESCRIPTOR:");
    CHSUB(BUF, " MEMORY MAP:");
    CHSUB(BUF, " DISPATCH:");
    CHSUB(BUF, " SNAP:");
    CHSUB(BUF, " SOURCE MAP:");
    CHSUB(BUF, " END OF DUMP");
    PASS();
}
TH_REG("abd", 4, "Booth's sections are all there and named the same", abd04)

static void abd05(void)
{
    int n;

    lt_wclr();
    lt_abini(&A);
    n = th_cap(writeit, NULL, BUF, (int)sizeof BUF);
    CHECK(n > 0);

    CHSUB(BUF, " REFUSAL:");
    CHSUB(BUF, " GUEST OFFSET:");
    CHSUB(BUF, " CALL CHAIN:");
    CHSUB(BUF, " IR BLOCK:");
    CHSUB(BUF, " PROVENANCE:");
    PASS();
}
TH_REG("abd", 5, "the sections a translator has and a runtime does not", abd05)

static void abd06(void)
{
    const char *p;
    int         n;

    lt_wclr();
    lt_abini(&A);
    n = th_cap(writeit, NULL, BUF, (int)sizeof BUF);
    CHECK(n > 0);

    p = strstr(BUF, " COMPLETION:");
    CHNE(p, NULL);
    CHECK(strstr(p, " REFUSAL:") != NULL);
    p = strstr(p, " REFUSAL:");
    CHECK(strstr(p, " GUEST OFFSET:") != NULL);
    p = strstr(p, " GUEST OFFSET:");
    CHECK(strstr(p, " CALL CHAIN:") != NULL);
    p = strstr(p, " CALL CHAIN:");
    CHECK(strstr(p, " IR BLOCK:") != NULL);
    p = strstr(p, " IR BLOCK:");
    CHECK(strstr(p, " FAULT ADDRESS:") != NULL);
    p = strstr(p, " FAULT ADDRESS:");
    CHECK(strstr(p, " KERNEL DESCRIPTOR:") != NULL);
    p = strstr(p, " KERNEL DESCRIPTOR:");
    CHECK(strstr(p, " MEMORY MAP:") != NULL);
    p = strstr(p, " MEMORY MAP:");
    CHECK(strstr(p, " DISPATCH:") != NULL);
    p = strstr(p, " DISPATCH:");
    CHECK(strstr(p, " SNAP:") != NULL);
    p = strstr(p, " SNAP:");
    CHECK(strstr(p, " SOURCE MAP:") != NULL);
    PASS();
}
TH_REG("abd", 6, "the sections come out in Booth's order", abd06)

static void abd07(void)
{
    int n;

    lt_wclr();
    lt_abini(&A);
    n = th_cap(writeit, NULL, BUF, (int)sizeof BUF);
    CHECK(n > 0);

    CHSUB(BUF, "(none, no refusal was recorded)");
    CHSUB(BUF, "(none, nothing was running)");
    CHSUB(BUF, "(none, no descriptor was read)");
    CHSUB(BUF, "(none, nothing was mapped)");
    CHSUB(BUF, "(none, the kernel was never dispatched)");
    CHSUB(BUF, "(none, no argument block was built)");
    CHSUB(BUF, "(none, no block had been started)");
    PASS();
}
TH_REG("abd", 7, "a section with nothing in it says so rather than vanishing", abd07)

/* ---- A real refusal ---- */

static void abd08(void)
{
    int n;

    lt_wclr();
    CHEQI(lt_load(&M, IMG, 8u), LT_ETRUNC);
    lt_abini(&A);
    lt_abgst(&A, "sass", "sm89", "addv", "short.cubin");
    lt_absnp(&A);

    CHEQI(A.code, LT_AB_IMAGE);
    CHEQI(A.reason, LT_W_NOTELF);
    CHEQI(A.nrec, 1u);

    n = th_cap(writeit, NULL, BUF, (int)sizeof BUF);
    CHECK(n > 0);
    CHSUB(BUF, "ABEND A101");
    CHSUB(BUF, "THE GUEST IMAGE WAS REFUSED");
    CHSUB(BUF, "Reason W001 notelf");
    CHSUB(BUF, "Stage  image");
    CHSUB(BUF, "not an ELF64");
    CHSUB(BUF, "got 8 wanted 64");
    CHSUB(BUF, "END OF DUMP    A101    addv");
    PASS();
}
TH_REG("abd", 8, "a short file becomes an A101 naming the code and the reason", abd08)

static void abd09(void)
{
    static const uint8_t w[16] = {
        0x12u, 0x7Du, 0x04u, 0x00u, 0x05u, 0x00u, 0x00u, 0x00u,
        0x00u, 0x1Cu, 0x20u, 0x08u, 0x00u, 0x28u, 0x1Eu, 0x00u
    };
    int n;

    lt_wclr();
    lt_abini(&A);
    lt_abat(&A, 0x150u, w, (uint32_t)sizeof w, "i2f R4 UR5");
    lt_abfn(&A, "many", 0x150u);
    n = th_cap(writeit, NULL, BUF, (int)sizeof BUF);
    CHECK(n > 0);

    CHSUB(BUF, "Offset +0x00000150");
    CHSUB(BUF, "127D0400 05000000 001C2008 00281E00");
    CHSUB(BUF, "Decode i2f R4 UR5");
    CHSUB(BUF, "#0   many");
    PASS();
}
TH_REG("abd", 9, "the raw word reads back byte for byte in file order", abd09)

static void abd10(void)
{
    int n;

    lt_wclr();
    lt_bini(&B);
    for (uint32_t k = 0; k < 40u; k++) {
        int32_t a[1];

        a[0] = lt_bval(&B);
        CHEQI(lt_bemit(&B, LT_IR_CONST, LT_IT_U32, a, 1u, (int64_t)k, 0u), LT_OK);
    }
    lt_abini(&A);
    lt_abblk(&A, &B);
    CHEQI(A.nins, 40u);
    CHEQI(A.ntail, LT_MAX_ATAIL);
    CHEQI(A.tidx[0], 40u - LT_MAX_ATAIL);

    n = th_cap(writeit, NULL, BUF, (int)sizeof BUF);
    CHECK(n > 0);
    CHSUB(BUF, "Ins    40");
    CHSUB(BUF, "   Tail\n");
    PASS();
}
TH_REG("abd", 10, "the block tail keeps the last few and says how many there were", abd10)

static void abd11(void)
{
    lt_abini(&A);
    for (uint32_t k = 0; k < LT_MAX_AFN + 8u; k++) lt_abfn(&A, "f", k);
    CHEQI(A.nfn, LT_MAX_AFN);

    for (uint32_t k = 0; k < LT_MAX_AMAP + 8u; k++)
        lt_abtrk(&A, k, 16u, LT_ABF_RW, "r");
    CHEQI(A.nmap, LT_MAX_AMAP);
    CHEQI(A.lostm, 8u);
    PASS();
}
TH_REG("abd", 11, "the chain and the map fill up rather than run off the end", abd11)

/* ---- Provenance ---- */

static void abd12(void)
{
    int n;

    CHNE(lt_provn, 0u);
    for (uint32_t k = 0; k < lt_provn; k++) {
        CHNE(lt_prov[k].isa, NULL);
        CHNE(lt_prov[k].tab, NULL);
        CHNE(lt_prov[k].src, NULL);
        CHECK(lt_prov[k].src[0] != '\0');
    }

    lt_wclr();
    lt_abini(&A);
    lt_abgst(&A, "sass", "sm89", "addv", "addv.cubin");
    n = th_cap(writeit, NULL, BUF, (int)sizeof BUF);
    CHECK(n > 0);
    CHSUB(BUF, "probed-driver-sm89");
    CHSUB(BUF, "nak-mesa-");
    CHSUB(BUF, "more tables no part of this decision");
    CHECK(strstr(BUF, "llvm-mc") == NULL);
    PASS();
}
TH_REG("abd", 12, "the guest's tables name their source and the rest are counted", abd12)

static void abd13(void)
{
    int n;

    lt_wclr();
    lt_abini(&A);
    lt_abgst(&A, "gcn", "gfx1100", "vadd", "vadd.hsaco");
    n = th_cap(writeit, NULL, BUF, (int)sizeof BUF);
    CHECK(n > 0);
    CHSUB(BUF, "llvm-mc");
    CHECK(strstr(BUF, "nak-mesa-") == NULL);
    PASS();
}
TH_REG("abd", 13, "a different guest brings a different set of sources", abd13)

/* ---- Machine state when there is some ---- */

static void abd14(void)
{
    static const uint32_t grid[3] = { 4u, 1u, 1u };
    static const uint32_t blk[3]  = { 64u, 1u, 1u };
    static const uint8_t  args[8] = {
        0xDEu, 0xADu, 0xBEu, 0xEFu, 0x01u, 0x02u, 0x03u, 0x04u
    };
    int n;

    lt_wclr();
    lt_abini(&A);
    lt_abhst(&A, "x86");
    lt_abtea(&A, 0x00007FFDE0001234ull);
    lt_abtrk(&A, 0x00007FFDE0000000ull, 0x1000u, LT_ABF_RW, "out");
    lt_abdsp(&A, grid, blk, args, (uint32_t)sizeof args);
    n = th_cap(writeit, NULL, BUF, (int)sizeof BUF);
    CHECK(n > 0);

    CHSUB(BUF, "TEA    0x00007ffde0001234");
    CHSUB(BUF, "00007ffde0000000 00001000 RW     out");
    CHSUB(BUF, "Grid  (4, 1, 1)    Block (64, 1, 1)");
    CHSUB(BUF, "SNAP (arg block, 8 bytes of 8)");
    CHSUB(BUF, "DEADBEEF 01020304");
    PASS();
}
TH_REG("abd", 14, "a runtime fault fills the sections a translation cannot", abd14)

/* ---- To a file ---- */

static void abd15(void)
{
    FILE *f;
    int   n, n2;

    lt_wclr();
    lt_abini(&A);
    lt_abgst(&A, "sass", "sm89", "addv", "addv.cubin");
    n = th_cap(writeit, NULL, BUF, (int)sizeof BUF);
    CHECK(n > 0);

    CHEQI(lt_abfil(&A, "obj/tabd.dump"), 0);
    f = fopen("obj/tabd.dump", "rb");
    CHNE(f, NULL);
    n2 = (int)fread(BUF2, 1u, sizeof BUF2 - 1u, f);
    fclose(f);
    CHECK(n2 > 0);
    BUF2[n2] = '\0';

    CHSUB(BUF2, "ABEND A1FF");
    CHSUB(BUF2, "END OF DUMP");
    CHEQI(lt_abfil(&A, "obj/nosuchdir/tabd.dump"), -1);
    CHEQI(lt_abdmp(NULL, stdout), -1);
    CHEQI(lt_abfil(&A, NULL), -1);
    PASS();
}
TH_REG("abd", 15, "the same dump goes to a file and a bad path is refused", abd15)

/* ---- A kernel that faulted while it ran ---- */

static void abd16(void)
{
    static const uint8_t nb[8] = {
        0x11u, 0x22u, 0x33u, 0x44u, 0x55u, 0x66u, 0x77u, 0x88u
    };
    static const uint64_t v[3]  = { 0x40u, 0x1040u, 7u };
    static const uint32_t at[2] = { 3u, 4u };
    int n;

    lt_bini(&B);
    for (uint32_t k = 0; k < 5u; k++) {
        int32_t a[1];

        a[0] = lt_bval(&B);
        CHEQI(lt_bemit(&B, LT_IR_CONST, LT_IT_U32, a, 1u, (int64_t)k, 0u), LT_OK);
    }
    lt_wclr();
    lt_wput(LT_W_HFAULT, LT_EBAD, "lane 3 before op 4", 0x40u, 0u, 0u);
    lt_abini(&A);
    lt_abhst(&A, "x86");
    lt_absnp(&A);
    lt_abpth(&A, &B, at, 2u);
    lt_ablan(&A, 3u, 0u, 4u, 212u);
    lt_abval(&A, v, 3u);
    lt_abtea(&A, 0x1040u);
    lt_abnr(&A, "buffer 2", 0x40u, 0x1030u, nb, (uint32_t)sizeof nb);
    n = th_cap(writeit, NULL, BIG, (int)sizeof BIG);
    CHECK(n > 0);

    CHSUB(BIG, "ABEND A10D  THE KERNEL FAULTED WHILE IT RAN");
    CHSUB(BIG, "Reason W400 hfault");
    CHSUB(BIG, "Stage  fault");
    CHSUB(BIG, "   Path\n");
    CHSUB(BIG, "Lane   3");
    CHSUB(BIG, "Op     4");
    CHSUB(BIG, "Ran    212 operations before this one");
    CHSUB(BIG, "v1     0x0000000000001040");
    CHSUB(BIG, "Near   buffer 2 +0x40");
    CHSUB(BIG, "Storage from 0x0000000000001030");
    CHSUB(BIG, "11223344 55667788");
    PASS();
}
TH_REG("abd", 16, "a replayed fault names the lane, the operation, its values and the memory near the address", abd16)

static void abd17(void)
{
    const char *p;
    int         n;

    lt_wclr();
    lt_abini(&A);
    n = th_cap(writeit, NULL, BIG, (int)sizeof BIG);
    CHECK(n > 0);
    CHSUB(BIG, "(none, no lane was stopped)");
    p = strstr(BIG, " IR BLOCK:");
    CHNE(p, NULL);
    CHECK(strstr(p, " LANE:") != NULL);
    CHECK(strstr(strstr(p, " LANE:"), " FAULT ADDRESS:") != NULL);

    lt_ablan(&A, 0u, 1u, 9u, 0u);
    lt_abval(&A, VBIG, LT_MAX_AVAL + 5u);
    CHEQI(A.nvals, LT_MAX_AVAL);
    CHEQI(A.lostv, 5u);
    n = th_cap(writeit, NULL, BIG, (int)sizeof BIG);
    CHECK(n > 0);
    CHSUB(BIG, "Values 1024 (5 more not kept)");
    CHSUB(BIG, "(none, the operation addresses no memory)");

    lt_abtea(&A, 0x40u);
    lt_abnr(&A, "", 0u, 0u, NULL, 0u);
    n = th_cap(writeit, NULL, BIG, (int)sizeof BIG);
    CHECK(n > 0);
    CHSUB(BIG, "Near   no region of the launch holds it");
    PASS();
}
TH_REG("abd", 17, "the lane sits between the block and the address and says what it could not keep", abd17)
