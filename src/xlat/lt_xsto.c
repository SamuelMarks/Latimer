/*
 * lt_xsto.c — the translation store.
 *
 * An index over the arena, and the same bytes on disk when a directory
 * is named. A miss is never an error and a bad stored file is never
 * allowed to change what a translation says.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_xsto.h"
#include "lt_why.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>

/* ---- State ---- */

typedef struct {
    lt_xkey_t      key;
    const uint8_t *rec;
    uint32_t       len;
} xent_t;

typedef struct {
    lt_xkey_t key;
    uint16_t  why;
    uint8_t   set;
} xadm_t;

static xent_t   ent[LT_MAX_XENT];
static uint32_t nent;
static xadm_t   adm[LT_MAX_XADM];
static uint32_t nadm;
static uint32_t wadm;
static char     sdir[LT_MAX_XDIR];
static uint32_t sflag;
static uint32_t nhit;
static uint32_t nmis;
static uint32_t nfls;
static uint8_t  stage[LT_X_MAXREC];

/* ---- Index ---- */

lt_res_t
lt_xsini(const char *dir, uint32_t flags)
{
    assert(LT_MAX_XENT != 0u);
    assert(LT_MAX_XDIR != 0u);

    nent = 0u; nhit = 0u; nmis = 0u; nfls = 0u;
    nadm = 0u; wadm = 0u;
    memset(adm, 0, sizeof adm);
    sflag = flags;
    sdir[0] = '\0';
    lt_xafls();

    if ((flags & LT_XF_DISK) == 0u) return LT_OK;
    if (dir == NULL || dir[0] == '\0' || strlen(dir) >= sizeof sdir) {
        sflag &= ~(uint32_t)LT_XF_DISK;
        return LT_W0(LT_W_XNOWRITE, LT_EBAD);
    }
    memcpy(sdir, dir, strlen(dir) + 1u);
    return LT_OK;
}

void
lt_xsclr(void)
{
    assert(nent <= LT_MAX_XENT);
    assert(LT_MAX_XENT != 0u);

    nent = 0u;
    nadm = 0u;
    wadm = 0u;
    memset(adm, 0, sizeof adm);
}

/* ---- Admission ---- */

void
lt_xadm(const lt_xkey_t *k, uint16_t why)
{
    uint32_t at;

    assert(k != NULL);
    assert(nadm <= LT_MAX_XADM);

    for (uint32_t i = 0u; i < nadm && i < LT_MAX_XADM; i++)
        if (adm[i].set != 0u && lt_xkeq(&adm[i].key, k)) {
            adm[i].why = why;
            return;
        }
    if (nadm < LT_MAX_XADM) {
        at = nadm++;
    } else {
        at   = wadm;
        wadm = (wadm + 1u) % LT_MAX_XADM;
    }
    adm[at].key = *k;
    adm[at].why = why;
    adm[at].set = 1u;
}

lt_xadr_t
lt_xadq(const lt_xkey_t *k, uint16_t *why)
{
    assert(k != NULL);
    assert(nadm <= LT_MAX_XADM);

    if (why != NULL) *why = 0u;
    for (uint32_t i = 0u; i < nadm && i < LT_MAX_XADM; i++) {
        if (adm[i].set == 0u || !lt_xkeq(&adm[i].key, k)) continue;
        if (why != NULL) *why = adm[i].why;
        return (adm[i].why == 0u) ? LT_XA_OK : LT_XA_NO;
    }
    return LT_XA_NONE;
}

uint32_t
lt_xadn(void)
{
    assert(nadm <= LT_MAX_XADM);
    assert(wadm < LT_MAX_XADM);

    return nadm;
}

static void xfls(void)
{
    assert(nent <= LT_MAX_XENT);
    assert(LT_MAX_XENT != 0u);

    lt_xafls();
    nent = 0u;
    nfls++;
}

static lt_res_t adopt(const lt_xkey_t *k, const uint8_t *p, uint32_t len)
{
    uint8_t *q;

    assert(k != NULL && p != NULL);
    assert(len >= LT_X_HLEN);

    if (len > (uint32_t)lt_xacap())
        return LT_WHY(LT_W_XTOOBIG, LT_EFULL, k->name, 0u, len,
                      (uint32_t)lt_xacap());
    if (nent >= LT_MAX_XENT) xfls();
    q = lt_xabmp(len, 8u);
    if (q == NULL) { xfls(); q = lt_xabmp(len, 8u); }
    if (q == NULL || nent >= LT_MAX_XENT)
        return LT_WHY(LT_W_XTOOBIG, LT_EFULL, k->name, 0u, len, nent);

    memcpy(q, p, len);
    ent[nent].key = *k;
    ent[nent].rec = q;
    ent[nent].len = len;
    nent++;
    return LT_OK;
}

/* ---- Disk ---- */

static uint32_t rdfile(const lt_xkey_t *k)
{
    char   path[LT_MAX_XPATH];
    FILE  *f;
    size_t n;

    assert(k != NULL);
    assert(sizeof stage == LT_X_MAXREC);

    if ((sflag & LT_XF_DISK) == 0u) return 0u;
    lt_xkpth(path, sizeof path, sdir, k);
    if (path[0] == '\0') return 0u;

    f = fopen(path, "rb");
    if (f == NULL) return 0u;
    n = fread(stage, 1u, sizeof stage, f);
    (void)fclose(f);
    return (uint32_t)n;
}

static void wrfile(const lt_xkey_t *k, const uint8_t *p, uint32_t len)
{
    char  path[LT_MAX_XPATH];
    FILE *f;

    assert(k != NULL && p != NULL);
    assert(len >= LT_X_HLEN);

    if ((sflag & LT_XF_DISK) == 0u) return;
    lt_xkpth(path, sizeof path, sdir, k);
    if (path[0] == '\0') { (void)LT_W1(LT_W_XNOWRITE, LT_EBAD, k->name); return; }

    f = fopen(path, "wb");
    if (f == NULL) { (void)LT_W1(LT_W_XNOWRITE, LT_EBAD, k->name); return; }
    if (fwrite(p, 1u, len, f) != len)
        (void)LT_W1(LT_W_XNOWRITE, LT_EBAD, k->name);
    if (fclose(f) != 0) (void)LT_W1(LT_W_XNOWRITE, LT_EBAD, k->name);
}

/* ---- Lookup ---- */

static lt_xsr_t fromdsk(lt_blk_t *b, const lt_xkey_t *k)
{
    lt_xkey_t got;
    uint32_t  n = rdfile(k);

    assert(b != NULL && k != NULL);
    assert(sizeof stage != 0u);

    if (n == 0u) return LT_XS_MISS;
    if (lt_xrrec(b, &got, stage, n) != LT_OK) return LT_XS_MISS;
    if (!lt_xkeq(&got, k)) {
        (void)LT_W1(LT_W_XBADFILE, LT_EBAD, k->name);
        return LT_XS_MISS;
    }
    (void)adopt(k, stage, n);
    return LT_XS_HIT;
}

lt_xsr_t
lt_xsget(lt_blk_t *b, const lt_xkey_t *k)
{
    lt_xkey_t got;

    assert(b != NULL && k != NULL);
    assert(nent <= LT_MAX_XENT);

    for (uint32_t i = 0; i < nent && i < LT_MAX_XENT; i++) {
        if (!lt_xkeq(&ent[i].key, k)) continue;
        if (lt_xrrec(b, &got, ent[i].rec, ent[i].len) != LT_OK) break;
        if (!lt_xkeq(&got, k)) break;
        nhit++;
        return LT_XS_HIT;
    }
    if (fromdsk(b, k) == LT_XS_HIT) { nhit++; return LT_XS_HIT; }
    nmis++;
    return LT_XS_MISS;
}

lt_res_t
lt_xsput(const lt_xkey_t *k, const lt_blk_t *b)
{
    uint32_t len = lt_xflen(b);
    lt_res_t rc;

    assert(k != NULL && b != NULL);
    assert(len >= LT_X_HLEN);

    if (len > sizeof stage)
        return LT_WHY(LT_W_XTOOBIG, LT_EFULL, k->name, 0u, len,
                      (uint32_t)sizeof stage);
    rc = lt_xwrec(stage, (uint32_t)sizeof stage, k, b);
    if (rc != LT_OK) return rc;

    rc = adopt(k, stage, len);
    if (rc != LT_OK) return rc;
    wrfile(k, stage, len);
    return LT_OK;
}

/* ---- Counters ---- */

uint32_t
lt_xsn(void)
{
    assert(nent <= LT_MAX_XENT);
    assert(LT_MAX_XENT != 0u);
    return nent;
}

uint32_t
lt_xshit(void)
{
    assert(nent <= LT_MAX_XENT);
    assert(LT_MAX_XENT != 0u);
    return nhit;
}

uint32_t
lt_xsmis(void)
{
    assert(nent <= LT_MAX_XENT);
    assert(LT_MAX_XENT != 0u);
    return nmis;
}

int
lt_xvfyon(void)
{
    assert(nent <= LT_MAX_XENT);
    assert(LT_MAX_XENT != 0u);
    return (sflag & LT_XF_VFY) != 0u;
}

uint32_t
lt_xsfls(void)
{
    assert(nent <= LT_MAX_XENT);
    assert(LT_MAX_XENT != 0u);
    return nfls;
}
