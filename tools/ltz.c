/*
 * ltz.c — a cubin in, HLASM out.
 *
 *   ltz kernel.cubin name > k.mlc
 *
 * Assemble the result with z390 or HLASM and the kernel runs.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_sass.h"
#include "lt_nv.h"
#include "lt_z.h"
#include "lt_why.h"
#include <stdio.h>

static uint8_t   IMG[8u * 1024u * 1024u];
static lt_img_t  M;
static lt_skd_t  KD;
static lt_slw_t  S;
static lt_blk_t  B;
static lt_vmap_t VM;
static lt_zmod_t Z;
static lt_kprm_t PR;

int main(int argc, char **argv)
{
    lt_stgt_t sm;
    FILE    *f;
    uint32_t n;

    if (argc != 3) { fprintf(stderr, "usage: ltz k.cubin name\n"); return 2; }

    f = fopen(argv[1], "rb");
    if (f == NULL) { fprintf(stderr, "ltz: cannot read %s\n", argv[1]); return 1; }
    n = (uint32_t)fread(IMG, 1u, sizeof IMG, f);
    fclose(f);

    if (lt_load(&M, IMG, n) != LT_OK) { fprintf(stderr, "ltz: not a cubin\n"); return 1; }
    lt_wclr();
    if (lt_skd(&KD, &M, argv[2], LT_NV_PBASE) != LT_OK) {
        fprintf(stderr, "ltz: no kernel descriptor\n");
        lt_wdump(stderr);
        return 1;
    }
    lt_wclr();
    if (lt_sshp(&PR, &M, argv[2], LT_NV_PBASE) != LT_OK) {
        fprintf(stderr, "ltz: the cubin says nothing about its parameters\n");
        lt_wdump(stderr);
        return 1;
    }
    if (lt_stgt(&M, &sm) != LT_OK) {
        fprintf(stderr, "ltz: the cubin is for an SM this build has not measured\n");
        lt_wdump(stderr);
        return 1;
    }
    lt_bini(&B);
    lt_vini(&VM);
    lt_slini(&S, &B, &VM, sm, &KD);
    lt_wclr();
    if (lt_slimg(&S, &M, argv[2]) != LT_OK) {
        fprintf(stderr, "ltz: will not lower\n");
        lt_wdump(stderr);
        return 1;
    }
    lt_zini(&Z, stdout, LT_Z_LANES, &PR);
    lt_wclr();
    if (lt_zemit(&Z, &B, argv[2]) != LT_OK) {
        fprintf(stderr, "ltz: z will not take it\n");
        lt_wdump(stderr);
        return 1;
    }
    fprintf(stderr, "ltz: %u operations to HLASM, %u parameters in %u bytes\n",
            B.nins, PR.n, PR.size);
    return 0;
}
