#!/bin/sh
# spv.sh -- assay the emitted module against the SPIR-V tools.
#
# Three questions, none of them asked of the emitter. spirv-val says whether
# the module is legal Vulkan, spirv-dis and spirv-as together say whether
# every word survives a round trip, and spv.want says what should have been
# emitted.
#
#   sh tests/assay/spv.sh

set -u

DIS="${SPIRV_DIS:-spirv-dis}"
AS="${SPIRV_AS:-spirv-as}"
VAL="${SPIRV_VAL:-spirv-val}"

for t in "$DIS" "$AS" "$VAL"; do
    command -v "$t" >/dev/null 2>&1 \
        || { echo "assay: no $t, skipping"; exit 0; }
done

case $(uname -s) in MINGW*|MSYS*|CYGWIN*) X=.exe; DL= ;; *) X=; DL=-ldl ;; esac
BIN=obj/assay/spv$X
OUT=obj/assay/spv.spv
mkdir -p obj/assay

LOBJ=$(${MAKE:-make} -s lobj 2>/dev/null)
[ -n "$LOBJ" ] || { echo "assay: the makefile named no objects"; exit 1; }
for o in $LOBJ; do
    [ -f "$o" ] || { echo "assay: build first, $o is missing"; exit 1; }
done

${CC:-gcc} -std=c99 -O2 -Iinclude -Itables -o "$BIN" tests/assay/spv.c $LOBJ -lm $DL || exit 1
"./$BIN" "$OUT" || exit 1

"$VAL" --target-env vulkan1.2 "$OUT" || {
    echo "assay: spirv-val rejected the module"
    exit 1
}
echo "assay: spirv-val accepts the module, vulkan1.2"

"$DIS" --raw-id --no-color "$OUT" -o obj/assay/spv.rt.spvasm || exit 1
"$AS" --target-env spv1.5 --preserve-numeric-ids obj/assay/spv.rt.spvasm \
    -o obj/assay/spv.rt.spv || exit 1

head -c 8 "$OUT" > obj/assay/spv.h0
head -c 8 obj/assay/spv.rt.spv > obj/assay/spv.h1
tail -c +13 "$OUT" > obj/assay/spv.b0
tail -c +13 obj/assay/spv.rt.spv > obj/assay/spv.b1

cmp -s obj/assay/spv.h0 obj/assay/spv.h1 || {
    echo "assay: the round trip changed the magic or the version"
    exit 1
}
cmp obj/assay/spv.b0 obj/assay/spv.b1 || {
    echo "assay: the round trip did not return the same words"
    exit 1
}
printf 'assay: %s words survive dis and as unchanged\n' \
    "$(($(wc -c < "$OUT") / 4))"

"$DIS" --no-header --no-color "$OUT" > obj/assay/spv.got || exit 1

grep -v '^#' tests/assay/spv.want | grep -v '^$' > obj/assay/spv.exp

awk '
    NR == FNR { want[++n] = $1; next }
    { got[++m] = $0 }
    END {
        i = 1
        for (k = 1; k <= m && i <= n; k++)
            if (got[k] ~ ("(^|[ 	])" want[i] "([ 	]|$)")) i++
        if (i > n) { printf "assay: %d of %d instructions in order\n", n, n; exit 0 }
        printf "assay: expected %s at position %d, never found\n", want[i], i
        printf "  matched %d of %d\n", i - 1, n
        exit 1
    }
' obj/assay/spv.exp obj/assay/spv.got
