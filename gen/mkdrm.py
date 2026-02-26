#!/usr/bin/env python3
# mkdrm.py -- emit spec/kfd/drm.spec from the kernel's own DRM uapi headers.
# Request numbers, struct sizes and field offsets are measured by compiling a
# probe against the headers named below, the way gen/mkkfd.py does for KFD.
#
#   python3 gen/mkdrm.py [/usr/include/drm] > spec/kfd/drm.spec

import os
import re
import subprocess
import sys
import tempfile

DIR = sys.argv[1] if len(sys.argv) > 1 else "/usr/include/drm"
LIBDRM = sys.argv[2] if len(sys.argv) > 2 else ""

PACKETS = [("version", "drm_version"), ("client", "drm_client"),
           ("info", "drm_amdgpu_info"), ("device", "drm_amdgpu_info_device")]

UNION = {"drm_amdgpu_info": [("return_pointer", "return_pointer"),
                             ("return_size", "return_size"),
                             ("query", "query"),
                             ("mmr_dword_offset", "read_mmr_reg.dword_offset"),
                             ("mmr_count", "read_mmr_reg.count"),
                             ("mmr_instance", "read_mmr_reg.instance"),
                             ("mmr_flags", "read_mmr_reg.flags")]}

CONST = [("drm.h", r"#define (DRM_IOCTL_VERSION|DRM_IOCTL_GET_CLIENT|DRM_COMMAND_BASE|DRM_IOCTL_BASE)\b"),
         ("amdgpu_drm.h", r"#define (DRM_AMDGPU_\w+)\s+0x"),
         ("amdgpu_drm.h", r"#define (DRM_IOCTL_AMDGPU_INFO)\b"),
         ("amdgpu_drm.h", r"#define (AMDGPU_INFO_\w+)\s+0x"),
         ("amdgpu_drm.h", r"#define (AMDGPU_INFO_MMR_\w+)\s+"),
         ("amdgpu_drm.h", r"#define (AMDGPU_FAMILY_\w+)\s+\d"),
         ("amdgpu_drm.h", r"#define (AMDGPU_IDS_FLAGS_\w+)\s+0x")]

FIELD = re.compile(r"^(__[us]\d+|int|char\s*\*|unsigned long|__kernel_size_t)\s*(\w+)((\[\d+\])*)$")
SDEF = re.compile(r"\nstruct (drm_\w+) \{\n(.*?)\n\};", re.S)


def read(name):
    with open(os.path.join(DIR, name), "r", encoding="utf-8") as f:
        return f.read()


def fields(name, body):
    body = re.sub(r"/\*.*?\*/", " ", body, flags=re.S)
    out = []
    for raw in body.split(";"):
        d = " ".join(raw.split())
        if not d:
            continue
        g = FIELD.match(d)
        if not g:
            sys.exit("mkdrm: %s: cannot read field %r" % (name, d))
        n = 1
        for x in re.findall(r"\[(\d+)\]", g.group(3)):
            n *= int(x)
        out.append((g.group(2), n))
    return out


def cname(n):
    if n.startswith("DRM_IOCTL_"):
        return "ioctl_" + n[10:].lower()
    for p in ("DRM_", "AMDGPU_"):
        if n.startswith(p):
            return n[len(p):].lower()
    return n.lower()


def pads(o, pk, at, end, npad):
    while at < end:
        for w in (8, 4, 2, 1):
            if end - at >= w and at % w == 0:
                o("field  %-8s %-28s %5d %4d\n" % (pk, "pad%d" % npad, at, w))
                npad += 1
                at += w
                break
    return npad


def probe(sts, consts):
    src = ["#include <stddef.h>", "#include <stdio.h>", "#include <sys/ioctl.h>",
           "#include <drm/drm.h>", "#include <drm/amdgpu_drm.h>", "int main(void) {"]
    for pk, sn in PACKETS:
        src.append('  printf("P %s %%lu\\n", (unsigned long)sizeof(struct %s));' % (pk, sn))
        if sn in UNION:
            for fn, path in UNION[sn]:
                src.append('  printf("F %s %s %%lu %%lu\\n", (unsigned long)offsetof(struct %s, %s),'
                           ' (unsigned long)sizeof(((struct %s *)0)->%s));' % (pk, fn, sn, path, sn, path))
            continue
        for fn, n in fields(sn, sts[sn]):
            if n == 1:
                src.append('  printf("F %s %s %%lu %%lu\\n", (unsigned long)offsetof(struct %s, %s),'
                           ' (unsigned long)sizeof(((struct %s *)0)->%s));' % (pk, fn, sn, fn, sn, fn))
            else:
                src.append('  for (int i = 0; i < %d; i++) printf("F %s %s_%%d %%lu %%lu\\n", i,'
                           ' (unsigned long)(offsetof(struct %s, %s) + (size_t)i * (sizeof(((struct %s *)0)->%s) / %d)),'
                           ' (unsigned long)(sizeof(((struct %s *)0)->%s) / %d));'
                           % (n, pk, fn, sn, fn, sn, fn, n, sn, fn, n))
    for c in consts:
        src.append('  printf("C %s %%lu\\n", (unsigned long)(%s));' % (c, c))
    src.append("  return 0;")
    src.append("}")
    d = tempfile.mkdtemp()
    c, x = os.path.join(d, "p.c"), os.path.join(d, "p")
    with open(c, "w", encoding="utf-8") as f:
        f.write("\n".join(src) + "\n")
    subprocess.run(["cc", "-std=c99", "-Wall", "-Werror", "-I", os.path.dirname(DIR), "-o", x, c], check=True)
    return subprocess.run([x], check=True, capture_output=True, text=True).stdout


def tag():
    try:
        v = subprocess.run(["dpkg-query", "-W", "-f=${Version}", "linux-libc-dev"],
                           check=True, capture_output=True, text=True).stdout.strip()
        return "libc-dev-" + v
    except (OSError, subprocess.CalledProcessError):
        return "unversioned"


def ltag():
    if not LIBDRM:
        return ""
    with open(os.path.join(LIBDRM, "meson.build"), "r", encoding="utf-8") as f:
        m = re.search(r"version : '([0-9.]+)'", f.read())
    return "+libdrm-" + (m.group(1) if m else "unversioned") + "-amdgpu_gpu_info.c"


def main():
    txt = {n: read(n) for n in ("drm.h", "amdgpu_drm.h")}
    sts = {}
    for n in txt.values():
        for m in SDEF.finditer(n):
            sts[m.group(1)] = m.group(2)
    consts = []
    for fn, pat in CONST:
        for m in re.finditer(pat, txt[fn]):
            if m.group(1) not in consts:
                consts.append(m.group(1))

    sz, fl, cv = {}, {}, {}
    for ln in probe(sts, consts).split("\n"):
        w = ln.split()
        if not w:
            continue
        if w[0] == "P":
            sz[w[1]] = int(w[2])
        elif w[0] == "F":
            fl.setdefault(w[1], []).append((w[2], int(w[3]), int(w[4])))
        elif w[0] == "C":
            cv[w[1]] = int(w[2])

    o = sys.stdout.write
    o("# The DRM render node surface libdrm and ROCr reach: the version and\n")
    o("# client structs from drm.h, the amdgpu info request and its device\n")
    o("# answer from amdgpu_drm.h. Measured by gen/mkdrm.py compiling a probe\n")
    o("# against the headers named below; a gap a struct leaves is a pad field.\n\n")
    o("isa     kfd\nformat  aql\nsource  linux-drm.h+amdgpu_drm.h-%s%s\n\n" % (tag(), ltag()))
    for pk, _sn in PACKETS:
        o("packet %-8s %5d\n" % (pk, sz[pk]))
        at, npad = 0, 0
        for fn, off, wd in sorted(fl[pk], key=lambda t: t[1]):
            npad = pads(o, pk, at, off, npad)
            o("field  %-8s %-28s %5d %4d\n" % (pk, fn, off, wd))
            at = off + wd
        pads(o, pk, at, sz[pk], npad)
        o("\n")
    for c in consts:
        o("const  %-36s 0x%08x\n" % (cname(c), cv[c]))
    if LIBDRM:
        with open(os.path.join(LIBDRM, "amdgpu/amdgpu_gpu_info.c"), "r", encoding="utf-8") as f:
            m = re.search(r"amdgpu_read_mm_registers\(dev, (0x[0-9a-f]+), 1, 0xffffffff, 0,\s*&dev->info.gb_addr_cfg\)",
                          f.read())
        if not m:
            sys.exit("mkdrm: libdrm does not read gb_addr_cfg where expected")
        o("const  %-36s %s\n" % ("mmr_gb_addr_config", m.group(1)))


main()
