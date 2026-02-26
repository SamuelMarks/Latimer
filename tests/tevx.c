/*
 * tevx.c — the EVEX encoder, and then what the bytes it wrote compute.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_evex.h"
#include "lt_why.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#endif

#define PAGE 4096u

typedef void (*evfn_t)(void *);

static uint8_t  code[PAGE] __attribute__((aligned(4096)));
static uint32_t clen;
static float    buf[64] __attribute__((aligned(64)));

/* ---- Emitting ---- */

static void raw(const uint8_t *b, uint32_t n)
{
    for (uint32_t i = 0; i < n && clen < PAGE; i++) code[clen++] = b[i];
}

static uint32_t put(const lt_ev_t *e)
{
    uint32_t n = lt_evenc(&code[clen], PAGE - clen, e);

    clen += n;
    return n;
}

static void head(void)
{
#ifdef _WIN32
    static const uint8_t p[3] = { 0x48u, 0x89u, 0xC8u };
#else
    static const uint8_t p[3] = { 0x48u, 0x89u, 0xF8u };
#endif
    clen = 0u;
    raw(p, 3u);
}

static void tail(void)
{
    static const uint8_t p[4] = { 0xC5u, 0xF8u, 0x77u, 0xC3u };

    raw(p, 4u);
}

static void kset(uint32_t k, uint32_t m)
{
    uint8_t p[9];

    p[0] = 0xBAu;
    p[1] = (uint8_t)m;         p[2] = (uint8_t)(m >> 8);
    p[3] = (uint8_t)(m >> 16); p[4] = (uint8_t)(m >> 24);
    p[5] = 0xC5u; p[6] = 0xF8u; p[7] = 0x92u;         /* per intel-sdm 2.7.3 */
    p[8] = (uint8_t)(0xC0u | ((k & 7u) << 3) | 2u);
    raw(p, 9u);
}

static void ld(uint32_t r, int32_t off)
{
    lt_ev_t e;

    lt_evini(&e);
    e.op = 0x10u; e.tup = (uint8_t)LT_XT_FULLMEM; e.ll = LT_EV_L512;
    e.adr = (uint8_t)LT_EA_MEM; e.rm = 0u; e.reg = (uint8_t)r; e.disp = off;
    (void)put(&e);
}

static void st(uint32_t r, int32_t off)
{
    lt_ev_t e;

    lt_evini(&e);
    e.op = 0x11u; e.tup = (uint8_t)LT_XT_FULLMEM; e.ll = LT_EV_L512;
    e.adr = (uint8_t)LT_EA_MEM; e.rm = 0u; e.reg = (uint8_t)r; e.disp = off;
    (void)put(&e);
}

static int fire(void *arg)
{
    union { uint8_t *p; evfn_t f; } u;

#ifdef _WIN32
    DWORD old = 0;

    if (!VirtualProtect(code, PAGE, PAGE_EXECUTE_READ, &old)) return 0;
#else
    if (mprotect(code, PAGE, PROT_READ | PROT_EXEC) != 0) return 0;
#endif
    u.p = code;
    u.f(arg);
#ifdef _WIN32
    if (!VirtualProtect(code, PAGE, PAGE_READWRITE, &old)) return 0;
#else
    if (mprotect(code, PAGE, PROT_READ | PROT_WRITE) != 0) return 0;
#endif
    return 1;
}

static void seed(void)
{
    for (uint32_t i = 0; i < 64u; i++) buf[i] = 0.0f;
    for (uint32_t i = 0; i < 16u; i++) {
        buf[i]       = (float)i + 1.0f;
        buf[16u + i] = (float)(i * 10u);
    }
}

/* ---- The table ---- */

static void evx01(void)
{
    CHEQ(lt_evtup((uint8_t)LT_XT_FULL, 0u, 0u, LT_EV_L512), 64u);
    CHEQ(lt_evtup((uint8_t)LT_XT_FULL, 0u, 1u, LT_EV_L512), 4u);
    CHEQ(lt_evtup((uint8_t)LT_XT_FULL, 1u, 1u, LT_EV_L256), 8u);
    CHEQ(lt_evtup((uint8_t)LT_XT_HALF, 0u, 0u, LT_EV_L256), 16u);
    CHEQ(lt_evtup((uint8_t)LT_XT_FULL16, 0u, 1u, LT_EV_L128), 2u);
    CHEQ(lt_evtup((uint8_t)LT_XT_T1S8, 0u, 0u, LT_EV_L512), 1u);
    CHEQ(lt_evtup((uint8_t)LT_XT_MOVDDUP, 1u, 0u, LT_EV_L128), 8u);
    CHEQ(lt_evtup((uint8_t)LT_XT_T4, 0u, 0u, LT_EV_L128), 0u);
    CHEQ(lt_evtup((uint8_t)LT_XT_T8, 0u, 0u, LT_EV_L256), 0u);
    CHEQ(lt_evtup((uint8_t)LT_XT_FULLMEM, 0u, 1u, LT_EV_L512), 0u);
    CHEQ(lt_evtup((uint8_t)LT_XT_COUNT, 0u, 0u, LT_EV_L512), 0u);
    PASS();
}
TH_REG("evx", 1, "every tuple type says what a disp8 is worth", evx01)

static void evx02(void)
{
    lt_ev_t  e;
    uint8_t  b[16];

    lt_evini(&e);
    e.op = 0x58u; e.reg = 1u; e.vvv = 2u; e.rm = 3u;
    CHEQ(lt_evenc(b, sizeof b, &e), 6u);

    lt_wclr();
    e.map = 4u;
    CHEQ(lt_evenc(b, sizeof b, &e), 0u);
    CHEQ(lt_wat(0)->code, LT_W_EVEXFORM);

    e.map = 1u;
    e.z = 1u; e.aaa = 0u;
    CHEQ(lt_evenc(b, sizeof b, &e), 0u);

    e.z = 0u;
    e.adr = (uint8_t)LT_EA_MEM;
    e.tup = (uint8_t)LT_XT_FULLMEM;
    e.bc = 1u;
    CHEQ(lt_evenc(b, sizeof b, &e), 0u);

    e.bc = 0u;
    CHNE(lt_evenc(b, sizeof b, &e), 0u);
    CHEQ(lt_evenc(b, 3u, &e), 0u);
    PASS();
}
TH_REG("evx", 2, "a prefix nothing states is refused by name", evx02)

static void evx03(void)
{
    lt_ev_t e;
    uint8_t b[16];

    lt_evini(&e);
    e.op = 0x58u; e.reg = 1u; e.vvv = 2u; e.ll = LT_EV_L512;
    e.adr = (uint8_t)LT_EA_MEM; e.rm = 0u; e.tup = (uint8_t)LT_XT_FULL;

    e.disp = 64;
    CHEQ(lt_evenc(b, sizeof b, &e), 7u);
    CHEQ(b[6], 1u);

    e.disp = 8128;
    CHEQ(lt_evenc(b, sizeof b, &e), 7u);
    CHEQ(b[6], 127u);

    e.disp = 8192;
    CHEQ(lt_evenc(b, sizeof b, &e), 10u);

    e.disp = 32;
    CHEQ(lt_evenc(b, sizeof b, &e), 10u);

    e.bc = 1u;
    CHEQ(lt_evenc(b, sizeof b, &e), 7u);
    CHEQ(b[6], 8u);
    PASS();
}
TH_REG("evx", 3, "a displacement no disp8 divides takes the long form", evx03)

/* ---- On the silicon ---- */

static void evx04(void)
{
    lt_ev_t e;

    if (!lt_evhas()) SKIP("no avx512f, avx512vl and avx512bw here");
    seed();
    head();
    ld(1u, 0);
    ld(2u, 64);
    lt_evini(&e);
    e.op = 0x58u; e.ll = LT_EV_L512; e.reg = 3u; e.vvv = 1u; e.rm = 2u;
    CHEQ(put(&e), 6u);
    st(3u, 128);
    tail();
    CHEQ(fire(buf), 1);
    for (uint32_t i = 0; i < 16u; i++) CHEQ(buf[32u + i], (float)i + 1.0f + (float)(i * 10u));
    PASS();
}
TH_REG("evx", 4, "sixteen lanes add on the card this is running on", evx04)

static void evx05(void)
{
    lt_ev_t e;

    if (!lt_evhas()) SKIP("no avx512f, avx512vl and avx512bw here");
    seed();
    for (uint32_t i = 0; i < 16u; i++) buf[32u + i] = -1.0f;
    head();
    kset(2u, 0x00FFu);
    ld(1u, 0);
    ld(2u, 64);
    ld(3u, 128);
    lt_evini(&e);
    e.op = 0x58u; e.ll = LT_EV_L512; e.reg = 3u; e.vvv = 1u; e.rm = 2u;
    e.aaa = 2u;
    CHEQ(put(&e), 6u);
    st(3u, 128);
    tail();
    CHEQ(fire(buf), 1);
    for (uint32_t i = 0; i < 8u; i++)  CHEQ(buf[32u + i], (float)i + 1.0f + (float)(i * 10u));
    for (uint32_t i = 8u; i < 16u; i++) CHEQ(buf[32u + i], -1.0f);
    PASS();
}
TH_REG("evx", 5, "a mask in aaa leaves the lanes it does not name alone", evx05)

static void evx06(void)
{
    lt_ev_t e;

    if (!lt_evhas()) SKIP("no avx512f, avx512vl and avx512bw here");
    seed();
    head();
    kset(3u, 0x00FFu);
    ld(1u, 0);
    ld(2u, 64);
    ld(3u, 128);
    lt_evini(&e);
    e.op = 0x58u; e.ll = LT_EV_L512; e.reg = 3u; e.vvv = 1u; e.rm = 2u;
    e.aaa = 3u; e.z = 1u;
    CHEQ(put(&e), 6u);
    st(3u, 128);
    tail();
    CHEQ(fire(buf), 1);
    for (uint32_t i = 0; i < 8u; i++)  CHEQ(buf[32u + i], (float)i + 1.0f + (float)(i * 10u));
    for (uint32_t i = 8u; i < 16u; i++) CHEQ(buf[32u + i], 0.0f);
    PASS();
}
TH_REG("evx", 6, "the z bit zeroes where merging would have left it", evx06)

static void evx07(void)
{
    lt_ev_t e;

    if (!lt_evhas()) SKIP("no avx512f, avx512vl and avx512bw here");
    seed();
    buf[16] = 3.0f;
    head();
    ld(1u, 0);
    lt_evini(&e);
    e.op = 0x58u; e.ll = LT_EV_L512; e.reg = 3u; e.vvv = 1u;
    e.adr = (uint8_t)LT_EA_MEM; e.rm = 0u; e.tup = (uint8_t)LT_XT_FULL;
    e.bc = 1u; e.disp = 64;
    CHEQ(put(&e), 7u);
    CHEQ(code[clen - 1u], 16u);
    st(3u, 128);
    tail();
    CHEQ(fire(buf), 1);
    for (uint32_t i = 0; i < 16u; i++) CHEQ(buf[32u + i], (float)i + 4.0f);
    PASS();
}
TH_REG("evx", 7, "a broadcast disp8 addresses where disp8 times N says", evx07)

static void evx08(void)
{
    lt_ev_t e;

    if (!lt_evhas()) SKIP("no avx512f, avx512vl and avx512bw here");
    seed();
    head();
    ld(17u, 0);
    ld(30u, 64);
    lt_evini(&e);
    e.op = 0x58u; e.ll = LT_EV_L512; e.reg = 31u; e.vvv = 17u; e.rm = 30u;
    CHEQ(put(&e), 6u);
    st(31u, 128);
    tail();
    CHEQ(fire(buf), 1);
    for (uint32_t i = 0; i < 16u; i++) CHEQ(buf[32u + i], (float)i + 1.0f + (float)(i * 10u));
    PASS();
}
TH_REG("evx", 8, "the upper sixteen registers are reached through R', X and V'", evx08)

static void evx09(void)
{
    lt_ev_t e;
    float   up, dn;

    if (!lt_evhas()) SKIP("no avx512f, avx512vl and avx512bw here");
    for (uint32_t i = 0; i < 16u; i++) { buf[i] = 1.0f; buf[16u + i] = 3.0e-8f; }
    head();
    ld(1u, 0);
    ld(2u, 64);
    lt_evini(&e);
    e.op = 0x58u; e.reg = 3u; e.vvv = 1u; e.rm = 2u;
    e.bc = 1u; e.ll = LT_EV_RUP;
    CHEQ(put(&e), 6u);
    st(3u, 128);
    e.ll = LT_EV_RDN;
    e.reg = 4u;
    CHEQ(put(&e), 6u);
    st(4u, 192);
    tail();
    CHEQ(fire(buf), 1);
    up = buf[32];
    dn = buf[48];
    CHEQ(dn, 1.0f);
    CHECK(up > 1.0f);
    PASS();
}
TH_REG("evx", 9, "L'L is the rounding mode when b is set and nothing is memory", evx09)

static void evx10(void)
{
    lt_ev_t e;

    if (!lt_evhas()) SKIP("no avx512f, avx512vl and avx512bw here");
    seed();
    head();
    ld(1u, 0);
    ld(2u, 64);
    lt_evini(&e);
    e.op = 0x58u; e.ll = LT_EV_L256; e.reg = 3u; e.vvv = 1u; e.rm = 2u;
    CHEQ(put(&e), 6u);
    lt_evini(&e);
    e.op = 0x11u; e.tup = (uint8_t)LT_XT_FULLMEM; e.ll = LT_EV_L256;
    e.adr = (uint8_t)LT_EA_MEM; e.rm = 0u; e.reg = 3u; e.disp = 128;
    CHEQ(put(&e), 7u);
    tail();
    CHEQ(fire(buf), 1);
    for (uint32_t i = 0; i < 8u; i++) CHEQ(buf[32u + i], (float)i + 1.0f + (float)(i * 10u));
    CHEQ(buf[40], 0.0f);
    PASS();
}
TH_REG("evx", 10, "L'L narrows the wave to two hundred and fifty six bits", evx10)
