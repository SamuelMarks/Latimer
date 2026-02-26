/*
 * fatprb.c — put the question of payload compression to the fatbins on this
 * disk, then decompress every one and see what the front ends make of it.
 *
 *   fatprb ggml-cuda.dll cublas64_12.dll ...
 *
 * The journals are obj/crt/fatcmp.jrnl, which src/dev/api/lt_fat.c cites for
 * the flag bit that says which scheme a payload is in, and obj/crt/eflags.jrnl,
 * which src/fe/sass/lt_sass.c cites for where the sm number sits. The fatbin
 * entry header states the architecture, so it is the control the cubin header
 * is differenced against.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_fat.h"
#include "lt_dev.h"
#include "lt_ptx.h"
#include "lt_sass.h"
#include "lt_why.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- Ceilings ---- */

#define FP_MAX_OUT  (32u * 1024u * 1024u)
#define FP_MAX_ROW  64u
#define FP_MAX_WRAP 4096u

/* ---- What was seen ---- */

typedef struct {
    uint32_t first;
    uint32_t comp;
    uint32_t kind;
    uint32_t ver;
    uint32_t n;
    uint32_t okd;
    uint32_t bad;
} row_t;

static row_t    ROW[FP_MAX_ROW];
static uint32_t NROW;

typedef struct { uint16_t code; uint32_t a; uint32_t b; uint32_t n; } wby_t;
static wby_t    WBY[FP_MAX_ROW];
static uint32_t NWBY;
static wby_t    DBY[FP_MAX_ROW];
static uint32_t NDBY;

static void tell(wby_t *t, uint32_t *nt)
{
    for (uint32_t k = 0; k < lt_wn(); k++) {
        const lt_wrec_t *r = lt_wat(k);
        uint32_t i;

        if (r == NULL) continue;
        for (i = 0; i < *nt; i++)
            if (t[i].code == r->code) { t[i].n++; break; }
        if (i < *nt || *nt >= FP_MAX_ROW) continue;
        t[*nt].code = r->code;
        t[*nt].a = r->a;
        t[*nt].b = r->b;
        t[*nt].n = 1u;
        (*nt)++;
    }
}

static void note(void)
{
    tell(WBY, &NWBY);
}

static void dnote(void)
{
    tell(DBY, &NDBY);
}

static uint8_t  *OUT;
static uint32_t  NWRAP, NENT, NDEC, NFAIL, NSIZE, NLOW, NWLOW;
static uint32_t  NPTX, NPOK, NCUB, NCOK, NKERN;
static uint32_t  DLD, DKERN, DLOW, DWLOW;
static uint32_t  RLD, RKERN, RLOW, RWRAP;
static size_t    RUSED;

static const void *WRAP[FP_MAX_WRAP];
static uint32_t    NWL;

typedef struct {
    uint32_t arch;
    uint32_t ef;
    uint32_t abi;
    uint32_t osabi;
    uint32_t ver;
    uint32_t n;
} efr_t;

static efr_t    EFR[FP_MAX_ROW];
static uint32_t NEFR;

static void eftal(const lt_fent_t *e, const uint8_t *p, uint32_t n)
{
    uint32_t ef, abi, os, i;

    if (e->kind != LT_FK_CUB || n < 64u) return;
    if (p[0] != 0x7Fu || p[1] != 'E' || p[2] != 'L' || p[3] != 'F') return;

    ef  = (uint32_t)p[48] | ((uint32_t)p[49] << 8)
        | ((uint32_t)p[50] << 16) | ((uint32_t)p[51] << 24);
    abi = p[8];
    os  = p[7];
    for (i = 0; i < NEFR; i++) {
        if (EFR[i].arch != e->arch || EFR[i].ef != ef) continue;
        if (EFR[i].abi != abi || EFR[i].osabi != os) continue;
        EFR[i].n++;
        return;
    }
    if (NEFR >= FP_MAX_ROW) return;
    EFR[NEFR].arch  = e->arch;
    EFR[NEFR].ef    = ef;
    EFR[NEFR].abi   = abi;
    EFR[NEFR].osabi = os;
    EFR[NEFR].ver   = e->ver;
    EFR[NEFR].n     = 1u;
    NEFR++;
}

static lt_pmod_t PM;
static lt_blk_t  B;
static lt_vmap_t VM;
static lt_img_t  M;
static lt_skd_t  KD;
static lt_slw_t  S;
static lt_stgt_t SM;

static void tally(const lt_fent_t *e, int okd)
{
    uint32_t f = 0u, i;

    if (e->len >= 4u)
        f = (uint32_t)e->img[0] | ((uint32_t)e->img[1] << 8)
          | ((uint32_t)e->img[2] << 16) | ((uint32_t)e->img[3] << 24);
    for (i = 0; i < NROW; i++) {
        if (ROW[i].first != f || ROW[i].comp != e->comp) continue;
        if (ROW[i].kind != e->kind || ROW[i].ver != e->ver) continue;
        ROW[i].n++;
        if (okd) ROW[i].okd++; else ROW[i].bad++;
        return;
    }
    if (NROW >= FP_MAX_ROW) return;
    ROW[NROW].first = f;
    ROW[NROW].comp  = e->comp;
    ROW[NROW].kind  = e->kind;
    ROW[NROW].ver   = e->ver;
    ROW[NROW].n     = 1u;
    if (okd) ROW[NROW].okd = 1u; else ROW[NROW].bad = 1u;
    NROW++;
}

/* ---- Through a front end ---- */

static uint32_t ptx1(uint32_t n)
{
    uint32_t k = 0u;

    NPTX++;
    lt_wclr();
    if (lt_pmod(&PM, (const char *)OUT, n) != LT_OK) { note(); return 0u; }
    NPOK++;
    for (uint32_t i = 0; i < PM.nfn && i < LT_MAX_PFN; i++) {
        lt_bini(&B);
        lt_vini(&VM);
        lt_wclr();
        NKERN++;
        if (lt_pkern(&B, &VM, &PM, i) == LT_OK) k++; else note();
    }
    return k;
}

static uint32_t cub1(uint32_t n)
{
    uint32_t k = 0u;

    NCUB++;
    lt_wclr();
    if (lt_load(&M, OUT, n) != LT_OK) { note(); return 0u; }
    if (lt_stgt(&M, &SM) != LT_OK) { note(); return 0u; }
    NCOK++;
    for (uint32_t i = 0; i < lt_snkr(&M); i++) {
        const char *nm = lt_sknm(&M, i);

        if (nm == NULL || lt_skd(&KD, &M, nm, 0x160u) != LT_OK) continue;
        lt_bini(&B);
        lt_vini(&VM);
        lt_slini(&S, &B, &VM, SM, &KD);
        lt_wclr();
        NKERN++;
        if (lt_slimg(&S, &M, nm) == LT_OK) k++; else note();
    }
    return k;
}

/* ---- The route a host program actually takes ---- */

static uint32_t mkrn(void *mod, uint32_t *nk)
{
    uint32_t n = 0u, low = 0u;

    if (lt_dnkr(mod, &n) != CUDA_SUCCESS) return 0u;
    *nk += n;
    for (uint32_t i = 0; i < n; i++) {
        const char *nm = NULL;
        void       *fn = NULL;

        if (lt_dknm(mod, i, &nm) != CUDA_SUCCESS || nm == NULL) continue;
        lt_wclr();
        if (cuModuleGetFunction(&fn, mod, nm) == CUDA_SUCCESS) low++;
        else dnote();
    }
    return low;
}

static void drive1(const void *fat)
{
    void    *mod = NULL;
    uint32_t low;

    if (cuInit(0u) != CUDA_SUCCESS) return;
    lt_wclr();
    if (cuModuleLoadData(&mod, fat) != CUDA_SUCCESS) { dnote(); return; }
    DLD++;
    low = mkrn(mod, &DKERN);
    DLOW += low;
    if (low != 0u) DWLOW++;
}

static void resid(void)
{
    if (cuInit(0u) != CUDA_SUCCESS) return;
    RWRAP += NWL;
    for (uint32_t i = 0; i < NWL; i++) {
        void *mod = NULL;

        lt_wclr();
        if (cuModuleLoadData(&mod, WRAP[i]) != CUDA_SUCCESS) continue;
        RLD++;
        RLOW += mkrn(mod, &RKERN);
    }
    if (lt_dused() > RUSED) RUSED = lt_dused();
}

/* ---- One wrapper ---- */

static void wrap1(const void *fat)
{
    uint32_t n = 0u, low = 0u;

    if (lt_fnum(fat, &n) != LT_OK) return;
    NWRAP++;
    for (uint32_t i = 0; i < n; i++) {
        lt_fent_t e;
        uint32_t  got = 0u;

        if (lt_fget(fat, i, &e) != LT_OK) continue;
        NENT++;
        lt_wclr();
        if (lt_fdec(&e, OUT, FP_MAX_OUT, &got) != LT_OK) {
            NFAIL++;
            note();
            tally(&e, 0);
            continue;
        }
        NDEC++;
        if (got == e.dsz) NSIZE++;
        tally(&e, 1);
        eftal(&e, OUT, got);
        if (e.kind == LT_FK_PTX) low += ptx1(got);
        else if (e.kind == LT_FK_CUB) low += cub1(got);
    }
    NLOW += low;
    if (low != 0u) NWLOW++;

    if (NWL < FP_MAX_WRAP) WRAP[NWL++] = fat;
    drive1(fat);
}

/* ---- Walking a PE ---- */

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void sec1(const uint8_t *b, size_t n, const uint8_t *s)
{
    uint32_t rsz = le32(s + 16), ra = le32(s + 20), off;

    if ((size_t)ra + rsz > n) return;
    for (off = ra; off + 16u <= ra + rsz; ) {
        uint32_t sz = 0u;

        if (lt_fsize(b + off, &sz) != LT_OK || sz == 0u
            || (size_t)off + sz > (size_t)ra + rsz) { off += 8u; continue; }
        wrap1(b + off);
        off += (sz + 7u) & ~7u;
    }
}

static void pe1(const uint8_t *b, size_t n)
{
    uint32_t pe, nsec, opt, st, i;

    if (n < 0x40u) return;
    pe = le32(b + 0x3c);
    if ((size_t)pe + 24u > n || memcmp(b + pe, "PE", 3u) != 0) return;
    nsec = (uint32_t)b[pe + 6] | ((uint32_t)b[pe + 7] << 8);
    opt  = (uint32_t)b[pe + 20] | ((uint32_t)b[pe + 21] << 8);
    st   = pe + 24u + opt;
    for (i = 0; i < nsec; i++) {
        const uint8_t *s = b + st + i * 40u;

        if ((size_t)(st + i * 40u + 40u) > n) return;
        if (memcmp(s, ".nv_fatb", 8u) == 0) sec1(b, n, s);
    }
}

/* ---- The journal ---- */

static const char *cname(uint32_t c)
{
    if (c == LT_FC_NONE) return "stored";
    if (c == LT_FC_LZ4)  return "lz4";
    if (c == LT_FC_ZSTD) return "zstd";
    return "?";
}

static void jrnl(FILE *f)
{
    fprintf(f, "# what the first four bytes of a payload are, against the\n");
    fprintf(f, "# compression bits at offset 40 of the entry header.\n");
    fprintf(f, "# 0x2000 says an lz4 block, 0x8000 says a zstd frame, and\n");
    fprintf(f, "# neither says the payload is stored and dsize is zero.\n");
    fprintf(f, "%-10s %-7s %-5s %-5s %8s %8s %8s\n",
            "first4", "scheme", "kind", "ver", "count", "decoded", "refused");
    for (uint32_t i = 0; i < NROW; i++)
        fprintf(f, "%08x   %-7s %-5u %-5u %8u %8u %8u\n",
                ROW[i].first, cname(ROW[i].comp), ROW[i].kind, ROW[i].ver,
                ROW[i].n, ROW[i].okd, ROW[i].bad);
    fprintf(f, "\n# %u wrappers, %u entries, %u decoded, %u refused\n",
            NWRAP, NENT, NDEC, NFAIL);
    fprintf(f, "# %u decoded to the length the entry header states\n", NSIZE);
    fprintf(f, "# %u of %u PTX parsed, %u of %u cubins loaded\n",
            NPOK, NPTX, NCOK, NCUB);
    fprintf(f, "# %u of %u kernels lowered, %u of %u wrappers gave at"
               " least one\n", NLOW, NKERN, NWLOW, NWRAP);
    for (uint32_t i = 0; i < NWBY; i++)
        fprintf(f, "# W%03u %-8s %8u  (%u %u)\n", WBY[i].code,
                lt_wname(WBY[i].code), WBY[i].n, WBY[i].a, WBY[i].b);

    fprintf(f, "\n# through the driver, one wrapper at a time, over the"
               " entry lt_fpick chooses\n");
    fprintf(f, "# %u of %u wrappers load, %u of %u kernels lower, %u"
               " wrappers gave at least one\n", DLD, NWRAP, DLOW, DKERN,
            DWLOW);
    fprintf(f, "# %u of %u wrappers stay resident together, %u of %u"
               " kernels, %lu bytes of heap\n", RLD, RWRAP, RLOW, RKERN,
            (unsigned long)RUSED);
    for (uint32_t i = 0; i < NDBY; i++)
        fprintf(f, "# D%03u %-8s %8u  (%u %u)\n", DBY[i].code,
                lt_wname(DBY[i].code), DBY[i].n, DBY[i].a, DBY[i].b);
}

static void efjrnl(FILE *f)
{
    fprintf(f, "# the architecture a fatbin entry header states, against the\n");
    fprintf(f, "# e_flags and e_ident of the cubin it carries. EI_ABIVERSION\n");
    fprintf(f, "# 8 puts the sm number in bits 8..15 and 7 puts it in 0..7.\n");
    fprintf(f, "%5s %10s %6s %6s %6s %8s\n",
            "arch", "e_flags", "abi", "osabi", "fver", "count");
    for (uint32_t i = 0; i < NEFR; i++)
        fprintf(f, "%5u   %08x %6u %6u %6u %8u\n", EFR[i].arch, EFR[i].ef,
                EFR[i].abi, EFR[i].osabi, EFR[i].ver, EFR[i].n);
}

/* ---- Entry ---- */

static void file1(const char *path)
{
    FILE    *f = fopen(path, "rb");
    uint8_t *b;
    long     n;

    if (f == NULL) { fprintf(stderr, "fatprb: cannot read %s\n", path); return; }
    (void)fseek(f, 0, SEEK_END);
    n = ftell(f);
    (void)fseek(f, 0, SEEK_SET);
    b = (n > 0) ? (uint8_t *)malloc((size_t)n) : NULL;
    if (b == NULL || fread(b, 1u, (size_t)n, f) != (size_t)n) {
        fprintf(stderr, "fatprb: cannot hold %s\n", path);
        fclose(f);
        free(b);
        return;
    }
    fclose(f);
    NWL = 0u;
    pe1(b, (size_t)n);
    resid();
    free(b);
    printf("fatprb: %s, %u wrappers so far\n", path, NWRAP);
}

int main(int argc, char **argv)
{
    FILE *j;

    OUT = (uint8_t *)malloc(FP_MAX_OUT);
    if (OUT == NULL) { fprintf(stderr, "fatprb: no room\n"); return 2; }
    for (int a = 1; a < argc; a++) file1(argv[a]);
    j = fopen("obj/crt/fatcmp.jrnl", "w");
    if (j != NULL) { jrnl(j); fclose(j); }
    j = fopen("obj/crt/eflags.jrnl", "w");
    if (j != NULL) { efjrnl(j); fclose(j); }
    jrnl(stdout);
    efjrnl(stdout);
    free(OUT);
    return (NFAIL == 0u && NDEC == NSIZE) ? 0 : 1;
}
