/*
 * tharns.c — harness helpers.
 *
 * Output capture, synthetic containers, and the subprocess isolation that
 * keeps one segfaulting test from taking the run with it.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef _WIN32
#  define _GNU_SOURCE
#endif

#include "tharns.h"
#include "lt_cfg.h"

#if defined(__x86_64__) || defined(_M_X64)
#include "lt_x86.h"
#elif defined(__aarch64__)
#include "lt_sve.h"
#elif defined(__riscv)
#include "lt_rv.h"
#endif

#ifdef _WIN32
#  include <windows.h>
#else
#  include <sys/types.h>
#  include <sys/wait.h>
#  include <unistd.h>
#  include <time.h>
#  include <signal.h>
#endif

/* ---- Output capture ---- */

int
th_cap(void (*fn)(FILE *, const void *), const void *arg, char *buf, int max)
{
    FILE *f = tmpfile();
    long  n;

    if (f == NULL) return -1;
    fn(f, arg);
    if (fflush(f) != 0) { fclose(f); return -1; }

    n = ftell(f);
    if (n < 0 || n >= max) { fclose(f); return -1; }
    rewind(f);
    n = (long)fread(buf, 1, (size_t)n, f);
    buf[n] = '\0';
    fclose(f);
    return (int)n;
}

/* ---- The native back end ---- */

#if defined(__x86_64__) || defined(_M_X64)
static lt_xmod_t HX;
#elif defined(__aarch64__)
static lt_smod_t HX;
#elif defined(__riscv)
static lt_rmod_t HX;
#endif

int
th_emit(const lt_blk_t *b)
{
#if defined(__x86_64__) || defined(_M_X64)
    lt_xini(&HX);
    return lt_xemit(&HX, b) == LT_OK;
#elif defined(__aarch64__)
    lt_sini(&HX);
    return lt_semit(&HX, b) == LT_OK;
#elif defined(__riscv)
    lt_rini(&HX);
    return lt_remit(&HX, b) == LT_OK;
#else
    (void)b;
    return 0;
#endif
}

int
th_go(lt_lnch_t *l)
{
#if defined(__x86_64__) || defined(_M_X64)
    return lt_xrun(&HX, l) == LT_OK;
#elif defined(__aarch64__)
    return lt_srun(&HX, l) == LT_OK;
#elif defined(__riscv)
    return lt_rrun(&HX, l) == LT_OK;
#else
    (void)l;
    return 0;
#endif
}

/* ---- Little-endian writes ---- */

static void wr16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)(v >> 8);
}

static void wr32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static void wr64(uint8_t *p, uint64_t v)
{
    wr32(p, (uint32_t)(v & 0xFFFFFFFFu));
    wr32(p + 4, (uint32_t)(v >> 32));
}

static void wrsh(uint8_t *p, uint32_t name, uint32_t type, uint64_t off,
                 uint64_t size, uint32_t link, uint64_t entsz)
{
    memset(p, 0, 64);
    wr32(p +  0, name);
    wr32(p +  4, type);
    wr64(p + 24, off);
    wr64(p + 32, size);
    wr32(p + 40, link);
    wr64(p + 56, entsz);
}

/* ---- Synthetic images ---- */

#define TH_NSECT   5u
#define TH_SHSTR   "\0.text\0.symtab\0.strtab\0.shstrtab\0"
#define TH_SHSTRSZ (sizeof(TH_SHSTR) - 1u)
#define TH_STR     "\0test_kernel\0"
#define TH_STRSZ   (sizeof(TH_STR) - 1u)

static uint16_t mach_of(lt_isa_t isa)
{
    switch (isa) {
    case LT_ISA_GCN:   return 224;
    case LT_ISA_SASS:  return 190;
    case LT_ISA_TTX:   return 0;
    case LT_ISA_PTX:   return 0;
    case LT_ISA_UNK:
    case LT_ISA_COUNT:
    default:           return 0;
    }
}

uint32_t
th_img(uint8_t *buf, uint32_t max, lt_isa_t isa, uint16_t etype,
       uint32_t eflags, const uint32_t *code, uint32_t ndw)
{
    uint32_t codesz  = ndw * 4u;
    uint32_t o_text  = 64u;
    uint32_t o_sym   = o_text + codesz;
    uint32_t o_str   = o_sym + 48u;
    uint32_t o_shstr = o_str + (uint32_t)TH_STRSZ;
    uint32_t o_sh    = o_shstr + (uint32_t)TH_SHSTRSZ;
    uint32_t total   = o_sh + TH_NSECT * 64u;
    uint8_t *sh;

    if (total > max) return 0u;
    memset(buf, 0, total);

    buf[0] = 0x7F; buf[1] = 'E'; buf[2] = 'L'; buf[3] = 'F';
    buf[4] = 2;
    buf[5] = 1;
    buf[6] = 1;
    buf[7] = 64;
    buf[8] = 2;
    wr16(buf + 16, etype);
    wr16(buf + 18, mach_of(isa));
    wr32(buf + 20, 1);
    wr64(buf + 40, o_sh);
    wr32(buf + 48, eflags);
    wr16(buf + 52, 64);
    wr16(buf + 58, 64);
    wr16(buf + 60, (uint16_t)TH_NSECT);
    wr16(buf + 62, 4);

    for (uint32_t i = 0; i < ndw; i++)
        wr32(buf + o_text + i * 4u, code[i]);

    wr32(buf + o_sym + 24 + 0, 1);
    buf[o_sym + 24 + 4] = 10;
    wr16(buf + o_sym + 24 + 6, 1);
    wr64(buf + o_sym + 24 + 16, codesz);

    memcpy(buf + o_str,   TH_STR,   TH_STRSZ);
    memcpy(buf + o_shstr, TH_SHSTR, TH_SHSTRSZ);

    sh = buf + o_sh;
    wrsh(sh + 0 * 64, 0,  0, 0, 0, 0, 0);
    wrsh(sh + 1 * 64, 1,  1, o_text, codesz, 0, 0);
    wrsh(sh + 2 * 64, 7,  2, o_sym, 48u, 3, 24u);
    wrsh(sh + 3 * 64, 15, 3, o_str, TH_STRSZ, 0, 0);
    wrsh(sh + 4 * 64, 23, 3, o_shstr, TH_SHSTRSZ, 0, 0);

    return total;
}

/* ---- Synthetic cubins ---- */

#define TH_CNSECT  8u

static uint32_t stradd(char *t, uint32_t *n, const char *a, const char *b)
{
    uint32_t at = *n;
    size_t   la = strlen(a);
    size_t   lb = (b != NULL) ? strlen(b) : 0u;

    memcpy(t + at, a, la);
    if (b != NULL) memcpy(t + at + la, b, lb);
    t[at + la + lb] = '\0';
    *n = at + (uint32_t)(la + lb) + 1u;
    return at;
}

uint32_t
th_cub(uint8_t *buf, uint32_t max, const char *kn, const uint8_t *code,
       uint32_t clen, uint32_t cb0, uint32_t smem, uint32_t lmem)
{
    char     sst[2048], st[512];
    uint32_t sstn = 1u, stn = 1u;
    uint32_t n_text, n_con, n_shr, n_sym, n_str, n_ssh, n_inf, kname;
    uint32_t o_text, o_sym, o_str, o_sst, o_inf, o_sh, total;
    uint8_t *sh;

    if (kn == NULL || strlen(kn) > 400u) return 0u;

    sst[0] = '\0';
    st[0]  = '\0';
    n_text = stradd(sst, &sstn, ".text.", kn);
    n_con  = stradd(sst, &sstn, ".nv.constant0.", kn);
    n_shr  = stradd(sst, &sstn, ".nv.shared.", kn);
    n_sym  = stradd(sst, &sstn, ".symtab", NULL);
    n_str  = stradd(sst, &sstn, ".strtab", NULL);
    n_ssh  = stradd(sst, &sstn, ".shstrtab", NULL);
    n_inf  = stradd(sst, &sstn, ".nv.info", NULL);
    kname  = stradd(st, &stn, kn, NULL);

    o_text = 64u;
    o_sym  = o_text + clen;
    o_str  = o_sym + 48u;
    o_sst  = o_str + stn;
    o_inf  = (o_sst + sstn + 3u) & ~3u;
    o_sh   = (o_inf + 12u + 7u) & ~7u;
    total  = o_sh + TH_CNSECT * 64u;

    if (total > max) return 0u;
    memset(buf, 0, total);

    buf[0] = 0x7F; buf[1] = 'E'; buf[2] = 'L'; buf[3] = 'F';
    buf[4] = 2;
    buf[5] = 1;
    buf[6] = 1;
    buf[7] = 64;
    buf[8] = 2;
    wr16(buf + 16, 2);
    wr16(buf + 18, 190);
    wr32(buf + 20, 1);
    wr64(buf + 40, o_sh);
    wr16(buf + 52, 64);
    wr16(buf + 58, 64);
    wr16(buf + 60, (uint16_t)TH_CNSECT);
    wr16(buf + 62, 6);

    if (clen != 0u && code != NULL) memcpy(buf + o_text, code, clen);

    wr32(buf + o_sym + 24 + 0, kname);
    buf[o_sym + 24 + 4] = 0x12;
    buf[o_sym + 24 + 5] = 0x10;
    wr16(buf + o_sym + 24 + 6, 1);
    wr64(buf + o_sym + 24 + 16, clen);

    memcpy(buf + o_str, st, stn);
    memcpy(buf + o_sst, sst, sstn);

    buf[o_inf]      = 4u;
    buf[o_inf + 1u] = 0x12u;
    wr16(buf + o_inf + 2, 8);
    wr32(buf + o_inf + 4, 1);
    wr32(buf + o_inf + 8, lmem);

    sh = buf + o_sh;
    wrsh(sh + 0 * 64, 0,      0, 0,      0,    0, 0);
    wrsh(sh + 1 * 64, n_text, 1, o_text, clen, 0, 0);
    wrsh(sh + 2 * 64, n_con,  8, 0,      cb0,  0, 0);
    wrsh(sh + 3 * 64, n_shr,  8, 0,      smem, 0, 0);
    wrsh(sh + 4 * 64, n_sym,  2, o_sym,  48u,  5, 24u);
    wrsh(sh + 5 * 64, n_str,  3, o_str,  stn,  0, 0);
    wrsh(sh + 6 * 64, n_ssh,  3, o_sst,  sstn, 0, 0);
    wrsh(sh + 7 * 64, n_inf,  1, o_inf,  12u,  0, 0);

    return total;
}

/* ---- A cubin whose kernel calls a function ---- */

#define TH_C2SECT  13u
#define TH_C2SYM    5u

static void c2sym(uint8_t *p, uint32_t name, uint16_t sect, uint64_t val,
                  uint64_t size, uint8_t oth)
{
    memset(p, 0, 24);
    wr32(p + 0, name);
    p[4] = 0x12;
    p[5] = oth;
    wr16(p + 6, sect);
    wr64(p + 8, val);
    wr64(p + 16, size);
}

static void c2rel(uint8_t *p, const th_rel_t *r, uint32_t n)
{
    for (uint32_t k = 0; k < n; k++) {
        wr64(p + k * 24 + 0, r[k].off);
        wr64(p + k * 24 + 8, ((uint64_t)r[k].sym << 32) | r[k].type);
        wr64(p + k * 24 + 16, (uint64_t)r[k].add);
    }
}

uint32_t
th_cub2(uint8_t *buf, uint32_t max, const th_cub2_t *d)
{
    char     sst[640], st[192], bn[16];
    uint32_t sstn = 1u, stn = 1u;
    uint32_t nm[12], knm, fnm, unm, gnm;
    uint32_t o_text, o_ftxt, o_sym, o_str, o_sst, o_inf, o_rel, o_bnk, o_brl;
    uint32_t o_glb, o_sh, total;
    uint8_t *sh;

    if (d == NULL || d->kn == NULL || d->fnm == NULL) return 0u;
    if (strlen(d->kn) > 48u || strlen(d->fnm) > 48u) return 0u;
    if (d->unm != NULL && strlen(d->unm) > 48u) return 0u;
    if (d->blen != 0u && d->bank == NULL) return 0u;
    if (d->glen != 0u && d->glb == NULL) return 0u;

    snprintf(bn, sizeof bn, "%u", d->bnum);
    sst[0] = '\0';
    st[0]  = '\0';
    nm[0] = stradd(sst, &sstn, ".text.", d->kn);
    nm[1] = stradd(sst, &sstn, ".nv.constant0.", d->kn);
    nm[2] = stradd(sst, &sstn, ".nv.shared.", d->kn);
    nm[3] = stradd(sst, &sstn, ".symtab", NULL);
    nm[4] = stradd(sst, &sstn, ".strtab", NULL);
    nm[5] = stradd(sst, &sstn, ".shstrtab", NULL);
    nm[6] = stradd(sst, &sstn, ".nv.info", NULL);
    nm[7] = stradd(sst, &sstn, ".text.", d->fnm);
    nm[8] = stradd(sst, &sstn, ".rela.text.", d->kn);
    nm[9]  = stradd(sst, &sstn, ".nv.constant", bn);
    nm[10] = stradd(sst, &sstn, ".rela.nv.constant", bn);
    nm[11] = stradd(sst, &sstn, ".nv.global", NULL);
    knm   = stradd(st, &stn, d->kn, NULL);
    fnm   = stradd(st, &stn, d->fnm, NULL);
    unm   = stradd(st, &stn, d->unm != NULL ? d->unm : "", NULL);
    gnm   = stradd(st, &stn, "gvar", NULL);

    o_text = 64u;
    o_ftxt = o_text + d->clen;
    o_sym  = o_ftxt + d->flen;
    o_str  = o_sym + TH_C2SYM * 24u;
    o_sst  = o_str + stn;
    o_inf  = (o_sst + sstn + 3u) & ~3u;
    o_rel  = (o_inf + 12u + 7u) & ~7u;
    o_bnk  = (o_rel + d->nrel * 24u + 7u) & ~7u;
    o_brl  = (o_bnk + d->blen + 7u) & ~7u;
    o_glb  = (o_brl + d->nbrel * 24u + 7u) & ~7u;
    o_sh   = (o_glb + d->glen + 7u) & ~7u;
    total  = o_sh + TH_C2SECT * 64u;

    if (total > max) return 0u;
    memset(buf, 0, total);

    buf[0] = 0x7F; buf[1] = 'E'; buf[2] = 'L'; buf[3] = 'F';
    buf[4] = 2; buf[5] = 1; buf[6] = 1; buf[7] = 64; buf[8] = 2;
    wr16(buf + 16, 2);
    wr16(buf + 18, 190);
    wr32(buf + 20, 1);
    wr64(buf + 40, o_sh);
    wr16(buf + 52, 64);
    wr16(buf + 58, 64);
    wr16(buf + 60, (uint16_t)TH_C2SECT);
    wr16(buf + 62, 6);

    if (d->clen != 0u && d->code != NULL)
        memcpy(buf + o_text, d->code, d->clen);
    if (d->flen != 0u && d->fcode != NULL)
        memcpy(buf + o_ftxt, d->fcode, d->flen);

    c2sym(buf + o_sym + 24, knm, 1u, 0u, d->clen, 0x10u);
    c2sym(buf + o_sym + 48, fnm, 8u, 0u, d->flen, 0x00u);
    c2sym(buf + o_sym + 72, unm, 0u, 0u, 0u, 0x00u);
    c2sym(buf + o_sym + 96, gnm, 12u, d->gval, d->glen, 0x00u);
    c2rel(buf + o_rel, d->rel, d->nrel);
    if (d->blen != 0u) memcpy(buf + o_bnk, d->bank, d->blen);
    if (d->brel != NULL) c2rel(buf + o_brl, d->brel, d->nbrel);
    if (d->glen != 0u) memcpy(buf + o_glb, d->glb, d->glen);

    memcpy(buf + o_str, st, stn);
    memcpy(buf + o_sst, sst, sstn);

    buf[o_inf]      = 4u;
    buf[o_inf + 1u] = 0x12u;
    wr16(buf + o_inf + 2, 8);
    wr32(buf + o_inf + 4, 1);

    sh = buf + o_sh;
    wrsh(sh + 0 * 64, 0,     0, 0,      0,       0, 0);
    wrsh(sh + 1 * 64, nm[0], 1, o_text, d->clen, 0, 0);
    wrsh(sh + 2 * 64, nm[1], 8, 0,      d->cb0,  0, 0);
    wrsh(sh + 3 * 64, nm[2], 8, 0,      0,       0, 0);
    wrsh(sh + 4 * 64, nm[3], 2, o_sym,  TH_C2SYM * 24u, 5, 24u);
    wrsh(sh + 5 * 64, nm[4], 3, o_str,  stn,     0, 0);
    wrsh(sh + 6 * 64, nm[5], 3, o_sst,  sstn,    0, 0);
    wrsh(sh + 7 * 64, nm[6], 1, o_inf,  12u,     0, 0);
    wrsh(sh + 8 * 64, nm[7], 1, o_ftxt, d->flen, 0, 0);
    wrsh(sh + 9 * 64, nm[8], 4, o_rel, d->nrel * 24u, 4, 24u);
    wr32(sh + 9 * 64 + 44, 1u);
    wrsh(sh + 10 * 64, nm[9],  1, o_bnk, d->blen, 0, 0);
    wrsh(sh + 11 * 64, nm[10], 4, o_brl, d->nbrel * 24u, 4, 24u);
    wr32(sh + 11 * 64 + 44, 10u);
    wrsh(sh + 12 * 64, nm[11], 1, o_glb, d->glen, 0, 0);

    return total;
}

/* ---- Isolation ---- */


#ifdef _WIN32

int
th_spawn(const char *exe, const char *name)
{
    STARTUPINFOA        si;
    PROCESS_INFORMATION pi;
    char                cmd[512];
    DWORD               code = 0;

    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    memset(&pi, 0, sizeof pi);

    (void)snprintf(cmd, sizeof cmd, "\"%s\" --inproc --test %s", exe, name);

    if (!CreateProcessA(NULL, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi))
        return TH_CRASH;

    if (WaitForSingleObject(pi.hProcess, TH_TMOUT) == WAIT_TIMEOUT) {
        (void)TerminateProcess(pi.hProcess, 1);
        (void)WaitForSingleObject(pi.hProcess, INFINITE);
        (void)CloseHandle(pi.hThread);
        (void)CloseHandle(pi.hProcess);
        return TH_HUNG;
    }

    (void)GetExitCodeProcess(pi.hProcess, &code);
    (void)CloseHandle(pi.hThread);
    (void)CloseHandle(pi.hProcess);

    if (code >= 0x80000000u) return TH_CRASH;
    return (int)code;
}

#else

int
th_spawn(const char *exe, const char *name)
{
    pid_t pid = fork();
    int   st  = 0;
    int   ms  = 0;

    if (pid < 0)  return TH_CRASH;
    if (pid == 0) {
        execl(exe, exe, "--inproc", "--test", name, (char *)NULL);
        _exit(127);
    }

    for (;;) {
        pid_t r = waitpid(pid, &st, WNOHANG);
        if (r == pid) break;
        if (r < 0)    return TH_CRASH;
        if (ms >= TH_TMOUT) {
            (void)kill(pid, SIGKILL);
            (void)waitpid(pid, &st, 0);
            return TH_HUNG;
        }
        {
            struct timespec ts = { 0, 2 * 1000 * 1000 };
            (void)nanosleep(&ts, NULL);
            ms += 2;
        }
    }

    if (WIFSIGNALED(st)) return TH_CRASH;
    if (!WIFEXITED(st))  return TH_CRASH;
    return WEXITSTATUS(st);
}

#endif

/* ---- The device set a test presents ---- */

void th_dset(const char *set)
{
    static char e[64];

    (void)snprintf(e, sizeof e, "LT_LAENE=%s", set);
    (void)putenv(e);
    (void)lt_cfini();
}
