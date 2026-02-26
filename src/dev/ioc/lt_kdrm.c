/*
 * lt_kdrm.c — the render node. libdrm asks it who it is and what it can
 * address, and the runtime mmaps every ordinary buffer through it; the
 * buffers are the same ones /dev/kfd handed out.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_kfd.h"
#include "lt_why.h"
#include "drm_ids.h"
#include "kern_ids.h"
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* ---- State ---- */

static uint8_t  BUF[LT_MAX_KBUF];
static int      FDS[LT_MAX_KFD];
static uint32_t NFD, NEXT;

static const char NAME[] = "amdgpu";
static const char DATE[] = "20150101";
static const char DESC[] = "AMD GPU";

static const char *const AMDN[] = {
    "gem_create", "gem_mmap", "ctx", "bo_list", "cs", "info", "gem_metadata",
    "gem_wait_idle", "gem_va", "wait_cs", "0x0a", "0x0b", "0x0c", "0x0d",
    "0x0e", "0x0f", "gem_op", "gem_userptr", "0x12", "vm", "fence_to_handle",
    "sched",
};

#define NAMDN ((uint32_t)(sizeof AMDN / sizeof AMDN[0]))

/* ---- The command number, pulled apart ---- */

static uint32_t ionr(uint32_t r)   { return r & 0xFFu; }
static uint32_t iotyp(uint32_t r)  { return (r >> 8) & 0xFFu; }
static uint32_t iosize(uint32_t r) { return (r >> 16) & 0x3FFFu; }

const char *
lt_rname(uint32_t nr)
{
    assert(NAMDN > 0u);
    assert(LT_DR_COMMAND_BASE == 64u);

    if (nr == LT_DR_IOCTL_VERSION % 256u) return "version";
    if (nr == LT_DR_IOCTL_GET_CLIENT % 256u) return "get_client";
    if (nr >= LT_DR_COMMAND_BASE && nr - LT_DR_COMMAND_BASE < NAMDN)
        return AMDN[nr - LT_DR_COMMAND_BASE];
    return "drm";
}

/* ---- The descriptor ---- */

int
lt_ropen(const char *path)
{
    size_t n = strlen(LT_DRM_PATH);

    assert(path != NULL);
    assert(NFD <= LT_MAX_KFD);

    if (strncmp(path, LT_DRM_PATH, n) != 0) return LT_KE_NODEV;
    if (strtoul(path + n, NULL, 10) != LT_KN_RENDER_MINOR) return LT_KE_NOENT;
    if (!lt_dvon(lt_dvix(0u)) && lt_dvini() != LT_OK) return LT_KE_NODEV;
    if (NFD >= LT_MAX_KFD) return LT_KE_NOMEM;

    for (uint32_t i = 0u; i < LT_MAX_KFD; i++)
        if (FDS[i] == 0) {
            FDS[i] = LT_DRM_FD0 + (int)(++NEXT);
            NFD++;
            return FDS[i];
        }
    return LT_KE_NOMEM;
}

int
lt_ris(int fd)
{
    assert(LT_MAX_KFD > 0u);
    assert(NFD <= LT_MAX_KFD);

    for (uint32_t i = 0u; i < LT_MAX_KFD; i++)
        if (FDS[i] != 0 && FDS[i] == fd) return 1;
    return 0;
}

int
lt_rclos(int fd)
{
    assert(LT_MAX_KFD > 0u);
    assert(NFD <= LT_MAX_KFD);

    for (uint32_t i = 0u; i < LT_MAX_KFD; i++)
        if (FDS[i] != 0 && FDS[i] == fd) {
            FDS[i] = 0;
            NFD--;
            return 0;
        }
    return LT_KE_BADF;
}

/* ---- A pointer the caller handed over ---- */

static int usr(uint64_t p, uint64_t n)
{
    assert(n != 0u);
    assert(n < (1ull << 32));

    return p != 0u && p + n < LT_KUTOP;
}

/* ---- Who the device says it is ---- */

static void field(uint8_t *a, uint32_t lenf, uint32_t ptrf, const char *s)
{
    uint64_t len = lt_dvg64(a, lenf), ptr = lt_dvg64(a, ptrf);
    size_t   n = strlen(s);

    assert(a != NULL);
    assert(s != NULL);

    if (len != 0u && usr(ptr, len))
        memcpy((void *)(uintptr_t)ptr, s, (len < n) ? (size_t)len : n);
    lt_dvp64(a, lenf, n);
}

static int h_ver(uint8_t *a)
{
    assert(a != NULL);
    assert(LT_KN_DRM_MAJOR == 3u);

    lt_dvp64(a, LT_DR_VERSION_VERSION_MAJOR, LT_KN_DRM_MAJOR);
    lt_dvp64(a, LT_DR_VERSION_VERSION_MINOR, LT_KN_DRM_MINOR);
    lt_dvp64(a, LT_DR_VERSION_VERSION_PATCHLEVEL, LT_KN_DRM_PATCH);
    field(a, LT_DR_VERSION_NAME_LEN, LT_DR_VERSION_NAME, NAME);
    field(a, LT_DR_VERSION_DATE_LEN, LT_DR_VERSION_DATE, DATE);
    field(a, LT_DR_VERSION_DESC_LEN, LT_DR_VERSION_DESC, DESC);
    return 0;
}

static int h_cli(uint8_t *a)
{
    assert(a != NULL);
    assert(LT_DR_Z_CLIENT == 40u);

    if (lt_dvg32(a, LT_DR_CLIENT_IDX) != 0u)
        return (int)LT_WHY(LT_W_KBADARG, LT_KE_INVAL, "get_client", 0u,
                           lt_dvg32(a, LT_DR_CLIENT_IDX), 0u);
    lt_dvp64(a, LT_DR_CLIENT_AUTH, 1u);
    lt_dvp64(a, LT_DR_CLIENT_PID, 0u);
    lt_dvp64(a, LT_DR_CLIENT_UID, 0u);
    lt_dvp64(a, LT_DR_CLIENT_MAGIC, 0u);
    lt_dvp64(a, LT_DR_CLIENT_IOCS, 0u);
    return 0;
}

/* ---- What libdrm asks about the device ---- */

static void out(uint8_t *a, const uint8_t *v, uint32_t n)
{
    uint64_t ptr = lt_dvg64(a, LT_DR_INFO_RETURN_POINTER);
    uint32_t sz  = lt_dvg32(a, LT_DR_INFO_RETURN_SIZE);

    assert(a != NULL);
    assert(v != NULL);

    if (sz != 0u && usr(ptr, sz)) memcpy((void *)(uintptr_t)ptr, v, (sz < n) ? sz : n);
}

static int q_dev(uint8_t *a)
{
    static uint8_t d[LT_DR_Z_DEVICE];

    assert(a != NULL);
    assert(LT_DR_Z_DEVICE == 440u);

    memset(d, 0, sizeof d);
    lt_dvp64(d, LT_DR_DEVICE_DEVICE_ID, lt_dvnod(lt_dvix(0u))->devi);
    lt_dvp64(d, LT_DR_DEVICE_FAMILY, LT_DR_FAMILY_GC_11_0_0);
    lt_dvp64(d, LT_DR_DEVICE_GPU_COUNTER_FREQ,
             lt_dvnod(lt_dvix(0u))->tick / 1000u);
    lt_dvp64(d, LT_DR_DEVICE_VIRTUAL_ADDRESS_OFFSET, LT_KN_VA_OFFSET);
    lt_dvp64(d, LT_DR_DEVICE_VIRTUAL_ADDRESS_MAX, LT_KN_VA_MAX);
    lt_dvp64(d, LT_DR_DEVICE_VIRTUAL_ADDRESS_ALIGNMENT, LT_KN_VA_ALIGN);
    lt_dvp64(d, LT_DR_DEVICE_HIGH_VA_OFFSET,
             ((uint64_t)LT_KN_VA_HIGH_OFF_HI << 32) | LT_KN_VA_HIGH_OFF_LO);
    lt_dvp64(d, LT_DR_DEVICE_HIGH_VA_MAX,
             ((uint64_t)LT_KN_VA_HIGH_MAX_HI << 32) | LT_KN_VA_HIGH_MAX_LO);
    lt_dvp64(d, LT_DR_DEVICE_PTE_FRAGMENT_SIZE, LT_KN_VA_ALIGN);
    lt_dvp64(d, LT_DR_DEVICE_GART_PAGE_SIZE, LT_KN_VA_ALIGN);
    (void)LT_WHY(LT_W_KNOTOPO, LT_KE_OK, "dev_info: shader, cu, clock and cache fields want ip discovery gc_info and the SMU",
                 0u, LT_DR_INFO_DEV_INFO, 0u);
    out(a, d, sizeof d);
    return 0;
}

static int q_mmr(uint8_t *a)
{
    uint8_t  v[4];
    uint32_t off = lt_dvg32(a, LT_DR_INFO_MMR_DWORD_OFFSET);
    uint32_t cnt = lt_dvg32(a, LT_DR_INFO_MMR_COUNT);

    assert(a != NULL);
    assert(LT_DR_MMR_GB_ADDR_CONFIG != 0u);

    if (off != LT_DR_MMR_GB_ADDR_CONFIG || cnt != 1u)
        return (int)LT_WHY(LT_W_KNOTOPO, LT_KE_INVAL,
                           "read_mmr_reg: only GB_ADDR_CONFIG has a reset value in the tree",
                           0u, off, cnt);
    lt_dvp64(v, 0x00040000u, LT_KN_GB_ADDR_CONFIG);
    out(a, v, 4u);
    return 0;
}

static int h_info(uint8_t *a)
{
    uint8_t  one[4];
    uint32_t q = lt_dvg32(a, LT_DR_INFO_QUERY);

    assert(a != NULL);
    assert(LT_DR_Z_INFO == 32u);

    switch (q) {
    case LT_DR_INFO_ACCEL_WORKING:
        lt_dvp64(one, 0x00040000u, 1u);
        out(a, one, 4u);
        return 0;
    case LT_DR_INFO_DEV_INFO:      return q_dev(a);
    case LT_DR_INFO_READ_MMR_REG:  return q_mmr(a);
    default: break;
    }
    return (int)LT_WHY(LT_W_KNOIOC, LT_KE_INVAL, "amdgpu_info", 0u, q,
                       LT_DR_INFO_DEV_INFO);
}

/* ---- One call ---- */

int
lt_rioc(int fd, uint32_t req, void *arg)
{
    uint32_t nr = ionr(req), usz = iosize(req), ksz, asz;
    int      rc;

    assert(LT_MAX_KBUF >= 4096u);
    assert(LT_DR_IOCTL_BASE == 100u);

    if (!lt_ris(fd))
        return (int)LT_WHY(LT_W_KNOFD, LT_KE_BADF, "drm", 0u, (uint32_t)fd, NFD);
    if (iotyp(req) != LT_DR_IOCTL_BASE)
        return (int)LT_WHY(LT_W_KBADREQ, LT_KE_INVAL, "drm", 0u, iotyp(req),
                           LT_DR_IOCTL_BASE);

    if (nr == ionr(LT_DR_IOCTL_VERSION))         ksz = LT_DR_Z_VERSION;
    else if (nr == ionr(LT_DR_IOCTL_GET_CLIENT)) ksz = LT_DR_Z_CLIENT;
    else if (nr == ionr(LT_DR_IOCTL_AMDGPU_INFO)) ksz = LT_DR_Z_INFO;
    else return (int)LT_WHY(LT_W_KNOIOC, LT_KE_NOSYS, lt_rname(nr), 0u, nr,
                            LT_DR_COMMAND_BASE);

    asz = (ksz > usz) ? ksz : usz;
    if (asz > LT_MAX_KBUF || arg == NULL)
        return (int)LT_WHY(LT_W_KBADARG, LT_KE_INVAL, lt_rname(nr), 0u, asz,
                           LT_MAX_KBUF);
    memcpy(BUF, arg, usz);
    memset(BUF + usz, 0, asz - usz);

    if (nr == ionr(LT_DR_IOCTL_VERSION))         rc = h_ver(BUF);
    else if (nr == ionr(LT_DR_IOCTL_GET_CLIENT)) rc = h_cli(BUF);
    else                                         rc = h_info(BUF);
    if (rc != 0) return rc;

    memcpy(arg, BUF, usz);
    return 0;
}

/* ---- Where a mapping on this descriptor reaches ---- */

int
lt_rmmap(int fd, uint64_t off, uint64_t len, uint64_t *poff)
{
    const lt_dbo_t *b;

    assert(poff != NULL);
    assert(LT_MAX_KFD > 0u);

    if (!lt_ris(fd))
        return (int)LT_WHY(LT_W_KNOFD, LT_KE_BADF, "drm mmap", 0u, (uint32_t)fd, NFD);
    b = lt_dvmof(lt_dvix(0u), off, len);
    if (b == NULL)
        return (int)LT_WHY(LT_W_KMMAPOFF, LT_KE_INVAL, "drm mmap", 0u,
                           (uint32_t)(off >> 20), (uint32_t)len);
    *poff = off - lt_dvmbas(lt_dvix(0u));
    return 0;
}
