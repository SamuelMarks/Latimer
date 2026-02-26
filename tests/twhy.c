/*
 * twhy.c — the refusal record.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_why.h"
#include "lt_sass.h"

static uint8_t   IMG[8192];
static lt_img_t  M;
static lt_skd_t  KD;
static lt_blk_t  B;
static lt_vmap_t VM;
static lt_slw_t  S;
static lt_sinst_t I;
static uint64_t  W[2];
static char      BUF[4096];

static void put(uint32_t hb, uint32_t lb, uint64_t v)
{
    for (uint32_t b = lb; b <= hb; b++) {
        uint64_t bit = (v >> (b - lb)) & 1ull;
        uint32_t i = b >> 6, s = b & 63u;
        W[i] = (W[i] & ~(1ull << s)) | (bit << s);
    }
}

static void ins(uint32_t op, uint32_t form)
{
    W[0] = 0;
    W[1] = 0;
    put(11, 0, (uint64_t)op | ((uint64_t)form << 9));
    put(14, 12, 7u);
}

static lt_res_t low(void)
{
    lt_res_t rc;

    lt_bini(&B);
    lt_vini(&VM);
    memset(&KD, 0, sizeof KD);
    KD.cbase = 0x160u;
    KD.psize = 32u;
    lt_slini(&S, &B, &VM, LT_S_SM70, &KD);
    rc = lt_sdec(&I, W[0], W[1], LT_S_SM70);
    if (rc != LT_OK) return rc;
    return lt_slem(&S, &I, 0x40u);
}

static const lt_wrec_t *last(void)
{
    uint32_t n = lt_wn();

    return n > 0u ? lt_wat(n - 1u) : NULL;
}

static void dumpit(FILE *f, const void *a)
{
    (void)a;
    lt_wdump(f);
}

/* ---- The table ---- */

static void why01(void)
{
    CHNE(lt_why_src, NULL);
    CHNE(lt_why_msgn, 0u);

    for (uint32_t k = 0; k < lt_why_msgn; k++) {
        CHNE(lt_why_msg[k].code, 0u);
        CHNE(lt_why_msg[k].name, NULL);
        CHNE(lt_why_msg[k].text, NULL);
        CHECK(lt_why_msg[k].name[0] != '\0');
        CHECK(lt_why_msg[k].text[0] != '\0');
        for (uint32_t j = 0; j < k; j++) {
            CHNE(lt_why_msg[j].code, lt_why_msg[k].code);
            CHECK(strcmp(lt_why_msg[j].name, lt_why_msg[k].name) != 0);
        }
    }
    PASS();
}
TH_REG("why", 1, "every code is unique and carries a message", why01)

static void why02(void)
{
    CHSTR(lt_wname(LT_W_NOTELF), "notelf");
    CHSTR(lt_wname(LT_W_NOMOD), "nomod");
    CHSTR(lt_wname(0u), "?");
    CHSTR(lt_wtext(0u), "no such code");
    CHECK(strlen(lt_wtext(LT_W_NOTELF)) > 4u);
    PASS();
}
TH_REG("why", 2, "a code that is not there says so rather than reading off the end", why02)

/* ---- The container ---- */

static void why03(void)
{
    lt_wclr();
    CHEQI(lt_wn(), 0u);
    CHEQ(lt_wat(0), NULL);
    CHEQI(lt_wlost(), 0u);

    uint32_t n = th_cub(IMG, (uint32_t)sizeof IMG, "addv", NULL, 32u,
                        0x168u, 0u, 0u);
    CHNE(n, 0u);
    CHEQI(lt_load(&M, IMG, n), LT_OK);
    CHEQI(lt_wn(), 0u);
    PASS();
}
TH_REG("why", 3, "a load that works records nothing at all", why03)

static void why04(void)
{
    const lt_wrec_t *r;

    lt_wclr();
    CHEQI(lt_load(&M, IMG, 8u), LT_ETRUNC);
    CHEQI(lt_wn(), 1u);
    r = last();
    CHNE(r, NULL);
    CHEQI(r->code, LT_W_NOTELF);
    CHEQI(r->res, LT_ETRUNC);
    CHEQI(r->a, 8u);
    CHEQI(r->b, 64u);
    PASS();
}
TH_REG("why", 4, "a short file says how short and how long it needed to be", why04)

static void why05(void)
{
    uint32_t n = th_img(IMG, (uint32_t)sizeof IMG, LT_ISA_TTX, 2u, 0u, NULL, 0u);
    const lt_wrec_t *r;

    CHNE(n, 0u);
    lt_wclr();
    CHEQI(lt_load(&M, IMG, n), LT_EISA);
    CHEQI(lt_wn(), 1u);
    r = last();
    CHNE(r, NULL);
    CHEQI(r->code, LT_W_BADMACH);
    CHEQI(r->a, 0u);
    PASS();
}
TH_REG("why", 5, "a machine with no front end names the machine", why05)

static void why06(void)
{
    uint32_t n = th_cub(IMG, (uint32_t)sizeof IMG, "addv", NULL, 32u,
                        0x168u, 0u, 0u);
    const lt_wrec_t *r;

    CHNE(n, 0u);
    CHEQI(lt_load(&M, IMG, n), LT_OK);
    lt_wclr();
    CHEQI(lt_skd(&KD, &M, "nosuch", 0x160u), LT_EBAD);
    CHEQI(lt_wn(), 1u);
    r = last();
    CHNE(r, NULL);
    CHEQI(r->code, LT_W_NOKERN);
    CHNE(r->what, NULL);
    CHSTR(r->what, "nosuch");
    PASS();
}
TH_REG("why", 6, "a kernel that is not there is named in the record", why06)

/* ---- Lowering ---- */

static void why07(void)
{
    const lt_wrec_t *r;

    lt_wclr();
    ins(0x002, 4);
    put(23, 16, 1u);
    put(63, 32, 7u);
    CHEQI(low(), LT_EHOLE);
    CHNE(lt_wn(), 0u);
    r = last();
    CHNE(r, NULL);
    CHEQI(r->code, LT_W_NOMOD);
    CHNE(r->what, NULL);
    CHSTR(r->what, "quad");
    CHEQI(r->a, 0u);
    CHEQI(r->b, 15u);
    CHEQX(r->at, 0x40u);
    PASS();
}
TH_REG("why", 7, "a field the rule does not cover names itself and both values", why07)

static void why08(void)
{
    const lt_wrec_t *r;

    lt_wclr();
    W[0] = 0;
    W[1] = 0;
    put(11, 0, 0x1FFu);
    CHEQI(low(), LT_EHOLE);
    CHNE(lt_wn(), 0u);
    r = lt_wat(0);
    CHNE(r, NULL);
    CHEQI(r->code, LT_W_NODECODE);
    CHEQX(r->a, 0x1FFu);
    PASS();
}
TH_REG("why", 8, "an encoding nothing claims records the opcode it saw", why08)

static void why09(void)
{
    const lt_wrec_t *r;

    lt_wclr();
    ins(0x002, 5);
    put(23, 16, 1u);
    put(75, 72, 15u);
    put(53, 38, 0x30u);
    CHEQI(low(), LT_EHOLE);
    CHNE(lt_wn(), 0u);
    r = lt_wat(0);
    CHNE(r, NULL);
    CHEQI(r->code, LT_W_CBRANGE);
    CHEQX(r->a, 0x30u);
    PASS();
}
TH_REG("why", 9, "a constant bank read below the parameters says where it looked", why09)

/* ---- Saturation and printing ---- */

static void why10(void)
{
    lt_wclr();
    for (uint32_t k = 0; k < LT_MAX_WHY + 4u; k++)
        lt_wput(LT_W_NOTELF, LT_EBAD, NULL, k, k, 0u);

    CHEQI(lt_wn(), LT_MAX_WHY);
    CHEQI(lt_wlost(), 4u);
    CHEQ(lt_wat(LT_MAX_WHY), NULL);
    CHNE(lt_wat(0), NULL);
    CHNE(lt_wat(LT_MAX_WHY - 1u), NULL);
    CHEQI(lt_wat(0)->at, 0u);
    CHEQI(lt_wat(LT_MAX_WHY - 1u)->at, LT_MAX_WHY - 1u);
    PASS();
}
TH_REG("why", 10, "the record fills up and counts what it could not keep", why10)

static void why11(void)
{
    int n;

    lt_wclr();
    n = th_cap(dumpit, NULL, BUF, (int)sizeof BUF);
    CHECK(n > 0);
    CHSUB(BUF, "nothing refused");

    lt_wclr();
    CHEQI(lt_load(&M, IMG, 8u), LT_ETRUNC);
    n = th_cap(dumpit, NULL, BUF, (int)sizeof BUF);
    CHECK(n > 0);
    CHSUB(BUF, "W001");
    CHSUB(BUF, "notelf");
    CHSUB(BUF, "not an ELF64");
    PASS();
}
TH_REG("why", 11, "the dump prints the number, the name and the sentence", why11)
