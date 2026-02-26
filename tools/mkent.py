#!/usr/bin/env python3
# mkent.py -- write include/lt_ent.h and the four .def files, or check them.
#
#   python tools/mkent.py [--driver PATH] [--cudart PATH] [--hsa DIR]
#   python tools/mkent.py --check
#
# Names come from the installed driver's export table, the installed CUDA
# runtime's export table and from ROCR's hsa.h, hsa_ext_amd.h and
# hsa_ext_image.h. Which of them are real comes from what src/dev actually
# defines, so the split cannot drift. The cuBLAS blocks have no export table
# behind them and are carried through unchanged, though the .def is still
# written from them so the library exports what src/blas implements.
#
# Two of those inputs are whatever is installed rather than a document at a
# revision, so the header records the versions it was cut from and --check
# reads a disagreement as drift once one of them has moved on.

import argparse, os, re, struct, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DOCS = os.environ.get('LT_DOCS', '')

DRIVER = 'C:/Windows/System32/nvcuda.dll'
# Where the installed runtime lives is this machine's business, not the
# tree's, so LT_CUDART names it the way crtprb takes it.
CUDART = os.environ.get('LT_CUDART')
HSADIR = DOCS and DOCS + '/documents/cuda_compiler/tenstorrent/sfpi-gcc/include'
HSAHDR = ('hsa.h', 'hsa_ext_amd.h', 'hsa_ext_image.h')

SKIP = re.compile(r'^cudbg')


def pe_exports(path):
    b = open(path, 'rb').read()
    if b[:2] != b'MZ':
        sys.exit('mkent: %s is not a PE image' % path)
    pe = struct.unpack_from('<I', b, 0x3C)[0]
    if b[pe:pe + 4] != b'PE\0\0':
        sys.exit('mkent: %s has no PE header' % path)
    nsec = struct.unpack_from('<H', b, pe + 6)[0]
    opt = pe + 24
    magic = struct.unpack_from('<H', b, opt)[0]
    ddir = opt + (112 if magic == 0x20B else 96)
    erva, esz = struct.unpack_from('<II', b, ddir)
    if erva == 0 or esz == 0:
        sys.exit('mkent: %s exports nothing' % path)

    sec = []
    at = opt + struct.unpack_from('<H', b, pe + 20)[0]
    for i in range(nsec):
        h = at + i * 40
        vsz, va, rsz, ptr = struct.unpack_from('<IIII', b, h + 8)
        sec.append((va, max(vsz, rsz), ptr))

    def off(rva):
        for va, sz, ptr in sec:
            if va <= rva < va + sz:
                return ptr + (rva - va)
        sys.exit('mkent: rva %#x is in no section' % rva)

    e = off(erva)
    nname = struct.unpack_from('<I', b, e + 24)[0]
    names = struct.unpack_from('<I', b, e + 32)[0]
    out = []
    for i in range(nname):
        rva = struct.unpack_from('<I', b, off(names) + i * 4)[0]
        p = off(rva)
        out.append(b[p:b.index(b'\0', p)].decode('ascii'))
    return out


def pe_version(path):
    b = open(path, 'rb').read()
    at = b.find(b'\xbd\x04\xef\xfe')
    if at < 0:
        return os.path.basename(path)
    ms, ls = struct.unpack_from('<II', b, at + 8)
    fix = '%u.%u.%u.%u' % (ms >> 16, ms & 0xffff, ls >> 16, ls & 0xffff)

    k = 'FileDescription'.encode('utf-16-le') + b'\0\0'
    at = b.find(k)
    if at < 0:
        return fix
    p = at + len(k)
    p += (4 - p % 4) % 4
    e = p
    while e + 2 <= len(b) and b[e:e + 2] != b'\0\0':
        e += 2
    return '%s (%s)' % (b[p:e].decode('utf-16-le', 'replace').strip(), fix)


def hsa_decls(d):
    out = []
    for f in HSAHDR:
        p = os.path.join(d, f)
        if not os.path.exists(p):
            sys.exit('mkent: no %s under %s' % (f, d))
        s = open(p, encoding='utf-8', errors='replace').read()
        s = s.replace('\r', '').replace('\n', ' ')
        for m in re.finditer(r'([A-Za-z_][A-Za-z0-9_]*)\s+HSA_API\s+'
                             r'([A-Za-z_][A-Za-z0-9_]*)\s*\(', s):
            out.append((m.group(1), m.group(2)))
    return out


KEEP = ('LT_CBL', 'LT_CBR')

CRV = ('__cudaRegisterFatBinaryEnd', '__cudaRegisterFunction',
       '__cudaRegisterHostVar', '__cudaRegisterManagedVar',
       '__cudaRegisterUnifiedTable', '__cudaRegisterVar',
       '__cudaUnregisterFatBinary')
CRP = ('__cudaRegisterFatBinary',)
CRS = ('cudaGetErrorName', 'cudaGetErrorString')

NL = chr(10)
BS = chr(92)


def carry(path):
    s = open(path, encoding='utf-8', newline='').read()
    out = []
    for b in KEEP:
        pat = '^#define ' + b + BS + '(X' + BS + ') ?.*?(?=' + NL + NL + ')'
        m = re.search(pat, s, re.S | re.M)
        if m is None:
            sys.exit('mkent: %s has no %s block to carry through'
                     % (path, b))
        out.append(m.group(0) + NL)
    return out


def blocks(path):
    s = open(path, encoding='utf-8', newline='').read()
    pat = ('^#define (LT_[A-Z0-9]+)' + re.escape('(X) ') + BS + BS + NL
           + '((?:.*' + BS + BS + NL + ')*.*)$')
    out = {}
    for m in re.finditer(pat, s, re.M):
        out[m.group(1)] = re.findall(r'X\(([A-Za-z0-9_]+)\)', m.group(2))
    return out


def stamp(path, name):
    s = open(path, encoding='utf-8', newline='').read()
    m = re.search('^#define ' + name + r'\s+"([^"]*)"$', s, re.M)
    return m.group(1) if m else ''


def cdefined(path):
    s = open(path, encoding='utf-8', newline='').read().split(NL)
    RET = ('cudaError_t', 'void', 'void **', 'unsigned', 'const char *')
    out = set()
    for i, l in enumerate(s):
        m = re.match(r'^((?:__)?cuda[A-Za-z0-9_]*)\(', l)
        if m and i > 0 and s[i - 1].strip() in RET:
            out.add(m.group(1))
    return out


def defined(path, pfx):
    s = open(path, encoding='utf-8', newline='').read().split('\n')
    RET = ('CUresult', 'hsa_status_t', 'uint64_t', 'void', 'uint32_t',
           'hsa_signal_value_t')
    out = set()
    for i, l in enumerate(s):
        m = re.match(r'^(' + pfx + r'[A-Za-z0-9_]*)\(', l)
        if m and i > 0 and s[i - 1].strip() in RET:
            out.add(m.group(1))
    return out


def blk(name, names):
    o = ['#define ' + name + '(X) ' + BS]
    for i, n in enumerate(names):
        o.append('    X(' + n + ')' + ('' if i == len(names) - 1 else ' ' + BS))
    return '\n'.join(o) + '\n'


HDR = u'''/*
 * lt_ent.h \u2014 every entry point the shims export, and the register that
 * counts them. The names come from the installed driver's export table, the
 * installed CUDA runtime's export table and from the HSA headers, so a guest
 * program links against the whole surface.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_ENT_H
#define LT_ENT_H

#include "lt.h"
#include <stdio.h>

/* ---- Which library the names were cut from ---- */

#define LT_ENT_DRV "{drv}"
#define LT_ENT_CRT "{crt}"

/* ---- Which library, and whether it is real ---- */

#define LT_A_CU    0u
#define LT_A_HSA   1u
#define LT_A_CBL   2u
#define LT_A_CRT   3u

#define LT_E_LIVE  0u
#define LT_E_STUB  1u

/* ---- CUDA ---- */

{cul}
{cur}
/* ---- HSA ---- */

{hsl}
{hsr}
{hsrv}
{hsr6}
{hsr3}
{hsrs}
/* ---- cuBLAS ---- */

{cbl}
{cbr}
/* ---- CUDA runtime ---- */

{crl}
{crr}
{crs}
{crv}
{crp}
/* ---- One index per name ---- */

#define LT_EIDX(nm) LT_I_##nm,

enum {{
    LT_CUL(LT_EIDX)
    LT_CUR(LT_EIDX)
    LT_HSL(LT_EIDX)
    LT_HSR(LT_EIDX)
    LT_HSRV(LT_EIDX)
    LT_HSR6(LT_EIDX)
    LT_HSR3(LT_EIDX)
    LT_HSRS(LT_EIDX)
    LT_CBL(LT_EIDX)
    LT_CBR(LT_EIDX)
    LT_CRL(LT_EIDX)
    LT_CRR(LT_EIDX)
    LT_CRS(LT_EIDX)
    LT_CRV(LT_EIDX)
    LT_CRP(LT_EIDX)
    LT_ENT_N
}};

/* ---- src/dev ---- */

void        lt_ezro(void);
void        lt_erec(uint32_t id);
void        lt_eask(uint32_t id);
void        lt_eukn(const char *nm);
void        lt_ecar(uint32_t sass, const char *nm);
int         lt_erej(uint32_t id);
void        lt_erj0(uint32_t id);
uint32_t    lt_en(void);
const char *lt_enm(uint32_t id);
uint32_t    lt_ecnt(uint32_t id);
uint32_t    lt_eref(uint32_t id);
uint32_t    lt_ewnt(uint32_t id);
uint32_t    lt_esta(uint32_t id);
uint32_t    lt_eapi(uint32_t id);
int         lt_efnd(const char *name);
int         lt_eadr(uint32_t id, void **out);
void        lt_edmp(FILE *f);
int         lt_esav(const char *path);

#endif /* LT_ENT_H */
'''

READ = ('lt_hnam', 'lt_ezro', 'lt_en', 'lt_enm', 'lt_ecnt', 'lt_eref',
        'lt_ewnt', 'lt_esta', 'lt_eapi', 'lt_efnd', 'lt_esav')

HSRET = ('hsa_status_t', 'void', 'uint64_t', 'uint32_t', 'hsa_signal_value_t')
HSBLK = ('LT_HSR', 'LT_HSRV', 'LT_HSR6', 'LT_HSR3', 'LT_HSRS')

ENTH = 'include/lt_ent.h'
DEFS = ('src/dev/api/latimer.def', 'src/dev/api/hsa.def',
        'src/dev/api/cudart.def', 'src/dev/api/cublas.def')


def cusplit(cu, have):
    miss = have - set(cu)
    if miss:
        sys.exit('mkent: src/dev defines names the driver does not export: %s'
                 % ' '.join(sorted(miss)))
    return ([n for n in cu if n in have], [n for n in cu if n not in have])


def crsplit(crt, live):
    miss = live - set(crt)
    if miss:
        sys.exit('mkent: src/dev defines runtime names cudart does not export:'
                 ' %s' % ' '.join(sorted(miss)))
    rest = [n for n in crt if n not in live]
    return {'LT_CRL': [n for n in crt if n in live],
            'LT_CRR': [n for n in rest if n not in CRV + CRP + CRS],
            'LT_CRS': [n for n in rest if n in CRS],
            'LT_CRV': [n for n in rest if n in CRV],
            'LT_CRP': [n for n in rest if n in CRP]}


def hssplit(hs, hhav):
    miss = hhav - set(n for _, n in hs)
    if miss:
        sys.exit('mkent: src/dev defines HSA names no header declares: %s'
                 % ' '.join(sorted(miss)))
    byret = {}
    for r, n in hs:
        byret.setdefault(r, []).append(n)
    odd = set(byret) - set(HSRET)
    if odd:
        sys.exit('mkent: no stub shape for return type %s' % ' '.join(odd))
    out = {'LT_HSL': sorted(n for _, n in hs if n in hhav)}
    for b, r in zip(HSBLK, HSRET):
        out[b] = sorted(n for n in byret.get(r, []) if n not in hhav)
    return out


def gather(a, old):
    """An input that is not on this machine leaves its lists as the committed
    file already has them, so what is checked is what was actually read."""
    g = dict(old)
    got = []

    have = defined(os.path.join(ROOT, 'src/dev/api/lt_dev.c'), 'cu')
    hhav = defined(os.path.join(ROOT, 'src/dev/api/lt_hsa.c'), 'hsa_')
    live = cdefined(os.path.join(ROOT, 'src/dev/api/lt_crt.c'))

    if a.driver and os.path.exists(a.driver):
        cu = sorted(n for n in set(pe_exports(a.driver))
                    if n.startswith('cu') and not SKIP.match(n))
        g['LT_CUL'], g['LT_CUR'] = cusplit(cu, have)
        g['LT_ENT_DRV'] = pe_version(a.driver)
        got.append('driver')
    if a.cudart and os.path.exists(a.cudart):
        crt = sorted(n for n in set(pe_exports(a.cudart))
                     if n.startswith('cuda') or n.startswith('__cuda'))
        g.update(crsplit(crt, live))
        g['LT_ENT_CRT'] = pe_version(a.cudart)
        got.append('runtime')
    if a.hsa and os.path.isdir(a.hsa):
        g.update(hssplit(hsa_decls(a.hsa), hhav))
        got.append('hsa headers')

    return g, got, (have, hhav, live)


def render(g, cbl, cbr):
    o = {}
    f = dict((k.lower()[3:], blk(k, v)) for k, v in g.items()
             if isinstance(v, list) and k not in KEEP)
    o[ENTH] = HDR.format(drv=g['LT_ENT_DRV'], crt=g['LT_ENT_CRT'],
                         cbl=cbl, cbr=cbr, **f)
    o[DEFS[0]] = deft(g['LT_CUL'] + g['LT_CUR'],
                      ['lt_dheap', 'lt_dused'] + list(READ))
    o[DEFS[1]] = deft(g['LT_HSL'] + sum((g[b] for b in HSBLK), []),
                      ['lt_aheap', 'lt_aused'] + list(READ))
    o[DEFS[2]] = deft(g['LT_CRL'] + g['LT_CRR'] + g['LT_CRS'] + g['LT_CRV']
                      + g['LT_CRP'], list(READ))
    o[DEFS[3]] = deft(g['LT_CBL'] + g.get('LT_CBR', []), list(READ))
    return o


def deft(names, extra):
    return 'EXPORTS\n' + ''.join(n + '\n' for n in names + extra)


def old(path):
    b = blocks(path)
    b['LT_ENT_DRV'] = stamp(path, 'LT_ENT_DRV')
    b['LT_ENT_CRT'] = stamp(path, 'LT_ENT_CRT')
    return b


def moved(g, o, keys):
    d = []
    for k in keys:
        add = [n for n in g[k] if n not in o.get(k, [])]
        rm = [n for n in o.get(k, []) if n not in g[k]]
        if add:
            d.append((k, 'gains', add))
        if rm:
            d.append((k, 'loses', rm))
    return d


def say(d):
    for k, verb, names in d:
        print('    %s %s %u:' % (k, verb, len(names)))
        line = ''
        for n in names:
            if len(line) + len(n) > 66:
                print('      ' + line)
                line = ''
            line += (' ' if line else '') + n
        print('      ' + line)


def drift(g, o, stem, keys, what):
    """A list cut from an unpinned input, against what is committed."""
    d = moved(g, o, keys)
    if not d:
        print('  clean, %s' % g[stem])
        return 0
    if g[stem] == o[stem]:
        print('  %s is still %s, so this is an edit and not drift:'
              % (what, g[stem]))
        say(d)
        return 1
    print('  cut from %s, here is %s, so:'
          % (o[stem] or 'nothing recorded', g[stem]))
    say(d)
    return 0


def check(a):
    o = old(os.path.join(ROOT, ENTH))
    g, got, (have, hhav, live) = gather(a, o)
    bad = 0

    print('[ent] the live list is what src/dev defines')
    for k, s, f in (('LT_CUL', have, 'lt_dev.c'),
                    ('LT_HSL', hhav, 'lt_hsa.c'),
                    ('LT_CRL', live, 'lt_crt.c')):
        for n in sorted(set(o[k]) - s):
            print('  %s names %s and %s does not define it' % (k, n, f))
            bad = 1
        for n in sorted(s - set(o[k])):
            print('  %s defines %s and %s does not name it' % (f, n, k))
            bad = 1
    if not bad:
        print('  clean, cu %u, hsa %u, crt %u'
              % (len(have), len(hhav), len(live)))

    print('[ent] the CUDA names are what the installed driver exports')
    if 'driver' in got:
        bad |= drift(g, o, 'LT_ENT_DRV', ('LT_CUL', 'LT_CUR'), 'the driver')
    else:
        print('  skipped, no driver at %s' % a.driver)

    print('[ent] the runtime names are what the installed cudart exports')
    if 'runtime' in got:
        bad |= drift(g, o, 'LT_ENT_CRT',
                     ('LT_CRL', 'LT_CRR', 'LT_CRS', 'LT_CRV', 'LT_CRP'),
                     'the runtime')
    else:
        print('  skipped, set LT_CUDART to the installed cudart64_12.dll')

    print('[ent] the HSA names are what the headers declare')
    if 'hsa headers' in got:
        d = moved(g, o, ('LT_HSL',) + HSBLK)
        if d:
            print('  the headers are a checkout, so this is an edit:')
            say(d)
            bad = 1
        else:
            print('  clean, %u names'
                  % sum(len(g[k]) for k in ('LT_HSL',) + HSBLK))
    else:
        print('  skipped, no HSA headers under %s' % (a.hsa or 'LT_DOCS, which is not set'))

    print('[ent] the header and the four .def files hold the same names')
    txt = render(o, *carry(os.path.join(ROOT, ENTH)))
    n = 0
    for p, s in sorted(txt.items()):
        if open(os.path.join(ROOT, p), encoding='utf-8',
                newline='').read() == s:
            n += 1
            continue
        print('  %s is not what mkent produces' % p)
        bad = 1
    if n == len(txt):
        print('  clean, %u files' % n)

    return bad


def write(a):
    if not a.cudart:
        sys.exit('mkent: set LT_CUDART to the installed cudart64_12.dll, or'
                 ' pass --cudart')
    for p in (a.driver, a.cudart, a.hsa):
        if not os.path.exists(p):
            sys.exit('mkent: %s is not here, so the whole surface cannot be'
                     ' written' % p)

    g, _, _ = gather(a, old(os.path.join(ROOT, ENTH)))
    for p, s in render(g, *carry(os.path.join(ROOT, ENTH))).items():
        with open(os.path.join(ROOT, p), 'w', encoding='utf-8',
                  newline='\n') as f:
            f.write(s)

    print('mkent: cu %u real %u refused, hsa %u real %u refused, '
          'crt %u real %u refused'
          % (len(g['LT_CUL']), len(g['LT_CUR']), len(g['LT_HSL']),
             sum(len(g[b]) for b in HSBLK),
             len(g['LT_CRL']), sum(len(g[b]) for b in
                                   ('LT_CRR', 'LT_CRS', 'LT_CRV', 'LT_CRP'))))
    return 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--driver', default=DRIVER)
    ap.add_argument('--cudart', default=CUDART)
    ap.add_argument('--hsa', default=HSADIR)
    ap.add_argument('--check', action='store_true')
    a = ap.parse_args()
    if not a.hsa and not a.check:
        sys.exit('mkent: set LT_DOCS to the document shelf, or pass --hsa')
    sys.exit(check(a) if a.check else write(a))


main()
