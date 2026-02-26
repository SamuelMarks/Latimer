/*
 * lt_ent.c — the register behind every entry point the two shims export.
 *
 * A call is counted where it arrives, and a name with nothing behind it
 * refuses by name instead of being absent from the export table.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_ent.h"
#include "lt_dev.h"
#include "lt_dvat.h"
#include "lt_hsa.h"
#include "lt_cbl.h"
#include "lt_why.h"
#include <string.h>
#include <stdlib.h>
#include <assert.h>

/* ---- The table ---- */

#define E_NM(nm)  #nm,
#define E_CU(nm)  LT_A_CU,
#define E_HS(nm)  LT_A_HSA,
#define E_CB(nm)  LT_A_CBL,
#define E_CR(nm)  LT_A_CRT,
#define E_LV(nm)  LT_E_LIVE,
#define E_ST(nm)  LT_E_STUB,

static const char *const NM[LT_ENT_N] = {
    LT_CUL(E_NM) LT_CUR(E_NM) LT_HSL(E_NM) LT_HSR(E_NM)
    LT_HSRV(E_NM) LT_HSR6(E_NM) LT_HSR3(E_NM) LT_HSRS(E_NM)
    LT_CBL(E_NM) LT_CBR(E_NM)
    LT_CRL(E_NM) LT_CRR(E_NM) LT_CRS(E_NM) LT_CRV(E_NM) LT_CRP(E_NM)
};

static const uint8_t API[LT_ENT_N] = {
    LT_CUL(E_CU) LT_CUR(E_CU) LT_HSL(E_HS) LT_HSR(E_HS)
    LT_HSRV(E_HS) LT_HSR6(E_HS) LT_HSR3(E_HS) LT_HSRS(E_HS)
    LT_CBL(E_CB) LT_CBR(E_CB)
    LT_CRL(E_CR) LT_CRR(E_CR) LT_CRS(E_CR) LT_CRV(E_CR) LT_CRP(E_CR)
};

static const uint8_t STA[LT_ENT_N] = {
    LT_CUL(E_LV) LT_CUR(E_ST) LT_HSL(E_LV) LT_HSR(E_ST)
    LT_HSRV(E_ST) LT_HSR6(E_ST) LT_HSR3(E_ST) LT_HSRS(E_ST)
    LT_CBL(E_LV) LT_CBR(E_ST)
    LT_CRL(E_LV) LT_CRR(E_ST) LT_CRS(E_ST) LT_CRV(E_ST) LT_CRP(E_ST)
};

static uint32_t CALL[LT_ENT_N];
static uint32_t REFU[LT_ENT_N];
static uint32_t WANT[LT_ENT_N];
static uint8_t  SEEN[LT_ENT_N];
static uint32_t UNKN;

#define ENT_N ((uint32_t)LT_ENT_N)

/* ---- Attestation ---- */

#define A_ENV  "LT_ATTEST"
#define A_HNAM 96u
static uint8_t  ATRY;
static uint8_t  ASAW[LT_ENT_N];
static char     AHST[A_HNAM];

static void ahost(void)
{
    const char *nm = lt_hnam();

    assert(nm != NULL);
    assert(A_HNAM > 1u);

    if (strncmp(AHST, nm, A_HNAM - 1u) == 0) return;
    (void)snprintf(AHST, sizeof AHST, "%s", nm);
    lt_dvsay("host", nm);
}

static void aopen(void)
{
    const char *path = getenv(A_ENV);
    uint32_t    live = 0u;
    char        ents[32];
    FILE       *f;

    assert(ATRY == 0u);
    assert(ENT_N > 0u);

    ATRY = 1u;
    if (path == NULL || path[0] == '\0') return;
    f = fopen(path, "a");
    if (f == NULL) return;
    if (lt_dvatt(f) != 0) { (void)fclose(f); return; }
    for (uint32_t i = 0; i < ENT_N; i++)
        if (STA[i] == LT_E_LIVE) live++;
    (void)snprintf(ents, sizeof ents, "%u %u", ENT_N, live);
    ahost();
    lt_dvsay("ents", ents);
}

static void asayn(const char *tag, const char *nm)
{
    assert(tag != NULL);
    assert(nm != NULL);

    if (ATRY == 0u) aopen();
    ahost();
    lt_dvsay(tag, nm);
}

static void asay(const char *tag, uint32_t id)
{
    assert(tag != NULL);
    assert(id < ENT_N);

    asayn(tag, NM[id]);
}

/* ---- Counting ---- */

void
lt_ezro(void)
{
    assert(NM[0] != NULL);
    assert(ENT_N > 0u);

    memset(CALL, 0, sizeof CALL);
    memset(REFU, 0, sizeof REFU);
    memset(WANT, 0, sizeof WANT);
    UNKN = 0u;
}

void
lt_erec(uint32_t id)
{
    assert(id < ENT_N);
    assert(NM[id % ENT_N] != NULL);

    if (id >= ENT_N) return;
    if (CALL[id] != UINT32_MAX) CALL[id]++;
    if (ASAW[id] == 0u) { ASAW[id] = 1u; asay("call", id); }
}

void
lt_eask(uint32_t id)
{
    assert(id < ENT_N);
    assert(ENT_N > 0u);

    if (id >= ENT_N) return;
    if (WANT[id] != UINT32_MAX) WANT[id]++;
}

void
lt_eukn(const char *nm)
{
    assert(nm != NULL);
    assert(ENT_N > 0u);

    if (nm == NULL || nm[0] == '\0') return;
    if (UNKN != UINT32_MAX) UNKN++;
    asayn("hole", nm);
    (void)LT_W1(LT_W_NOENTRY, LT_EHOLE, nm);
}

void
lt_ecar(uint32_t sass, const char *nm)
{
    assert(nm != NULL);
    assert(ENT_N > 0u);

    if (nm == NULL || nm[0] == '\0') return;
    asayn(sass != 0u ? "sass" : "ptx", nm);
}

void
lt_erj0(uint32_t id)
{
    assert(id < ENT_N);
    assert(ENT_N > 0u);

    if (id >= ENT_N) return;
    if (REFU[id] != UINT32_MAX) REFU[id]++;
    asay("hole", id);
    (void)LT_W1(LT_W_NOENTRY, LT_EHOLE, NM[id]);
}

int
lt_erej(uint32_t id)
{
    assert(id < ENT_N);
    assert(ENT_N > 0u);

    lt_erj0(id);
    return CUDA_ERROR_NOT_SUPPORTED;
}

/* ---- Reading it back ---- */

uint32_t
lt_en(void)
{
    assert(ENT_N > 0u);
    assert(NM[0] != NULL);

    return ENT_N;
}

const char *
lt_enm(uint32_t id)
{
    assert(id < ENT_N);
    assert(ENT_N > 0u);

    return (id < ENT_N) ? NM[id] : NULL;
}

uint32_t
lt_ecnt(uint32_t id)
{
    assert(id < ENT_N);
    assert(ENT_N > 0u);

    return (id < ENT_N) ? CALL[id] : 0u;
}

uint32_t
lt_eref(uint32_t id)
{
    assert(id < ENT_N);
    assert(ENT_N > 0u);

    return (id < ENT_N) ? REFU[id] : 0u;
}

uint32_t
lt_ewnt(uint32_t id)
{
    assert(id < ENT_N);
    assert(ENT_N > 0u);

    return (id < ENT_N) ? WANT[id] : 0u;
}

uint32_t
lt_esta(uint32_t id)
{
    assert(id < ENT_N);
    assert(ENT_N > 0u);

    return (id < ENT_N) ? STA[id] : LT_E_STUB;
}

uint32_t
lt_eapi(uint32_t id)
{
    assert(id < ENT_N);
    assert(ENT_N > 0u);

    return (id < ENT_N) ? API[id] : LT_A_CU;
}

int
lt_efnd(const char *name)
{
    assert(name != NULL);
    assert(ENT_N > 0u);

    if (name == NULL) return -1;
    for (uint32_t i = 0; i < ENT_N; i++)
        if (strcmp(NM[i], name) == 0) return (int)i;
    return -1;
}

/* ---- Where the entry point sits ---- */

#define E_CUD(nm)  CUresult nm(void);
#define E_HSD(nm)  hsa_status_t nm(void);
#define E_HVD(nm)  void nm(void);
#define E_H6D(nm)  uint64_t nm(void);
#define E_H3D(nm)  uint32_t nm(void);
#define E_HGD(nm)  hsa_signal_value_t nm(void);
#define E_CBD(nm)  cublasStatus_t nm(void);
#define E_CRD(nm)  int nm(void);
#define E_CSD(nm)  const char *nm(void);
#define E_CVD(nm)  void nm(void);
#define E_CPD(nm)  void *nm(void);

LT_CUR(E_CUD)
LT_HSR(E_HSD)
LT_HSRV(E_HVD)
LT_HSR6(E_H6D)
LT_HSR3(E_H3D)
LT_HSRS(E_HGD)
LT_CBR(E_CBD)
LT_CRR(E_CRD)
LT_CRS(E_CSD)
LT_CRV(E_CVD)
LT_CRP(E_CPD)

#define E_AD(nm)  (lt_cufn_t)nm,

static const lt_cufn_t CUAD[] = { LT_CUL(E_AD) LT_CUR(E_AD) };

#define CUAD_N ((uint32_t)(sizeof CUAD / sizeof CUAD[0]))

int
lt_eadr(uint32_t id, void **out)
{
    assert(out != NULL);
    assert(sizeof CUAD[0] == sizeof(void *));

    if (out == NULL) return -1;
    *out = NULL;
    if (id >= CUAD_N || API[id] != LT_A_CU) return -1;
    memcpy(out, &CUAD[id], sizeof *out);
    return 0;
}

/* ---- Report ---- */

static const char *apinm(uint32_t id)
{
    assert(id < ENT_N);
    assert(ENT_N > 0u);

    if (API[id] == LT_A_CU)  return "cu";
    if (API[id] == LT_A_HSA) return "hsa";
    if (API[id] == LT_A_CBL) return "cbl";
    return "crt";
}

static uint32_t pick(void)
{
    uint32_t best = 0u, at = ENT_N;

    assert(ENT_N > 0u);
    assert(SEEN[0] <= 1u);

    for (uint32_t i = 0; i < ENT_N; i++) {
        if (SEEN[i] != 0u || CALL[i] + WANT[i] == 0u) continue;
        if (CALL[i] + WANT[i] > best) { best = CALL[i] + WANT[i]; at = i; }
    }
    return at;
}

static void tally(uint32_t *live, uint32_t *hit, uint32_t *ref)
{
    assert(live != NULL && hit != NULL && ref != NULL);
    assert(ENT_N > 0u);

    *live = 0u; *hit = 0u; *ref = 0u;
    for (uint32_t i = 0; i < ENT_N; i++) {
        if (STA[i] == LT_E_LIVE) (*live)++;
        if (CALL[i] != 0u || WANT[i] != 0u) (*hit)++;
        if (REFU[i] != 0u)       (*ref)++;
    }
}

void
lt_edmp(FILE *f)
{
    uint32_t live, hit, ref;

    assert(f != NULL);
    assert(ENT_N > 0u);

    if (f == NULL) return;
    tally(&live, &hit, &ref);
    fprintf(f, "\nent: %u entry points, %u real, %u refuse by name\n",
            ENT_N, live, ENT_N - live);
    fprintf(f, "ent: cut from %s and %s\n", LT_ENT_DRV, LT_ENT_CRT);
    fprintf(f, "ent: %u touched, %u of them refused\n", hit, ref);
    if (hit == 0u) { fprintf(f, "ent: nothing called\n"); return; }

    memset(SEEN, 0, sizeof SEEN);
    fprintf(f, "\n%6s  %6s  %7s  %-3s %s\n", "calls", "asked", "refused",
            "api", "name");
    for (uint32_t k = 0; k < ENT_N; k++) {
        uint32_t at = pick();

        if (at >= ENT_N) break;
        SEEN[at] = 1u;
        fprintf(f, "%6u  %6u  %7u  %-3s %s\n", CALL[at], WANT[at], REFU[at],
                apinm(at), NM[at]);
    }
}

int
lt_esav(const char *path)
{
    FILE *f;

    assert(path != NULL);
    assert(ENT_N > 0u);

    if (path == NULL) return -1;
    f = fopen(path, "w");
    if (f == NULL) return -1;
    lt_edmp(f);
    fclose(f);
    return 0;
}

/* ---- Names with nothing behind them ---- */

#define E_CUS(nm) \
    CUresult nm(void) { lt_erec(LT_I_##nm); return lt_erej(LT_I_##nm); }

#define E_HSS(nm) \
    hsa_status_t nm(void) \
    { lt_erec(LT_I_##nm); lt_erj0(LT_I_##nm); return HSA_STATUS_ERROR; }

#define E_HSV(nm) \
    void nm(void) { lt_erec(LT_I_##nm); lt_erj0(LT_I_##nm); }

#define E_HS6(nm) \
    uint64_t nm(void) \
    { lt_erec(LT_I_##nm); lt_erj0(LT_I_##nm); return 0u; }

#define E_HS3(nm) \
    uint32_t nm(void) \
    { lt_erec(LT_I_##nm); lt_erj0(LT_I_##nm); return 0u; }

#define E_HSG(nm) \
    hsa_signal_value_t nm(void) \
    { lt_erec(LT_I_##nm); lt_erj0(LT_I_##nm); return 0; }

#define E_CBS(nm) \
    cublasStatus_t nm(void) \
    { lt_erec(LT_I_##nm); lt_cbrj(LT_I_##nm); \
      return CUBLAS_STATUS_NOT_SUPPORTED; }

#define CRT_NOSUP  801

static const char CRTNO[] = "latimer: no cudart entry point";

#define E_CRS(nm) \
    int nm(void) { lt_erec(LT_I_##nm); lt_erj0(LT_I_##nm); \
                   return CRT_NOSUP; }

#define E_CSS(nm) \
    const char *nm(void) \
    { lt_erec(LT_I_##nm); lt_erj0(LT_I_##nm); return CRTNO; }

#define E_CVS(nm) \
    void nm(void) { lt_erec(LT_I_##nm); lt_erj0(LT_I_##nm); }

#define E_CPS(nm) \
    void *nm(void) \
    { lt_erec(LT_I_##nm); lt_erj0(LT_I_##nm); return NULL; }

LT_CUR(E_CUS)
LT_HSR(E_HSS)
LT_HSRV(E_HSV)
LT_HSR6(E_HS6)
LT_HSR3(E_HS3)
LT_HSRS(E_HSG)
LT_CBR(E_CBS)
LT_CRR(E_CRS)
LT_CRS(E_CSS)
LT_CRV(E_CVS)
LT_CRP(E_CPS)
