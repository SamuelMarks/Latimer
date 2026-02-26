/*
 * lt_dbg.c — stopping a translated kernel part of the way through.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_dbg.h"
#include <assert.h>

/* ---- State ---- */

static int      ARM;
static int64_t  BUD;
static int64_t  REM;
static int      HIT;
static int      WILD;
static uint64_t STOP;
static uint32_t LANE;
static uint32_t AT = LT_DB_NOAT;
static uint64_t FLO[LT_MAX_DFEN];
static uint64_t FHI[LT_MAX_DFEN];

void
lt_dbarm(int on)
{
    assert(BUD >= 0 || ARM == 0);
    assert(REM >= -1);

    ARM  = (on != 0);
    BUD  = 0;
    REM  = 0;
    HIT  = 0;
    WILD = 0;
    STOP = 0u;
    LANE = 0u;
    AT   = LT_DB_NOAT;
    for (uint32_t k = 0; k < LT_MAX_DFEN; k++) { FLO[k] = 0u; FHI[k] = 0u; }
}

int
lt_dbon(void)
{
    assert(ARM == 0 || ARM == 1);
    assert(REM >= -1);

    return ARM;
}

/* ---- The budget ---- */

void
lt_dbbud(int64_t n)
{
    assert(n >= 0);
    assert(ARM == 0 || ARM == 1);

    BUD  = n;
    REM  = n;
    HIT  = 0;
    WILD = 0;
    STOP = 0u;
    LANE = 0u;
    AT   = LT_DB_NOAT;
}

int64_t
lt_dbget(void)
{
    assert(ARM == 0 || ARM == 1);
    assert(REM >= -1);

    return ARM ? REM : INT64_MAX;
}

void
lt_dbdon(int64_t left, uint32_t lane)
{
    assert(ARM == 0 || ARM == 1);
    assert(REM >= -1);

    if (!ARM) return;
    if (left < 0) { HIT = 1; REM = -1; LANE = lane; }
    else            REM = left;
}

void
lt_dbins(uint32_t at)
{
    assert(ARM == 0 || ARM == 1);
    assert(HIT == 0 || HIT == 1);

    if (ARM && HIT && AT == LT_DB_NOAT) AT = at;
}

/* ---- The fence ---- */

void
lt_dbfnc(uint32_t k, uint64_t lo, uint64_t hi)
{
    assert(ARM == 0 || ARM == 1);
    assert(LT_MAX_DFEN > 0u);

    if (k >= LT_MAX_DFEN || hi < lo) return;
    FLO[k] = lo;
    FHI[k] = hi;
}

int
lt_dbfgt(uint32_t k, uint64_t *lo, uint64_t *hi)
{
    assert(lo != NULL && hi != NULL);
    assert(ARM == 0 || ARM == 1);

    if (!ARM || k >= LT_MAX_DFEN || FHI[k] == 0u) return 0;
    *lo = FLO[k];
    *hi = FHI[k];
    return 1;
}

void
lt_dbfen(int64_t left, uint32_t lane, uint32_t at)
{
    assert(ARM == 0 || ARM == 1);
    assert(BUD >= 0);

    if (!ARM || HIT) return;
    HIT  = 1;
    WILD = 1;
    STOP = (left >= 0 && left < BUD) ? (uint64_t)(BUD - left - 1) : 0u;
    REM  = -1;
    LANE = lane;
    AT   = at;
}

/* ---- What happened ---- */

uint64_t
lt_dbran(void)
{
    assert(BUD >= 0);
    assert(REM >= -1);

    if (WILD) return STOP;
    return (uint64_t)(REM < 0 ? BUD : BUD - REM);
}

int
lt_dbhit(void)
{
    assert(HIT == 0 || HIT == 1);
    assert(REM >= -1);

    return HIT;
}

int
lt_dbwld(void)
{
    assert(WILD == 0 || WILD == 1);
    assert(WILD == 0 || HIT == 1);

    return WILD;
}

uint32_t
lt_dblan(void)
{
    assert(HIT == 0 || HIT == 1);
    assert(REM >= -1);

    return LANE;
}

uint32_t
lt_dbop(void)
{
    assert(HIT == 0 || HIT == 1);
    assert(HIT == 1 || AT == LT_DB_NOAT);

    return AT;
}
