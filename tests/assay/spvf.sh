#!/bin/sh
# spvf.sh -- the same blocks emitted twice, and the device asked both times.
#
#   sh tests/assay/spvf.sh [blocks]
#
# spvflow is a level two flag, so what it owes is different bytes and the same
# answers. The bytes are visibly different or the arm did nothing, and the
# answers are one digest per block over the argument buffers the device wrote,
# which have to come back equal seed for seed. The modules the fast path kept
# then go to spirv-val, because a nest of merges that computes the right answer
# on this driver and is not legal SPIR-V is a bug waiting for another one.
#
# LT_OPT is read once per process, so the two arms are two runs rather than
# two calls, which is also why the digest is printed and not compared here.

set -u

cd "$(dirname "$0")/.."/..

N=${1:-20000}
case $(uname -s) in MINGW*|MSYS*|CYGWIN*) X=.exe; DL= ;; *) X=; DL=-ldl ;; esac
BIN=obj/assay/spvd$X
VAL="${SPIRV_VAL:-spirv-val}"
DIS="${SPIRV_DIS:-spirv-dis}"
AS="${SPIRV_AS:-spirv-as}"
T=obj/assay/spvf
mkdir -p obj/assay

LOBJ=$(${MAKE:-make} -s lobj 2>/dev/null)
[ -n "$LOBJ" ] || { echo "assay: the makefile named no objects"; exit 1; }

FOBJ=$(ls obj/tests/fuzz/*.o 2>/dev/null | grep -v ltfmain)
[ -n "$FOBJ" ] || { echo "assay: build the tests first, obj/tests/fuzz is empty"; exit 1; }

${CC:-gcc} -std=c99 -O2 -Iinclude -Itables -Itests -Itests/fuzz -o "$BIN" \
    tests/assay/spvd.c $LOBJ $FOBJ -lm $DL || exit 1

rm -rf "$T"; mkdir -p "$T" || exit 1

unset LT_OPT
"./$BIN" -d "$N" > obj/assay/spvf.mach 2> obj/assay/spvf.macherr || {
    echo "assay: nothing reached the device, so nothing was compared"
    sed 's/^/  /' < obj/assay/spvf.macherr
    exit 0
}
rm -rf "$T"; mkdir -p "$T" || exit 1

LT_OPT=2 "./$BIN" -d "$N" > obj/assay/spvf.nest 2> obj/assay/spvf.nesterr || exit 1

sed 's/^/  /' < obj/assay/spvf.nesterr

if cmp -s obj/assay/spvf.mach obj/assay/spvf.nest; then
    echo "assay: $(wc -l < obj/assay/spvf.mach | tr -d ' ') blocks, the two arms wrote the same bytes"
else
    echo "assay: the two arms disagree"
    diff obj/assay/spvf.mach obj/assay/spvf.nest | head -20 | sed 's/^/  /'
    exit 1
fi

n=$(ls "$T"/[0-9][0-9][0-9].spv 2>/dev/null | wc -l | tr -d " ")
if [ "$n" -eq 0 ]; then
    echo "assay: no block nested, so there is nothing to validate"
    exit 0
fi
for t in "$VAL" "$DIS" "$AS"; do
    command -v "$t" >/dev/null 2>&1 || {
        echo "assay: no $t, $n nested modules unvalidated"
        exit 0
    }
done
for f in "$T"/[0-9][0-9][0-9].spv; do
    "$VAL" --target-env vulkan1.2 "$f" || {
        echo "assay: spirv-val rejected $f"
        exit 1
    }
    "$DIS" --raw-id --no-color "$f" -o "$T/rt.spvasm" >/dev/null || exit 1
    "$AS" --target-env spv1.5 --preserve-numeric-ids "$T/rt.spvasm" \
        -o "$T/rt.spv" >/dev/null || exit 1
    tail -c +13 "$f"         > "$T/rt.b0"
    tail -c +13 "$T/rt.spv"  > "$T/rt.b1"
    cmp -s "$T/rt.b0" "$T/rt.b1" || {
        echo "assay: $f did not survive dis and as unchanged"
        exit 1
    }
done
echo "assay: spirv-val accepts $n nested modules and every word survives"
echo "assay: dis and as unchanged, vulkan1.2"
