/*
 * lt_bgpu.c — driving the two cards and timing what they did.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_bgpu.h"
#include "lt_bclk.h"
#include "lt_vk.h"
#include "lt_why.h"
#include <assert.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

/* ---- Ceilings ---- */

#define G_NAME  256u
#define G_NVBUF 8u
#define G_NUMREG 4   /* per probe obj/bench/nvreg.txt */

/* ---- Rule 9 departures, the driver's own entry points ---- */

typedef int CUresult;
typedef unsigned long long CUdptr;
typedef void (*gvoid_t)(void);

typedef CUresult (*ginit_t)(unsigned);
typedef CUresult (*gdev_t)(int *, int);
typedef CUresult (*gname_t)(char *, int, int);
typedef CUresult (*gdatt_t)(int *, int, int);
typedef CUresult (*gctx_t)(void **, unsigned, int);
typedef CUresult (*gmodl_t)(void **, const void *);
typedef CUresult (*gunmod_t)(void *);
typedef CUresult (*gfunc_t)(void **, void *, const char *);
typedef CUresult (*gattr_t)(int *, int, void *);
typedef CUresult (*galoc_t)(CUdptr *, size_t);
typedef CUresult (*gh2d_t)(CUdptr, const void *, size_t);
typedef CUresult (*gd2h_t)(void *, CUdptr, size_t);
typedef CUresult (*glnch_t)(void *, unsigned, unsigned, unsigned, unsigned,
                            unsigned, unsigned, unsigned, void *, void **,
                            void **);
typedef CUresult (*gsync_t)(void);
typedef CUresult (*gevcr_t)(void **, unsigned);
typedef CUresult (*gevrec_t)(void *, void *);
typedef CUresult (*gevsyn_t)(void *);
typedef CUresult (*gevel_t)(float *, void *, void *);

static ginit_t  f_init;
static gdev_t   f_dev;
static gname_t  f_name;
static gdatt_t  f_datt;
static gctx_t   f_ctx;
static gmodl_t  f_modl;
static gunmod_t f_umod;
static gfunc_t  f_func;
static gattr_t  f_attr;
static galoc_t  f_aloc;
static gh2d_t   f_h2d;
static gd2h_t   f_d2h;
static glnch_t  f_lnch;
static gsync_t  f_sync;
static gevcr_t  f_evcr;
static gevrec_t f_evrec;
static gevsyn_t f_evsyn;
static gevel_t  f_evel;

/* ---- State ---- */

static void    *CMOD[LT_G_NSLOT];
static void    *CFN[LT_G_NSLOT];
static uint32_t CREG[LT_G_NSLOT];
static void    *CTX;
static int      DEV;
static void    *EV0, *EV1;
static CUdptr   DSCR, DPRM;
static char     CNAME[G_NAME];
static int      CUP;

static lt_vk_t   V;
static lt_vbuf_t VB[G_NVBUF];
static uint32_t  NVB;
static uint8_t   VPB[LT_G_PRM];
static uint8_t   VSC[G_NVBUF][LT_G_VBUF];
static lt_lnch_t VLN;
static int       VUP;

/* ---- Loading the driver by its full path, never by bare name ---- */

static void *opendrv(void)
{
    assert(CUP == 0);
    assert(f_init == NULL);

#ifdef _WIN32
    return (void *)LoadLibraryA("C:\\Windows\\System32\\nvcuda.dll");
#else
    void *h = dlopen("/usr/lib/x86_64-linux-gnu/libcuda.so.1", RTLD_NOW);

    return h != NULL ? h : dlopen("libcuda.so.1", RTLD_NOW);
#endif
}

static gvoid_t gsym(void *lib, const char *n)
{
    assert(lib != NULL);
    assert(n != NULL);

#ifdef _WIN32
    union { FARPROC p; gvoid_t f; } u;

    u.p = GetProcAddress((HMODULE)lib, n);
#else
    union { void *p; gvoid_t f; } u;

    u.p = dlsym(lib, n);
#endif
    return u.f;
}

static int hook(void *lib)
{
    assert(lib != NULL);
    assert(CUP == 0);

    f_init  = (ginit_t) gsym(lib, "cuInit");
    f_dev   = (gdev_t)  gsym(lib, "cuDeviceGet");
    f_name  = (gname_t) gsym(lib, "cuDeviceGetName");
    f_datt  = (gdatt_t)gsym(lib, "cuDeviceGetAttribute");
    f_ctx   = (gctx_t)  gsym(lib, "cuCtxCreate_v2");
    f_modl  = (gmodl_t) gsym(lib, "cuModuleLoadData");
    f_umod  = (gunmod_t)gsym(lib, "cuModuleUnload");
    f_func  = (gfunc_t) gsym(lib, "cuModuleGetFunction");
    f_attr  = (gattr_t) gsym(lib, "cuFuncGetAttribute");
    f_aloc  = (galoc_t) gsym(lib, "cuMemAlloc_v2");
    f_h2d   = (gh2d_t)  gsym(lib, "cuMemcpyHtoD_v2");
    f_d2h   = (gd2h_t)  gsym(lib, "cuMemcpyDtoH_v2");
    f_lnch  = (glnch_t) gsym(lib, "cuLaunchKernel");
    f_sync  = (gsync_t) gsym(lib, "cuCtxSynchronize");
    f_evcr  = (gevcr_t) gsym(lib, "cuEventCreate");
    f_evrec = (gevrec_t)gsym(lib, "cuEventRecord");
    f_evsyn = (gevsyn_t)gsym(lib, "cuEventSynchronize");
    f_evel  = (gevel_t) gsym(lib, "cuEventElapsedTime");

    return f_init && f_dev && f_ctx && f_modl && f_umod && f_func && f_attr
        && f_aloc && f_h2d && f_d2h && f_lnch && f_sync && f_evcr && f_evrec
        && f_evsyn && f_evel;
}

/* ---- Bringing it up ---- */

lt_res_t
lt_gcini(void)
{
    void *lib;
    int   dev = 0;

    assert(CUP == 0);
    assert(LT_G_HEAD < LT_G_SCRAT);

    lib = opendrv();
    if (lib == NULL || !hook(lib)) return LT_W1(LT_W_NOGPU, LT_EISA, "cuda");
    if (f_init(0u) != 0 || f_dev(&dev, 0) != 0)
        return LT_W1(LT_W_NOGPU, LT_EISA, "cuda");
    DEV = dev;
    if (f_name(CNAME, (int)sizeof CNAME, dev) != 0) CNAME[0] = '\0';
    if (f_ctx(&CTX, 0u, dev) != 0) return LT_W1(LT_W_NOGPU, LT_EISA, CNAME);
    if (f_aloc(&DSCR, LT_G_SCRAT) != 0 || f_aloc(&DPRM, LT_G_PRM) != 0)
        return LT_W1(LT_W_NOGPU, LT_EFULL, CNAME);
    if (f_evcr(&EV0, 0u) != 0 || f_evcr(&EV1, 0u) != 0)
        return LT_W1(LT_W_NOGPU, LT_EISA, CNAME);
    CUP = 1;
    return LT_OK;
}

const char *
lt_gcnam(void)
{
    assert(CNAME[G_NAME - 1u] == '\0');
    assert(G_NAME == 256u);

    return CUP != 0 ? CNAME : "no card";
}

uint64_t lt_gcscr(void)
{
    assert(CUP != 0);
    assert(DSCR != 0ull);

    return (uint64_t)DSCR + LT_G_HEAD;
}

uint64_t lt_gcprm(void)
{
    assert(CUP != 0);
    assert(DPRM != 0ull);

    return (uint64_t)DPRM;
}

/* ---- One image on the card, and what the driver says it costs ---- */

lt_res_t
lt_gcmod(uint32_t s, const uint8_t *img, const char *nm)
{
    int r = 0;

    assert(s < LT_G_NSLOT);
    assert(img != NULL && nm != NULL);

    if (CUP == 0) return LT_EISA;
    if (CMOD[s] != NULL) { (void)f_umod(CMOD[s]); CMOD[s] = NULL; }
    CFN[s]  = NULL;
    CREG[s] = 0u;
    if (f_modl(&CMOD[s], img) != 0)
        return LT_W1(LT_W_GPULOAD, LT_EBAD, nm);
    if (f_func(&CFN[s], CMOD[s], nm) != 0)
        return LT_W1(LT_W_GPULOAD, LT_EBAD, nm);
    if (f_attr(&r, G_NUMREG, CFN[s]) == 0 && r > 0) CREG[s] = (uint32_t)r;
    return LT_OK;
}

uint32_t
lt_gcatt(uint32_t a)
{
    int v = 0;

    assert(a != 0u);
    assert(CUP == 0 || f_datt != NULL);

    if (CUP == 0 || f_datt == NULL) return 0u;
    if (f_datt(&v, (int)a, DEV) != 0 || v <= 0) return 0u;
    return (uint32_t)v;
}

uint32_t
lt_gcreg(uint32_t s)
{
    assert(s < LT_G_NSLOT);
    assert(CUP != 0 || CREG[s] == 0u);

    return CREG[s];
}

/* ---- What both arms are handed ---- */

lt_res_t
lt_gcput(const uint8_t *sd, const uint8_t *pb, uint32_t pn)
{
    assert(sd != NULL);
    assert(pb != NULL && pn <= LT_G_PRM);

    if (CUP == 0) return LT_EISA;
    if (f_h2d(DSCR, sd, LT_G_SCRAT) != 0) return LT_EBAD;
    return f_h2d(DPRM, pb, pn) == 0 ? LT_OK : LT_EBAD;
}

lt_res_t
lt_gcget(uint8_t *out)
{
    assert(out != NULL);
    assert(LT_G_SCRAT != 0u);

    if (CUP == 0) return LT_EISA;
    return f_d2h(out, DSCR, LT_G_SCRAT) == 0 ? LT_OK : LT_EBAD;
}

/* ---- Repeats inside one event pair, so the launch cost divides out ---- */

static int fire(uint32_t s, void *pb, uint32_t pn, uint32_t gx, uint32_t bx,
                uint32_t sm)
{
    void  *xt[5];
    size_t n = pn;

    assert(s < LT_G_NSLOT);
    assert(pb != NULL);

    xt[0] = (void *)(uintptr_t)1u;
    xt[1] = pb;
    xt[2] = (void *)(uintptr_t)2u;
    xt[3] = &n;
    xt[4] = (void *)(uintptr_t)0u;
    return f_lnch(CFN[s], gx, 1u, 1u, bx, 1u, 1u, sm, NULL, NULL, xt);
}

lt_res_t
lt_gcgo(uint32_t s, const void *pb, uint32_t pn, uint32_t gx, uint32_t bx,
        uint32_t sm, uint32_t rp, double *ns)
{
    union { const void *c; void *v; } u;
    float ms = 0.0f;

    assert(s < LT_G_NSLOT && ns != NULL);
    assert(rp != 0u && gx != 0u && bx != 0u);

    if (CUP == 0 || CFN[s] == NULL) return LT_EISA;
    u.c = pb;
    if (f_evrec(EV0, NULL) != 0) return LT_EBAD;
    for (uint32_t k = 0; k < rp; k++) {
        int r = fire(s, u.v, pn, gx, bx, sm);

        if (r != 0) return LT_WHY(LT_W_GPURUN, LT_EBAD, lt_gcnam(), s,
                                  (uint32_t)r, bx);
    }
    if (f_evrec(EV1, NULL) != 0) return LT_EBAD;
    if (f_evsyn(EV1) != 0)
        return LT_WHY(LT_W_GPURUN, LT_EBAD, lt_gcnam(), rp, gx, bx);
    if (f_sync() != 0) return LT_WHY(LT_W_GPURUN, LT_EBAD, lt_gcnam(), 0u, 0u, 0u);
    if (f_evel(&ms, EV0, EV1) != 0) return LT_EBAD;
    *ns = (double)ms * 1.0e6;
    return LT_OK;
}

/* ---- Vulkan, whichever adapter LT_VKDEV reached ---- */

lt_res_t
lt_gvini(void)
{
    assert(VUP == 0);
    assert(NVB == 0u);

    if (lt_vkini(&V) != LT_OK) return LT_W1(LT_W_NOGPU, LT_EISA, "vulkan");
    VUP = 1;
    return LT_OK;
}

const char *
lt_gvnam(void)
{
    assert(V.name[VK_MAX_PDNAME - 1u] == '\0');
    assert(VK_MAX_PDNAME == 256u);

    return VUP != 0 ? V.name : "no vulkan device";
}

uint32_t
lt_gvsg(void)
{
    assert(VUP == 0 || V.ready != 0u);
    assert(V.sgsz <= 256u);

    return V.sgsz;
}

/* ---- One buffer per pointer parameter, patched into the block ---- */

static int isbuf(const lt_karg_t *a)
{
    assert(a != NULL);
    assert(a->siz != 0u);

    return a->kind == LT_KK_PTR
        || (a->kind == LT_KK_WORD && a->siz == 8u);
}

lt_res_t
lt_gvset(const lt_kprm_t *p, const uint8_t *sd)
{
    uint32_t used = 0u;

    assert(p != NULL && sd != NULL);
    assert(p->n <= LT_MAX_KPRM);

    if (VUP == 0) return LT_EISA;
    memset(VPB, 0, sizeof VPB);
    memset(&VLN, 0, sizeof VLN);
    if (p->n != 0u
        && lt_kfill(VPB, (uint32_t)sizeof VPB, &used, p, 0ull, LT_G_VBUF)
           != LT_OK) return LT_EBAD;
    NVB = 1u;
    VB[0].host = VPB;
    VB[0].size = (p->size != 0u && p->size <= LT_G_PRM) ? p->size : 8u;
    VB[0].arg  = 0;
    VB[0].into = -1;
    VB[0].off  = 0u;
    for (uint32_t i = 0; i < p->n && NVB < G_NVBUF; i++) {
        if (!isbuf(&p->a[i])) continue;
        if (p->a[i].off + 8u > VB[0].size) return LT_EBAD;
        memcpy(VSC[NVB], sd, LT_G_VBUF);
        VB[NVB].host = VSC[NVB];
        VB[NVB].size = LT_G_VBUF;
        VB[NVB].arg  = -1;
        VB[NVB].into = 0;
        VB[NVB].off  = p->a[i].off;
        NVB++;
    }
    return LT_OK;
}

lt_res_t
lt_gvgo(const lt_kmod_t *m, uint32_t gx, uint32_t rp, double *ns)
{
    uint64_t t0, t1;

    assert(m != NULL && ns != NULL);
    assert(rp != 0u && gx != 0u);

    if (VUP == 0 || NVB == 0u) return LT_EISA;
    VLN.gsz[0] = gx;
    VLN.gsz[1] = 1u;
    VLN.gsz[2] = 1u;
    t0 = lt_bnow();
    for (uint32_t k = 0; k < rp; k++)
        if (lt_vkrun(&V, m, &VLN, VB, NVB) != LT_OK)
            return LT_WHY(LT_W_GPURUN, LT_EBAD, lt_gvnam(), k, gx, V.last);
    t1 = lt_bnow();
    return lt_bdur(t0, t1, ns);
}

uint64_t
lt_gvdig(void)
{
    uint64_t h = 0xCBF29CE484222325ull;

    assert(VUP != 0);
    assert(NVB != 0u && NVB <= G_NVBUF);

    for (uint32_t i = 1; i < NVB; i++)
        for (uint32_t k = 0; k < LT_G_VBUF; k++) {
            h ^= VSC[i][k];
            h *= 0x100000001B3ull;
        }
    return h;
}
