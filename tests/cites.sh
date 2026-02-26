#!/bin/sh
# cites.sh -- a fact about somebody else's hardware says where it was read.
#
# Every `/* per TAG LOCATOR */` names a tag from the ```tags block in
# spec/SOURCES.md, so the citation and the manifest check each other. A
# citation that explains anything is prose wearing a tag, so the shape is
# enforced as well as the tag.
#
# The coverage gate is the third check. A constant chosen by which chip is
# being targeted is a hardware fact by construction, so the function that
# writes it must carry a citation. That is narrow on purpose: it is the shape
# `snull` had, which the manifest and the shape checks both let through.
#
#   sh tests/cites.sh

set -u

cd "$(dirname "$0")/.."
bad=0
SRC=$(ls src/*.c src/*/*.c src/*/*/*.c include/*.h tables/*.c gen/*.ml gen/*.py \
         tools/*.c pythia/gen/*.ml pythia/tools/*.c \
         tests/*.c tests/*.sh tests/assay/*.c tests/assay/*.sh \
         tests/bench/*.c tests/bench/*.h 2>/dev/null \n      | grep -v '^tests/cites.sh$')
HW=$(ls src/*/*.c src/*/*/*.c 2>/dev/null)
T=/tmp/lt_cites.$$

sed -n '/^```tags$/,/^```$/p' spec/SOURCES.md | sed '1d;$d' | awk 'NF{print $1}' > "$T"
if [ ! -s "$T" ]; then
    echo "[cites] spec/SOURCES.md has no tags block"
    rm -f "$T"
    exit 1
fi

echo "[cites] every citation is one line and says nothing else"
sh1=$( { grep -rnoE '/\* per [^*]*\*/' $SRC 2>/dev/null \
         | grep -vE '/\* per [a-z0-9][A-Za-z0-9._/-]*( [^ ,]+){1,6} \*/$'
         grep -rnoE '# per .*$' $SRC 2>/dev/null \
         | grep -vE '# per [a-z0-9][A-Za-z0-9._/-]*( [^ ,]+){1,6}$'
       } )
if [ -n "$sh1" ]; then
    printf '%s\n' "$sh1" | sed 's/^/  /'
    printf '     the shape is /* per TAG LOCATOR */, no commas and no clauses\n'
    bad=$((bad + $(printf '%s\n' "$sh1" | wc -l)))
else
    echo "  clean"
fi

echo "[cites] every citation names a tag spec/SOURCES.md lists"
miss=$( { grep -rhoE '/\* per [a-z0-9][A-Za-z0-9._/-]*' $SRC 2>/dev/null | sed 's|/\* per ||'
          grep -rhoE '# per [a-z0-9][A-Za-z0-9._/-]*'   $SRC 2>/dev/null | sed 's|# per ||'
        } | sort -u \
       | while read -r t; do
             grep -qx "$t" "$T" || echo "  $t is cited and the tags block does not name it"
         done)
if [ -n "$miss" ]; then
    printf '%s\n' "$miss"
    bad=1
else
    n=$(grep -rhoE '(/\* per |# per )' $SRC 2>/dev/null | wc -l | tr -d ' ')
    echo "  clean, $n citations against $(wc -l < "$T" | tr -d ' ') tags, $(printf '%s\n' $SRC | wc -l | tr -d ' ') files scanned"
fi
rm -f "$T"

echo "[cites] a citation sits with the fact, not at the top of a file"
top=$(for f in $(printf %s "$SRC" | tr " " "
" | grep -E "\.(c|h)$"); do
          awk -v F="$f" 'FNR <= 12 && /\/\* per /{ print "  " F ":" FNR }' "$f"
      done)
if [ -n "$top" ]; then
    printf '%s\n' "$top"
    printf '     put it on the line that writes the bits\n'
    bad=$((bad + $(printf '%s\n' "$top" | wc -l)))
else
    echo "  clean"
fi

echo "[cites] a constant chosen by target says where it was read"
cov=$(awk '
/^[a-zA-Z_].*\(|^static .*\(/ { fn=$0; sub(/\(.*/,"",fn); at=FNR; cite=0; hw=0 }
/\/\* per / { cite=1 }
{
  if ($0 ~ /LT_(G_GFX|S_SM|T_WORMHOLE|T_BLACKHOLE)[A-Z0-9_]*/) {
    s=$0
    while (match(s, /[^A-Za-z_0-9]0[xX][0-9A-Fa-f]+u?|[^A-Za-z_0-9][0-9]+u?/)) {
      v=substr(s,RSTART,RLENGTH); sub(/^[^A-Za-z_0-9]/,"",v); sub(/u$/,"",v)
      if (v != "0" && v != "1") hw=1
      s=substr(s,RSTART+RLENGTH)
    }
  }
}
/^\}/ { if (hw && !cite) print "  " FILENAME ":" at ": " fn; hw=0; cite=0 }
' $HW)
if [ -n "$cov" ]; then
    printf '%s\n' "$cov"
    printf '     a value that differs by chip came from somewhere; say where\n'
    bad=$((bad + $(printf '%s\n' "$cov" | wc -l)))
else
    echo "  clean"
fi

if [ "$bad" -ne 0 ]; then
    echo "cites: failed"
    exit 1
fi
echo "cites: clean"
