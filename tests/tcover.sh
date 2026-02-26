#!/bin/sh
# tcover.sh -- what fraction of the SFPU a real body of Tensix kernels uses,
# and how much of that Latimer has something to say about.
#
# Tenstorrent's low level kernel library writes its SFPU kernels through the
# TTI_SFP* and TT_SFP* macros, one per instruction, so counting call sites is
# counting instructions. The count is static, so a macro inside a loop counts
# once, and a mnemonic used everywhere and a mnemonic used once are separated
# by the weight rather than by the instruction list.
#
# Three numbers come out. What the corpus asks for, what the front end lowers
# into the IR, and what the SFPU back end can emit again.
#
# The lowering column is spec/ttx/lower.spec plus the instructions the front
# end lowers in C rather than by a rule, which it names in one table in
# lt_tlow.c. They are in C because the field that decides each of them is not
# the modifier a rule dispatches on.
#
# The corpus is not one build. Several kernels carry a DISABLE_SFPLOADMACRO
# conditional whose two arms compute the same thing, one through SFPLOADMACRO
# and one through ordinary instructions, and counting call sites counts both.
# So the totals are a union, and the last two lines say what each build on its
# own asks for.
#
#   sh tests/tcover.sh [-v]

set -u

VERBOSE=0
[ $# -gt 0 ] && [ "$1" = "-v" ] && VERBOSE=1

LLK="${TT_LLK:-}"
[ -n "$LLK" ] || { echo "cover: no tt-llk checkout, set TT_LLK to run this, skipping"; exit 0; }

REV=$(git -C "$LLK" rev-parse --short HEAD 2>/dev/null)
DIRS=""
for d in tt_llk_blackhole tt_llk_wormhole_b0; do
    [ -d "$LLK/$d/common/inc/sfpu" ] && DIRS="$DIRS $LLK/$d/common/inc/sfpu"
done
[ -n "$DIRS" ] || { echo "cover: no sfpu kernels under $LLK"; exit 1; }

n=$(find $DIRS -name '*.h' | wc -l)
printf 'cover: %s, tt-llk %s, %s kernel headers\n' "$LLK" "${REV:-unknown}" "$n"

RES=$(mktemp 2>/dev/null || echo "/tmp/ttxcov.$$")
trap 'rm -f "$RES" "$RES".*' EXIT

awk '/^insn / { print $2 }' spec/ttx/blackhole.spec spec/ttx/wormhole.spec \
    | sort -u > "$RES.k"

find $DIRS -name '*.h' -exec cat {} + | sed 's;//.*;;' \
    | grep -ohE '\bTTI?_SFP[A-Z0-9_]*' | sed 's/^TTI_//; s/^TT_//' \
    | sort | uniq -c | sort -rn > "$RES.a"

awk 'NR == FNR { k[$1] = 1; next }
     ($2 in k) { print; next }
     { printf "cover: %s names no instruction, %d call sites left out\n", $2, $1 }
    ' "$RES.k" "$RES.a" > "$RES.u"
grep -v '^ *[0-9]' "$RES.u"
grep    '^ *[0-9]' "$RES.u" > "$RES.c"
mv "$RES.c" "$RES.u"

{ awk '/^lower / { print $2 }' spec/ttx/lower.spec
  sed -n 's/^static const char \*const clow\[\] = {\(.*\)};$/\1/p' \
      src/fe/ttx/lt_tlow.c | tr -d '" ' | tr ',' '\n'
} | grep . | sort -u > "$RES.l"
grep -oE '"SFP[A-Z0-9_]*"' src/be/sfpu/lt_sfpu.c | tr -d '"' | sort -u > "$RES.e"

awk -v v="$VERBOSE" '
    NR == FNR && FILENAME == lf { low[$1] = 1; next }
    FILENAME == ef { emi[$1] = 1; next }
    {
        tot += $1; nm++
        if ($2 in low) { lt += $1; nl++ } else miss[$2] = $1
        if ($2 in emi) { et += $1; ne++ }
        if (v) printf "  %-14s %4d  %s %s\n", $2, $1,
                      ($2 in low) ? "lower" : "  .  ", ($2 in emi) ? "emit" : "  . "
    }
    END {
        printf "cover: %d instructions named, %d uses\n", nm, tot
        printf "cover: %d of %d lower, %d of %d uses, %.0f%%\n",
               nl, nm, lt, tot, 100.0 * lt / tot
        printf "cover: %d of %d emit,  %d of %d uses, %.0f%%\n",
               ne, nm, et, tot, 100.0 * et / tot
        k = 0
        for (m in miss) if (miss[m] > k) { k = miss[m]; w = m }
        if (k > 0) printf "cover: %s is the largest hole at %d uses\n", w, k
    }
' lf="$RES.l" ef="$RES.e" "$RES.l" "$RES.e" "$RES.u"

find $DIRS -name '*.h' -exec awk '
    FNR == 1 { d = 0; for (i = 0; i < 64; i++) st[i] = "-" }
    /^[ \t]*#[ \t]*if/ {
        d++; st[d] = "-"
        if ($0 ~ /ifdef[ \t]+DISABLE_SFPLOADMACRO/) st[d] = "on"
        if ($0 ~ /ifndef[ \t]+DISABLE_SFPLOADMACRO/) st[d] = "off"
        next
    }
    /^[ \t]*#[ \t]*else/ {
        if (st[d] == "on") st[d] = "off"
        else if (st[d] == "off") st[d] = "on"
        next
    }
    /^[ \t]*#[ \t]*endif/ { st[d] = "-"; if (d > 0) d--; next }
    {
        s = "-"
        for (i = 1; i <= d; i++) if (st[i] != "-") s = st[i]
        line = $0; sub(/\/\/.*/, "", line)
        n = split(line, w, /[^A-Za-z0-9_]+/)
        for (i = 1; i <= n; i++)
            if (w[i] ~ /^TTI?_SFP[A-Z0-9_]*$/) {
                tot[s]++
                if (w[i] ~ /SFPLOADMACRO$/) mac[s]++
            }
    }
    END {
        printf "cover: with DISABLE_SFPLOADMACRO, %d uses, %d are SFPLOADMACRO\n",
               tot["-"] + tot["on"], mac["-"] + mac["on"]
        printf "cover: without it, %d uses, %d are SFPLOADMACRO\n",
               tot["-"] + tot["off"], mac["-"] + mac["off"]
    }
' {} +
