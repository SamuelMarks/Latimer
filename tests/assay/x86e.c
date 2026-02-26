/*
 * x86e.c, every EVEX form the encoder can write, as the instruction it
 * means and the bytes it made, for x86e.sh to put to llvm-mc.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_evex.h"
#include <stdio.h>
#include <string.h>

enum { K_RVM, K_RM, K_MR, K_RVMI, K_RMI, K_VMI };

enum { W_VL, W_XMM, W_G32, W_G64, W_NARROW };

typedef struct {
    const char *nm;
    uint8_t map, pp, w, op, tup, kind, ext;
    uint8_t dw;     /* how the destination register is named */
    uint8_t sw;     /* how an rm register is named */
    uint8_t de;     /* destination element bytes, nought if no broadcast */
    uint8_t er;     /* embedded rounding is legal register to register */
    uint8_t only;   /* 1 memory, 2 only 512, 4 not 128, 8 only 128 */
    uint8_t nk;     /* takes no writemask */
} form_t;

static const char *const GPR[16] = {
    "rax", "rcx", "rdx", "rbx", "rsp", "rbp", "rsi", "rdi",
    "r8",  "r9",  "r10", "r11", "r12", "r13", "r14", "r15"
};

static const char *const G32[16] = {
    "eax", "ecx", "edx", "ebx", "esp", "ebp", "esi", "edi",
    "r8d", "r9d", "r10d", "r11d", "r12d", "r13d", "r14d", "r15d"
};

static const char *const RC[4] = { "rn-sae", "rd-sae", "ru-sae", "rz-sae" };
/* block of fuckass instructions */
static const form_t F[] = {
 { "vaddps",   1, 0, 0, 0x58, LT_XT_FULL,      K_RVM,  0, W_VL, W_VL, 4, 1, 0, 0 },
 { "vaddpd",   1, 1, 1, 0x58, LT_XT_FULL,      K_RVM,  0, W_VL, W_VL, 8, 1, 0, 0 },
 { "vmulps",   1, 0, 0, 0x59, LT_XT_FULL,      K_RVM,  0, W_VL, W_VL, 4, 1, 0, 0 },
 { "vsubpd",   1, 1, 1, 0x5C, LT_XT_FULL,      K_RVM,  0, W_VL, W_VL, 8, 1, 0, 0 },
 { "vpaddd",   1, 1, 0, 0xFE, LT_XT_FULL,      K_RVM,  0, W_VL, W_VL, 4, 0, 0, 0 },
 { "vpaddq",   1, 1, 1, 0xD4, LT_XT_FULL,      K_RVM,  0, W_VL, W_VL, 8, 0, 0, 0 },
 { "vpandd",   1, 1, 0, 0xDB, LT_XT_FULL,      K_RVM,  0, W_VL, W_VL, 4, 0, 0, 0 },
 { "vpandq",   1, 1, 1, 0xDB, LT_XT_FULL,      K_RVM,  0, W_VL, W_VL, 8, 0, 0, 0 },
 { "vpmulld",  2, 1, 0, 0x40, LT_XT_FULL,      K_RVM,  0, W_VL, W_VL, 4, 0, 0, 0 },
 { "vpermd",   2, 1, 0, 0x36, LT_XT_FULL,      K_RVM,  0, W_VL, W_VL, 4, 0, 4, 0 },
 { "vfmadd213ps", 2, 1, 0, 0xA8, LT_XT_FULL,   K_RVM,  0, W_VL, W_VL, 4, 1, 0, 0 },
 { "vfmadd213pd", 2, 1, 1, 0xA8, LT_XT_FULL,   K_RVM,  0, W_VL, W_VL, 8, 1, 0, 0 },
 { "vaddph",   5, 0, 0, 0x58, LT_XT_FULL16,    K_RVM,  0, W_VL, W_VL, 2, 1, 0, 0 },
 { "vmulph",   5, 0, 0, 0x59, LT_XT_FULL16,    K_RVM,  0, W_VL, W_VL, 2, 1, 0, 0 },
 { "vfmadd213ph", 6, 1, 0, 0xA8, LT_XT_FULL16, K_RVM,  0, W_VL, W_VL, 2, 1, 0, 0 },
 { "vpaddb",   1, 1, 0, 0xFC, LT_XT_FULLMEM,   K_RVM,  0, W_VL, W_VL, 0, 0, 0, 0 },
 { "vpaddw",   1, 1, 0, 0xFD, LT_XT_FULLMEM,   K_RVM,  0, W_VL, W_VL, 0, 0, 0, 0 },
 { "vmovaps",  1, 0, 0, 0x28, LT_XT_FULLMEM,   K_RM,   0, W_VL, W_VL, 0, 0, 0, 0 },
 { "vmovapd",  1, 1, 1, 0x28, LT_XT_FULLMEM,   K_RM,   0, W_VL, W_VL, 0, 0, 0, 0 },
 { "vmovups",  1, 0, 0, 0x10, LT_XT_FULLMEM,   K_RM,   0, W_VL, W_VL, 0, 0, 0, 0 },
 { "vmovdqa32",1, 1, 0, 0x6F, LT_XT_FULLMEM,   K_RM,   0, W_VL, W_VL, 0, 0, 0, 0 },
 { "vmovdqa64",1, 1, 1, 0x6F, LT_XT_FULLMEM,   K_RM,   0, W_VL, W_VL, 0, 0, 0, 0 },
 { "vmovdqu8", 1, 3, 0, 0x6F, LT_XT_FULLMEM,   K_RM,   0, W_VL, W_VL, 0, 0, 0, 0 },
 { "vmovaps",  1, 0, 0, 0x29, LT_XT_FULLMEM,   K_MR,   0, W_VL, W_VL, 0, 0, 1, 0 },
 { "vmovups",  1, 0, 0, 0x11, LT_XT_FULLMEM,   K_MR,   0, W_VL, W_VL, 0, 0, 1, 0 },
 { "vmovdqa64",1, 1, 1, 0x7F, LT_XT_FULLMEM,   K_MR,   0, W_VL, W_VL, 0, 0, 1, 0 },
 { "vcvtps2pd",1, 0, 0, 0x5A, LT_XT_HALF,      K_RM,   0, W_VL, W_NARROW, 8, 0, 0, 0 },
 { "vcvtdq2pd",1, 2, 0, 0xE6, LT_XT_HALF,      K_RM,   0, W_VL, W_NARROW, 8, 0, 0, 0 },
 { "vcvtph2psx",6, 1, 0, 0x13, LT_XT_HALF16,   K_RM,   0, W_VL, W_NARROW, 4, 0, 0, 0 },
 { "vpmovzxwd",2, 1, 0, 0x33, LT_XT_HALFMEM,   K_RM,   0, W_VL, W_NARROW, 0, 0, 0, 0 },
 { "vpmovzxbd",2, 1, 0, 0x31, LT_XT_QUARTMEM,  K_RM,   0, W_VL, W_XMM, 0, 0, 0, 0 },
 { "vpmovzxbq",2, 1, 0, 0x32, LT_XT_EIGHTHMEM, K_RM,   0, W_VL, W_XMM, 0, 0, 0, 0 },
 { "vaddss",   1, 2, 0, 0x58, LT_XT_T1S,       K_RVM,  0, W_XMM, W_XMM, 0, 1, 8, 0 },
 { "vaddsd",   1, 3, 1, 0x58, LT_XT_T1S,       K_RVM,  0, W_XMM, W_XMM, 0, 1, 8, 0 },
 { "vaddsh",   5, 2, 0, 0x58, LT_XT_T1S16,     K_RVM,  0, W_XMM, W_XMM, 0, 1, 8, 0 },
 { "vpbroadcastd", 2, 1, 0, 0x58, LT_XT_T1S,   K_RM,   0, W_VL, W_XMM, 0, 0, 0, 0 },
 { "vpbroadcastq", 2, 1, 1, 0x59, LT_XT_T1S,   K_RM,   0, W_VL, W_XMM, 0, 0, 0, 0 },
 { "vcvtss2si",1, 2, 0, 0x2D, LT_XT_T1F32,     K_RM,   0, W_G32, W_XMM, 0, 0, 8, 1 },
 { "vcvtsd2si",1, 3, 1, 0x2D, LT_XT_T1F64,     K_RM,   0, W_G64, W_XMM, 0, 0, 8, 1 },
 { "vbroadcastf32x2", 2, 1, 0, 0x19, LT_XT_T2, K_RM,   0, W_VL, W_XMM, 0, 0, 4, 0 },
 { "vbroadcastf64x2", 2, 1, 1, 0x1A, LT_XT_T2, K_RM,   0, W_VL, W_XMM, 0, 0, 5, 0 },
 { "vbroadcastf32x4", 2, 1, 0, 0x1A, LT_XT_T4, K_RM,   0, W_VL, W_XMM, 0, 0, 5, 0 },
 { "vbroadcastf64x4", 2, 1, 1, 0x1B, LT_XT_T4, K_RM,   0, W_VL, W_NARROW, 0, 0, 3, 0 },
 { "vbroadcasti32x8", 2, 1, 0, 0x5B, LT_XT_T8, K_RM,   0, W_VL, W_NARROW, 0, 0, 3, 0 },
 { "vmovddup", 1, 3, 1, 0x12, LT_XT_MOVDDUP,   K_RM,   0, W_VL, W_VL, 0, 0, 0, 0 },
 { "vpsllq",   1, 1, 1, 0xF3, LT_XT_MEM128,    K_RVM,  0, W_VL, W_XMM, 0, 0, 0, 0 },
 { "vpsrld",   1, 1, 0, 0xD2, LT_XT_MEM128,    K_RVM,  0, W_VL, W_XMM, 0, 0, 0, 0 },
 { "vrndscaleps", 3, 1, 0, 0x08, LT_XT_FULL,   K_RMI,  0, W_VL, W_VL, 4, 0, 0, 0 },
 { "vrndscalepd", 3, 1, 1, 0x09, LT_XT_FULL,   K_RMI,  0, W_VL, W_VL, 8, 0, 0, 0 },
 { "vpternlogd",3, 1, 0, 0x25, LT_XT_FULL,     K_RVMI, 0, W_VL, W_VL, 4, 0, 0, 0 },
 { "vshufps",  1, 0, 0, 0xC6, LT_XT_FULL,      K_RVMI, 0, W_VL, W_VL, 4, 0, 0, 0 },
 { "vinsertps",3, 1, 0, 0x21, LT_XT_T1S,       K_RVMI, 0, W_XMM, W_XMM, 0, 0, 8, 1 },
 { "vpinsrb",  3, 1, 0, 0x20, LT_XT_T1S8,      K_RVMI, 0, W_XMM, W_G32, 0, 0, 8, 1 },
 { "vpinsrw",  1, 1, 0, 0xC4, LT_XT_T1S16,     K_RVMI, 0, W_XMM, W_G32, 0, 0, 8, 1 },
 { "vpslld",   1, 1, 0, 0x72, LT_XT_FULL,      K_VMI,  6, W_VL, W_VL, 4, 0, 0, 0 },
 { "vpsrlq",   1, 1, 1, 0x73, LT_XT_FULL,      K_VMI,  2, W_VL, W_VL, 8, 0, 0, 0 }
};

#define NF ((uint32_t)(sizeof F / sizeof F[0]))

static uint32_t nrow;
static uint32_t nskip;
static FILE    *out;

/* ---- Naming an operand ---- */

static void vreg(char *b, size_t n, uint32_t r, uint32_t ll, uint32_t wd)
{
    static const char *const K[3] = { "xmm", "ymm", "zmm" };
    uint32_t w = ll;

    if (wd == W_G32) { (void)snprintf(b, n, "%%%s", G32[r & 15u]); return; }
    if (wd == W_G64) { (void)snprintf(b, n, "%%%s", GPR[r & 15u]); return; }
    if (wd == W_XMM) w = 0u;
    if (wd == W_NARROW) w = (ll == 0u) ? 0u : ll - 1u;
    (void)snprintf(b, n, "%%%s%u", K[w], r);
}

static void memop(char *b, size_t n, const lt_ev_t *e, uint32_t bn)
{
    char t[64];
    char s[24];

    s[0] = '\0';
    if (bn != 0u) (void)snprintf(s, sizeof s, "{1to%u}", bn);
    if (e->idx == LT_EV_NOX)
        (void)snprintf(t, sizeof t, "%d(%%%s)", e->disp, GPR[e->rm & 15u]);
    else if (e->rm == LT_EV_NOB)
        (void)snprintf(t, sizeof t, "%d(,%%%s,%u)", e->disp, GPR[e->idx & 15u],
                       e->scale);
    else
        (void)snprintf(t, sizeof t, "%d(%%%s,%%%s,%u)", e->disp,
                       GPR[e->rm & 15u], GPR[e->idx & 15u], e->scale);
    (void)snprintf(b, n, "%s%s", t, s);
}

static void kmask(char *b, size_t n, const lt_ev_t *e)
{
    if (e->aaa == 0u) { b[0] = '\0'; return; }
    (void)snprintf(b, n, " {%%k%u}%s", e->aaa, (e->z != 0u) ? " {z}" : "");
}

static int hasv(const form_t *f)
{
    return f->kind == K_RVM || f->kind == K_RVMI || f->kind == K_VMI;
}

/* ---- One row ---- */

static void say(const form_t *f, const lt_ev_t *e, const char *rm,
                const char *er, uint32_t ll)
{
    char d[32], v[32], k[24], txt[256];
    uint8_t  by[LT_MAX_EVLN];
    uint32_t i, len = lt_evenc(by, sizeof by, e);

    if (len == 0u) { nskip++; return; }
    vreg(d, sizeof d, e->reg, ll, f->dw);
    vreg(v, sizeof v, e->vvv, ll, f->dw);
    kmask(k, sizeof k, e);
    switch (f->kind) {
    case K_RVM:  (void)snprintf(txt, sizeof txt, "%s %s%s, %s, %s%s",
                                f->nm, er, rm, v, d, k); break;
    case K_RM:   (void)snprintf(txt, sizeof txt, "%s %s%s, %s%s",
                                f->nm, er, rm, d, k); break;
    case K_MR:   (void)snprintf(txt, sizeof txt, "%s %s, %s%s",
                                f->nm, d, rm, k); break;
    case K_RMI:  (void)snprintf(txt, sizeof txt, "%s $%u, %s, %s%s",
                                f->nm, e->imm, rm, d, k); break;
    case K_RVMI: (void)snprintf(txt, sizeof txt, "%s $%u, %s, %s, %s%s",
                                f->nm, e->imm, rm, v, d, k); break;
    default:     (void)snprintf(txt, sizeof txt, "%s $%u, %s, %s%s",
                                f->nm, e->imm, rm, v, k); break;
    }
    (void)fprintf(out, "%s\t", txt);
    for (i = 0; i < len; i++) (void)fprintf(out, "%s0x%02x", i ? "," : "", by[i]);
    (void)fprintf(out, "\n");
    nrow++;
}

/* ---- Setting one up ---- */

static void base(lt_ev_t *e, const form_t *f, uint32_t ll)
{
    lt_evini(e);
    e->map = f->map; e->pp = f->pp; e->w = f->w; e->op = f->op;
    e->tup = f->tup; e->ll = (uint8_t)ll;
    e->reg = (f->kind == K_VMI) ? f->ext : 1u;
    e->vvv = hasv(f) ? 2u : LT_EV_NOV;
    if (f->kind == K_RMI || f->kind == K_RVMI || f->kind == K_VMI) {
        e->nimm = 1u;
        e->imm  = 3u;
    }
}

static uint32_t bcnt(const form_t *f, uint32_t ll)
{
    return (f->de == 0u) ? 0u : (16u << ll) / f->de;
}

/* ---- The sweeps ---- */

static void regs(const form_t *f, uint32_t ll)
{
    lt_ev_t e;
    char    s[32];

    if ((f->only & 1u) != 0u) return;
    for (uint32_t r = 0; r < 32u; r++) {
        base(&e, f, ll);
        if (f->kind != K_VMI) e.reg = (uint8_t)((f->dw >= W_G32) ? (r & 15u) : r);
        e.rm = (uint8_t)((f->sw >= W_G32) ? ((r * 13u + 5u) & 15u)
                                          : ((r * 13u + 5u) & 31u));
        if (hasv(f)) e.vvv = (uint8_t)((r * 7u + 3u) & 31u);
        if (f->kind == K_VMI) e.vvv = (uint8_t)r;
        vreg(s, sizeof s, e.rm, ll, f->sw);
        say(f, &e, s, "", ll);
    }
}

static void masks(const form_t *f, uint32_t ll)
{
    lt_ev_t e;
    char    s[32];

    if (f->nk != 0u || (f->only & 1u) != 0u) return;
    for (uint32_t a = 0; a < 8u; a++)
        for (uint32_t z = 0; z < 2u; z++) {
            if (z != 0u && a == 0u) continue;
            if (z != 0u && f->kind == K_MR) continue;
            base(&e, f, ll);
            e.rm  = 3u;
            e.aaa = (uint8_t)a;
            e.z   = (uint8_t)z;
            vreg(s, sizeof s, e.rm, ll, f->sw);
            say(f, &e, s, "", ll);
        }
}

static void rnds(const form_t *f)
{
    lt_ev_t e;
    char    s[32], t[24];

    if (f->er == 0u) return;
    for (uint32_t r = 0; r < 4u; r++) {
        uint32_t ll = (f->dw == W_XMM) ? 0u : 2u;

        base(&e, f, ll);
        e.reg = 9u;
        e.rm  = 18u;
        e.bc  = 1u;
        e.ll  = (uint8_t)r;
        e.aaa = (uint8_t)(r & 7u);
        vreg(s, sizeof s, e.rm, ll, f->sw);
        (void)snprintf(t, sizeof t, "{%s}, ", RC[r]);
        e.ll = (uint8_t)r;
        say(f, &e, s, t, ll);
    }
}

static const int32_t DSP[] = {
    0, 1, 2, 4, 7, 8, 15, 16, 31, 32, 63, 64, 127, 128, 129, 254, 256,
    508, 512, 1016, 2032, 4064, 8128, -1, -4, -8, -16, -64, -128, -129,
    -1024, -4096, -8128, -8192, 32760, -32768, 2147483647, -2147483647
};

#define NDSP ((uint32_t)(sizeof DSP / sizeof DSP[0]))

static const uint8_t BREG[8] = { 0u, 1u, 4u, 5u, 8u, 12u, 13u, 15u };
static const uint8_t IREG[5] = { LT_EV_NOX, 0u, 9u, 12u, 5u };
static const uint8_t SCL[4]  = { 1u, 2u, 4u, 8u };

static void mems(const form_t *f, uint32_t ll, uint32_t bc)
{
    lt_ev_t  e;
    char     s[80];
    uint32_t bn = (bc != 0u) ? bcnt(f, ll) : 0u;

    for (uint32_t d = 0; d < NDSP; d++)
        for (uint32_t b = 0; b < 8u; b++) {
            base(&e, f, ll);
            e.adr  = (uint8_t)LT_EA_MEM;
            e.rm   = BREG[b];
            e.bc   = (uint8_t)(bc != 0u);
            e.disp = DSP[d];
            memop(s, sizeof s, &e, bn);
            say(f, &e, s, "", ll);
        }
}

static void sibs(const form_t *f, uint32_t ll)
{
    lt_ev_t e;
    char    s[80];

    for (uint32_t i = 0; i < 5u; i++)
        for (uint32_t c = 0; c < 4u; c++)
            for (uint32_t b = 0; b < 8u; b++) {
                base(&e, f, ll);
                e.adr   = (uint8_t)LT_EA_MEM;
                e.rm    = (i != 0u && b == 0u) ? LT_EV_NOB : BREG[b];
                e.idx   = IREG[i];
                e.scale = SCL[c];
                e.disp  = (int32_t)(b * 48u) - 96;
                if (e.rm == LT_EV_NOB && e.idx == LT_EV_NOX) continue;
                memop(s, sizeof s, &e, 0u);
                say(f, &e, s, "", ll);
            }
}

int
main(int argc, char **argv)
{
    if (argc < 2) { (void)fprintf(stderr, "x86e: need an output path\n"); return 1; }
    out = fopen(argv[1], "wb");
    if (out == NULL) return 1;

    for (uint32_t i = 0; i < NF; i++) {
        const form_t *f = &F[i];

        for (uint32_t ll = 0; ll < 3u; ll++) {
            if ((f->only & 2u) != 0u && ll != 2u) continue;
            if ((f->only & 4u) != 0u && ll == 0u) continue;
            if ((f->only & 8u) != 0u && ll != 0u) continue;
            regs(f, ll);
            masks(f, ll);
            mems(f, ll, 0u);
            if (f->de != 0u) mems(f, ll, 1u);
            sibs(f, ll);
        }
        rnds(f);
    }
    (void)fclose(out);
    printf("x86e: %u encodings from %u forms, %u refused\n", nrow, NF, nskip);
    return 0;
}
