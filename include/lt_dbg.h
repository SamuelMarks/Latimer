/*
 * lt_dbg.h — stopping a translated kernel part of the way through.
 *
 * A budget of operations, spent one at a time, and what was left when the
 * run gave up.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_DBG_H
#define LT_DBG_H

#include "lt.h"

#define LT_DB_NOAT  0xFFFFFFFFu
#define LT_MAX_DFEN 2u

/* ---- src/dbg ---- */

void     lt_dbarm(int on);
int      lt_dbon(void);
void     lt_dbbud(int64_t n);
int64_t  lt_dbget(void);
void     lt_dbdon(int64_t left, uint32_t lane);
void     lt_dbins(uint32_t at);
void     lt_dbfnc(uint32_t k, uint64_t lo, uint64_t hi);
int      lt_dbfgt(uint32_t k, uint64_t *lo, uint64_t *hi);
void     lt_dbfen(int64_t left, uint32_t lane, uint32_t at);
uint64_t lt_dbran(void);
int      lt_dbhit(void);
int      lt_dbwld(void);
uint32_t lt_dblan(void);
uint32_t lt_dbop(void);

#endif /* LT_DBG_H */
