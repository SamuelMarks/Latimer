/*
 * tgas.c — the AMDGCN assembler.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_gas.h"
#include "lt_why.h"

static uint32_t  W[LT_MAX_GWORD];
static uint32_t  N;
static lt_inst_t I;
static char      T[LT_MAX_GLINE];

static lt_res_t asm1(const char *ln, lt_gtgt_t t)
{
    N = 0u;
    lt_wclr();
    return lt_gasm(W, &N, ln, t);
}

static int refuse(const char *ln, lt_gtgt_t t, uint16_t code)
{
    if (asm1(ln, t) == LT_OK) return 0;
    if (lt_wn() == 0u || lt_wat(0) == NULL) return 0;
    return lt_wat(0)->code == code;
}

static int named(const char *ln, lt_gtgt_t t, const char *what)
{
    if (asm1(ln, t) == LT_OK) return 0;
    if (lt_wn() == 0u || lt_wat(0) == NULL) return 0;
    if (lt_wat(0)->what == NULL) return 0;
    return strcmp(lt_wat(0)->what, what) == 0;
}

static int trip(const uint32_t *w, uint32_t n, lt_gtgt_t t)
{
    uint32_t g[LT_MAX_GWORD];
    uint32_t gn = 0u;

    lt_wclr();
    if (lt_gdec(&I, w, n, t) != LT_OK) return 0;
    if (lt_gapr(T, (uint32_t)sizeof T, &I, t) != LT_OK) return 0;
    if (lt_gasm(g, &gn, T, t) != LT_OK) return 0;
    return gn == n && memcmp(g, w, n * 4u) == 0;
}

/* ---- What the tables say ---- */

static void gas01(void)
{
    CHEQ(lt_ganm("gfx1100"), LT_G_GFX1100);
    CHEQ(lt_ganm("gfx900"),  LT_G_GFX900);
    CHEQ(lt_ganm("gfx42"),   LT_G_UNK);
    CHSTR(lt_gcn_tnm[LT_G_GFX942], "gfx942");
    CHSTR(lt_gcn_osrc, "llvm-mc");
    CHNE(lt_gcn_onmn, 0u);
    PASS();
}
TH_REG("gas", 1, "the target a source file names", gas01)

/* per llvm-mc s_mov_b32 */
static void gas02(void)
{
    char v[32];

    CHEQI(lt_gaov(v, sizeof v, LT_GF_SSRC0, 8u, 106u, LT_G_GFX900), LT_OK);
    CHSTR(v, "vcc_lo");
    CHEQI(lt_gaov(v, sizeof v, LT_GF_SSRC0, 8u, 124u, LT_G_GFX1030), LT_OK);
    CHSTR(v, "m0");
    CHEQI(lt_gaov(v, sizeof v, LT_GF_SSRC0, 8u, 124u, LT_G_GFX1100), LT_OK);
    CHSTR(v, "null");
    CHEQI(lt_gaov(v, sizeof v, LT_GF_SSRC0, 8u, 125u, LT_G_GFX1100), LT_OK);
    CHSTR(v, "m0");
    PASS();
}
TH_REG("gas", 2, "m0 and null swap places at gfx1100", gas02)

/* per llvm-mc s_mov_b32 */
static void gas03(void)
{
    char v[32];

    CHEQI(lt_gaov(v, sizeof v, LT_GF_SSRC0, 8u, 102u, LT_G_GFX900), LT_OK);
    CHSTR(v, "flat_scratch_lo");
    CHEQI(lt_gaov(v, sizeof v, LT_GF_SSRC0, 8u, 102u, LT_G_GFX1030), LT_OK);
    CHSTR(v, "s102");
    CHEQI(lt_gaov(v, sizeof v, LT_GF_SRC0, 9u, 257u, LT_G_GFX1100), LT_OK);
    CHSTR(v, "v1");
    CHEQI(lt_gaov(v, sizeof v, LT_GF_VDST, 8u, 1u, LT_G_GFX1100), LT_OK);
    CHSTR(v, "0x1");
    PASS();
}
TH_REG("gas", 3, "the scalar file runs to 101 before gfx1030", gas03)

/* ---- Encoding ---- */

/* per llvm-mc s_mov_b32 */
static void gas04(void)
{
    CHEQI(asm1("s_mov_b32 sdst=0x0 ssrc0=s1", LT_G_GFX1100), LT_OK);
    CHEQ(N, 1u);
    CHEQX(W[0], 0xBE800001u);
    CHEQI(asm1("s_mov_b32 sdst=0x0 ssrc0=s1", LT_G_GFX1030), LT_OK);
    CHEQX(W[0], 0xBE800301u);
    PASS();
}
TH_REG("gas", 4, "s_mov_b32 is op 0x03 on gfx1030 and 0x00 elsewhere", gas04)

/* per llvm-mc v_mov_b32_e32 */
static void gas05(void)
{
    CHEQI(asm1("v_mov_b32_e32 vdst=0x0 src0=1.0", LT_G_GFX1100), LT_OK);
    CHEQ(N, 1u);
    CHEQX(W[0], 0x7E0002F2u);
    PASS();
}
TH_REG("gas", 5, "an inline float constant costs no extra word", gas05)

/* per llvm-mc s_mov_b32 */
static void gas06(void)
{
    CHEQI(asm1("s_mov_b32 sdst=0x0 ssrc0=literal lit=0x12345678",
               LT_G_GFX1100), LT_OK);
    CHEQ(N, 2u);
    CHEQX(W[0], 0xBE8000FFu);
    CHEQX(W[1], 0x12345678u);
    PASS();
}
TH_REG("gas", 6, "the literal escape takes the word after it", gas06)

/* ---- Refusals ---- */

static void gas07(void)
{
    CHECK(refuse("s_not_a_thing sdst=0x0 ssrc0=s1", LT_G_GFX1100,
                 LT_W_NOMNEM));
    CHECK(named("s_not_a_thing sdst=0x0 ssrc0=s1", LT_G_GFX1100,
                "s_not_a_thing"));
    PASS();
}
TH_REG("gas", 7, "a mnemonic nothing names is refused by name", gas07)

static void gas08(void)
{
    CHEQI(asm1("s_cbranch_g_fork sdst=0x0 ssrc0=s1 ssrc1=s2", LT_G_GFX942),
          LT_OK);
    CHECK(refuse("s_cbranch_g_fork sdst=0x0 ssrc0=s1 ssrc1=s2", LT_G_GFX1100,
                 LT_W_NOMNEM));
    PASS();
}
TH_REG("gas", 8, "an instruction another target has is still refused", gas08)

static void gas09(void)
{
    CHECK(refuse("s_mov_b32 sdst=0x0", LT_G_GFX1100, LT_W_BADSYN));
    CHECK(named("s_mov_b32 sdst=0x0", LT_G_GFX1100, "ssrc0"));
    CHECK(refuse("s_mov_b32 sdst=0x0 ssrc0=s1 nonesuch=0x1", LT_G_GFX1100,
                 LT_W_NOFIELD));
    PASS();
}
TH_REG("gas", 9, "a field left out and a field made up are both refused",
       gas09)

static void gas10(void)
{
    CHECK(refuse("s_mov_b32 sdst=0x800 ssrc0=s1", LT_G_GFX1100, LT_W_FLDWIDE));
    CHECK(named("s_mov_b32 sdst=0x800 ssrc0=s1", LT_G_GFX1100, "sdst"));
    CHECK(refuse("s_mov_b32 sdst=0x0 ssrc0=s120", LT_G_GFX1100, LT_W_BADSYN));
    PASS();
}
TH_REG("gas", 10, "a value the field cannot hold is refused by name", gas10)

static void gas11(void)
{
    CHECK(refuse("s_mov_b32 sdst=0x0 ssrc0=literal", LT_G_GFX1100,
                 LT_W_BADSYN));
    CHECK(refuse("s_mov_b32 sdst=0x0 ssrc0=s1 lit=0x1", LT_G_GFX1100,
                 LT_W_BADSYN));
    PASS();
}
TH_REG("gas", 11, "a literal is stated when the operand takes one and not "
                  "otherwise", gas11)

static void gas12(void)
{
    CHECK(refuse("v_nop", LT_G_GFX1100, LT_W_BADSYN));
    CHEQI(asm1("v_nop@vop1 vdst=0x0 src0=s0", LT_G_GFX1100), LT_OK);
    CHEQ(N, 1u);
    CHEQI(asm1("v_nop@vop3 neg=0x0 omod=0x0 src2=s0 src1=s0 src0=s0 "
               "clamp=0x0 opsel=0x0 abs=0x0 vdst=0x0", LT_G_GFX1100), LT_OK);
    CHEQ(N, 2u);
    PASS();
}
TH_REG("gas", 12, "a mnemonic two formats claim needs the format saying so",
       gas12)

/* ---- Round trip ---- */

static void gas13(void)
{
    static const uint32_t vop3[2] = { 0xD5010000u, 0x00020101u };
    static const uint32_t sopp[1] = { 0xBFB00000u };
    static const uint32_t glob[2] = { 0xDC6A0000u, 0x00000001u };

    CHECK(trip(vop3, 2u, LT_G_GFX1100));
    CHECK(trip(sopp, 1u, LT_G_GFX1100));
    CHECK(trip(glob, 2u, LT_G_GFX1100));
    PASS();
}
TH_REG("gas", 13, "print and parse are inverses over three formats", gas13)

/* per llvm-mc global_atomic_add */
static void gas14(void)
{
    static const uint32_t a[2] = { 0xDF098000u, 0x00000001u };

    CHECK(trip(a, 2u, LT_G_GFX942));
    CHEQI(lt_gdec(&I, a, 2u, LT_G_GFX942), LT_OK);
    CHEQ(I.f[LT_GF_SC1], 1u);
    CHEQI(lt_gdec(&I, a, 2u, LT_G_GFX90A), LT_OK);
    CHEQ(I.f[LT_GF_SCC], 1u);
    PASS();
}
TH_REG("gas", 14, "bit 25 of a CDNA global atomic is a field, not a hole",
       gas14)

/* ---- The escape a probe owns ---- */

static void gas15(void)
{
    char      ln[LT_MAX_GLINE];
    lt_gbit_t b[LT_MAX_GBIT];
    uint32_t  nb;

    CHECK(refuse("s_nop simm=0x0 bits 25=1", LT_G_GFX1100, LT_W_BADSYN));

    strcpy(ln, "s_nop simm=0x0 bits 25=1");
    nb = lt_gastr(ln, b, LT_MAX_GBIT);
    CHEQ(nb, 1u);
    CHEQ(b[0].hi, 25u);
    CHEQ(b[0].lo, 25u);
    CHEQI(asm1(ln, LT_G_GFX1100), LT_OK);
    CHEQX(W[0], 0xBF800000u);
    lt_gaput(W, N, b, nb);
    CHEQX(W[0], 0xBF800000u | (1u << 25));
    PASS();
}
TH_REG("gas", 15, "the raw bit escape is the rig's and not the assembler's",
       gas15)
