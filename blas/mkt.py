# mkt.py -- write tests/tblas.c, or check that it is still what this makes.
#
#   python blas/mkt.py [--check]
#
# The kernels the harness embeds are Booth's PTX rather than anything written
# here, so they are cut from blas/obj. A clone has not got that, so --check
# says so and skips rather than failing.

import os, sys

BS = chr(92)
QT = chr(34)
NL = chr(10)

OBJ = 'blas/obj'
OUT = 'tests/tblas.c'
KERN = (('saxpy', 'SAXPY'), ('sdot', 'SDOT'), ('isamax', 'IMAX'))


def emb(name, var):
    out = ["static const char %s[] =" % var]
    for ln in open("%s/%s.ptx" % (OBJ, name), encoding="utf-8").read().split(NL):
        if ln.startswith("//") or ln.strip() == "":
            continue
        assert BS not in ln and QT not in ln, ln
        out.append('    "' + ln + BS + 'n"')
    return NL.join(out) + ";" + NL


def render():
    hdr = open("blas/thdr.txt", encoding="utf-8").read()
    rest = open("blas/trest.txt", encoding="utf-8").read()
    return hdr + NL.join(emb(k, v) for k, v in KERN) + rest


def main():
    chk = "--check" in sys.argv[1:]
    if chk:
        print("[tblas] tests/tblas.c is what blas/mkt.py makes")
    for k, _ in KERN:
        if os.path.exists("%s/%s.ptx" % (OBJ, k)):
            continue
        if not chk:
            sys.exit("mkt: no %s.ptx under %s, run make blas first" % (k, OBJ))
        print("  skipped, no PTX under %s" % OBJ)
        return 0

    s = render()
    if not chk:
        open(OUT, "w", encoding="utf-8", newline=NL).write(s)
        print("wrote " + OUT)
        return 0
    if open(OUT, encoding="utf-8", newline="").read() == s:
        print("  clean, %u kernels" % len(KERN))
        return 0
    print("  %s is not what blas/mkt.py produces" % OUT)
    return 1


sys.exit(main())
