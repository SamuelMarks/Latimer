/*
 * tdet.c — determinism, checked rather than asserted.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_gcn.h"
#include "lt_x86.h"
#include "lt_sve.h"
#include "lt_amd.h"
#include "lt_spv.h"
#include <math.h>

#define DT_NBE  4u

static uint8_t   IMG[8192];
static uint32_t  ILEN;
static lt_img_t  M;
static lt_blk_t  B;
static lt_vmap_t VM;
static lt_glow_t G;
static lt_xmod_t X1, X2;
static lt_smod_t SM;
static lt_amod_t AM;
static lt_kmod_t KM;

static const uint32_t LSZ[3] = { 8u, 1u, 1u };

/* ---- Comparison ---- */

static uint64_t hash(const void *p, uint32_t n)
{
    const uint8_t *b = p;
    uint64_t       h = 0xCBF29CE484222325ULL;

    for (uint32_t i = 0; i < n; i++) {
        h ^= b[i];
        h *= 0x100000001B3ULL;
    }
    return h;
}

static int32_t diff(const void *p, const void *q, uint32_t n)
{
    const uint8_t *a = p, *b = q;

    for (uint32_t i = 0; i < n; i++)
        if (a[i] != b[i]) return (int32_t)i;
    return -1;
}

static int32_t find(const void *p, uint32_t n, const uint8_t *pat, uint32_t m)
{
    const uint8_t *b = p;

    if (m == 0u || n < m) return -1;
    for (uint32_t i = 0; i + m <= n; i++)
        if (memcmp(b + i, pat, m) == 0) return (int32_t)i;
    return -1;
}

/* ---- The fixture ---- */

static uint32_t slurp(const char *path)
{
    FILE  *f = fopen(path, "rb");
    size_t n;

    if (f == NULL) return 0u;
    n = fread(IMG, 1u, sizeof IMG, f);
    (void)fclose(f);
    ILEN = (uint32_t)n;
    return ILEN;
}

static lt_res_t build(void)
{
    lt_gkd_t kd;
    lt_res_t r;

    r = lt_load(&M, IMG, ILEN);
    if (r != LT_OK) return r;
    r = lt_gkd(&kd, &M, "vector_add");
    if (r != LT_OK) return r;

    lt_bini(&B);
    lt_vini(&VM);
    lt_glini(&G, &B, &VM, LT_G_GFX1100);
    return lt_gkern(&G, IMG + kd.code, kd.size, &kd);
}

static void drive(lt_res_t *r, uint64_t *h)
{
    lt_xini(&X1);
    r[0] = lt_xemit(&X1, &B);
    h[0] = hash(X1.code, X1.clen);
    lt_sini(&SM);
    r[1] = lt_semit(&SM, &B);
    h[1] = hash(SM.code, SM.clen * 4u);
    lt_aini(&AM, LT_G_GFX1100);
    r[2] = lt_aemit(&AM, &B);
    h[2] = hash(AM.code, AM.clen);
    lt_kini(&KM);
    r[3] = lt_kemit(&KM, &B, LSZ);
    h[3] = hash(KM.word, KM.nword * 4u);
}

/* ---- One input, one process, twice ---- */

static void det01(void)
{
    CHNE(slurp("tests/kernels/tri_vadd.hsaco"), 0u);
    CHEQI(build(), LT_OK);
    lt_xini(&X1);
    CHEQI(lt_xemit(&X1, &B), LT_OK);
    CHEQI(build(), LT_OK);
    lt_xini(&X2);
    CHEQI(lt_xemit(&X2, &B), LT_OK);
    CHNE(X1.clen, 0u);
    CHEQ(X1.clen, X2.clen);
    CHEQI(diff(X1.code, X2.code, X1.clen), -1);
    PASS();
}
TH_REG("det", 1, "the same hsaco emits the same x86 twice", det01)

static void det02(void)
{
    lt_res_t r1[DT_NBE], r2[DT_NBE];
    uint64_t h1[DT_NBE], h2[DT_NBE];

    CHNE(slurp("tests/kernels/tri_vadd.hsaco"), 0u);
    CHEQI(build(), LT_OK);
    drive(r1, h1);
    CHEQI(build(), LT_OK);
    drive(r2, h2);

    CHEQI(r1[0], LT_OK);
    for (uint32_t i = 0; i < DT_NBE; i++) {
        CHEQI(r1[i], r2[i]);
        CHECK(h1[i] == h2[i]);
    }
    PASS();
}
TH_REG("det", 2, "every host agrees with itself across two builds", det02)

/* ---- A host address in the output ---- */

static int32_t kon(int64_t v, lt_itype_t t)
{
    int32_t d = lt_bval(&B);

    if (lt_bemit(&B, LT_IR_CONST, t, &d, 1u, v, 0u) != LT_OK) return LT_V_NONE;
    return d;
}

static int32_t un(uint32_t op, lt_itype_t t, int32_t s, int64_t im)
{
    int32_t a[2];

    a[0] = lt_bval(&B);
    a[1] = s;
    if (lt_bemit(&B, op, t, a, (s == LT_V_NONE) ? 1u : 2u, im, 0u) != LT_OK)
        return LT_V_NONE;
    return a[0];
}

static int32_t bin(uint32_t op, lt_itype_t t, int32_t p, int32_t q)
{
    int32_t a[3];

    a[0] = lt_bval(&B);
    a[1] = p;
    a[2] = q;
    if (lt_bemit(&B, op, t, a, 3u, 0, 0u) != LT_OK) return LT_V_NONE;
    return a[0];
}

static void mklog(void)
{
    int32_t st[3];

    lt_bini(&B);
    int32_t pa = un(LT_IR_ARG, LT_IT_U64, kon(0, LT_IT_U32), 0);
    int32_t po = un(LT_IR_ARG, LT_IT_U64, kon(2, LT_IT_U32), 0);
    int32_t i  = un(LT_IR_SREG, LT_IT_U64, LT_V_NONE, LT_SR_LID_X);
    int32_t of = bin(LT_IR_IMUL, LT_IT_U64, i, kon(4, LT_IT_U64));
    int32_t v  = bin(LT_IR_LOAD, LT_IT_F32, pa, of);

    st[0] = po;
    st[1] = of;
    st[2] = un(LT_IR_FLOG2, LT_IT_F32, v, 0);
    (void)lt_bemit(&B, LT_IR_STORE, LT_IT_F32, st, 3u, 0, 0u);
}

static int a64has(uint64_t fp)
{
    uint32_t got = 0u, want = 0u;

    for (uint32_t k = 0; k < 4u; k++)
        if (((fp >> (k * 16u)) & 0xFFFFu) != 0u) want |= 1u << k;

    for (uint32_t i = 0; i < SM.clen; i++) {
        uint32_t w  = SM.code[i];
        uint32_t o  = (w >> 23) & 0x1FFu;
        uint32_t hw = (w >> 21) & 3u;

        if (o != 0x1A5u && o != 0x1E5u) continue;
        if ((w & 31u) != 16u) continue;
        if (((w >> 5) & 0xFFFFu) == (uint32_t)((fp >> (hw * 16u)) & 0xFFFFu))
            got |= 1u << hw;
    }
    return want != 0u && (got & want) == want;
}

static void det03(void)
{
    union { lt_f32fn_t f; uint64_t u; } fn;
    uint8_t pat[8];

    fn.f = log2f;
    for (uint32_t k = 0; k < 8u; k++) pat[k] = (uint8_t)(fn.u >> (k * 8u));

    mklog();
    lt_xini(&X1);
    CHEQI(lt_xemit(&X1, &B), LT_OK);
    CHNE(X1.clen, 0u);
    CHEQI(find(X1.code, X1.clen, pat, 8u), -1);

    lt_sini(&SM);
    CHEQI(lt_semit(&SM, &B), LT_OK);
    CHNE(SM.clen, 0u);
    CHEQI(a64has(fn.u), 0);
    PASS();
}
TH_REG("det", 3, "no libm address is baked into the emitted code", det03)
