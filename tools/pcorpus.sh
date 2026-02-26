#!/bin/sh
# pcorpus.sh -- build the PTX corpus spec/ptx/corpus.spec asks for.
#
#   sh tools/pcorpus.sh [outdir]
#
# BOOTH names the compiler and SRC the tree it is pointed at. Either may be
# missing; the corpus is then thinner and the run says so.

set -u

SPEC=spec/ptx/corpus.spec
OUT=${1:-obj/pcx}

BOOTH=${BOOTH:-}

# ---- Where a thing came from ----

pin() {
    git -C "$1" rev-parse --short HEAD 2>/dev/null || echo "not a checkout"
}

# ---- Compiler ----

if [ -z "$BOOTH" ]; then
    for p in kath kath.exe; do
        q=$(command -v "$p" 2>/dev/null) && { BOOTH=$q; break; }
    done
fi

[ -n "$BOOTH" ] \
    && echo "pcorpus: booth $BOOTH at $(pin "$(dirname "$BOOTH")")" \
    || echo "pcorpus: no booth"
[ -n "$BOOTH" ] || { echo "pcorpus: nothing on this machine emits PTX"; exit 1; }

[ -f "$SPEC" ] || { echo "pcorpus: no $SPEC"; exit 1; }
rm -rf "$OUT" 2>/dev/null
mkdir -p "$OUT"

# ---- One translation unit ----

one() {
    n=$(basename "$1" | sed 's/\.[^.]*$//')
    if "$BOOTH" --nvidia-ptx $INC -o "$OUT/$n.ptx" "$1" >/dev/null 2>&1
    then echo o >> "$OUT/tally"
    else echo x >> "$OUT/tally"; rm -f "$OUT/$n.ptx"; fi
}

: > "$OUT/tally"

sed 's/#.*//' "$SPEC" | while read -r kind a b; do
    case ${kind:-} in
        tree) ;;
        *) continue ;;
    esac
    [ -n "${b:-}" ] || continue

    SRC=$a
    if [ ! -d "$SRC" ]; then
        echo "pcorpus: no tree at $SRC, skipped"
        continue
    fi

    INC=""
    for d in $(echo "$b" | tr ',' ' '); do
        case $d in
            +*) INC="$INC -I $SRC/${d#+}" ;;
            *)  GLOB="$SRC/$d" ;;
        esac
    done

    echo "pcorpus: $SRC at $(pin "$SRC")"
    for f in $GLOB; do
        [ -f "$f" ] || continue
        one "$f"
    done
done

n=$(grep -c o "$OUT/tally" 2>/dev/null || echo 0)
x=$(grep -c x "$OUT/tally" 2>/dev/null || echo 0)
rm -f "$OUT/tally"
e=$(grep -h '^\.\(visible \)\?\.\?entry' "$OUT"/*.ptx 2>/dev/null | wc -l)
printf 'pcorpus: %s built, %s refused to compile, %s entries, in %s\n' \
       "$n" "$x" "$e" "$OUT"
