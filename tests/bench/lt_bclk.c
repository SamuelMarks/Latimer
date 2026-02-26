/*
 * lt_bclk.c — reading the clock, and finding out how coarse it is.
 *
 * (c) 2026 Zane Hambly.
 */

#define _POSIX_C_SOURCE 200809L
#include "lt_bclk.h"
#include "lt_why.h"
#include <assert.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif

/* ---- Ceilings ---- */

#define B_PROBE  64u
#define B_SPIN   4000000u

/* ---- State ---- */

static double NSPER;
static double GRAIN;
static int    READY;

/* ---- The primitive ---- */

static uint64_t raw(void)
{
#ifdef _WIN32
    LARGE_INTEGER t;

    if (QueryPerformanceCounter(&t) == 0) return 0u;
    return (uint64_t)t.QuadPart;
#else
    struct timespec t;

    if (clock_gettime(CLOCK_MONOTONIC, &t) != 0) return 0u;
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec;
#endif
}

const char *
lt_bsrc(void)
{
    assert(NSPER >= 0.0);
    assert(GRAIN >= 0.0);

#ifdef _WIN32
    return "QueryPerformanceCounter";
#else
    return "clock_gettime(CLOCK_MONOTONIC)";
#endif
}

/* ---- What the smallest step actually is ---- */

static double probe(void)
{
    double g = 0.0;

    assert(NSPER > 0.0);
    assert(READY == 0);

    for (uint32_t k = 0; k < B_PROBE; k++) {
        uint64_t a = raw();
        uint64_t b = a;
        uint32_t n = 0u;
        double   d;

        while (b == a && n < B_SPIN) { b = raw(); n++; }
        if (b <= a) continue;
        d = (double)(b - a) * NSPER;
        if (g == 0.0 || d < g) g = d;
    }
    return g;
}

/* ---- Starting up ---- */

lt_res_t
lt_bcini(void)
{
#ifdef _WIN32
    LARGE_INTEGER f;
#else
    struct timespec r;
#endif

    assert(READY == 0);
    assert(GRAIN == 0.0);

#ifdef _WIN32
    if (QueryPerformanceFrequency(&f) == 0 || f.QuadPart <= 0)
        return LT_W1(LT_W_NOCLOCK, LT_EISA, lt_bsrc());
    NSPER = 1.0e9 / (double)f.QuadPart;
#else
    if (clock_gettime(CLOCK_MONOTONIC, &r) != 0)
        return LT_W1(LT_W_NOCLOCK, LT_EISA, lt_bsrc());
    NSPER = 1.0;
#endif
    GRAIN = probe();
    if (GRAIN <= 0.0) return LT_W1(LT_W_NOCLOCK, LT_EISA, lt_bsrc());
    READY = 1;
    return LT_OK;
}

/* ---- Reading it ---- */

uint64_t
lt_bnow(void)
{
    assert(READY != 0);
    assert(NSPER > 0.0);

    return raw();
}

double
lt_bgrn(void)
{
    assert(READY != 0);
    assert(GRAIN > 0.0);

    return GRAIN;
}

lt_res_t
lt_bdur(uint64_t a, uint64_t b, double *ns)
{
    assert(ns != NULL);
    assert(READY != 0);

    if (b < a)
        return LT_WHY(LT_W_CLKBACK, LT_EBAD, lt_bsrc(), 0u,
                      (uint32_t)(a >> 32), (uint32_t)(b >> 32));
    *ns = (double)(b - a) * NSPER;
    return LT_OK;
}
