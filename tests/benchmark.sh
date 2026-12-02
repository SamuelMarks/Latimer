#!/bin/sh
# benchmark.sh -- how long Latimer takes, and how much that figure moves.
#
#   sh tests/benchmark.sh [-r N] [-c other/ltbench] [-g]
#
# A test is pass or fail. A benchmark is a number with a spread, and putting
# one inside the other means either asserting a threshold that fails on a busy
# afternoon or asserting nothing at all. So this is never part of make test,
# and it exits 0 whenever it measured, whatever the numbers say, and non-zero
# only when it could not measure.
#
# Faster than what: nothing stored. A tracked file of last week's milliseconds
# would join the category blas/base.txt is in, which spec/SOURCES.md says is a
# measurement rather than a thing that reproduces, and a wall clock is worse
# company than a mean: a driver update, a power profile or a busy afternoon all
# move it and none of them is the change under test. Two arms in one invocation
# put both numbers under the same machine, the same hour and the same page
# cache, which is what makes the difference between them about the code. The
# card is the other honest comparison and it answers a different question,
# since Latimer on this CPU against native on an Ada part is a ratio between
# two machines rather than an account of whether today helped.
#
# With no -c the run is compared against itself, so what it calls the
# difference between two identical things is this machine's noise floor.
#
# With -c the reference build here is arm A and the candidate named is arm B,
# and the rounds alternate A B B A rather than A B A B, so a machine that
# drifts over the run cannot lend one arm the second half of every pair.
#
# -B builds the harness and the corpus lists and measures nothing, which is
# what tests/optchk.sh wants of it: the digest it needs is the one this
# harness already keeps, and there is no second one worth writing.
#
# The translation corpus is obj/corpus and the kernels checked in under
# tests/. obj/rocm is deliberately not in it: 1153 files is more than the
# harness holds and a round over them takes long enough to be its own job.
# Point -f at a list to measure something else.
#
# -g is the GPU arm and answers a different question. The CPU host is the
# no-card fallback and is allowed to be slow; on a card the translated kernel
# competes against the original on the same silicon, so the two arms there are
# the original and Latimer's rather than two builds of Latimer. It emits every
# kernel for every GPU host, which needs no card, and then launches the ones
# named in the second list, which does. A card that is not here is named and
# not timed.

set -u

cd "$(dirname "$0")/.."

REPS=9
OTHER=""
ONLYB=0
GPU=""
while [ $# -gt 0 ]; do
    case "$1" in
    -r) [ $# -ge 2 ] || exit 2; REPS=$2; shift 2 ;;
    -c) [ $# -ge 2 ] || exit 2; OTHER=$2; shift 2 ;;
    -B) ONLYB=1; shift ;;
    -g) GPU=1; shift ;;
    *)  echo "usage: sh tests/benchmark.sh [-B] [-g] [-r N] [-c other/ltbench]"
        exit 2 ;;
    esac
done

case $(uname -s) in MINGW*|MSYS*|CYGWIN*) X=.exe; DL= ;; *) X=; DL=-ldl ;; esac
BIN=obj/bench/ltbench$X
mkdir -p obj/bench

LOBJ=$(${MAKE:-make} -s lobj 2>/dev/null)
[ -n "$LOBJ" ] || { echo "benchmark: the makefile named no objects"; exit 1; }
for o in $LOBJ; do
    [ -f "$o" ] || { echo "benchmark: build first, $o is missing"; exit 1; }
done
AOBJ=$(ls obj/asm/x86/*.o 2>/dev/null)

CF=$(printf "%s" "${LT_CFLAGS:--std=c99 -O2 -Iinclude -Itables}" | sed -e "s/-MMD//" -e "s/-MP//")
${CC:-gcc} $CF -Itests/bench -o "$BIN" tests/bench/*.c $LOBJ $AOBJ -lm $DL \
    || { echo "benchmark: it does not build, so nothing was measured"; exit 1; }

if [ -n "$GPU" ]; then
    ls obj/corpus/*.cubin tests/*.cubin tests/*.hsaco 2>/dev/null \
        > obj/bgpu.lst
    [ -s obj/bgpu.lst ] || { echo "benchmark: no kernel to emit"; exit 1; }
    : > obj/bgpux.lst
    for f in tests/kernels/tri_vadd.cubin obj/corpus/vector_add.cubin \
             obj/corpus/test_loop.cubin obj/corpus/test_lds.cubin \
             obj/corpus/test_shared2d.cubin obj/corpus/test_coop_groups.cubin \
             obj/corpus/test_dce.cubin obj/corpus/test_sched.cubin \
             obj/corpus/test_branch.cubin obj/corpus/mymathhomework.cubin; do
        [ -f "$f" ] && echo "$f" >> obj/bgpux.lst
    done
    printf 'benchmark: %s files to emit, %s to launch\n' \
        "$(wc -l < obj/bgpu.lst | tr -d ' ')" \
        "$(wc -l < obj/bgpux.lst | tr -d ' ')"
    "./$BIN" -g -r "$REPS"
    exit $?
fi

ls obj/corpus/*.cubin obj/corpus/*.ptx tests/*.hsaco tests/*.cubin \
   tests/*.ptx 2>/dev/null > obj/bench.lst
ls tests/*.hsaco tests/*.cubin tests/*.ptx 2>/dev/null > obj/bexec.lst
[ -s obj/bench.lst ] || {
    echo "benchmark: no kernel to translate, so there is nothing to time"
    exit 1
}
printf 'benchmark: %s files to translate, %s to run\n' \
    "$(wc -l < obj/bench.lst | tr -d ' ')" \
    "$(wc -l < obj/bexec.lst | tr -d ' ')"

[ "$ONLYB" -eq 0 ] || exit 0

if [ -z "$OTHER" ]; then
    "./$BIN" -r "$REPS"
    exit $?
fi

[ -x "$OTHER" ] || { echo "benchmark: $OTHER is not here to compare against"
                     exit 1; }

REC=obj/bench/rec.txt
: > "$REC"
i=0
n=$((REPS * 2))
while [ "$i" -lt "$n" ]; do
    if [ $(( ((i + 1) / 2) % 2 )) -eq 0 ]; then
        "./$BIN" --round A >> "$REC" || exit 1
    else
        "$OTHER" --round B >> "$REC" || exit 1
    fi
    i=$((i + 1))
done
printf 'benchmark: A is %s, B is %s, %s rounds each\n' "$BIN" "$OTHER" "$REPS"
"./$BIN" --sum < "$REC"
