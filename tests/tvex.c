/*
 * tvex.c — the EXEC mask lives in k1 to k4, so ask it things.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_evex.h"

#if defined(__x86_64__) || defined(_M_X64)

/* ---- asm/x86/lt_vexec.asm ---- */

uint64_t lt_eget(void);
void     lt_eset(uint64_t m);
void     lt_eand(uint64_t p);
uint64_t lt_ballot(uint64_t p);
uint64_t lt_vany(uint64_t p);
uint64_t lt_vall(uint64_t p);

/* ---- Is this a machine that can ---- */

static int wide(void)
{
    return lt_evhas();
}

static void vex01(void)
{
    if (!wide()) SKIP("no avx512f and avx512bw here");

    lt_eset(0xFFFFFFFFFFFFFFFFull);
    CHEQX(lt_eget(), 0xFFFFFFFFFFFFFFFFull);

    lt_eset(0ull);
    CHEQX(lt_eget(), 0ull);

    lt_eset(0x0123456789ABCDEFull);
    CHEQX(lt_eget(), 0x0123456789ABCDEFull);
    PASS();
}
TH_REG("vex", 1, "a mask goes into the k registers and comes back", vex01)

static void vex02(void)
{
    if (!wide()) SKIP("no avx512f and avx512bw here");

    lt_eset(0xFFFFFFFFFFFFFFFFull);
    lt_eand(0x00000000FFFFFFFFull);
    CHEQX(lt_eget(), 0x00000000FFFFFFFFull);

    lt_eand(0xFFFFFFFFFFFFFFFFull);
    CHEQX(lt_eget(), 0x00000000FFFFFFFFull);

    lt_eand(0x0000000000FF00FFull);
    CHEQX(lt_eget(), 0x0000000000FF00FFull);
    PASS();
}
TH_REG("vex", 2, "andexec only ever turns lanes off", vex02)

static void vex03(void)
{
    if (!wide()) SKIP("no avx512f and avx512bw here");

    lt_eset(0x00000000FFFFFFFFull);
    CHEQX(lt_ballot(0xFFFFFFFFFFFFFFFFull), 0x00000000FFFFFFFFull);
    CHEQX(lt_ballot(0xFFFFFFFF00000000ull), 0ull);
    CHEQX(lt_ballot(0x00000000000000FFull), 0x00000000000000FFull);
    PASS();
}
TH_REG("vex", 3, "ballot hands back nought for a lane that is off", vex03)

static void vex04(void)
{
    if (!wide()) SKIP("no avx512f and avx512bw here");

    lt_eset(0x000000000000FFFFull);
    CHEQX(lt_vany(0x0000000000000001ull), 1ull);
    CHEQX(lt_vany(0x0000000000010000ull), 0ull);
    CHEQX(lt_vall(0x000000000000FFFFull), 1ull);
    CHEQX(lt_vall(0x000000000000FFFEull), 0ull);
    CHEQX(lt_vall(0xFFFFFFFFFFFFFFFFull), 1ull);

    lt_eset(0ull);
    CHEQX(lt_vany(0xFFFFFFFFFFFFFFFFull), 0ull);
    CHEQX(lt_vall(0ull), 1ull);
    PASS();
}
TH_REG("vex", 4, "vany and vall ask about the active lanes only", vex04)

#else

static void vex01(void) { SKIP("not an x86-64 host"); }
TH_REG("vex", 1, "a mask goes into the k registers and comes back", vex01)

static void vex02(void) { SKIP("not an x86-64 host"); }
TH_REG("vex", 2, "andexec only ever turns lanes off", vex02)

static void vex03(void) { SKIP("not an x86-64 host"); }
TH_REG("vex", 3, "ballot hands back nought for a lane that is off", vex03)

static void vex04(void) { SKIP("not an x86-64 host"); }
TH_REG("vex", 4, "vany and vall ask about the active lanes only", vex04)

#endif
