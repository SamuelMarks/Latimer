/*
 * tmdv.c — more than one device. Each carries its own identity, its own
 * doorbell aperture and its own handles, and nothing of one is reachable
 * through the other.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_kfd.h"
#include "lt_why.h"
#include "apert_ids.h"
#include "mmap_ids.h"
#include <stdint.h>
#include <string.h>

/* ---- Two slabs, so neither device's ranges can be the other's ---- */

#define MD_SLAB  (64u * 1024u)
#define MD_RING  4096u
#define MD_GPU2  0x1E1Fu
#define MD_FLAG  LT_KC_ALLOC_MEM_FLAGS_GTT

static uint8_t SLAB[LT_MAX_DEV][MD_SLAB] __attribute__((aligned(4096)));

static uint64_t at(uint32_t i, uint32_t off)
{
    return (uint64_t)(uintptr_t)(SLAB[i] + off);
}

/* ---- Bringing a pair up ---- */

static lt_res_t mdadd(uint32_t gpu, lt_dvst_t **d)
{
    return lt_dvadb(gpu, lt_dvnod(lt_dvix(0u))->tgt, LT_LAENE_HOST, d);
}

static lt_dvst_t *up(uint32_t i)
{
    lt_dvst_t *d = NULL;

    if (i == 0u) {
        th_dset("gfx1100:host");
        if (lt_dvini() != LT_OK) return NULL;
        d = lt_dvix(0u);
    } else if (mdadd(MD_GPU2 + i - 1u, &d) != LT_OK) {
        return NULL;
    }
    if (lt_dvacq(d, 1u) != LT_OK) return NULL;
    if (lt_dvrun(d, LT_KC_RUNTIME_ENABLE_MODE_ENABLE_MASK) != LT_OK)
        return NULL;
    return d;
}

static int pair(lt_dvst_t **a, lt_dvst_t **b)
{
    lt_wclr();
    memset(SLAB, 0, sizeof SLAB);
    *a = up(0u);
    *b = up(1u);
    return *a != NULL && *b != NULL;
}

static void mdv01(void)
{
    lt_dvst_t *a, *b;

    CHECK(pair(&a, &b));
    CHEQI(lt_dvn(), 2);
    CHNE(lt_dvnod(a)->gpu, lt_dvnod(b)->gpu);
    CHNE(lt_dvnod(a)->node, lt_dvnod(b)->node);
    CHECK(lt_dvsel(lt_dvnod(a)->gpu) == a);
    CHECK(lt_dvsel(lt_dvnod(b)->gpu) == b);
    CHECK(lt_dvix(0u) == a && lt_dvix(1u) == b);
    CHECK(lt_dvix(2u) == NULL);
    CHECK(lt_dvon(a) && lt_dvon(b));
    PASS();
}
TH_REG("mdv", 1, "two devices, two identities, each found by its own id", mdv01)

static void mdv02(void)
{
    lt_dvst_t *a, *b;
    uint64_t   da, db;

    CHECK(pair(&a, &b));
    da = lt_dvdbas(a);
    db = lt_dvdbas(b);
    CHNE(da, db);
    CHEQI(da >> 62, LT_MM_TYPE_DOORBELL);
    CHEQI(db >> 62, LT_MM_TYPE_DOORBELL);
    CHEQX((da >> 46) & 0xFFFFu, lt_dvnod(a)->gpu);
    CHEQX((db >> 46) & 0xFFFFu, lt_dvnod(b)->gpu);
    CHECK(da + LT_MM_DBELL_PAGE <= db || db + LT_MM_DBELL_PAGE <= da);
    CHNE(lt_dvmbas(a), lt_dvmbas(b));
    CHECK(lt_dvmbas(a) + lt_dvpool() <= lt_dvmbas(b));
    PASS();
}
TH_REG("mdv", 2, "the doorbell and mmap apertures of the two do not overlap",
       mdv02)

static void mdv03(void)
{
    lt_dvst_t *a, *b;
    uint64_t   ha = 0u, hb = 0u, ma = 0u, mb = 0u;

    CHECK(pair(&a, &b));
    CHEQI(lt_dvalc(a, at(0u, 0u), MD_SLAB, MD_FLAG, &ha, &ma), LT_OK);
    CHEQI(lt_dvalc(b, at(1u, 0u), MD_SLAB, MD_FLAG, &hb, &mb), LT_OK);
    CHNE(ha, hb);
    CHNE(ma, mb);
    CHEQX(ha >> 32, lt_dvnod(a)->gpu);
    CHEQX(hb >> 32, lt_dvnod(b)->gpu);
    CHECK(lt_dvbo(a, ha) != NULL && lt_dvbo(b, hb) != NULL);
    CHECK(lt_dvbo(a, hb) == NULL);
    CHECK(lt_dvbo(b, ha) == NULL);
    CHEQI(lt_dvnbo(a), 1);
    CHEQI(lt_dvnbo(b), 1);
    CHEQI(lt_dvfre(a, hb), LT_EBAD);
    CHEQI(lt_dvmap(b, ha), LT_EBAD);
    CHEQI(lt_dvfre(a, ha), LT_OK);
    CHEQI(lt_dvnbo(b), 1);
    PASS();
}
TH_REG("mdv", 3, "a handle from one device is not found in the other", mdv03)

static void mdv04(void)
{
    lt_dvst_t *a, *b;
    uint64_t   ha = 0u, hb = 0u, m = 0u, qa = 0u, qb = 0u;
    uint32_t   ia = 0u, ib = 0u;

    CHECK(pair(&a, &b));
    CHEQI(lt_dvalc(a, at(0u, 0u), MD_SLAB, MD_FLAG, &ha, &m), LT_OK);
    CHEQI(lt_dvalc(b, at(1u, 0u), MD_SLAB, MD_FLAG, &hb, &m), LT_OK);
    CHEQI(lt_dvmap(a, ha), LT_OK);
    CHEQI(lt_dvmap(b, hb), LT_OK);
    CHEQI(lt_dvqn(a, LT_KC_QUEUE_TYPE_COMPUTE_AQL, at(0u, 0u), MD_RING,
                  at(0u, MD_RING), at(0u, MD_RING + 8u), &ia, &qa), LT_OK);
    CHEQI(lt_dvqn(b, LT_KC_QUEUE_TYPE_COMPUTE_AQL, at(1u, 0u), MD_RING,
                  at(1u, MD_RING), at(1u, MD_RING + 8u), &ib, &qb), LT_OK);
    CHNE(qa, qb);
    CHECK(qa >= lt_dvdbas(a) && qa < lt_dvdbas(a) + LT_MM_DBELL_PAGE);
    CHECK(qb >= lt_dvdbas(b) && qb < lt_dvdbas(b) + LT_MM_DBELL_PAGE);
    CHEQI(lt_dvnq(a), 1);
    CHEQI(lt_dvnq(b), 1);
    CHECK(lt_dvq(a, ia) != NULL && lt_dvq(b, ib) != NULL);
    CHEQX(lt_dvq(a, ia)->gpu, lt_dvnod(a)->gpu);
    CHEQX(lt_dvq(b, ib)->gpu, lt_dvnod(b)->gpu);
    CHEQI(lt_dvqdb(a, qb, 0u), LT_EBAD);
    PASS();
}
TH_REG("mdv", 4, "each queue rings inside its own device's doorbell page",
       mdv04)

static void mdv05(void)
{
    lt_dvst_t *d = NULL;

    lt_wclr();
    th_dset("gfx1100:host");
    CHEQI(lt_dvini(), LT_OK);
    CHEQI(lt_dvn(), 1);
    CHEQI(mdadd(lt_dvnod(lt_dvix(0u))->gpu, &d), LT_EBAD);
    CHEQI(mdadd(0u, &d), LT_EBAD);
    CHEQI(mdadd(0x10000u, &d), LT_EBAD);
    for (uint32_t i = 1u; i < LT_MAX_DEV; i++)
        CHEQI(mdadd(MD_GPU2 + i, &d), LT_OK);
    CHEQI(lt_dvn(), LT_MAX_DEV);
    CHEQI(mdadd(0x2000u, &d), LT_EFULL);
    CHECK(lt_dvsel(0x2000u) == NULL);
    CHECK(lt_dvix(LT_MAX_DEV) == NULL);
    lt_dvrst();
    CHEQI(lt_dvn(), 0);
    CHECK(lt_dvix(0u) == NULL);
    CHECK(!lt_dvon(lt_dvix(0u)));
    PASS();
}
TH_REG("mdv", 5, "the array has a ceiling and no two devices share an id",
       mdv05)

static void mdv06(void)
{
    lt_dvst_t *a, *b;
    uint8_t    c[LT_KS_GET_CLOCK_COUNTERS];
    int        fd;

    CHECK(pair(&a, &b));
    fd = lt_kopen(LT_KFD_PATH);
    CHECK(fd > 0);

    memset(c, 0, sizeof c);
    lt_dvp64(c, LT_KF_GET_CLOCK_COUNTERS_GPU_ID, lt_dvnod(b)->gpu);
    CHEQI(lt_kioc(fd, lt_kfd_ioc[LT_KI_GET_CLOCK_COUNTERS].req, c), 0);
    CHNE(lt_dvclk(b), 0);
    CHEQI(lt_dvclk(a), 0);
    CHEQI(lt_dvg64(c, LT_KF_GET_CLOCK_COUNTERS_GPU_CLOCK_COUNTER),
          (long)lt_dvclk(b));

    lt_dvp64(c, LT_KF_GET_CLOCK_COUNTERS_GPU_ID, 0x4242u);
    CHEQI(lt_kioc(fd, lt_kfd_ioc[LT_KI_GET_CLOCK_COUNTERS].req, c),
          LT_KE_INVAL);
    CHEQI(lt_wat(lt_wn() - 1u)->code, LT_W_KBADGPU);
    (void)lt_kclos(fd);
    PASS();
}
TH_REG("mdv", 6, "an ioctl reaches the device its gpu id names", mdv06)

static void mdv07(void)
{
    lt_dvst_t *a, *b;
    uint8_t    p[LT_KS_GET_PROCESS_APERTURES];
    uint32_t   base = LT_KF_GET_PROCESS_APERTURES_PROCESS_APERTURES & 0xFFFFu;
    int        fd;

    CHECK(pair(&a, &b));
    fd = lt_kopen(LT_KFD_PATH);
    CHECK(fd > 0);

    memset(p, 0, sizeof p);
    CHEQI(lt_kioc(fd, lt_kfd_ioc[LT_KI_GET_PROCESS_APERTURES].req, p), 0);
    CHEQI(lt_dvg32(p, LT_KF_GET_PROCESS_APERTURES_NUM_OF_NODES), 2);
    CHEQX(lt_dvg32(p + base, LT_AP_APERT_GPU_ID), lt_dvnod(a)->gpu);
    CHEQX(lt_dvg32(p + base + LT_AP_Z_APERT, LT_AP_APERT_GPU_ID),
          lt_dvnod(b)->gpu);
    (void)lt_kclos(fd);
    PASS();
}
TH_REG("mdv", 7, "the apertures the runtime reads name every device", mdv07)
