/*
 * lt_mmd.c — one model's answer for a test, held against another's.
 *
 * A translation is right when the host permits exactly what the guest did.
 * Permitting fewer states is a missed optimisation and permitting more is a
 * wrong answer, so the two directions are separate findings.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_mm.h"

#include <assert.h>
#include <string.h>

/* ---- Where a model came from ---- */

const char *
lt_msrc(const char *model)
{
    assert(model != NULL);
    assert(lt_lm_nmodel > 0u);

    for (uint32_t i = 0; i < lt_lm_nmodel; i++)
        if (strcmp(lt_lm_model[i].name, model) == 0)
            return lt_lm_model[i].source;
    return NULL;
}

const char *
lt_msect(const char *model, const char *target)
{
    assert(model != NULL);
    assert(target != NULL);

    for (uint32_t i = 0; i < lt_lm_ngen; i++)
        if (strcmp(lt_lm_gen[i].model, model) == 0
            && strcmp(lt_lm_gen[i].target, target) == 0)
            return lt_lm_gen[i].sect;
    return NULL;
}

/* ---- Lookup ---- */

const lt_mallow_t *
lt_mfind(const char *model, const char *test, uint32_t pl)
{
    assert(model != NULL);
    assert(test != NULL);

    for (uint32_t i = 0; i < lt_lm_allown; i++) {
        const lt_mallow_t *a = &lt_lm_allow[i];

        if (a->place == (uint8_t)pl && strcmp(a->model, model) == 0
            && strcmp(a->test, test) == 0) return a;
    }
    return NULL;
}

const lt_mlow_t *
lt_mlfnd(const char *guest, const char *host, const char *test, uint32_t pl)
{
    assert(guest != NULL && host != NULL);
    assert(test != NULL);

    for (uint32_t i = 0; i < lt_lm_lown; i++) {
        const lt_mlow_t *l = &lt_lm_low[i];

        if (l->place == (uint8_t)pl && strcmp(l->guest, guest) == 0
            && strcmp(l->host, host) == 0 && strcmp(l->test, test) == 0)
            return l;
    }
    return NULL;
}

/* How many of a host's lowered tests reach a state the guest forbids. Zero is
 * the only answer that says the lowering preserves ordering on what was run. */

uint32_t
lt_mlout(const char *host)
{
    uint32_t n = 0u;

    assert(host != NULL);
    assert(lt_lm_lown < 4096u);

    for (uint32_t i = 0; i < lt_lm_lown; i++)
        if (strcmp(lt_lm_low[i].host, host) == 0
            && lt_lm_low[i].within == 0u) n++;
    return n;
}

/* ---- Containment ---- */

static int holds(const lt_mallow_t *a, const char *s)
{
    assert(a != NULL);
    assert(s != NULL);

    for (uint32_t i = 0; i < a->nstate; i++)
        if (strcmp(lt_lm_astate[a->istate + i], s) == 0) return 1;
    return 0;
}

static int within(const lt_mallow_t *a, const lt_mallow_t *b)
{
    assert(a != NULL);
    assert(b != NULL);

    for (uint32_t i = 0; i < a->nstate; i++)
        if (!holds(b, lt_lm_astate[a->istate + i])) return 0;
    return 1;
}

lt_mdiff_t
lt_mdiff(const char *from, const char *to, const char *test, uint32_t pl)
{
    const lt_mallow_t *a = lt_mfind(from, test, pl);
    const lt_mallow_t *b = lt_mfind(to, test, pl);
    int                ab, ba;

    assert(test != NULL);
    assert(pl < 3u);

    if (a == NULL || b == NULL) return LT_MD_ABSENT;
    ab = within(a, b);
    ba = within(b, a);
    if (ab && ba) return LT_MD_SAME;
    if (ab) return LT_MD_WEAKER;
    if (ba) return LT_MD_STRONGER;
    return LT_MD_APART;
}
