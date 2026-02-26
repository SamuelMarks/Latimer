/*
 * lt_arena.h — the device's memory.
 *
 * One fixed arena over Kauri, bump-allocated, shared by every side of the
 * virtual device. Nothing is freed, but a mark can be rewound.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_ARENA_H
#define LT_ARENA_H

#include <stddef.h>

/* ---- Ceilings ---- */

#ifdef LT_SHIM
#define LT_MAX_DHEAP  (2048u * 1024u * 1024u)
#define LT_DEF_DHEAP  (1536u * 1024u * 1024u)
#else
#define LT_MAX_DHEAP  (1024u * 1024u * 1024u)
#define LT_DEF_DHEAP  (192u * 1024u * 1024u)
#endif
#define LT_A_ALGN     4096u
#define LT_A_DEAD     0xDEu

/* ---- src/dev ---- */

void   lt_aheap(void *base, size_t size);
void  *lt_abase(void);
void   lt_azero(void);
void  *lt_abump(size_t n, size_t align);
size_t lt_aused(void);
size_t lt_asize(void);
int    lt_aowns(const void *p);
size_t lt_amark(void);
int    lt_arwnd(size_t m);

#endif /* LT_ARENA_H */
