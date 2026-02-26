/*
 * tmm.c — the litmus tests read out of spec/mm, and the blocks they become.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_mm.h"
#include "lt_why.h"

#include <string.h>

static lt_blk_t B;

static const lt_mtst_t *find(const char *n)
{
    for (uint32_t i = 0; i < lt_lm_ntest; i++)
        if (strcmp(lt_lm_test[i].name, n) == 0) return &lt_lm_test[i];
    return NULL;
}

static void mm01(void)
{
    const lt_mtst_t *t = find("sb");

    CHNE(t, NULL);
    CHEQ(t->nth, 2u);
    CHEQ(t->nloc, 2u);
    CHEQ(t->nop, 4u);
    CHEQ(t->ncnd, 2u);
    CHEQ(t->place, LT_MP_SAMEWAVE | LT_MP_SAMEGROUP | LT_MP_CROSSGROUP);
    PASS();
}
TH_REG("mm", 1, "store buffering reads out of the spec whole", mm01)

static void mm02(void)
{
    const lt_mtst_t *t = find("mp");
    uint32_t         nrel = 0u, nacq = 0u;

    CHNE(t, NULL);
    for (uint32_t i = 0; i < t->nop; i++) {
        if (lt_lm_op[t->iop + i].ord == (uint8_t)LT_MO_RELEASE) nrel++;
        if (lt_lm_op[t->iop + i].ord == (uint8_t)LT_MO_ACQUIRE) nacq++;
    }
    CHEQ(nrel, 1u);
    CHEQ(nacq, 1u);
    PASS();
}
TH_REG("mm", 2, "message passing keeps the release and the acquire it was written with", mm02)

static void mm03(void)
{
    const lt_mtst_t *t = find("sb");
    uint32_t         nst = 0u, nld = 0u;

    CHNE(t, NULL);
    CHEQI(lt_mbld(t, 0u, &B), LT_OK);
    for (uint32_t i = 0; i < B.nins; i++) {
        if (B.ins[i].op == (uint8_t)LT_IR_STORE) nst++;
        if (B.ins[i].op == (uint8_t)LT_IR_LOAD)  nld++;
    }
    CHEQ(nld, 1u);
    CHEQ(nst, 2u);
    PASS();
}
TH_REG("mm", 3, "one thread of a test becomes one block, and the register is written out", mm03)

static void mm04(void)
{
    const lt_mtst_t *t = find("sb");
    int              seen = 0;

    CHNE(t, NULL);
    CHEQI(lt_mbld(t, 0u, &B), LT_OK);
    for (uint32_t i = 0; i < B.nins; i++)
        if (B.ins[i].op == (uint8_t)LT_IR_LOAD) {
            CHEQ(LT_MORD(B.ins[i].imm), (uint32_t)LT_MO_RELAXED);
            CHEQ(LT_MSCP(B.ins[i].imm), (uint32_t)LT_MS_AGENT);
            seen = 1;
        }
    CHEQ(seen, 1);
    PASS();
}
TH_REG("mm", 4, "the annotation the test wrote reaches the operation the host sees", mm04)

static const lt_mallow_t *allow(const char *n, uint8_t pl)
{
    return lt_mfind("ptx", n, pl);
}

static void mm05(void)
{
    const lt_mallow_t *a = allow("corr", 2u);

    CHNE(a, NULL);
    CHEQ(a->exists, 0u);
    a = allow("lb", 2u);
    CHNE(a, NULL);
    CHEQ(a->exists, 0u);
    a = allow("sb", 2u);
    CHNE(a, NULL);
    CHEQ(a->exists, 1u);
    PASS();
}
TH_REG("mm", 5, "the model forbids what the spec works through and allows store buffering", mm05)

static void mm06(void)
{
    const lt_mallow_t *a = allow("mp", 2u);
    const lt_mallow_t *b = allow("mprlx", 2u);

    CHNE(a, NULL);
    CHNE(b, NULL);
    CHEQ(a->exists, 0u);
    CHEQ(b->exists, 1u);
    PASS();
}
TH_REG("mm", 6, "taking the release and the acquire away changes the answer, so they are what forbids it", mm06)

static void mm07(void)
{
    const lt_mallow_t *w = allow("mpgrp", 0u);
    const lt_mallow_t *g = allow("mpgrp", 1u);
    const lt_mallow_t *x = allow("mpgrp", 2u);

    CHNE(w, NULL);
    CHNE(g, NULL);
    CHNE(x, NULL);
    CHEQ(w->exists, 0u);
    CHEQ(g->exists, 0u);
    CHEQ(x->exists, 1u);
    PASS();
}
TH_REG("mm", 7, "a group scope stops synchronising once the threads are not in one group", mm07)

static void mm08(void)
{
    const lt_mallow_t *a = allow("atom", 2u);
    const lt_mallow_t *f = allow("sbfence", 2u);
    const lt_mallow_t *s = allow("sb", 2u);

    CHNE(a, NULL);
    CHNE(f, NULL);
    CHNE(s, NULL);
    CHEQ(a->exists, 0u);
    CHEQ(f->exists, 0u);
    CHEQ(s->exists, 1u);
    CHEQ(a->nstate, 2u);
    PASS();
}
TH_REG("mm", 8, "two increments both land, and an sc fence forbids what store buffering allows", mm08)

static void mm09(void)
{
    const lt_mtst_t *t = find("sb");
    uint32_t         nld = 0u, nst = 0u, npush = 0u;

    CHNE(t, NULL);
    CHEQI(lt_mkrn(t, 0u, 32u, &B), LT_OK);
    for (uint32_t i = 0; i < B.nins; i++) {
        if (B.ins[i].op == (uint8_t)LT_IR_LOAD)     nld++;
        if (B.ins[i].op == (uint8_t)LT_IR_STORE)    nst++;
        if (B.ins[i].op == (uint8_t)LT_IR_PUSHEXEC) npush++;
    }
    CHEQ(npush, 2u);
    CHEQ(nld, 2u);
    CHEQ(nst, 4u);
    PASS();
}
TH_REG("mm", 9, "one kernel carries both threads, each under its own mask", mm09)

static void mm10(void)
{
    const lt_mtst_t *t = find("sbfence");
    uint32_t         nf = 0u;

    CHNE(t, NULL);
    CHEQI(lt_mkrn(t, 2u, 32u, &B), LT_OK);
    for (uint32_t i = 0; i < B.nins; i++)
        if (B.ins[i].op == (uint8_t)LT_IR_FENCE) {
            CHEQ(LT_MORD(B.ins[i].imm), (uint32_t)LT_MO_SC);
            CHEQ(LT_MSCP(B.ins[i].imm), (uint32_t)LT_MS_SYSTEM);
            nf++;
        }
    CHEQ(nf, 2u);
    PASS();
}
TH_REG("mm", 10, "the fences reach the kernel with the ordering and scope the test wrote", mm10)

static void mm11(void)
{
    const lt_mtst_t *t = find("atom");
    uint32_t         na = 0u;

    CHNE(t, NULL);
    CHEQI(lt_mkrn(t, 1u, 32u, &B), LT_OK);
    for (uint32_t i = 0; i < B.nins; i++)
        if (B.ins[i].op == (uint8_t)LT_IR_ATOMADD) na++;
    CHEQ(na, 2u);
    PASS();
}
TH_REG("mm", 11, "an rmw reaches the kernel as an atomic", mm11)

static void mm12(void)
{
    const lt_mallow_t *w = allow("corace", 0u);
    const lt_mallow_t *g = allow("corace", 1u);
    const lt_mallow_t *x = allow("corace", 2u);

    CHNE(w, NULL);
    CHNE(g, NULL);
    CHNE(x, NULL);
    CHEQ(w->exists, 0u);
    CHEQ(g->exists, 0u);
    CHEQ(x->exists, 1u);
    CHEQ(w->nstate, 3u);
    CHEQ(x->nstate, 4u);
    PASS();
}
TH_REG("mm", 12, "two writes in a data race are unrelated in coherence order, so the readers may disagree", mm12)

static void mm13(void)
{
    const lt_mtst_t *s = find("sb");
    lt_mtst_t        t;

    CHNE(s, NULL);
    if (s == NULL) return;
    t = *s;
    t.nth = 3u;
    CHEQI(lt_mkrn(&t, 2u, 32u, &B), LT_EHOLE);
    PASS();
}
TH_REG("mm", 13, "a test with more threads than the placement maps is refused, not truncated", mm13)

static void mm14(void)
{
    const lt_mallow_t *g = lt_mfind("gcn", "cochain", 2u);
    const lt_mallow_t *p = lt_mfind("ptx", "cochain", 2u);

    CHNE(g, NULL);
    CHNE(p, NULL);
    CHEQ(g->exists, 1u);
    CHEQ(p->exists, 0u);
    CHEQI(lt_mdiff("ptx", "gcn", "cochain", 2u), LT_MD_WEAKER);
    CHEQI(lt_mdiff("ptx", "gcn", "cochain", 1u), LT_MD_SAME);
    PASS();
}
TH_REG("mm", 14, "AMD leaves two writes in different groups unordered where PTX orders them through causality", mm14)

static void mm15(void)
{
    uint32_t pl;

    for (pl = 0u; pl < 3u; pl++) {
        CHEQ(lt_mfind("ptx", "mpwave", pl) == NULL, 1u);
        CHNE(lt_mfind("gcn", "mpwave", pl), NULL);
    }
    CHEQ(lt_mfind("gcn", "mpwave", 0u)->exists, 0u);
    CHEQ(lt_mfind("gcn", "mpwave", 1u)->exists, 1u);
    PASS();
}
TH_REG("mm", 15, "a wavefront scope release synchronises inside one wave and PTX is not asked", mm15)

static void mm16(void)
{
    uint32_t pl;

    for (pl = 0u; pl < 3u; pl++) {
        const lt_mallow_t *a = lt_mfind("gcn", "sbsc", pl);

        CHNE(a, NULL);
        CHEQ(a->exists, 0u);
    }
    CHEQ(lt_mfind("gcn", "sb", 2u)->exists, 1u);
    PASS();
}
TH_REG("mm", 16, "a total order over the sc operations forbids what plain store buffering allows", mm16)

static void mm17(void)
{
    uint32_t pl;

    for (pl = 0u; pl < 3u; pl++)
        CHEQI(lt_mdiff("ptx", "gcn", "mpincl", pl), LT_MD_SAME);
    CHEQ(lt_mfind("gcn", "mpincl", 1u)->exists, 0u);
    CHEQ(lt_mfind("gcn", "mpincl", 2u)->exists, 1u);
    PASS();
}
TH_REG("mm", 17, "both models read scope inclusion off the narrower of the two scopes", mm17)

static void mm18(void)
{
    const char *s = lt_msrc("gcn");

    CHNE(s, NULL);
    CHEQ(strncmp(s, "llvm-amdgpu-usage@", 18u) == 0, 1u);
    CHNE(lt_msrc("ptx"), NULL);
    CHEQ(lt_msrc("tensix") == NULL, 1u);
    CHEQ(strcmp(lt_msect("gcn", "gfx942"), "gfx942") == 0, 1u);
    CHEQ(strcmp(lt_msect("gcn", "gfx1030"), "gfx10-gfx11") == 0, 1u);
    CHEQ(lt_msect("gcn", "gfx950") == NULL, 1u);
    PASS();
}
TH_REG("mm", 18, "a model says where it was read from and which section governs a target", mm18)

static void mm19(void)
{
    CHNE(lt_msrc("x86"), NULL);
    CHNE(lt_msrc("aarch64"), NULL);
    CHNE(lt_msrc("riscv"), NULL);
    CHEQ(strcmp(lt_msrc("riscv"), "riscv-isa@B.2") == 0, 1u);
    CHEQ(lt_mfind("x86", "sb", 2u) == NULL, 1u);
    PASS();
}
TH_REG("mm", 19, "a host model says where it came from and answers no litmus test of its own", mm19)

static void mm20(void)
{
    CHEQ(lt_lm_lown > 0u, 1u);
    CHEQ(lt_mlout("x86"), 0u);
    CHEQ(lt_mlout("aarch64"), 0u);
    CHEQ(lt_mlout("riscv"), 0u);
    PASS();
}
TH_REG("mm", 20, "the three hosts whose documents state write serialisation admit nothing the guest forbids", mm20)

static void mm21(void)
{
    const lt_mlow_t *x = lt_mlfnd("ptx", "x86", "mprlx", 2u);
    const lt_mlow_t *a = lt_mlfnd("gcn", "aarch64", "mprlx", 2u);
    const lt_mlow_t *r = lt_mlfnd("gcn", "riscv", "mprlx", 2u);

    CHNE(x, NULL);
    CHNE(a, NULL);
    CHNE(r, NULL);
    CHEQ(x->exists, 0u);
    CHEQ(a->exists, 1u);
    CHEQ(r->exists, 1u);
    PASS();
}
TH_REG("mm", 21, "message passing with no ordering on it is the outcome TSO takes away and the two weak hosts leave", mm21)

static void mm22(void)
{
    const lt_mlow_t *x = lt_mlfnd("gcn", "x86", "mp", 2u);
    const lt_mlow_t *a = lt_mlfnd("gcn", "aarch64", "mp", 2u);
    const lt_mlow_t *r = lt_mlfnd("gcn", "riscv", "mp", 2u);

    CHNE(x, NULL);
    CHNE(a, NULL);
    CHNE(r, NULL);
    CHEQ(x->exists, 0u);
    CHEQ(a->exists, 0u);
    CHEQ(r->exists, 0u);
    PASS();
}
TH_REG("mm", 22, "the release and the acquire survive every lowering", mm22)

static void mm23(void)
{
    CHEQ(lt_mlfnd("gcn", "aarch64", "atom", 0u) == NULL, 1u);
    CHNE(lt_mlfnd("gcn", "x86", "atom", 0u), NULL);
    CHNE(lt_mlfnd("gcn", "riscv", "atom", 0u), NULL);
    PASS();
}
TH_REG("mm", 23, "aarch64 refuses the rmw test rather than answering it with one event for an exclusive pair", mm23)

static void mm24(void)
{
    const lt_mlow_t *c = lt_mlfnd("gcn", "zarch", "corace", 1u);
    const lt_mlow_t *m = lt_mlfnd("gcn", "zarch", "mp", 2u);
    uint32_t         n = 0u;

    CHNE(c, NULL);
    CHNE(m, NULL);
    CHEQ(c->within, 0u);
    CHEQ(m->within, 1u);
    for (uint32_t i = 0; i < lt_lm_lown; i++)
        if (strcmp(lt_lm_low[i].host, "zarch") == 0
            && lt_lm_low[i].within == 0u) {
            CHEQ(strcmp(lt_lm_low[i].test, "corace") == 0
                 || strcmp(lt_lm_low[i].test, "cochain") == 0, 1u);
            n++;
        }
    CHEQ(n, 9u);
    CHEQ(lt_mlout("zarch"), 9u);
    PASS();
}
TH_REG("mm", 24, "z leaves two racing writes to one location unordered, because the Principles of Operation never says two CPUs agree", mm24)
