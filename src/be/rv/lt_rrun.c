/*
 * lt_rrun.c — running what was just emitted, on an RV64 host.
 *
 * The code buffer is static and aligned to the page at run time, so
 * becoming executable is a protection change rather than an allocation.
 *
 * RISC-V does not keep its caches coherent with instruction fetch. The
 * unprivileged manual, chapter 6, "Zifencei" Extension for
 * Instruction-Fetch Fence, Version 2.0, gives FENCE.I as the only
 * standard mechanism, and says two things about it. It orders the hart's
 * own stores against the hart's own fetches, and nothing else: "FENCE.I
 * does not ensure that other RISC-V harts' instruction fetches will
 * observe the local hart's stores in a multiprocessor system. To make a
 * store to instruction memory visible to all RISC-V harts, the writing
 * hart also has to execute a data FENCE before requesting that all remote
 * RISC-V harts execute a FENCE.I." And the same chapter records that the
 * Linux ABI removed FENCE.I from user level for exactly this reason,
 * because the scheduler may move the thread to a different hart between
 * the fence and the fetch.
 *
 * So the sequence here is a data FENCE, then the kernel's own
 * riscv_flush_icache over all harts, then the protection change. The bare
 * FENCE.I stays as the fallback for a hart that has no such kernel, where
 * it is right as long as the thread does not migrate.
 *
 * (c) 2026 Zane Hambly.
 */

#if defined(__riscv)
#define _GNU_SOURCE
#endif

#include "lt_rv.h"
#include "lt_obs.h"
#include "lt_dbg.h"
#include "lt_why.h"
#include <string.h>
#include <assert.h>

#if defined(__riscv)
#include <sys/mman.h>
#include <unistd.h>
#endif
#if defined(__riscv) && defined(__linux__)
#include <sys/syscall.h>
#endif

#define LT_PAGE  65536u

#if defined(__riscv) && defined(__linux__) && !defined(__NR_riscv_flush_icache)
#define __NR_riscv_flush_icache 259
#endif

static uint32_t pool[LT_MAX_RCODE + LT_PAGE / 4u];
static uint32_t held;
static const lt_rmod_t *warm;
static uint64_t slab[LT_MAX_RSLAB / 8u];
static uint64_t accf[LT_MAX_XACC / 8u];
static lt_otrc_t tbuf[LT_MAX_OTRC];
static uint32_t wgen;

static size_t pgsz(void)
{
    size_t pg = 0u;

#if defined(__riscv)
    long r = sysconf(_SC_PAGESIZE);

    if (r > 0) pg = (size_t)r;
#endif
    if (pg == 0u || pg > LT_PAGE) pg = LT_PAGE;
    return pg;
}

static uint32_t *base(void)
{
    uintptr_t p  = (uintptr_t)pool;
    uintptr_t pg = (uintptr_t)pgsz();

    return (uint32_t *)((p + pg - 1u) & ~(pg - 1u));
}

static int host(void)
{
#if defined(__riscv) && (__riscv_xlen == 64)
    return 1;
#else
    return 0;
#endif
}

static size_t span(uint32_t n)
{
    size_t pg = pgsz();

    return ((size_t)n * 4u + pg - 1u) & ~(pg - 1u);
}

#if defined(__riscv)

static void dfence(void)
{
    __asm__ __volatile__("fence rw,rw" ::: "memory");
}

static void icoh(size_t len)
{
#if defined(__linux__)
    long r = syscall(__NR_riscv_flush_icache, (long)(uintptr_t)base(),
                     (long)((uintptr_t)base() + len), 0L);

    if (r == 0) return;
#else
    (void)len;
#endif
    __asm__ __volatile__("fence.i" ::: "memory");
}

#endif

static int arm(uint32_t n)
{
    size_t len = span(n);

#if defined(__riscv)
    dfence();
    if (mprotect(base(), len, PROT_READ | PROT_EXEC) != 0) return 0;
    icoh(len);
    return 1;
#else
    (void)len;
    return 0;
#endif
}

static int disarm(uint32_t n)
{
    size_t len = span(n);

#if defined(__riscv)
    return mprotect(base(), len, PROT_READ | PROT_WRITE) == 0;
#else
    (void)len;
    return 0;
#endif
}

static void call(const lt_lnch_t *l)
{
#if defined(__riscv)
    union { uint32_t *p; lt_rkfn_t f; } u;

    u.p = base();
    u.f(l);
#else
    (void)l;
#endif
}

static lt_res_t room(const lt_rmod_t *m, lt_lnch_t *l)
{
    uint64_t ln, w, need;

    for (uint32_t k = 0; k < 3u; k++)
        if (l->lsz[k] == 0u) l->lsz[k] = 1u;

    ln   = (uint64_t)l->lsz[0] * l->lsz[1] * l->lsz[2];
    w    = (m->wlan != 0u) ? (uint64_t)m->wlan : 1u;
    need = ((ln + w - 1u) / w) * w * m->stride + m->smem + l->dsh;

    if (need > LT_MAX_RSLAB)
        return LT_WHY(LT_W_TOOLANE, LT_EFULL, NULL, 0u,
                      (uint32_t)ln, m->stride);
    if (l->acc  == 0u) l->acc  = (uint64_t)(uintptr_t)accf;
    if (l->slab == 0u) l->slab = (uint64_t)(uintptr_t)slab;
    if (l->slab == (uint64_t)(uintptr_t)slab) memset(slab, 0, (size_t)need);
    return LT_OK;
}

lt_res_t
lt_rrun(const lt_rmod_t *m, lt_lnch_t *l)
{
    lt_res_t r;

    assert(m != NULL && l != NULL);
    assert(m->clen <= LT_MAX_RCODE);

    lt_rhfn(l);

    if (!host())                                 return LT_EISA;
    if (m->clen == 0u || m->clen > LT_MAX_RCODE) return LT_EBAD;
    if (m->nerr != 0u)                           return LT_EBAD;

    r = room(m, l);
    if (r != LT_OK) return r;

    if (warm != m || wgen != m->gen) {
        if (held != 0u && !disarm(held)) return LT_EBAD;
        held = 0u;
        warm = NULL;

        memcpy(base(), m->code, (size_t)m->clen * 4u);
        if (!arm(m->clen)) return LT_EBAD;
        held = m->clen;
        warm = m;
        wgen = m->gen;
    }

    l->ocur  = (uint64_t)(uintptr_t)tbuf;
    l->oend  = l->ocur + (uint64_t)sizeof tbuf;
    l->obud  = lt_dbget();
    l->olane = 0u;
    l->trap  = -1;
    l->xres  = 0u;

    call(l);
    lt_dbdon(l->obud, (uint32_t)l->olane);
    if (l->trap >= 0)
        return LT_WHY(LT_W_TRAPPED, LT_EBAD, NULL, (uint32_t)l->trap,
                      (uint32_t)l->olane, 0u);

    if (m->otrc != 0u) {
        uint64_t n = (l->ocur - (uint64_t)(uintptr_t)tbuf) / sizeof tbuf[0];

        if (n > LT_MAX_OTRC) { lt_olose(n - LT_MAX_OTRC); n = LT_MAX_OTRC; }
        lt_odrn(tbuf, (uint32_t)n);
    }
    return LT_OK;
}
