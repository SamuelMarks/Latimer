/*
 * lt_dvtp.c — what the node says about itself, one property at a time,
 * each with the document that would settle it and, once one has, the
 * source its value came from.
 *
 * (c) 2026 Zane Hambly.
 */

#include "dvc.h"
#include "lt_why.h"
#include <string.h>
#include <assert.h>

/* ---- The names, and what would settle each ---- */

#define N(n, d)  { n, d, NULL, 0u, LT_DP_NODE,  0u, { 0 } }
#define M(n, d)  { n, d, NULL, 0u, LT_DP_MEM,   0u, { 0 } }
#define L(n, d)  { n, d, NULL, 0u, LT_DP_LINK,  0u, { 0 } }
#define D(n, d)  { n, d, NULL, 0u, LT_DP_TTDEV, 0u, { 0 } }
#define V(n, d)  { n, d, NULL, 0u, LT_DP_TTDRV, 0u, { 0 } }
#define S(n, d)  { n, d, NULL, 0u, LT_DP_TTSYS, 0u, { 0 } }

static const char GCI[] = "ip discovery gc_info";

static const lt_dprp_t AMD[] = {
    N("cpu_cores_count", "kfd_crat.c: a dGPU node has no CPU core"),
    N("simd_count", "ip discovery gc_info and CC_GC_SHADER_ARRAY_CONFIG"),
    N("mem_banks_count", "kfd_crat.c: one public frame buffer bank"),
    N("caches_count", "ip discovery gc_info cache sizes"),
    N("io_links_count", "kfd_crat.c kfd_fill_gpu_direct_io_link_to_cpu"),
    N("p2p_links_count", "one GPU: kfd_dev_create_p2p_links adds none"),
    N("cpu_core_id_base", "kfd_crat.c: a dGPU node has no CPU core"),
    N("simd_id_base", "kfd_crat.c gpu_processor_id_low"),
    N("max_waves_per_simd", GCI),
    N("lds_size_in_kb", GCI),
    N("gds_size_in_kb", "kfd_topology.c never sets it"),
    N("num_gws", "kfd_gws_init, gated on MEC firmware"),
    N("wave_front_size", GCI),
    N("array_count", GCI),
    N("simd_arrays_per_engine", GCI),
    N("cu_per_simd_array", GCI),
    N("simd_per_cu", "bif_5_0_enum.h NUM_SIMD_PER_CU"),
    N("max_slots_scratch_cu", GCI),
    N("gfx_target_version", "kfd_device.c IP_VERSION"),
    N("vendor_id", "the model's identity"),
    N("device_id", "the model has no PCI device id"),
    N("location_id", "the model has no PCI location"),
    N("domain", "the model has no PCI domain"),
    N("drm_render_minor", "drm_drv.c 64 * DRM_MINOR_RENDER"),
    N("hive_id", "no XGMI hive"),
    N("num_sdma_engines", "ip discovery SDMA instance count"),
    N("num_sdma_xgmi_engines", "kfd_device.c: none without XGMI"),
    N("num_sdma_queues_per_engine", "kfd_device.c per SDMA version"),
    N("num_cp_queues", "the gfx driver's MEC pipes and queues less amdgpu's kcq"),
    N("max_engine_clk_fcompute", "SMU via amdgpu_dpm_get_sclk"),
    N("local_mem_size", "kfd_topology.c prints 0ULL"),
    N("fw_version", "MEC firmware header"),
    N("capability", "kfd_topology.c kfd_topology_set_capabilities"),
    N("capability2", "kfd_topology.c kfd_topology_set_capabilities"),
    N("debug_prop", "kfd_topology.c kfd_topology_set_capabilities"),
    N("sdma_fw_version", "SDMA firmware header"),
    N("unique_id", "SMU unique id"),
    N("num_xcc", "amdgpu_gfx.c xcc_mask for one partition"),
    M("heap_type", "kfd_crat.c: no private frame buffer"),
    M("size_in_bytes", "the model's pool"),
    M("flags", "kfd_crat.c kfd_parse_subtype_mem"),
    M("width", "VBIOS vram_width"),
    M("mem_clk_max", "SMU via amdgpu_amdkfd_get_local_mem_info"),
    L("type", "kfd_crat.c: not XGMI"),
    L("version_major", "kfd_crat.c leaves it zero"),
    L("version_minor", "kfd_crat.c leaves it zero"),
    L("weight", "kfd_crat.c kfd_parse_subtype_iolink"),
    L("min_latency", "kfd_crat.c leaves it zero"),
    L("max_latency", "kfd_crat.c leaves it zero"),
    L("min_bandwidth", "PCIe link speed and width"),
    L("max_bandwidth", "PCIe link speed and width"),
    L("recommended_transfer_size", "kfd_crat.c leaves it zero"),
    L("flags", "kfd_topology.c: host atomics reach the model"),
};

static const lt_dprp_t TT[] = {
    D("vendor_id", "tt-umd pci_ids.h and cpuset_lib.hpp"),
    D("device_id", "tt-umd pci_ids.h"),
    D("subsystem_vendor_id", "the card's config space, or tt-kmd"),
    D("subsystem_id", "the card's config space, or tt-kmd"),
    D("bus_dev_fn", "the model has no PCI location"),
    D("max_dma_buf_size_log2", "tt-kmd's DMA buffer ceiling"),
    D("pci_domain", "the model has no PCI domain"),
    V("driver_version", "tt-kmd's ioctl API version"),
    V("driver_version_major", "tt-kmd's release"),
    V("driver_version_minor", "tt-kmd's release"),
    V("driver_version_patch", "tt-kmd's release"),
    S("numa_node", "the host's placement of the function"),
    S("revision", "the card's config space"),
};

#define NAMD ((uint32_t)(sizeof AMD / sizeof AMD[0]))
#define NTT  ((uint32_t)(sizeof TT / sizeof TT[0]))

/* ---- A presented target's rows, names first and values after ---- */

static const lt_dprp_t *names(uint32_t vend, uint32_t *n)
{
    assert(n != NULL);
    assert(NAMD <= LT_MAX_DPRP && NTT <= LT_MAX_DPRP);

    *n = 0u;
    if (vend == LT_DPV_AMD) { *n = NAMD; return AMD; }
    if (vend == LT_DPV_TT)  { *n = NTT;  return TT; }
    return NULL;
}

static uint32_t find(const lt_dprp_t *p, uint32_t n, const char *name,
                     uint32_t kind)
{
    assert(p != NULL);
    assert(name != NULL);

    for (uint32_t i = 0u; i < n && i < LT_MAX_DPRP; i++)
        if (p[i].kind == kind && strcmp(p[i].name, name) == 0) return i;
    return LT_MAX_DPRP;
}

uint32_t
lt_dvtpf(lt_dprp_t *out, uint32_t max, uint32_t vend, uint32_t tgt)
{
    const lt_dprp_t *t;
    uint32_t         n = 0u;

    assert(out != NULL);
    assert(max <= LT_MAX_DPRP);

    t = names(vend, &n);
    if (t == NULL || n > max) return 0u;
    memcpy(out, t, (size_t)n * sizeof *t);
    for (uint32_t i = 0u; i < lt_dpvn; i++) {
        const lt_dpv_t *v = &lt_dpv[i];
        uint32_t        k;

        if (v->vend != vend || v->tgt != tgt) continue;
        k = find(out, n, v->name, v->kind);
        if (k >= n) continue;
        out[k].val   = v->val;
        out[k].src   = v->src;
        out[k].known = 1u;
    }
    return n;
}

/* ---- Coming up ---- */

void
lt_dvtpi(lt_dvst_t *d)
{
    assert(d != NULL);
    assert(NAMD <= LT_MAX_DPRP);

    d->nprp = lt_dvtpf(d->prp, LT_MAX_DPRP, LT_DPV_AMD, d->nod.tgt);
}

/* ---- The host around the node, which is not any device's state ---- */

static lt_dhst_t HST;

void
lt_dvhcl(void)
{
    assert(LT_MAX_DPRP > 0u);
    assert(NAMD > 0u);
    memset(&HST, 0, sizeof HST);
}

lt_res_t
lt_dvhst(uint32_t ncpu, uint32_t apic, uint64_t mem, uint32_t mhz)
{
    assert(LT_MAX_DPRP > 0u);
    assert(NAMD > 0u);

    if (ncpu == 0u) return LT_WHY(LT_W_KBADARG, LT_EBAD, "host", 0u, ncpu, 1u);
    HST.ncpu = ncpu;
    HST.apic = apic;
    HST.mem  = mem;
    HST.mhz  = mhz;
    return LT_OK;
}

const lt_dhst_t *
lt_dvhs(void)
{
    assert(LT_MAX_DPRP > 0u);
    assert(NAMD > 0u);
    return &HST;
}

/* ---- Reading the rows ---- */

uint32_t
lt_dvnprp(const lt_dvst_t *d)
{
    assert(d != NULL);
    assert(d->nprp <= LT_MAX_DPRP);
    return d->nprp;
}

const lt_dprp_t *
lt_dvprp(const lt_dvst_t *d, uint32_t i)
{
    assert(d != NULL);
    assert(d->nprp <= LT_MAX_DPRP);

    if (i >= d->nprp) return NULL;
    return &d->prp[i];
}

/* ---- What the operator states in place of a document ---- */

lt_res_t
lt_dvpset(lt_dvst_t *d, const char *name, uint64_t v)
{
    uint32_t   kind = LT_DP_NODE;
    uint32_t   i;
    lt_dprp_t *w;

    assert(d != NULL);
    assert(d->nprp <= LT_MAX_DPRP);

    if (strncmp(name, "mem.", 4u) == 0)       { kind = LT_DP_MEM;  name += 4; }
    else if (strncmp(name, "link.", 5u) == 0) { kind = LT_DP_LINK; name += 5; }

    i = find(d->prp, d->nprp, name, kind);
    if (i >= LT_MAX_DPRP)
        return LT_WHY(LT_W_KNOTOPO, LT_EBAD, name, 0u, kind, 0u);
    if (d->prp[i].known)
        return LT_WHY(LT_W_KBADARG, LT_EBAD, name, 0u, kind, 1u);

    w = &d->prp[i];
    w->val   = v;
    w->known = 1u;
    w->src   = "operator";
    return LT_OK;
}
