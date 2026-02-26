/*
 * ltbench.c — how long Latimer takes, and how much that figure moves.
 *
 * Every number here is a median of a stated number of repeats with the
 * interquartile range beside it, and the run compares itself against
 * itself so the spread it reports is this machine's and not a stored one.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_bclk.h"
#include "lt_bsta.h"
#include "lt_bwrk.h"
#include "lt_bexe.h"
#include "lt_bgrp.h"
#include "lt_bgpu.h"
#include "lt_bhst.h"
#include "lt_xlat.h"
#include "lt_sass.h"
#include "lt_gcn.h"
#include "lt_ptx.h"
#include "lt_why.h"
#include "lt_cfg.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

/* ---- Ceilings ---- */

#define BN_QTY   192u
#define BN_NM    176u
#define BN_KERN  256u
#define BN_LINE  512u
#define BN_ARGS  8u
#define BN_FLOOR 2.0e7
#define BN_MAXB  262144u
#define BN_LANES 64u
#define BN_REPS  9u
#define BN_MIN   10.0
#define BN_GLST  "obj/bgpu.lst"
#define BN_GXLST "obj/bgpux.lst"
#define BN_GFIRE 4u

/* ---- What was measured, by name, in two arms ---- */

typedef struct {
    char      nm[BN_NM];
    lt_bsmp_t s[2];
} lt_bq2_t;

static lt_bq2_t Q[BN_QTY];
static uint32_t NQ;

static uint32_t REPS = BN_REPS;
static uint32_t LANES = BN_LANES;
static uint32_t BLOCKS = 1u;
static uint32_t THIN, BADCLK;
static const char *LST = "obj/bench.lst";
static const char *ELST = "obj/bexec.lst";
static const char *SELF = "ltbench";

/* ---- Filing a value under a name ---- */

static lt_bq2_t *slot(const char *nm)
{
    assert(nm != NULL);
    assert(NQ <= BN_QTY);

    for (uint32_t i = 0; i < NQ; i++)
        if (strcmp(Q[i].nm, nm) == 0) return &Q[i];
    if (NQ >= BN_QTY) return NULL;
    (void)snprintf(Q[NQ].nm, sizeof Q[NQ].nm, "%s", nm);
    lt_bsclr(&Q[NQ].s[0]);
    lt_bsclr(&Q[NQ].s[1]);
    return &Q[NQ++];
}

static void file1(const char *nm, uint32_t arm, double v)
{
    lt_bq2_t *q = slot(nm);

    assert(nm != NULL);
    assert(arm < 2u);

    if (q == NULL) return;
    (void)lt_bsadd(&q->s[arm], v);
}

/* ---- The child that runs one kernel, so a fault costs a kernel ---- */

static int child(const char *path, const char *name, uint32_t reps,
                 const char *out)
{
    double ns = 0.0;
    FILE  *h;

    assert(path != NULL && name != NULL);
    assert(out != NULL);

    if (lt_bcini() != LT_OK)                  return 3;
    if (lt_beopn(path) != LT_OK)              return 4;
    if (lt_beini(name, LANES, BLOCKS) != LT_OK) return 5;
    if (reps == 0u) {
        reps = 1u;
        for (uint32_t k = 0; k < 24u; k++) {
            if (lt_berun(reps, &ns) != LT_OK) return 6;
            if (ns >= BN_FLOOR || reps >= BN_MAXB) break;
            reps *= 2u;
        }
    }
    if (lt_berun(reps, &ns) != LT_OK) return 6;
    if (ns < BN_FLOOR / 4.0) return 9;
    h = fopen(out, "w");
    if (h == NULL) return 7;
    (void)fprintf(h, "%u %.3f %016llx %u\n", reps, ns,
                  (unsigned long long)lt_bedig(), lt_belen());
    (void)fclose(h);
    return 0;
}

/* ---- Starting one ---- */

static char  AVB[BN_ARGS][BN_LINE];
static char *AV[BN_ARGS + 1u];
static char  CMD[BN_ARGS * (BN_LINE + 8u)];
static char  ONE[BN_LINE + 8u];

static void put(uint32_t k, const char *s)
{
    assert(k < BN_ARGS);
    assert(s != NULL);

    (void)snprintf(AVB[k], BN_LINE, "%s", s);
    AV[k] = AVB[k];
}

#ifdef _WIN32
static int kid(void)
{
    STARTUPINFOA        si;
    PROCESS_INFORMATION pi;
    DWORD               st = 0u;

    assert(AV[0] != NULL);
    assert(sizeof CMD > BN_LINE);

    CMD[0] = '\0';
    for (uint32_t k = 0; AV[k] != NULL && k < BN_ARGS; k++) {
        (void)snprintf(ONE, sizeof ONE, "%s\"%s\"", k != 0u ? " " : "", AV[k]);
        (void)strncat(CMD, ONE, sizeof CMD - strlen(CMD) - 1u);
    }
    memset(&si, 0, sizeof si);
    si.cb = (DWORD)sizeof si;
    memset(&pi, 0, sizeof pi);
    if (CreateProcessA(AV[0], CMD, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)
        == 0)
        return -1;
    (void)WaitForSingleObject(pi.hProcess, INFINITE);
    (void)GetExitCodeProcess(pi.hProcess, &st);
    (void)CloseHandle(pi.hThread);
    (void)CloseHandle(pi.hProcess);
    return (st >= 0x80000000u) ? -1 : (int)st;
}
#else
static int kid(void)
{
    pid_t p;
    int   st = 0;

    assert(AV[0] != NULL);
    assert(sizeof CMD > BN_LINE);

    p = fork();
    if (p < 0) return -1;
    if (p == 0) { (void)execv(AV[0], AV); _exit(127); }
    (void)waitpid(p, &st, 0);
    if (WIFSIGNALED(st)) return -1;
    return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}
#endif

/* ---- One kernel, once ---- */

static const char *TMP = "obj/bench/one.txt";

static int run1(const char *path, const char *name, uint32_t *reps,
                double *ns, uint64_t *dig)
{
    char     nb[32];
    FILE    *h;
    uint32_t got = 0u;
    uint32_t len = 0u;
    unsigned long long d = 0ull;
    int      rc;

    assert(path != NULL && name != NULL);
    assert(reps != NULL && ns != NULL && dig != NULL);

    (void)snprintf(nb, sizeof nb, "%u", *reps);
    put(0u, SELF); put(1u, "--one"); put(2u, path); put(3u, name);
    put(4u, nb);   put(5u, TMP);     AV[6] = NULL;
    (void)remove(TMP);
    rc = kid();
    if (rc != 0) return rc < 0 ? -1 : rc;
    h = fopen(TMP, "r");
    if (h == NULL) return -1;
    rc = fscanf(h, "%u %lf %llx %u", &got, ns, &d, &len);
    (void)fclose(h);
    if (rc != 4 || got == 0u) return -1;
    *reps = got;
    *dig  = (uint64_t)d;
    return 0;
}

/* ---- Which kernels the execution suite has ---- */

typedef struct {
    char     path[BN_LINE];
    char     name[BN_NM];
    uint32_t reps;
    uint64_t dig;
    int      ok;
    int      why;
} lt_bek_t;

static lt_bek_t EK[BN_KERN];
static uint32_t NEK, NEBAD;

static const char *ewhy(int w)
{
    assert(w != 0);
    assert(NEK <= BN_KERN);

    switch (w) {
    case 3:  return "the child found no clock";
    case 4:  return "the container would not open";
    case 5:  return "the front end or the host refused it";
    case 6:  return "the run refused";
    case 7:  return "the child could not write its record";
    case 8:  return "two runs of it wrote different bytes";
    case 9:  return "no repeat count got it clear of the clock's grain";
    default: break;
    }
    return "the child did not come back";
}

static void addk(const char *path, const char *name)
{
    assert(path != NULL && name != NULL);
    assert(NEK <= BN_KERN);

    if (NEK >= BN_KERN) return;
    (void)snprintf(EK[NEK].path, sizeof EK[NEK].path, "%s", path);
    (void)snprintf(EK[NEK].name, sizeof EK[NEK].name, "%s", name);
    EK[NEK].ok = 1;
    NEK++;
}

static void elist(void)
{
    FILE *h = fopen(ELST, "r");
    char  ln[BN_LINE];

    assert(ELST != NULL);
    assert(NEK == 0u);

    if (h == NULL) return;
    while (NEK < BN_KERN && fgets(ln, (int)sizeof ln, h) != NULL) {
        size_t k = strcspn(ln, "\r\n");

        ln[k] = '\0';
        if (k == 0u || lt_beopn(ln) != LT_OK) continue;
        for (uint32_t i = 0; i < lt_benk() && NEK < BN_KERN; i++) {
            const char *s = lt_benm(i);

            if (s != NULL && s[0] != '\0') addk(ln, s);
        }
    }
    (void)fclose(h);
}

static void ecal(void)
{
    assert(NEK <= BN_KERN);
    assert(LANES != 0u);

    for (uint32_t i = 0; i < NEK; i++) {
        double   ns = 0.0;
        uint64_t d  = 0ull;
        int      rc;

        EK[i].reps = 0u;
        rc = run1(EK[i].path, EK[i].name, &EK[i].reps, &ns, &d);
        if (rc != 0) { EK[i].ok = 0; EK[i].why = rc; NEBAD++; continue; }
        EK[i].dig = d;
    }
}

/* ---- One kernel is named by the file it is in as well ---- */

static const char *base(const char *p)
{
    const char *s = p;

    assert(p != NULL);
    assert(NEK <= BN_KERN);

    for (uint32_t k = 0; k < BN_LINE && p[k] != '\0'; k++)
        if (p[k] == '/' || p[k] == '\\') s = p + k + 1;
    return s;
}

/* ---- One round of each suite ---- */

static void eround(uint32_t arm)
{
    char nm[BN_NM];

    assert(arm < 2u);
    assert(LANES != 0u);

    for (uint32_t i = 0; i < NEK; i++) {
        double   ns = 0.0;
        uint64_t d  = 0ull;
        uint32_t b  = EK[i].reps;
        int      rc;

        if (EK[i].ok == 0) continue;
        rc = run1(EK[i].path, EK[i].name, &b, &ns, &d);
        if (rc == 0 && d != EK[i].dig) rc = 8;
        if (rc != 0) { EK[i].ok = 0; EK[i].why = rc; NEBAD++; continue; }
        (void)snprintf(nm, sizeof nm, "exec.%.40s %.80s", base(EK[i].path),
                       EK[i].name);
        file1(nm, arm, ns / (double)((uint64_t)b * BLOCKS * LANES));
    }
}

static uint64_t XDIG;

static lt_res_t xround(uint32_t arm)
{
    lt_brnd_t r;
    double    tot = 0.0;

    assert(arm < 2u);
    assert(NQ <= BN_QTY);

    if (lt_bwrun(&r) != LT_OK) return LT_EBAD;
    if (XDIG == 0ull) XDIG = r.dig;
    for (uint32_t i = 0; i < (uint32_t)LT_BQ_COUNT; i++) {
        char nm[BN_NM];

        (void)snprintf(nm, sizeof nm, "%s", lt_bqnm((lt_bq_t)i));
        file1(nm, arm, r.a[i].ns);
        tot += r.a[i].ns;
        THIN   += r.a[i].thin;
        BADCLK += r.a[i].bad;
    }
    tot -= r.a[LT_BQ_DSASS].ns + r.a[LT_BQ_DGCN].ns;
    file1("lower.sass", arm, r.a[LT_BQ_FSASS].ns - r.a[LT_BQ_DSASS].ns);
    file1("lower.gcn",  arm, r.a[LT_BQ_FGCN].ns  - r.a[LT_BQ_DGCN].ns);
    file1("total", arm, tot);
    file1("#kernels", arm, (double)r.nkern);
    file1("#refused", arm, (double)r.nref);
    file1("#emitted", arm, (double)r.nemit);
    file1("#files", arm, (double)r.nfile);
    return (r.dig == XDIG) ? LT_OK : LT_EBAD;
}

/* ---- Saying it ---- */

static const char *unit(double ns, char *b, size_t n)
{
    assert(b != NULL);
    assert(n >= 16u);

    if (ns >= 1.0e9)      (void)snprintf(b, n, "%9.3f s ", ns / 1.0e9);
    else if (ns >= 1.0e6) (void)snprintf(b, n, "%9.3f ms", ns / 1.0e6);
    else if (ns >= 1.0e3) (void)snprintf(b, n, "%9.3f us", ns / 1.0e3);
    else                  (void)snprintf(b, n, "%9.1f ns", ns);
    return b;
}

static lt_bq2_t *find(const char *nm)
{
    assert(nm != NULL);
    assert(NQ <= BN_QTY);

    for (uint32_t i = 0; i < NQ; i++)
        if (strcmp(Q[i].nm, nm) == 0) return &Q[i];
    return NULL;
}

static void merge(const lt_bq2_t *q, lt_bsmp_t *o)
{
    assert(q != NULL && o != NULL);
    assert(NQ <= BN_QTY);

    lt_bsclr(o);
    for (uint32_t a = 0; a < 2u; a++)
        for (uint32_t i = 0; i < q->s[a].n; i++) (void)lt_bsadd(o, q->s[a].v[i]);
}

static double one1(const char *nm)
{
    lt_bq2_t *q = find(nm);
    lt_bsmp_t m;
    double    v = 0.0;

    assert(nm != NULL);
    assert(NQ <= BN_QTY);

    if (q == NULL) return 0.0;
    merge(q, &m);
    if (m.n == 0u) return 0.0;
    return (lt_bmed(&m, &v) == LT_OK) ? v : m.v[0];
}

static uint32_t UNMEAS;

static void row2(const char *nm, const char *disp, double tot, int fine)
{
    lt_bq2_t *q = find(nm);
    lt_bsmp_t m;
    double    med = 0.0, iqr = 0.0;
    char      b1[32], b2[32];

    assert(nm != NULL && disp != NULL);
    assert(fine == 0 || fine == 1);

    if (q == NULL) return;
    merge(q, &m);
    if (lt_bmed(&m, &med) != LT_OK || lt_biqr(&m, &iqr) != LT_OK) {
        (void)printf("    %-34s  unmeasured, %u repeats and %u are needed\n",
                     disp, m.n, LT_MIN_BREP);
        UNMEAS++;
        return;
    }
    if (fine == 0 && med < BN_MIN * lt_bgrn()) {
        (void)LT_WHY(LT_W_CLKGRN, LT_EBAD, disp, 0u, (uint32_t)med,
                     (uint32_t)lt_bgrn());
        (void)printf("    %-34s  unmeasured, %s is inside the clock's own "
                     "grain\n", disp, unit(med, b1, sizeof b1));
        UNMEAS++;
        return;
    }
    (void)printf("    %-34s %s %s  %5.1f%%", disp,
                 unit(med, b1, sizeof b1), unit(iqr, b2, sizeof b2),
                 100.0 * iqr / med);
    if (tot > 0.0) (void)printf("  %5.1f%%", 100.0 * med / tot);
    (void)printf("\n");
}

static void row(const char *nm, double tot)
{
    assert(nm != NULL);
    assert(tot >= 0.0);

    row2(nm, nm, tot, 0);
}

/* ---- One arm against the other ---- */

static double WIDE, WORST;
static const char *WIDENM = "nothing";
static uint32_t MOVED;

static int vrow(const lt_bq2_t *q)
{
    lt_bsmp_t d;
    double    ma = 0.0, mb = 0.0, md = 0.0, qa = 0.0, qb = 0.0, wid, pc;
    uint32_t  n;
    int       sgn = 0;

    assert(q != NULL);
    assert(NQ <= BN_QTY);

    n = (q->s[0].n < q->s[1].n) ? q->s[0].n : q->s[1].n;
    lt_bsclr(&d);
    for (uint32_t i = 0; i < n; i++)
        (void)lt_bsadd(&d, q->s[1].v[i] - q->s[0].v[i]);
    if (lt_bmed(&q->s[0], &ma) != LT_OK || lt_biqr(&q->s[0], &qa) != LT_OK)
        return 0;
    if (lt_bmed(&q->s[1], &mb) != LT_OK || lt_biqr(&q->s[1], &qb) != LT_OK)
        return 0;
    if (lt_bmed(&d, &md) != LT_OK) return 0;
    if (lt_bstr(&d, &sgn) != LT_OK) return 0;
    if (ma <= 0.0 || mb <= 0.0) return 0;
    wid = (qa > qb) ? qa : qb;
    if ((md < 0.0 ? -md : md) < wid) sgn = 0;
    if ((md < 0.0 ? -md : md) < BN_MIN * lt_bgrn()) sgn = 0;
    pc = 100.0 * md / ma;
    if ((pc < 0.0 ? -pc : pc) > WORST) WORST = (pc < 0.0 ? -pc : pc);
    (void)printf("    %-40s %+7.2f%%   against %5.2f%%   %s\n", q->nm, pc,
                 100.0 * wid / ma,
                 (sgn == 0) ? "inside the noise"
                            : (sgn > 0 ? "B is slower" : "B is faster"));
    return sgn != 0;
}

static void spread(const lt_bq2_t *q)
{
    lt_bsmp_t m;
    double    med = 0.0, iqr = 0.0;

    assert(q != NULL);
    assert(NQ <= BN_QTY);

    merge(q, &m);
    if (lt_bmed(&m, &med) != LT_OK || lt_biqr(&m, &iqr) != LT_OK) return;
    if (med <= 0.0) return;
    if (100.0 * iqr / med > WIDE) { WIDE = 100.0 * iqr / med; WIDENM = q->nm; }
}

/* ---- The report ---- */

static void hdr(void)
{
    lt_bsmp_t m;

    assert(NQ <= BN_QTY);
    assert(LANES != 0u);

    lt_bsclr(&m);
    if (find("total") != NULL) merge(find("total"), &m);
    (void)printf("ltbench: %s, tick %.1f ns\n", lt_bsrc(), lt_bgrn());
    (void)printf("ltbench: %u rounds, %u to each arm\n", m.n, m.n / 2u);
    (void)printf("ltbench: %.0f files, %.0f kernels, %.0f refused, %.0f "
                 "emitted\n", one1("#files"), one1("#kernels"),
                 one1("#refused"), one1("#emitted"));
    if (BADCLK != 0u)
        (void)printf("ltbench: %u intervals were discarded, the clock went "
                     "backwards\n", BADCLK);
    if (THIN != 0u)
        (void)printf("ltbench: %u intervals were under ten ticks and carry "
                     "the grain with them\n", THIN);
}

static void phases(void)
{
    static const char *const P[] = { "load", "parse", "decode.sass",
        "decode.gcn", "lower.sass", "lower.gcn", "front.sass", "front.gcn",
        "front.ptx", "emit" };
    double tot = one1("total");
    char   b[32];

    assert(NQ <= BN_QTY);
    assert(tot >= 0.0);

    (void)printf("\n  translation, one pass over the corpus\n");
    (void)printf("    %-34s %11s %11s   %6s  %6s\n", "phase", "median",
                 "IQR", "IQR/med", "share");
    for (uint32_t i = 0; i < sizeof P / sizeof P[0]; i++) row(P[i], tot);
    row("total", tot);
    (void)printf("    %-34s %s   per kernel translated and emitted\n", "",
                 unit(one1("#kernels") > 0.0 ? tot / one1("#kernels") : 0.0,
                      b, sizeof b));
    (void)printf("\n    front is decode plus lowering, block discovery and "
                 "fixups, so lower is\n    the remainder rather than the "
                 "lowering rules alone. The register\n    allocator runs "
                 "inside the emitter's operand paths rather than as a\n"
                 "    pass, so it is inside emit and is reported unmeasured "
                 "on its own.\n");
}

static void execs(void)
{
    uint32_t shown = 0u;

    assert(NEK <= BN_KERN);
    assert(LANES != 0u);

    if (NEK == 0u) return;
    (void)printf("\n  execution, one lane at a time, %u lanes over %u block%s\n",
                 LANES, BLOCKS, BLOCKS == 1u ? "" : "s");
    (void)printf("    %-34s %11s %11s   %6s\n", "kernel", "ns/lane", "IQR",
                 "IQR/med");
    for (uint32_t i = 0; i < NQ; i++) {
        if (strncmp(Q[i].nm, "exec.", 5u) != 0) continue;
        row2(Q[i].nm, Q[i].nm + 5u, 0.0, 1);
        shown++;
    }
    for (uint32_t i = 0; i < NEK; i++) {
        if (EK[i].ok != 0) continue;
        (void)printf("    %-16s %-17s unmeasured, %s\n", base(EK[i].path),
                     EK[i].name, ewhy(EK[i].why));
        UNMEAS++;
    }
    if (shown == 0u) { (void)printf("    nothing ran\n"); return; }
    (void)printf("\n    each launch is repeated until it clears twenty "
                 "milliseconds, so these are\n    figures for a kernel whose "
                 "working set is already in L1 and whose\n    branches are "
                 "already predicted, and the repeat count is per kernel\n");
}

static void noise(int self)
{
    assert(NQ <= BN_QTY);
    assert(self == 0 || self == 1);

    (void)printf("\n  %s\n", self
        ? "this build against itself, the two arms alternating rounds"
        : "the reference build A against the candidate B, arms alternating");
    (void)printf("    %-40s %8s   %13s   %s\n", "quantity", "B - A",
                 "the spread", "verdict");
    for (uint32_t i = 0; i < NQ; i++) {
        if (Q[i].nm[0] == '#') continue;
        if (Q[i].s[0].n < LT_MIN_BREP || Q[i].s[1].n < LT_MIN_BREP) continue;
        spread(&Q[i]);
        MOVED += (uint32_t)vrow(&Q[i]);
    }
    (void)printf("\n    a difference is called a change only when it clears "
                 "the wider of the two\n    arms' interquartile ranges and "
                 "the middle eight tenths of the paired\n    differences all "
                 "have its sign\n");
    (void)printf("\n    the widest round-to-round spread was %.1f%% of its "
                 "own median, on %s\n", WIDE, WIDENM);
    (void)printf("    the largest arm-to-arm difference was %.2f%%\n", WORST);
    if (self && MOVED != 0u)
        (void)printf("    %u of them read as a change, and both arms are the "
                     "same build, so\n    this machine was too busy for the "
                     "run to be believed\n", MOVED);
    else if (self)
        (void)printf("    nothing read as a change, which is what the same "
                     "build twice should say,\n    so the two figures above "
                     "are this machine's noise floor\n");
}

static void report(int self)
{
    assert(NQ <= BN_QTY);
    assert(LANES != 0u);

    hdr();
    phases();
    execs();
    noise(self);
    if (UNMEAS != 0u)
        (void)printf("\n  %u figures were not measured and are named above "
                     "rather than guessed\n", UNMEAS);
}

/* ---- Records in and out, for comparing two builds ---- */

static void dump(uint32_t arm)
{
    assert(arm < 2u);
    assert(NQ <= BN_QTY);

    for (uint32_t i = 0; i < NQ; i++)
        for (uint32_t k = 0; k < Q[i].s[arm].n; k++)
            (void)printf("%c\t%s\t%.3f\n", arm != 0u ? 'B' : 'A', Q[i].nm,
                         Q[i].s[arm].v[k]);
}

static void suck1(FILE *h)
{
    char     ln[BN_LINE];
    uint32_t n = 0u;

    assert(h != NULL);
    assert(BN_NM == 176u);

    while (n++ < BN_QTY * LT_MAX_BREP * 4u
           && fgets(ln, (int)sizeof ln, h) != NULL) {
        char *a = strchr(ln, '\t');
        char *b = (a != NULL) ? strchr(a + 1, '\t') : NULL;

        if (a == NULL || b == NULL) continue;
        *a = '\0';
        *b = '\0';
        file1(a + 1, (ln[0] == 'B') ? 1u : 0u, strtod(b + 1, NULL));
    }
}

static void suck(void)
{
    assert(NQ == 0u);
    assert(BN_NM == 176u);

    suck1(stdin);
}


/* ---- The GPU arm ---- */

static const char *GTMP = "obj/bench/gpu.txt";
static uint32_t GNK, GNBAD;

static int grun1(const char *path, uint32_t k)
{
    char  nb[32], rb[32];
    FILE *h;
    int   rc;

    assert(path != NULL);
    assert(REPS >= LT_MIN_BREP);

    (void)snprintf(nb, sizeof nb, "%u", k);
    (void)snprintf(rb, sizeof rb, "%u", REPS);
    put(0u, SELF); put(1u, "--gone"); put(2u, path); put(3u, nb);
    put(4u, rb);   put(5u, GTMP);     AV[6] = NULL;
    (void)remove(GTMP);
    rc = kid();
    if (rc != 0) return rc < 0 ? -1 : rc;
    h = fopen(GTMP, "r");
    if (h == NULL) return -1;
    suck1(h);
    (void)fclose(h);
    return 0;
}

static void gtimed(const char *lst)
{
    FILE *h = fopen(lst, "r");
    char  ln[BN_LINE];

    assert(lst != NULL);
    assert(NQ <= BN_QTY);

    if (h == NULL) return;
    while (fgets(ln, (int)sizeof ln, h) != NULL) {
        size_t k = strcspn(ln, "\r\n");

        ln[k] = '\0';
        if (k == 0u || lt_hopen(ln) != LT_OK) continue;
        for (uint32_t i = 0; i < lt_hnk() && i < BN_KERN; i++) {
            const char *nm = lt_hnm(i);

            if (nm == NULL || nm[0] == '\0') continue;
            GNK++;
            if (grun1(ln, i) != 0) GNBAD++;
        }
    }
    (void)fclose(h);
}

static uint32_t ghow(const char *pfx, int say)
{
    uint32_t n = 0u;

    assert(pfx != NULL);
    assert(say == 0 || say == 1);

    for (uint32_t i = 0; i < NQ; i++) {
        if (strncmp(Q[i].nm, pfx, strlen(pfx)) != 0) continue;
        if (say != 0)
            (void)printf("      %s\n", Q[i].nm + strlen(pfx) + 1u);
        n++;
    }
    return n;
}

static int grow(const lt_bq2_t *q)
{
    lt_bsmp_t d;
    double    ma = 0.0, mb = 0.0, md = 0.0, qa = 0.0, qb = 0.0, wid;
    uint32_t  n;
    int       sgn = 0;

    assert(q != NULL);
    assert(NQ <= BN_QTY);

    n = (q->s[0].n < q->s[1].n) ? q->s[0].n : q->s[1].n;
    lt_bsclr(&d);
    for (uint32_t i = 0; i < n; i++)
        (void)lt_bsadd(&d, q->s[1].v[i] - q->s[0].v[i]);
    if (lt_bmed(&q->s[0], &ma) != LT_OK || lt_biqr(&q->s[0], &qa) != LT_OK)
        return 0;
    if (lt_bmed(&q->s[1], &mb) != LT_OK || lt_biqr(&q->s[1], &qb) != LT_OK)
        return 0;
    if (lt_bmed(&d, &md) != LT_OK || lt_bstr(&d, &sgn) != LT_OK) return 0;
    if (ma <= 0.0 || mb <= 0.0) return 0;
    wid = (qa > qb) ? qa : qb;
    if ((md < 0.0 ? -md : md) < wid) sgn = 0;
    (void)printf("    %-40s %8.1f %8.1f %+8.2f%% %7.2f%%  %s\n",
                 q->nm, ma / 1000.0, mb / 1000.0, 100.0 * md / ma,
                 100.0 * wid / ma,
                 (sgn == 0) ? "inside the noise"
                            : (sgn > 0 ? "B is slower" : "B is faster"));
    return sgn != 0;
}

static void glegend(void)
{
    assert(NQ <= BN_QTY);
    assert(LT_R_PAD != 0u);

    (void)printf("\n    nv        A the original cubin        "
                 "B the SASS Latimer emitted for it\n");
    (void)printf("    nvnoise   A the original               "
                 "B the original again, the floor\n");
    (void)printf("    nvfen     A the barrier fences removed "
                 "B as emitted\n");
    (void)printf("    nvpad     A as emitted                 "
                 "B with %u more basic blocks\n", LT_R_PAD);
    (void)printf("    spvpad    A as emitted                 "
                 "B with %u more basic blocks\n", LT_R_PAD);
    (void)printf("    spvnoise  A as emitted                 "
                 "B as emitted again, the floor\n");
    (void)printf("    nvnull    an empty kernel, which is what a launch "
                 "costs before the body\n");
}

static void greport(void)
{
    assert(NQ <= BN_QTY);
    assert(LANES != 0u);

    (void)printf("\n  on the cards, one interval is %u launches of %u groups "
                 "of the guest's wave\n", BN_GFIRE, LT_R_GRID);
    (void)printf("    %-40s %8s %8s %9s %8s  %s\n", "quantity",
                 "A us", "B us", "B - A", "spread", "verdict");
    for (uint32_t i = 0; i < NQ; i++) {
        const char *sp = strchr(Q[i].nm, ' ');

        if (Q[i].nm[0] == '#') continue;
        if (Q[i].s[0].n < LT_MIN_BREP || Q[i].s[1].n < LT_MIN_BREP) continue;
        spread(&Q[i]);
        if (sp == NULL) continue;
        MOVED += (uint32_t)grow(&Q[i]);
    }
    for (uint32_t i = 0; i < NQ; i++)
        if (strncmp(Q[i].nm, "nvnull ", 7u) == 0)
            row2(Q[i].nm, Q[i].nm, 0.0, 1);
    (void)printf("\n    the card and Latimer wrote the same bytes for %u of "
                 "the %u kernels put\n    on it, and these differed\n",
                 ghow("#nvagree", 0),
                 ghow("#nvagree", 0) + ghow("#nvdiffer", 0)
                 + ghow("#nvunseen", 0));
    if (ghow("#nvdiffer", 1) == 0u) (void)printf("      none\n");
    glegend();
    (void)printf("\n    the widest round-to-round spread was %.1f%% of its "
                 "own median, on %s\n", WIDE, WIDENM);
    (void)printf("    %u kernels were put on a card and %u of them could not "
                 "be measured\n", GNK, GNBAD);
}

static int gpu(void)
{
    assert(NQ == 0u);
    assert(REPS >= LT_MIN_BREP);

    (void)printf("ltbench: %s, tick %.1f ns\n", lt_bsrc(), lt_bgrn());
    if (lt_grsta(BN_GLST, 0u) != LT_OK) {
        (void)fprintf(stderr, "ltbench: %s names nothing to emit\n", BN_GLST);
        lt_wdump(stderr);
        return 4;
    }
    (void)printf("  vulkan reaches %s\n",
                 lt_gvini() == LT_OK ? lt_gvnam() : "nothing");
    lt_grhdr();
    gtimed(BN_GXLST);
    greport();
    return 0;
}

/* ---- Driving ---- */

static int usage(FILE *f)
{
    assert(f != NULL);
    assert(REPS != 0u);

    (void)fprintf(f,
"ltbench " LT_VERSION " - how long Latimer takes, and how much that figure moves.\n"
"\n"
"usage: ltbench [-r N] [-n LANES] [-b BLOCKS] [-f LIST] [-e LIST]\n"
"       ltbench --round A|B          one round, as records on stdout\n"
"       ltbench --sum                records on stdin, the report on stdout\n"
"       ltbench --dig                the corpus translated once, its digest\n"
"\n"
"  -r N        repeats an arm, default %u, at least %u\n"
"  -n LANES    lanes a block for the execution suite, default %u\n"
"  -b BLOCKS   blocks it launches, default %u\n"
"  -f LIST     a file naming the corpus to translate, default %s\n"
"  -e LIST     a file naming the corpus to run, default %s\n"
"\n"
"With no arguments the run is compared against itself, alternate rounds\n"
"filling each arm, so what it reports as the difference between two\n"
"identical things is this machine's noise floor.\n",
        BN_REPS, LT_MIN_BREP, BN_LANES, BLOCKS, LST, ELST);
    return 2;
}

static int number(const char *s, uint32_t lo, uint32_t hi, uint32_t *out)
{
    unsigned long v;

    assert(s != NULL && out != NULL);
    assert(lo <= hi);

    v = strtoul(s, NULL, 10);
    if (v < (unsigned long)lo || v > (unsigned long)hi) return -1;
    *out = (uint32_t)v;
    return 0;
}

static uint32_t ARM;
static int      ROUND, GPUARM;
static int      DIG;

static int flags(int argc, char **argv)
{
    assert(argv != NULL);
    assert(REPS != 0u);

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        int         w = (i + 1 < argc);

        if (strcmp(a, "-h") == 0)  return -2;
        if (strcmp(a, "-g") == 0)  { GPUARM = 1; continue; }
        if (strcmp(a, "--round") == 0 && w) {
            ROUND = 1;
            ARM = (argv[++i][0] == 'B') ? 1u : 0u;
            continue;
        }
        if (strcmp(a, "-r") == 0 && w
            && number(argv[++i], LT_MIN_BREP, LT_MAX_BREP, &REPS) == 0)
            continue;
        if (strcmp(a, "-n") == 0 && w
            && number(argv[++i], 1u, 65536u, &LANES) == 0) continue;
        if (strcmp(a, "-b") == 0 && w
            && number(argv[++i], 1u, 65536u, &BLOCKS) == 0) continue;
        if (strcmp(a, "--dig") == 0)   { DIG = 1; continue; }
        if (strcmp(a, "-f") == 0 && w) { LST  = argv[++i]; continue; }
        if (strcmp(a, "-e") == 0 && w) { ELST = argv[++i]; continue; }
        (void)fprintf(stderr, "ltbench: %s is not an option, or its value is "
                      "out of range\n", a);
        return -3;
    }
    return 0;
}

static lt_res_t rounds(uint32_t n)
{
    assert(n >= 2u * LT_MIN_BREP);
    assert(n <= 2u * LT_MAX_BREP);

    for (uint32_t i = 0; i < n; i++) {
        uint32_t arm = ((i + 1u) >> 1) & 1u;

        if (xround(arm) != LT_OK) {
            (void)fprintf(stderr, "ltbench: round %u did not translate to the "
                          "same bits as round 0\n", i);
            return LT_EBAD;
        }
        eround(arm);
    }
    return LT_OK;
}

static int digest(void)
{
    lt_brnd_t r;

    assert(LST != NULL);
    assert(NQ == 0u);

    lt_bwgpu(1u);
    if (lt_bwrun(&r) != LT_OK) return 6;
    (void)printf("%016llx  %u kernels, %u refused, %u emitted\n",
                 (unsigned long long)r.dig, r.nkern, r.nref, r.nemit);
    return 0;
}

static int start(void)
{
    assert(LST != NULL);
    assert(ELST != NULL);

    if (lt_cfini() != LT_OK) {
        (void)fprintf(stderr, "ltbench: the environment does not read\n");
        lt_wdump(stderr);
        return 3;
    }
    if (lt_bcini() != LT_OK) {
        (void)fprintf(stderr, "ltbench: no monotonic clock here, so nothing "
                      "can be timed\n");
        lt_wdump(stderr);
        return 3;
    }
    if (lt_bwini(LST) != LT_OK) {
        (void)fprintf(stderr, "ltbench: %s names nothing this build can "
                      "translate\n", LST);
        lt_wdump(stderr);
        return 4;
    }
    return 0;
}

int
main(int argc, char **argv)
{
    int rc;

    if (argc > 0 && argv[0] != NULL) SELF = argv[0];

    if (argc == 6 && strcmp(argv[1], "--gone") == 0) {
        uint32_t ki = 0u, nr = BN_REPS;
        FILE    *h;
        int      rc2;

        (void)number(argv[3], 0u, BN_KERN, &ki);
        (void)number(argv[4], LT_MIN_BREP, LT_MAX_BREP, &nr);
        if (lt_bcini() != LT_OK) return 3;
        h = fopen(argv[5], "w");
        if (h == NULL) return 7;
        rc2 = (lt_grone(argv[2], ki, nr, h) == LT_OK) ? 0 : 6;
        (void)fclose(h);
        return rc2;
    }
    if (argc == 6 && strcmp(argv[1], "--one") == 0) {
        uint32_t nb = 0u;

        (void)number(argv[4], 0u, BN_MAXB, &nb);
        return child(argv[2], argv[3], nb, argv[5]);
    }
    if (argc >= 2 && strcmp(argv[1], "--sum") == 0) {
        if (lt_bcini() != LT_OK) return 3;
        suck();
        if (NQ == 0u) {
            (void)fprintf(stderr, "ltbench: no records on stdin\n");
            return 5;
        }
        report(0);
        return 0;
    }

    rc = flags(argc, argv);
    if (rc == -2) return (usage(stdout), 0);
    if (rc != 0)  return usage(stderr);

    if (GPUARM != 0) {
        if (lt_bcini() != LT_OK) {
            (void)fprintf(stderr, "ltbench: no monotonic clock here\n");
            return 3;
        }
        return gpu();
    }

    rc = start();
    if (rc != 0) return rc;
    if (DIG != 0) return digest();
    elist();
    ecal();

    if (ROUND != 0) {
        if (xround(ARM) != LT_OK) return 6;
        eround(ARM);
        dump(ARM);
        return 0;
    }

    if (rounds(REPS * 2u) != LT_OK) return 6;
    report(1);
    return 0;
}
