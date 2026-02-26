/*
 * tas.c — the SASS assembler.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_sas.h"
#include "lt_why.h"
#include <dirent.h>

static lt_sinst_t I, J;
static char       T[LT_MAX_SLINE];
static uint64_t   W[2];

static void clr(void)
{
    W[0] = 0;
    W[1] = 0;
}

static void put(uint32_t hb, uint32_t lb, uint64_t v)
{
    for (uint32_t b = lb; b <= hb; b++) {
        uint64_t bit = (v >> (b - lb)) & 1ull;
        uint32_t i = b >> 6, s = b & 63u;

        W[i] = (W[i] & ~(1ull << s)) | (bit << s);
    }
}

static int refuse(const char *ln, uint16_t code)
{
    uint64_t lo, hi;

    lt_wclr();
    if (lt_sasm(&lo, &hi, ln, LT_S_SM89) == LT_OK) return 0;
    if (lt_wn() == 0u || lt_wat(0) == NULL) return 0;
    return lt_wat(0)->code == code;
}

/* ---- The words a field's values go by ---- */

static void as01(void)
{
    uint64_t v = 0u;

    CHNE(lt_svtbn, 0u);
    CHEQI(lt_svkd(NULL, LT_SN_SCP), LT_SV_NAMED);
    CHSTR(lt_svnm(NULL, LT_SN_SCP, 0u), "cta");
    CHSTR(lt_svnm(NULL, LT_SN_SCP, 2u), "gpu");
    CHSTR(lt_svnm(NULL, LT_SN_SCP, 3u), "sys");
    CHEQ(lt_svnm(NULL, LT_SN_SCP, 1u), NULL);
    CHECK(lt_svfv(NULL, LT_SN_SCP, "gpu", &v));
    CHEQI(v, 2);
    CHEQI(lt_svkd(NULL, LT_SN_DST), LT_SV_REG);
    CHEQI(lt_svkd(NULL, LT_SN_UDST), LT_SV_UREG);
    CHEQI(lt_svkd(NULL, LT_SN_PD), LT_SV_PRED);
    CHEQI(lt_svkd(NULL, LT_SN_UPD), LT_SV_UPRED);
    CHEQI(lt_svkd(NULL, LT_SN_EV), LT_SV_UNNAMED);
    PASS();
}
TH_REG("as", 1, "a field's values are named in the spec", as01)

static void as02(void)
{
    uint64_t v = 0u;

    CHEQI(lt_svkd("f2f", LT_SN_DSZ), LT_SV_NAMED);
    CHSTR(lt_svnm("f2f", LT_SN_DSZ, 3u), "f64");
    CHEQI(lt_svkd("f2i", LT_SN_DSZ), LT_SV_NAMED);
    CHSTR(lt_svnm("f2i", LT_SN_DSZ, 3u), "b64");
    CHSTR(lt_svnm("i2f", LT_SN_DSZ, 1u), "f16");
    CHEQ(lt_svnm("i2f", LT_SN_DSZ, 0u), NULL);
    CHEQ(lt_svnm("i2fc", LT_SN_SSZ, 3u), NULL);
    CHSTR(lt_svnm(NULL, LT_SN_CMP, 7u), "num");
    CHEQ(lt_svnm("isetp", LT_SN_CMP, 7u), NULL);
    CHSTR(lt_svnm("isetp", LT_SN_CMP, 1u), "lt");
    CHECK(lt_svfv("isetp", LT_SN_CMP, "lt", &v));
    CHEQI(v, 1);
    CHECK(!lt_svfv("isetp", LT_SN_CMP, "num", &v));
    PASS();
}
TH_REG("as", 2, "an instruction may rename its own field", as02)

/* ---- The shape of a line ---- */

static void as03(void)
{
    clr();
    put(11, 0, 0x210);
    put(23, 16, 5);
    put(31, 24, 6);
    put(39, 32, 7);
    put(71, 64, 255);
    put(83, 81, 7);
    put(86, 84, 7);
    put(89, 87, 7);
    put(79, 77, 7);
    put(14, 12, 7);
    CHEQI(lt_sdec(&I, W[0], W[1], LT_S_SM89), LT_OK);
    CHSTR(I.mnem, "iadd3");
    CHEQI(lt_sapr(T, (uint32_t)sizeof T, &I, LT_S_SM89), LT_OK);
    CHSUB(T, "@PT iadd3.f1 R6, R7, RZ");
    CHSUB(T, "dst=R5");
    CHSUB(T, "{delay=");
    CHSUB(T, "reuse=0x0}");
    PASS();
}
TH_REG("as", 3, "a line is the spec entry read out loud", as03)

static void as04(void)
{
    uint64_t lo = 0u, hi = 0u;

    clr();
    put(11, 0, 0x210);
    put(23, 16, 5);
    put(31, 24, 6);
    put(39, 32, 7);
    put(71, 64, 255);
    put(83, 81, 7);
    put(86, 84, 7);
    put(89, 87, 7);
    put(79, 77, 7);
    put(14, 12, 7);
    put(108, 105, 6);
    put(112, 110, 3);
    put(115, 113, 7);
    CHEQI(lt_sdec(&I, W[0], W[1], LT_S_SM89), LT_OK);
    CHEQI(lt_sapr(T, (uint32_t)sizeof T, &I, LT_S_SM89), LT_OK);
    CHEQI(lt_sasm(&lo, &hi, T, LT_S_SM89), LT_OK);
    CHEQI(lo == W[0], 1);
    CHEQI(hi == W[1], 1);
    CHEQI(lt_sapa(&J, T, LT_S_SM89), LT_OK);
    CHEQI(J.f[LT_SN_WRB], 3);
    CHEQI(J.f[LT_SN_DELAY], 6);
    PASS();
}
TH_REG("as", 4, "the control word survives the trip", as04)

static void as05(void)
{
    uint64_t lo = 0u, hi = 0u;
    static const char *const L[4] = {
        "@PT nop {delay=0x1 yld=0x0 wrb=0x7 rdb=0x7 wtm=0x0 reuse=0x0}",
        "@!P3 exit kr=0x0 na=0x0 ps=PT pn=0x0 "
            "{delay=0x0 yld=0x0 wrb=0x7 rdb=0x7 wtm=0x0 reuse=0x0}",
        "@PT membar mmio=0x0 scp=gpu sc=0x0 "
            "{delay=0x1 yld=0x0 wrb=0x7 rdb=0x7 wtm=0x0 reuse=0x0}",
        "@PT mov.f5 c[0][0x28] dst=R1 quad=0xf "
            "{delay=0x1 yld=0x0 wrb=0x7 rdb=0x7 wtm=0x0 reuse=0x0}"
    };

    for (uint32_t k = 0; k < 4u; k++) {
        lt_wclr();
        CHEQI(lt_sasm(&lo, &hi, L[k], LT_S_SM89), LT_OK);
        CHEQI(lt_sdec(&I, lo, hi, LT_S_SM89), LT_OK);
        CHEQI(lt_sapr(T, (uint32_t)sizeof T, &I, LT_S_SM89), LT_OK);
        CHSTR(T, L[k]);
    }
    PASS();
}
TH_REG("as", 5, "hand written lines assemble and read back the same", as05)

static void as06(void)
{
    uint64_t lo = 0u, hi = 0u;

    CHEQI(lt_sasm(&lo, &hi,
                  "@PT membar mmio=0x0 scp=gpu sc=0x0 "
                  "{delay=0x1 yld=0x0 wrb=0x7 rdb=0x7 wtm=0x0 reuse=0x0} "
                  "// a fence the whole device sees", LT_S_SM89), LT_OK);
    CHEQI(lt_sdec(&I, lo, hi, LT_S_SM89), LT_OK);
    CHEQI(I.f[LT_SN_SCP], 2);
    PASS();
}
TH_REG("as", 6, "a comment runs to the end of the line", as06)

/* ---- Refusals ---- */

static void as07(void)
{
    CHECK(refuse("@PT frobnicate "
                 "{delay=0x0 yld=0x0 wrb=0x7 rdb=0x7 wtm=0x0 reuse=0x0}",
                 LT_W_NOMNEM));
    CHECK(refuse("@PT umov.f1 R3 udst=UR4 "
                 "{delay=0x0 yld=0x0 wrb=0x7 rdb=0x7 wtm=0x0 reuse=0x0}",
                 LT_W_NOMNEM));
    PASS();
}
TH_REG("as", 7, "an unknown mnemonic is refused by name", as07)

static void as08(void)
{
    CHECK(refuse("@PT nop dst=0x1 "
                 "{delay=0x0 yld=0x0 wrb=0x7 rdb=0x7 wtm=0x0 reuse=0x0}",
                 LT_W_NOFIELD));
    CHECK(refuse("@PT s2r dst=R5 idx=0x21 wombat=0x1 "
                 "{delay=0x0 yld=0x0 wrb=0x7 rdb=0x7 wtm=0x0 reuse=0x0}",
                 LT_W_NOFIELD));
    PASS();
}
TH_REG("as", 8, "a field the instruction does not have is refused", as08)

static void as09(void)
{
    CHECK(refuse("@PT s2r dst=0x100 idx=0x21 "
                 "{delay=0x0 yld=0x0 wrb=0x7 rdb=0x7 wtm=0x0 reuse=0x0}",
                 LT_W_FLDWIDE));
    CHECK(refuse("@PT s2r dst=R5 idx=0x100 "
                 "{delay=0x0 yld=0x0 wrb=0x7 rdb=0x7 wtm=0x0 reuse=0x0}",
                 LT_W_FLDWIDE));
    CHECK(refuse("@PT nop "
                 "{delay=0x10 yld=0x0 wrb=0x7 rdb=0x7 wtm=0x0 reuse=0x0}",
                 LT_W_FLDWIDE));
    PASS();
}
TH_REG("as", 9, "a value wider than its field is refused", as09)

static void as10(void)
{
    CHECK(refuse("@PT nop", LT_W_NOCTL));
    CHECK(refuse("@PT nop {delay=0x0 yld=0x0 wrb=0x7 rdb=0x7 wtm=0x0}",
                 LT_W_NOCTL));
    CHECK(refuse("@PT s2r dst=R5 idx=0x21", LT_W_NOCTL));
    PASS();
}
TH_REG("as", 10, "a line with no scheduling control is refused", as10)

static void as11(void)
{
    CHECK(refuse("", LT_W_BADSYN));
    CHECK(refuse("iadd3.f1 R6, R7, RZ", LT_W_BADSYN));
    CHECK(refuse("@PT iadd3.f9 R6, R7, RZ", LT_W_BADSYN));
    CHECK(refuse("@PT iadd3.f1 R6, R7 dst=R5 x0=PT xn0=0x1 x1=PT xn1=0x1 "
                 "pov0=PT pov1=PT "
                 "{delay=0x0 yld=0x0 wrb=0x7 rdb=0x7 wtm=0x0 reuse=0x0}",
                 LT_W_BADSYN));
    CHECK(refuse("@PT iadd3.f1 R6, R7, 0x3 dst=R5 x0=PT xn0=0x1 x1=PT xn1=0x1 "
                 "pov0=PT pov1=PT "
                 "{delay=0x0 yld=0x0 wrb=0x7 rdb=0x7 wtm=0x0 reuse=0x0}",
                 LT_W_BADSYN));
    CHECK(refuse("@PT s2r dst=R5 "
                 "{delay=0x0 yld=0x0 wrb=0x7 rdb=0x7 wtm=0x0 reuse=0x0}",
                 LT_W_BADSYN));
    PASS();
}
TH_REG("as", 11, "a malformed line is refused, not assembled", as11)

/* ---- The corpus ---- */

static uint8_t  IMG[8u * 1024u * 1024u];
static lt_img_t M;
static lt_skd_t KD;

static uint32_t NINS, NOK, NLOST, NBAD;

static void one(uint64_t lo, uint64_t hi, lt_stgt_t sm)
{
    uint64_t a = 0u, b = 0u, cl = 0u, ch = 0u;

    NINS++;
    lt_wclr();
    if (lt_sdec(&I, lo, hi, sm) != LT_OK) return;
    if (lt_sapr(T, (uint32_t)sizeof T, &I, sm) != LT_OK
        || lt_sasm(&a, &b, T, sm) != LT_OK) {
        printf("  %s\n", T);
        NBAD++;
        return;
    }
    if (a == lo && b == hi) { NOK++; return; }
    (void)lt_sacv(&cl, &ch, &I, sm);
    if (((lo ^ a) & cl) != 0u || ((hi ^ b) & ch) != 0u) {
        printf("  %s differs inside a field it names\n", T);
        NBAD++;
        return;
    }
    NLOST++;
}

static void walk(const char *path)
{
    lt_stgt_t sm;
    FILE     *f = fopen(path, "rb");
    uint32_t  n;

    if (f == NULL) return;
    n = (uint32_t)fread(IMG, 1u, sizeof IMG, f);
    (void)fclose(f);
    lt_wclr();
    if (n == 0u || lt_load(&M, IMG, n) != LT_OK) return;
    if (lt_stgt(&M, &sm) != LT_OK) return;
    for (uint32_t k = 0; k < lt_snkr(&M); k++) {
        const char *kn = lt_sknm(&M, k);

        lt_wclr();
        if (kn == NULL || lt_skd(&KD, &M, kn, 0x160u) != LT_OK) continue;
        for (uint32_t at = 0; at + 16u <= KD.size; at += 16u) {
            uint64_t lo, hi;

            memcpy(&lo, M.data + KD.code + at, 8u);
            memcpy(&hi, M.data + KD.code + at + 8u, 8u);
            one(lo, hi, sm);
        }
    }
}

static uint32_t corpus(void)
{
    DIR           *d = opendir("obj/corpus");
    struct dirent *e;
    char           path[256];
    uint32_t       nf = 0u;

    if (d == NULL) return 0u;
    for (uint32_t k = 0; k < 4096u; k++) {
        size_t n;

        e = readdir(d);
        if (e == NULL) break;
        n = strlen(e->d_name);
        if (n < 7u || strcmp(e->d_name + n - 6u, ".cubin") != 0) continue;
        if ((size_t)snprintf(path, sizeof path, "obj/corpus/%s", e->d_name)
            >= sizeof path) continue;
        walk(path);
        nf++;
    }
    (void)closedir(d);
    return nf;
}

static void as12(void)
{
    uint32_t nf = corpus();

    if (nf == 0u) SKIP("no obj/corpus in this checkout");
    printf("  %u cubins, %u instructions, %u round trip, %u differ\n",
           nf, NINS, NOK, NLOST);
    CHECK(NINS > 1000u);
    CHEQI(NBAD, 0);
    CHECK(NOK * 4u > NINS * 3u);
    PASS();
}
TH_REG("as", 12, "the corpus decodes, prints and assembles back", as12)
