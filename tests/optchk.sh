#!/bin/sh
# optchk.sh -- an optimisation states what it owes, and this is where it pays.
#
#   sh tests/optchk.sh [name ...]
#
# LT_OPT is a level and a level is a promise, so the promise has to be held to
# something rather than believed. Every optimisation runs on its own against
# the baseline and every level that turns on something the level below did not
# runs whole. That is N + 2 today and stays N + a handful however many arrive.
# Trying every subset would not, and no subset a person can reach is left
# unchecked by the ones that are run, and an arm that fails names one of them.
#
# What an arm owes is the highest level in it.
#
#   1  the same bytes. tests/bench already keeps a digest over every byte the
#      corpus emits for the x86, nv, gfx942 and gfx1100 hosts and over the IR
#      behind it, and that digest has to come back equal. This is the whole
#      point and it is the cheap check.
#   2  different bytes and the same answers. The digest is expected to move,
#      so it is reported and not held, and ltx, ltrt and ltblas are held
#      exactly instead. What makes that a claim rather than a hope is either
#      the model the declaration names, for anything touching ordering, or
#      the runners it names for anything that does not. Both are printed and
#      the generator is what checks one of them is there.
#   3  it may change an answer. Nothing is held equal and the declared bound
#      is printed, so nobody turns one on thinking it is free.
#
# A runner whose corpus or card is not on this machine skips by name rather
# than failing a stranger for hardware they were never given.

set -u

cd "$(dirname "$0")/.."

SPEC=spec/cfg/flags.spec
T=obj/optchk
bad=0
case $(uname -s) in MINGW*|MSYS*|CYGWIN*) X=.exe ;; *) X= ;; esac
BIN=obj/bench/ltbench$X

rm -rf "$T"
mkdir -p "$T" || exit 1

[ -f "$SPEC" ] || { echo "[optchk] $SPEC is not here"; exit 1; }
awk '$1 == "opt" { print $3, $4 }' "$SPEC" > "$T/opts"
[ -s "$T/opts" ] || { echo "[optchk] $SPEC declares no optimisation"; exit 1; }

# ---- The environment is read in one place ----
#
# A getenv anywhere else is how nine variables came to exist with nothing
# listing them, and how two more, LT_ATTEST and LT_LAENE, hid behind macros
# and were not among the nine. The rule that stops it happening again is that
# src/ reads the environment in src/core/lt_cfg.c and nowhere else.
#
# One departure. LT_ATTEST names a file the attestation log is appended to,
# and where a file lives on this disk is not a switch, so it is not in the
# registry and it is the only such read inside the library. It is named here
# rather than left to be discovered.

echo "[optchk] src reads the environment in one place"
GE=$(grep -rn 'getenv' src --include='*.c' --include='*.h' 2>/dev/null \
     | grep -v '^src/core/lt_cfg\.c:')
printf '%s\n' "$GE" | grep -q 'lt_ent\.c.*A_ENV' \
    && echo "  departure: src/dev/api/lt_ent.c reads LT_ATTEST, which names a path"
GE=$(printf '%s\n' "$GE" | grep -v 'lt_ent\.c.*A_ENV' | grep 'getenv')
if [ -n "$GE" ]; then
    printf '%s\n' "$GE" | sed 's/^/  /'
    echo "     the environment is read in src/core/lt_cfg.c and answered from a struct"
    bad=$((bad + $(printf '%s\n' "$GE" | wc -l)))
else
    echo "  clean"
fi

echo "[optchk] nothing reads a declared variable behind the registry's back"
NM=$(awk '$1 == "knob" { print $3 }' "$SPEC")
for v in $NM; do
    hit=$(grep -rn "getenv(\"$v\")" src tools tests gen 2>/dev/null \
          | grep -v '^src/core/lt_cfg\.c:')
    if [ -n "$hit" ]; then
        printf '%s\n' "$hit" | sed 's/^/  /'
        printf '     %s is declared, so it is read with lt_cval\n' "$v"
        bad=$((bad + 1))
    fi
done
[ "$bad" -eq 0 ] && echo "  clean, $(printf '%s\n' "$NM" | wc -l | tr -d ' ') declared"

echo "[optchk] every declared variable has a reader"
for v in $NM; do
    id=LT_CV_$(printf '%s' "$v" | sed 's/^LT_//')
    grep -rq "$id" src tools tests 2>/dev/null || {
        printf '  %s is declared and nothing reads %s\n' "$v" "$id"
        bad=$((bad + 1))
    }
done
[ "$bad" -eq 0 ] && echo "  clean"

echo

# ---- What can be run here ----

sh tests/benchmark.sh -B > "$T/build" 2>&1 || {
    echo "[optchk] the benchmark harness does not build, so no digest is available"
    sed 's/^/  /' < "$T/build"
    exit 1
}

XLIST=$(ls obj/corpus/*.cubin obj/corpus/*.ptx tests/*.hsaco tests/*.cubin \
           tests/*.ptx 2>/dev/null)
CUB=$(ls obj/corpus/*.cubin 2>/dev/null)
SPVDN=4000

have_ltx=0; have_ltrt=0; have_bls=0; have_spvd=0
[ -x "./ltx$X" ]    && [ -n "$XLIST" ] && have_ltx=1
[ -x "./ltrt$X" ]   && [ -n "$CUB" ]   && have_ltrt=1
[ -x "./ltblas$X" ] && [ -d blas/obj ] && [ -n "$(ls blas/obj 2>/dev/null)" ] \
    && have_bls=1
[ -x "obj/assay/spvd$X" ] && have_spvd=1

echo "[optchk] the evidence this machine can give"
echo "  ltbench digest, over every emitted byte of the corpus"
[ "$have_ltx" -eq 1 ]  && echo "  ltx, every kernel translated four ways through the store" \
                       || echo "  ltx skipped, no runner or no corpus under obj/corpus"
[ "$have_ltrt" -eq 1 ] && echo "  ltrt, the card runs ours against the original" \
                       || echo "  ltrt skipped, no runner or no cubin corpus"
[ "$have_bls" -eq 1 ]  && echo "  ltblas, the substituted BLAS against the reference" \
                       || echo "  ltblas skipped, blas/obj is not here"
[ "$have_spvd" -eq 1 ] && echo "  spvd, one digest per block the Vulkan device wrote" \
                       || echo "  spvd skipped, run sh tests/assay/spvf.sh to build it"

# ---- The table and the declaration must name the same optimisations ----

if [ -x "./ltrun$X" ]; then
    "./ltrun$X" --env > "$T/env" 2>&1
    n=0
    while read -r nm lv; do
        grep -qE "^  $nm  *$lv " "$T/env" || {
            echo "[optchk] $nm is level $lv in $SPEC and ltrun --env says otherwise"
            bad=$((bad + 1))
        }
        n=$((n + 1))
    done < "$T/opts"
    echo "[optchk] the table and the spec agree on $n optimisation(s)"
fi

# ---- The arms ----

{
    printf 'baseline\t-\t0\n'
    while read -r nm lv; do printf '%s\t+%s\t%s\n' "$nm" "$nm" "$lv"; done \
        < "$T/opts"
    prev=""
    for L in 1 2 3; do
        set=$(awk -v l="$L" '$2 <= l { printf "%s ", $1 }' "$T/opts")
        [ "$set" = "$prev" ] && continue
        prev=$set
        mx=$(awk -v l="$L" '$2 <= l && $2 > m { m = $2 } END { print m + 0 }' \
             "$T/opts")
        printf 'level%s\t%s\t%s\n' "$L" "$L" "$mx"
    done
} > "$T/arms"

arm() {
    lab=$1
    val=$2
    d="$T/$lab"

    mkdir -p "$d" || return 1
    if [ "$val" = "-" ]; then unset LT_OPT; else LT_OPT=$val; export LT_OPT; fi
    "./$BIN" --dig > "$d/dig" 2>&1 \
        || echo "the harness refused" >> "$d/dig"
    [ "$have_ltx" -eq 1 ]  && ./ltx$X $XLIST      > "$d/ltx"    2>&1
    [ "$have_ltrt" -eq 1 ] && ./ltrt$X $CUB       > "$d/ltrt"   2>&1
    [ "$have_bls" -eq 1 ]  && ./ltblas$X blas/obj > "$d/ltblas" 2>&1
    [ "$have_spvd" -eq 1 ] && ./obj/assay/spvd$X -d "$SPVDN" > "$d/spvd" 2>/dev/null
    unset LT_OPT
    return 0
}

got() {
    grep -qE '^[0-9a-f]{16} ' "$T/$1/dig" && return 0
    printf '    %-8s the harness gave no digest, so this arm measured nothing
'         "digest"
    bad=$((bad + 1))
    return 1
}

same() {
    [ -f "$T/baseline/$2" ] && [ -f "$T/$1/$2" ] || return 0
    if cmp -s "$T/baseline/$2" "$T/$1/$2"; then
        printf '    %-8s the same\n' "$3"
        return 0
    fi
    printf '    %-8s DIFFERS\n' "$3"
    diff -u "$T/baseline/$2" "$T/$1/$2" | sed -n '3,14p' | sed 's/^/      /'
    bad=$((bad + 1))
    return 1
}

bound() {
    awk -v n="$1" '
        $1 == "opt" && $3 == n { f = 1; next }
        f && $1 == "bound" { $1 = ""; print "    the bound is" $0; exit }
        f && $1 == "opt" { exit }
        f && $1 == "knob" { exit }
    ' "$SPEC"
}

model() {
    awk -v n="$1" '
        $1 == "opt" && $3 == n { f = 1; next }
        f && $1 == "model" { print "    licensed by " $2; exit }
        f && ($1 == "opt" || $1 == "knob") { exit }
    ' "$SPEC"
}

runners() {
    awk -v n="$1" '
        $1 == "opt" && $3 == n { f = 1; next }
        f && $1 == "runners" { $1 = ""; print "    checked by" $0; exit }
        f && ($1 == "opt" || $1 == "knob") { exit }
    ' "$SPEC"
}

echo
echo "[optchk] the baseline, with LT_OPT unset"
arm baseline - || exit 1
sed 's/^/  /' < "$T/baseline/dig"

while read -r lab val lvl; do
    [ "$lab" = "baseline" ] && continue
    [ $# -eq 0 ] || case " $* " in *" $lab "*) ;; *) continue ;; esac

    echo
    printf '[optchk] %s, LT_OPT=%s, level %s\n' "$lab" "$val" "$lvl"
    arm "$lab" "$val" || exit 1
    sed 's/^/  /' < "$T/$lab/dig"
    got "$lab"
    case "$lvl" in
    0|1)
        same "$lab" dig    "digest"
        same "$lab" ltx    "ltx"
        same "$lab" ltrt   "ltrt"
        same "$lab" ltblas "ltblas"
        same "$lab" spvd   "spvd"
        ;;
    2)
        if cmp -s "$T/baseline/dig" "$T/$lab/dig"; then
            echo "    digest   did not move, which a level two change usually does"
        else
            echo "    digest   moved, which is what level two is"
        fi
        model "$lab"
        runners "$lab"
        same "$lab" ltx    "ltx"
        same "$lab" ltrt   "ltrt"
        same "$lab" ltblas "ltblas"
        same "$lab" spvd   "spvd"
        ;;
    *)
        echo "    nothing here is held equal, because level three may change an answer"
        bound "$lab"
        ;;
    esac
done < "$T/arms"

echo
if [ "$bad" -eq 0 ]; then
    echo "optchk: clean, $(wc -l < "$T/arms" | tr -d ' ') arms"
    exit 0
fi
printf 'optchk: %s arm(s) did not keep what they promised\n' "$bad"
exit 1
