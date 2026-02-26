/*
 * nvpack.c — put a kernel in a cubin of our own.
 *
 *   nvpack in.cubin out.cubin     lift the code, write the container
 *   nvpack -emit out.cubin        build the code as well, a kernel storing 42
 *   nvpack -copy out.cubin        the same, copying a word from parameter one
 *   nvpack -sift out.cubin        the Sifter 4000's body, with its empty slot
 *   nvpack -ir out.cubin          a block of Lingua through the NVIDIA host
 *   nvpack -vset                  print named instructions and what each
 *                                 should leave, to check against the spec
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_sass.h"
#include "lt_nv.h"
#include "lt_why.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static uint8_t   IMG[8u * 1024u * 1024u];
static uint8_t   OUT[LT_MAX_NVIMG];
static uint8_t   CODE[4096];
static lt_img_t  M;
static lt_skd_t  KD;

static int save(const char *path, uint32_t len)
{
    FILE *h = fopen(path, "wb");

    if (h == NULL) { fprintf(stderr, "nvpack: cannot write it\n"); return 1; }
    if (fwrite(OUT, 1u, len, h) != len) { fclose(h); return 1; }
    fclose(h);
    return 0;
}

/* Just throwing some shit at my own GPU*/
static uint32_t hello(uint32_t val)
{
    uint64_t w[2];
    uint32_t n = 0;

    lt_nvmovc(w, 1u, 0u, 0x28u);  memcpy(CODE + n, w, 16u); n += 16u;
    lt_nvmovc(w, 2u, 0u, 0x160u); memcpy(CODE + n, w, 16u); n += 16u;
    lt_nvmovc(w, 3u, 0u, 0x164u); memcpy(CODE + n, w, 16u); n += 16u;
    lt_nvmovi(w, 4u, val);        memcpy(CODE + n, w, 16u); n += 16u;
    lt_nvstg(w, 2u, 4u, 0u, 4u, 0u); memcpy(CODE + n, w, 16u); n += 16u;
    lt_nvexit(w);                 memcpy(CODE + n, w, 16u); n += 16u;
    lt_nvbra(w, -4);              memcpy(CODE + n, w, 16u); n += 16u;

    while (n < 128u) { lt_nvnop(w); memcpy(CODE + n, w, 16u); n += 16u; }
    return n;
}

static uint32_t copy1(void)
{
    uint64_t w[2];
    uint32_t n = 0;

    lt_nvmovc(w, 1u, 0u, 0x28u);  memcpy(CODE + n, w, 16u); n += 16u;
    lt_nvmovc(w, 2u, 0u, 0x168u); memcpy(CODE + n, w, 16u); n += 16u;
    lt_nvmovc(w, 3u, 0u, 0x16Cu); memcpy(CODE + n, w, 16u); n += 16u;
    lt_nvldg(w, 4u, 2u, 0u, 4u, 0u); lt_nvbar(w, 0u);
                                  memcpy(CODE + n, w, 16u); n += 16u;
    lt_nvmovc(w, 2u, 0u, 0x160u); memcpy(CODE + n, w, 16u); n += 16u;
    lt_nvmovc(w, 3u, 0u, 0x164u); memcpy(CODE + n, w, 16u); n += 16u;
    lt_nvstg(w, 2u, 4u, 0u, 4u, 0u); lt_nvwait(w, 1u);
                                  memcpy(CODE + n, w, 16u); n += 16u;
    lt_nvexit(w);                 memcpy(CODE + n, w, 16u); n += 16u;
    lt_nvbra(w, -4);              memcpy(CODE + n, w, 16u); n += 16u;

    while (n < 160u) { lt_nvnop(w); memcpy(CODE + n, w, 16u); n += 16u; }
    return n;
}

static int emit(const char *path, uint32_t val)
{
    lt_nvk_t k;
    uint32_t n, len = 0;

    n = (val == 0u) ? copy1() : hello(val);

    memset(&k, 0, sizeof k);
    k.name = "probe";
    k.nreg = 8u;
    k.psz[k.np++] = 8u;
    k.psz[k.np++] = 8u;

    if (lt_nvcub(OUT, (uint32_t)sizeof OUT, &len, &k, CODE, n) != LT_OK) {
        fprintf(stderr, "nvpack: the container would not go together\n");
        return 1;
    }
    if (save(path, len) != 0) return 1;

    printf("nvpack: %u bytes of our own code, %u out\n", n, len);
    return 0;
}

/* ---- The sifter ---- */

#define NP_SEED  50u
#define NP_MARK  0x5EED0000u
#define NP_LEAD  2u
#define NP_TAIL  6u
#define NP_BODY  128u

static uint32_t put1(uint32_t n, const uint64_t *w)
{
    memcpy(CODE + n, w, 16u);
    return n + 16u;
}

static uint32_t sbody(uint32_t *slot)
{
    uint64_t w[2];
    uint32_t n = 0, i;

    lt_nvmovc(w, 1u, 0u, 0x28u);  n = put1(n, w);
    lt_nvmovc(w, 2u, 0u, 0x160u); n = put1(n, w);
    lt_nvmovc(w, 3u, 0u, 0x164u); n = put1(n, w);
    lt_nvmovc(w, 4u, 0u, 0x168u); n = put1(n, w);
    lt_nvmovc(w, 5u, 0u, 0x16Cu); n = put1(n, w);

    lt_nvmovi(w, 0u, NP_MARK);    n = put1(n, w);
    for (i = 6u; i < NP_SEED + 6u; i++) {
        lt_nvmovi(w, i, NP_MARK | i);
        n = put1(n, w);
    }

    for (i = 0u; i < NP_LEAD; i++) { lt_nvnop(w); n = put1(n, w); }
    *slot = n / 16u;
    lt_nvnop(w); n = put1(n, w);
    for (i = 0u; i < NP_TAIL; i++) { lt_nvnop(w); n = put1(n, w); }

    for (i = 0u; i < NP_SEED + 6u; i++) {
        lt_nvstg(w, 2u, i, i * 4u, 4u, 0u);
        if (i == 0u) lt_nvput(w, 121u, 116u, 0x3Fu);
        n = put1(n, w);
    }

    lt_nvexit(w); n = put1(n, w);
    lt_nvbra(w, -4); n = put1(n, w);
    while (n < NP_BODY * 16u) { lt_nvnop(w); n = put1(n, w); }
    return n;
}

static int sift(const char *path)
{
    lt_nvk_t k;
    uint32_t n, len = 0, slot = 0;

    n = sbody(&slot);

    memset(&k, 0, sizeof k);
    k.name = "sift";
    k.nreg = 64u;
    k.psz[k.np++] = 8u;
    k.psz[k.np++] = 8u;

    if (lt_nvcub(OUT, (uint32_t)sizeof OUT, &len, &k, CODE, n) != LT_OK) {
        fprintf(stderr, "nvpack: the container would not go together\n");
        return 1;
    }
    if (save(path, len) != 0) return 1;

    printf("nvpack: sift body %u instructions, slot at %u, %u bytes out\n",
           n / 16u, slot, len);
    return 0;
}

/* ---- Named instructions against the spec ---- */

static uint32_t seedof(uint32_t i) { return NP_MARK | i; }

static void say(const char *nm, const uint64_t *w, const char *ex)
{
    printf("%s %016llX %016llX %s\n", nm,
           (unsigned long long)w[0], (unsigned long long)w[1], ex);
}

static void sayr(const char *nm, const uint64_t *w, uint32_t v)
{
    char b[32];

    snprintf(b, sizeof b, "R48=%08X", v);
    say(nm, w, b);
}

static uint32_t fbits(float f)
{
    uint32_t u;

    memcpy(&u, &f, 4u);
    return u;
}

static float fof(uint32_t u)
{
    float f;

    memcpy(&f, &u, 4u);
    return f;
}

static uint32_t brev32(uint32_t v)
{
    uint32_t r = 0, i;

    for (i = 0; i < 32u; i++) r = (r << 1) | ((v >> i) & 1u);
    return r;
}

static uint32_t popc32(uint32_t v)
{
    uint32_t r = 0;

    while (v != 0u) { r += v & 1u; v >>= 1; }
    return r;
}

static void vint(void)
{
    uint64_t w[2];
    uint32_t a = seedof(6u), b = seedof(7u), c = seedof(8u);

    lt_nvnop(w);                        say("nop", w, "quiet");
    lt_nvmovi(w, 48u, 0x00C0FFEEu);     sayr("movi", w, 0x00C0FFEEu);
    lt_nvmov(w, 48u, 7u);               sayr("movr", w, b);
    lt_nvadd(w, 48u, 6u, 7u, 0u);       sayr("iadd3", w, a + b);
    lt_nvadd(w, 48u, 6u, 7u, 1u);       sayr("isub", w, a - b);
    lt_nvadi(w, 48u, 6u, 0x1234u, 0u);  sayr("iaddi", w, a + 0x1234u);
    lt_nvmad(w, 48u, 6u, 7u, 8u, 0u, 0u); sayr("imad", w, a * b + c);
    lt_nvlop(w, 48u, 6u, 7u, LT_NV_RZ, 0xC0u); sayr("lopand", w, a & b);
    lt_nvlop(w, 48u, 6u, 7u, LT_NV_RZ, 0xFCu); sayr("lopor", w, a | b);
    lt_nvlop(w, 48u, 6u, 7u, LT_NV_RZ, 0x3Cu); sayr("lopxor", w, a ^ b);
    lt_nvpop(w, 48u, 6u);               sayr("popc", w, popc32(a));
    lt_nvbrv(w, 48u, 6u);               sayr("brev", w, brev32(a));
    lt_nvsel(w, 48u, 6u, 7u, LT_NV_PT, 0u); sayr("sela", w, a);
    lt_nvsel(w, 48u, 6u, 7u, LT_NV_PT, 1u); sayr("selb", w, b);
}

static void vflt(void)
{
    uint64_t w[2];
    uint32_t a = seedof(6u), b = seedof(7u), c = seedof(8u);
    char     m[32];

    lt_nvfad(w, 48u, 6u, 7u, 0u);
    sayr("fadd", w, fbits(fof(a) + fof(b)));
    lt_nvfmu(w, 48u, 6u, 7u);
    sayr("fmul", w, fbits(fof(a) * fof(b)));
    lt_nvffm(w, 48u, 6u, 7u, 8u);
    sayr("ffma", w, fbits(fof(a) * fof(b) + fof(c)));
    lt_nvi2f(w, 48u, 6u, 1u, 2u, 2u);   /* per nak sm70_encode.rs:2230 */
    sayr("i2f", w, fbits((float)(int32_t)a));
    lt_nvstg(w, 2u, 6u, 0x400u, 4u, 0u);
    snprintf(m, sizeof m, "M400=%08X", a);
    say("stg", w, m);
}

static int vset(void)
{
    vint();
    vflt();
    return 0;
}

/* ---- Someone else's kernel ---- */

static int lift(const char *in, const char *path)
{
    lt_nvk_t k;
    uint32_t n, len = 0;
    FILE    *h = fopen(in, "rb");

    if (h == NULL) { fprintf(stderr, "nvpack: cannot read it\n"); return 1; }
    n = (uint32_t)fread(IMG, 1u, sizeof IMG, h);
    fclose(h);

    if (lt_load(&M, IMG, n) != LT_OK) {
        fprintf(stderr, "nvpack: not a cubin\n");
        return 1;
    }
    if (lt_snkr(&M) == 0u) { fprintf(stderr, "nvpack: no kernels\n"); return 1; }
    if (lt_skd(&KD, &M, lt_sknm(&M, 0), LT_NV_PBASE) != LT_OK) {
        fprintf(stderr, "nvpack: no descriptor\n");
        return 1;
    }

    memset(&k, 0, sizeof k);
    k.name = lt_sknm(&M, 0);
    k.nreg = 16u;
    k.smem = KD.smem;
    for (uint32_t i = 0; i * 8u < KD.psize; i++) k.psz[k.np++] = 8u;

    if (lt_nvcub(OUT, (uint32_t)sizeof OUT, &len, &k, M.data + KD.code,
                 KD.size) != LT_OK) {
        fprintf(stderr, "nvpack: the container would not go together\n");
        return 1;
    }
    if (save(path, len) != 0) return 1;

    printf("nvpack: %s, %u bytes lifted, %u out\n", k.name, KD.size, len);
    return 0;
}

/* ---- From the IR ---- */

static lt_blk_t  B;
static lt_nmod_t NM;

static int32_t kon(uint32_t ty, int64_t v)
{
    int32_t a[1];

    a[0] = lt_bval(&B);
    if (lt_bemit(&B, LT_IR_CONST, ty, a, 1u, v, 0u) != LT_OK) return LT_V_NONE;
    return a[0];
}

static int fromir(const char *path)
{
    int32_t  a[3], p, r;
    uint32_t len = 0;

    lt_bini(&B);

    p = lt_bval(&B);
    a[0] = p;
    a[1] = kon(LT_IT_U32, 0);
    if (lt_bemit(&B, LT_IR_ARG, LT_IT_U64, a, 2u, 0, 0u) != LT_OK) return 1;

    r = kon(LT_IT_U32, 0xBEEF);
    a[0] = p;
    a[1] = kon(LT_IT_U64, 0);
    a[2] = r;
    if (lt_bemit(&B, LT_IR_STORE, LT_IT_B32, a, 3u, 0, 0u) != LT_OK) return 1;
    if (lt_bemit(&B, LT_IR_EXIT, LT_IT_NONE, a, 0u, 0, 0u) != LT_OK) return 1;
    if (lt_bfix(&B) != LT_OK) return 1;

    lt_nini(&NM, "probe", 2u);
    if (lt_nemit(&NM, &B) != LT_OK) {
        fprintf(stderr, "nvpack: the block did not lower\n");
        lt_wdump(stderr);
        return 1;
    }
    if (lt_nvcub(OUT, (uint32_t)sizeof OUT, &len, &NM.k, NM.code,
                 NM.clen) != LT_OK) return 1;
    if (save(path, len) != 0) return 1;

    printf("nvpack: %u IR instructions, %u registers, %u bytes of SASS\n",
           B.nins, NM.nreg, NM.clen);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[1], "-emit") == 0) return emit(argv[2], 42u);
    if (argc == 3 && strcmp(argv[1], "-copy") == 0) return emit(argv[2], 0u);
    if (argc == 3 && strcmp(argv[1], "-ir") == 0) return fromir(argv[2]);
    if (argc == 3 && strcmp(argv[1], "-sift") == 0) return sift(argv[2]);
    if (argc == 2 && strcmp(argv[1], "-vset") == 0) return vset();
    if (argc == 3) return lift(argv[1], argv[2]);

    fprintf(stderr, "usage: nvpack in.cubin out.cubin\n"
                    "       nvpack -emit|-copy|-sift|-ir out.cubin\n"
                    "       nvpack -vset\n");
    return 2;
}
