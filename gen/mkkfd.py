#!/usr/bin/env python3
# mkkfd.py -- emit spec/kfd/ioctl.spec from the kernel's own uapi header.
# Request numbers, struct sizes and field offsets are measured by compiling a
# probe against the header named below, never transcribed, so the spec carries
# what that kernel actually says and records which kernel said it.
#
# A struct built out of a union has no flat field list and gets none. The
# request number and the size are still measured, which is all the dispatch
# needs to name it and refuse it.
#
#   python3 gen/mkkfd.py [/usr/include/linux/kfd_ioctl.h] > spec/kfd/ioctl.spec

import os
import re
import subprocess
import sys
import tempfile

HDR = sys.argv[1] if len(sys.argv) > 1 else "/usr/include/linux/kfd_ioctl.h"

WANT = ("KFD_IOC_QUEUE_TYPE_", "KFD_IOC_CACHE_POLICY_", "KFD_IOC_ALLOC_MEM_FLAGS_",
        "KFD_IOC_EVENT_", "KFD_SIGNAL_EVENT_LIMIT", "KFD_MAX_QUEUE_",
        "KFD_RUNTIME_ENABLE_MODE_")

DIRS = {"AMDKFD_IO": "none", "AMDKFD_IOR": "r", "AMDKFD_IOW": "w", "AMDKFD_IOWR": "rw"}

FIELD = re.compile(r"^(__[us]\d+|char|struct\s+\w+)\s+(\w+)(\[(\w*)\])?$")

SDEF = re.compile(r"\nstruct (kfd_\w+) \{\n(.*?)\n\};", re.S)

IDEF = re.compile(r"#define AMDKFD_IOC_(\w+)\s*\\?\s*\n?\s*"
                  r"(AMDKFD_IOW?R?)\((0x[0-9A-Fa-f]+),\s*\\?\s*\n?\s*struct (\w+)\)")

CDEF = re.compile(r"^#define (KFD_\w+)\s+(0x[0-9A-Fa-f]+|\d+|\(1 << \d+\))\s*$", re.M)


def read(path):
    with open(path, "r", encoding="utf-8") as f:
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
            sys.exit("mkkfd: %s: cannot read field %r" % (name, d))
        out.append((g.group(2), g.group(4) == ""))
    return out


def structs(txt, want):
    out = {}
    for m in SDEF.finditer(txt):
        if m.group(1) not in want:
            continue
        if "union" in m.group(2):
            out[m.group(1)] = None
        else:
            out[m.group(1)] = fields(m.group(1), m.group(2))
    return out


def ioctls(txt):
    return [(m.group(1).lower(), DIRS[m.group(2)], int(m.group(3), 16), m.group(4))
            for m in IDEF.finditer(txt)]


def consts(txt):
    return [m.group(1) for m in CDEF.finditer(txt)
            if any(m.group(1).startswith(w) for w in WANT)]


def probe(sts, iocs, cs):
    src = ["#include <linux/kfd_ioctl.h>", "#include <stddef.h>", "#include <stdio.h>",
           "int main(void) {"]
    for nm, _dr, _nr, sn in iocs:
        src.append('  printf("I %s %%lu %%lu\\n", (unsigned long)sizeof(struct %s),'
                   ' (unsigned long)AMDKFD_IOC_%s);' % (nm, sn, nm.upper()))
        for fn, flex in sts[sn] or []:
            w = "0" if flex else "sizeof(((struct %s *)0)->%s)" % (sn, fn)
            src.append('  printf("F %s %s %%lu %%lu\\n", (unsigned long)offsetof(struct %s, %s),'
                       ' (unsigned long)(%s));' % (nm, fn, sn, fn, w))
    for cn in cs:
        src.append('  printf("C %s %%lu\\n", (unsigned long)(unsigned int)(%s));' % (cn, cn))
    src.append("  return 0;")
    src.append("}")
    d = tempfile.mkdtemp()
    c, x = os.path.join(d, "p.c"), os.path.join(d, "p")
    with open(c, "w", encoding="utf-8") as f:
        f.write("\n".join(src) + "\n")
    subprocess.run(["cc", "-std=c99", "-Wall", "-Werror", "-o", x, c], check=True)
    return subprocess.run([x], check=True, capture_output=True, text=True).stdout


def main():
    txt = read(HDR)
    mj = re.search(r"#define KFD_IOCTL_MAJOR_VERSION (\d+)", txt).group(1)
    mn = re.search(r"#define KFD_IOCTL_MINOR_VERSION (\d+)", txt).group(1)
    iocs, cs = ioctls(txt), consts(txt)
    if not iocs:
        sys.exit("mkkfd: no ioctls found in " + HDR)
    sts = structs(txt, set(s for _n, _d, _r, s in iocs))
    sz, rq, fl, cv = {}, {}, {}, {}
    for ln in probe(sts, iocs, cs).split("\n"):
        w = ln.split()
        if not w:
            continue
        if w[0] == "I":
            sz[w[1]], rq[w[1]] = int(w[2]), int(w[3])
        elif w[0] == "F":
            fl.setdefault(w[1], []).append((w[2], int(w[3]), int(w[4])))
        elif w[0] == "C":
            cv[w[1]] = int(w[2])

    o = sys.stdout.write
    o("# The KFD ioctl surface. Request numbers, struct sizes and field offsets\n")
    o("# were measured by gen/mkkfd.py compiling a probe against the header named\n")
    o("# below, so nothing here was read off a page and typed in. An ioctl whose\n")
    o("# argument is a union carries no field lines and cannot be answered.\n\n")
    o("isa     kfd\nformat  kfd\nsource  linux-kfd_ioctl.h-%s.%s\n\n" % (mj, mn))
    o("version %s %s\n\n" % (mj, mn))
    for nm, dr, nr, _sn in iocs:
        o("ioctl %-26s 0x%02x %-4s %5d 0x%08x\n" % (nm, nr, dr, sz[nm], rq[nm]))
    o("\n")
    for nm, _dr, _nr, _sn in iocs:
        for fn, off, w in fl.get(nm, []):
            o("field %-26s %-30s %4d %4d\n" % (nm, fn, off, w))
    o("\n")
    for cn in cs:
        o("const %-38s 0x%08x\n" % (cn.lower(), cv[cn]))


main()
