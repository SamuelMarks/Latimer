#!/usr/bin/env python3
# mksysf.py -- emit spec/kfd/sysfs.spec from the kernel's own kfd_sysfs.h,
# the uapi header that names every bit the topology tree can carry. Values
# are measured by compiling a probe, the way gen/mkkfd.py does.
#
#   python3 gen/mksysf.py [/usr/include/linux/kfd_sysfs.h] > spec/kfd/sysfs.spec

import os
import re
import subprocess
import sys
import tempfile

HDR = sys.argv[1] if len(sys.argv) > 1 else "/usr/include/linux/kfd_sysfs.h"
DEF = re.compile(r"^#define (HSA_\w+)\s+(\S.*)$", re.M)


def tag():
    try:
        v = subprocess.run(["dpkg-query", "-W", "-f=${Version}", "linux-libc-dev"],
                           check=True, capture_output=True, text=True).stdout.strip()
        return "libc-dev-" + v
    except (OSError, subprocess.CalledProcessError):
        return "unversioned"


def main():
    with open(HDR, "r", encoding="utf-8") as f:
        txt = f.read()
    names = [m.group(1) for m in DEF.finditer(txt)]
    src = ["#include <stdio.h>", "#include <linux/kfd_sysfs.h>", "int main(void) {"]
    for n in names:
        src.append('  printf("C %s %%lu\\n", (unsigned long)(%s));' % (n, n))
    src.append("  return 0;")
    src.append("}")
    d = tempfile.mkdtemp()
    c, x = os.path.join(d, "p.c"), os.path.join(d, "p")
    with open(c, "w", encoding="utf-8") as f:
        f.write("\n".join(src) + "\n")
    subprocess.run(["cc", "-std=c99", "-Wall", "-Werror", "-o", x, c], check=True)
    out = subprocess.run([x], check=True, capture_output=True, text=True).stdout
    cv = {}
    for ln in out.split("\n"):
        w = ln.split()
        if w and w[0] == "C":
            cv[w[1]] = int(w[2])
    o = sys.stdout.write
    o("# Every named bit and enumerator the KFD topology tree can carry, from\n")
    o("# the uapi header named below, measured by gen/mksysf.py. A mask wider\n")
    o("# than thirty-two bits is left out; nothing here reads one.\n\n")
    o("isa     kfd\nformat  aql\nsource  linux-kfd_sysfs.h-%s\n\n" % tag())
    for n in names:
        if cv[n] < (1 << 32):
            o("const  %-46s 0x%08x\n" % (n[4:].lower(), cv[n]))


main()
