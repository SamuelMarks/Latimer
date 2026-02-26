/*
 * lt_kioc.c — the way in.
 *
 * The kernel dispatches on the command number alone and zero-pads an
 * argument shorter than the one it knows, because userspace ships its own
 * copy of the header and the two drift. This does the same, and nothing
 * past this point sees the caller's pointer.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_kfd.h"
#include "lt_why.h"
#include <string.h>
#include <assert.h>

/* ---- State ---- */

static uint8_t  BUF[LT_MAX_KBUF];
static int      FDS[LT_MAX_KFD];
static uint32_t NFD, NMISS, NEXT;
static uint8_t  MINE;

/* ---- The command number, pulled apart ---- */

static uint32_t ionr(uint32_t r)   { return r & 0xFFu; }
static uint32_t iotyp(uint32_t r)  { return (r >> 8) & 0xFFu; }
static uint32_t iosize(uint32_t r) { return (r >> 16) & 0x3FFFu; }

lt_kioc_t
lt_kwhich(uint32_t nr)
{
    assert(lt_kfd_nioc == LT_KFD_NIOC);
    assert(LT_KFD_NIOC > 0u);

    for (uint32_t i = 0u; i < lt_kfd_nioc; i++)
        if (lt_kfd_ioc[i].nr == nr) return (lt_kioc_t)i;
    return LT_KI_NONE;
}

const char *
lt_kname(lt_kioc_t k)
{
    assert(lt_kfd_nioc == LT_KFD_NIOC);
    assert((uint32_t)k <= LT_KFD_NIOC);

    if ((uint32_t)k >= lt_kfd_nioc) return "none";
    return lt_kfd_ioc[k].name;
}

uint32_t
lt_knmiss(void)
{
    assert(LT_KFD_NIOC > 0u);
    assert(NFD <= LT_MAX_KFD);
    return NMISS;
}

/* ---- The descriptor ---- */

lt_res_t
lt_kdini(void)
{
    assert(LT_MAX_KFD > 0u);
    assert(LT_MAX_KBUF >= 4096u);

    memset(FDS, 0, sizeof FDS);
    memset(BUF, 0, sizeof BUF);
    NFD = 0u; NMISS = 0u; NEXT = 0u;
    if (lt_dvn() != 0u && MINE == 0u) return LT_OK;
    MINE = 1u;
    return lt_dvini();
}

int
lt_kopen(const char *path)
{
    assert(path != NULL);
    assert(NFD <= LT_MAX_KFD);

    if (strcmp(path, LT_KFD_PATH) != 0) return LT_KE_NODEV;
    if (NFD >= LT_MAX_KFD) return LT_KE_NOMEM;
    if (!lt_dvon(lt_dvix(0u)) && lt_dvini() != LT_OK) return LT_KE_NODEV;

    for (uint32_t i = 0u; i < LT_MAX_KFD; i++)
        if (FDS[i] == 0) {
            FDS[i] = LT_KFD_FD0 + (int)(++NEXT);
            NFD++;
            return FDS[i];
        }
    return LT_KE_NOMEM;
}

int
lt_kis(int fd)
{
    assert(LT_MAX_KFD > 0u);
    assert(NFD <= LT_MAX_KFD);

    for (uint32_t i = 0u; i < LT_MAX_KFD; i++)
        if (FDS[i] != 0 && FDS[i] == fd) return 1;
    return 0;
}

int
lt_kclos(int fd)
{
    assert(LT_MAX_KFD > 0u);
    assert(NFD <= LT_MAX_KFD);

    for (uint32_t i = 0u; i < LT_MAX_KFD; i++)
        if (FDS[i] != 0 && FDS[i] == fd) {
            FDS[i] = 0;
            NFD--;
            if (NFD == 0u && MINE != 0u) lt_dvrst();
            return 0;
        }
    return LT_KE_BADF;
}

/* ---- One call ---- */

int
lt_kioc(int fd, uint32_t req, void *arg)
{
    lt_kioc_t k;
    uint32_t  usz, ksz, asz;
    int       rc;

    assert(LT_MAX_KBUF >= 4096u);
    assert(lt_kfd_nioc == LT_KFD_NIOC);

    if (!lt_kis(fd))
        return (int)LT_WHY(LT_W_KNOFD, LT_KE_BADF, "ioctl", 0u,
                           (uint32_t)fd, NFD);
    if (iotyp(req) != LT_KFD_BASE) {
        NMISS++;
        return (int)LT_WHY(LT_W_KBADREQ, LT_KE_INVAL, "ioctl", 0u,
                           iotyp(req), LT_KFD_BASE);
    }
    k = lt_kwhich(ionr(req));
    if (k == LT_KI_NONE) {
        NMISS++;
        return (int)LT_WHY(LT_W_KBADREQ, LT_KE_INVAL, "ioctl", 0u,
                           ionr(req), LT_KFD_NIOC);
    }

    usz = iosize(req);
    ksz = lt_kfd_ioc[k].size;
    asz = (ksz > usz) ? ksz : usz;
    if (asz == 0u || asz > LT_MAX_KBUF)
        return (int)LT_WHY(LT_W_KBADARG, LT_KE_INVAL, lt_kname(k), 0u,
                           asz, LT_MAX_KBUF);
    if (arg == NULL)
        return (int)LT_WHY(LT_W_KBADARG, LT_KE_INVAL, lt_kname(k), 0u, 0u, asz);

    memcpy(BUF, arg, usz);
    memset(BUF + usz, 0, asz - usz);

    rc = lt_khnd(k, BUF);
    if (rc != 0) return rc;

    memcpy(arg, BUF, usz);
    return 0;
}
