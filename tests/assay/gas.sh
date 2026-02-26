#!/bin/sh
# gas.sh -- the AMDGCN assembler against itself and against llvm-mc.
#
# Two questions. The first is whether text this tree printed assembles back
# into the bytes it was printed from, over whatever hsaco are on the disk.
# The second is whether llvm-mc reads the bytes we wrote as the instruction
# our table says they are, which is the part that stops "we agree with
# ourselves" from passing for a check.
#
# A bit marked with a star in a difference is one no field of the format
# names, which is how the CDNA sc1 bit turned up.
#
# Every encoding sits between s_nop markers with a pad word after it, so a
# rejected one cannot slide the answers along and a literal cannot swallow
# the marker that follows it.
#
#   sh tests/assay/gas.sh [-v]

set -u

VERBOSE=0
[ $# -gt 0 ] && [ "$1" = "-v" ] && VERBOSE=1

MC="${LLVM_MC:-}"
if [ -z "$MC" ]; then
    for c in /c/LLVM/bin/llvm-mc.exe llvm-mc /usr/bin/llvm-mc; do
        command -v "$c" >/dev/null 2>&1 && { MC="$c"; break; }
    done
fi
[ -n "$MC" ] || { echo "assay: no llvm-mc found, skipping"; exit 0; }

case $(uname -s) in MINGW*|MSYS*|CYGWIN*) X=.exe; DL= ;; *) X=; DL=-ldl ;; esac
BIN=obj/assay/gas$X
mkdir -p obj/assay

LOBJ=$(${MAKE:-make} -s lobj 2>/dev/null)
[ -n "$LOBJ" ] || { echo "assay: the makefile named no objects"; exit 1; }
for o in $LOBJ; do
    [ -f "$o" ] || { echo "assay: build first, $o is missing"; exit 1; }
done
${CC:-gcc} -std=c99 -O2 -Iinclude -Itables -o "$BIN" tests/assay/gas.c $LOBJ -lm $DL || exit 1

# ---- What there is to read ----

LST=obj/assay/gas.lst
: > "$LST"
for d in obj/rocm obj/gcx obj/gcorpus; do
    [ -d "$d" ] && ls "$d"/*.hsaco >> "$LST" 2>/dev/null
done
ls tests/*.hsaco >> "$LST" 2>/dev/null
n=$(grep -c . "$LST" || true)
[ "$n" -gt 0 ] || { echo "assay: no hsaco anywhere, skipping"; exit 0; }
printf 'assay: %s, %s images\n' "$MC" "$n"

bad=0
"./$BIN" -f obj/assay/gas.tsv "$LST" || bad=1

# ---- The probe files ----

if ls pythia/asm/*.amd >/dev/null 2>&1; then
    "./$BIN" -a obj/assay/gasp.tsv gfx1100 pythia/asm/*.amd || bad=1
    cat obj/assay/gasp.tsv >> obj/assay/gas.tsv
fi

# ---- What llvm-mc calls the bytes we wrote ----
#
# per llvm-mc s_nop

PADHEX='0x3c,0x3c,0x80,0xbf'
MARKHEX='0x5a,0x5a,0x80,0xbf'
PADTXT='s_nop 0x3c3c'
MARKTXT='s_nop 0x5a5a'

PARSE='
BEGIN { k = 0; nc = 0 }
{
    sub(/^[ \t]+/, "", $0)
    sub(/[ \t]+$/, "", $0)
    if ($0 == "" || $0 ~ /^\./) next
    if ($0 == MARK) { if (nc == 1) print k "\t" one; k++; nc = 0; next }
    if ($0 == PAD) next
    split($0, q, " ")
    nm = q[1]
    d = index($0, " :: ")
    if (d > 0) { split(substr($0, d + 4), r, " "); nm = nm "__" r[1] }
    one = nm; nc++
}'

ok=0
dis=0
for t in $(cut -f1 obj/assay/gas.tsv | sort -u); do
    awk -F'\t' -v t="$t" -v p="$PADHEX" -v m="$MARKHEX" \
        '$1 == t { print $3; print p; print m }' \
        obj/assay/gas.tsv > obj/assay/gas.$t.hex
    awk -F'\t' -v t="$t" 'BEGIN { k = 0 } $1 == t { print k "\t" $2; k++ }' \
        obj/assay/gas.tsv > obj/assay/gas.$t.want
    clash=$(awk -F'\t' -v t="$t" -v p="$PADHEX" -v m="$MARKHEX" \
            '$1 == t && ($3 == p || $3 == m)' obj/assay/gas.tsv | wc -l)
    [ "$clash" -eq 0 ] || { echo "assay: $t emits the marker itself"; exit 1; }

    "$MC" --arch=amdgcn --mcpu="$t" --disassemble obj/assay/gas.$t.hex \
        2>/dev/null | awk -v PAD="$PADTXT" -v MARK="$MARKTXT" "$PARSE" \
        > obj/assay/gas.$t.got

    r=$(awk -F'\t' '
        NR == FNR { want[$1] = $2; next }
        { got[$1] = $2 }
        END {
            o = 0; d = 0
            for (k in want) {
                if (want[k] == "?") continue
                if (!(k in got))          { d++; print "  NONE " want[k]; continue }
                if (got[k] == want[k])    { o++; continue }
                d++
                print "  BAD  " want[k] " ours, llvm-mc says " got[k]
            }
            print "COUNT " o " " d
        }' obj/assay/gas.$t.want obj/assay/gas.$t.got)

    c=$(printf '%s\n' "$r" | awk '/^COUNT/ { print $2, $3 }')
    o=${c% *}
    d=${c#* }
    [ "$VERBOSE" -eq 1 ] && printf '%s\n' "$r" | grep -v '^COUNT' | head -40
    [ "$d" -eq 0 ] || printf '%s\n' "$r" | grep -v '^COUNT' | head -20
    printf '[%s] %s agree, %s disagree\n' "$t" "$o" "$d"
    ok=$(( ok + o ))
    dis=$(( dis + d ))
done

printf 'assay: %s encodings agree with llvm-mc, %s disagree\n' "$ok" "$dis"
[ "$dis" -eq 0 ] && [ "$bad" -eq 0 ]
