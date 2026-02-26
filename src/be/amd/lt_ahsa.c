/*
 * lt_ahsa.c — the code object around an emitted kernel.
 *
 * ELF64 for EM_AMDGPU with the descriptor in .rodata, the metadata note
 * and the two symbols an HSA runtime looks up by name.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_amd.h"
#include "lt_why.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>

/* ---- ELF constants ---- */

#define EM_AMDGPU    224u
#define ET_DYN       3u
#define ABI_HSA      64u
#define ABI_VER      4u
#define SHT_PROGBITS 1u
#define SHT_SYMTAB   2u
#define SHT_STRTAB   3u
#define SHT_HASH     5u
#define SHT_DYNAMIC  6u
#define SHT_NOTE     7u
#define SHT_DYNSYM   11u
#define SHF_WRITE    1u
#define SHF_ALLOC    2u
#define SHF_EXEC     4u
#define PT_LOAD      1u
#define PT_DYNAMIC   2u
#define PT_NOTE      4u
#define PT_PHDR      6u
#define PF_X         1u
#define PF_W         2u
#define PF_R         4u
#define DT_HASH      4u
#define DT_STRTAB    5u
#define DT_SYMTAB    6u
#define DT_STRSZ     10u
#define DT_SYMENT    11u
#define NT_META      32u

#define NPHDR        6u
#define NSHDR        11u
#define NOTE_OFF     400u
#define NOTE_HDR     20u
#define SYM_SZ       24u
#define DYN_SZ       96u
#define HASH_SZ      24u
#define KD_SZ        64u
#define EF_GFX942    0x54Cu
#define EF_GFX1100   0x41u

static const char SHSTR[] =
    "\0.note\0.dynsym\0.hash\0.dynstr\0.rodata\0.text\0.dynamic\0.symtab"
    "\0.strtab\0.shstrtab";

#define SHSTR_SZ ((uint32_t)sizeof SHSTR)

typedef struct {
    uint32_t nlen, dsym, hash, dstr, slen, rod, text, tva;
    uint32_t dyn, dva, sym, str, shs, shdr, end, nk;
} lay_t;

/* ---- Bytes ---- */

static void w8(lt_amod_t *a, uint32_t off, uint32_t v)
{
    if (off >= LT_MAX_AOBJ) { a->nerr++; return; }
    a->obj[off] = (uint8_t)v;
}

static void w16(lt_amod_t *a, uint32_t off, uint32_t v)
{
    w8(a, off, v);
    w8(a, off + 1u, v >> 8);
}

static void w32(lt_amod_t *a, uint32_t off, uint32_t v)
{
    w16(a, off, v);
    w16(a, off + 2u, v >> 16);
}

static void w64(lt_amod_t *a, uint32_t off, uint64_t v)
{
    w32(a, off, (uint32_t)v);
    w32(a, off + 4u, (uint32_t)(v >> 32));
}

static void wbuf(lt_amod_t *a, uint32_t off, const void *p, uint32_t n)
{
    if (off > LT_MAX_AOBJ || n > LT_MAX_AOBJ - off) { a->nerr++; return; }
    memcpy(a->obj + off, p, n);
}

static uint32_t align(uint32_t v, uint32_t al)
{
    return (v + al - 1u) & ~(al - 1u);
}

/* ---- Msgpack ---- */

static void mpb(lt_amod_t *a, uint32_t *p, uint32_t v)
{
    w8(a, *p, v);
    (*p)++;
}

static void mps(lt_amod_t *a, uint32_t *p, const char *s)
{
    uint32_t n = (uint32_t)strlen(s);

    if (n <= 31u)       mpb(a, p, 0xA0u | n);
    else if (n <= 255u) { mpb(a, p, 0xD9u); mpb(a, p, n); }
    else { mpb(a, p, 0xDAu); mpb(a, p, (n >> 8) & 0xFFu); mpb(a, p, n & 0xFFu); }
    for (uint32_t i = 0; i < n && i < LT_MAX_ANAME + 4u; i++)
        mpb(a, p, (uint32_t)(uint8_t)s[i]);
}

static void mpu(lt_amod_t *a, uint32_t *p, uint32_t v)
{
    if (v <= 127u) { mpb(a, p, v); return; }
    if (v <= 0xFFu) { mpb(a, p, 0xCCu); mpb(a, p, v); return; }
    if (v <= 0xFFFFu) { mpb(a, p, 0xCDu); mpb(a, p, v >> 8); mpb(a, p, v & 0xFFu); return; }
    mpb(a, p, 0xCEu);
    mpb(a, p, v >> 24); mpb(a, p, (v >> 16) & 0xFFu);
    mpb(a, p, (v >> 8) & 0xFFu); mpb(a, p, v & 0xFFu);
}

static void mparr(lt_amod_t *a, uint32_t *p, uint32_t n)
{
    if (n <= 15u) { mpb(a, p, 0x90u | n); return; }
    mpb(a, p, 0xDCu); mpb(a, p, n >> 8); mpb(a, p, n & 0xFFu);
}

static void mpkv(lt_amod_t *a, uint32_t *p, const char *k, uint32_t v)
{
    mps(a, p, k);
    mpu(a, p, v);
}

static void mparg(lt_amod_t *a, uint32_t *p, uint32_t off, uint32_t sz,
                  const char *kind, int ptr)
{
    mpb(a, p, ptr ? 0x84u : 0x83u);
    if (ptr) { mps(a, p, ".address_space"); mps(a, p, "global"); }
    mpkv(a, p, ".offset", off);
    mpkv(a, p, ".size", sz);
    mps(a, p, ".value_kind");
    mps(a, p, kind);
}

static void mpargs(lt_amod_t *a, uint32_t *p)
{
    static const char *const hn[6] = {
        "hidden_block_count_x", "hidden_block_count_y", "hidden_block_count_z",
        "hidden_group_size_x", "hidden_group_size_y", "hidden_group_size_z"
    };
    static const uint32_t ho[6] = { 0u, 4u, 8u, 12u, 14u, 16u };
    static const uint32_t hs[6] = { 4u, 4u, 4u, 2u, 2u, 2u };
    uint32_t hk = (a->narg + a->gbl + a->trp) * 8u;

    mps(a, p, ".args");
    mparr(a, p, a->narg + a->gbl + a->trp + (a->usesz ? 6u : 0u));
    for (uint32_t i = 0; i < a->narg && i < LT_MAX_AARG; i++) {
        uint32_t w = (a->argw[i] != 0u) ? a->argw[i] : 8u;
        if (w == 8u) mparg(a, p, i * 8u, 8u, "global_buffer", 1);
        else         mparg(a, p, i * 8u, w, "by_value", 0);
    }
    if (a->gbl) mparg(a, p, a->narg * 8u, 8u, "global_buffer", 1);
    if (a->trp) mparg(a, p, (a->narg + a->gbl) * 8u, 8u, "global_buffer", 1);
    if (a->usesz)
        for (uint32_t i = 0; i < 6u; i++) mparg(a, p, hk + ho[i], hs[i], hn[i], 0);
}

static uint32_t meta(lt_amod_t *a, const char *name, uint32_t at)
{
    char     kd[LT_MAX_ANAME + 4u];
    uint32_t p = at;

    (void)snprintf(kd, sizeof kd, "%s.kd", name);

    mpb(a, &p, 0x83u);
    mps(a, &p, "amdhsa.version");
    mparr(a, &p, 2u); mpu(a, &p, 1u); mpu(a, &p, 2u);
    mps(a, &p, "amdhsa.target");
    mps(a, &p, a->t11 ? "amdgcn-amd-amdhsa--gfx1100" : "amdgcn-amd-amdhsa--gfx942");
    mps(a, &p, "amdhsa.kernels");
    mparr(a, &p, 1u);
    mpb(a, &p, 0x8Fu);
    mps(a, &p, ".name");   mps(a, &p, name);
    mps(a, &p, ".symbol"); mps(a, &p, kd);
    mpkv(a, &p, ".kernarg_segment_size", a->kd[2]);
    mpkv(a, &p, ".kernarg_segment_align", 8u);
    mpkv(a, &p, ".group_segment_fixed_size", a->smem);
    mpkv(a, &p, ".private_segment_fixed_size", a->lmem);
    mpkv(a, &p, ".wavefront_size", a->w64 ? 64u : 32u);
    mpkv(a, &p, ".sgpr_count", a->nsgpr);
    mpkv(a, &p, ".vgpr_count", a->nvgpr);
    mpkv(a, &p, ".agpr_count", 0u);
    mpkv(a, &p, ".sgpr_spill_count", 0u);
    mpkv(a, &p, ".vgpr_spill_count", 0u);
    mpkv(a, &p, ".max_flat_workgroup_size", 1024u);
    mps(a, &p, ".uses_dynamic_stack"); mpb(a, &p, 0xC2u);
    mpargs(a, &p);
    return p - at;
}

/* ---- Descriptor ---- */

static void desc(lt_amod_t *a, const lay_t *L)
{
    uint32_t vb   = (a->nvgpr + 7u) / 8u - 1u;
    uint32_t sb   = (a->nsgpr + (a->t11 ? 0u : 6u) + 7u) / 8u - 1u;
    uint32_t mode = (3u << 16) | (3u << 18) | (1u << 21) | (1u << 23);
    int64_t  ent  = (int64_t)L->tva - (int64_t)L->rod;

    if (a->t11) mode |= (1u << 29) | (1u << 30);

    memset(a->kd, 0, sizeof a->kd);
    a->kd[0]  = a->smem;
    a->kd[1]  = a->lmem;
    a->kd[2]  = (a->narg + a->gbl + a->trp) * 8u + (a->usesz ? 24u : 0u);
    a->kd[4]  = (uint32_t)(uint64_t)ent;
    a->kd[5]  = (uint32_t)((uint64_t)ent >> 32);
    a->kd[11] = a->t11 ? 0u : ((align(a->nvgpr, 4u) / 4u - 1u) & 0x3Fu);
    a->kd[12] = (vb & 0x3Fu) | ((sb & 0xFu) << 6) | mode;
    a->kd[13] = (a->lmem != 0u ? 1u : 0u) | (2u << 1) | (1u << 7)
              | (a->maxdim >= 1u ? 1u << 8 : 0u) | (a->maxdim >= 2u ? 1u << 9 : 0u)
              | (a->maxdim << 11);
    a->kd[14] = (1u << 3) | (a->t11 ? (1u << 10) : 0u);
}

/* ---- Layout ---- */

static void lay(lay_t *L, const lt_amod_t *a, uint32_t nk, uint32_t mplen)
{
    L->nk   = nk;
    L->nlen = align(NOTE_HDR + mplen, 4u);
    L->dsym = align(NOTE_OFF + L->nlen, 8u);
    L->hash = align(L->dsym + 3u * SYM_SZ, 4u);
    L->dstr = L->hash + HASH_SZ;
    L->slen = 2u * nk + 6u;
    L->rod  = align(L->dstr + L->slen, 64u);
    L->text = align(L->rod + KD_SZ, 256u);
    L->tva  = L->text + 0x1000u;
    L->dyn  = align(L->text + a->clen, 8u);
    L->dva  = L->dyn + 0x2000u;
    L->sym  = align(L->dyn + DYN_SZ, 8u);
    L->str  = L->sym + 3u * SYM_SZ;
    L->shs  = L->str + L->slen;
    L->shdr = align(L->shs + SHSTR_SZ, 8u);
    L->end  = L->shdr + NSHDR * 64u;
}

static void ph(lt_amod_t *a, uint32_t i, uint32_t type, uint32_t flags,
               uint32_t off, uint32_t va, uint32_t sz, uint32_t al)
{
    uint32_t at = 64u + i * 56u;

    w32(a, at,       type);
    w32(a, at + 4u,  flags);
    w64(a, at + 8u,  off);
    w64(a, at + 16u, va);
    w64(a, at + 24u, va);
    w64(a, at + 32u, sz);
    w64(a, at + 40u, sz);
    w64(a, at + 48u, al);
}

static void sh(lt_amod_t *a, const lay_t *L, uint32_t i, uint32_t name,
               uint32_t type, uint32_t flags, uint32_t addr, uint32_t off,
               uint32_t sz, uint32_t link, uint32_t info, uint32_t al,
               uint32_t ent)
{
    uint32_t at = L->shdr + i * 64u;

    w32(a, at,       name);
    w32(a, at + 4u,  type);
    w64(a, at + 8u,  flags);
    w64(a, at + 16u, addr);
    w64(a, at + 24u, off);
    w64(a, at + 32u, sz);
    w32(a, at + 40u, link);
    w32(a, at + 44u, info);
    w64(a, at + 48u, al);
    w64(a, at + 56u, ent);
}

static void sym(lt_amod_t *a, uint32_t at, uint32_t name, uint32_t info,
                uint32_t shndx, uint32_t val, uint32_t sz)
{
    w32(a, at,       name);
    w8(a, at + 4u,   info);
    w8(a, at + 5u,   0u);
    w16(a, at + 6u,  shndx);
    w64(a, at + 8u,  val);
    w64(a, at + 16u, sz);
}

static void head(lt_amod_t *a, const lay_t *L)
{
    static const uint8_t id[9] = { 0x7F, 'E', 'L', 'F', 2, 1, 1, ABI_HSA, ABI_VER };

    wbuf(a, 0u, id, 9u);
    w16(a, 16u, ET_DYN);
    w16(a, 18u, EM_AMDGPU);
    w32(a, 20u, 1u);
    w64(a, 32u, 64u);
    w64(a, 40u, L->shdr);
    w32(a, 48u, a->t11 ? EF_GFX1100 : EF_GFX942);
    w16(a, 52u, 64u);
    w16(a, 54u, 56u);
    w16(a, 56u, NPHDR);
    w16(a, 58u, 64u);
    w16(a, 60u, NSHDR);
    w16(a, 62u, 10u);

    ph(a, 0u, PT_PHDR,    PF_R,        64u,     64u,     NPHDR * 56u, 8u);
    ph(a, 1u, PT_LOAD,    PF_R,        0u,      0u,      L->rod + KD_SZ, 0x1000u);
    ph(a, 2u, PT_LOAD,    PF_R | PF_X, L->text, L->tva,  a->clen, 0x1000u);
    ph(a, 3u, PT_LOAD,    PF_R | PF_W, L->dyn,  L->dva,  DYN_SZ, 0x1000u);
    ph(a, 4u, PT_NOTE,    PF_R,        NOTE_OFF, NOTE_OFF, L->nlen, 4u);
    ph(a, 5u, PT_DYNAMIC, PF_R | PF_W, L->dyn,  L->dva,  DYN_SZ, 8u);
}

static void body(lt_amod_t *a, const lay_t *L, const char *name, uint32_t mplen)
{
    static const uint32_t hv[6] = { 1u, 3u, 1u, 0u, 2u, 0u };
    uint32_t nk = L->nk;

    w32(a, NOTE_OFF,      7u);
    w32(a, NOTE_OFF + 4u, mplen);
    w32(a, NOTE_OFF + 8u, NT_META);
    wbuf(a, NOTE_OFF + 12u, "AMDGPU\0", 8u);

    for (uint32_t k = 0; k < 2u; k++) {
        uint32_t s = k ? L->sym : L->dsym;
        uint32_t t = k ? L->str : L->dstr;

        sym(a, s + SYM_SZ,      1u,      0x11u, 5u, L->rod, KD_SZ);
        sym(a, s + 2u * SYM_SZ, nk + 5u, 0x12u, 6u, L->tva, a->clen);
        wbuf(a, t + 1u, name, nk);
        wbuf(a, t + 1u + nk, ".kd", 4u);
        wbuf(a, t + nk + 5u, name, nk);
    }
    for (uint32_t i = 0; i < 6u; i++) w32(a, L->hash + i * 4u, hv[i]);

    wbuf(a, L->rod, a->kd, KD_SZ);
    wbuf(a, L->text, a->code, a->clen);

    w64(a, L->dyn,       DT_HASH);   w64(a, L->dyn + 8u,  L->hash);
    w64(a, L->dyn + 16u, DT_SYMTAB); w64(a, L->dyn + 24u, L->dsym);
    w64(a, L->dyn + 32u, DT_STRTAB); w64(a, L->dyn + 40u, L->dstr);
    w64(a, L->dyn + 48u, DT_STRSZ);  w64(a, L->dyn + 56u, L->slen);
    w64(a, L->dyn + 64u, DT_SYMENT); w64(a, L->dyn + 72u, SYM_SZ);

    wbuf(a, L->shs, SHSTR, SHSTR_SZ);
}

static void sects(lt_amod_t *a, const lay_t *L)
{
    sh(a, L, 1u,  1u,  SHT_NOTE,     SHF_ALLOC, NOTE_OFF, NOTE_OFF, L->nlen, 0u, 0u, 4u, 0u);
    sh(a, L, 2u,  7u,  SHT_DYNSYM,   SHF_ALLOC, L->dsym, L->dsym, 3u * SYM_SZ, 4u, 1u, 8u, SYM_SZ);
    sh(a, L, 3u,  15u, SHT_HASH,     SHF_ALLOC, L->hash, L->hash, HASH_SZ, 2u, 0u, 4u, 4u);
    sh(a, L, 4u,  21u, SHT_STRTAB,   SHF_ALLOC, L->dstr, L->dstr, L->slen, 0u, 0u, 1u, 0u);
    sh(a, L, 5u,  29u, SHT_PROGBITS, SHF_ALLOC, L->rod, L->rod, KD_SZ, 0u, 0u, 64u, 0u);
    sh(a, L, 6u,  37u, SHT_PROGBITS, SHF_ALLOC | SHF_EXEC, L->tva, L->text, a->clen, 0u, 0u, 256u, 0u);
    sh(a, L, 7u,  43u, SHT_DYNAMIC,  SHF_ALLOC | SHF_WRITE, L->dva, L->dyn, DYN_SZ, 4u, 0u, 8u, 16u);
    sh(a, L, 8u,  52u, SHT_SYMTAB,   0u, 0u, L->sym, 3u * SYM_SZ, 9u, 1u, 8u, SYM_SZ);
    sh(a, L, 9u,  60u, SHT_STRTAB,   0u, 0u, L->str, L->slen, 0u, 0u, 1u, 0u);
    sh(a, L, 10u, 68u, SHT_STRTAB,   0u, 0u, L->shs, SHSTR_SZ, 0u, 0u, 1u, 0u);
}

/* ---- Entry ---- */

lt_res_t
lt_ahsa(lt_amod_t *a, const char *name)
{
    lay_t    L;
    uint32_t nk, mplen;

    assert(a != NULL);
    assert(name != NULL);

    nk = (uint32_t)strlen(name);
    if (nk >= LT_MAX_ANAME)
        return LT_WHY(LT_W_CODEFULL, LT_EFULL, "name", 0u, nk, LT_MAX_ANAME);
    if (nk == 0u || a->clen == 0u) return LT_EBAD;

    memset(a->obj, 0, sizeof a->obj);
    a->olen = 0u;

    mplen = meta(a, name, NOTE_OFF + NOTE_HDR);
    lay(&L, a, nk, mplen);
    desc(a, &L);
    mplen = meta(a, name, NOTE_OFF + NOTE_HDR);
    lay(&L, a, nk, mplen);
    if (L.end > LT_MAX_AOBJ) return LT_EFULL;

    desc(a, &L);
    head(a, &L);
    body(a, &L, name, mplen);
    sects(a, &L);

    a->olen  = L.end;
    a->kdoff = L.rod;
    return (a->nerr == 0u) ? LT_OK : LT_EBAD;
}
