/*
 * lt_rgsoc.c — what the driver reads at probe: the discovery binary the
 * model writes into the top of its own VRAM, in the layout discovery.h
 * declares, listing the blocks the ASIC spec says it is made of.
 *
 * (c) 2026 Zane Hambly.
 */

#include "reg.h"
#include <string.h>
#include <assert.h>

/* ---- Where the binary goes ---- */

uint64_t
lt_rgdsc(void)
{
    assert(LT_DS_DISCOVERY_TMR_OFFSET > LT_DS_DISCOVERY_TMR_SIZE);
    assert(lt_dvvsz() > LT_DS_DISCOVERY_TMR_OFFSET);
    return lt_dvvsz() - LT_DS_DISCOVERY_TMR_OFFSET;
}

/* ---- Byte sums, the way amdgpu_discovery_calculate_checksum takes them ---- */

static uint16_t sum(const uint8_t *p, uint32_t n)
{
    uint16_t s = 0u;

    assert(p != NULL);
    assert(n <= LT_MAX_RDISC);

    for (uint32_t i = 0u; i < n; i++) s = (uint16_t)(s + p[i]);
    return s;
}

static void put(uint8_t *p, uint32_t f, uint64_t v)
{
    assert(p != NULL);
    assert((f >> 16) <= 8u);
    lt_dvp64(p, f, v);
}

/* ---- The tables ---- */

static uint32_t ips(uint8_t *bin, uint32_t at)
{
    const lt_rgasic_t *a = LT_RG.asic;
    uint32_t o = at + LT_DS_Z_DHDR;

    assert(a != NULL);
    assert(a->nblk <= LT_RB_COUNT);

    put(bin + at, LT_DS_DHDR_DIE_ID, 0u);
    put(bin + at, LT_DS_DHDR_NUM_IPS, a->nblk);
    for (uint32_t i = 0u; i < a->nblk && i < LT_RB_COUNT; i++) {
        const lt_rgblk_t *b = &a->blk[i];
        uint8_t *ip = bin + o;
        put(ip, LT_DS_IPV4_HW_ID, b->hwid);
        put(ip, LT_DS_IPV4_INSTANCE_NUMBER, 0u);
        put(ip, LT_DS_IPV4_NUM_BASE_ADDRESS, LT_RG_NSEG);
        put(ip, LT_DS_IPV4_MAJOR, b->maj);
        put(ip, LT_DS_IPV4_MINOR, b->min);
        put(ip, LT_DS_IPV4_REVISION, b->rev);
        for (uint32_t s = 0u; s < LT_RG_NSEG; s++)
            put(ip, (LT_DS_IPV4_BASE_ADDRESS & 0xFFFF0000u)
                    | ((LT_DS_IPV4_BASE_ADDRESS & 0xFFFFu) + 4u * s), b->base[s]);
        o += (LT_DS_IPV4_BASE_ADDRESS & 0xFFFFu) + 4u * LT_RG_NSEG;
    }
    return o - at;
}

static uint32_t gcinfo(uint8_t *g)
{
    assert(g != NULL);
    assert(LT_DS_Z_GCINFO == 88u);

    put(g, LT_DS_GHDR_TABLE_ID, LT_DS_GC_TABLE_ID);
    put(g, LT_DS_GHDR_VERSION_MAJOR, 1u);
    put(g, LT_DS_GHDR_VERSION_MINOR, 0u);
    put(g, LT_DS_GHDR_SIZE, LT_DS_Z_GCINFO);
    put(g, LT_DS_GCINFO_GC_NUM_SE, LT_MD_GC_NUM_SE);
    put(g, LT_DS_GCINFO_GC_NUM_WGP0_PER_SA, LT_MD_GC_NUM_WGP0);
    put(g, LT_DS_GCINFO_GC_NUM_WGP1_PER_SA, LT_MD_GC_NUM_WGP1);
    put(g, LT_DS_GCINFO_GC_NUM_RB_PER_SE, LT_MD_GC_NUM_RB_PER_SE);
    put(g, LT_DS_GCINFO_GC_NUM_GL2C, LT_MD_GC_NUM_GL2C);
    put(g, LT_DS_GCINFO_GC_NUM_GPRS, LT_MD_GC_NUM_GPRS);
    put(g, LT_DS_GCINFO_GC_WAVE_SIZE, LT_MD_GC_WAVE_SIZE);
    put(g, LT_DS_GCINFO_GC_MAX_WAVES_PER_SIMD, LT_MD_GC_MAX_WAVES);
    put(g, LT_DS_GCINFO_GC_LDS_SIZE, LT_MD_GC_LDS_SIZE);
    put(g, LT_DS_GCINFO_GC_NUM_SC_PER_SE, LT_MD_GC_NUM_SC_PER_SE);
    put(g, LT_DS_GCINFO_GC_NUM_SA_PER_SE, LT_MD_GC_NUM_SA_PER_SE);
    put(g, LT_DS_GCINFO_GC_NUM_PACKER_PER_SC, LT_MD_GC_NUM_PACKER);
    put(g, LT_DS_GCINFO_GC_NUM_GL2A, LT_MD_GC_NUM_GL2A);
    return LT_DS_Z_GCINFO;
}

static void tinfo(uint8_t *bin, uint32_t idx, uint32_t off, uint32_t size)
{
    uint8_t *t = bin + (LT_DS_BHDR_TABLE_LIST & 0xFFFFu) + idx * LT_DS_Z_TINFO;

    assert(idx < LT_DS_TOTAL_TABLES);
    assert(off + size <= LT_MAX_RDISC);

    put(t, LT_DS_TINFO_OFFSET, off);
    put(t, LT_DS_TINFO_CHECKSUM, sum(bin + off, size));
    put(t, LT_DS_TINFO_SIZE, size);
}

/* ---- The whole binary, checksummed ---- */

lt_res_t
lt_rgbld(void)
{
    uint8_t *bin = lt_dvpa(lt_dvix(0u), lt_rgdsc(), 0u, LT_MAX_RDISC);
    uint32_t ipoff = 64u, dieoff, n, gcoff, hvoff, end, after;

    assert(LT_DS_DISCOVERY_TMR_SIZE == LT_MAX_RDISC);
    assert(LT_DS_Z_BHDR <= 64u);

    if (bin == NULL) return LT_WHY(LT_W_RDISC, LT_EBAD, "vram", 0u,
                                   (uint32_t)lt_rgdsc(), LT_MAX_RDISC);
    memset(bin, 0, LT_MAX_RDISC);
    dieoff = ipoff + LT_DS_Z_IHDR;
    n = ips(bin, dieoff);
    put(bin + ipoff, LT_DS_IHDR_SIGNATURE, LT_DS_DISCOVERY_TABLE_SIGNATURE);
    put(bin + ipoff, LT_DS_IHDR_VERSION, 4u);
    put(bin + ipoff, LT_DS_IHDR_SIZE, LT_DS_Z_IHDR + n);
    put(bin + ipoff, LT_DS_IHDR_ID, 0u);
    put(bin + ipoff, LT_DS_IHDR_NUM_DIES, 1u);
    put(bin + ipoff + (LT_DS_IHDR_DIE_INFO & 0xFFFFu), LT_DS_DINFO_DIE_ID, 0u);
    put(bin + ipoff + (LT_DS_IHDR_DIE_INFO & 0xFFFFu), LT_DS_DINFO_DIE_OFFSET, dieoff);
    gcoff = (dieoff + n + 15u) & ~15u;
    (void)gcinfo(bin + gcoff);
    hvoff = (gcoff + LT_DS_Z_GCINFO + 15u) & ~15u;
    put(bin + hvoff, LT_DS_HHDR_SIGNATURE, LT_DS_HARVEST_TABLE_SIGNATURE);
    put(bin + hvoff, LT_DS_HHDR_VERSION, 1u);
    end = hvoff + LT_DS_Z_HTAB;
    if (end > LT_MAX_RDISC)
        return LT_WHY(LT_W_RDISC, LT_EFULL, "binary", 0u, end, LT_MAX_RDISC);

    put(bin, LT_DS_BHDR_BINARY_SIGNATURE, LT_DS_BINARY_SIGNATURE);
    put(bin, LT_DS_BHDR_VERSION_MAJOR, 1u);
    put(bin, LT_DS_BHDR_VERSION_MINOR, 0u);
    put(bin, LT_DS_BHDR_BINARY_SIZE, end);
    tinfo(bin, LT_DS_IP_DISCOVERY, ipoff, LT_DS_Z_IHDR + n);
    tinfo(bin, LT_DS_GC, gcoff, LT_DS_Z_GCINFO);
    tinfo(bin, LT_DS_HARVEST_INFO, hvoff, LT_DS_Z_HTAB);
    after = (LT_DS_BHDR_BINARY_CHECKSUM & 0xFFFFu) + (LT_DS_BHDR_BINARY_CHECKSUM >> 16);
    put(bin, LT_DS_BHDR_BINARY_CHECKSUM, sum(bin + after, end - after));
    return LT_OK;
}
