/*
 * lt_abd.c — the abend dump for a refusal.
 *
 * Booth's runtime/host/bc_abend.c writes this layout for a fault. This
 * writes it for a translation that stopped.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_abd.h"
#include <assert.h>
#include <string.h>
#include <time.h>

/* ---- Codes ---- */

static const lt_amsg_t *band(uint16_t a)
{
    assert(lt_abd_msgn > 0u);
    assert(lt_abd_msg != NULL);

    for (uint32_t k = 0; k < lt_abd_msgn; k++)
        if (lt_abd_msg[k].code == a) return &lt_abd_msg[k];
    return NULL;
}

uint16_t
lt_abcod(uint16_t w)
{
    assert(lt_abd_msgn > 0u);
    assert(lt_abd_msg != NULL);

    for (uint32_t k = 0; k < lt_abd_msgn; k++) {
        const lt_amsg_t *m = &lt_abd_msg[k];

        if (m->lo != 0u && w >= m->lo && w <= m->hi) return m->code;
    }
    return LT_AB_UNKNOWN;
}

const char *
lt_abnam(uint16_t a)
{
    const lt_amsg_t *m = band(a);

    assert(lt_abd_msgn > 0u);
    assert(band(LT_AB_UNKNOWN) != NULL);

    return m != NULL ? m->name : "A1FF";
}

const char *
lt_abtxt(uint16_t a)
{
    const lt_amsg_t *m = band(a);

    assert(lt_abd_msgn > 0u);
    assert(band(LT_AB_UNKNOWN) != NULL);

    return m != NULL ? m->text : "REFUSED FOR A REASON THIS BUILD CANNOT NAME";
}

const char *
lt_abstg(uint16_t a)
{
    const lt_amsg_t *m = band(a);

    assert(lt_abd_msgn > 0u);
    assert(band(LT_AB_UNKNOWN) != NULL);

    return m != NULL ? m->stage : "unknown";
}

static const char *rcnm(int16_t rc)
{
    switch ((lt_res_t)rc) {
    case LT_OK:     return "LT_OK";
    case LT_EBAD:   return "LT_EBAD";
    case LT_ETRUNC: return "LT_ETRUNC";
    case LT_EFULL:  return "LT_EFULL";
    case LT_EISA:   return "LT_EISA";
    case LT_EHOLE:  return "LT_EHOLE";
    default:        break;
    }
    return "?";
}

/* ---- Filling ---- */

static void cpy(char *d, uint32_t n, const char *s)
{
    uint32_t k = 0;

    assert(d != NULL);
    assert(n > 0u);

    if (s != NULL)
        for (; k + 1u < n && s[k] != '\0'; k++) d[k] = s[k];
    d[k] = '\0';
}

void
lt_abini(lt_abd_t *A)
{
    assert(A != NULL);
    assert(sizeof *A > 0u);

    memset(A, 0, sizeof *A);
    A->code = LT_AB_UNKNOWN;
}

void
lt_abgst(lt_abd_t *A, const char *isa, const char *tgt, const char *kern,
        const char *img)
{
    assert(A != NULL);
    assert(LT_MAX_ALAB > 1u);

    cpy(A->isa,  LT_MAX_ALAB, isa);
    cpy(A->tgt,  LT_MAX_ALAB, tgt);
    cpy(A->kern, LT_MAX_NAME, kern);
    cpy(A->img,  LT_MAX_NAME, img);
}

void
lt_abhst(lt_abd_t *A, const char *hst)
{
    assert(A != NULL);
    assert(LT_MAX_ALAB > 1u);

    cpy(A->hst, LT_MAX_ALAB, hst);
}

void
lt_absnp(lt_abd_t *A)
{
    uint32_t n = lt_wn();

    assert(A != NULL);
    assert(n <= LT_MAX_WHY);

    A->nrec = 0u;
    for (uint32_t k = 0; k < n && k < LT_MAX_WHY; k++) {
        const lt_wrec_t *r = lt_wat(k);

        if (r == NULL) break;
        A->rec[A->nrec++] = *r;
    }
    A->lost = lt_wlost();
    if (A->nrec != 0u) {
        A->code   = lt_abcod(A->rec[0].code);
        A->reason = A->rec[0].code;
    }
}

void
lt_abat(lt_abd_t *A, uint32_t off, const void *raw, uint32_t n, const char *dis)
{
    assert(A != NULL);
    assert(n <= LT_MAX_ARAW);

    A->hasat = 1u;
    A->off   = off;
    A->nraw  = n > LT_MAX_ARAW ? LT_MAX_ARAW : n;
    if (raw != NULL && A->nraw != 0u) memcpy(A->raw, raw, A->nraw);
    else                              A->nraw = 0u;
    cpy(A->dis, LT_MAX_ATXT, dis);
}

void
lt_abfn(lt_abd_t *A, const char *name, uint32_t at)
{
    assert(A != NULL);
    assert(A->nfn <= LT_MAX_AFN);

    if (A->nfn >= LT_MAX_AFN) return;
    cpy(A->fn[A->nfn].name, LT_MAX_NAME, name);
    A->fn[A->nfn].at = at;
    A->nfn++;
}

void
lt_abblk(lt_abd_t *A, const lt_blk_t *b)
{
    uint32_t from;

    assert(A != NULL);
    assert(b != NULL);

    A->hasblk = 1u;
    A->nins   = b->nins;
    A->nval   = b->nval;
    A->nlbl   = b->nlbl;
    A->nterm  = b->nterm;
    A->wave   = b->wave;
    A->lmem   = b->lmem;
    A->smem   = b->smem;

    from = b->nins > LT_MAX_ATAIL ? b->nins - LT_MAX_ATAIL : 0u;
    A->ntail = 0u;
    for (uint32_t k = from; k < b->nins && A->ntail < LT_MAX_ATAIL; k++) {
        A->tidx[A->ntail] = k;
        A->tail[A->ntail] = b->ins[k];
        A->ntail++;
    }
}

void
lt_abkd(lt_abd_t *A, const lt_akd_t *kd)
{
    assert(A != NULL);
    assert(kd != NULL);

    A->kd    = *kd;
    A->haskd = 1u;
}

void
lt_abtrk(lt_abd_t *A, uint64_t base, uint64_t size, uint32_t fl,
        const char *lab)
{
    assert(A != NULL);
    assert(A->nmap <= LT_MAX_AMAP);

    if (A->nmap >= LT_MAX_AMAP) { A->lostm++; return; }
    A->map[A->nmap].base = base;
    A->map[A->nmap].size = size;
    A->map[A->nmap].fl   = fl;
    cpy(A->map[A->nmap].lab, LT_MAX_ALAB, lab);
    A->nmap++;
}

void
lt_abtea(lt_abd_t *A, uint64_t tea)
{
    assert(A != NULL);
    assert(sizeof A->tea == 8u);

    A->tea    = tea;
    A->hastea = 1u;
}

void
lt_abdsp(lt_abd_t *A, const uint32_t *grid, const uint32_t *blk,
        const void *args, uint32_t n)
{
    assert(A != NULL);
    assert(LT_MAX_ASNP > 0u);

    A->hasdsp = 1u;
    for (uint32_t k = 0; k < 3u; k++) {
        A->grid[k] = grid != NULL ? grid[k] : 0u;
        A->blk[k]  = blk  != NULL ? blk[k]  : 0u;
    }
    A->argsz = n;
    A->nsnap = n > LT_MAX_ASNP ? LT_MAX_ASNP : n;
    if (args != NULL && A->nsnap != 0u) memcpy(A->snap, args, A->nsnap);
    else                                A->nsnap = 0u;
}

void
lt_abpth(lt_abd_t *A, const lt_blk_t *b, const uint32_t *at, uint32_t n)
{
    assert(A != NULL);
    assert(b != NULL);

    lt_abblk(A, b);
    A->ntail = 0u;
    A->pth   = 1u;
    if (at == NULL) return;
    for (uint32_t k = 0; k < n && A->ntail < LT_MAX_ATAIL; k++) {
        if (at[k] >= b->nins) continue;
        A->tidx[A->ntail] = at[k];
        A->tail[A->ntail] = b->ins[at[k]];
        A->ntail++;
    }
}

void
lt_ablan(lt_abd_t *A, uint32_t lane, uint32_t grp, uint32_t at, uint64_t ran)
{
    assert(A != NULL);
    assert(sizeof A->ran == 8u);

    A->haslan = 1u;
    A->lane   = lane;
    A->group  = grp;
    A->opat   = at;
    A->ran    = ran;
}

void
lt_abval(lt_abd_t *A, const uint64_t *v, uint32_t n)
{
    assert(A != NULL);
    assert(LT_MAX_AVAL > 0u);

    A->nvals = n > LT_MAX_AVAL ? LT_MAX_AVAL : n;
    A->lostv = n - A->nvals;
    if (v != NULL && A->nvals != 0u)
        memcpy(A->val, v, (size_t)A->nvals * sizeof A->val[0]);
    else
        A->nvals = 0u;
}

void
lt_abnr(lt_abd_t *A, const char *lab, uint64_t off, uint64_t base,
       const void *b, uint32_t n)
{
    assert(A != NULL);
    assert(LT_MAX_ANEAR > 0u);

    A->hasnr  = 1u;
    cpy(A->nrlab, LT_MAX_ALAB, lab);
    A->nroff  = off;
    A->nrbase = base;
    A->nnear  = n > LT_MAX_ANEAR ? LT_MAX_ANEAR : n;
    if (b != NULL && A->nnear != 0u) memcpy(A->nrb, b, A->nnear);
    else                             A->nnear = 0u;
}

/* ---- Printing ---- */

static void rule(FILE *f)
{
    assert(f != NULL);
    assert(sizeof(char) == 1u);

    (void)fprintf(f, " %s\n",
                  "============================================================");
}

static void none(FILE *f, const char *why)
{
    assert(f != NULL);
    assert(why != NULL);

    (void)fprintf(f, "   (none, %s)\n\n", why);
}

static const char *some(const char *s)
{
    assert(s != NULL);
    assert(LT_MAX_ALAB > 1u);

    return s[0] != '\0' ? s : "(none)";
}

static const char *fstr(uint32_t fl)
{
    assert(LT_ABF_RW != 0u);
    assert(LT_ABF_RX != 0u);

    if ((fl & LT_ABF_RX)  != 0u) return "RX";
    if ((fl & LT_ABF_ARG) != 0u) return "RW";
    if ((fl & LT_ABF_RW)  != 0u) return "RW";
    return "??";
}

static void snap(FILE *f, const uint8_t *b, uint32_t n)
{
    assert(f != NULL);
    assert(b != NULL);

    for (uint32_t i = 0; i < n; i += 16u) {
        (void)fprintf(f, "   +%04X  ", i);
        for (uint32_t j = 0; j < 16u; j++) {
            if (i + j < n) (void)fprintf(f, "%02X", b[i + j]);
            else           (void)fprintf(f, "  ");
            if ((j & 3u) == 3u && j < 15u) (void)fputc(' ', f);
        }
        (void)fputs("  ", f);
        for (uint32_t j = 0; j < 16u && i + j < n; j++) {
            uint8_t c = b[i + j];

            (void)fputc((c >= 0x20u && c < 0x7Fu) ? (int)c : '.', f);
        }
        (void)fputc('\n', f);
    }
}

static void stamp(char *out, uint32_t n)
{
    time_t     now = time(NULL);
    struct tm *tm  = localtime(&now);

    assert(out != NULL);
    assert(n >= 20u);

    if (tm == NULL) { cpy(out, n, "(unknown time)"); return; }
    (void)snprintf(out, n, "%04u-%02u-%02u %02u:%02u:%02u",
                   ((unsigned)tm->tm_year + 1900u) % 10000u,
                   ((unsigned)tm->tm_mon + 1u) % 100u,
                   (unsigned)tm->tm_mday % 100u,
                   (unsigned)tm->tm_hour % 100u,
                   (unsigned)tm->tm_min % 100u,
                   (unsigned)tm->tm_sec % 100u);
}

/* ---- Sections ---- */

static void head(const lt_abd_t *A, FILE *f)
{
    char ts[32];
    char guest[72];

    assert(A != NULL);
    assert(f != NULL);

    stamp(ts, (uint32_t)sizeof ts);
    (void)snprintf(guest, sizeof guest, "%s/%s", some(A->isa), some(A->tgt));

    rule(f);
    (void)fprintf(f, "  ABEND %s  %s\n", lt_abnam(A->code), lt_abtxt(A->code));
    (void)fprintf(f, "  KERNEL %-24s GUEST %-16s HOST %s\n",
                  some(A->kern), guest, some(A->hst));
    (void)fprintf(f, "  IMAGE  %-24s %s\n", some(A->img), ts);
    rule(f);
    (void)fprintf(f, "\n");
}

static void done(const lt_abd_t *A, FILE *f)
{
    assert(A != NULL);
    assert(f != NULL);

    (void)fprintf(f, " COMPLETION:\n");
    (void)fprintf(f, "   Code   %s (%s)\n", lt_abnam(A->code),
                  lt_abtxt(A->code));
    if (A->nrec != 0u)
        (void)fprintf(f, "   Reason W%03u %s (rc %d, %s)\n", A->reason,
                      lt_wname((uint16_t)A->reason), A->rec[0].res,
                      rcnm(A->rec[0].res));
    else
        (void)fprintf(f, "   Reason (none recorded)\n");
    (void)fprintf(f, "   Stage  %s\n\n", lt_abstg(A->code));
}

static void refuse(const lt_abd_t *A, FILE *f)
{
    assert(A != NULL);
    assert(A->nrec <= LT_MAX_WHY);

    (void)fprintf(f, " REFUSAL:\n");
    if (A->nrec == 0u) { none(f, "no refusal was recorded"); return; }

    for (uint32_t k = 0; k < A->nrec && k < LT_MAX_WHY; k++) {
        const lt_wrec_t *r = &A->rec[k];

        (void)fprintf(f, "   W%03u %-9s %s", r->code, lt_wname(r->code),
                      lt_wtext(r->code));
        if (r->what != NULL) (void)fprintf(f, ", %s", r->what);
        if (r->b != 0u)      (void)fprintf(f, ", got %u wanted %u", r->a, r->b);
        else if (r->a != 0u) (void)fprintf(f, ", got %u", r->a);
        (void)fprintf(f, "  [at %#x, rc %d]\n", r->at, r->res);
    }
    if (A->lost != 0u) (void)fprintf(f, "   (%u more not kept)\n", A->lost);
    (void)fprintf(f, "\n");
}

static void where(const lt_abd_t *A, FILE *f)
{
    assert(A != NULL);
    assert(A->nraw <= LT_MAX_ARAW);

    (void)fprintf(f, " GUEST OFFSET:\n");
    if (A->hasat == 0u) { none(f, "the refusal names no instruction"); return; }

    (void)fprintf(f, "   Offset +0x%08X\n", A->off);
    if (A->nraw != 0u) {
        (void)fprintf(f, "   Word   ");
        for (uint32_t k = 0; k < A->nraw && k < LT_MAX_ARAW; k++)
            (void)fprintf(f, "%02X%s", A->raw[k],
                          ((k & 3u) == 3u && k + 1u < A->nraw) ? " " : "");
        (void)fprintf(f, "\n");
    } else {
        (void)fprintf(f, "   Word   (not recorded)\n");
    }
    (void)fprintf(f, "   Decode %s\n\n", some(A->dis));
}

static void chain(const lt_abd_t *A, FILE *f)
{
    assert(A != NULL);
    assert(A->nfn <= LT_MAX_AFN);

    (void)fprintf(f, " CALL CHAIN:\n");
    if (A->nfn == 0u) { none(f, "no call chain was recorded"); return; }

    for (uint32_t k = 0; k < A->nfn && k < LT_MAX_AFN; k++)
        (void)fprintf(f, "   #%-3u %-32s +0x%X\n", k, some(A->fn[k].name),
                      A->fn[k].at);
    (void)fprintf(f, "\n");
}

static void irins(FILE *f, const lt_bin_t *n, uint32_t at)
{
    uint32_t fl;

    assert(f != NULL);
    assert(n != NULL);

    fl = lt_ir_ops[n->op].flags;
    (void)fprintf(f, "   %5u  %-9s%-5s", at, lt_irnm(n->op), lt_itnm(n->ty));
    for (uint32_t k = 0; k < n->na && k < LT_MAX_LARG; k++)
        (void)fprintf(f, "%s %s%d", k != 0u ? "," : "",
                      ((fl & LT_IF_LABEL) != 0u && k + 1u == n->na)
                      ? "L" : "v", n->a[k]);
    if ((fl & LT_IF_MEMORD) != 0u)
        (void)fprintf(f, ", %s %s", lt_monm(LT_MORD(n->imm)),
                      lt_msnm(LT_MSCP(n->imm)));
    else if ((fl & LT_IF_MODE) != 0u)
        (void)fprintf(f, ", %s", lt_cmnm((uint32_t)n->imm));
    else if ((fl & LT_IF_STY) != 0u)
        (void)fprintf(f, ", %s %s", lt_rmnm(LT_CRND(n->imm)),
                      lt_itnm(LT_CSTY(n->imm)));
    else if ((fl & LT_IF_RND) != 0u)
        (void)fprintf(f, ", %s", lt_rmnm((uint32_t)n->imm));
    else if ((fl & LT_IF_SYSREG) != 0u)
        (void)fprintf(f, ", %s", lt_srnm((uint32_t)n->imm));
    else if ((fl & LT_IF_IMM) != 0u)
        (void)fprintf(f, ", %lld", (long long)n->imm);
    (void)fprintf(f, "\n");
}

static void irblk(const lt_abd_t *A, FILE *f)
{
    assert(A != NULL);
    assert(A->ntail <= LT_MAX_ATAIL);

    (void)fprintf(f, " IR BLOCK:\n");
    if (A->hasblk == 0u) { none(f, "no block had been started"); return; }

    (void)fprintf(f, "   Ins    %-8u of %-8u Values %-8u Labels %u\n",
                  A->nins, LT_MAX_BINS, A->nval, A->nlbl);
    (void)fprintf(f, "   Wave   %-8u Term %-10u LDS %-10u Scratch %u\n",
                  A->wave, A->nterm, A->smem, A->lmem);
    if (A->ntail == 0u) {
        (void)fprintf(f, "   Tail   (the block was still empty)\n\n");
        return;
    }
    (void)fprintf(f, "   %s\n", A->pth != 0u ? "Path" : "Tail");
    for (uint32_t k = 0; k < A->ntail && k < LT_MAX_ATAIL; k++)
        irins(f, &A->tail[k], A->tidx[k]);
    (void)fprintf(f, "\n");
}

static void vals(const lt_abd_t *A, FILE *f)
{
    assert(A != NULL);
    assert(A->nvals <= LT_MAX_AVAL);

    (void)fprintf(f, "   Values %u", A->nvals);
    if (A->lostv != 0u) (void)fprintf(f, " (%u more not kept)", A->lostv);
    (void)fprintf(f, "\n");
    for (uint32_t k = 0; k < A->nvals && k < LT_MAX_AVAL; k++)
        (void)fprintf(f, "%s v%-5u 0x%016llx", (k & 1u) == 0u ? "   " : "  ",
                      k, (unsigned long long)A->val[k]);
    if (A->nvals != 0u) (void)fprintf(f, "\n");
}

static void laneb(const lt_abd_t *A, FILE *f)
{
    assert(A != NULL);
    assert(f != NULL);

    (void)fprintf(f, " LANE:\n");
    if (A->haslan == 0u) { none(f, "no lane was stopped"); return; }

    (void)fprintf(f, "   Lane   %-10u Group  %-10u Op     %u\n", A->lane,
                  A->group, A->opat);
    (void)fprintf(f, "   Ran    %llu operations before this one\n",
                  (unsigned long long)A->ran);
    vals(A, f);
    (void)fprintf(f, "\n");
}

static void fault(const lt_abd_t *A, FILE *f)
{
    assert(A != NULL);
    assert(A->nnear <= LT_MAX_ANEAR);

    (void)fprintf(f, " FAULT ADDRESS:\n");
    if (A->hastea == 0u) {
        none(f, A->haslan != 0u ? "the operation addresses no memory"
                                : "nothing was running");
        return;
    }

    (void)fprintf(f, "   TEA    0x%016llx\n", (unsigned long long)A->tea);
    if (A->hasnr == 0u) { (void)fprintf(f, "\n"); return; }
    if (A->nrlab[0] == '\0')
        (void)fprintf(f, "   Near   no region of the launch holds it\n");
    else
        (void)fprintf(f, "   Near   %s +0x%llx\n", A->nrlab,
                      (unsigned long long)A->nroff);
    if (A->nnear != 0u) {
        (void)fprintf(f, "   Storage from 0x%016llx\n",
                      (unsigned long long)A->nrbase);
        snap(f, A->nrb, A->nnear);
    }
    (void)fprintf(f, "\n");
}

static void kdesc(const lt_abd_t *A, FILE *f)
{
    assert(A != NULL);
    assert(f != NULL);

    (void)fprintf(f, " KERNEL DESCRIPTOR:\n");
    if (A->haskd == 0u) { none(f, "no descriptor was read"); return; }

    (void)fprintf(f, "   Entry  +0x%-8X Size   %u\n", A->kd.entry, A->kd.size);
    (void)fprintf(f, "   LDS    %-10u Scratch %u\n", A->kd.smem, A->kd.lmem);
    (void)fprintf(f, "   CBank  %-10u PBase  0x%-6X PSize %u\n\n",
                  A->kd.cbank, A->kd.cbase, A->kd.psize);
}

static void memmap(const lt_abd_t *A, FILE *f)
{
    assert(A != NULL);
    assert(A->nmap <= LT_MAX_AMAP);

    (void)fprintf(f, " MEMORY MAP:\n");
    if (A->nmap == 0u) { none(f, "nothing was mapped"); return; }

    (void)fprintf(f, "   %-16s %-8s %-6s %s\n", "BASE", "SIZE", "FLAGS",
                  "LABEL");
    for (uint32_t k = 0; k < A->nmap && k < LT_MAX_AMAP; k++)
        (void)fprintf(f, "   %016llx %08llx %-6s %s\n",
                      (unsigned long long)A->map[k].base,
                      (unsigned long long)A->map[k].size,
                      fstr(A->map[k].fl), some(A->map[k].lab));
    if (A->lostm != 0u) (void)fprintf(f, "   (%u more not kept)\n", A->lostm);
    (void)fprintf(f, "\n");
}

static void disp(const lt_abd_t *A, FILE *f)
{
    assert(A != NULL);
    assert(f != NULL);

    (void)fprintf(f, " DISPATCH:\n");
    if (A->hasdsp == 0u) { none(f, "the kernel was never dispatched"); return; }

    (void)fprintf(f, "   Grid  (%u, %u, %u)    Block (%u, %u, %u)\n",
                  A->grid[0], A->grid[1], A->grid[2],
                  A->blk[0], A->blk[1], A->blk[2]);
    (void)fprintf(f, "   Args  %u bytes\n\n", A->argsz);
}

static void argblk(const lt_abd_t *A, FILE *f)
{
    assert(A != NULL);
    assert(A->nsnap <= LT_MAX_ASNP);

    if (A->nsnap == 0u) {
        (void)fprintf(f, " SNAP:\n");
        none(f, "no argument block was built");
        return;
    }
    (void)fprintf(f, " SNAP (arg block, %u byte%s of %u):\n", A->nsnap,
                  A->nsnap == 1u ? "" : "s", A->argsz);
    snap(f, A->snap, A->nsnap);
    (void)fprintf(f, "\n");
}

static void srcmap(FILE *f)
{
    assert(f != NULL);
    assert(sizeof(char) == 1u);

    (void)fprintf(f, " SOURCE MAP:\n");
    none(f, "a guest binary carries no line table this build reads");
}

static void prov(const lt_abd_t *A, FILE *f)
{
    uint32_t rest = 0u;

    assert(A != NULL);
    assert(lt_provn > 0u);

    (void)fprintf(f, " PROVENANCE:\n");
    (void)fprintf(f, "   %-6s %-10s %s\n", "ISA", "TABLE", "SOURCE");
    for (uint32_t k = 0; k < lt_provn; k++) {
        const lt_pent_t *p = &lt_prov[k];
        int keep = strcmp(p->isa, "ir") == 0 || strcmp(p->isa, "why") == 0 ||
                   (A->isa[0] != '\0' && strcmp(p->isa, A->isa) == 0) ||
                   (A->hst[0] != '\0' && strcmp(p->isa, A->hst) == 0);

        if (keep != 0) (void)fprintf(f, "   %-6s %-10s %s\n", p->isa, p->tab,
                                     p->src);
        else           rest++;
    }
    if (rest != 0u)
        (void)fprintf(f, "   (%u more tables no part of this decision)\n",
                      rest);
    (void)fprintf(f, "\n");
}

/* ---- The dump ---- */

int
lt_abdmp(const lt_abd_t *A, FILE *f)
{
    assert(A == NULL || A->nrec <= LT_MAX_WHY);
    assert(lt_abd_msgn > 0u);

    if (A == NULL || f == NULL) return -1;

    head(A, f);
    done(A, f);
    refuse(A, f);
    where(A, f);
    chain(A, f);
    irblk(A, f);
    laneb(A, f);
    fault(A, f);
    kdesc(A, f);
    memmap(A, f);
    disp(A, f);
    argblk(A, f);
    srcmap(f);
    prov(A, f);

    rule(f);
    (void)fprintf(f, "  END OF DUMP    %s    %s\n", lt_abnam(A->code),
                  some(A->kern));
    rule(f);
    return 0;
}

int
lt_abfil(const lt_abd_t *A, const char *path)
{
    FILE *f;
    int   rc;

    assert(A == NULL || A->nrec <= LT_MAX_WHY);
    assert(lt_abd_msgn > 0u);

    if (A == NULL || path == NULL) return -1;
    f = fopen(path, "wb");
    if (f == NULL) return -1;
    rc = lt_abdmp(A, f);
    if (fclose(f) != 0) return -1;
    return rc;
}
