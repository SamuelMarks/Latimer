#!/bin/sh
# a64.sh -- assay the emitted AArch64 code against a disassembler.
#
# Decoding alone is too weak a needle. Several encodings can print as one
# instruction, so the text coming back right does not mean the bytes were.
# Reassembling what it printed and demanding the same bytes catches that,
# but only on the llvm-mc path; objdump output is not an assembly source.
#
# The emitter writes words, llvm-mc or objdump says what they are, and
# a64.want says what they should have been.
#
#   sh tests/assay/a64.sh [-o]     -o prefers objdump over llvm-mc

set -u

MC="${LLVM_MC:-}"
if [ -z "$MC" ] && [ "${1:-}" != "-o" ]; then
    for c in /c/LLVM/bin/llvm-mc.exe llvm-mc /usr/bin/llvm-mc; do
        command -v "$c" >/dev/null 2>&1 || continue
        echo '0x1f 0x20 0x03 0xd5' | "$c" --arch=aarch64 --disassemble >/dev/null 2>&1 \
            && { MC="$c"; break; }
    done
fi
OD=""
if [ -z "$MC" ]; then
    for c in "${OBJDUMP:-objdump}" aarch64-linux-gnu-objdump; do
        command -v "$c" >/dev/null 2>&1 || continue
        "$c" --help 2>/dev/null | grep -q aarch64 && { OD="$c"; break; }
    done
fi
[ -n "$MC$OD" ] || { echo "assay: no aarch64 disassembler, skipping"; exit 0; }

case $(uname -s) in MINGW*|MSYS*|CYGWIN*) X=.exe; DL= ;; *) X=; DL=-ldl ;; esac
BIN=obj/assay/a64$X
OUT=obj/assay/a64.bin
mkdir -p obj/assay

LOBJ=$(${MAKE:-make} -s lobj 2>/dev/null)
[ -n "$LOBJ" ] || { echo "assay: the makefile named no objects"; exit 1; }
for o in $LOBJ; do
    [ -f "$o" ] || { echo "assay: build first, $o is missing"; exit 1; }
done

${CC:-gcc} -std=c99 -O2 -Iinclude -Itables -o "$BIN" tests/assay/a64.c $LOBJ -lm $DL || exit 1
"./$BIN" "$OUT" || exit 1

if [ -n "$MC" ]; then
    printf 'assay: %s\n' "$MC"
    od -An -tx1 -v "$OUT" | tr -s ' \n' '  ' | sed 's/ \([0-9a-f][0-9a-f]\)/ 0x\1/g' \
        > obj/assay/a64.hex
    "$MC" --arch=aarch64 --disassemble obj/assay/a64.hex > obj/assay/a64.dis 2>&1
    sed -n 's/^[[:space:]]*\([a-z][a-z0-9.]*\)\(.*\)$/\1\2/p' obj/assay/a64.dis \
        | grep -v '^\.text' > obj/assay/a64.got

    tr -s ' ' '\n' < obj/assay/a64.hex | grep . > obj/assay/a64.b1
    "$MC" --arch=aarch64 --show-encoding obj/assay/a64.dis 2>/dev/null \
        | grep -o 'encoding: \[[^]]*\]' | sed 's/encoding: \[//; s/\]//' \
        | tr -d ' ' | tr ',' '\n' | grep . > obj/assay/a64.b2
    if ! cmp -s obj/assay/a64.b1 obj/assay/a64.b2; then
        echo "assay: the bytes do not come back, a field is being normalised"
        diff obj/assay/a64.b1 obj/assay/a64.b2 | head -4
        exit 1
    fi
else
    printf 'assay: %s\n' "$OD"
    "$OD" -D -b binary -m aarch64 "$OUT" \
        | sed -n 's/^ *[0-9a-f]*:\t[0-9a-f ]*\t\(.*\)$/\1/p' > obj/assay/a64.got
fi

grep -v '^#' tests/assay/a64.want | grep -v '^$' > obj/assay/a64.exp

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
' obj/assay/a64.exp obj/assay/a64.got
