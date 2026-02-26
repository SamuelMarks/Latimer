/*
 * ltdbg.c — walk a kernel one operation at a time.
 *
 *   ltdbg k.ptx name [-a buf,16,0] [-n lanes]
 *   ltdbg k.ptx name -g 1234        and point gdb at it
 *
 * Every step re-runs the launch from the beginning with a longer budget,
 * which is only honest because translation is deterministic.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_dev.h"
#include "lt_dbg.h"
#include "lt_obs.h"
#include "lt_ir.h"
#include "lt_blk.h"
#include "lt_lnch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HEAPSZ  (64u * 1024u * 1024u)
#define BUFSZ   4096u

static char        TEXT[LT_MAX_DTEXT];
static uint8_t     HEAP[HEAPSZ];
static uint8_t     SNAP[HEAPSZ];
static uint64_t    VAL[LT_MAX_KARG];
static void       *ARGS[LT_MAX_KARG];
static CUdeviceptr DP;
static void       *MOD, *FN;
static uint32_t    NINS;
static uint32_t    NLAN = 4u;
static int64_t     AT;
static uint32_t    WAS, WASL;

static int slurp(const char *path)
{
    FILE  *h = fopen(path, "rb");
    size_t n;

    if (h == NULL) { fprintf(stderr, "ltdbg: cannot read it\n"); return 1; }
    n = fread(TEXT, 1u, sizeof TEXT - 1u, h);
    fclose(h);
    if (n == 0u) { fprintf(stderr, "ltdbg: nothing in it\n"); return 1; }
    TEXT[n] = '\0';
    return 0;
}

static void vals(const char *list)
{
    const char *p = list;

    for (uint32_t i = 0; i < LT_MAX_KARG && *p != '\0'; i++) {
        if (strncmp(p, "buf", 3u) == 0) VAL[i] = (uint64_t)DP;
        else                            VAL[i] = strtoull(p, NULL, 0);
        while (*p != '\0' && *p != ',') p++;
        if (*p == ',') p++;
    }
}

/* ---- One run, from the top ---- */

static int go(int64_t n)
{
    memcpy(HEAP, SNAP, sizeof HEAP);
    lt_oclr();
    lt_dbbud(n < 0 ? 0 : n);

    if (cuLaunchKernel(FN, 1u, 1u, 1u, NLAN, 1u, 1u, 0u, NULL, ARGS, NULL)
        != CUDA_SUCCESS) {
        printf("the launch did not finish\n");
        return 1;
    }
    AT  = (int64_t)lt_dbran();
    WAS = NINS;
    for (uint32_t k = lt_on(); k > 0u; k--)
        if (lt_oat(k - 1u)->ev == LT_O_STEP) {
            WAS  = lt_oat(k - 1u)->at;
            WASL = lt_oat(k - 1u)->lane;
            break;
        }
    return 0;
}

static void show(void)
{
    uint32_t op, ty;
    int32_t  dst;
    uint64_t v;

    if (AT == 0) { printf("   .  nothing has run yet\n"); return; }
    if (WAS >= NINS) { printf("%4llu  done\n", (unsigned long long)AT); return; }
    if (lt_dinsn(FN, WAS, &op, &ty, &dst) != CUDA_SUCCESS) return;

    printf("%4llu  lane %u  %4u  %s.%s", (unsigned long long)AT, WASL,
           WAS, lt_irnm(op), lt_itnm(ty));
    if (!lt_dbhit()) printf("  finished");
    else if (dst != LT_V_NONE && lt_dslot(FN, dst, &v) == CUDA_SUCCESS)
        printf("  v%d = %llu (%#llx)", dst, (unsigned long long)v,
               (unsigned long long)v);
    printf("\n");
}

/* ---- The loop ---- */

static void help(void)
{
    printf("s [n]  step        b <i>  run to operation i\n"
           "r      run on      p <v>  print a value\n"
           "l      list        q      quit\n");
}

static void list(void)
{
    for (uint32_t i = 0; i < NINS; i++) {
        uint32_t op, ty;
        int32_t  dst;

        if (lt_dinsn(FN, i, &op, &ty, &dst) != CUDA_SUCCESS) continue;
        printf("%c%4u  %s.%s", (WAS == i) ? '>' : ' ',
               i, lt_irnm(op), lt_itnm(ty));
        if (dst != LT_V_NONE) printf("  -> v%d", dst);
        printf("\n");
    }
}

static int cmd(char *ln)
{
    long n = 0;

    while (*ln == ' ') ln++;
    if (ln[0] == 'q') return 1;
    if (ln[0] == 'h' || ln[0] == '?') { help(); return 0; }
    if (ln[0] == 'l') { list(); return 0; }
    if (ln[0] == 'p') {
        uint64_t v;

        n = strtol(ln + 1, NULL, 0);
        if (lt_dslot(FN, (int32_t)n, &v) == CUDA_SUCCESS)
            printf("v%ld = %llu (%#llx)\n", n, (unsigned long long)v,
                   (unsigned long long)v);
        return 0;
    }
    if (ln[0] == 'r') { if (go((int64_t)NINS * 64) == 0) show(); return 0; }
    if (ln[0] == 'b') { if (go(strtol(ln + 1, NULL, 0)) == 0) show(); return 0; }
    if (ln[0] == 's' || ln[0] == '\n' || ln[0] == '\0') {
        n = (ln[0] == 's') ? strtol(ln + 1, NULL, 0) : 0;
        if (n < 1) n = 1;
        if (go(AT + n) == 0) show();
        return 0;
    }
    printf("no such command, try h\n");
    return 0;
}

/* ---- The gdb remote protocol ---- */

#ifdef _WIN32
#include <winsock2.h>
typedef SOCKET sock_t;
typedef int    slen_t;
#define SOCKBAD      INVALID_SOCKET
#define SOCKSHUT(s)  closesocket(s)
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
typedef int    sock_t;
typedef size_t slen_t;
#define SOCKBAD      (-1)
#define SOCKSHUT(s)  close(s)
#endif

#define MAXPKT  32768

static char     PKT[MAXPKT];
static char     REP[MAXPKT];
static char     XMLB[MAXPKT - 8u];
static sock_t   CONN;
static uint32_t NREG;
static uint8_t  BRK[LT_MAX_BINS / 8u];

static const char HEXD[] = "0123456789abcdef";

static uint32_t hput(char *d, uint32_t k, uint8_t v)
{
    d[k]      = HEXD[v >> 4];
    d[k + 1u] = HEXD[v & 15u];
    return k + 2u;
}

static uint64_t hget(const char *s, const char **end)
{
    uint64_t v = 0;

    while (*s != '\0') {
        const char *p = strchr(HEXD, *s | 0x20);

        if (p == NULL) break;
        v = (v << 4) | (uint64_t)(p - HEXD);
        s++;
    }
    if (end != NULL) *end = s;
    return v;
}

static int rdn(char *b, int n)
{
    int got = 0;

    while (got < n) {
        int k = (int)recv(CONN, b + got, (slen_t)(n - got), 0);

        if (k <= 0) return -1;
        got += k;
    }
    return got;
}

static void rsend(const char *s)
{
    uint32_t n = (uint32_t)strlen(s), k = 0;
    uint8_t  cs = 0;
    char     ack;

    if (n + 8u > sizeof REP) return;
    REP[k++] = '$';
    for (uint32_t i = 0; i < n; i++) {
        REP[k++] = s[i];
        cs = (uint8_t)(cs + (uint8_t)s[i]);
    }
    REP[k++] = '#';
    k = hput(REP, k, cs);
    (void)send(CONN, REP, (slen_t)k, 0);
    (void)rdn(&ack, 1);
}

static int rrecv(void)
{
    char     c, h[2];
    uint32_t n = 0;

    for (;;) {
        if (rdn(&c, 1) < 0) return -1;
        if (c == '$') break;
    }
    for (;;) {
        if (rdn(&c, 1) < 0) return -1;
        if (c == '#') break;
        if (n + 1u >= sizeof PKT) return -1;
        PKT[n++] = c;
    }
    PKT[n] = '\0';
    if (rdn(h, 2) < 0) return -1;
    send(CONN, "+", 1, 0);
    return (int)n;
}

/* ---- What gdb is told the machine looks like ---- */

static void mkxml(void)
{
    uint32_t k;

    k = (uint32_t)snprintf(XMLB, sizeof XMLB,
        "<?xml version=\"1.0\"?>"
        "<!DOCTYPE target SYSTEM \"gdb-target.dtd\">"
        "<target><feature name=\"org.latimer.wave\">"
        "<reg name=\"pc\" bitsize=\"64\" type=\"code_ptr\"/>"
        "<reg name=\"lane\" bitsize=\"64\" type=\"int\"/>");

    for (uint32_t i = 2; i < NREG && k + 96u < sizeof XMLB; i++)
        k += (uint32_t)snprintf(XMLB + k, sizeof XMLB - k,
             "<reg name=\"v%u\" bitsize=\"64\" type=\"int\"/>", i - 2u);

    snprintf(XMLB + k, sizeof XMLB - k, "</feature></target>");
}

static uint64_t regof(uint32_t i)
{
    uint64_t v = 0;

    if (i == 0u) return (uint64_t)(WAS < NINS ? WAS : 0u);
    if (i == 1u) return (uint64_t)WASL;
    if (lt_dslot(FN, (int32_t)(i - 2u), &v) != CUDA_SUCCESS) return 0u;
    return v;
}

static void regs(char *d, uint32_t max)
{
    uint32_t k = 0;

    for (uint32_t i = 0; i < NREG && k + 20u < max; i++) {
        uint64_t v = regof(i);

        for (int b = 0; b < 8; b++) k = hput(d, k, (uint8_t)(v >> (b * 8)));
    }
    d[k] = '\0';
}

/* ---- Memory, but only ours ---- */

static void mem(const char *arg)
{
    const char *p;
    uint64_t    at = hget(arg, &p);
    uint64_t    n;
    uint32_t    k = 0;

    if (*p != ',') { rsend("E01"); return; }
    n = hget(p + 1, NULL);

    if (at < (uint64_t)(uintptr_t)HEAP
        || at + n > (uint64_t)(uintptr_t)(HEAP + sizeof HEAP)) {
        rsend("E01");
        return;
    }
    if (n * 2u + 1u > sizeof PKT) { rsend("E01"); return; }

    for (uint64_t i = 0; i < n; i++)
        k = hput(PKT, k, *(const uint8_t *)(uintptr_t)(at + i));
    PKT[k] = '\0';
    rsend(PKT);
}

/* ---- Running under gdb ---- */

static int brkat(uint32_t i)
{
    return i < LT_MAX_BINS && (BRK[i >> 3] & (1u << (i & 7u))) != 0u;
}

static void brkset(uint32_t i, int on)
{
    if (i >= LT_MAX_BINS) return;
    if (on) BRK[i >> 3] |= (uint8_t)(1u << (i & 7u));
    else    BRK[i >> 3] &= (uint8_t)~(1u << (i & 7u));
}

static void resume(int step)
{
    int64_t cap = (int64_t)NINS * 64;

    if (go(AT + 1) != 0) { rsend("E03"); return; }
    while (!step && lt_dbhit() && AT < cap && !brkat(WAS))
        if (go(AT + 1) != 0) break;

    rsend("S05");
}

static int serve(void)
{
    char *q = PKT;

    if (rrecv() < 0) return 1;

    if (strncmp(q, "qSupported", 10) == 0) {
        rsend("PacketSize=3fff;qXfer:features:read+");
    } else if (strncmp(q, "qXfer:features:read:", 20) == 0) {
        PKT[0] = 'l';
        memcpy(PKT + 1, XMLB, strlen(XMLB) + 1u);
        rsend(PKT);
    } else if (q[0] == '?') {
        rsend("S05");
    } else if (q[0] == 'g') {
        regs(PKT, sizeof PKT);
        rsend(PKT);
    } else if (q[0] == 'p') {
        uint64_t v = regof((uint32_t)hget(q + 1, NULL));
        uint32_t k = 0;

        for (int b = 0; b < 8; b++) k = hput(PKT, k, (uint8_t)(v >> (b * 8)));
        PKT[k] = '\0';
        rsend(PKT);
    } else if (q[0] == 'm') {
        mem(q + 1);
    } else if (q[0] == 's') {
        resume(1);
    } else if (q[0] == 'c') {
        resume(0);
    } else if (q[0] == 'Z' && q[1] == '0') {
        brkset((uint32_t)hget(q + 3, NULL), 1);
        rsend("OK");
    } else if (q[0] == 'z' && q[1] == '0') {
        brkset((uint32_t)hget(q + 3, NULL), 0);
        rsend("OK");
    } else if (q[0] == 'H' || q[0] == 'G' || q[0] == 'M') {
        rsend("OK");
    } else if (strcmp(q, "qAttached") == 0) {
        rsend("1");
    } else if (strcmp(q, "qC") == 0) {
        rsend("QC1");
    } else if (strcmp(q, "qfThreadInfo") == 0) {
        rsend("m1");
    } else if (strcmp(q, "qsThreadInfo") == 0) {
        rsend("l");
    } else if (q[0] == 'D' || q[0] == 'k') {
        rsend("OK");
        return 1;
    } else {
        rsend("");
    }
    return 0;
}

static int rsp(int port)
{
    struct sockaddr_in sa;
    sock_t             ls;
    int                on = 1;

#ifdef _WIN32
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 1;
#endif
    ls = socket(AF_INET, SOCK_STREAM, 0);
    if (ls == SOCKBAD) { fprintf(stderr, "ltdbg: no socket\n"); return 1; }
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, (const char *)&on, sizeof on);

    memset(&sa, 0, sizeof sa);
    sa.sin_family      = AF_INET;
    sa.sin_addr.s_addr = htonl(0x7F000001u);
    sa.sin_port        = htons((unsigned short)port);

    if (bind(ls, (struct sockaddr *)&sa, sizeof sa) != 0
        || listen(ls, 1) != 0) {
        fprintf(stderr, "ltdbg: port %d is taken\n", port);
        return 1;
    }
    printf("ltdbg: %u operations, waiting for gdb on 127.0.0.1:%d\n",
           NINS, port);
    fflush(stdout);

    CONN = accept(ls, NULL, NULL);
    if (CONN == SOCKBAD) return 1;
    (void)go(0);
    printf("ltdbg: gdb is on\n");
    fflush(stdout);

    while (serve() == 0) { }

    SOCKSHUT(CONN);
    SOCKSHUT(ls);
    return 0;
}

int main(int argc, char **argv)
{
    char ln[128];
    int  port = 0;

    if (argc < 3) {
        fprintf(stderr,
                "usage: ltdbg k.ptx name [-a buf,16,0] [-n lanes] [-g port]\n");
        return 2;
    }
    if (slurp(argv[1]) != 0) return 1;

    lt_dheap(HEAP, sizeof HEAP);
    lt_dbarm(1);
    lt_oarm(LT_OC_LANE);

    if (cuInit(0u) != CUDA_SUCCESS) { fprintf(stderr, "ltdbg: no device\n"); return 1; }
    if (cuMemAlloc_v2(&DP, BUFSZ) != CUDA_SUCCESS) return 1;
    for (uint32_t i = 0; i < LT_MAX_KARG; i++) {
        VAL[i]  = (uint64_t)DP;
        ARGS[i] = &VAL[i];
    }
    for (int i = 3; i < argc; i++) {
        if (strcmp(argv[i], "-a") == 0 && i + 1 < argc) vals(argv[++i]);
        else if (strcmp(argv[i], "-g") == 0 && i + 1 < argc)
            port = (int)strtol(argv[++i], NULL, 0);
        else if (strcmp(argv[i], "-n") == 0 && i + 1 < argc)
            NLAN = (uint32_t)strtoul(argv[++i], NULL, 0);
    }

    if (cuModuleLoadData(&MOD, TEXT) != CUDA_SUCCESS) {
        fprintf(stderr, "ltdbg: that is not PTX this build reads\n");
        return 1;
    }
    if (cuModuleGetFunction(&FN, MOD, argv[2]) != CUDA_SUCCESS) {
        fprintf(stderr, "ltdbg: %s did not translate\n", argv[2]);
        return 1;
    }
    if (lt_dnins(FN, &NINS) != CUDA_SUCCESS || NINS == 0u) return 1;
    memcpy(SNAP, HEAP, sizeof HEAP);

    if (port > 0) {
        NREG = (NINS + 2u > 258u) ? 258u : NINS + 2u;
        mkxml();
        return rsp(port);
    }
    printf("ltdbg: %s, %u operations, %u lanes. h for help.\n", argv[2], NINS,
           NLAN);
    if (go(0) == 0) show();

    while (fgets(ln, (int)sizeof ln, stdin) != NULL)
        if (cmd(ln) != 0) break;
    return 0;
}
