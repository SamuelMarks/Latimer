/*
 * hdet.c — detecting the hosts. The NVIDIA arm loads the driver by its full
 * system path so the repo's own nvcuda.dll shim is not what answers; the AMD
 * arm is compiled in only where ROCm is (the Makefile sets LT_ROCM); the CPU
 * arm is always here.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef _WIN32
#define _GNU_SOURCE
#endif

#include "hdet.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

#ifdef LT_ROCM
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wstrict-prototypes"
#  pragma GCC diagnostic ignored "-Wpedantic"
#  pragma GCC diagnostic ignored "-Wredundant-decls"
#  include <hsa/hsa.h>
#  pragma GCC diagnostic pop
#endif

/* ---- The NVIDIA driver, loaded once ---- */

typedef int CUresult;
typedef CUresult (*cu_init_t)(unsigned);
typedef CUresult (*cu_cnt_t)(int *);
typedef CUresult (*cu_dev_t)(int *, int);
typedef CUresult (*cu_name_t)(char *, int, int);
typedef CUresult (*cu_attr_t)(int *, int, int);
typedef CUresult (*cu_ver_t)(int *);

static void *NVLIB;

static void *nvload(void)
{
#ifdef _WIN32
    return (void *)LoadLibraryA("C:\\Windows\\System32\\nvcuda.dll");
#else
    void *h = dlopen("/usr/lib/x86_64-linux-gnu/libcuda.so.1", RTLD_NOW);

    return h != NULL ? h : dlopen("libcuda.so.1", RTLD_NOW);
#endif
}

hdfn_t
hdsym(const char *name)
{
#ifdef _WIN32
    union { FARPROC p; hdfn_t f; } u;
#else
    union { void *p; hdfn_t f; } u;
#endif

    if (NVLIB == NULL || name == NULL) return NULL;
#ifdef _WIN32
    u.p = GetProcAddress((HMODULE)NVLIB, name);
#else
    u.p = dlsym(NVLIB, name);
#endif
    return u.f;
}

static void nvdet(hdet_t *h)
{
    union { hdfn_t f; cu_init_t i; cu_cnt_t c; cu_dev_t d; cu_name_t n;
            cu_attr_t a; cu_ver_t v; } u;
    int dev = 0, cnt = 0, mj = 0, mn = 0, ver = 0;

    NVLIB = nvload();
    if (NVLIB == NULL) return;
    u.f = hdsym("cuInit");           if (u.f == NULL || u.i(0u) != 0) return;
    u.f = hdsym("cuDeviceGetCount"); if (u.f == NULL || u.c(&cnt) != 0 || cnt <= 0) return;
    u.f = hdsym("cuDeviceGet");      if (u.f == NULL || u.d(&dev, 0) != 0) return;

    u.f = hdsym("cuDeviceGetName");
    if (u.f != NULL) (void)u.n(h->nvnm, (int)sizeof h->nvnm, dev);
    u.f = hdsym("cuDeviceGetAttribute");
    if (u.f != NULL && u.a(&mj, 75, dev) == 0 && u.a(&mn, 76, dev) == 0)
        (void)snprintf(h->nvnm + strlen(h->nvnm), sizeof h->nvnm - strlen(h->nvnm),
                       " sm_%d%d", mj, mn);
    u.f = hdsym("cuDriverGetVersion");
    if (u.f != NULL && u.v(&ver) == 0)
        (void)snprintf(h->nvdrv, sizeof h->nvdrv, "%d.%d", ver / 1000, (ver % 1000) / 10);
    h->nvok = 1;
}

/* ---- The AMD card, through ROCm ---- */

#ifdef LT_ROCM
static char AMDNM[64];

static hsa_status_t amagent(hsa_agent_t a, void *d)
{
    hsa_device_type_t t;
    char nm[64] = { 0 };

    (void)d;
    (void)hsa_agent_get_info(a, HSA_AGENT_INFO_DEVICE, &t);
    if (t != HSA_DEVICE_TYPE_GPU || AMDNM[0] != '\0') return HSA_STATUS_SUCCESS;
    (void)hsa_agent_get_info(a, HSA_AGENT_INFO_NAME, nm);
    (void)snprintf(AMDNM, sizeof AMDNM, "%s", nm);
    return HSA_STATUS_SUCCESS;
}

static void amver(hdet_t *h)
{
    FILE *f = fopen("/opt/rocm/.info/version", "r");

    if (f == NULL) return;
    if (fgets(h->amdver, (int)sizeof h->amdver, f) != NULL)
        h->amdver[strcspn(h->amdver, "\r\n")] = '\0';
    (void)fclose(f);
}

static void amdet(hdet_t *h)
{
    AMDNM[0] = '\0';
    if (hsa_init() != HSA_STATUS_SUCCESS) return;
    (void)hsa_iterate_agents(amagent, NULL);
    (void)hsa_shut_down();
    if (AMDNM[0] == '\0') return;
    (void)snprintf(h->amdnm, sizeof h->amdnm, "%s", AMDNM);
    amver(h);
    h->amdok = 1;
}
#endif /* LT_ROCM */

/* ---- The CPU, always ---- */

static void cpudet(hdet_t *h)
{
#if defined(__x86_64__) || defined(_M_X64)
    (void)snprintf(h->cpu, sizeof h->cpu, "x86-64");
    if (__builtin_cpu_supports("avx512f"))   (void)snprintf(h->vec, sizeof h->vec, "AVX-512");
    else if (__builtin_cpu_supports("avx2"))  (void)snprintf(h->vec, sizeof h->vec, "AVX2");
    else if (__builtin_cpu_supports("avx"))   (void)snprintf(h->vec, sizeof h->vec, "AVX");
    else                                       (void)snprintf(h->vec, sizeof h->vec, "SSE2");
#elif defined(__aarch64__)
    (void)snprintf(h->cpu, sizeof h->cpu, "aarch64");
    (void)snprintf(h->vec, sizeof h->vec, "NEON");
#elif defined(__riscv)
    (void)snprintf(h->cpu, sizeof h->cpu, "rv64");
    (void)snprintf(h->vec, sizeof h->vec, "scalar");
#else
    (void)snprintf(h->cpu, sizeof h->cpu, "?");
    (void)snprintf(h->vec, sizeof h->vec, "scalar");
#endif
}

void
hdet(hdet_t *h)
{
    if (h == NULL) return;
    memset(h, 0, sizeof *h);
    cpudet(h);
    nvdet(h);
#ifdef LT_ROCM
    amdet(h);
#endif
}

hdhost_t
hpick(const hdet_t *h)
{
    const char *e = getenv("LT_HOST");

    if (h == NULL) return HD_CPU;
    if (e != NULL && e[0] != '\0') {
        if (strcmp(e, "cpu") == 0) return HD_CPU;
        if ((strcmp(e, "nv") == 0 || strcmp(e, "cuda") == 0 || strcmp(e, "nvidia") == 0)
            && h->nvok) return HD_NV;
        if ((strcmp(e, "amd") == 0 || strcmp(e, "rocm") == 0 || strcmp(e, "hip") == 0)
            && h->amdok) return HD_AMD;
    }
    if (h->amdok) return HD_AMD;
    if (h->nvok)  return HD_NV;
    return HD_CPU;
}

const char *
hhnm(hdhost_t h)
{
    switch (h) {
    case HD_CPU: return "cpu";
    case HD_NV:  return "nv";
    case HD_AMD: return "amd";
    }
    return "cpu";
}
