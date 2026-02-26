#!/bin/sh
# regen.sh -- the generators that write into spec/ reproduce what is committed.
#
# make gen checks spec/ -> tables/. It does not check the arrow before it, the
# one from a vendor document or an assembler probe into spec/, because those
# generators are run by hand and need inputs a clone has not got. So a row
# added to a generated spec by hand looks fine until somebody regenerates and
# it disappears. Five had gone in that way by 2026-09-08.
#
# The ```gen block in spec/SOURCES.md names each generator and the tag whose
# path is its input. Each runs over a copy of the tree, and what it writes is
# compared with what is committed. An absent input skips that generator by
# name rather than failing a stranger for a checkout they were never given.
#
# The ```hand block names the spec files that look generated and are not, so
# the day a generator grows to cover one the two claims collide here rather
# than in somebody's afternoon. Pythia is the reason it exists: it writes
# journals under obj/ and a person writes the row, so there is no output to
# compare and byte for byte would be the wrong question.
#
# The ```check block names the generators that write tracked files somewhere
# other than spec/, which is what kept them out of the block above. Each one
# renders what it would write and says whether that is what is committed, so
# the sandbox here does not have to learn where every generator's output goes.
#
#   sh tests/regen.sh [name ...]

set -u

cd "$(dirname "$0")/.."
bad=0
ran=0
T=/tmp/lt_regen.$$
OLD=200001010000
CUT=200506060000

trap 'rm -rf "$T"' EXIT INT TERM
mkdir -p "$T" || exit 1

DOCS="${LT_DOCS:-}"
command -v python >/dev/null 2>&1 || python() { python3 "$@"; }

# Every spec file a generator wrote, so two of them claiming one file is
# caught rather than left to whichever ran last.
OWNED="$T/owned"
: > "$OWNED"

sed -n '/^```gen$/,/^```$/p' spec/SOURCES.md | sed '1d;$d' | awk 'NF' > "$T/gen"
[ -s "$T/gen" ] || { echo "[regen] spec/SOURCES.md has no gen block"; exit 1; }

sed -n '/^```tags$/,/^```$/p' spec/SOURCES.md | sed '1d;$d' | awk 'NF{print $1, $2}' > "$T/tags"
[ -s "$T/tags" ] || { echo "[regen] spec/SOURCES.md has no tags block"; exit 1; }

sed -n '/^```hand$/,/^```$/p' spec/SOURCES.md | sed '1d;$d' | awk 'NF{print $1}' > "$T/hand"
[ -s "$T/hand" ] || { echo "[regen] spec/SOURCES.md has no hand block"; exit 1; }

# The same resolution tests/sources.sh does, so the two agree on where a tag
# points before one of them says a thing is missing.
resolve() {
    p=$(awk -v t="$1" '$1 == t { print $2; exit }' "$T/tags")
    case "$p" in
    "")             echo "" ;;
    /*|[A-Za-z]:/*) echo "$p" ;;
    documents/*)    echo "$DOCS/$p" ;;
    *)              echo "$p" ;;
    esac
}

while read -r name tag cmd; do
    [ $# -eq 0 ] || case " $* " in *" $name "*) ;; *) continue ;; esac

    IN=$(resolve "$tag")
    if [ -z "$IN" ]; then
        echo "[regen] $name: $tag is not a tag spec/SOURCES.md lists"
        bad=1
        continue
    fi
    if [ ! -e "$IN" ]; then
        echo "[regen] $name: skipped, $tag is not at $IN"
        continue
    fi

    echo "[regen] $name: $cmd"
    ran=$((ran + 1))
    R="$T/$name"
    rm -rf "$R"
    mkdir -p "$R/gen"
    cp -r spec "$R/spec"
    cp gen/*.py gen/probe.sh "$R/gen/"

    # Date every copy before the run so what the generator writes is exactly
    # what comes back newer, and the file list is derived rather than listed
    # here where it would rot.
    find "$R/spec" -type f -exec touch -t "$OLD" {} +
    touch -t "$CUT" "$R/stamp"

    ( cd "$R" && eval "$cmd" ) > "$T/out" 2>&1
    rc=$?
    sed 's/^/    /' < "$T/out"
    if [ "$rc" -ne 0 ]; then
        echo "  $name exited $rc"
        bad=1
        continue
    fi

    ( cd "$R" && find spec -type f -newer stamp ) | sort > "$T/wrote"
    if [ ! -s "$T/wrote" ]; then
        echo "  $name wrote nothing"
        bad=1
        continue
    fi

    n=0
    d=0
    while read -r f; do
        n=$((n + 1))
        echo "$f $name" >> "$OWNED"
        if ! cmp -s "$R/$f" "$f"; then
            echo "  $f is not what $name produces:"
            diff -u "$f" "$R/$f" | sed -n '3,20p' | sed 's/^/    /'
            d=$((d + 1))
            bad=1
        fi
        head -1 "$R/$f" | grep -qE '^# Generated from .* by gen/[a-z0-9]+\.py\. Do not edit\.$' || {
            echo "  $f does not say on its first line that it is generated"
            bad=1
        }
    done < "$T/wrote"
    if [ "$d" -eq 0 ]; then
        echo "  byte for byte, $n files"
    else
        echo "  $d of $n differ"
    fi
done < "$T/gen"

if [ "$ran" -gt 0 ]; then
    echo "[regen] no spec file has two generators"
    dup=$(awk '{ print $1 }' "$OWNED" | sort | uniq -d)
    if [ -n "$dup" ]; then
        for f in $dup; do
            echo "  $f is written by$(awk -v f="$f" '$1 == f { printf " %s", $2 }' "$OWNED")"
        done
        bad=1
    else
        echo "  clean, $(wc -l < "$OWNED" | tr -d ' ') files"
    fi
fi

echo "[regen] a hand-maintained spec says so, and no generator writes one"
while read -r f; do
    if [ ! -f "$f" ]; then
        echo "  $f is in the hand block and is not here"
        bad=1
        continue
    fi
    grep -q "^source " "$f" || {
        echo "  $f names no source, so nothing says where its facts come from"
        bad=1
    }
    head -1 "$f" | grep -qE '^# Generated from .* Do not edit\.$' && {
        echo "  $f says it is generated and the hand block says it is not"
        bad=1
    }
    awk -v f="$f" '$1 == f { print "  " $1 " is hand-maintained and " $2 " writes it"; e=1 }
         END { exit e ? 1 : 0 }' "$OWNED" || bad=1
done < "$T/hand"
[ "$bad" -eq 0 ] && echo "  clean, $(wc -l < "$T/hand" | tr -d ' ') files"

echo "[regen] the generators that write outside spec/ check themselves"
sed -n '/^```check$/,/^```$/p' spec/SOURCES.md | sed '1d;$d' | awk 'NF' > "$T/chk"
[ -s "$T/chk" ] || { echo "[regen] spec/SOURCES.md has no check block"; exit 1; }

while read -r name cmd; do
    [ $# -eq 0 ] || case " $* " in *" $name "*) ;; *) continue ;; esac

    ran=$((ran + 1))
    eval "$cmd" > "$T/out" 2>&1
    rc=$?
    sed 's/^/  /' < "$T/out"
    if [ "$rc" -ne 0 ]; then
        echo "  $name exited $rc"
        bad=1
    fi
done < "$T/chk"

echo "[regen] the generators that write to stdout are not run here"
echo "  mkkfd, mkdrm, mksysf, mkkern and mkreg need the Linux uapi headers"
echo "  and a compiler that builds a probe against them. See spec/SOURCES.md."

if [ "$bad" -ne 0 ]; then
    echo "regen: failed"
    exit 1
fi
[ "$ran" -eq 0 ] && { echo "regen: clean, no generator input is here so none was run"; exit 0; }
echo "regen: clean"
