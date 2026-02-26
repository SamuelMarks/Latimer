/*
 * tsfpu.c — the Tensix SFPU back end, and the round trip through the guest.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_sfpu.h"
#include "lt_ttx.h"
#include "lt_tdev.h"
#include "lt_x86.h"
#include "lt_why.h"
#include <string.h>

static lt_blk_t   B;
static lt_blk_t   OB;
static lt_vmap_t  VM;
static lt_umod_t  U;
static lt_tinst_t I;

/* ---- Building ---- */

static int32_t kon(lt_blk_t *b, int64_t v, lt_itype_t t)
{
    int32_t d = lt_bval(b);

    if (lt_bemit(b, LT_IR_CONST, t, &d, 1u, v, 0u) != LT_OK) return LT_V_NONE;
    return d;
}

static int32_t un(lt_blk_t *b, uint32_t op, lt_itype_t t, int32_t s)
{
    int32_t a[2];

    a[0] = lt_bval(b);
    a[1] = s;
    if (lt_bemit(b, op, t, a, 2u, 0, 0u) != LT_OK) return LT_V_NONE;
    return a[0];
}

static int32_t bin(lt_blk_t *b, uint32_t op, lt_itype_t t, int32_t p, int32_t q)
{
    int32_t a[3];

    a[0] = lt_bval(b);
    a[1] = p;
    a[2] = q;
    if (lt_bemit(b, op, t, a, 3u, 0, 0u) != LT_OK) return LT_V_NONE;
    return a[0];
}

static int32_t cmp(lt_blk_t *b, lt_itype_t t, int32_t p, int32_t q, lt_icmp_t m)
{
    int32_t a[3];

    a[0] = lt_bval(b);
    a[1] = p;
    a[2] = q;
    if (lt_bemit(b, LT_IR_CMP, t, a, 3u, (int64_t)m, 0u) != LT_OK) return LT_V_NONE;
    return a[0];
}

static void sink(lt_blk_t *b, uint32_t op, lt_itype_t t, int32_t p)
{
    int32_t a[1];

    a[0] = p;
    (void)lt_bemit(b, op, t, a, (p == LT_V_NONE) ? 0u : 1u, 0, 0u);
}

static uint32_t f2b(float f)
{
    union { float f; uint32_t u; } c;

    c.f = f;
    return c.u;
}

/* ---- Decoding what came out ---- */

static int at(const lt_umod_t *u, uint32_t k, lt_tarch_t a, const char *mn)
{
    if (k >= u->n) return 0;
    if (lt_tdec(&I, u->code[k], a) != LT_OK) return 0;
    return I.mnem != NULL && strcmp(I.mnem, mn) == 0;
}

static uint32_t fld(const char *n)
{
    for (uint32_t k = 0; k < I.nf; k++)
        if (strcmp(I.fnm[k], n) == 0) return I.fv[k];
    return 0xFFFFFFFFu;
}

static lt_res_t relow(lt_tarch_t a)
{
    lt_tlw_t g;

    lt_bini(&OB);
    lt_vini(&VM);
    lt_tlini(&g, &OB, &VM, a);
    for (uint32_t i = 0; i < U.n; i++) {
        if (lt_tdec(&I, U.code[i], a) != LT_OK) return LT_EBAD;
        if (lt_tlem(&g, &I, i) != LT_OK) return LT_EHOLE;
    }
    return LT_OK;
}

/* ---- One lane of it ---- */

static uint32_t alu(uint32_t op, uint32_t p, uint32_t q, uint32_t r, int *ok)
{
    union { float f; uint32_t u; } x, y, z;

    x.u = p; y.u = q; z.u = r;
    switch (op) {
    case (uint8_t)LT_IR_MOV:  return p;
    case (uint8_t)LT_IR_BNOT: return ~p;
    case (uint8_t)LT_IR_BAND: return p & q;
    case (uint8_t)LT_IR_BOR:  return p | q;
    case (uint8_t)LT_IR_BXOR: return p ^ q;
    case (uint8_t)LT_IR_BSHL: return (q >= 32u) ? 0u : (p << q);
    case (uint8_t)LT_IR_BSHR: return (q >= 32u) ? 0u : (p >> q);
    case (uint8_t)LT_IR_BSAR: return (uint32_t)((int32_t)p >> ((q >= 32u) ? 31u : q));
    case (uint8_t)LT_IR_BCLZ: {
        uint32_t c = 0u;
        while (c < 32u && (p & (0x80000000u >> c)) == 0u) c++;
        return c;
    }
    case (uint8_t)LT_IR_IADD: return p + q;
    case (uint8_t)LT_IR_ISUB: return p - q;
    case (uint8_t)LT_IR_INEG: return (uint32_t)(-(int32_t)p);
    case (uint8_t)LT_IR_IMAX: return ((int32_t)p > (int32_t)q) ? p : q;
    case (uint8_t)LT_IR_FNEG: x.f = -x.f; return x.u;
    case (uint8_t)LT_IR_FABS: x.f = (x.f < 0.0f) ? -x.f : x.f; return x.u;
    case (uint8_t)LT_IR_FADD: x.f = x.f + y.f; return x.u;
    case (uint8_t)LT_IR_FMUL: x.f = x.f * y.f; return x.u;
    case (uint8_t)LT_IR_FMA:  x.f = x.f * y.f + z.f; return x.u;
    case (uint8_t)LT_IR_FRCP: x.f = 1.0f / x.f; return x.u;
    default: *ok = 0; return 0u;
    }
}

static uint32_t how(uint32_t p, uint32_t q, int64_t m)
{
    if (m == (int64_t)LT_CM_LT) return ((int32_t)p <  (int32_t)q) ? 1u : 0u;
    if (m == (int64_t)LT_CM_GE) return ((int32_t)p >= (int32_t)q) ? 1u : 0u;
    if (m == (int64_t)LT_CM_EQ) return (p == q) ? 1u : 0u;
    return (p != q) ? 1u : 0u;
}

static int run(const lt_blk_t *b, uint32_t *v)
{
    uint32_t stk[LT_MAX_UDEP];
    uint32_t on = 1u, sp = 0u;
    int ok = 1;

    memset(v, 0, sizeof (uint32_t) * LT_MAX_BVAL);
    for (uint32_t i = 0; i < b->nins; i++) {
        const lt_bin_t *n = &b->ins[i];
        uint32_t r;

        if (n->op == (uint8_t)LT_IR_PUSHEXEC) {
            if (sp >= LT_MAX_UDEP) return 0;
            stk[sp++] = on;
            continue;
        }
        if (n->op == (uint8_t)LT_IR_POPEXEC) {
            if (sp == 0u) return 0;
            on = stk[--sp];
            continue;
        }
        if (n->op == (uint8_t)LT_IR_ANDEXEC) {
            on = (on != 0u && v[n->a[0]] != 0u) ? 1u : 0u;
            continue;
        }
        if (n->op == (uint8_t)LT_IR_NOP) continue;
        if (n->op == (uint8_t)LT_IR_CONST) r = (uint32_t)n->imm;
        else if (n->op == (uint8_t)LT_IR_CMP)
            r = how(v[n->a[1]], v[n->a[2]], n->imm);
        else
            r = alu(n->op, v[n->a[1]],
                    (n->na > 2u) ? v[n->a[2]] : 0u,
                    (n->na > 3u) ? v[n->a[3]] : 0u, &ok);
        if (!ok) return 0;
        if (on != 0u) v[n->a[0]] = r;
    }
    return 1;
}

/* ---- The round trip ---- */

static uint32_t VA[LT_MAX_BVAL];
static uint32_t VB[LT_MAX_BVAL];

static void trip(lt_tarch_t a, int32_t res)
{
    char nm[4];
    int32_t r, o;

    lt_wclr();
    lt_uini(&U, a);
    CHEQI(lt_uemit(&U, &B), LT_OK);
    CHECK(U.n > 0u);
    r = U.home[res];
    CHECK(r >= 0);
    CHEQI(relow(a), LT_OK);
    nm[0] = 'l';
    nm[1] = (char)('0' + r);
    nm[2] = '\0';
    o = lt_vget(&VM, &OB, nm, 2u);
    CHECK(o >= 0);
    CHECK(run(&B, VA));
    CHECK(run(&OB, VB));
    CHEQX(VB[o], VA[res]);
}

/* ---- Tests ---- */

static void sfp01(void)
{
    int32_t p, q, d;

    lt_bini(&B);
    p = kon(&B, 0x1234, LT_IT_B32);
    q = kon(&B, 0x00FF, LT_IT_B32);
    d = bin(&B, LT_IR_BAND, LT_IT_B32, p, q);
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_OK);
    CHEQI(U.n, 3u);
    CHECK(at(&U, 0u, LT_T_BLACKHOLE, "SFPLOADI"));
    CHEQX(fld("imm16"), 0x1234u);
    CHEQX(fld("instr_mod0"), 2u);
    CHEQX(fld("lreg_ind"), 0u);
    CHECK(at(&U, 1u, LT_T_BLACKHOLE, "SFPLOADI"));
    CHEQX(fld("imm16"), 0x00FFu);
    CHEQX(fld("lreg_ind"), 1u);
    CHECK(at(&U, 2u, LT_T_BLACKHOLE, "SFPAND"));
    CHEQX(fld("lreg_dest"), 0u);
    CHEQX(fld("lreg_c"), 1u);
    CHEQX(fld("instr_mod1"), 0u);
    CHEQX(fld("imm12_math"), 0u);
    CHEQX((uint32_t)d, 2u);

    lt_bini(&B);
    p = kon(&B, 0x1234, LT_IT_B32);
    q = kon(&B, 0x00FF, LT_IT_B32);
    d = bin(&B, LT_IR_BOR, LT_IT_B32, p, q);
    (void)bin(&B, LT_IR_BXOR, LT_IT_B32, p, d);
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_OK);
    CHEQI(U.n, 5u);
    CHECK(at(&U, 2u, LT_T_BLACKHOLE, "SFPMOV"));
    CHEQX(fld("lreg_c"), 0u);
    CHEQX(fld("lreg_dest"), 2u);
    CHECK(at(&U, 3u, LT_T_BLACKHOLE, "SFPOR"));
    CHEQX(fld("lreg_dest"), 2u);
    CHEQX(fld("lreg_c"), 1u);
    PASS();
}
TH_REG("sfp", 1, "every word decodes back through the spec tables", sfp01)

static void sfp02(void)
{
    int32_t v[9];

    lt_bini(&B);
    for (uint32_t i = 0; i < 9u; i++) v[i] = kon(&B, (int64_t)i + 1, LT_IT_U32);
    for (uint32_t i = 1; i < 9u; i++) (void)bin(&B, LT_IR_IADD, LT_IT_U32, v[0], v[i]);
    lt_wclr();
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_EHOLE);
    CHECK(lt_wn() > 0u);
    CHSTR(lt_wname(lt_wat(0)->code), "nohreg");
    PASS();
}
TH_REG("sfp", 2, "nine live values and nowhere to spill", sfp02)

static void sfp03(void)
{
    int32_t p;

    lt_bini(&B);
    p = kon(&B, 4, LT_IT_U32);
    (void)p;
    sink(&B, LT_IR_BAR, LT_IT_NONE, LT_V_NONE);
    lt_wclr();
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_EHOLE);
    CHSTR(lt_wname(lt_wat(0)->code), "noop");

    lt_bini(&B);
    p = kon(&B, 4, LT_IT_U32);
    (void)bin(&B, LT_IR_IMUL, LT_IT_U32, p, p);
    lt_wclr();
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_EHOLE);
    CHSTR(lt_wname(lt_wat(0)->code), "noop");
    PASS();
}
TH_REG("sfp", 3, "the sfpu has no memory, no branch and no multiply", sfp03)

static void sfp04(void)
{
    int32_t p, z, t;

    lt_bini(&B);
    p = kon(&B, 7, LT_IT_I32);
    z = kon(&B, 0, LT_IT_I32);
    sink(&B, LT_IR_PUSHEXEC, LT_IT_NONE, LT_V_NONE);
    t = cmp(&B, LT_IT_I32, p, z, LT_CM_LT);
    sink(&B, LT_IR_ANDEXEC, LT_IT_PRED, t);
    sink(&B, LT_IR_POPEXEC, LT_IT_NONE, LT_V_NONE);
    lt_uini(&U, LT_T_WORMHOLE);
    CHEQI(lt_uemit(&U, &B), LT_OK);
    CHEQI(U.n, 4u);
    CHECK(at(&U, 0u, LT_T_WORMHOLE, "SFPLOADI"));
    CHEQX(fld("imm16"), 7u);
    CHECK(at(&U, 1u, LT_T_WORMHOLE, "SFPPUSHC"));
    CHEQX(fld("instr_mod1"), 0u);
    CHECK(at(&U, 2u, LT_T_WORMHOLE, "SFPSETCC"));
    CHEQX(fld("instr_mod1"), 0u);
    CHEQX(fld("lreg_c"), 0u);
    CHEQX(fld("lreg_dest"), 0u);
    CHECK(at(&U, 3u, LT_T_WORMHOLE, "SFPPOPC"));
    CHEQX(fld("instr_mod1"), 0u);
    CHEQX((uint32_t)z, 1u);
    PASS();
}
TH_REG("sfp", 4, "a compare against zero is the lane mask itself", sfp04)

static void sfp31(void)
{
    int32_t p, z, t;

    lt_bini(&B);
    p = kon(&B, 7, LT_IT_I32);
    z = kon(&B, 0, LT_IT_I32);
    t = cmp(&B, LT_IT_I32, p, z, LT_CM_LT);
    sink(&B, LT_IR_ANDEXEC, LT_IT_PRED, t);
    sink(&B, LT_IR_ALLEXEC, LT_IT_NONE, LT_V_NONE);
    lt_uini(&U, LT_T_WORMHOLE);
    CHEQI(lt_uemit(&U, &B), LT_OK);
    CHECK(at(&U, U.n - 1u, LT_T_WORMHOLE, "SFPENCC"));
    CHEQX(fld("instr_mod1"), 10u);
    CHEQX(fld("imm12_math"), 3u);
    CHEQX((uint32_t)z, 1u);
    PASS();
}
TH_REG("sfp", 31, "allexec is the one instruction that turns a lane back on",
       sfp31)

static void sfp05(void)
{
    static const lt_icmp_t M[4] = { LT_CM_LT, LT_CM_NE, LT_CM_GE, LT_CM_EQ };
    static const uint32_t  W[4] = { 0u, 2u, 4u, 6u };
    int32_t p, z, t;

    for (uint32_t k = 0; k < 4u; k++) {
        lt_bini(&B);
        p = kon(&B, 7, LT_IT_I32);
        z = kon(&B, 0, LT_IT_I32);
        t = cmp(&B, LT_IT_I32, p, z, M[k]);
        sink(&B, LT_IR_ANDEXEC, LT_IT_PRED, t);
        lt_uini(&U, LT_T_BLACKHOLE);
        CHEQI(lt_uemit(&U, &B), LT_OK);
        CHEQI(U.n, 2u);
        CHECK(at(&U, 1u, LT_T_BLACKHOLE, "SFPSETCC"));
        CHEQX(fld("instr_mod1"), W[k]);
        CHEQX((uint32_t)z, 1u);
    }
    PASS();
}
TH_REG("sfp", 5, "each comparison mode picks its own modifier", sfp05)

static void sfp06(void)
{
    lt_bini(&B);
    (void)kon(&B, 0x1234, LT_IT_U32);
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_OK);
    CHEQI(U.n, 1u);
    CHECK(at(&U, 0u, LT_T_BLACKHOLE, "SFPLOADI"));
    CHEQX(fld("instr_mod0"), 2u);

    lt_bini(&B);
    (void)kon(&B, -3, LT_IT_I32);
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_OK);
    CHEQI(U.n, 1u);
    CHECK(at(&U, 0u, LT_T_BLACKHOLE, "SFPLOADI"));
    CHEQX(fld("instr_mod0"), 4u);
    CHEQX(fld("imm16"), 0xFFFDu);

    lt_bini(&B);
    (void)kon(&B, (int64_t)f2b(3.5f), LT_IT_F32);
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_OK);
    CHEQI(U.n, 2u);
    CHECK(at(&U, 0u, LT_T_BLACKHOLE, "SFPLOADI"));
    CHEQX(fld("instr_mod0"), 0u);
    CHEQX(fld("imm16"), 0x4060u);
    CHECK(at(&U, 1u, LT_T_BLACKHOLE, "SFPLOADI"));
    CHEQX(fld("instr_mod0"), 10u);
    CHEQX(fld("imm16"), 0x0000u);
    PASS();
}
TH_REG("sfp", 6, "sixteen bits, sign extended, or a pair", sfp06)

static void sfp07(void)
{
    int32_t p;

    lt_bini(&B);
    p = kon(&B, (int64_t)f2b(2.0f), LT_IT_F32);
    (void)un(&B, LT_IR_FRCP, LT_IT_F32, p);
    lt_wclr();
    lt_uini(&U, LT_T_WORMHOLE);
    CHEQI(lt_uemit(&U, &B), LT_EHOLE);
    CHSTR(lt_wname(lt_wat(0)->code), "noop");
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_OK);
    CHECK(at(&U, U.n - 1u, LT_T_BLACKHOLE, "SFPARECIP"));
    PASS();
}
TH_REG("sfp", 7, "wormhole never had a reciprocal", sfp07)

static void sfp08(void)
{
    static uint32_t one[LT_MAX_UINS];
    uint32_t n;
    int32_t p, q;

    lt_bini(&B);
    p = kon(&B, (int64_t)f2b(1.5f), LT_IT_F32);
    q = kon(&B, (int64_t)f2b(2.5f), LT_IT_F32);
    (void)bin(&B, LT_IR_FADD, LT_IT_F32, p, q);
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_OK);
    n = U.n;
    memcpy(one, U.code, sizeof (uint32_t) * n);
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_OK);
    CHEQI(U.n, n);
    CHECK(memcmp(one, U.code, sizeof (uint32_t) * n) == 0);
    PASS();
}
TH_REG("sfp", 8, "the same block emits the same words twice", sfp08)

static void sfp09(void)
{
    int32_t p, q, r, d;

    lt_bini(&B);
    p = kon(&B, 0x0000BEEF, LT_IT_U32);
    q = kon(&B, 0x00001234, LT_IT_U32);
    r = bin(&B, LT_IR_IADD, LT_IT_U32, p, q);
    d = bin(&B, LT_IR_ISUB, LT_IT_U32, r, q);
    trip(LT_T_WORMHOLE, d);
    trip(LT_T_BLACKHOLE, d);
    PASS();
}
TH_REG("sfp", 9, "integer: emit, decode, lower, and answer the same", sfp09)

static void sfp10(void)
{
    int32_t p, q, r, s, d;

    lt_bini(&B);
    p = kon(&B, 0x0F0F0F0F, LT_IT_B32);
    q = kon(&B, 0x00FF00FF, LT_IT_B32);
    r = bin(&B, LT_IR_BXOR, LT_IT_B32, p, q);
    s = un(&B, LT_IR_BNOT, LT_IT_B32, r);
    d = un(&B, LT_IR_BCLZ, LT_IT_B32, s);
    trip(LT_T_WORMHOLE, d);
    trip(LT_T_BLACKHOLE, d);
    PASS();
}
TH_REG("sfp", 10, "bitwise: emit, decode, lower, and answer the same", sfp10)

static void sfp11(void)
{
    int32_t p, q, r, s, d;
    int32_t a[4];

    lt_bini(&B);
    p = kon(&B, (int64_t)f2b(1.5f), LT_IT_F32);
    q = kon(&B, (int64_t)f2b(2.5f), LT_IT_F32);
    r = bin(&B, LT_IR_FADD, LT_IT_F32, p, q);
    s = bin(&B, LT_IR_FMUL, LT_IT_F32, r, q);
    a[0] = lt_bval(&B);
    a[1] = s;
    a[2] = q;
    a[3] = p;
    CHEQI(lt_bemit(&B, LT_IR_FMA, LT_IT_F32, a, 4u, 0, 0u), LT_OK);
    d = un(&B, LT_IR_FNEG, LT_IT_F32, a[0]);
    trip(LT_T_WORMHOLE, d);
    trip(LT_T_BLACKHOLE, d);
    PASS();
}
TH_REG("sfp", 11, "float: emit, decode, lower, and answer the same", sfp11)

static void kept(int64_t x, uint32_t want)
{
    int32_t p, z, t, q, d;
    int32_t a[2];

    lt_bini(&B);
    q = kon(&B, 11, LT_IT_I32);
    d = un(&B, LT_IR_MOV, LT_IT_I32, q);
    p = kon(&B, x, LT_IT_I32);
    z = kon(&B, 0, LT_IT_I32);
    sink(&B, LT_IR_PUSHEXEC, LT_IT_NONE, LT_V_NONE);
    t = cmp(&B, LT_IT_I32, p, z, LT_CM_LT);
    sink(&B, LT_IR_ANDEXEC, LT_IT_PRED, t);
    a[0] = d;
    a[1] = p;
    CHEQI(lt_bemit(&B, LT_IR_MOV, LT_IT_I32, a, 2u, 0, 0u), LT_OK);
    sink(&B, LT_IR_POPEXEC, LT_IT_NONE, LT_V_NONE);
    trip(LT_T_WORMHOLE, d);
    CHEQX(VA[d], want);
    trip(LT_T_BLACKHOLE, d);
    CHEQX(VA[d], want);
}

static void sfp12(void)
{
    kept(-5, 0xFFFFFFFBu);
    kept(5, 11u);
    PASS();
}
TH_REG("sfp", 12, "the lane mask survives the round trip", sfp12)

static void sfp13(void)
{
    lt_bini(&B);
    sink(&B, LT_IR_POPEXEC, LT_IT_NONE, LT_V_NONE);
    lt_wclr();
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_EHOLE);
    CHSTR(lt_wname(lt_wat(0)->code), "execbal");

    lt_bini(&B);
    sink(&B, LT_IR_PUSHEXEC, LT_IT_NONE, LT_V_NONE);
    lt_wclr();
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_EHOLE);
    CHSTR(lt_wname(lt_wat(0)->code), "execbal");
    PASS();
}
TH_REG("sfp", 13, "a push without its pop does not translate", sfp13)

static void sfp23(void)
{
    int32_t p, z, t;

    lt_bini(&B);
    p = kon(&B, 7, LT_IT_I32);
    z = kon(&B, 0, LT_IT_I32);
    sink(&B, LT_IR_PUSHEXEC, LT_IT_NONE, LT_V_NONE);
    t = cmp(&B, LT_IT_I32, p, z, LT_CM_LT);
    sink(&B, LT_IR_ANDEXEC, LT_IT_PRED, t);
    sink(&B, LT_IR_ELSEEXEC, LT_IT_NONE, LT_V_NONE);
    sink(&B, LT_IR_POPEXEC, LT_IT_NONE, LT_V_NONE);
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_OK);
    CHEQI(U.n, 5u);
    CHECK(at(&U, 3u, LT_T_BLACKHOLE, "SFPCOMPC"));
    CHEQX(fld("instr_mod1"), 0u);
    CHECK(at(&U, 4u, LT_T_BLACKHOLE, "SFPPOPC"));

    lt_bini(&B);
    sink(&B, LT_IR_ELSEEXEC, LT_IT_NONE, LT_V_NONE);
    lt_wclr();
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_EHOLE);
    CHSTR(lt_wname(lt_wat(0)->code), "execbal");
    (void)z;
    PASS();
}
TH_REG("sfp", 23, "the else arm is SFPCOMPC, and it needs something pushed",
       sfp23)

/* ---- Dst ---- */

static lt_tlw_t   G;
static lt_lnch_t  LN;
static lt_xmod_t  X;

#if defined(__x86_64__) || defined(_M_X64)
#define GO(r) CHEQI((r), LT_OK)
#else
#define GO(r) do { lt_res_t _r = (r);     if (_r == LT_EISA) SKIP("not an x86-64 host");     CHEQI(_r, LT_OK); } while (0)
#endif

#define OP(o, x)   (((uint32_t)(o) << 24) | (uint32_t)(x))
#define O_LOADI(r, m, i)     OP(0x71u, ((r) << 20) | ((m) << 16) | (i))
#define O_LOAD(r, m, a, i)   OP(0x70u, ((r) << 20) | ((m) << 16) | ((a) << 13) | (i))
#define O_STORE(r, m, a, i)  OP(0x72u, ((r) << 20) | ((m) << 16) | ((a) << 13) | (i))
#define O_SETC16(g, v)       OP(0xB2u, ((g) << 16) | (v))
#define O_SETRWC(d, b)       OP(0x37u, ((d) << 14) | (b))
#define O_WRCFG(g, w, c)     OP(0xB0u, ((g) << 16) | ((w) << 15) | (c))

static const uint32_t OUT[] = {
    LT_TS_DSTBASE, LT_TS_SPBASE, LT_TS_RWCSP, LT_TS_REMAP, LT_TS_SWZL32,
    LT_TS_BLKRD, LT_TS_BLKWR, LT_TS_RDCOLX, LT_TS_WRCOLX, LT_TS_DESTIDX,
    LT_TS_FP32EN, LT_TS_SRCBOVR, LT_TS_SRCBVAL, LT_TS_SRCB1,
    LT_TS_SFPFMTE, LT_TS_SFPFMTB, LT_TS_SPINCR, LT_TS_STATEID
};

static void dev(lt_tarch_t a)
{
    lt_tdini(a);
    for (uint32_t k = 0; k < sizeof OUT / sizeof OUT[0]; k++)
        (void)lt_tdset(0u, OUT[k], 0u);
}

static void inn(int full)
{
    (void)lt_tdcfg(&G.cfg, 0u);
    if (!full) return;
    (void)lt_tcset(&G.cfg, LT_TS_DSTOFF, 0u);
    (void)lt_tcset(&G.cfg, LT_TS_RWCDST, 0u);
    (void)lt_tcset(&G.cfg, LT_TS_RWCDCR, 0u);
    (void)lt_tcset(&G.cfg, LT_TS_AMOD0, 0u);
    (void)lt_tcset(&G.cfg, LT_TS_BIAS0, 0u);
    (void)lt_tcset(&G.cfg, LT_TS_AMOD3, 0u);
    (void)lt_tcset(&G.cfg, LT_TS_BIAS3, 0u);
    (void)lt_tcset(&G.cfg, LT_TS_RWCXB, 0u);
    (void)lt_tcset(&G.cfg, LT_TS_AMODSET, 0u);
}

static lt_res_t feed(lt_tarch_t a, const uint32_t *w, uint32_t n, int seed)
{
    lt_res_t r = LT_OK;

    lt_bini(&B);
    lt_vini(&VM);
    lt_tlini(&G, &B, &VM, a);
    if (seed) inn(seed - 1);
    for (uint32_t k = 0; k < n && r == LT_OK; k++) {
        if (lt_tdec(&I, w[k], a) != LT_OK) return LT_EBAD;
        r = lt_tlem(&G, &I, k);
    }
    return r;
}

static void sfp14(void)
{
    static const uint32_t W[] = { O_LOAD(0u, 4u, 0u, 0u) };

    dev(LT_T_BLACKHOLE);
    lt_wclr();
    CHEQI(feed(LT_T_BLACKHOLE, W, 1u, 0), LT_EHOLE);
    CHSTR(lt_wname(lt_wat(0)->code), "nostate");
    PASS();
}
TH_REG("sfp", 14, "Dst refuses while the configuration is unseen", sfp14)

static void sfp15(void)
{
    static const uint32_t W[] = {
        O_SETC16(1u, 8u), O_SETC16(31u, 0u), O_SETC16(50u, 0u),
        O_SETRWC(4u, 4u), O_LOAD(1u, 4u, 3u, 4u)
    };
    lt_tcfg_t c;

    dev(LT_T_BLACKHOLE);
    lt_wclr();
    CHEQI(lt_tdcfg(&c, 0u), LT_OK);
    CHEQI(lt_tcgot(&c, LT_TS_DSTOFF), 0);
    CHEQI(feed(LT_T_BLACKHOLE, W, 5u, 1), LT_OK);
    CHEQI(lt_tcgot(&G.cfg, LT_TS_DSTOFF), 1);
    CHEQI(lt_tcval(&G.cfg, LT_TS_DSTOFF), 8);
    CHEQI(lt_tcval(&G.cfg, LT_TS_RWCDST), 4);
    PASS();
}
TH_REG("sfp", 15, "a kernel that sets its own Dst base can address it", sfp15)

static void sfp16(void)
{
    static const uint32_t W[] = { O_WRCFG(0u, 0u, 6u), O_LOAD(0u, 4u, 0u, 0u) };

    dev(LT_T_BLACKHOLE);
    lt_wclr();
    CHEQI(feed(LT_T_BLACKHOLE, W, 2u, 2), LT_EHOLE);
    CHSTR(lt_wname(lt_wat(0)->code), "nostate");
    CHSTR(lt_wat(0)->what, "dstbase");
    PASS();
}
TH_REG("sfp", 16, "a config write we cannot follow puts Dst back out of reach", sfp16)

static void sfp17(void)
{
    static const uint32_t W[] = {
        O_LOADI(0u, 0u, 0x89ABu), O_LOADI(0u, 10u, 0xCDEFu),
        O_STORE(0u, 4u, 0u, 0u),
        O_LOADI(0u, 2u, 0u),
        O_LOAD(0u, 4u, 0u, 0u)
    };
    uint16_t *d;
    int32_t   v;

    dev(LT_T_BLACKHOLE);
    CHEQI(feed(LT_T_BLACKHOLE, W, 5u, 2), LT_OK);
    sink(&B, LT_IR_EXIT, LT_IT_NONE, LT_V_NONE);
    v = lt_vget(&VM, &B, "l0", 2u);
    CHNE(v, LT_V_NONE);
    lt_xini(&X);
    CHEQI(lt_xemit(&X, &B), LT_OK);
    memset(&LN, 0, sizeof LN);
    LN.lsz[0] = 1u; LN.lsz[1] = 1u; LN.lsz[2] = 1u;
    LN.gsz[0] = 1u; LN.gsz[1] = 1u; LN.gsz[2] = 1u;
    lt_tdzro();
    CHEQI(lt_tdbnd(&LN), LT_OK);
    GO(lt_xrun(&X, &LN));
    d = lt_tddst();
    CHEQX(d[0], 0xAB13u);
    CHEQX(d[8 * LT_T_DCOL], 0xCDEFu);
    CHEQX(lt_xval(&X, &LN, v) & 0xFFFFFFFFu, 0x89ABCDEFu);
    PASS();
}
TH_REG("sfp", 17, "a store and a load come back through Dst", sfp17)

static void sfp18(void)
{
    lt_uwin_t w;
    int32_t   k[9];
    int32_t   s;

    lt_bini(&B);
    for (uint32_t i = 0; i < 9u; i++) k[i] = kon(&B, (int64_t)i + 1, LT_IT_U32);
    s = k[0];
    for (uint32_t i = 1; i < 9u; i++) s = bin(&B, LT_IR_IADD, LT_IT_U32, s, k[i]);
    (void)s;

    lt_wclr();
    lt_uini(&U, LT_T_WORMHOLE);
    CHEQI(lt_uemit(&U, &B), LT_EHOLE);
    CHSTR(lt_wname(lt_wat(0)->code), "nohreg");

    w.imm = 0x100u; w.n = 8u; w.amod = 0u; w.zinc = 0u;
    lt_wclr();
    lt_uini(&U, LT_T_WORMHOLE);
    CHEQI(lt_uspil(&U, &w), LT_OK);
    CHEQI(lt_uemit(&U, &B), LT_OK);
    CHECK(U.nspill > 0u);
    CHEQI(at(&U, 0u, LT_T_WORMHOLE, "SFPLOADI"), 1);

    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uspil(&U, &w), LT_EHOLE);
    w.zinc = 1u;
    CHEQI(lt_uspil(&U, &w), LT_OK);
    CHEQI(lt_uemit(&U, &B), LT_OK);
    PASS();
}
TH_REG("sfp", 18, "a ninth live value spills to Dst when the host offers room", sfp18)

#define W_LOAD(r, m, a, i)  OP(0x70u, ((r) << 20) | ((m) << 16) | ((a) << 14) | (i))

static void sfp19(void)
{
    static const uint32_t W[] = {
        O_SETC16(1u, 0u), O_SETC16(2u, 0u), O_SETC16(26u, 0u),
        O_SETC16(51u, 0u), O_SETRWC(2u, 4u), W_LOAD(0u, 2u, 3u, 0u)
    };

    lt_tdini(LT_T_WORMHOLE);
    for (uint32_t k = 0; k < sizeof OUT / sizeof OUT[0]; k++)
        (void)lt_tdset(0u, OUT[k], 0u);
    (void)lt_tdset(0u, LT_TS_RWCXB, 0u);
    lt_wclr();
    CHEQI(feed(LT_T_WORMHOLE, W, 6u, 2), LT_OK);
    CHEQI(lt_tcval(&G.cfg, LT_TS_RWCDST), 2);
    PASS();
}
TH_REG("sfp", 19, "Wormhole picks its address modifier the other way", sfp19)

static void sfp20(void)
{
    int32_t a[3];

    lt_bini(&B);
    a[1] = lt_bval(&B);
    (void)lt_bemit(&B, LT_IR_CONST, LT_IT_F32, &a[1], 1u, 0x3F800000, 0u);
    a[2] = lt_bval(&B);
    (void)lt_bemit(&B, LT_IR_CONST, LT_IT_F32, &a[2], 1u, 0x40400000, 0u);
    a[0] = lt_bval(&B);
    CHEQI(lt_bemit(&B, LT_IR_FMUL, LT_IT_F32, a, 3u, LT_RM_RTN, 0u), LT_OK);

    lt_wclr();
    lt_uini(&U, LT_T_BLACKHOLE);
    CHNE(lt_uemit(&U, &B), LT_OK);
    CHNE(lt_wn(), 0u);
    CHNE(lt_wat(0), NULL);
    CHEQI(lt_wat(0)->code, LT_W_NORND);
    PASS();
}
TH_REG("sfp", 20, "the SFPU has no rounding mode but nearest", sfp20)

static void sfp21(void)
{
    static const uint32_t OP[6] = {
        LT_IR_REDADD, LT_IR_REDAND, LT_IR_REDOR,
        LT_IR_REDXOR, LT_IR_REDMIN, LT_IR_REDMAX
    };

    for (uint32_t k = 0; k < 6u; k++) {
        lt_bini(&B);
        CHNE(un(&B, OP[k], LT_IT_U32, kon(&B, 7, LT_IT_U32)), LT_V_NONE);

        lt_wclr();
        lt_uini(&U, LT_T_BLACKHOLE);
        CHNE(lt_uemit(&U, &B), LT_OK);
        CHNE(lt_wn(), 0u);
        CHNE(lt_wat(0), NULL);
        CHEQI(lt_wat(0)->code, LT_W_NOWAVE);
    }
    PASS();
}
TH_REG("sfp", 21, "a fold cannot put the identity in a lane that is off", sfp21)

static void sfp22(void)
{
    static const uint32_t OP[3] = {
        LT_IR_FFREXPM, LT_IR_FFREXPE, LT_IR_FSAT
    };

    for (uint32_t k = 0; k < 4u; k++) {
        lt_bini(&B);
        if (k == 3u) {
            int32_t a[4];

            a[1] = kon(&B, 1, LT_IT_B32); a[2] = a[1]; a[3] = a[1];
            a[0] = lt_bval(&B);
            CHEQI(lt_bemit(&B, LT_IR_BPERM, LT_IT_B32, a, 4u, 0, 0u), LT_OK);
        } else
        CHNE(un(&B, OP[k], LT_IT_F32, kon(&B, 0x3F800000, LT_IT_F32)),
             LT_V_NONE);

        lt_wclr();
        lt_uini(&U, LT_T_BLACKHOLE);
        CHNE(lt_uemit(&U, &B), LT_OK);
        CHNE(lt_wn(), 0u);
        CHNE(lt_wat(0), NULL);
        CHEQI(lt_wat(0)->code, LT_W_NOOP);
    }
    PASS();
}
TH_REG("sfp", 22, "the SFPU has no scale, no split, no saturate and no permute", sfp22)

static void sfp26(void)
{
    int32_t p, q, d;

    lt_bini(&B);
    p = kon(&B, 0x1234, LT_IT_B32);
    q = kon(&B, 4, LT_IT_B32);
    d = bin(&B, LT_IR_BSHL, LT_IT_B32, p, q);
    trip(LT_T_BLACKHOLE, d);
    CHECK(at(&U, U.n - 1u, LT_T_BLACKHOLE, "SFPSHFT"));
    CHEQX(fld("imm12_math"), 4u);
    CHEQX(fld("instr_mod1"), 1u);

    lt_bini(&B);
    p = kon(&B, 0x12345678, LT_IT_U32);
    q = kon(&B, 4, LT_IT_U32);
    d = bin(&B, LT_IR_BSHR, LT_IT_U32, p, q);
    trip(LT_T_WORMHOLE, d);
    CHECK(at(&U, U.n - 1u, LT_T_WORMHOLE, "SFPSHFT"));
    CHEQX(fld("imm12_math"), 0xFFCu);
    CHEQX(fld("instr_mod1"), 1u);

    lt_bini(&B);
    p = kon(&B, -8, LT_IT_I32);
    q = kon(&B, 2, LT_IT_I32);
    d = bin(&B, LT_IR_BSAR, LT_IT_I32, p, q);
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_OK);
    CHECK(at(&U, U.n - 1u, LT_T_BLACKHOLE, "SFPSHFT"));
    CHEQX(fld("imm12_math"), 0xFFEu);
    CHEQX(fld("instr_mod1"), 3u);

    lt_wclr();
    lt_uini(&U, LT_T_WORMHOLE);
    CHEQI(lt_uemit(&U, &B), LT_EHOLE);
    CHNE(lt_wat(0), NULL);
    CHEQI(lt_wat(0)->code, LT_W_NOOP);
    PASS();
}
TH_REG("sfp", 26, "a shift with a settled count is one SFPSHFT, and only blackhole shifts arithmetic", sfp26)

static void sfp27(void)
{
    int32_t p, q, d;

    lt_bini(&B);
    p = kon(&B, 0x8000, LT_IT_U32);
    q = un(&B, LT_IR_BCLZ, LT_IT_U32, p);
    d = bin(&B, LT_IR_BSHL, LT_IT_U32, p, q);
    (void)d;
    lt_wclr();
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_EHOLE);
    CHNE(lt_wat(0), NULL);
    CHEQI(lt_wat(0)->code, LT_W_NOOP);

    lt_bini(&B);
    d = lt_bval(&B);
    CHEQI(lt_bemit(&B, LT_IR_SREG, LT_IT_U32, &d, 1u, LT_SR_LANE, 0u), LT_OK);
    lt_wclr();
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_OK);
    CHEQI(U.n, 2u);
    CHECK(at(&U, 0u, LT_T_BLACKHOLE, "SFPMOV"));
    CHEQX(fld("lreg_c"), 15u);
    CHEQX(fld("instr_mod1"), 0u);
    CHECK(at(&U, 1u, LT_T_BLACKHOLE, "SFPSHFT"));
    CHEQX(fld("imm12_math"), 0xFFFu);
    CHEQX(fld("instr_mod1"), 1u);

    lt_bini(&B);
    d = lt_bval(&B);
    CHEQI(lt_bemit(&B, LT_IR_SREG, LT_IT_U32, &d, 1u, LT_SR_ACC, 0u), LT_OK);
    lt_wclr();
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_EHOLE);
    CHNE(lt_wat(0), NULL);
    CHEQI(lt_wat(0)->code, LT_W_NOOP);
    PASS();
}
TH_REG("sfp", 27, "the lane index is LReg 15 halved, and no other launch value is here", sfp27)

static void sfp28(void)
{
    int32_t p, q, d;

    lt_bini(&B);
    p = kon(&B, -5, LT_IT_I32);
    d = un(&B, LT_IR_INEG, LT_IT_I32, p);
    trip(LT_T_WORMHOLE, d);
    CHECK(at(&U, U.n - 1u, LT_T_WORMHOLE, "SFPIADD"));
    CHEQX(fld("lreg_c"), 9u);
    CHEQX(fld("instr_mod1"), 6u);

    lt_bini(&B);
    p = kon(&B, -5, LT_IT_I32);
    q = un(&B, LT_IR_INEG, LT_IT_I32, p);
    d = bin(&B, LT_IR_IMAX, LT_IT_I32, p, q);
    lt_wclr();
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_OK);
    CHEQI(U.n, 2u);
    CHECK(at(&U, 1u, LT_T_BLACKHOLE, "SFPCAST"));
    CHEQX(fld("lreg_src_c"), 0u);
    CHEQX(fld("lreg_dest"), 0u);
    CHEQX(fld("instr_mod1"), 2u);

    lt_wclr();
    lt_uini(&U, LT_T_WORMHOLE);
    CHEQI(lt_uemit(&U, &B), LT_EHOLE);
    CHNE(lt_wat(0), NULL);
    CHEQI(lt_wat(0)->code, LT_W_NOOP);

    lt_bini(&B);
    p = kon(&B, -5, LT_IT_I32);
    q = kon(&B, 7, LT_IT_I32);
    (void)bin(&B, LT_IR_IMAX, LT_IT_I32, p, q);
    lt_wclr();
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_EHOLE);
    CHNE(lt_wat(0), NULL);
    CHEQI(lt_wat(0)->code, LT_W_NOOP);
    PASS();
}
TH_REG("sfp", 28, "negate goes through LReg 9, and a max over a negate is the cast", sfp28)

static void sfp29(void)
{
    int32_t p, q, r, d;

    lt_bini(&B);
    p = kon(&B, (int64_t)f2b(3.0f), LT_IT_F32);
    q = bin(&B, LT_IR_FMUL, LT_IT_F32, p, p);
    r = kon(&B, (int64_t)f2b(-1.5f), LT_IT_F32);
    d = bin(&B, LT_IR_FADD, LT_IT_F32, q, r);
    trip(LT_T_WORMHOLE, d);
    CHECK(at(&U, U.n - 1u, LT_T_WORMHOLE, "SFPADDI"));
    CHEQX(fld("imm16_math"), 0xBFC0u);
    CHEQX(fld("instr_mod1"), 0u);

    lt_bini(&B);
    p = kon(&B, (int64_t)f2b(3.0f), LT_IT_F32);
    q = bin(&B, LT_IR_FMUL, LT_IT_F32, p, p);
    r = kon(&B, (int64_t)f2b(3.14159f), LT_IT_F32);
    d = bin(&B, LT_IR_FADD, LT_IT_F32, r, q);
    trip(LT_T_WORMHOLE, d);
    CHECK(at(&U, U.n - 1u, LT_T_WORMHOLE, "SFPADD"));
    PASS();
}
TH_REG("sfp", 29, "a float add against a bfloat16 literal is SFPADDI, and any other literal is not", sfp29)

static void sfp30(void)
{
    int32_t p, q, d;

    lt_bini(&B);
    p = kon(&B, (int64_t)0x40490FDBu, LT_IT_U32);
    q = bin(&B, LT_IR_BSHL, LT_IT_U32, p, kon(&B, 1, LT_IT_U32));
    d = bin(&B, LT_IR_BSHR, LT_IT_U32, q, kon(&B, 24, LT_IT_U32));
    trip(LT_T_WORMHOLE, d);
    CHECK(at(&U, U.n - 1u, LT_T_WORMHOLE, "SFPEXEXP"));
    CHEQX(fld("instr_mod1"), 1u);

    lt_bini(&B);
    p = kon(&B, (int64_t)0x40490FDBu, LT_IT_U32);
    q = bin(&B, LT_IR_BSHL, LT_IT_U32, p, kon(&B, 9, LT_IT_U32));
    d = bin(&B, LT_IR_BSHR, LT_IT_U32, q, kon(&B, 9, LT_IT_U32));
    trip(LT_T_WORMHOLE, d);
    CHECK(at(&U, U.n - 1u, LT_T_WORMHOLE, "SFPEXMAN"));
    CHEQX(fld("instr_mod1"), 1u);

    lt_bini(&B);
    p = kon(&B, (int64_t)0x40490FDBu, LT_IT_U32);
    q = bin(&B, LT_IR_BSHL, LT_IT_U32, p, kon(&B, 2, LT_IT_U32));
    d = bin(&B, LT_IR_BSHR, LT_IT_U32, q, kon(&B, 24, LT_IT_U32));
    trip(LT_T_WORMHOLE, d);
    CHECK(at(&U, U.n - 1u, LT_T_WORMHOLE, "SFPSHFT"));
    PASS();
}
TH_REG("sfp", 30, "a shift left then right is the exponent or the mantissa where the hardware has one", sfp30)

static void sfp32(void)
{
    int32_t p;

    lt_bini(&B);
    sink(&B, LT_IR_TRAP, LT_IT_NONE, LT_V_NONE);
    lt_wclr();
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_EHOLE);
    CHSTR(lt_wname(lt_wat(0)->code), "noop");

    lt_bini(&B);
    p = kon(&B, 4, LT_IT_U32);
    (void)un(&B, LT_IR_READFRST, LT_IT_U32, p);
    lt_wclr();
    lt_uini(&U, LT_T_BLACKHOLE);
    CHEQI(lt_uemit(&U, &B), LT_EHOLE);
    CHSTR(lt_wname(lt_wat(0)->code), "nowave");
    PASS();
}
TH_REG("sfp", 32, "the SFPU reaches no other lane and cannot end a launch, and says so", sfp32)
