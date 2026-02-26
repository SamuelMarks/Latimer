#!/bin/sh
# spvd.sh -- run a generated block down the SPIR-V path and through the
# reference interpreter, and diff the argument buffers.
#
#   sh tests/assay/spvd.sh [blocks]

set -u

case $(uname -s) in MINGW*|MSYS*|CYGWIN*) X=.exe; DL= ;; *) X=; DL=-ldl ;; esac
BIN=obj/assay/spvd$X
mkdir -p obj/assay

LOBJ=$(${MAKE:-make} -s lobj 2>/dev/null)
[ -n "$LOBJ" ] || { echo "assay: the makefile named no objects"; exit 1; }

FOBJ=$(ls obj/tests/fuzz/*.o 2>/dev/null | grep -v ltfmain)
[ -n "$FOBJ" ] || { echo "assay: build the tests first, obj/tests/fuzz is empty"; exit 1; }

${CC:-gcc} -std=c99 -O2 -Iinclude -Itables -Itests -Itests/fuzz -o "$BIN" \
    tests/assay/spvd.c $LOBJ $FOBJ -lm $DL || exit 1

exec "./$BIN" "$@"
