#!/usr/bin/env python3
# mkttx.py -- read the TT_OP_* encoding macros out of a tt-llk checkout and
# emit one Tensix spec per architecture, so opcodes and bit positions are
# copied by a script rather than by hand.
#
#   python gen/mkttx.py path-to-tt-llk

import re
import subprocess
import sys

ARCHS = [("wormhole", "wormhole_b0", "Wormhole B0"),
         ("blackhole", "blackhole", "Blackhole")]

if len(sys.argv) < 2:
    sys.exit("usage: python gen/mkttx.py path-to-tt-llk")
root = sys.argv[1]
rev = subprocess.run(["git", "-C", root, "rev-parse", "HEAD"],
                     capture_output=True, text=True).stdout.strip()
if not rev:
    sys.exit("mkttx: cannot read the tt-llk commit")

OP = re.compile(r'#define TT_OP_(\w+)(?:\(([^)]*)\))?\s+TT_OP\(\s*(0x[0-9a-fA-F]+)\s*,\s*(.*)\)\s*$',
                re.M)
VALID = re.compile(r'#define TT_(\w+)_VALID\(([^)]*)\)\s+\((.*?)\)\s*$', re.M)


def read(path):
    txt = open(path, newline="").read().replace("\r\n", "\n")
    txt = txt.replace("\\\n", " ")
    ops = {}
    for m in OP.finditer(txt):
        name, params, opc, body = m.groups()
        params = [p.strip() for p in (params or "").split(",") if p.strip()]
        shift = {k: int(v) for k, v in re.findall(r'\(\((\w+)\)\s*<<\s*(\d+)\)', body)}
        if set(params) != set(shift):
            sys.exit("mkttx: %s parameters and shifts disagree" % name)
        ops[name] = (int(opc, 16), params, shift, {})
    for m in VALID.finditer(txt):
        name, _, body = m.groups()
        if name in ops:
            ops[name][3].update({k: int(v) for k, v in
                                 re.findall(r'is_valid\((\w+),\s*(\d+)\)', body)})
    for name, (_, params, _, width) in ops.items():
        if set(params) != set(width):
            sys.exit("mkttx: %s has no width for every parameter" % name)
    return ops


tabs = {a: read("%s/tt_llk_%s/common/inc/ckernel_ops.h" % (root, d))
        for a, d, _ in ARCHS}

for arch, _, note in ARCHS:
    ops = tabs[arch]
    others = [tabs[a] for a, _, _ in ARCHS if a != arch]
    with open("spec/ttx/%s.spec" % arch, "w", newline="\n") as f:
        f.write("# Generated from a tt-llk checkout by gen/mkttx.py. Do not edit.\n")
        f.write("# Tensix instruction word, %s: opcode in the top byte, "
                "operands below it.\n\n" % note)
        f.write("isa     ttx\narch    %s\nwidth   32\nsource  tt-llk@%s\n\n"
                % (arch, rev))
        f.write("field   op      31:24\n")
        for name in sorted(ops, key=lambda n: (ops[n][0], n)):
            op, params, shift, width = ops[name]
            only = " only" if not all(name in o for o in others) else ""
            f.write("\ninsn %-14s op=0x%02X%s\n" % (name, op, only))
            for p in sorted(params, key=lambda p: -shift[p]):
                lo = shift[p]
                f.write("  field %-24s %d:%d\n" % (p, lo + width[p] - 1, lo))
    print("%-10s %3d instructions" % (arch, len(ops)))
