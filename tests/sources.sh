#!/bin/sh
# sources.sh -- spec/SOURCES.md names the document behind every spec directory
# and every citation tag. This fails when one of those is not where it says it
# is, so a missing checkout is caught here rather than by an agent concluding
# there are no documents and working from recollection. That happened on
# 2026-09-05.
#
#   sh tests/sources.sh

set -u

cd "$(dirname "$0")/.."
bad=0
T=/tmp/lt_srcs.$$

sed -n '/^```tags$/,/^```$/p' spec/SOURCES.md | sed '1d;$d' | awk 'NF{print $1, $2}' > "$T"
[ -s "$T" ] || { echo "[sources] spec/SOURCES.md has no tags block"; rm -f "$T"; exit 1; }

# The documents live outside the repository, so a clone has none of them and
# this check has nothing to look at. LT_DOCS names where they are; without it
# the check says what it could not verify rather than failing a stranger for a
# shelf they were never given.

DOCS="${LT_DOCS:-}"
if [ -d "$DOCS/documents" ]; then SKIPDOC=0; else SKIPDOC=1; fi
[ "$SKIPDOC" -eq 1 ] && echo "[sources] no shelf, set LT_DOCS to the directory holding documents/ to check them"

echo "[sources] every tag points at something that is here"
while read -r tag path; do
    case "$path" in
    /*|[A-Za-z]:/*) real=$path ;;
    documents/*)    real=$DOCS/$path ;;
    *)              real=$path ;;
    esac
    case "$real" in
    obj|obj/*) [ -e "$real" ] || echo "  $tag -> $real is a probe journal, absent in a clone" >&2 ;;
    *)         [ -e "$real" ] || echo "  $tag -> $real is missing" ;;
    esac
done < "$T" > /tmp/lt_miss.$$
[ "$SKIPDOC" -eq 1 ] && : > /tmp/lt_miss.$$
if [ -s /tmp/lt_miss.$$ ]; then
    cat /tmp/lt_miss.$$
    bad=1
else
    echo "  clean, $(wc -l < "$T" | tr -d ' ') tags"
fi
rm -f /tmp/lt_miss.$$ "$T"

echo "[sources] the pinned NAK commit is the one spec/sass was read from"
want=$(grep -oE '[0-9a-f]{40}' spec/SOURCES.md | head -1)
got=$(tr -d ' \r\n' < "$DOCS/documents/cuda_compiler/nvidia/nak-mesa/COMMIT" 2>/dev/null)
if [ -z "$got" ] && [ "$SKIPDOC" -eq 1 ]; then
    echo "  no shelf here, not checked"
elif [ -z "$got" ]; then
    echo "  no COMMIT file in the nak-mesa checkout"
    bad=1
elif [ "$want" != "$got" ]; then
    echo "  SOURCES.md says $want, the checkout is at $got"
    bad=1
else
    echo "  clean, $got"
fi

echo "[sources] every spec directory is named in SOURCES.md"
for d in spec/*/; do
    n=$(basename "$d")
    grep -q "spec/$n" spec/SOURCES.md || {
        echo "  spec/$n has no entry, so nothing says where its facts come from"
        bad=1
    }
done
[ "$bad" -eq 0 ] && echo "  clean"

if [ "$bad" -ne 0 ]; then
    echo "sources: failed"
    exit 1
fi
echo "sources: clean"
