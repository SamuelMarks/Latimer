#!/usr/bin/env python3
# mkreg.py -- emit spec/reg/*.spec from the kernel's own headers.
# Register offsets and field masks are read out of the asic_reg headers,
# packet and descriptor layouts are measured by compiling a probe against the
# header that declares them, and PM4 opcodes come out of nvd.h. A want file
# says which names the model takes; nothing is typed in from memory.
#
#   python3 gen/mkreg.py regs <tree> <commit> spec/reg/gc11.want   > spec/reg/gc11.spec
#   python3 gen/mkreg.py pkt  <tree> <commit> spec/reg/mes11.want  > spec/reg/mes11.spec
#   python3 gen/mkreg.py pm4  <tree> <commit> spec/reg/pm4.want    > spec/reg/pm4.spec

import os
import re
import subprocess
import sys
import tempfile

ROOT = "drivers/gpu/drm/amd/"


def read(path):
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        return f.read()


def want(path):
    out = []
    for ln in read(path).split("\n"):
        ln = ln.split("#", 1)[0].strip()
        if ln:
            out.append(ln.split())
    return out


def die(msg):
    sys.exit("mkreg: " + msg)


# ---- Registers ----

RDEF = re.compile(r"^#define reg(\w+)\s+(0x[0-9a-fA-F]+)\s*$", re.M)
RDEFV = re.compile(r"^#define reg(\w+)_DEFAULT\s+(0x[0-9a-fA-F]+)\s*$", re.M)
RIDX = re.compile(r"^#define reg(\w+)_BASE_IDX\s+(\d+)\s*$", re.M)
FSH = re.compile(r"^#define (\w+)__(\w+)__SHIFT\s+(0x[0-9a-fA-F]+)\s*$", re.M)
FMK = re.compile(r"^#define (\w+)__(\w+)_MASK\s+(0x[0-9a-fA-F]+)L?\s*$", re.M)


def regs(tree, commit, wpath):
    blk = None
    offh = maskh = defh = None
    picks = []
    for w in want(wpath):
        if w[0] == "block":
            blk = w[1:5]
        elif w[0] == "offset":
            offh = w[1]
        elif w[0] == "mask":
            maskh = w[1]
        elif w[0] == "default":
            defh = w[1]
        elif w[0] in ("s", "p", "w"):
            picks.append(w)
        else:
            die("%s: unexpected %s" % (wpath, w[0]))
    if blk is None or offh is None or maskh is None:
        die(wpath + ": needs block, offset and mask lines")
    otxt = read(os.path.join(tree, ROOT, offh))
    mtxt = read(os.path.join(tree, ROOT, maskh))
    dv = {}
    if defh is not None:
        dtxt = read(os.path.join(tree, ROOT, defh))
        dv = {m.group(1): int(m.group(2), 16) for m in RDEFV.finditer(dtxt)}
    order = []
    off = {}
    for m in RDEF.finditer(otxt):
        if m.group(1) not in off:
            order.append(m.group(1))
        off[m.group(1)] = int(m.group(2), 16)
    idx = {m.group(1): int(m.group(2)) for m in RIDX.finditer(otxt)}
    sh = {}
    for m in FSH.finditer(mtxt):
        sh.setdefault(m.group(1), []).append((m.group(2), int(m.group(3), 16)))
    mk = {}
    for m in FMK.finditer(mtxt):
        mk[(m.group(1), m.group(2))] = int(m.group(3), 16)

    rows = []
    for w in picks:
        if len(w) == 4 and w[1] == "range":
            if w[2] not in off or w[3] not in off:
                die("%s: range end %s or %s is not in %s" % (wpath, w[2], w[3], offh))
            a, b = order.index(w[2]), order.index(w[3])
            if a > b:
                die("%s: range %s..%s runs backwards" % (wpath, w[2], w[3]))
            names = order[a:b + 1]
        elif len(w) == 2:
            names = [w[1]]
        else:
            die("%s: cannot read %r" % (wpath, w))
        for n in names:
            if n not in off:
                die("%s: %s is not in %s" % (wpath, n, offh))
            if n not in idx:
                die("%s: %s has no BASE_IDX" % (wpath, n))
            rows.append((w[0], n, idx[n], off[n]))

    seen = set()
    o = sys.stdout.write
    o("# %s %s.%s.%s registers the model names, offsets and fields read out of\n" % tuple(blk))
    o("# the kernel's own asic_reg headers by gen/mkreg.py. Kind s carries\n")
    o("# semantics, p is plain storage, w refuses by name.\n\n")
    o("isa     reg\nformat  reg\n")
    o("source  linux-%s+%s@%s\n\n" % (os.path.basename(offh), os.path.basename(maskh), commit))
    if defh is not None:
        o("reset   %s\n" % os.path.basename(defh))
    o("block   %s %s %s %s\n\n" % tuple(blk))
    rows = [r for r in rows if not (r[1] in seen or seen.add(r[1]))]
    for k, n, i, v in rows:
        o("reg     %-52s %d 0x%04x %s 0x%08x\n" % (n, i, v, k, dv.get(n, 0)))
    o("\n")
    for k, n, i, v in rows:
        for f, s in sorted(sh.get(n, []), key=lambda t: t[1]):
            if (n, f) not in mk:
                continue
            m = mk[(n, f)] >> s
            wd = 0
            while (m >> wd) & 1:
                wd += 1
            if m != (1 << wd) - 1 or wd == 0:
                continue
            o("bits    %-52s %-40s %2d %2d\n" % (n, f, s, wd))


# ---- Packets and descriptors, measured ----

def pkt(tree, commit, wpath):
    hdr = None
    defs = []
    incs = []
    types = []
    bits = []
    enums = []
    consts = []
    flags = []
    for w in want(wpath):
        if w[0] == "header":
            hdr = w[1]
        elif w[0] == "include":
            incs.append(w[1])
        elif w[0] == "flag":
            flags.append((w[1], w[2]))
        elif w[0] == "define":
            defs.append(" ".join(w[1:]))
        elif w[0] == "type":
            types.append((w[1], w[2] + " " + w[3], w[4:]))
        elif w[0] == "bit":
            bits.append((w[1], w[2]))
        elif w[0] == "enum":
            enums.append(w[1])
        elif w[0] == "const":
            consts.append(w[1])
        else:
            die("%s: unexpected %s" % (wpath, w[0]))
    if hdr is None:
        die(wpath + ": no header line")
    path = os.path.join(tree, ROOT, hdr)
    txt = read(path)
    ctype = {t[0]: t[1] for t in types}

    src = ["#include <stdint.h>", "#include <stddef.h>", "#include <stdio.h>",
           "#include <string.h>", "#include <stdbool.h>"]
    for d in defs:
        src.append("#define " + d.replace("=", " ", 1))
    src.append('#include "%s"' % path.replace("\\", "/"))
    for i in incs:
        src.append('#include "%s"' % os.path.join(tree, ROOT, i).replace("\\", "/"))
    src.append("int main(void) {")
    for nm, ct, fields in types:
        src.append('  printf("T %s %%lu\\n", (unsigned long)sizeof(%s));' % (nm, ct))
        for f in fields:
            src.append('  printf("F %s %s %%lu %%lu\\n", (unsigned long)offsetof(%s, %s),'
                       ' (unsigned long)sizeof(((%s *)0)->%s));' % (nm, f, ct, f, ct, f))
    for nm, f in bits:
        ct = ctype[nm]
        src.append("  { %s u; uint32_t *p = (uint32_t *)&u; unsigned long i = 0, b = 0, w = 0;"
                   " memset(&u, 0, sizeof u); u.%s = 1;"
                   " while (i < sizeof u / 4 && !p[i]) i++;"
                   " while (b < 32 && !((p[i] >> b) & 1)) b++;"
                   " memset(&u, 0, sizeof u); u.%s = ~0u;"
                   " while (b + w < 32 && ((p[i] >> (b + w)) & 1)) w++;"
                   ' printf("B %s %s %%lu %%lu %%lu\\n", i * 4, b, w); }'
                   % (ct, f, f, nm, f))
    ev = re.compile(r"enum\s+(\w+)\s*\{(.*?)\}", re.S)
    enumv = {}
    for m in ev.finditer(txt):
        body = re.sub(r"/\*.*?\*/", " ", m.group(2), flags=re.S)
        names = [re.match(r"\s*(\w+)", e).group(1) for e in body.split(",") if re.match(r"\s*(\w+)", e)]
        enumv[m.group(1)] = names
    for e in enums:
        if e not in enumv:
            die("%s: enum %s is not in %s" % (wpath, e, hdr))
        for n in enumv[e]:
            src.append('  printf("C %s %%lu\\n", (unsigned long)(%s));' % (n, n))
    for c in consts:
        src.append('  printf("C %s %%lu\\n", (unsigned long)(%s));' % (c, c))
    src.append("  return 0;")
    src.append("}")

    d = tempfile.mkdtemp()
    c, x = os.path.join(d, "p.c"), os.path.join(d, "p.exe")
    with open(c, "w", encoding="utf-8") as f:
        f.write("\n".join(src) + "\n")
    subprocess.run(["gcc", "-std=gnu99", "-w", "-o", x, c], check=True)
    out = subprocess.run([x], check=True, capture_output=True, text=True).stdout

    fv = []
    fre = re.compile(r"^#define\s+(\w+)\s+\((\d+)ULL << (\d+)\)", re.M)
    for fpath, name in flags:
        ftxt = read(os.path.join(tree, ROOT, fpath))
        hit = [m for m in fre.finditer(ftxt) if m.group(1) == name]
        if not hit or hit[0].group(2) != "1":
            die("%s: %s is not a single bit in %s" % (wpath, name, fpath))
        fv.append((name.lower(), int(hit[0].group(3))))
    sz, fl, bt, cv = {}, {}, [], []
    for ln in out.split("\n"):
        w = ln.split()
        if not w:
            continue
        if w[0] == "T":
            sz[w[1]] = int(w[2])
        elif w[0] == "F":
            fl.setdefault(w[1], []).append((w[2], int(w[3]), int(w[4])))
        elif w[0] == "B":
            bt.append((w[1], w[2], int(w[3]), int(w[4]), int(w[5])))
        elif w[0] == "C":
            cv.append((w[1], int(w[2])))

    o = sys.stdout.write
    o("# Layouts out of %s, measured by gen/mkreg.py compiling a probe\n" % os.path.basename(hdr))
    o("# against the header, so every offset here is what the kernel's compiler\n")
    o("# put there. A bit line names the dword a bitfield lives in and its bits.\n\n")
    srcs = [os.path.basename(hdr)] + sorted(set(os.path.basename(f) for f, _n in flags))
    o("isa     reg\nformat  pkt\nsource  linux-%s@%s\n\n" % ("+".join(srcs), commit))
    for nm, _ct, _f in types:
        o("packet  %-20s %5d\n" % (nm, sz[nm]))
    o("\n")
    for nm, _ct, _f in types:
        for f, of, wd in fl.get(nm, []):
            o("field   %-20s %-40s %5d %3d\n" % (nm, f, of, wd))
    for nm, f, of, lo, wd in bt:
        o("field   %-20s %-40s %5d %3d\n" % (nm, f, of, 4))
    o("\n")
    for nm, f, _of, lo, wd in bt:
        o("bits    %-40s %3d %3d\n" % (nm + "_" + f, lo, wd))
    for n, lo in fv:
        o("bits    %-40s %3d %3d\n" % (n, lo, 1))
    o("\n")
    for n, v in cv:
        o("const   %-40s %d\n" % (n.lower(), v))


# ---- PM4 ----

PDEF = re.compile(r"^#define\s+(PACKET3_\w+)\s+(0x[0-9A-Fa-f]+)\s*$", re.M)
PGET = re.compile(r"^#define (CP_PACKET3?_GET_(\w+))\(h\)\s+\(\(\(h\) >> (\d+)\) & (0x[0-9A-Fa-f]+|\d+)\)", re.M)
PMSK = re.compile(r"^#\s*define\s+(\w+)\(x\)\s+\(\(\(\(unsigned\)\(x\)\) & (0x[0-9A-Fa-f]+)\) << (\d+)\)", re.M)
PSHF = re.compile(r"^#\s*define\s+(\w+)\(x\)\s+\(\(x\) << (\d+)\)", re.M)
PBIT = re.compile(r"^#\s*define\s+(\w+)\s+\((0x)?(\d+) << (\d+)\)", re.M)
EDEF = re.compile(r"^#define\s+(\w+)\s+(0x[0-9A-Fa-f]+|\d+)\s*$", re.M)


def width(m):
    w = 0
    while (m >> w) & 1:
        w += 1
    return w if m == (1 << w) - 1 else 0


def pm4(tree, commit, wpath):
    hdr = None
    events = None
    groups = []
    for w in want(wpath):
        if w[0] == "header":
            hdr = w[1]
        elif w[0] == "events":
            events = w[1:]
        elif w[0] == "dword":
            groups.append((w[1], w[2:]))
        else:
            die("%s: unexpected %s" % (wpath, w[0]))
    txt = read(os.path.join(tree, ROOT, hdr))
    ops = [(m.group(1), int(m.group(2), 16)) for m in PDEF.finditer(txt)
           if not m.group(1).endswith("_START") and not m.group(1).endswith("_END")]
    starts = [(m.group(1), int(m.group(2), 16)) for m in PDEF.finditer(txt)
              if m.group(1).endswith("_START") or m.group(1).endswith("_END")]
    gets = [(m.group(2), int(m.group(3)), width(int(m.group(4), 0))) for m in PGET.finditer(txt)]
    masked = [(m.group(1), int(m.group(3)), width(int(m.group(2), 16))) for m in PMSK.finditer(txt)]
    masked = [t for t in masked if t[2] > 0]
    shifts = {m.group(1): int(m.group(2)) for m in PSHF.finditer(txt)}
    flags = [(m.group(1), int(m.group(4)), width(int(m.group(3), 16 if m.group(2) else 10)))
             for m in PBIT.finditer(txt)]
    flags = [t for t in flags if t[2] > 0]
    evs = []
    if events:
        etxt = read(os.path.join(tree, ROOT, events[0]))
        ed = {m.group(1): int(m.group(2), 0) for m in EDEF.finditer(etxt)}
        for e in events[1:]:
            if e not in ed:
                die("%s: %s is not in %s" % (wpath, e, events[0]))
            evs.append((e, ed[e]))

    o = sys.stdout.write
    o("# PM4 as the kernel spells it, read out of %s by gen/mkreg.py. Opcodes and\n" % os.path.basename(hdr))
    o("# masked fields carry their width from the header; a field the header gives\n")
    o("# only a shift for takes its width from the next field in the same dword,\n")
    o("# and which dword that is comes from the packets the driver writes.\n\n")
    o("isa     reg\nformat  pkt\nsource  linux-%s@%s\n\n" % (os.path.basename(hdr), commit))
    o("packet  %-20s %5d\n\n" % ("header", 4))
    o("field   %-20s %-40s %5d %3d\n\n" % ("header", "word", 0, 4))
    for n, lo, wd in gets:
        o("bits    %-40s %3d %3d\n" % ("hdr_" + n.lower(), lo, wd))
    for n, lo, wd in masked:
        o("bits    %-40s %3d %3d\n" % (n.lower().replace("packet3_", "", 1), lo, wd))
    for n, lo, wd in flags:
        o("bits    %-40s %3d %3d\n" % (n.lower().replace("packet3_", "", 1), lo, wd))
    for pk, names in groups:
        here = []
        for n in names:
            key = "PACKET3_" + pk.upper() + "_" + n.upper()
            if key not in shifts:
                key = n.upper()
            if key not in shifts:
                die("%s: %s has no shift macro" % (wpath, key))
            here.append((n, shifts[key]))
        here.sort(key=lambda t: t[1])
        for i, (n, lo) in enumerate(here):
            hi = here[i + 1][1] if i + 1 < len(here) else 32
            o("bits    %-40s %3d %3d\n" % (pk + "_" + n, lo, hi - lo))
    o("\n")
    for n, v in ops:
        o("const   %-40s %d\n" % (n.lower().replace("packet3_", "op_", 1), v))
    for n, v in starts:
        o("const   %-40s %d\n" % (n.lower().replace("packet3_", "", 1), v))
    for n, v in evs:
        o("const   %-40s %d\n" % ("ev_" + n.lower(), v))


# ---- One ASIC as a list of blocks ----

ABASE = re.compile(r"^#define (\w+)_BASE__INST0_SEG(\d)\s+(0x[0-9A-Fa-f]+|\d+)", re.M)


def asic(tree, commit, wpath):
    hdr = None
    name = None
    blocks = []
    for w in want(wpath):
        if w[0] == "header":
            hdr = w[1]
        elif w[0] == "asic":
            name = w[1]
        elif w[0] == "block":
            blocks.append(w[1:])
        else:
            die("%s: unexpected %s" % (wpath, w[0]))
    if hdr is None or name is None:
        die(wpath + ": needs header and asic lines")
    txt = read(os.path.join(tree, ROOT, hdr))
    base = {}
    for m in ABASE.finditer(txt):
        base.setdefault(m.group(1), {})[int(m.group(2))] = int(m.group(3), 0)
    o = sys.stdout.write
    o("# %s as a list of blocks, the way amdgpu_discovery_set_ip_blocks reads one\n" % name)
    o("# off the discovery table. The versions are the cases that file switches on;\n")
    o("# the register bases are the layout of %s, which is the only\n" % os.path.basename(hdr))
    o("# one in the tree that the absolute constants in amdgpu_discovery.c and nvd.h\n")
    o("# agree with, and the model publishes it through its own discovery table.\n\n")
    o("isa     reg\nformat  asic\nsource  linux-%s+amdgpu_discovery.c@%s\n\n" % (os.path.basename(hdr), commit))
    o("asic    %s\n\n" % name)
    for b in blocks:
        blk, seg, hw, maj, mi, rev, f = b[0], b[1], b[2], b[3], b[4], b[5], b[6]
        if seg not in base:
            die("%s: %s has no base in %s" % (wpath, seg, hdr))
        segs = [base[seg].get(k, 0) for k in range(6)]
        o("block   %-6s %-12s %3s %3s %3s %-18s %s\n" % (blk, hw.lower(), maj, mi, rev, f,
                                                        " ".join("0x%08x" % v for v in segs)))


def main():
    sys.stdout.reconfigure(newline="\n")
    if len(sys.argv) != 5:
        die("usage: mkreg.py regs|pkt|pm4|asic <tree> <commit> <want>")
    mode, tree, commit, wpath = sys.argv[1:5]
    if mode == "regs":
        regs(tree, commit, wpath)
    elif mode == "pkt":
        pkt(tree, commit, wpath)
    elif mode == "pm4":
        pm4(tree, commit, wpath)
    elif mode == "asic":
        asic(tree, commit, wpath)
    else:
        die("unknown mode " + mode)


main()
