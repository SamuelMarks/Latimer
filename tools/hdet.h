/*
 * hdet.h — the one place that says what hosts this machine has. Shared by
 * ltrun, which runs a kernel on the picked host, and latimer, which runs a
 * whole program against the picked host's shim.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_HDET_H
#define LT_HDET_H

typedef enum { HD_CPU = 0, HD_NV, HD_AMD } hdhost_t;

typedef struct {
    int  nvok;
    int  amdok;
    char cpu[16];
    char vec[16];
    char nvnm[80];
    char nvdrv[32];
    char amdnm[64];
    char amdver[64];
} hdet_t;

typedef void (*hdfn_t)(void);

/* Probe the machine: CPU always, the NVIDIA driver by run-time load, an AMD
   card through ROCm where this build has it. */
void        hdet(hdet_t *h);

/* Which host to use: LT_HOST=cpu|nv|amd forces one that is here, else the
   best present (a card over the CPU). */
hdhost_t    hpick(const hdet_t *h);

const char *hhnm(hdhost_t h);

/* The NVIDIA driver, loaded once by hdet, for a caller that also wants to
   run on the card. NULL until a successful hdet found one. */
hdfn_t      hdsym(const char *name);

#endif /* LT_HDET_H */
