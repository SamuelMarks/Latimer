#!/bin/sh
# nv.sh -- assay the emitted SASS against the SASS front end's own tables.
#
# There is no permitted disassembler on this side, so the needle is the
# other half of the tree. The host writes bits by hand from spec/sass, the
# guest decodes them through the table the generator built from the same
# file, and nv.want says what should have come back. A bit position that
# drifted in one and not the other shows up here.
#
# Decoding alone is too weak, the way it is on the AMD side. So every word
# is also put back together from what came out of the decode, and the bytes
# have to match. A bit the host sets that no field, slot or form claims
# survives the decode and not the rebuild, and is printed as unclaimed.
# nv.want carries the one already known, and a new one fails the run.
#
#   sh tests/assay/nv.sh

set -u

case $(uname -s) in MINGW*|MSYS*|CYGWIN*) X=.exe; DL= ;; *) X=; DL=-ldl ;; esac
BIN=obj/assay/nv$X
GOT=obj/assay/nv.got
mkdir -p obj/assay

LOBJ=$(${MAKE:-make} -s lobj 2>/dev/null)
[ -n "$LOBJ" ] || { echo "assay: the makefile named no objects"; exit 1; }
for o in $LOBJ; do
    [ -f "$o" ] || { echo "assay: build first, $o is missing"; exit 1; }
done

${CC:-gcc} -std=c99 -O2 -Iinclude -Itables -o "$BIN" tests/assay/nv.c $LOBJ -lm $DL \
    || exit 1
"./$BIN" | tr -d '\015' > "$GOT" || exit 1

if grep -q 'NODECODE\|NOENTRY\|REFUSED\|MISALIGN' "$GOT"; then
    echo "assay: nv: the front end will not read back what the host wrote"
    grep -n 'NODECODE\|NOENTRY\|REFUSED\|MISALIGN' "$GOT" | head -8
    exit 1
fi

tr -d '\015' < tests/assay/nv.want | grep -v '^#' | grep . > obj/assay/nv.exp

if ! diff -u obj/assay/nv.exp "$GOT" > obj/assay/nv.diff; then
    echo "assay: nv: the emitted encoding is not what nv.want says"
    head -20 obj/assay/nv.diff
    exit 1
fi

printf 'assay: nv: %s instructions decode and rebuild byte for byte\n' \
    "$(grep -c . "$GOT")"
