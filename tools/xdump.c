/*
 * xdump.c — run a cubin's translation on the CPU and keep what it wrote.
 *
 *   xdump one.cubin outdir [k]
 *
 * The twin of tools/nvdump.c. Same scratch, same seed, same parameter block
 * built by the same rule out of the cubin's own metadata, so the two piles
 * can be held against each other with tools/agree.c. One cubin a run,
 * because translated code runs natively here and a bad address takes the
 * process with it.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_sass.h"
#include "lt_nv.h"
#include "lt_prm.h"
#include "lt_x86.h"
#include "lt_lnch.h"
#include "lt_why.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ---- Ceilings, and they match nvdump ---- */

#define XD_IMG   (8u * 1024u * 1024u)
#define XD_SCR   (1u << 20)
#define XD_HEAD  (1u << 19)
#define XD_SLAB  (1u << 20)
#define XD_PRM   512u

static uint8_t   IMG[XD_IMG];
static uint8_t   SEED[XD_SCR];
static uint8_t   SCR[XD_SCR];
static uint8_t   SLAB[XD_SLAB];
static uint8_t   PBLK[XD_PRM];

static lt_img_t  M;
static lt_skd_t  KD;
static lt_slw_t  S;
static lt_blk_t  B;
static lt_vmap_t VM;
static lt_kprm_t PR;
static lt_xmod_t X;
static lt_lnch_t LN;

/* ---- The world both sides see ---- */

static void seed(void)
{
    for (uint32_t i = 0; i < XD_SCR; i++) SEED[i] = (uint8_t)(i * 7u + 3u);
}

static int pfill(uint64_t p)
{
    uint32_t gap  = lt_kgap(&PR, XD_SCR - XD_HEAD);
    uint32_t used = 0u;

    if (gap == 0u) return 1;
    memset(PBLK, 0, sizeof PBLK);
    if (lt_kfill(PBLK, (uint32_t)sizeof PBLK, &used, &PR, p, gap) != LT_OK) {
        lt_wdump(stderr);
        return 1;
    }
    return 0;
}

/* ---- One kernel ---- */

static int one(const char *path, const char *out, int k)
{
    lt_stgt_t sm;
    const char *base, *name;
    char        dp[512];
    FILE       *f;
    uint32_t    n;

    f = fopen(path, "rb");
    if (f == NULL) { fprintf(stderr, "xdump: cannot read %s\n", path); return 1; }
    n = (uint32_t)fread(IMG, 1u, sizeof IMG, f);
    fclose(f);

    lt_wclr();
    if (lt_load(&M, IMG, n) != LT_OK || lt_snkr(&M) == 0u) {
        fprintf(stderr, "xdump: not a cubin\n");
        return 1;
    }
    name = lt_sknm(&M, (k < 0) ? 0u : (uint32_t)k);
    if (name == NULL) { fprintf(stderr, "xdump: no kernel\n"); return 1; }

    if (lt_skd(&KD, &M, name, LT_NV_PBASE) != LT_OK) {
        fprintf(stderr, "xdump: no kernel descriptor\n");
        lt_wdump(stderr);
        return 1;
    }
    if (lt_sshp(&PR, &M, name, LT_NV_PBASE) != LT_OK) {
        fprintf(stderr, "xdump: %s says nothing about its parameters\n", name);
        lt_wdump(stderr);
        return 1;
    }

    if (lt_stgt(&M, &sm) != LT_OK) {
        fprintf(stderr, "xdump: %s is for an SM this build has not measured\n", name);
        lt_wdump(stderr);
        return 1;
    }

    lt_bini(&B);
    lt_vini(&VM);
    lt_slini(&S, &B, &VM, sm, &KD);
    lt_wclr();
    if (lt_slimg(&S, &M, name) != LT_OK) {
        fprintf(stderr, "xdump: will not lower\n");
        lt_wdump(stderr);
        return 1;
    }

    lt_xini(&X);
    lt_wclr();
    if (lt_xemit(&X, &B) != LT_OK) {
        fprintf(stderr, "xdump: x86 will not take it\n");
        lt_wdump(stderr);
        return 1;
    }

    memcpy(SCR, SEED, XD_SCR);
    memset(SLAB, 0, sizeof SLAB);
    if (pfill((uint64_t)(uintptr_t)(SCR + XD_HEAD))) return 1;

    memset(&LN, 0, sizeof LN);
    LN.arg[0] = (uint64_t)(uintptr_t)PBLK;
    LN.slab   = (uint64_t)(uintptr_t)SLAB;
    LN.lsz[0] = 64u;
    LN.gsz[0] = 1u;

    lt_wclr();
    if (lt_xrun(&X, &LN) != LT_OK) {
        fprintf(stderr, "xdump: would not run\n");
        lt_wdump(stderr);
        return 1;
    }

    base = strrchr(path, '/');
    base = (base != NULL) ? base + 1 : path;
    if (k < 0) snprintf(dp, sizeof dp, "%s/%s.bin", out, base);
    else       snprintf(dp, sizeof dp, "%s/%s.%d.bin", out, base, k);
    f = fopen(dp, "wb");
    if (f == NULL) { fprintf(stderr, "xdump: cannot write %s\n", dp); return 1; }
    fwrite(SCR, 1u, XD_SCR, f);
    fclose(f);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4) {
        fprintf(stderr, "usage: xdump one.cubin outdir [k]\n");
        return 2;
    }
    seed();
    return one(argv[1], argv[2], (argc == 4) ? atoi(argv[3]) : -1);
}
