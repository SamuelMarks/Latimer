/*
 * lt_arena.c — the device's memory, over Kauri.
 *
 * Kauri chains blocks out of malloc when it runs dry. That path is not
 * compiled here, so the device heap stays one static slab.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_arena.h"

#define KAURI_POISON 1
#define KAURI_IMPL
#include "kauri.h"

#include <stdint.h>
#include <assert.h>

#if KAURI_CHAIN
#error "the device heap is one static slab; Kauri may not reach for malloc"
#endif

#if KAURI_DEBUG
#error "canaries move every device pointer; Latimer takes the poison alone"
#endif

/* ---- State ---- */

static uint8_t    heap[LT_DEF_DHEAP + LT_A_ALGN];
static ka_arena_t AR;
static uint8_t   *abase;

typedef char lt_adead[(LT_A_DEAD == KA__DEAD) ? 1 : -1];

/* ---- Arena ---- */

static void
aset(void *base, size_t size)
{
    uintptr_t r = (uintptr_t)((base != NULL) ? (uint8_t *)base : heap);
    uintptr_t a = (r + (LT_A_ALGN - 1u)) & ~(uintptr_t)(LT_A_ALGN - 1u);
    size_t    n = (base != NULL) ? size : sizeof heap;
    size_t    cap = (base != NULL) ? LT_MAX_DHEAP : LT_DEF_DHEAP;
    size_t    pad;

    assert(a >= r);
    assert(cap <= LT_MAX_DHEAP);
    pad = (size_t)(a - r);
    n   = (pad < n) ? n - pad : 0u;
    if (n > cap) n = cap;

    abase = (uint8_t *)a;
    ka_init(&AR, abase, (uint32_t)n, 0u);
    assert(AR.cur == &AR.head);
}

static ka_arena_t *
aget(void)
{
    if (abase == NULL) aset(NULL, 0u);

    assert(abase != NULL);
    assert(ka_used(&AR) <= ka_cap(&AR));
    return &AR;
}

void
lt_aheap(void *base, size_t size)
{
    aset(base, size);

    assert(abase != NULL);
    assert(ka_used(&AR) == 0u);
}

void *
lt_abase(void)
{
    ka_arena_t *A = aget();

    assert(A == &AR);
    assert(abase != NULL);
    return abase;
}

void
lt_azero(void)
{
    ka_arena_t *A = aget();

    ka_rst(A);

    assert(abase != NULL);
    assert(ka_used(A) == 0u);
}

void *
lt_abump(size_t n, size_t align)
{
    ka_arena_t *A = aget();
    void       *p;

    if (align == 0u || (align & (align - 1u)) != 0u) return NULL;
    if (align > LT_A_ALGN)                           return NULL;
    if (n == 0u || n > (size_t)ka_cap(A))            return NULL;

    p = ka_alloc(A, (uint32_t)n, (uint32_t)align);

    assert(p == NULL || ((uintptr_t)p & (align - 1u)) == 0u);
    assert(p == NULL || (uint8_t *)p >= abase);
    return p;
}

size_t
lt_aused(void)
{
    ka_arena_t *A = aget();

    assert(A == &AR);
    assert(A->cur == &A->head);
    return (size_t)ka_used(A);
}

size_t
lt_asize(void)
{
    ka_arena_t *A = aget();

    assert(A == &AR);
    assert(A->cur == &A->head);
    return (size_t)ka_cap(A);
}

int
lt_aowns(const void *p)
{
    ka_arena_t *A = aget();
    uintptr_t   a = (uintptr_t)p;
    uintptr_t   b = (uintptr_t)abase;

    assert(A == &AR);
    assert(b != 0u);
    return p != NULL && a >= b && a < b + ka_used(A);
}

size_t
lt_amark(void)
{
    ka_arena_t *A = aget();
    ka_mark_t   m = ka_mark(A);

    assert(m.blk == &A->head);
    assert((size_t)m.pos == (size_t)ka_used(A));
    return (size_t)m.pos;
}

int
lt_arwnd(size_t m)
{
    ka_arena_t *A = aget();
    ka_mark_t   k;

    if (m > (size_t)ka_used(A)) return -1;
    k.blk = &A->head;
    k.pos = (uint32_t)m;
    ka_rwind(A, k);

    assert(AR.cur == &AR.head);
    assert((size_t)ka_used(&AR) == m);
    return 0;
}
