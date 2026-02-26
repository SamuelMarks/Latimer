/*
 * lt_xarn.c — the translation arena.
 *
 * Rule 3's one exception. Mapped at init, bump-allocated forward,
 * flushed whole when it fills. Nothing is ever handed back on its own.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_xsto.h"
#include <stdint.h>
#include <assert.h>

/* ---- State ---- */

#define XA_ALGN  4096u

static uint8_t  slab[LT_MAX_XARN + XA_ALGN];
static uint8_t *base;
static size_t   cap;
static size_t   used;
static uint32_t gen;

/* ---- Arena ---- */

static void aset(void *p, size_t n)
{
    uintptr_t r = (uintptr_t)((p != NULL) ? (uint8_t *)p : slab);
    uintptr_t a = (r + (XA_ALGN - 1u)) & ~(uintptr_t)(XA_ALGN - 1u);
    size_t    m = (p != NULL) ? n : sizeof slab;
    size_t    pad;

    assert(a >= r);
    assert(XA_ALGN != 0u);

    pad  = (size_t)(a - r);
    m    = (pad < m) ? m - pad : 0u;
    base = (uint8_t *)a;
    cap  = (m > LT_MAX_XARN) ? LT_MAX_XARN : m;
    used = 0u;
}

void
lt_xaini(void *p, size_t n)
{
    aset(p, n);
    gen = 1u;

    assert(base != NULL);
    assert(used == 0u);
}

void *
lt_xabmp(size_t n, size_t align)
{
    size_t a, r;

    if (base == NULL) lt_xaini(NULL, 0u);

    assert(base != NULL);
    assert(used <= cap);

    if (align == 0u || (align & (align - 1u)) != 0u) return NULL;
    if (align > XA_ALGN || n == 0u || n > cap)       return NULL;

    r = used & (align - 1u);
    a = (r == 0u) ? used : used + (align - r);
    if (a > cap || n > cap - a) return NULL;
    used = a + n;
    return base + a;
}

void
lt_xafls(void)
{
    if (base == NULL) lt_xaini(NULL, 0u);

    assert(base != NULL);
    assert(gen != 0u);

    used = 0u;
    gen++;
}

size_t
lt_xause(void)
{
    if (base == NULL) lt_xaini(NULL, 0u);

    assert(base != NULL);
    assert(used <= cap);
    return used;
}

size_t
lt_xacap(void)
{
    if (base == NULL) lt_xaini(NULL, 0u);

    assert(base != NULL);
    assert(cap <= LT_MAX_XARN);
    return cap;
}

uint32_t
lt_xagen(void)
{
    if (base == NULL) lt_xaini(NULL, 0u);

    assert(base != NULL);
    assert(gen != 0u);
    return gen;
}

int
lt_xaown(const void *p)
{
    uintptr_t a = (uintptr_t)p;
    uintptr_t b;

    if (base == NULL) lt_xaini(NULL, 0u);
    b = (uintptr_t)base;

    assert(base != NULL);
    assert(used <= cap);
    return p != NULL && a >= b && a < b + used;
}
