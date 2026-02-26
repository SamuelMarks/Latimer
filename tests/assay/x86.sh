#!/bin/sh
# x86.sh -- assay the emitted machine code against a disassembler.
#
# The emitter writes bytes, llvm-mc says what they are, and x86.want says
# what they should have been. Nothing here asks the emitter to mark its
# own work.
#
# Two questions. Whether every byte of the block decodes at all, which is
# what a warning out of llvm-mc would say it does not, and whether the
# instruction at each of the eighty places x86.want names is the one it
# should be, operands and all.
#
# What this cannot do is demand the bytes back. The emitter writes disp32
# where a disp8 would fit, because a slot offset is patched after the fact
# and the length has to be known before it is known, and a relative branch
# reassembles to a relocation rather than to a displacement. So the check
# runs one way here, and the other way in x86e.sh where the encoder does
# choose the shortest form.
#
#   sh tests/assay/x86.sh [-o]     -o prefers objdump over llvm-mc

set -u

MC="${LLVM_MC:-}"
if [ -z "$MC" ] && [ "${1:-}" != "-o" ]; then
    for c in /c/LLVM/bin/llvm-mc.exe llvm-mc /usr/bin/llvm-mc; do
        command -v "$c" >/dev/null 2>&1 || continue
        echo '0x62,0xf1,0x6c,0x48,0x58,0xd9' \
            | "$c" --arch=x86-64 --disassemble 2>/dev/null | grep -q vaddps \
            && { MC="$c"; break; }
    done
fi
OD=""
if [ -z "$MC" ]; then
    OD="${OBJDUMP:-objdump}"
    command -v "$OD" >/dev/null 2>&1 \
        || { echo "assay: no x86 disassembler, skipping"; exit 0; }
fi

case $(uname -s) in MINGW*|MSYS*|CYGWIN*) X=.exe; DL= ;; *) X=; DL=-ldl ;; esac
BIN=obj/assay/x86$X
OUT=obj/assay/x86.bin
mkdir -p obj/assay

LOBJ=$(${MAKE:-make} -s lobj 2>/dev/null)
[ -n "$LOBJ" ] || { echo "assay: the makefile named no objects"; exit 1; }
for o in $LOBJ; do
    [ -f "$o" ] || { echo "assay: build first, $o is missing"; exit 1; }
done

${CC:-gcc} -std=c99 -O2 -Iinclude -Itables -o "$BIN" tests/assay/x86.c $LOBJ -lm $DL || exit 1
"./$BIN" "$OUT" || exit 1

FULL=1
if [ -n "$MC" ]; then
    printf 'assay: %s\n' "$MC"
    od -An -tx1 -v "$OUT" | tr -s ' \n' '  ' | sed 's/ \([0-9a-f][0-9a-f]\)/ 0x\1/g' \
        > obj/assay/x86.hex
    "$MC" --arch=x86-64 --disassemble --output-asm-variant=1 obj/assay/x86.hex \
        > obj/assay/x86.dis 2> obj/assay/x86.err
    if grep -q 'warning\|error' obj/assay/x86.err; then
        echo "assay: llvm-mc will not decode every byte the emitter wrote"
        head -6 obj/assay/x86.err
        exit 1
    fi
    sed 's/^[ \t]*//; s/[ \t]*#.*$//; s/[ \t]*$//; s/\t/ /' obj/assay/x86.dis \
        | grep -v '^\.' | grep . \
        | awk '$0 == "lock" { p = "lock "; next } { print p $0; p = "" }' \
        > obj/assay/x86.got
    printf 'assay: %s bytes, %s instructions, every byte decoded\n' \
        "$(wc -c < "$OUT" | tr -d ' ')" "$(wc -l < obj/assay/x86.got | tr -d ' ')"
else
    printf 'assay: %s\n' "$OD"
    FULL=0
    "$OD" -D -b binary -m i386:x86-64 -M intel "$OUT" \
        | sed -n 's/^ *[0-9a-f]*:\t[0-9a-f ]*\t\(.*\)$/\1/p' > obj/assay/x86.got
fi

grep -v '^#' tests/assay/x86.want | grep -v '^$' > obj/assay/x86.exp

awk -v full="$FULL" '
    NR == FNR { want[++n] = full ? $0 : ($1 == "lock" ? $2 : $1); next }
    { got[++m] = $0 }
    END {
        i = 1
        for (k = 1; k <= m && i <= n; k++) {
            if (full) { if (index(got[k], want[i]) == 1) i++ }
            else if (got[k] ~ ("(^|[ 	])" want[i] "([ 	]|$)")) i++
        }
        if (i > n) { printf "assay: %d of %d instructions in order\n", n, n; exit 0 }
        printf "assay: expected %s at position %d, never found\n", want[i], i
        printf "  matched %d of %d\n", i - 1, n
        exit 1
    }
' obj/assay/x86.exp obj/assay/x86.got
