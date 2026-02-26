#!/bin/sh
# rv.sh -- assay the emitted RV64 code against a disassembler.
#
# Decoding alone is too weak a needle. Several encodings can print as one
# instruction, so the text coming back right does not mean the bytes were.
# Reassembling what it printed and demanding the same bytes catches that,
# but only on the llvm-mc path; objdump output is not an assembly source.
#
# The emitter writes words, llvm-mc or objdump says what they are, and
# rv.want says what they should have been.
#
#   sh tests/assay/rv.sh [-o]     -o prefers objdump over llvm-mc

set -u

MATTR=+m,+a,+f,+d
MC="${LLVM_MC:-}"
if [ -z "$MC" ] && [ "${1:-}" != "-o" ]; then
    for c in /c/LLVM/bin/llvm-mc.exe llvm-mc /usr/bin/llvm-mc; do
        command -v "$c" >/dev/null 2>&1 || continue
        echo '0x13 0x00 0x00 0x00' | "$c" --arch=riscv64 --disassemble >/dev/null 2>&1 \
            && { MC="$c"; break; }
    done
fi
OD=""
if [ -z "$MC" ]; then
    for c in "${OBJDUMP:-objdump}" riscv64-linux-gnu-objdump; do
        command -v "$c" >/dev/null 2>&1 || continue
        "$c" --help 2>/dev/null | grep -q riscv && { OD="$c"; break; }
    done
fi
[ -n "$MC$OD" ] || { echo "assay: no riscv64 disassembler, skipping"; exit 0; }

case $(uname -s) in MINGW*|MSYS*|CYGWIN*) X=.exe; DL= ;; *) X=; DL=-ldl ;; esac
BIN=obj/assay/rv$X
OUT=obj/assay/rv.bin
mkdir -p obj/assay

LOBJ=$(${MAKE:-make} -s lobj 2>/dev/null)
[ -n "$LOBJ" ] || { echo "assay: the makefile named no objects"; exit 1; }
for o in $LOBJ; do
    [ -f "$o" ] || { echo "assay: build first, $o is missing"; exit 1; }
done

${CC:-gcc} -std=c99 -O2 -Iinclude -Itables -o "$BIN" tests/assay/rv.c $LOBJ -lm $DL || exit 1
"./$BIN" "$OUT" || exit 1

if [ -n "$MC" ]; then
    printf 'assay: %s\n' "$MC"
    od -An -tx1 -v "$OUT" | tr -s ' \n' '  ' | sed 's/ \([0-9a-f][0-9a-f]\)/ 0x\1/g' \
        > obj/assay/rv.hex
    "$MC" --arch=riscv64 --mattr=$MATTR --disassemble obj/assay/rv.hex \
        > obj/assay/rv.dis 2>&1
    sed -n 's/^[[:space:]]*\([a-z][a-z0-9._]*\)\(.*\)$/\1\2/p' obj/assay/rv.dis \
        | grep -v '^\.text' | grep -v '^\.attribute' > obj/assay/rv.got

    tr -s ' ' '\n' < obj/assay/rv.hex | grep . > obj/assay/rv.b1
    "$MC" --arch=riscv64 --mattr=$MATTR --show-encoding obj/assay/rv.dis 2>/dev/null \
        | grep -o 'encoding: \[[^]]*\]' | sed 's/encoding: \[//; s/\]//' \
        | tr -d ' ' | tr ',' '\n' | grep . > obj/assay/rv.b2
    if ! cmp -s obj/assay/rv.b1 obj/assay/rv.b2; then
        echo "assay: the bytes do not come back, a field is being normalised"
        diff obj/assay/rv.b1 obj/assay/rv.b2 | head -4
        exit 1
    fi
else
    printf 'assay: %s\n' "$OD"
    "$OD" -D -b binary -m riscv:rv64 "$OUT" \
        | sed -n 's/^ *[0-9a-f]*:\t[0-9a-f ]*\t\(.*\)$/\1/p' > obj/assay/rv.got
fi

grep -v '^#' tests/assay/rv.want | grep -v '^$' > obj/assay/rv.exp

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
' obj/assay/rv.exp obj/assay/rv.got
