/*
 * thsa.c — the virtual device, HSA side.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_cfg.h"
#include "lt_hsa.h"
#include "lt_ent.h"
#include "lt_laene.h"
#include "lt_why.h"
#include "gcn_tgt.h"
#include "sig_ids.h"
#include "kfd_ids.h"
#include <stdlib.h>
#include <string.h>

hsa_status_t hsa_amd_memory_lock(void);

#define TH_N     16u
#define TH_LANE  8u
#define TH_GPU0  0x1E1Eu

static uint8_t HSACO[8192];
static size_t  HSACON;

static hsa_agent_t           AG, AGS[LT_MAX_DEV];
static hsa_region_t          RK, RC;
static hsa_amd_memory_pool_t PK;
static hsa_status_t          QERR;
static int                   NERR;
static uint32_t              NAG;

static lt_dvst_t *dv(uint32_t i)
{
    return lt_dvix(i);
}

static int owns(uint32_t i, const void *p, uint64_t n)
{
    return lt_dvat(dv(i), (uint64_t)(uintptr_t)p, n) != NULL;
}

static int fixture(void)
{
    FILE *f = fopen("tests/fixtures/tri_vadd.hsaco", "rb");

    if (f == NULL) return 0;
    HSACON = fread(HSACO, 1u, sizeof HSACO, f);
    fclose(f);
    return HSACON > 0u && HSACON < sizeof HSACO;
}

static hsa_status_t gpucb(hsa_agent_t a, void *d)
{
    uint32_t t = 99u;

    (void)d;
    hsa_agent_get_info(a, HSA_AGENT_INFO_DEVICE, &t);
    if (t != HSA_DEVICE_TYPE_GPU) return HSA_STATUS_SUCCESS;
    AG = a;
    return HSA_STATUS_INFO_BREAK;
}

static hsa_status_t regcb(hsa_region_t r, void *d)
{
    uint32_t seg = 99u, fl = 0u;

    (void)d;
    hsa_region_get_info(r, HSA_REGION_INFO_SEGMENT, &seg);
    if (seg != HSA_REGION_SEGMENT_GLOBAL) return HSA_STATUS_SUCCESS;
    hsa_region_get_info(r, HSA_REGION_INFO_GLOBAL_FLAGS, &fl);
    if (fl & HSA_REGION_GLOBAL_FLAG_KERNARG)        RK = r;
    if (fl & HSA_REGION_GLOBAL_FLAG_COARSE_GRAINED) RC = r;
    return HSA_STATUS_SUCCESS;
}

static hsa_status_t poolcb(hsa_amd_memory_pool_t p, void *d)
{
    uint32_t seg = 99u, fl = 0u;

    (void)d;
    hsa_amd_memory_pool_get_info(p, HSA_AMD_MEMORY_POOL_INFO_SEGMENT, &seg);
    if (seg != HSA_AMD_SEGMENT_GLOBAL) return HSA_STATUS_SUCCESS;
    hsa_amd_memory_pool_get_info(p, HSA_AMD_MEMORY_POOL_INFO_GLOBAL_FLAGS, &fl);
    if (fl & HSA_AMD_MEMORY_POOL_GLOBAL_FLAG_FINE_GRAINED) {
        PK = p;
        return HSA_STATUS_INFO_BREAK;
    }
    return HSA_STATUS_SUCCESS;
}

static hsa_amd_memory_pool_t PS;

static hsa_status_t syscb(hsa_amd_memory_pool_t pl, void *d)
{
    uint32_t fl = 0u, all = 0u;

    (void)d;
    hsa_amd_memory_pool_get_info(pl, HSA_AMD_MEMORY_POOL_INFO_GLOBAL_FLAGS, &fl);
    hsa_amd_memory_pool_get_info(pl, HSA_AMD_MEMORY_POOL_INFO_ACCESSIBLE_BY_ALL,
                                 &all);
    if ((fl & HSA_AMD_MEMORY_POOL_GLOBAL_FLAG_FINE_GRAINED) && (all & 0xFFu)) {
        PS = pl;
        return HSA_STATUS_INFO_BREAK;
    }
    return HSA_STATUS_SUCCESS;
}

static int syspool(hsa_agent_t a)
{
    PS.handle = 0u;
    return hsa_amd_agent_iterate_memory_pools(a, syscb, NULL)
        == HSA_STATUS_INFO_BREAK && PS.handle != 0u;
}

static void qcb(hsa_status_t st, hsa_queue_t *q, void *d)
{
    (void)q; (void)d;
    QERR = st;
    NERR++;
}

static hsa_status_t allcb(hsa_agent_t a, void *d)
{
    (void)d;
    if (NAG < LT_MAX_DEV) AGS[NAG] = a;
    NAG++;
    return HSA_STATUS_SUCCESS;
}

static int wire(void)
{
    AG.handle = 0u; RK.handle = 0u; RC.handle = 0u; PK.handle = 0u;
    NAG = 0u; QERR = 0u; NERR = 0;
    memset(AGS, 0, sizeof AGS);
    if (hsa_init() != HSA_STATUS_SUCCESS) return 0;
    if (hsa_iterate_agents(allcb, NULL) != HSA_STATUS_SUCCESS) return 0;
    if (hsa_iterate_agents(gpucb, NULL) != HSA_STATUS_INFO_BREAK) return 0;
    if (hsa_agent_iterate_regions(AG, regcb, NULL) != HSA_STATUS_SUCCESS) return 0;
    if (hsa_amd_agent_iterate_memory_pools(AG, poolcb, NULL) != HSA_STATUS_INFO_BREAK) return 0;
    return AG.handle != 0u && RK.handle != 0u && RC.handle != 0u && PK.handle != 0u;
}

static int boot(void)
{
    lt_laene_reset();
    th_dset(LT_HSA_GFX ":host");
    return wire();
}

static int bootn(uint32_t n)
{
    lt_dvst_t *d = NULL;

    lt_laene_reset();
    for (uint32_t i = 0u; i < n; i++)
        if (lt_laene_add(TH_GPU0 + i, (uint32_t)LT_G_GFX1100, LT_LAENE_HOST,
                         &d) != LT_OK)
            return 0;
    return wire();
}

static int agentn(hsa_agent_t a, hsa_region_t *kr, hsa_amd_memory_pool_t *pl)
{
    RK.handle = 0u; RC.handle = 0u; PK.handle = 0u;
    if (hsa_agent_iterate_regions(a, regcb, NULL) != HSA_STATUS_SUCCESS)
        return 0;
    if (hsa_amd_agent_iterate_memory_pools(a, poolcb, NULL)
        != HSA_STATUS_INFO_BREAK) return 0;
    *kr = RK;
    *pl = PK;
    return RK.handle != 0u && PK.handle != 0u;
}

static uint16_t header(uint32_t type, uint32_t barrier, uint32_t acq, uint32_t rel)
{
    return (uint16_t)((type << HSA_PACKET_HEADER_TYPE)
                    | (barrier << HSA_PACKET_HEADER_BARRIER)
                    | (acq << HSA_PACKET_HEADER_SCACQUIRE_FENCE_SCOPE)
                    | (rel << HSA_PACKET_HEADER_SCRELEASE_FENCE_SCOPE));
}

static void *slot(hsa_queue_t *q, uint64_t idx)
{
    return (uint8_t *)q->base_address + (idx & (q->size - 1u)) * 64u;
}

static void barrier(hsa_queue_t *q, uint64_t idx, hsa_signal_t cs,
                    const hsa_signal_t *deps, int any)
{
    hsa_barrier_and_packet_t p;

    memset(&p, 0, sizeof p);
    if (deps != NULL) memcpy(p.dep_signal, deps, sizeof p.dep_signal);
    p.completion_signal = cs;
    p.header = header(any ? HSA_PACKET_TYPE_BARRIER_OR : HSA_PACKET_TYPE_BARRIER_AND,
                      1u, HSA_FENCE_SCOPE_SYSTEM, HSA_FENCE_SCOPE_SYSTEM);
    memcpy(slot(q, idx), &p, sizeof p);
    hsa_queue_store_write_index_relaxed(q, idx + 1u);
}

static void dispatch(hsa_queue_t *q, uint64_t idx, uint64_t kobj, void *karg,
                     hsa_signal_t cs)
{
    hsa_kernel_dispatch_packet_t p;

    memset(&p, 0, sizeof p);
    p.setup            = (uint16_t)(1u << HSA_KERNEL_DISPATCH_PACKET_SETUP_DIMENSIONS);
    p.workgroup_size_x = TH_LANE;
    p.workgroup_size_y = 1u;
    p.workgroup_size_z = 1u;
    p.grid_size_x      = TH_N;
    p.grid_size_y      = 1u;
    p.grid_size_z      = 1u;
    p.kernel_object    = kobj;
    p.kernarg_address  = karg;
    p.completion_signal = cs;
    p.header = header(HSA_PACKET_TYPE_KERNEL_DISPATCH, 1u,
                      HSA_FENCE_SCOPE_SYSTEM, HSA_FENCE_SCOPE_SYSTEM);
    memcpy(slot(q, idx), &p, sizeof p);
    hsa_queue_store_write_index_relaxed(q, idx + 1u);
}

static int kernon(hsa_agent_t a, hsa_executable_t *exe,
                  hsa_executable_symbol_t *sym)
{
    hsa_code_object_reader_t rdr;

    if (!fixture()) return 0;
    if (hsa_code_object_reader_create_from_memory(HSACO, HSACON, &rdr) != HSA_STATUS_SUCCESS) return 0;
    if (hsa_executable_create_alt(HSA_PROFILE_FULL, HSA_DEFAULT_FLOAT_ROUNDING_MODE_DEFAULT, NULL, exe) != HSA_STATUS_SUCCESS) return 0;
    if (hsa_executable_load_agent_code_object(*exe, a, rdr, NULL, NULL) != HSA_STATUS_SUCCESS) return 0;
    if (hsa_executable_freeze(*exe, NULL) != HSA_STATUS_SUCCESS) return 0;
    if (hsa_executable_get_symbol_by_name(*exe, "vector_add.kd", &a, sym) != HSA_STATUS_SUCCESS) return 0;
    return hsa_code_object_reader_destroy(rdr) == HSA_STATUS_SUCCESS;
}

static int kernel(hsa_executable_t *exe, hsa_executable_symbol_t *sym)
{
    return kernon(AG, exe, sym);
}

/* ---- Three vectors and their arguments, all on the one agent ---- */

typedef struct {
    float    *a, *b, *c;
    uint64_t *ka;
    uint64_t  kobj;
} th_work_t;

static int lend(hsa_agent_t ag, uint64_t kobj, th_work_t *w)
{
    hsa_region_t          kr = { 0u };
    hsa_amd_memory_pool_t pl = { 0u };
    void                 *v[4] = { NULL, NULL, NULL, NULL };

    if (!agentn(ag, &kr, &pl)) return 0;
    for (uint32_t i = 0u; i < 3u; i++)
        if (hsa_memory_allocate(kr, TH_N * sizeof(float), &v[i])
            != HSA_STATUS_SUCCESS) return 0;
    if (hsa_amd_memory_pool_allocate(pl, 40u, 0u, &v[3]) != HSA_STATUS_SUCCESS)
        return 0;

    w->a = v[0]; w->b = v[1]; w->c = v[2];
    w->ka = v[3];
    w->kobj = kobj;
    for (uint32_t k = 0u; k < TH_N; k++) {
        w->a[k] = (float)k;
        w->b[k] = (float)(2u * k);
        w->c[k] = -1.0f;
    }
    w->ka[0] = (uint64_t)(uintptr_t)w->a;
    w->ka[1] = (uint64_t)(uintptr_t)w->b;
    w->ka[2] = (uint64_t)(uintptr_t)w->c;
    w->ka[3] = TH_N;
    w->ka[4] = TH_LANE;
    return 1;
}

static int added(const th_work_t *w)
{
    for (uint32_t k = 0u; k < TH_N; k++)
        if (w->c[k] != w->a[k] + w->b[k]) return 0;
    return 1;
}

static void hsa01(void)
{
    hsa_agent_t bad = { 7u };
    hsa_isa_t   isa = { 0u };
    char        n[64];
    uint32_t    v = 0u;
    uint16_t    wg[3] = { 0u, 0u, 0u };

    CHEQI(hsa_agent_get_info(bad, HSA_AGENT_INFO_DEVICE, &v), HSA_STATUS_ERROR_NOT_INITIALIZED);
    CHECK(boot());
    CHEQI(hsa_agent_get_info(AG, HSA_AGENT_INFO_NAME, n), HSA_STATUS_SUCCESS);
    CHSTR(n, LT_HSA_GFX);
    CHEQI(hsa_agent_get_info(AG, HSA_AGENT_INFO_VENDOR_NAME, n), HSA_STATUS_SUCCESS);
    CHSTR(n, "Latimer");
    CHEQI(hsa_agent_get_info(AG, HSA_AMD_AGENT_INFO_PRODUCT_NAME, n), HSA_STATUS_SUCCESS);
    CHSUB(n, LT_HSA_GFX);
    CHEQI(hsa_agent_get_info(AG, HSA_AGENT_INFO_WAVEFRONT_SIZE, &v), HSA_STATUS_SUCCESS);
    CHEQI(v, 64);
    CHEQI(hsa_agent_get_info(AG, HSA_AGENT_INFO_WORKGROUP_MAX_SIZE, &v), HSA_STATUS_SUCCESS);
    CHEQI(v, 1024);
    CHEQI(hsa_agent_get_info(AG, HSA_AGENT_INFO_WORKGROUP_MAX_DIM, wg), HSA_STATUS_SUCCESS);
    CHEQI(wg[2], 1024);
    CHEQI(hsa_agent_get_info(AG, HSA_AGENT_INFO_QUEUE_MAX_SIZE, &v), HSA_STATUS_SUCCESS);
    CHEQI(v, LT_MAX_HRING);
    CHEQI(hsa_agent_get_info(AG, HSA_AGENT_INFO_ISA, &isa), HSA_STATUS_SUCCESS);
    CHEQI(hsa_isa_get_info_alt(isa, HSA_ISA_INFO_NAME_LENGTH, &v), HSA_STATUS_SUCCESS);
    CHEQI(v, strlen(LT_HSA_ISA));
    memset(n, 0, sizeof n);
    CHEQI(hsa_isa_get_info_alt(isa, HSA_ISA_INFO_NAME, n), HSA_STATUS_SUCCESS);
    CHSTR(n, LT_HSA_ISA);
    CHEQI(hsa_agent_get_info(AG, 4242u, &v), HSA_STATUS_ERROR_INVALID_ARGUMENT);
    CHEQI(hsa_agent_get_info(bad, HSA_AGENT_INFO_DEVICE, &v), HSA_STATUS_ERROR_INVALID_AGENT);
    CHEQI(hsa_iterate_agents(NULL, NULL), HSA_STATUS_ERROR_INVALID_ARGUMENT);
    CHEQI(NAG, lt_dvn());
    CHEQI(NAG, 1);
    CHEQI(AG.handle, LT_HSA_GPU);
    CHEQI(hsa_shut_down(), HSA_STATUS_SUCCESS);
    CHEQI(hsa_shut_down(), HSA_STATUS_ERROR_NOT_INITIALIZED);
    CHEQI(hsa_agent_get_info(AG, HSA_AGENT_INFO_DEVICE, &v), HSA_STATUS_ERROR_NOT_INITIALIZED);
    PASS();
}
TH_REG("hsa", 1, "one gfx942 agent that says what it is", hsa01)

static void hsa02(void)
{
    hsa_region_t bad = { 9u };
    uint8_t      h[64];
    void        *a = NULL, *b = NULL, *c = NULL;
    uint32_t     seg = 99u;
    size_t       room = 0u;

    CHECK(bootn(1u));
    CHNE(RK.handle, RC.handle);
    CHEQI(hsa_region_get_info(bad, HSA_REGION_INFO_SEGMENT, &seg), HSA_STATUS_ERROR_INVALID_REGION);
    CHEQI(hsa_region_get_info(RK, HSA_REGION_INFO_SIZE, &room), HSA_STATUS_SUCCESS);
    CHEQ((uint64_t)room, lt_dvvsz());
    CHEQI(hsa_memory_allocate(RK, 100u, &a), HSA_STATUS_SUCCESS);
    CHEQI(hsa_memory_allocate(RC, sizeof h, &b), HSA_STATUS_SUCCESS);
    CHECK(a != NULL && b != NULL && a != b);
    CHECK(owns(0u, a, 100u) && owns(0u, b, sizeof h));
    CHECK(!lt_aowns(a));
    CHEQI((uintptr_t)a % LT_HSA_ALIGN, 0);
    for (int i = 0; i < 64; i++) h[i] = (uint8_t)(i * 3);
    CHEQI(hsa_memory_copy(b, h, sizeof h), HSA_STATUS_SUCCESS);
    memset(h, 0, sizeof h);
    CHEQI(hsa_memory_copy(h, b, sizeof h), HSA_STATUS_SUCCESS);
    CHEQI(h[63], 189);
    CHEQI(hsa_memory_copy(h, b, sizeof h + 1u), HSA_STATUS_ERROR_INVALID_ARGUMENT);
    CHEQI(hsa_memory_free(a), HSA_STATUS_SUCCESS);
    CHECK(!owns(0u, a, 100u));
    CHEQI(hsa_memory_free(NULL), HSA_STATUS_SUCCESS);
    CHEQI(hsa_memory_free(h), HSA_STATUS_ERROR_INVALID_ALLOCATION);
    CHEQI(hsa_memory_allocate(RK, 0u, &a), HSA_STATUS_ERROR_INVALID_ARGUMENT);
    CHEQI(hsa_memory_allocate(RK, (size_t)lt_dvvsz() + 1u, &a), HSA_STATUS_ERROR_OUT_OF_RESOURCES);
    CHEQI(hsa_memory_allocate(bad, 8u, &a), HSA_STATUS_ERROR_INVALID_REGION);
    CHEQI(hsa_amd_memory_pool_allocate(PK, 40u, 0u, &c), HSA_STATUS_SUCCESS);
    CHECK(owns(0u, c, 40u));
    CHEQI(hsa_amd_agents_allow_access(1u, &AG, NULL, c), HSA_STATUS_SUCCESS);
    CHEQI(hsa_amd_agents_allow_access(0u, &AG, NULL, c), HSA_STATUS_ERROR_INVALID_ARGUMENT);
    CHEQI(hsa_amd_agents_allow_access(1u, &AG, NULL, h), HSA_STATUS_ERROR_INVALID_ARGUMENT);
    CHEQI(hsa_amd_memory_pool_free(c), HSA_STATUS_SUCCESS);
    PASS();
}
TH_REG("hsa", 2, "a region hands out memory the agent owns and nobody else", hsa02)

static void hsa03(void)
{
    hsa_signal_t s, dead = { 0u };

    CHECK(boot());
    CHEQI(hsa_signal_create(1, 0u, NULL, &s), HSA_STATUS_SUCCESS);
    CHNE(s.handle, 0u);
    CHEQI(hsa_signal_load_relaxed(s), 1);
    hsa_signal_store_relaxed(s, 5);
    CHEQI(hsa_signal_load_scacquire(s), 5);
    CHEQI(hsa_signal_wait_scacquire(s, HSA_SIGNAL_CONDITION_GTE, 5, UINT64_MAX, HSA_WAIT_STATE_BLOCKED), 5);
    CHEQI(hsa_signal_wait_scacquire(s, HSA_SIGNAL_CONDITION_LT, 1, 1000u, HSA_WAIT_STATE_BLOCKED), 5);
    CHEQI(hsa_signal_wait_scacquire(s, HSA_SIGNAL_CONDITION_LT, 1, UINT64_MAX, HSA_WAIT_STATE_ACTIVE), 5);
    CHEQI(hsa_signal_wait_scacquire(s, HSA_SIGNAL_CONDITION_EQ, 5, 0u, HSA_WAIT_STATE_BLOCKED), 5);
    CHEQI(hsa_signal_destroy(s), HSA_STATUS_SUCCESS);
    CHEQI(hsa_signal_destroy(s), HSA_STATUS_ERROR_INVALID_SIGNAL);
    CHEQI(hsa_signal_load_relaxed(s), 0);
    CHEQI(hsa_signal_create(0, 1u, NULL, &s), HSA_STATUS_ERROR_INVALID_ARGUMENT);
    CHEQI(hsa_signal_create(0, 0u, NULL, NULL), HSA_STATUS_ERROR_INVALID_ARGUMENT);
    CHEQI(hsa_signal_destroy(dead), HSA_STATUS_ERROR_INVALID_SIGNAL);
    PASS();
}
TH_REG("hsa", 3, "a wait on a signal nobody will touch still returns", hsa03)

static void hsa04(void)
{
    hsa_agent_t  bad = { 7u };
    hsa_queue_t *q = NULL;
    uint16_t     h = 0u;

    CHECK(bootn(1u));
    CHEQI(hsa_queue_create(AG, 64u, HSA_QUEUE_TYPE_SINGLE, NULL, NULL, UINT32_MAX, UINT32_MAX, &q), HSA_STATUS_SUCCESS);
    CHECK(q != NULL);
    CHEQI(q->size, 64);
    CHEQI(q->type, HSA_QUEUE_TYPE_SINGLE);
    CHECK(q->features & HSA_QUEUE_FEATURE_KERNEL_DISPATCH);
    CHECK(owns(0u, q->base_address, 64u * 64u));
    CHEQI(lt_dvnq(dv(0u)), 1);
    CHEQI((uintptr_t)q->base_address % 64u, 0);
    memcpy(&h, slot(q, 63u), sizeof h);
    CHEQI(h & 0xFFu, HSA_PACKET_TYPE_INVALID);
    CHNE(q->doorbell_signal.handle, 0u);
    CHEQI(hsa_signal_load_relaxed(q->doorbell_signal), -1);
    CHEQI(hsa_queue_load_write_index_relaxed(q), 0);
    CHEQI(hsa_queue_load_read_index_relaxed(q), 0);
    hsa_queue_store_write_index_relaxed(q, 3u);
    CHEQI(hsa_queue_load_write_index_relaxed(q), 3);
    CHEQI(hsa_signal_destroy(q->doorbell_signal), HSA_STATUS_ERROR_INVALID_SIGNAL);
    CHEQI(hsa_queue_create(AG, 48u, HSA_QUEUE_TYPE_SINGLE, NULL, NULL, UINT32_MAX, UINT32_MAX, &q), HSA_STATUS_ERROR_INVALID_ARGUMENT);
    CHEQI(hsa_queue_create(AG, 2048u, HSA_QUEUE_TYPE_SINGLE, NULL, NULL, UINT32_MAX, UINT32_MAX, &q), HSA_STATUS_ERROR_INVALID_ARGUMENT);
    CHEQI(hsa_queue_create(bad, 64u, HSA_QUEUE_TYPE_SINGLE, NULL, NULL, UINT32_MAX, UINT32_MAX, &q), HSA_STATUS_ERROR_INVALID_AGENT);
    CHEQI(hsa_queue_create(AG, 64u, HSA_QUEUE_TYPE_COOPERATIVE, NULL, NULL, UINT32_MAX, UINT32_MAX, &q), HSA_STATUS_ERROR_INVALID_QUEUE_CREATION);
    CHEQI(hsa_queue_destroy(q), HSA_STATUS_SUCCESS);
    CHEQI(lt_dvnq(dv(0u)), 0);
    CHEQI(hsa_queue_destroy(q), HSA_STATUS_ERROR_INVALID_QUEUE);
    CHEQI(hsa_queue_load_write_index_relaxed(q), 0);
    PASS();
}
TH_REG("hsa", 4, "a queue with its ring in the agent's own memory", hsa04)

static void hsa05(void)
{
    hsa_queue_t *q = NULL;
    hsa_signal_t cs, cs2, dep[5];

    CHECK(bootn(1u));
    CHEQI(hsa_queue_create(AG, 16u, HSA_QUEUE_TYPE_SINGLE, qcb, NULL, UINT32_MAX, UINT32_MAX, &q), HSA_STATUS_SUCCESS);
    CHEQI(hsa_signal_create(1, 0u, NULL, &cs), HSA_STATUS_SUCCESS);
    barrier(q, 0u, cs, NULL, 0);
    CHEQI(hsa_signal_load_relaxed(cs), 1);
    hsa_signal_store_relaxed(q->doorbell_signal, 0);
    CHEQI(hsa_signal_load_relaxed(cs), 0);
    CHEQI(hsa_queue_load_read_index_relaxed(q), 1);

    memset(dep, 0, sizeof dep);
    CHEQI(hsa_signal_create(1, 0u, NULL, &dep[2]), HSA_STATUS_SUCCESS);
    CHEQI(hsa_signal_create(1, 0u, NULL, &cs2), HSA_STATUS_SUCCESS);
    barrier(q, 1u, cs2, dep, 0);
    hsa_signal_store_relaxed(q->doorbell_signal, 1);
    CHEQI(hsa_signal_load_relaxed(cs2), 1);
    CHEQI(hsa_queue_load_read_index_relaxed(q), 1);
    hsa_signal_store_relaxed(dep[2], 0);
    CHEQI(hsa_queue_load_read_index_relaxed(q), 1);
    hsa_signal_store_relaxed(q->doorbell_signal, 1);
    CHEQI(hsa_signal_load_relaxed(cs2), 0);
    CHEQI(hsa_queue_load_read_index_relaxed(q), 2);

    hsa_signal_store_relaxed(q->doorbell_signal, 0);
    CHEQI(hsa_queue_load_read_index_relaxed(q), 2);
    CHEQI(NERR, 0);
    CHEQI(hsa_queue_destroy(q), HSA_STATUS_SUCCESS);
    PASS();
}
TH_REG("hsa", 5, "a barrier completes its signal when the doorbell rings", hsa05)

static void hsa06(void)
{
    hsa_executable_t        exe;
    hsa_executable_symbol_t sym;
    hsa_queue_t            *q = NULL;
    hsa_signal_t            cs;
    th_work_t               w;
    uint64_t                kobj = 0u;
    uint32_t                v = 99u;

    TH_NEEDHOST();
    CHECK(bootn(1u));
    if (!fixture()) SKIP("no tests/fixtures/tri_vadd.hsaco");
    CHECK(kernel(&exe, &sym));
    CHEQI(hsa_executable_symbol_get_info(sym, HSA_EXECUTABLE_SYMBOL_INFO_KERNEL_OBJECT, &kobj), HSA_STATUS_SUCCESS);
    CHNE(kobj, 0u);
    CHECK(owns(0u, (void *)(uintptr_t)kobj, 64u));
    CHECK(!lt_aowns((void *)(uintptr_t)kobj));
    CHEQI(hsa_executable_symbol_get_info(sym, HSA_EXECUTABLE_SYMBOL_INFO_KERNEL_KERNARG_SEGMENT_SIZE, &v), HSA_STATUS_SUCCESS);
    CHEQI(v, 40);
    CHEQI(hsa_executable_symbol_get_info(sym, HSA_EXECUTABLE_SYMBOL_INFO_KERNEL_GROUP_SEGMENT_SIZE, &v), HSA_STATUS_SUCCESS);
    CHEQI(v, 0);
    CHEQI(hsa_executable_symbol_get_info(sym, HSA_EXECUTABLE_SYMBOL_INFO_NAME_LENGTH, &v), HSA_STATUS_SUCCESS);
    CHEQI(v, 13);
    CHEQI(hsa_executable_symbol_get_info(sym, HSA_EXECUTABLE_SYMBOL_INFO_AGENT, &kobj), HSA_STATUS_SUCCESS);
    CHEQ(kobj, AG.handle);
    CHEQI(hsa_executable_symbol_get_info(sym, HSA_EXECUTABLE_SYMBOL_INFO_KERNEL_OBJECT, &kobj), HSA_STATUS_SUCCESS);

    CHECK(lend(AG, kobj, &w));
    CHEQI(hsa_queue_create(AG, LT_MAX_HRING, HSA_QUEUE_TYPE_SINGLE, qcb, NULL, UINT32_MAX, UINT32_MAX, &q), HSA_STATUS_SUCCESS);
    CHEQI(hsa_signal_create(1, 0u, NULL, &cs), HSA_STATUS_SUCCESS);
    CHEQI(lt_dvnkr(dv(0u)), 0);

    lt_wclr();
    dispatch(q, 0u, kobj, w.ka, cs);
    hsa_signal_store_relaxed(q->doorbell_signal, 0);
    CHEQI(hsa_signal_load_relaxed(cs), 0);
    CHEQI(NERR, 0);
    CHECK(added(&w));
    CHEQI(lt_dvnkr(dv(0u)), 1);
    CHEQI(hsa_queue_load_read_index_relaxed(q), 1);
    printf("  %u sums on agent %u, backed by %s\n", TH_N,
           (unsigned)AG.handle, lt_dvenm(lt_dveng(dv(0u))));
    PASS();
}
TH_REG("hsa", 6, "a dispatch runs on the agent it was queued on and answers", hsa06)

static void hsa11(void)
{
    hsa_executable_t        exe;
    hsa_executable_symbol_t sym;
    hsa_queue_t            *q = NULL;
    hsa_signal_t            cs;
    uint64_t                kobj = 0u;
    void                   *karg = NULL;

    TH_NEEDHOST();
    CHECK(bootn(1u));
    if (!fixture()) SKIP("no tests/fixtures/tri_vadd.hsaco");
    CHECK(kernel(&exe, &sym));
    CHEQI(hsa_executable_symbol_get_info(sym, HSA_EXECUTABLE_SYMBOL_INFO_KERNEL_OBJECT, &kobj), HSA_STATUS_SUCCESS);
    CHEQI(hsa_queue_create(AG, 16u, HSA_QUEUE_TYPE_SINGLE, qcb, NULL, UINT32_MAX, UINT32_MAX, &q), HSA_STATUS_SUCCESS);
    CHEQI(hsa_amd_memory_pool_allocate(PK, 40u, 0u, &karg), HSA_STATUS_SUCCESS);
    CHEQI(hsa_signal_create(1, 0u, NULL, &cs), HSA_STATUS_SUCCESS);

    lt_wclr();
    dispatch(q, 0u, 0xC0FFEEull, karg, cs);
    hsa_signal_store_relaxed(q->doorbell_signal, 0);
    CHEQI(hsa_signal_load_relaxed(cs), -(long)HSA_STATUS_ERROR_EXCEPTION);
    CHEQI(QERR, HSA_STATUS_ERROR_EXCEPTION);
    CHEQI(NERR, 1);
    CHEQI(lt_wat(lt_wn() - 1u)->code, LT_W_KNOKD);
    CHEQI(hsa_queue_load_read_index_relaxed(q), 1);

    hsa_signal_store_relaxed(cs, 1);
    dispatch(q, 1u, kobj, karg, cs);
    hsa_signal_store_relaxed(q->doorbell_signal, 1);
    CHEQI(hsa_signal_load_relaxed(cs), -(long)HSA_STATUS_ERROR_EXCEPTION);
    CHEQI(NERR, 2);
    CHEQI(hsa_executable_destroy(exe), HSA_STATUS_SUCCESS);
    PASS();
}
TH_REG("hsa", 11, "a dispatch nothing backs is refused with a status, not a hang",
       hsa11)

static void hsa07(void)
{
    hsa_queue_t *q = NULL;
    hsa_signal_t cs, dep[5];
    lt_hpkt_t    d;
    uint16_t     h;

    lt_hpdec(header(HSA_PACKET_TYPE_KERNEL_DISPATCH, 1u, HSA_FENCE_SCOPE_SYSTEM, HSA_FENCE_SCOPE_SYSTEM), &d);
    CHEQI(d.type, HSA_PACKET_TYPE_KERNEL_DISPATCH);
    CHEQI(d.barrier, 1);
    CHEQI(d.acq, HSA_FENCE_SCOPE_SYSTEM);
    CHEQI(d.rel, HSA_FENCE_SCOPE_SYSTEM);
    lt_hpdec(header(HSA_PACKET_TYPE_BARRIER_AND, 0u, HSA_FENCE_SCOPE_AGENT, HSA_FENCE_SCOPE_NONE), &d);
    CHEQI(d.type, HSA_PACKET_TYPE_BARRIER_AND);
    CHEQI(d.barrier, 0);
    CHEQI(d.acq, HSA_FENCE_SCOPE_AGENT);
    CHEQI(d.rel, HSA_FENCE_SCOPE_NONE);
    lt_hpdec(0x1A05u, &d);
    CHEQI(d.type, HSA_PACKET_TYPE_BARRIER_OR);
    CHEQI(d.barrier, 0);
    CHEQI(d.acq, HSA_FENCE_SCOPE_AGENT);
    CHEQI(d.rel, 3);

    CHECK(bootn(1u));
    CHEQI(hsa_queue_create(AG, 8u, HSA_QUEUE_TYPE_MULTI, qcb, NULL, UINT32_MAX, UINT32_MAX, &q), HSA_STATUS_SUCCESS);
    h = header(HSA_PACKET_TYPE_INVALID, 0u, 0u, 0u);
    memcpy(slot(q, 0u), &h, sizeof h);
    hsa_queue_store_write_index_relaxed(q, 1u);
    hsa_signal_store_relaxed(q->doorbell_signal, 0);
    CHEQI(NERR, 1);
    CHEQI(QERR, HSA_STATUS_ERROR_INVALID_PACKET_FORMAT);
    CHEQI(hsa_queue_load_read_index_relaxed(q), 1);

    memset(dep, 0, sizeof dep);
    CHEQI(hsa_signal_create(1, 0u, NULL, &dep[0]), HSA_STATUS_SUCCESS);
    CHEQI(hsa_signal_create(0, 0u, NULL, &dep[4]), HSA_STATUS_SUCCESS);
    CHEQI(hsa_signal_create(1, 0u, NULL, &cs), HSA_STATUS_SUCCESS);
    barrier(q, 1u, cs, dep, 1);
    hsa_signal_store_relaxed(q->doorbell_signal, 1);
    CHEQI(hsa_signal_load_relaxed(cs), 0);
    CHEQI(hsa_queue_load_read_index_relaxed(q), 2);

    hsa_signal_store_relaxed(cs, 1);
    barrier(q, 2u, cs, NULL, 1);
    hsa_signal_store_relaxed(q->doorbell_signal, 2);
    CHEQI(hsa_signal_load_relaxed(cs), 1);
    CHEQI(hsa_queue_load_read_index_relaxed(q), 2);

    dep[0].handle = 60u;
    barrier(q, 2u, cs, dep, 0);
    hsa_signal_store_relaxed(q->doorbell_signal, 2);
    CHEQI(QERR, HSA_STATUS_ERROR_INVALID_PACKET_FORMAT);
    CHEQI(hsa_signal_load_relaxed(cs), -(long)HSA_STATUS_ERROR_INVALID_PACKET_FORMAT);
    CHEQI(hsa_queue_load_read_index_relaxed(q), 3);
    PASS();
}
TH_REG("hsa", 7, "packet headers decode as hsa.h lays them out", hsa07)

static void hsa08(void)
{
    hsa_queue_t *q = NULL;
    hsa_signal_t cs;

    CHECK(bootn(1u));
    CHEQI(hsa_queue_create(AG, 4u, HSA_QUEUE_TYPE_SINGLE, qcb, NULL, UINT32_MAX, UINT32_MAX, &q), HSA_STATUS_SUCCESS);
    CHEQI(hsa_signal_create(8, 0u, NULL, &cs), HSA_STATUS_SUCCESS);
    for (uint64_t i = 0; i < 4u; i++) barrier(q, i, cs, NULL, 0);
    hsa_signal_store_relaxed(q->doorbell_signal, 3);
    CHEQI(hsa_signal_load_relaxed(cs), 4);
    CHEQI(hsa_queue_load_read_index_relaxed(q), 4);
    for (uint64_t i = 4u; i < 8u; i++) barrier(q, i, cs, NULL, 0);
    CHECK(slot(q, 7u) == slot(q, 3u));
    CHEQI(hsa_queue_load_write_index_relaxed(q), 8);
    hsa_signal_store_relaxed(q->doorbell_signal, 7);
    CHEQI(hsa_signal_load_relaxed(cs), 0);
    CHEQI(hsa_queue_load_read_index_relaxed(q), 8);
    CHEQI(NERR, 0);

    for (uint64_t i = 8u; i < 12u; i++) barrier(q, i, cs, NULL, 0);
    hsa_signal_store_relaxed(q->doorbell_signal, 9);
    CHEQI(hsa_signal_load_relaxed(cs), -2);
    CHEQI(hsa_queue_load_read_index_relaxed(q), 10);
    hsa_signal_store_relaxed(q->doorbell_signal, 11);
    CHEQI(hsa_signal_load_relaxed(cs), -4);
    CHEQI(hsa_queue_load_read_index_relaxed(q), 12);
    PASS();
}
TH_REG("hsa", 8, "the ring wraps and the read index keeps counting", hsa08)

static void hsa09(void)
{
    hsa_executable_t        exe, exe2;
    hsa_executable_symbol_t sym, bad = { 0x7777u };
    hsa_code_object_reader_t rdr;
    uint64_t                kobj = 1u;
    uint32_t                v = 0u;
    char                    junk[64];

    CHECK(bootn(1u));
    memset(junk, 'x', sizeof junk);
    CHEQI(hsa_code_object_reader_create_from_memory(NULL, 64u, &rdr), HSA_STATUS_ERROR_INVALID_ARGUMENT);
    CHEQI(hsa_code_object_reader_create_from_memory(junk, sizeof junk, &rdr), HSA_STATUS_SUCCESS);
    CHEQI(hsa_executable_create_alt(7u, 0u, NULL, &exe), HSA_STATUS_ERROR_INVALID_ARGUMENT);
    CHEQI(hsa_executable_create_alt(HSA_PROFILE_FULL, 0u, NULL, &exe), HSA_STATUS_SUCCESS);
    CHEQI(hsa_executable_load_agent_code_object(exe, AG, rdr, NULL, NULL), HSA_STATUS_ERROR_INVALID_CODE_OBJECT);
    CHEQI(hsa_code_object_reader_destroy(rdr), HSA_STATUS_SUCCESS);
    CHEQI(hsa_code_object_reader_destroy(rdr), HSA_STATUS_ERROR_INVALID_CODE_OBJECT_READER);
    CHEQI(hsa_executable_load_agent_code_object(exe, AG, rdr, NULL, NULL), HSA_STATUS_ERROR_INVALID_CODE_OBJECT_READER);

    CHECK(fixture());
    CHEQI(hsa_code_object_reader_create_from_memory(HSACO, HSACON, &rdr), HSA_STATUS_SUCCESS);
    CHEQI(hsa_executable_load_agent_code_object(exe, AG, rdr, NULL, NULL), HSA_STATUS_SUCCESS);
    CHEQI(hsa_executable_get_symbol_by_name(exe, "vector_add.kd", &AG, &sym), HSA_STATUS_SUCCESS);
    CHEQI(hsa_executable_symbol_get_info(sym, HSA_EXECUTABLE_SYMBOL_INFO_KERNEL_OBJECT, &kobj), HSA_STATUS_SUCCESS);
    CHEQI(kobj, 0);
    CHEQI(hsa_executable_get_symbol_by_name(exe, "nosuch.kd", &AG, &sym), HSA_STATUS_ERROR_INVALID_SYMBOL_NAME);
    CHEQI(hsa_executable_get_symbol_by_name(exe, "vector_add", NULL, &sym), HSA_STATUS_ERROR_INVALID_SYMBOL_NAME);
    CHEQI(hsa_executable_freeze(exe, NULL), HSA_STATUS_SUCCESS);
    CHEQI(hsa_executable_freeze(exe, NULL), HSA_STATUS_ERROR_FROZEN_EXECUTABLE);
    CHEQI(hsa_executable_load_agent_code_object(exe, AG, rdr, NULL, NULL), HSA_STATUS_ERROR_FROZEN_EXECUTABLE);
    CHEQI(hsa_executable_symbol_get_info(sym, HSA_EXECUTABLE_SYMBOL_INFO_KERNEL_OBJECT, &kobj), HSA_STATUS_SUCCESS);
    CHNE(kobj, 0u);
    CHEQI(hsa_executable_symbol_get_info(sym, HSA_EXECUTABLE_SYMBOL_INFO_TYPE, &v), HSA_STATUS_SUCCESS);
    CHEQI(v, HSA_SYMBOL_KIND_KERNEL);
    CHEQI(hsa_executable_symbol_get_info(bad, HSA_EXECUTABLE_SYMBOL_INFO_TYPE, &v), HSA_STATUS_ERROR_INVALID_EXECUTABLE_SYMBOL);
    CHEQI(hsa_executable_symbol_get_info(sym, 4242u, &v), HSA_STATUS_ERROR_INVALID_ARGUMENT);

    CHEQI(hsa_executable_create_alt(HSA_PROFILE_FULL, 0u, NULL, &exe2), HSA_STATUS_SUCCESS);
    CHEQI(hsa_executable_load_agent_code_object(exe2, AG, rdr, NULL, NULL), HSA_STATUS_SUCCESS);
    CHEQI(hsa_executable_destroy(exe2), HSA_STATUS_SUCCESS);
    CHEQI(hsa_executable_destroy(exe2), HSA_STATUS_ERROR_INVALID_EXECUTABLE);
    CHEQI(hsa_executable_destroy(exe), HSA_STATUS_SUCCESS);
    CHEQI(hsa_executable_symbol_get_info(sym, HSA_EXECUTABLE_SYMBOL_INFO_TYPE, &v), HSA_STATUS_ERROR_INVALID_EXECUTABLE_SYMBOL);
    PASS();
}
TH_REG("hsa", 9, "an hsaco becomes an executable with a kernel symbol", hsa09)

static void hsa10(void)
{
    int id = lt_efnd("hsa_init");

    CHECK(id >= 0);
    CHEQI(lt_eapi((uint32_t)id), LT_A_HSA);
    CHEQI(lt_esta((uint32_t)id), LT_E_LIVE);

    lt_ezro();
    th_dset(LT_HSA_GFX ":host");
    CHEQI(hsa_init(), HSA_STATUS_SUCCESS);
    CHEQI(lt_ecnt((uint32_t)id), 1u);
    CHEQI(hsa_shut_down(), HSA_STATUS_SUCCESS);

    id = lt_efnd("hsa_amd_memory_lock");
    CHECK(id >= 0);
    CHEQI(lt_esta((uint32_t)id), LT_E_STUB);

    lt_wclr();
    CHEQI(hsa_amd_memory_lock(), HSA_STATUS_ERROR);
    CHEQI(lt_ecnt((uint32_t)id), 1u);
    CHEQI(lt_eref((uint32_t)id), 1u);
    CHEQI(lt_wn(), 1u);
    CHEQI(lt_wat(0)->code, LT_W_NOENTRY);
    CHSTR(lt_wat(0)->what, "hsa_amd_memory_lock");
    PASS();
}
TH_REG("hsa", 10, "an HSA name with nothing behind it refuses by name", hsa10)

/* ---- More than one agent ---- */

static void hsa12(void)
{
    hsa_region_t          k0 = { 0u }, k1 = { 0u };
    hsa_amd_memory_pool_t p0 = { 0u }, p1 = { 0u };
    char                  nm[64];
    uint32_t              n0 = 99u, n1 = 99u, ok = 0u;
    hsa_isa_t             i0, i1;

    CHECK(bootn(2u));
    CHEQI(NAG, 2);
    CHEQ(lt_dvn(), 2u);
    CHNE(AGS[0].handle, AGS[1].handle);

    CHEQI(hsa_agent_get_info(AGS[0], HSA_AGENT_INFO_NODE, &n0), HSA_STATUS_SUCCESS);
    CHEQI(hsa_agent_get_info(AGS[1], HSA_AGENT_INFO_NODE, &n1), HSA_STATUS_SUCCESS);
    CHNE(n0, n1);
    CHEQI(hsa_agent_get_info(AGS[1], HSA_AGENT_INFO_NAME, nm), HSA_STATUS_SUCCESS);
    CHSTR(nm, "gfx1100");
    CHEQI(hsa_agent_get_info(AGS[1], HSA_AGENT_INFO_WAVEFRONT_SIZE, &ok), HSA_STATUS_SUCCESS);
    CHEQI(ok, 32);
    CHEQI(hsa_agent_get_info(AGS[0], HSA_AGENT_INFO_ISA, &i0), HSA_STATUS_SUCCESS);
    CHEQI(hsa_agent_get_info(AGS[1], HSA_AGENT_INFO_ISA, &i1), HSA_STATUS_SUCCESS);
    CHNE(i0.handle, i1.handle);
    memset(nm, 0, sizeof nm);
    CHEQI(hsa_isa_get_info_alt(i1, HSA_ISA_INFO_NAME, nm), HSA_STATUS_SUCCESS);
    CHSUB(nm, "gfx1100");

    CHECK(agentn(AGS[0], &k0, &p0));
    CHECK(agentn(AGS[1], &k1, &p1));
    CHNE(k0.handle, k1.handle);
    CHNE(p0.handle, p1.handle);
    CHEQI(hsa_amd_memory_pool_get_info(p1, HSA_AMD_MEMORY_POOL_INFO_ACCESSIBLE_BY_ALL, &ok), HSA_STATUS_SUCCESS);
    CHEQI(ok & 0xFFu, 0);
    printf("  %u agents, %s at node %u and node %u\n", NAG,
           lt_dvnod(dv(0u))->name, n0, n1);
    PASS();
}
TH_REG("hsa", 12, "every configured device is an agent with its own regions",
       hsa12)

static void hsa13(void)
{
    void *a = NULL, *b = NULL;

    CHECK(bootn(2u));
    CHECK(agentn(AGS[0], &RK, &PK));
    CHEQI(hsa_memory_allocate(RK, 4096u, &a), HSA_STATUS_SUCCESS);
    CHECK(agentn(AGS[1], &RK, &PK));
    CHEQI(hsa_memory_allocate(RK, 4096u, &b), HSA_STATUS_SUCCESS);

    CHNE(a, b);
    CHECK(owns(0u, a, 4096u) && !owns(1u, a, 4096u));
    CHECK(owns(1u, b, 4096u) && !owns(0u, b, 4096u));
    CHEQI(hsa_amd_agents_allow_access(1u, &AGS[0], NULL, b), HSA_STATUS_ERROR_INVALID_AGENT);
    CHEQI(lt_wat(lt_wn() - 1u)->code, LT_W_HXAGENT);
    CHEQI(hsa_amd_agents_allow_access(1u, &AGS[1], NULL, b), HSA_STATUS_SUCCESS);
    CHEQI(hsa_amd_agents_allow_access(2u, AGS, NULL, b), HSA_STATUS_ERROR_INVALID_AGENT);
    PASS();
}
TH_REG("hsa", 13, "an allocation on one agent resolves in no other", hsa13)

static void hsa14(void)
{
    hsa_signal_t cs, dep[5];
    void        *a = NULL, *b = NULL;
    uint8_t      pat[64];

    CHECK(bootn(2u));
    CHECK(agentn(AGS[0], &RK, &PK));
    CHEQI(hsa_memory_allocate(RK, sizeof pat, &a), HSA_STATUS_SUCCESS);
    CHECK(agentn(AGS[1], &RK, &PK));
    CHEQI(hsa_memory_allocate(RK, sizeof pat, &b), HSA_STATUS_SUCCESS);
    for (uint32_t i = 0u; i < sizeof pat; i++) pat[i] = (uint8_t)(i * 7u + 1u);
    memcpy(a, pat, sizeof pat);
    memset(b, 0, sizeof pat);

    CHEQI(hsa_signal_create(1, 0u, NULL, &cs), HSA_STATUS_SUCCESS);
    CHEQI(hsa_amd_memory_async_copy(b, AGS[1], a, AGS[0], sizeof pat, 0u, NULL, cs),
          HSA_STATUS_SUCCESS);
    CHEQI(hsa_signal_load_relaxed(cs), 0);
    CHEQI(memcmp(b, pat, sizeof pat), 0);

    lt_wclr();
    CHEQI(hsa_amd_memory_async_copy(b, AGS[0], a, AGS[0], sizeof pat, 0u, NULL, cs),
          HSA_STATUS_ERROR_INVALID_AGENT);
    CHEQI(lt_wat(lt_wn() - 1u)->code, LT_W_HXAGENT);
    CHEQI(hsa_amd_memory_async_copy(b, AGS[1], a, AGS[0], sizeof pat + 1u, 0u, NULL, cs),
          HSA_STATUS_ERROR_INVALID_AGENT);
    CHEQI(hsa_memory_copy(b, a, sizeof pat), HSA_STATUS_SUCCESS);

    memset(dep, 0, sizeof dep);
    CHEQI(hsa_signal_create(1, 0u, NULL, &dep[1]), HSA_STATUS_SUCCESS);
    CHEQI(hsa_amd_memory_async_copy(b, AGS[1], a, AGS[0], sizeof pat, 5u, dep, cs),
          HSA_STATUS_ERROR);
    CHEQI(lt_wat(lt_wn() - 1u)->code, LT_W_KBARWAIT);
    hsa_signal_store_relaxed(dep[1], 0);
    CHEQI(hsa_amd_memory_async_copy(b, AGS[1], a, AGS[0], sizeof pat, 5u, dep, cs),
          HSA_STATUS_SUCCESS);
    PASS();
}
TH_REG("hsa", 14, "crossing between two agents is a copy and nothing else",
       hsa14)

static void hsa15(void)
{
    hsa_executable_t        exe;
    hsa_executable_symbol_t sym;
    hsa_queue_t            *q = NULL;
    hsa_signal_t            cs;
    th_work_t               w0, w1;
    uint64_t                kobj = 0u;

    TH_NEEDHOST();
    CHECK(bootn(2u));
    if (!fixture()) SKIP("no tests/fixtures/tri_vadd.hsaco");
    CHECK(kernon(AGS[1], &exe, &sym));
    CHEQI(hsa_executable_symbol_get_info(sym, HSA_EXECUTABLE_SYMBOL_INFO_KERNEL_OBJECT, &kobj), HSA_STATUS_SUCCESS);
    CHECK(owns(1u, (void *)(uintptr_t)kobj, 64u));
    CHECK(!owns(0u, (void *)(uintptr_t)kobj, 64u));
    CHEQI(hsa_executable_get_symbol_by_name(exe, "vector_add.kd", &AGS[0], &sym),
          HSA_STATUS_ERROR_INVALID_AGENT);

    CHECK(lend(AGS[0], kobj, &w0));
    CHECK(lend(AGS[1], kobj, &w1));
    CHEQI(hsa_queue_create(AGS[1], 16u, HSA_QUEUE_TYPE_SINGLE, qcb, NULL, UINT32_MAX, UINT32_MAX, &q), HSA_STATUS_SUCCESS);
    CHEQI(lt_dvnq(dv(0u)), 0);
    CHEQI(lt_dvnq(dv(1u)), 1);
    CHEQI(hsa_signal_create(1, 0u, NULL, &cs), HSA_STATUS_SUCCESS);

    lt_wclr();
    dispatch(q, 0u, kobj, w1.ka, cs);
    hsa_signal_store_relaxed(q->doorbell_signal, 0);
    CHEQI(hsa_signal_load_relaxed(cs), 0);
    CHEQI(NERR, 0);
    CHECK(added(&w1));
    CHEQI(lt_dvnkr(dv(1u)), 1);
    CHEQI(lt_dvnkr(dv(0u)), 0);
    for (uint32_t k = 0u; k < TH_N; k++) CHECK(w0.c[k] == -1.0f);

    hsa_signal_store_relaxed(cs, 1);
    dispatch(q, 1u, kobj, w0.ka, cs);
    hsa_signal_store_relaxed(q->doorbell_signal, 1);
    CHEQI(hsa_signal_load_relaxed(cs), -(long)HSA_STATUS_ERROR_EXCEPTION);
    for (uint32_t k = 0u; k < TH_N; k++) CHECK(w0.c[k] == -1.0f);
    printf("  %u sums on agent %u, agent %u untouched\n", TH_N,
           (unsigned)AGS[1].handle, (unsigned)AGS[0].handle);
    PASS();
}
TH_REG("hsa", 15, "a queue on the second agent answers from the second agent",
       hsa15)

static void hsa16(void)
{
    hsa_executable_t         exe;
    hsa_code_object_reader_t rdr;
    lt_dvst_t               *d = NULL;

    lt_laene_reset();
    CHEQI(lt_laene_add(TH_GPU0, (uint32_t)LT_G_GFX942, LT_LAENE_HOST, &d), LT_OK);
    CHECK(wire());
    if (!fixture()) SKIP("no tests/fixtures/tri_vadd.hsaco");

    CHEQI(hsa_code_object_reader_create_from_memory(HSACO, HSACON, &rdr), HSA_STATUS_SUCCESS);
    CHEQI(hsa_executable_create_alt(HSA_PROFILE_FULL, 0u, NULL, &exe), HSA_STATUS_SUCCESS);
    lt_wclr();
    CHEQI(hsa_executable_load_agent_code_object(exe, AG, rdr, NULL, NULL),
          HSA_STATUS_ERROR_INCOMPATIBLE_ARGUMENTS);
    CHEQI(lt_wat(lt_wn() - 1u)->code, LT_W_HXISA);
    CHSUB(lt_wat(lt_wn() - 1u)->what, "gfx942");
    PASS();
}
TH_REG("hsa", 16, "a code object for another target is refused by the agent",
       hsa16)

/* ---- A signal is memory, and the device writes it ---- */

static void hsa17(void)
{
    hsa_signal_t s;
    uint8_t     *g;

    CHECK(bootn(2u));
    CHEQI(hsa_signal_create(7, 0u, NULL, &s), HSA_STATUS_SUCCESS);
    g = (uint8_t *)(uintptr_t)s.handle;
    CHEQI(s.handle % LT_SG_Z_SIGNAL, 0);
    CHECK(lt_aowns(g));
    CHEQ(lt_dvg64(g, LT_SG_SIGNAL_KIND), (uint64_t)LT_SG_KIND_USER);
    CHEQ(lt_dvg64(g, LT_SG_SIGNAL_VALUE), 7u);

    hsa_signal_store_relaxed(s, -3);
    CHEQI((int64_t)lt_dvg64(g, LT_SG_SIGNAL_VALUE), -3);
    lt_dvp64(g, LT_SG_SIGNAL_VALUE, 11u);
    CHEQI(hsa_signal_load_scacquire(s), 11);

    for (uint32_t i = 0u; i < lt_dvn(); i++)
        CHECK(lt_dvat(dv(i), s.handle, LT_SG_Z_SIGNAL) != NULL);

    CHEQI(hsa_signal_destroy(s), HSA_STATUS_SUCCESS);
    CHEQ(lt_dvg64(g, LT_SG_SIGNAL_KIND), (uint64_t)LT_SG_KIND_INVALID);
    CHEQI(hsa_signal_destroy(s), HSA_STATUS_ERROR_INVALID_SIGNAL);
    CHEQI(hsa_signal_load_relaxed(s), 0);
    printf("  %u bytes of amd_signal_t, reachable from %u agents\n",
           LT_SG_Z_SIGNAL, lt_dvn());
    PASS();
}
TH_REG("hsa", 17, "a signal handle is the address of an amd_signal_t", hsa17)

static void hsa18(void)
{
    hsa_executable_t        exe;
    hsa_executable_symbol_t sym;
    hsa_queue_t            *q = NULL;
    hsa_signal_t            cs;
    th_work_t               w;
    uint8_t                *g;
    uint64_t                kobj = 0u, *mbox = NULL;
    uint32_t                id = 0u, trig = 0u, sl = 0u;

    TH_NEEDHOST();
    CHECK(bootn(1u));
    if (!fixture()) SKIP("no tests/fixtures/tri_vadd.hsaco");
    CHECK(kernel(&exe, &sym));
    CHEQI(hsa_executable_symbol_get_info(sym, HSA_EXECUTABLE_SYMBOL_INFO_KERNEL_OBJECT, &kobj), HSA_STATUS_SUCCESS);
    CHECK(lend(AG, kobj, &w));
    CHEQI(hsa_queue_create(AG, 16u, HSA_QUEUE_TYPE_SINGLE, qcb, NULL, UINT32_MAX, UINT32_MAX, &q), HSA_STATUS_SUCCESS);
    CHEQI(hsa_signal_create(1, 0u, NULL, &cs), HSA_STATUS_SUCCESS);

    CHECK(syspool(AG));
    CHEQI(hsa_amd_memory_pool_allocate(PS, 64u, 0u, (void **)&mbox), HSA_STATUS_SUCCESS);
    *mbox = 0u;
    CHEQI(lt_dven(dv(0u), LT_KC_EVENT_SIGNAL, 0u, &id, &trig, &sl), LT_OK);
    g = (uint8_t *)(uintptr_t)cs.handle;
    lt_dvp64(g, LT_SG_SIGNAL_EVENT_MAILBOX_PTR, (uint64_t)(uintptr_t)mbox);
    lt_dvp64(g, LT_SG_SIGNAL_EVENT_ID, id);

    dispatch(q, 0u, kobj, w.ka, cs);
    CHEQ(lt_dvg64((const uint8_t *)slot(q, 0u),
                  LT_AQ_DISPATCH_COMPLETION_SIGNAL), cs.handle);
    hsa_signal_store_relaxed(q->doorbell_signal, 0);

    CHEQI(hsa_signal_load_relaxed(cs), 0);
    CHECK(added(&w));
    CHEQ(*mbox, (uint64_t)id);
    CHEQI(lt_dvev(dv(0u), id)->set, 1);
    CHEQI(NERR, 0);
    printf("  the device wrote the signal and rang event %u\n", id);
    PASS();
}
TH_REG("hsa", 18, "the device completes its own packet through the signal address",
       hsa18)

static void hsa19(void)
{
    hsa_amd_memory_pool_t p0, p1;
    hsa_signal_t          cs;
    void                 *sysp = NULL, *devp = NULL;
    uint32_t              loc = 99u, all = 99u;
    uint8_t               pat[64];

    CHECK(bootn(2u));
    CHECK(syspool(AGS[0]));
    p0 = PS;
    CHECK(syspool(AGS[1]));
    p1 = PS;
    CHEQ(p0.handle, p1.handle);
    CHEQ(p0.handle, (uint64_t)LT_HSA_SYSMEM);
    CHEQI(hsa_amd_memory_pool_get_info(p0, HSA_AMD_MEMORY_POOL_INFO_LOCATION, &loc), HSA_STATUS_SUCCESS);
    CHEQI(loc, HSA_AMD_MEMORY_POOL_LOCATION_CPU);
    CHEQI(hsa_amd_memory_pool_get_info(p0, HSA_AMD_MEMORY_POOL_INFO_ACCESSIBLE_BY_ALL, &all), HSA_STATUS_SUCCESS);
    CHECK((all & 0xFFu) != 0u);

    CHEQI(hsa_amd_memory_pool_allocate(p0, sizeof pat, 0u, &sysp), HSA_STATUS_SUCCESS);
    CHECK(lt_aowns(sysp));
    for (uint32_t i = 0u; i < lt_dvn(); i++)
        CHECK(lt_dvat(dv(i), (uint64_t)(uintptr_t)sysp, sizeof pat) != NULL);
    CHEQI(hsa_amd_agents_allow_access(2u, AGS, NULL, sysp), HSA_STATUS_SUCCESS);

    CHECK(agentn(AGS[1], &RK, &PK));
    CHEQI(hsa_memory_allocate(RK, sizeof pat, &devp), HSA_STATUS_SUCCESS);
    CHECK(!lt_aowns(devp));
    CHEQI(hsa_amd_agents_allow_access(2u, AGS, NULL, devp), HSA_STATUS_ERROR_INVALID_AGENT);

    for (uint32_t i = 0u; i < sizeof pat; i++) pat[i] = (uint8_t)(i + 5u);
    memcpy(sysp, pat, sizeof pat);
    memset(devp, 0, sizeof pat);
    CHEQI(hsa_signal_create(2, 0u, NULL, &cs), HSA_STATUS_SUCCESS);
    CHEQI(hsa_amd_memory_async_copy(devp, AGS[1], sysp, AGS[0], sizeof pat, 0u, NULL, cs),
          HSA_STATUS_SUCCESS);
    CHEQI(memcmp(devp, pat, sizeof pat), 0);
    memset(sysp, 0, sizeof pat);
    CHEQI(hsa_amd_memory_async_copy(sysp, AGS[0], devp, AGS[1], sizeof pat, 0u, NULL, cs),
          HSA_STATUS_SUCCESS);
    CHEQI(memcmp(sysp, pat, sizeof pat), 0);
    CHEQI(hsa_signal_load_relaxed(cs), 0);
    CHEQI(hsa_memory_free(sysp), HSA_STATUS_SUCCESS);
    PASS();
}
TH_REG("hsa", 19, "one system pool every agent reaches, beside the memory each owns",
       hsa19)

static void hsa20(void)
{
    hsa_signal_t s;

    CHECK(bootn(1u));
    CHEQI(hsa_signal_create(4, 0u, NULL, &s), HSA_STATUS_SUCCESS);

    lt_wclr();
    CHEQI(hsa_signal_wait_scacquire(s, HSA_SIGNAL_CONDITION_GTE, 4, UINT64_MAX,
                                    HSA_WAIT_STATE_BLOCKED), 4);
    CHEQI(lt_wn(), 0u);
    CHEQI(hsa_signal_wait_scacquire(s, HSA_SIGNAL_CONDITION_EQ, 0, UINT64_MAX,
                                    HSA_WAIT_STATE_BLOCKED), 4);
    CHEQI(lt_wn(), 1u);
    CHEQI(lt_wat(0)->code, LT_W_HNOWAIT);
    CHSTR(lt_wat(0)->what, "signal_wait");

    hsa_signal_store_relaxed(s, 0);
    lt_wclr();
    CHEQI(hsa_signal_wait_scacquire(s, HSA_SIGNAL_CONDITION_EQ, 0, UINT64_MAX,
                                    HSA_WAIT_STATE_BLOCKED), 0);
    CHEQI(lt_wn(), 0u);
    PASS();
}
TH_REG("hsa", 20, "a wait nothing can go on to satisfy refuses rather than spins",
       hsa20)
