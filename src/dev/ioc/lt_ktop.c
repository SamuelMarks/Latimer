/*
 * lt_ktop.c — the sysfs topology tree, rendered file by file the way
 * kfd_topology.c writes it. A property the device cannot source is left
 * out of the file and refused by name.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_kfd.h"
#include "lt_why.h"
#include "sysfs_ids.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>

/* ---- The files ---- */

static const char *const PATHS[] = {
    "generation_id",
    "system_properties",
    "nodes/0/gpu_id",
    "nodes/0/name",
    "nodes/0/properties",
    "nodes/0/mem_banks/0/properties",
    "nodes/0/io_links/0/properties",
    "nodes/1/gpu_id",
    "nodes/1/name",
    "nodes/1/properties",
    "nodes/1/mem_banks/0/properties",
    "nodes/1/io_links/0/properties",
};

#define NPATH ((uint32_t)(sizeof PATHS / sizeof PATHS[0]))

static const char *const CPUP[] = {
    "cpu_cores_count", "simd_count", "mem_banks_count", "caches_count",
    "io_links_count", "p2p_links_count", "cpu_core_id_base", "simd_id_base",
    "max_waves_per_simd", "lds_size_in_kb", "gds_size_in_kb", "num_gws",
    "wave_front_size", "array_count", "simd_arrays_per_engine",
    "cu_per_simd_array", "simd_per_cu", "max_slots_scratch_cu",
    "gfx_target_version", "vendor_id", "device_id", "location_id", "domain",
    "drm_render_minor", "hive_id", "num_sdma_engines", "num_sdma_xgmi_engines",
    "num_sdma_queues_per_engine", "num_cp_queues",
};

#define NCPUP ((uint32_t)(sizeof CPUP / sizeof CPUP[0]))

uint32_t
lt_ktnum(void)
{
    assert(NPATH > 0u);
    assert(NCPUP > 0u);
    return NPATH;
}

const char *
lt_ktpth(uint32_t i)
{
    assert(NPATH > 0u);
    assert(LT_MAX_KPATH > 0u);

    return (i < NPATH) ? PATHS[i] : NULL;
}

/* ---- Writing one line ---- */

static int line(char *buf, uint32_t n, uint32_t *at, const char *name,
                uint64_t v)
{
    int k;

    assert(buf != NULL);
    assert(at != NULL);

    if (*at >= n) return 0;
    k = snprintf(buf + *at, n - *at, "%s %llu\n", name, (unsigned long long)v);
    if (k < 0 || (uint32_t)k >= n - *at) return 0;
    *at += (uint32_t)k;
    return 1;
}

static int rows(char *buf, uint32_t n, uint32_t *at, uint8_t kind, int *ok)
{
    const lt_dvst_t *d = lt_dvix(0u);

    assert(buf != NULL);
    assert(ok != NULL);

    for (uint32_t i = 0u; i < lt_dvnprp(d); i++) {
        const lt_dprp_t *r = lt_dvprp(d, i);
        if (r == NULL || r->kind != kind) continue;
        if (!r->known) {
            (void)LT_WHY(LT_W_KNOTOPO, LT_KE_NOENT, r->doc, 0u, i, kind);
            continue;
        }
        if (kind == LT_DP_LINK && strcmp(r->name, "weight") == 0) {
            *ok &= line(buf, n, at, "node_from", 1u);
            *ok &= line(buf, n, at, "node_to", 0u);
        }
        *ok &= line(buf, n, at, r->name, r->val);
    }
    return *ok;
}

/* ---- Each file ---- */

static int gpunode(char *buf, uint32_t n, uint32_t *at)
{
    int ok = 1;

    assert(buf != NULL);
    assert(at != NULL);

    (void)rows(buf, n, at, LT_DP_NODE, &ok);
    ok &= line(buf, n, at, "max_engine_clk_ccompute", lt_dvhs()->mhz);
    return ok;
}

static int cpunode(char *buf, uint32_t n, uint32_t *at)
{
    const lt_dhst_t *h = lt_dvhs();
    int ok = 1;

    assert(buf != NULL);
    assert(at != NULL);

    for (uint32_t i = 0u; i < NCPUP; i++) {
        uint64_t v = 0u;
        if (i == 0u) v = h->ncpu;
        if (i == 2u) v = 1u;
        if (i == 4u) v = 1u;
        if (i == 6u) v = h->apic;
        ok &= line(buf, n, at, CPUP[i], v);
    }
    ok &= line(buf, n, at, "max_engine_clk_ccompute", h->mhz);
    return ok;
}

static int cpumem(char *buf, uint32_t n, uint32_t *at)
{
    int ok = 1;

    assert(buf != NULL);
    assert(at != NULL);

    ok &= line(buf, n, at, "heap_type", LT_SF_MEM_HEAP_TYPE_SYSTEM);
    ok &= line(buf, n, at, "size_in_bytes", lt_dvhs()->mem);
    ok &= line(buf, n, at, "flags", 0u);
    ok &= line(buf, n, at, "width", 0u);
    ok &= line(buf, n, at, "mem_clk_max", 0u);
    return ok;
}

static int cpulink(char *buf, uint32_t n, uint32_t *at)
{
    const lt_dvst_t *d = lt_dvix(0u);
    int ok = 1;

    assert(buf != NULL);
    assert(at != NULL);

    for (uint32_t i = 0u; i < lt_dvnprp(d); i++) {
        const lt_dprp_t *r = lt_dvprp(d, i);
        if (r == NULL || r->kind != LT_DP_LINK) continue;
        if (!r->known) {
            (void)LT_WHY(LT_W_KNOTOPO, LT_KE_NOENT, r->doc, 0u, i, LT_DP_LINK);
            continue;
        }
        if (strcmp(r->name, "weight") == 0) {
            ok &= line(buf, n, at, "node_from", 0u);
            ok &= line(buf, n, at, "node_to", 1u);
        }
        ok &= line(buf, n, at, r->name, r->val);
    }
    return ok;
}

static int fixed(char *buf, uint32_t n, uint32_t *at, const char *s)
{
    size_t k = strlen(s);

    assert(buf != NULL);
    assert(s != NULL);

    if (*at + k >= n) return 0;
    memcpy(buf + *at, s, k);
    *at += (uint32_t)k;
    buf[*at] = '\0';
    return 1;
}

static int gpuid(char *buf, uint32_t n, uint32_t *at)
{
    int k;

    assert(buf != NULL);
    assert(at != NULL);

    k = snprintf(buf, n, "%u\n", lt_dvnod(lt_dvix(0u))->gpu);
    if (k < 0 || (uint32_t)k >= n) return 0;
    *at = (uint32_t)k;
    return 1;
}

/* ---- One file ---- */

int
lt_ktrd(const char *path, char *buf, uint32_t n)
{
    uint32_t at = 0u, i;
    int      ok = 1;

    assert(path != NULL);
    assert(buf != NULL);

    if (n == 0u) return LT_KE_INVAL;
    if (!lt_dvon(lt_dvix(0u))) return LT_KE_NODEV;
    buf[0] = '\0';
    for (i = 0u; i < NPATH; i++)
        if (strcmp(path, PATHS[i]) == 0) break;

    switch (i) {
    case 0u:  ok &= fixed(buf, n, &at, "1\n"); break;
    case 1u:  ok &= line(buf, n, &at, "platform_oem", 0u);
              ok &= line(buf, n, &at, "platform_id", 0u);
              ok &= line(buf, n, &at, "platform_rev", 0u); break;
    case 2u:  ok &= fixed(buf, n, &at, "0\n"); break;
    case 3u:  ok &= fixed(buf, n, &at, "\n"); break;
    case 4u:  ok &= cpunode(buf, n, &at); break;
    case 5u:  ok &= cpumem(buf, n, &at); break;
    case 6u:  ok &= cpulink(buf, n, &at); break;
    case 7u:  ok &= gpuid(buf, n, &at); break;
    case 8u:  ok &= fixed(buf, n, &at, "ip discovery\n"); break;
    case 9u:  ok &= gpunode(buf, n, &at); break;
    case 10u: ok &= rows(buf, n, &at, LT_DP_MEM, &ok); break;
    case 11u: ok &= rows(buf, n, &at, LT_DP_LINK, &ok); break;
    default:
        return (int)LT_WHY(LT_W_KNOTOPO, LT_KE_NOENT, path, 0u, NPATH, 0u);
    }
    if (!ok) return (int)LT_WHY(LT_W_KBADARG, LT_KE_NOMEM, path, 0u, at, n);
    return (int)at;
}
