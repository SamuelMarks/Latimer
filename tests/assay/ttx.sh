#!/bin/sh
# ttx.sh -- assay every entry in spec/ttx/*.spec against Tenstorrent's own
# instruction definitions, in tt-llk's instructions/assembly.yaml.
#
# There is no Tensix assembler to differ against, so the needle is a second
# file rather than a second tool. The specs are generated from the TT_OP_*
# macros in ckernel_ops.h; the yaml beside them is written for verilog
# generation and functional coverage, states every opcode again and gives
# every argument a start_bit. Two descriptions of one encoding, and neither
# was written from the other.
#
# This is not a text diff. Every opcode 0 to 255 gets a probe word with no
# operand bits, and each instruction the yaml names gets one more with all
# twenty-four set and one per field carrying only that field's bits. The
# front end decodes them and has to answer with the mnemonic, the field
# count and the value the yaml's layout implies, so a wrong opcode, a wrong
# position and a wrong width all fail here.
#
# The yaml gives start_bit always and end_bit rarely, so a field runs to the
# next field's start unless it says otherwise, and the topmost runs to 23.
# That is the assumption ckernel_ops.h makes everywhere. Where the yaml says
# otherwise the two Tenstorrent files disagree, and ttx.want holds those.
#
# An argument name carrying spaces is read with underscores, because a C
# macro parameter cannot hold a space and so the spec has no other spelling
# available.
#
#   sh tests/assay/ttx.sh [-v]

set -u

VERBOSE=0
[ $# -gt 0 ] && [ "$1" = "-v" ] && VERBOSE=1

LLK="${TT_LLK:-}"
[ -n "$LLK" ] || { echo "assay: no tt-llk checkout, set TT_LLK to run this, skipping"; exit 0; }

REV=$(git -C "$LLK" rev-parse --short HEAD 2>/dev/null)
printf 'assay: %s, tt-llk %s\n' "$LLK" "${REV:-unknown}"

case $(uname -s) in MINGW*|MSYS*|CYGWIN*) X=.exe; DL= ;; *) X=; DL=-ldl ;; esac
BIN=obj/assay/ttx$X
mkdir -p obj/assay

LOBJ=$(${MAKE:-make} -s lobj 2>/dev/null)
[ -n "$LOBJ" ] || { echo "assay: the makefile named no objects"; exit 1; }
for o in $LOBJ; do
    [ -f "$o" ] || { echo "assay: build first, $o is missing"; exit 1; }
done

${CC:-gcc} -std=c99 -O2 -Iinclude -Itables -o "$BIN" tests/assay/ttx.c $LOBJ -lm $DL || exit 1

YAML='
function trim(s) { sub(/^[ \t]+/, "", s); sub(/[ \t\r]+$/, "", s); return s }
function ind(s) { match(s, /^ */); return RLENGTH }
function num(s,   i, v, d) {
    s = trim(s); sub(/[ \t]+#.*$/, "", s); v = 0
    if (substr(s, 1, 2) == "0x" || substr(s, 1, 2) == "0X") {
        for (i = 3; i <= length(s); i++) {
            d = index("0123456789abcdef", tolower(substr(s, i, 1)))
            if (d == 0) return -1
            v = v * 16 + d - 1
        }
        return v
    }
    return (s ~ /^[0-9]+$/) ? s + 0 : -1
}
function val(s,   q, c) {
    s = trim(substr(s, index(s, ":") + 1))
    sub(/[ 	]+#.*$/, "", s)
    q = sprintf("%c", 39)
    c = substr(s, 1, 1)
    if (length(s) > 1 && (c == "\"" || c == q) && substr(s, length(s), 1) == c)
        s = substr(s, 2, length(s) - 2)
    return trim(s)
}
function push(nm) { an[na] = nm; ab[na] = -1; ae[na] = -1; na++ }
function emit(   i, hi) {
    if (cur == "" || !(cur in op)) return
    printf "I %s %d %d\n", cur, op[cur], na
    for (i = 0; i < na; i++) {
        hi = (ae[i] >= 0) ? ae[i] : ((i + 1 < na) ? ab[i + 1] - 1 : 23)
        if (ab[i] < 0 || hi < ab[i] || hi > 23)
            printf "E %s field %s lies at %d:%d\n", cur, an[i], hi, ab[i]
        printf "F %s %s %d %d\n", cur, an[i], ab[i], hi
    }
}
function stash(   i, s) {
    if (anch != "") {
        s = ""
        for (i = 0; i < na; i++)
            s = s ((i > 0) ? "\034" : "") an[i] "\035" ab[i] "\035" ae[i]
        saved[anch] = s
    }
    anch = ""; inargs = 0
}
function replay(a,   i, k, p, m) {
    na = 0
    if (!(a in saved)) { printf "E %s aliases %s, which is undefined\n", cur, a; return }
    if (saved[a] == "") return
    m = split(saved[a], k, "\034")
    for (i = 1; i <= m; i++) {
        split(k[i], p, "\035")
        push(p[1]); ab[na - 1] = p[2] + 0; ae[na - 1] = p[3] + 0
    }
}
BEGIN { cur = ""; na = 0; inargs = 0; anch = ""; aind = 0 }
/^[A-Za-z_][A-Za-z0-9_]*:([ \t]|$|#)/ {
    stash(); emit()
    cur = $0; sub(/:.*$/, "", cur); na = 0
    next
}
cur == "" { next }
{ i = ind($0) }
inargs && i <= aind && $0 ~ /^ *[A-Za-z_][A-Za-z0-9_ ]*:/ { stash() }
$0 ~ /^ *op_binary:/ && i > 0 { op[cur] = num(val($0)); next }
$0 ~ /^ *arguments:/ && i > 0 {
    stash()
    v = val($0); na = 0; inargs = 1; aind = i; anch = ""
    if (substr(v, 1, 1) == "&") anch = substr(v, 2)
    else if (substr(v, 1, 1) == "*") { replay(substr(v, 2)); stash() }
    next
}
inargs && $0 ~ /^ *-[ \t]+name:/ { v = val($0); gsub(/ /, "_", v); push(v); next }
inargs && na > 0 && $0 ~ /^ *start_bit:[ \t]*[0-9]/ { ab[na - 1] = num(val($0)); next }
inargs && na > 0 && $0 ~ /^ *end_bit:[ \t]*[0-9]/   { ae[na - 1] = num(val($0)); next }
END { stash(); emit() }'

PROBE='
function tohex(v,   i, s, d) {
    s = ""
    for (i = 0; i < 8; i++) {
        d = v % 16
        s = substr("0123456789abcdef", d + 1, 1) s
        v = int(v / 16)
    }
    return s
}
function msk(n, k) { return 2 ^ (fhi[n, k] - flo[n, k] + 1) - 1 }
function word(w) { print tohex(w) > pf }
/^I / { ins[$3] = $2; nf[$2] = $4; next }
/^F / { k = fn[$2]++; fnm[$2, k] = $3; flo[$2, k] = $4; fhi[$2, k] = $5; next }
/^E / { printf "  BAD  %s\n", substr($0, 3); bad++; next }
END {
    p = 0
    for (o = 0; o < 256; o++) {
        if (!(o in ins)) {
            word(o * 16777216); print "R", p, o; p++
            continue
        }
        n = ins[o]
        word(o * 16777216)
        print "M", p, n
        print "N", p, nf[n]
        for (i = 0; i < nf[n]; i++) print "W", p, n, fnm[n, i], "0"
        p++
        word(o * 16777216 + 16777215)
        print "M", p, n
        for (i = 0; i < nf[n]; i++) print "W", p, n, fnm[n, i], sprintf("%x", msk(n, i))
        p++
        for (j = 0; j < nf[n]; j++) {
            word(o * 16777216 + msk(n, j) * 2 ^ flo[n, j])
            print "M", p, n
            for (i = 0; i < nf[n]; i++)
                print "W", p, n, fnm[n, i], (i == j) ? sprintf("%x", msk(n, i)) : "0"
            p++
        }
    }
    exit (bad > 0)
}'

CHECK='
function say(m) { printf "  BAD  %-10s %s\n", arch, m; bad++ }
function waived(f) { wu[insn, f] = 1; return 1 }
FILENAME == wv { if ($0 !~ /^#/ && NF >= 2) wai[$1, $2] = 1; next }
FILENAME == wf {
    if ($1 == "R")      { kind[$2] = "R"; opc[$2] = $3 }
    else if ($1 == "M") { kind[$2] = "M"; mn[$2] = $3 }
    else if ($1 == "N") nfw[$2] = $3
    else if ($1 == "W") { k = wn[$2]++; wfd[$2, k] = $4; wvl[$2, k] = $5 }
    next
}
{
    p = FNR - 1
    delete got
    ng = 0
    for (i = 2; i <= NF; i++) {
        e = index($i, "=")
        got[substr($i, 1, e - 1)] = substr($i, e + 1)
        ng++
    }
    n++
    if (kind[p] == "R") {
        if ($1 != "-") say(sprintf("%s decodes at opcode 0x%02x, which the yaml does not name", $1, opc[p]))
        next
    }
    if ($1 != mn[p]) {
        say(sprintf("%s decodes as %s", mn[p], $1))
        next
    }
    insn = mn[p]
    if (p in nfw) {
        n++
        if (ng != nfw[p])
            say(sprintf("%s decodes %d fields, the yaml gives %d", insn, ng, nfw[p]))
    }
    for (k = 0; k < wn[p]; k++) {
        f = wfd[p, k]
        n++
        if (!(f in got)) {
            if ((insn, f) in wai) { waived(f); n--; continue }
            say(sprintf("%s has no field %s", insn, f))
            continue
        }
        if (got[f] != wvl[p, k]) {
            if ((insn, f) in wai) { waived(f); n--; continue }
            say(sprintf("%s.%s reads %s where the yaml says %s", insn, f, got[f], wvl[p, k]))
        }
    }
    for (g in got) {
        if ((insn, g) in extra) continue
        ok = 0
        for (k = 0; k < wn[p]; k++) if (wfd[p, k] == g) ok = 1
        if (ok) continue
        extra[insn, g] = 1
        if ((insn, g) in wai) { waived(g); continue }
        n++
        say(sprintf("%s decodes a field %s the yaml does not name", insn, g))
    }
}
END {
    for (k in wai) if (!(k in wu)) {
        split(k, q, SUBSEP)
        say(sprintf("%s.%s is waived in ttx.want but agrees", q[1], q[2]))
    }
    for (k in wu) nwai++
    printf "%d %d %d\n", n, bad, nwai > sf
    for (k in wu) { split(k, q, SUBSEP); printf "%s.%s\n", q[1], q[2] > sf }
}'

RES=$(mktemp 2>/dev/null || echo "/tmp/ttxassay.$$")
trap 'rm -f "$RES" "$RES".*' EXIT

tot=0
totbad=0
totwai=0
for pair in wormhole:tt_llk_wormhole_b0 blackhole:tt_llk_blackhole; do
    arch=${pair%:*}
    dir=${pair#*:}
    y="$LLK/$dir/instructions/assembly.yaml"
    [ -f "$y" ] || { echo "assay: $y is missing"; exit 1; }

    awk "$YAML" "$y" > "$RES.y" || exit 1
    awk -v pf="$RES.p" "$PROBE" "$RES.y" > "$RES.w" || exit 1
    "./$BIN" "$arch" < "$RES.p" > "$RES.g" || exit 1

    awk -v a="[$arch]" '
        $0 == a { on = 1; next }
        /^\[/   { on = 0 }
        on && !/^#/ && NF >= 2 { print $1, $2 }
    ' tests/assay/ttx.want > "$RES.v"

    awk -v arch="$arch" -v wf="$RES.w" -v wv="$RES.v" -v sf="$RES.s" \
        "$CHECK" "$RES.v" "$RES.w" "$RES.g"

    read -r n b w < "$RES.s"
    tot=$(( tot + n ))
    totbad=$(( totbad + b ))
    totwai=$(( totwai + w ))
    printf '[%s] %s, %s instructions, %s checks\n' \
        "$arch" "spec/ttx/$arch.spec" "$(grep -c '^I ' "$RES.y")" "$n"
    [ "$VERBOSE" -eq 1 ] && tail -n +2 "$RES.s" | sort | sed 's/^/  waived /'
done

printf 'assay: %s checks agree, %s disagree, %s waived in ttx.want\n' \
    "$tot" "$totbad" "$totwai"
[ "$totbad" -eq 0 ]
