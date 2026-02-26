/*
 * sdump.c — what a cubin's kernels actually contain.
 *
 *   sdump kernel.cubin           = read it
 *   sdump -n kernel.cubin        = name every kernel in it
 *   sdump -kN kernel.cubin       = read kernel N rather than the first
 *   sdump -o kernel.cubin        = one line an instruction, opcode first
 *   sdump -d one.cubin two.cubin = which bits moved between two compiles
 *
 * -d is how an unnamed instruction gets its fields. Compile two kernels that
 * differ in one operand and the bits that moved are, hopefully, where it is.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_sass.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t    B[8u * 1024u * 1024u];
static uint8_t    B2[8u * 1024u * 1024u];
static lt_img_t   M, M2;
static lt_skd_t   KD, KD2;
static lt_sinst_t I;

static uint32_t KN;
static lt_stgt_t SM;

static const uint8_t *load(const char *path, uint8_t *buf, lt_img_t *m,
                           lt_skd_t *kd)
{
    FILE    *h = fopen(path, "rb");
    uint32_t n;

    if (h == NULL) { fprintf(stderr, "sdump: cannot read %s\n", path); return NULL; }
    n = (uint32_t)fread(buf, 1u, 8u * 1024u * 1024u, h);
    fclose(h);

    if (lt_load(m, buf, n) != LT_OK) {
        fprintf(stderr, "sdump: %s is not a cubin\n", path);
        return NULL;
    }
    if (lt_stgt(m, &SM) != LT_OK) {
        fprintf(stderr, "sdump: %s is for an SM this build has not measured\n", path);
        return NULL;
    }
    if (lt_snkr(m) <= KN) {
        fprintf(stderr, "sdump: %s has no kernel %u\n", path, KN);
        return NULL;
    }
    if (lt_skd(kd, m, lt_sknm(m, KN), 0x160u) != LT_OK) {
        fprintf(stderr, "sdump: %s has no kernel descriptor\n", path);
        return NULL;
    }
    return m->data + kd->code;
}

static void one(const uint8_t *c, uint32_t at)
{
    uint64_t lo, hi;

    memcpy(&lo, c + at, 8u);
    memcpy(&hi, c + at + 8u, 8u);
    printf("  %03X  %016llX %016llX  ", at,
           (unsigned long long)lo, (unsigned long long)hi);

    if (lt_sdec(&I, lo, hi, SM) != LT_OK) { printf("?\n"); return; }

    printf("%-7s", I.mnem);
    if (I.on[LT_SN_DST])  printf(" R%llu", (unsigned long long)I.f[LT_SN_DST]);
    if (I.on[LT_SN_UDST]) printf(" UR%llu", (unsigned long long)I.f[LT_SN_UDST]);

    for (uint32_t j = 0; j < 3u; j++) {
        const lt_ssrc_t *v = &I.src[j];

        if (v->kind == LT_SK_REG)  printf(" R%u", v->reg);
        if (v->kind == LT_SK_UREG) printf(" UR%u", v->reg);
        if (v->kind == LT_SK_IMM)  printf(" #%#x", v->imm);
        if (v->kind == LT_SK_CB)   printf(" c[%u][%#x]", v->cbi, v->cbo);
    }
    printf("\n");
}

static void opline(const uint8_t *c, uint32_t at)
{
    uint64_t lo, hi;

    memcpy(&lo, c + at, 8u);
    memcpy(&hi, c + at + 8u, 8u);
    printf("%03X %03X %s\n", at, (unsigned)(lo & 0xFFFu),
           lt_sdec(&I, lo, hi, SM) == LT_OK ? I.mnem : "?");
}

/* ---- Which bits moved ---- */

static void span(uint64_t xl, uint64_t xh)
{
    int lo = -1;

    for (int b = 0; b <= 128; b++) {
        int on = (b < 64)  ? (int)((xl >> b) & 1ull)
               : (b < 128) ? (int)((xh >> (b - 64)) & 1ull) : 0;

        if (on && lo < 0) lo = b;
        if (!on && lo >= 0) {
            if (b - 1 == lo) printf(" %d", lo);
            else             printf(" %d:%d", b - 1, lo);
            lo = -1;
        }
    }
}

static int diff(const char *pa, const char *pb)
{
    const uint8_t *a = load(pa, B, &M, &KD);
    const uint8_t *b = load(pb, B2, &M2, &KD2);
    uint32_t       n;

    if (a == NULL || b == NULL) return 1;
    n = KD.size < KD2.size ? KD.size : KD2.size;
    if (KD.size != KD2.size)
        printf("note: %u bytes against %u, comparing %u\n", KD.size, KD2.size, n);

    for (uint32_t at = 0; at < n; at += 16u) {
        uint64_t al, ah, bl, bh;

        memcpy(&al, a + at, 8u); memcpy(&ah, a + at + 8u, 8u);
        memcpy(&bl, b + at, 8u); memcpy(&bh, b + at + 8u, 8u);
        if (al == bl && ah == bh) continue;

        printf("  %03X  op %03X  bits", at, (unsigned)(al & 0xFFFu));
        span(al ^ bl, ah ^ bh);
        printf("\n");
        printf("        %016llX %016llX\n", (unsigned long long)al,
               (unsigned long long)ah);
        printf("        %016llX %016llX\n", (unsigned long long)bl,
               (unsigned long long)bh);
    }
    return 0;
}

static int names(const char *path)
{
    if (load(path, B, &M, &KD) == NULL && lt_snkr(&M) == 0u) return 1;
    for (uint32_t k = 0; k < lt_snkr(&M); k++)
        printf("%u  %s\n", k, lt_sknm(&M, k));
    return 0;
}

int main(int argc, char **argv)
{
    const uint8_t *c;

    if (argc > 2 && strncmp(argv[1], "-k", 2) == 0) {
        KN = (uint32_t)strtoul(argv[1] + 2, NULL, 0);
        argv++;
        argc--;
    }
    if (argc == 3 && strcmp(argv[1], "-n") == 0) return names(argv[2]);
    if (argc == 4 && strcmp(argv[1], "-d") == 0)
        return diff(argv[2], argv[3]);

    if (argc == 3 && strcmp(argv[1], "-o") == 0) {
        c = load(argv[2], B, &M, &KD);
        if (c == NULL) return 1;
        for (uint32_t at = 0; at < KD.size; at += 16u) opline(c, at);
        return 0;
    }
    if (argc != 2) {
        fprintf(stderr, "usage: sdump [-kN] [-n|-o] k.cubin"
                        " | sdump -d one.cubin two.cubin\n");
        return 2;
    }
    c = load(argv[1], B, &M, &KD);
    if (c == NULL) return 1;

    printf("%s, %u bytes, patch offsets start at %#x\n",
           lt_sknm(&M, KN), KD.size, KD.code);
    for (uint32_t at = 0; at < KD.size; at += 16u) one(c, at);
    return 0;
}
