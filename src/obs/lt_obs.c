/*
 * lt_obs.c — what Latimer saw while it ran.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_obs.h"
#include "lt_ir.h"
#include <assert.h>

/* ---- State ---- */

static lt_orec_t REC[LT_MAX_OBS];
static uint32_t  NREC;
static uint32_t  HEAD;
static uint64_t  TOT;
static uint64_t  LOST;
static uint32_t  ARM;
static uint16_t  LANE;

void
lt_oclr(void)
{
    assert(NREC <= LT_MAX_OBS);
    assert(HEAD < LT_MAX_OBS);

    NREC = 0u;
    HEAD = 0u;
    TOT  = 0u;
    LOST = 0u;
    LANE = 0u;
}

/* ---- What is being watched ---- */

void
lt_oarm(uint32_t cls)
{
    assert(cls <= LT_OC_ALL);
    assert(NREC <= LT_MAX_OBS);

    ARM = cls & LT_OC_ALL;
}

uint32_t
lt_omask(void)
{
    assert(ARM <= LT_OC_ALL);
    assert(NREC <= LT_MAX_OBS);

    return ARM;
}

int
lt_oon(uint16_t ev)
{
    uint32_t c;

    assert(ARM <= LT_OC_ALL);
    assert(lt_obs_evn > 0u);

    if (ARM == 0u) return 0;
    c = lt_ocls(ev);
    return (c != 0u && (ARM & c) != 0u) ? 1 : 0;
}

/* ---- Writing ---- */

void
lt_olane(uint32_t lane)
{
    assert(NREC <= LT_MAX_OBS);
    assert(lane <= 0xFFFFu);

    LANE = (uint16_t)lane;
}

void
lt_oput(uint16_t ev, uint32_t at, uint64_t a, uint64_t b)
{
    lt_orec_t *r;

    assert(HEAD < LT_MAX_OBS);
    assert(NREC <= LT_MAX_OBS);

    if (!lt_oon(ev)) return;

    TOT++;
    if (NREC == LT_MAX_OBS) LOST++;
    else                    NREC++;

    r = &REC[HEAD];
    HEAD = (HEAD + 1u) % LT_MAX_OBS;

    r->ev   = ev;
    r->lane = LANE;
    r->at   = at;
    r->a    = a;
    r->b    = b;
}

void
lt_olose(uint64_t n)
{
    assert(NREC <= LT_MAX_OBS);
    assert(TOT >= LOST);

    TOT  += n;
    LOST += n;
}

void
lt_odrn(const lt_otrc_t *r, uint32_t n)
{
    uint16_t keep = LANE;

    assert(r != NULL || n == 0u);
    assert(n <= LT_MAX_OTRC);

    for (uint32_t k = 0; k < n; k++) {
        lt_olane(r[k].lane);
        lt_oput(LT_O_STEP, r[k].w & 0xFFFFu, (r[k].w >> 16) & 0xFFu,
                (r[k].w >> 24) & 0xFFu);
    }
    LANE = keep;
}

/* ---- Reading ---- */

uint32_t
lt_on(void)
{
    assert(NREC <= LT_MAX_OBS);
    assert(HEAD < LT_MAX_OBS);

    return NREC;
}

uint64_t
lt_otot(void)
{
    assert(NREC <= LT_MAX_OBS);
    assert(TOT >= LOST);

    return TOT;
}

uint64_t
lt_olost(void)
{
    assert(NREC <= LT_MAX_OBS);
    assert(TOT >= LOST);

    return LOST;
}

const lt_orec_t *
lt_oat(uint32_t k)
{
    uint32_t i;

    assert(NREC <= LT_MAX_OBS);
    assert(HEAD < LT_MAX_OBS);

    if (k >= NREC) return NULL;
    i = (HEAD + LT_MAX_OBS - NREC + k) % LT_MAX_OBS;
    return &REC[i];
}

/* ---- Vocabulary ---- */

static const lt_omsg_t *find(uint16_t ev)
{
    assert(lt_obs_ev != NULL);
    assert(lt_obs_evn > 0u);

    for (uint32_t k = 0; k < lt_obs_evn; k++)
        if (lt_obs_ev[k].ev == ev) return &lt_obs_ev[k];
    return NULL;
}

const char *
lt_oname(uint16_t ev)
{
    const lt_omsg_t *m = find(ev);

    assert(lt_obs_evn > 0u);
    assert(NREC <= LT_MAX_OBS);

    return m != NULL ? m->name : "?";
}

const char *
lt_otext(uint16_t ev)
{
    const lt_omsg_t *m = find(ev);

    assert(lt_obs_evn > 0u);
    assert(NREC <= LT_MAX_OBS);

    return m != NULL ? m->text : "no such event";
}

uint32_t
lt_ocls(uint16_t ev)
{
    const lt_omsg_t *m = find(ev);

    assert(lt_obs_evn > 0u);
    assert(NREC <= LT_MAX_OBS);

    return m != NULL ? m->cls : 0u;
}

/* ---- Dump ---- */

void
lt_odump(FILE *f)
{
    assert(f != NULL);
    assert(NREC <= LT_MAX_OBS);

    if (NREC == 0u) { fprintf(f, "obs: nothing seen\n"); return; }

    for (uint32_t k = 0; k < NREC; k++) {
        const lt_orec_t *r = lt_oat(k);

        fprintf(f, "obs: %-7s lane %-4u at %#010x  ",
                lt_oname(r->ev), r->lane, r->at);
        if (r->ev == LT_O_STEP)
            fprintf(f, "%s.%s\n", lt_irnm((uint32_t)r->a),
                    lt_itnm((uint32_t)r->b));
        else
            fprintf(f, "%016llx %016llx\n",
                    (unsigned long long)r->a, (unsigned long long)r->b);
    }
    if (LOST != 0u)
        fprintf(f, "obs: %llu of %llu not kept\n",
                (unsigned long long)LOST, (unsigned long long)TOT);
}
