#!/bin/sh
# tcorpus.sh -- build the Tensix corpus spec/ttx/corpus.spec asks for.
#
#   sh tools/tcorpus.sh [outdir]
#
# TTAS names the assembler, TT_LLK the kernel library, TT_METAL the tree the
# register address headers live in and SFPI the SFPU compiler's own headers.
# All four are needed; the run says which one is missing.
#
# A header becomes one .tts and one .bin. Getting there needs the operands as
# numbers, and they are written as p_stall::STALL_CFG and friends, so a small
# C++ program per header prints them. It includes the same constant headers a
# real kernel build would and nothing else, which is why it compiles on this
# machine without a RISC-V toolchain.
#
# A call site whose operand is a function parameter or a template argument is
# not a fixed word. The compiler is the one that knows, so the program is
# built, the lines it names are dropped, and it is built again until it goes
# through. Bounded, and a header that never gets there is counted and skipped.

set -u

SPEC=spec/ttx/corpus.spec
OUT=${1:-obj/tcx}

TTAS=${TTAS:-}
TT_LLK=${TT_LLK:-}
TT_METAL=${TT_METAL:-}
SFPI=${SFPI:-}

# ---- Where a thing came from ----

pin() {
    git -C "$1" rev-parse --short HEAD 2>/dev/null || echo "not a checkout"
}

# ---- The four trees ----

if [ -z "$TTAS" ]; then
    for p in ttas ttas.exe; do
        q=$(command -v "$p" 2>/dev/null) && { TTAS=$q; break; }
    done
fi

CXX=${CXX:-g++}
command -v "$CXX" >/dev/null 2>&1 || CXX=

[ -n "$TTAS" ] \
    && echo "tcorpus: ttas $TTAS at $(pin "$(dirname "$TTAS")")" \
    || echo "tcorpus: no ttas"
[ -n "$TT_LLK" ] \
    && echo "tcorpus: tt-llk $TT_LLK at $(pin "$TT_LLK")" \
    || echo "tcorpus: no tt-llk"
[ -n "$TT_METAL" ] \
    && echo "tcorpus: tt-metal $TT_METAL at $(pin "$TT_METAL")" \
    || echo "tcorpus: no tt-metal"
[ -n "$SFPI" ] \
    && echo "tcorpus: sfpi $SFPI at $(pin "$SFPI")" \
    || echo "tcorpus: no sfpi"
[ -n "$CXX" ] && echo "tcorpus: c++ $CXX" || echo "tcorpus: no c++"

for v in "$TTAS" "$TT_LLK" "$TT_METAL" "$SFPI" "$CXX"; do
    [ -n "$v" ] || { echo "tcorpus: cannot build the corpus without all five"; exit 1; }
done
[ -f "$SPEC" ] || { echo "tcorpus: no $SPEC"; exit 1; }

M=$TT_METAL/tt_metal/hw/inc
WH=$M/internal/tt-1xx/wormhole
INC="-I $TT_LLK/tt_llk_wormhole_b0/common/inc -I $TT_LLK/tt_llk_wormhole_b0/llk_lib"
INC="$INC -I $TT_LLK/common -I $SFPI/include -I $M -I $M/internal"
INC="$INC -I $WH -I $WH/wormhole_b0_defines"
DEF="-DTENSIX_FIRMWARE -D__riscv_xtttensixwh=1"

rm -rf "$OUT" 2>/dev/null
mkdir -p "$OUT"

# ---- Call sites, in source order ----
#
# TTI_<NAME> with balanced parentheses after it, or bare where the macro takes
# no operand. Comments go first so a mnemonic named in prose is not harvested,
# and the line that defines the macro is not a call site.

cat > "$OUT/harv.awk" <<'AWKEOF'
/^[ \t]*#[ \t]*define[ \t]+TT/ { next }
{ txt = txt $0 "\n" }
END {
    gsub(/\/\*([^*]|\*+[^*\/])*\*+\//, " ", txt)
    n = split(txt, L, "\n")
    txt = ""
    for (i = 1; i <= n; i++) { sub(/\/\/.*/, "", L[i]); txt = txt L[i] "\n" }
    l = length(txt)
    i = 1
    while (i <= l) {
        p = index(substr(txt, i), "TTI_")
        if (p == 0) break
        i += p - 1
        if (i > 1 && substr(txt, i - 1, 1) ~ /[A-Za-z0-9_]/) { i += 4; continue }
        j = i + 4
        while (j <= l && substr(txt, j, 1) ~ /[A-Za-z0-9_]/) j++
        m = substr(txt, i + 4, j - i - 4)
        k = j
        while (k <= l && substr(txt, k, 1) ~ /[ \t\n]/) k++
        if (substr(txt, k, 1) != "(") { print m "\t"; i = j; continue }
        d = 0
        s = k
        while (k <= l) {
            c = substr(txt, k, 1)
            if (c == "(") d++
            else if (c == ")" && --d == 0) break
            k++
        }
        if (d != 0) { i = j; continue }
        a = substr(txt, s + 1, k - s - 1)
        gsub(/[\n\t]/, " ", a)
        gsub(/  +/, " ", a)
        print m "\t" a
        i = k + 1
    }
}
AWKEOF

cat > "$OUT/pre.cpp" <<'CPPEOF'
#include <cstdio>
#include <cstdint>
#include "ckernel_ops.h"
#undef INSTRUCTION_WORD
#define INSTRUCTION_WORD(x) ((void)0)
#include "cfg_defines.h"
#include "ckernel_defs.h"
#include "ckernel_instr_params.h"
#include "ckernel_gpr_map.h"
#include "ckernel_addrmod.h"
#include "tensor_shape.h"
#include "sfpi_constants.h"
using namespace ckernel;
static void e0(const char *m) { printf("%s\n", m); }
template <class... A> static void em(const char *m, A... a)
{
    long v[] = { (long)a... };
    printf("%s", m);
    for (unsigned i = 0; i < sizeof v / sizeof v[0]; i++)
        printf("%s %ld", i ? "," : "", v[i]);
    printf("\n");
}
int main(void)
{
CPPEOF
PRE=$(wc -l < "$OUT/pre.cpp")

# ---- What is an instruction ----
#
# The library wraps some sequences in a macro of its own named TTI_something,
# and that something is not a mnemonic. ttas holds the instruction set, so ask
# it rather than this tree, which would otherwise measure itself.

"$TTAS" --isa | awk '/^[A-Z]/ { print $1 }' | sort -u > "$OUT/isa"
printf 'tcorpus: ttas knows %s instructions\n' "$(wc -l < "$OUT/isa")"

: > "$OUT/tally"

# ---- One header ----

one() {
    n=$(echo "${1#$TT_LLK/}" | sed 's;[/.];_;g')
    s=$OUT/$n.cpp

    awk -f "$OUT/harv.awk" "$1" > "$OUT/raw"
    awk -F'\t' 'NR == FNR { k[$1] = 1; next } ($1 in k)' "$OUT/isa" "$OUT/raw" \
        > "$OUT/site"
    t=$(wc -l < "$OUT/site")
    w=$(($(wc -l < "$OUT/raw") - t))
    [ "$w" -eq 0 ] || printf 'tcorpus: %s, %s sites name no instruction\n' \
                             "${1#$TT_LLK/}" "$w"
    if [ "$t" -eq 0 ]; then
        echo "- 0 0" >> "$OUT/tally"
        return
    fi

    cp "$OUT/pre.cpp" "$s"
    awk -F'\t' '{ if ($2 == "") printf "  e0(\"%s\");\n", $1;
                  else          printf "  em(\"%s\", %s);\n", $1, $2 }' \
        "$OUT/site" >> "$s"
    printf '  return 0;\n}\n' >> "$s"

    k=0
    while [ "$k" -lt 24 ]; do
        "$CXX" -std=c++17 -w $DEF $INC -o "$OUT/$n.exe" "$s" 2>"$OUT/err" && break
        sed -n "s|^.*$n[.]cpp:\([0-9]*\):[0-9]*: error:.*|\1|p" "$OUT/err" \
            | sort -un | awk -v p="$PRE" '$1 > p' > "$OUT/drop"
        sed -n "s@^.*error: .\([A-Za-z_][A-Za-z0-9_]*\). \(was not\|has not been\|is not a member\).*@\1@p" \
            "$OUT/err" | sort -u > "$OUT/name"
        [ -s "$OUT/drop" ] || break
        awk -v p="$PRE" 'NR == FNR { d[$1] = 1; next }
                         FNR <= p  { print; next }
                         !(FNR in d)' "$OUT/drop" "$s" > "$OUT/t" && mv "$OUT/t" "$s"
        if [ -s "$OUT/name" ]; then
            head -n "$PRE" "$s" > "$OUT/t"
            tail -n +"$((PRE + 1))" "$s" | grep -vwFf "$OUT/name" >> "$OUT/t"
            mv "$OUT/t" "$s"
        fi
        k=$((k + 1))
    done

    if [ ! -x "$OUT/$n.exe" ]; then
        printf 'tcorpus: %s would not build\n' "${1#$TT_LLK/}"
        echo "x $t 0" >> "$OUT/tally"
        rm -f "$s"
        return
    fi
    "$OUT/$n.exe" > "$OUT/$n.tts"
    rm -f "$OUT/$n.exe"
    g=$(wc -l < "$OUT/$n.tts")
    if [ "$g" -eq 0 ]; then
        echo "- $t 0" >> "$OUT/tally"
        rm -f "$s" "$OUT/$n.tts"
        return
    fi
    if "$TTAS" "$OUT/$n.tts" -o "$OUT/$n.bin" 2>"$OUT/err"; then
        echo "o $t $g" >> "$OUT/tally"
    else
        sed 's/^/  /' "$OUT/err"
        echo "a $t 0" >> "$OUT/tally"
        rm -f "$OUT/$n.bin"
    fi
    rm -f "$s"
}

# ---- The spec ----

ARCH=$(awk '/^arch/ { print $2; exit }' "$SPEC")
echo "tcorpus: arch ${ARCH:-none}"

sed 's/#.*//' "$SPEC" | while read -r kind sub glob; do
    [ "${kind:-}" = "tree" ] || continue
    [ -n "${glob:-}" ] || continue
    if [ ! -d "$TT_LLK/$sub" ]; then
        echo "tcorpus: no $sub, skipped"
        continue
    fi

    c=0
    for f in $TT_LLK/$sub/$glob; do
        [ -f "$f" ] || continue
        one "$f"
        c=$((c + 1))
    done
    printf '  %-22s %-24s %s files\n' "$sub" "$glob" "$c"
done

n=$(awk '$1 == "o"' "$OUT/tally" | wc -l)
x=$(awk '$1 == "x"' "$OUT/tally" | wc -l)
a=$(awk '$1 == "a"' "$OUT/tally" | wc -l)
z=$(awk '$1 == "-"' "$OUT/tally" | wc -l)
t=$(awk '{ s += $2 } END { print s + 0 }' "$OUT/tally")
g=$(awk '{ s += $3 } END { print s + 0 }' "$OUT/tally")
rm -f "$OUT/tally" "$OUT/site" "$OUT/raw" "$OUT/isa" "$OUT/drop" "$OUT/name" "$OUT/err" "$OUT/t"
rm -f "$OUT/harv.awk" "$OUT/pre.cpp"

printf 'tcorpus: %s kernels, %s issue nothing, %s would not build, %s ttas refused\n' \
       "$n" "$z" "$x" "$a"
printf 'tcorpus: %s call sites, %s are one fixed word, in %s\n' "$t" "$g" "$OUT"
