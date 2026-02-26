/*
 * tarn.c — the device arena.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_arena.h"
#include <stdint.h>
#include <string.h>

static void arn01(void)
{
    uint8_t *a, *b;
    size_t   u0;

    lt_aheap(NULL, 0u);
    CHEQI(lt_aused(), 0);
    CHEQI(lt_asize(), (long)LT_DEF_DHEAP);

    a = lt_abump(100u, 16u);
    CHECK(a != NULL);
    CHECK(((uintptr_t)a & 15u) == 0u);
    u0 = lt_aused();
    CHECK(u0 >= 100u);

    b = lt_abump(1u, LT_A_ALGN);
    CHECK(b != NULL);
    CHECK(((uintptr_t)b & (LT_A_ALGN - 1u)) == 0u);
    CHECK(b >= a + 100);
    CHECK(lt_aused() > u0);
    CHECK(lt_aowns(a) && lt_aowns(b));
    CHECK(!lt_aowns(NULL));
    PASS();
}
TH_REG("arn", 1, "a bump is aligned, owned, and moves used", arn01)

static void arn02(void)
{
    uint8_t *a, *b, *c;
    size_t   m;

    lt_aheap(NULL, 0u);
    a = lt_abump(64u, 16u);
    CHECK(a != NULL);
    m = lt_amark();
    CHEQI(m, (long)lt_aused());

    b = lt_abump(4096u, 16u);
    CHECK(b != NULL);
    CHECK(lt_aused() > m);

    CHEQI(lt_arwnd(m), 0);
    CHEQI(lt_aused(), (long)m);

    c = lt_abump(4096u, 16u);
    CHECK(c == b);
    CHECK(lt_aowns(a));
    PASS();
}
TH_REG("arn", 2, "a rewind hands the same bytes back out", arn02)

static void arn03(void)
{
    uint8_t *b;
    size_t   m, i;
    int      dead = 1;

    lt_aheap(NULL, 0u);
    m = lt_amark();
    b = lt_abump(256u, 16u);
    CHECK(b != NULL);
    memset(b, 0x5A, 256u);
    CHEQI(lt_arwnd(m), 0);

    for (i = 0u; i < 256u; i++)
        if (b[i] != LT_A_DEAD) dead = 0;
    CHECK(dead);
    CHECK(!lt_aowns(b));
    PASS();
}
TH_REG("arn", 3, "a rewind poisons what it took back", arn03)

static void arn04(void)
{
    uint8_t *b;
    size_t   i;
    int      dead = 1;

    lt_aheap(NULL, 0u);
    b = lt_abump(128u, 16u);
    CHECK(b != NULL);
    memset(b, 0x5A, 128u);
    lt_azero();
    CHEQI(lt_aused(), 0);

    for (i = 0u; i < 128u; i++)
        if (b[i] != LT_A_DEAD) dead = 0;
    CHECK(dead);
    CHECK(!lt_aowns(b));
    PASS();
}
TH_REG("arn", 4, "a reset poisons everything that was used", arn04)

static void arn05(void)
{
    size_t m1, m2;

    lt_aheap(NULL, 0u);
    CHECK(lt_abump(32u, 16u) != NULL);
    m1 = lt_amark();
    CHECK(lt_abump(32u, 16u) != NULL);
    m2 = lt_amark();
    CHECK(lt_abump(32u, 16u) != NULL);
    CHECK(m2 > m1);

    CHEQI(lt_arwnd(lt_aused() + 1u), -1);
    CHEQI(lt_arwnd(m2), 0);
    CHEQI(lt_aused(), (long)m2);
    CHEQI(lt_arwnd(m1), 0);
    CHEQI(lt_aused(), (long)m1);
    CHEQI(lt_arwnd(m2), -1);
    CHEQI(lt_aused(), (long)m1);
    PASS();
}
TH_REG("arn", 5, "marks unwind in order and never forwards", arn05)

static void arn06(void)
{
    lt_aheap(NULL, 0u);
    CHECK(lt_abump(0u, 16u) == NULL);
    CHECK(lt_abump(16u, 0u) == NULL);
    CHECK(lt_abump(16u, 24u) == NULL);
    CHECK(lt_abump(16u, LT_A_ALGN * 2u) == NULL);
    CHECK(lt_abump(lt_asize() + 1u, 16u) == NULL);
    CHECK(lt_abump(SIZE_MAX, 16u) == NULL);
#if SIZE_MAX > 0xFFFFFFFFu
    CHECK(lt_abump((size_t)0x100000010ULL, 16u) == NULL);
#endif
    CHEQI(lt_aused(), 0);
    PASS();
}
TH_REG("arn", 6, "a refusal costs nothing and moves nothing", arn06)

static void arn07(void)
{
    static uint8_t buf[LT_A_ALGN * 4u];
    uint8_t       *p;

    lt_aheap(buf + 1, sizeof buf - 1u);
    CHECK(lt_asize() > 0u);
    CHECK(lt_asize() < sizeof buf);

    p = lt_abump(8u, LT_A_ALGN);
    CHECK(p != NULL);
    CHECK(((uintptr_t)p & (LT_A_ALGN - 1u)) == 0u);
    CHECK(p > buf && p + 8 <= buf + sizeof buf);
    CHECK(lt_aowns(p));

    lt_aheap(NULL, 0u);
    CHEQI(lt_aused(), 0);
    CHEQI(lt_asize(), (long)LT_DEF_DHEAP);
    PASS();
}
TH_REG("arn", 7, "an unaligned slab still bumps aligned", arn07)

static void arn08(void)
{
    static uint8_t buf[LT_A_ALGN * 2u];
    size_t         u;

    lt_aheap(buf, sizeof buf);
    CHECK(lt_abump(lt_asize(), 16u) != NULL);
    u = lt_aused();
    CHEQI(u, (long)lt_asize());
    CHECK(lt_abump(1u, 1u) == NULL);
    CHEQI(lt_aused(), (long)u);

    lt_aheap(NULL, 0u);
    PASS();
}
TH_REG("arn", 8, "a full arena refuses and stays full", arn08)

static void arn09(void)
{
    uint8_t *a, *b;

    lt_aheap(NULL, 0u);
    a = lt_abump(777u, 64u);
    lt_azero();
    b = lt_abump(777u, 64u);
    CHECK(a != NULL);
    CHECK(a == b);
    PASS();
}
TH_REG("arn", 9, "the same sequence lands on the same bytes", arn09)
