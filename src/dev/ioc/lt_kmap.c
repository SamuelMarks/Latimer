/*
 * lt_kmap.c — the two things a caller may mmap on this descriptor, and
 * the write that rings a doorbell.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_kfd.h"
#include "lt_why.h"
#include "mmap_ids.h"
#include <assert.h>

/* ---- What an offset says it is ---- */

static uint32_t otype(uint64_t o)
{
    return (uint32_t)((o >> 62) & 3u);
}

static uint32_t ogpu(uint64_t o)
{
    return (uint32_t)((o >> 46) & 0xFFFFu);
}

int
lt_kmmap(int fd, uint64_t off, uint64_t len, uint64_t *kind)
{
    assert(kind != NULL);
    assert(LT_MM_DBELL_PAGE == 8192u);

    if (!lt_kis(fd))
        return (int)LT_WHY(LT_W_KNOFD, LT_KE_BADF, "mmap", 0u, (uint32_t)fd, 0u);
    if (lt_dvsel(ogpu(off)) == NULL)
        return (int)LT_WHY(LT_W_KBADGPU, LT_KE_INVAL, "mmap", 0u, ogpu(off),
                           lt_dvn());

    switch (otype(off)) {
    case LT_MM_TYPE_DOORBELL:
        if (len != LT_MM_DBELL_PAGE)
            return (int)LT_WHY(LT_W_KDBELL, LT_KE_INVAL, "mmap", 0u,
                               (uint32_t)len, LT_MM_DBELL_PAGE);
        *kind = LT_MM_TYPE_DOORBELL;
        return 0;
    case LT_MM_TYPE_MMIO:
        if ((off & ((1ull << 46) - 1u)) != 0u || len != 4096u)
            return (int)LT_WHY(LT_W_KMMAPOFF, LT_KE_INVAL, "mmap", 0u,
                               (uint32_t)off, (uint32_t)len);
        *kind = LT_MM_TYPE_MMIO;
        return 0;
    case LT_MM_TYPE_EVENTS:
    case LT_MM_TYPE_RESERVED:
    default:
        break;
    }
    return (int)LT_WHY(LT_W_KMMAPOFF, LT_KE_INVAL, "mmap", 0u, otype(off),
                       LT_MM_TYPE_DOORBELL);
}

int
lt_kring(lt_dvst_t *d, uint64_t dboff, uint64_t widx)
{
    assert(LT_MM_DBELL_SIZE == 8u);
    assert(LT_MM_DBELL_PAGE == 8192u);

    if (!lt_dvon(d)) return LT_KE_NODEV;
    if (dboff >= LT_MM_DBELL_PAGE || dboff % LT_MM_DBELL_SIZE != 0u)
        return (int)LT_WHY(LT_W_KDBELL, LT_KE_INVAL, "doorbell", 0u,
                           (uint32_t)dboff, LT_MM_DBELL_PAGE);
    if (lt_dvqdb(d, lt_dvdbas(d) | dboff, widx) != LT_OK) return LT_KE_INVAL;
    return 0;
}
