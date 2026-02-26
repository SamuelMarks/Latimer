#!/bin/sh
# x86e.sh -- every EVEX encoding this tree writes, against llvm-mc.
#
# The C side says what instruction it meant and what bytes it made. This
# hands llvm-mc the instruction and demands the same bytes back, which is
# the only direction that catches a right-looking disassembly of a wrong
# encoding. Nothing here asks the encoder to mark its own work.
#
# {evex} on every line, because llvm-mc reaches for the shorter VEX form
# wherever one exists and this assay is about the longer one.
#
#   sh tests/assay/x86e.sh [-v]

set -u

VERBOSE=0
[ $# -gt 0 ] && [ "$1" = "-v" ] && VERBOSE=1

MC="${LLVM_MC:-}"
if [ -z "$MC" ]; then
    for c in /c/LLVM/bin/llvm-mc.exe llvm-mc /usr/bin/llvm-mc; do
        command -v "$c" >/dev/null 2>&1 || continue
        echo '0x62,0xf1,0x6c,0x48,0x58,0xd9' \
            | "$c" --arch=x86-64 --disassemble 2>/dev/null | grep -q vaddps \
            && { MC="$c"; break; }
    done
fi
[ -n "$MC" ] || { echo "assay: no x86 llvm-mc, skipping"; exit 0; }

VER=$("$MC" --version 2>/dev/null | awk '/LLVM version/ { print $3 }')
printf 'assay: %s, LLVM %s\n' "$MC" "${VER:-unknown}"

case $(uname -s) in MINGW*|MSYS*|CYGWIN*) X=.exe; DL= ;; *) X=; DL=-ldl ;; esac
BIN=obj/assay/x86e$X
TSV=obj/assay/x86e.tsv
mkdir -p obj/assay

LOBJ=$(${MAKE:-make} -s lobj 2>/dev/null)
[ -n "$LOBJ" ] || { echo "assay: the makefile named no objects"; exit 1; }
for o in $LOBJ; do
    [ -f "$o" ] || { echo "assay: build first, $o is missing"; exit 1; }
done

${CC:-gcc} -std=c99 -O2 -Iinclude -Itables -o "$BIN" tests/assay/x86e.c $LOBJ -lm $DL \
    || exit 1
"./$BIN" "$TSV" || exit 1

n=$(grep -c . "$TSV" || true)
[ "$n" -gt 0 ] || { echo "assay: the encoder wrote nothing"; exit 1; }

cut -f1 "$TSV" | sed 's/^/{evex} /' > obj/assay/x86e.s
"$MC" --arch=x86-64 --show-encoding obj/assay/x86e.s > obj/assay/x86e.out 2>&1
rc=$?

grep -o 'encoding: \[[^]]*\]' obj/assay/x86e.out \
    | sed 's/encoding: \[//; s/\]//; s/ //g' > obj/assay/x86e.got
m=$(grep -c . obj/assay/x86e.got || true)

if [ "$rc" -ne 0 ] || [ "$n" -ne "$m" ]; then
    echo "assay: llvm-mc read $m of $n lines"
    grep -n 'error\|warning' obj/assay/x86e.out | head -10
    exit 1
fi

cut -f2 "$TSV" > obj/assay/x86e.ours

ok=$(awk '
    NR == FNR { ours[FNR] = $0; next }
    {
        if ($0 == ours[FNR]) { o++; next }
        d++
        if (d <= 10) print "  BAD  line " FNR ", ours " ours[FNR] ", llvm-mc " $0
    }
    END { print "COUNT " o + 0 " " d + 0 }
' obj/assay/x86e.ours obj/assay/x86e.got)

printf '%s\n' "$ok" | grep -v '^COUNT' | head -10
c=$(printf '%s\n' "$ok" | awk '/^COUNT/ { print $2, $3 }')
a=${c% *}
b=${c#* }

if [ "$b" -ne 0 ]; then
    awk -F'\t' -v n="$b" 'NR == FNR { got[FNR] = $0; next }
        { if (got[FNR] != $2 && ++k <= 6) print "  " $1 }
    ' obj/assay/x86e.got "$TSV"
fi
[ "$VERBOSE" -eq 1 ] && head -3 "$TSV"

printf 'assay: %s EVEX encodings agree with llvm-mc, %s disagree\n' "$a" "$b"
[ "$b" -eq 0 ]
