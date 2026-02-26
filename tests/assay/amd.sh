#!/bin/sh
# amd.sh -- assay the emitted AMDGCN code against llvm-mc, per target.
#
# The emitter writes bytes, llvm-mc says what they are, and amd.want says
# what they should have been. Any byte llvm-mc cannot decode fails the run.
#
# Decoding alone is too weak a needle. Several encodings can print as one
# instruction, so the text coming back right does not mean the bytes were.
# Reassembling what it printed and demanding the same bytes catches that.
#
#   sh tests/assay/amd.sh

set -u

MC="${LLVM_MC:-}"
if [ -z "$MC" ]; then
    for c in /c/LLVM/bin/llvm-mc.exe llvm-mc /usr/bin/llvm-mc; do
        command -v "$c" >/dev/null 2>&1 && { MC="$c"; break; }
    done
fi
[ -n "$MC" ] || { echo "assay: no llvm-mc found, skipping"; exit 0; }

case $(uname -s) in MINGW*|MSYS*|CYGWIN*) X=.exe; DL= ;; *) X=; DL=-ldl ;; esac
BIN=obj/assay/amd$X
mkdir -p obj/assay

LOBJ=$(${MAKE:-make} -s lobj 2>/dev/null)
[ -n "$LOBJ" ] || { echo "assay: the makefile named no objects"; exit 1; }
for o in $LOBJ; do
    [ -f "$o" ] || { echo "assay: build first, $o is missing"; exit 1; }
done

${CC:-gcc} -std=c99 -O2 -Iinclude -Itables -o "$BIN" tests/assay/amd.c $LOBJ -lm $DL || exit 1

bad=0
for t in gfx942 gfx1100; do
    OUT=obj/assay/amd.$t
    "./$BIN" "$t" "$OUT.bin" || exit 1

    od -An -v -tx1 "$OUT.bin" | tr -s ' \n' '\n\n' | grep . \
        | sed 's/^/0x/' | paste -sd, - > "$OUT.hex"

    "$MC" --arch=amdgcn --mcpu="$t" --disassemble "$OUT.hex" \
        > "$OUT.dis" 2> "$OUT.err"
    if grep -qi 'invalid\|warning\|error' "$OUT.err"; then
        echo "assay: $t: llvm-mc rejected the emitted bytes"
        head -5 "$OUT.err"
        bad=1
        continue
    fi

    awk '/^\t/ { print $1 }' "$OUT.dis" > "$OUT.got"
    "$MC" --arch=amdgcn --mcpu="$t" --show-encoding "$OUT.dis" 2>/dev/null \
        | grep -o 'encoding: \[[^]]*\]' | sed 's/encoding: \[//; s/\]//' \
        | tr -d ' ' | paste -sd, - > "$OUT.rt"
    if ! cmp -s "$OUT.hex" "$OUT.rt"; then
        echo "assay: $t: the bytes do not come back, a field is being normalised"
        diff "$OUT.hex" "$OUT.rt" | head -4
        bad=1
        continue
    fi

    awk -v T="[$t]" '
        $0 == T { on = 1; next }
        /^\[/   { on = 0 }
        on && !/^#/ && !/^$/ { print $1 }
    ' tests/assay/amd.want > "$OUT.exp"

    awk -v T="$t" '
        NR == FNR { want[++n] = $1; next }
        { got[++m] = $0 }
        END {
            i = 1
            for (k = 1; k <= m && i <= n; k++)
                if (got[k] == want[i]) i++
            if (i > n) { printf "assay: %s: %d of %d instructions in order, %d decoded\n", T, n, n, m; exit 0 }
            printf "assay: %s: expected %s at position %d, never found\n", T, want[i], i
            printf "  matched %d of %d\n", i - 1, n
            exit 1
        }
    ' "$OUT.exp" "$OUT.got" || bad=1
done

[ "$bad" -eq 0 ]
