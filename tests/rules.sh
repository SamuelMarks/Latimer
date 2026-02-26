#!/bin/sh
# rules.sh -- the rules a script can actually check.
#
#   sh tests/rules.sh
#
# Headers are scanned as well as sources. include/kauri.h is a single-header
# library, so its implementation is a header, and a rule that only reads .c
# files would not see it.
#
# Rule 3 has one declared exception, include/kauri.h. Kauri chains extra
# blocks out of malloc when an arena runs dry. src/dev/api/lt_arena.c leaves
# KAURI_CHAIN undefined, so that path is preprocessed away and the object
# carries no reference to malloc or free. The exception is only worth the
# paper it is written on while the switch stays off, so the switch is
# checked below rather than assumed.

set -u

SRC=$(find src -name '*.c' 2>/dev/null)
HDR=$(find include -name '*.h' 2>/dev/null)
ALL="$SRC $HDR"
KAEXC=include/kauri.h
bad=0

hit() {
    bad=$((bad + 1))
    printf '  %s\n' "$1"
}

echo "[rules] 1  no goto, setjmp or longjmp"
for f in $ALL; do
    grep -nE '\b(goto|setjmp|longjmp)\b' "$f" | while read -r l; do
        printf '  %s:%s\n' "$f" "$l"
    done
done
n=$(grep -lE '\b(goto|setjmp|longjmp)\b' $ALL 2>/dev/null | wc -l)
[ "$n" -eq 0 ] || bad=$((bad + n))

echo "[rules] 3  no allocation, bar Kauri's block chain, which is not compiled"
ALLOC='\b(malloc|calloc|realloc|free)\s*\('
[ -f "$KAEXC" ] && grep -HnE "$ALLOC" "$KAEXC" | sed 's/^/  exception: /'
for f in $ALL; do
    [ "$f" = "$KAEXC" ] && continue
    grep -nE "$ALLOC" "$f" | while read -r l; do
        printf '  %s:%s\n' "$f" "$l"
    done
done
for f in $ALL; do
    [ "$f" = "$KAEXC" ] && continue
    grep -qE "$ALLOC" "$f" 2>/dev/null && bad=$((bad + 1))
done

chain=$(grep -rnE '#[[:space:]]*define[[:space:]]+KAURI_CHAIN[[:space:]]+[1-9]|-D[[:space:]]*KAURI_CHAIN' \
        src include tests Makefile 2>/dev/null | grep -v 'KAURI_CHAIN=0')
if [ -n "$chain" ]; then
    printf '%s\n' "$chain" | while read -r l; do
        printf '  the exception assumes KAURI_CHAIN is off: %s\n' "$l"
    done
    bad=$((bad + $(printf '%s\n' "$chain" | wc -l)))
fi

echo "[rules] 4  no function longer than 60 lines"
long=$(for f in $ALL; do
    awk -v F="$f" '
        /^\{/ { s = NR }
        /^\}/ { if (s && NR - s + 1 > 60) printf "  %s:%d is %d lines\n", F, s, NR - s + 1; s = 0 }
    ' "$f"
done)
[ -z "$long" ] || { printf '%s\n' "$long"; bad=$((bad + $(printf '%s\n' "$long" | wc -l))); }

echo "[rules] 9  no function pointers, bar the call into emitted code, the helpers it calls back into, the callbacks HSA hands the client, the addresses cuGetProcAddress hands out, the Vulkan entry points, the driver entry points a card-backed device runs through and the thread the doorbell page is watched from"
DEPART='lt_kfn_t|lt_f32fn_t|lt_f64fn_t|lt_lnfn_t|lt_skfn_t|lt_slfn_t|lt_sf32_t|lt_sf64_t|lt_rkfn_t|lt_rlfn_t|lt_rf32_t|lt_rf64_t|lt_hacb_t|lt_hrcb_t|lt_hpcb_t|lt_hqcb_t|lt_cufn_t|lt_thrfn_t|lt_vk[a-z0-9]+_t|lt_nd[a-z0-9]+_t|lt_ad[a-z0-9]+_t'
grep -HnE "^typedef.*($DEPART)" include/lt_x86.h include/lt_sve.h include/lt_rv.h include/lt_hsa.h include/lt_dev.h include/lt_vk.h include/lt_kfd.h include/lt_nvd.h include/lt_amdd.h | sed 's/^/  departure: /'
fp=$(grep -nE '\(\s*\*[a-zA-Z_][a-zA-Z0-9_]*\s*\)\s*\(' $ALL 2>/dev/null \
     | grep -vE "$DEPART")
[ -z "$fp" ] || { printf '%s\n' "$fp" | while read -r l; do hit "$l"; done
                  bad=$((bad + $(printf '%s\n' "$fp" | wc -l))); }

echo "[rules] 10 a name is eight characters, lt_ included, bar Laene and the eighteen that are nine"
NLONG='lt_dvbits|lt_dvdbas|lt_dvfree|lt_dvmbas|lt_dvnprp|lt_dvpool|lt_dvpset|lt_dvtick|lt_dvtrap|lt_itbits|lt_knmiss|lt_kwhich|lt_nvexit|lt_nvmovc|lt_nvmovi|lt_nvmovu|lt_nvwait|lt_xvfyon'
echo "  departure: lt_laene_* , four of them, the subsystem was granted its name"
printf '  departure: %s, nine characters each
' "$(printf '%s' "$NLONG" | tr '|' ' ')"
nm=$(grep -rhoE 'lt_[a-z0-9_]+\(' $HDR 2>/dev/null | tr -d '(' | sort -u      | awk 'length($0) > 8' | grep -vE "^($NLONG|lt_laene_)")
[ -z "$nm" ] || { printf '%s
' "$nm" | while read -r n; do
                      printf '  %s is %s characters
' "$n" "$(printf '%s' "$n" | wc -c)"
                  done
                  bad=$((bad + $(printf '%s
' "$nm" | wc -l))); }

na=$(grep -hc 'assert(' $ALL 2>/dev/null | awk '{s += $1} END {print s + 0}')
nf=$(grep -hcE '^\{' $ALL 2>/dev/null | awk '{s += $1} END {print s + 0}')
printf '[rules] 5  %s assertions across %s functions, target is two each\n' "$na" "$nf"

if [ "$bad" -eq 0 ]; then
    echo "rules: clean"
    exit 0
fi
printf 'rules: %s violation(s)\n' "$bad"
exit 1
