#!/bin/sh
# probe.sh see an encoding's whole opcode space in one llvm-mc call and
# print what each slot is, for one target. Writes spec insn lines on stdout.
#
#   sh gen/probe.sh FMT TGT BASE SHIFT NOP NDW [DW1]
#
# BASE is the low dword carrying the encoding bits and any operand bits a
# valid probe needs, SHIFT and NOP place the op field, NDW is how many
# dwords each probe carries and DW1 fills the second one. A second pass
# over vop3 with bits 14:8 naming s[2:3] marks the opcodes that print that
# pair as their second operand, which is what tells VOP3B from VOP3A. The
# VOP3P encoding sits inside the VOP3 opcode space on GFX9 and is a format
# of its own, so those words are stolen the way the SOPK and VOP2 holes are.

set -u

fmt=$1; tgt=$2; base=$(( $3 )); shift_=$4; n=$5; ndw=$6; dw1=$(( ${7:-0} ))

MC="${LLVM_MC:-}"
if [ -z "$MC" ]; then
    for c in /c/LLVM/bin/llvm-mc.exe llvm-mc /usr/bin/llvm-mc; do
        command -v "$c" >/dev/null 2>&1 && { MC="$c"; break; }
    done
fi
[ -n "$MC" ] || { echo "probe: no llvm-mc found" >&2; exit 1; }

stolen() {
    case "$fmt" in
        sopk) [ $(( $1 & 0xFF800000 )) -eq $(( 0xBE800000 )) ] ||
              [ $(( $1 & 0xFF800000 )) -eq $(( 0xBF000000 )) ] ||
              [ $(( $1 & 0xFF800000 )) -eq $(( 0xBF800000 )) ] ;;
        sop2) [ $(( $1 & 0xF0000000 )) -eq $(( 0xB0000000 )) ] ;;
        vop3) [ $(( $1 & 0xFF800000 )) -eq $(( 0xD3800000 )) ] ;;
        vop2*) [ $(( $1 & 0xFE000000 )) -eq $(( 0x7C000000 )) ] ||
              [ $(( $1 & 0xFE000000 )) -eq $(( 0x7E000000 )) ] ;;
        *) return 1 ;;
    esac
}

walk() {
    op=0
    while [ "$op" -lt "$n" ]; do
        w=$(( $1 | (op << shift_) ))
        if ! stolen "$w"; then
            printf '0x%02x,0x%02x,0x%02x,0x%02x' \
                $(( w & 0xff ))         $(( (w >> 8)  & 0xff )) \
                $(( (w >> 16) & 0xff )) $(( (w >> 24) & 0xff ))
            printf ',0x%02x,0x%02x,0x%02x,0x%02x' \
                $(( dw1 & 0xff ))         $(( (dw1 >> 8)  & 0xff )) \
                $(( (dw1 >> 16) & 0xff )) $(( (dw1 >> 24) & 0xff ))
            k=2
            while [ "$k" -le "$ndw" ]; do printf ',0x00,0x00,0x00,0x00'; k=$(( k + 1 )); done
            printf '\n'
        fi
        op=$(( op + 1 ))
    done | "$MC" --arch=amdgcn --mcpu="$tgt" --disassemble --show-encoding 2>/dev/null \
         | awk -v base="$1" -v shift_="$shift_" -v n="$n" '
        function hex(s,    i, v) {
            v = 0
            for (i = 3; i <= length(s); i++)
                v = v * 16 + index("0123456789abcdef", substr(s, i, 1)) - 1
            return v
        }
        /encoding: / {
            split($0, h, "encoding: ")
            gsub(/[][]/, "", h[2])
            split(h[2], b, ",")
            dw = hex(b[1]) + hex(b[2]) * 256 + hex(b[3]) * 65536 + hex(b[4]) * 16777216
            op = int(dw / 2 ^ shift_) % n
            pw = dw - base - op * (2 ^ shift_)
            if (pw < 0 || pw >= 2 ^ shift_) next
            if (op in seen) next
            seen[op] = 1
            sub(/^[ \t]+/, "", $0)
            mnem = $1
            if (mnem !~ /^(s|v|ds|flat|global|scratch|buffer)_/) next
            rest = $0
            sub(/^[^ ]+ +/, "", rest)
            split(rest, ops, ",")
            flag = (ops[2] ~ /^ *(s2|s\[2:3\])$/) ? "sdst" : "-"
            printf "%d %s %s %d\n", op, mnem, flag, pw
        }'
}

if [ "$fmt" = vop3 ]; then
    { walk "$base"; echo ==; walk $(( base | 0x200 )); } \
    | awk -v tgt="$tgt" '
        /^==$/ { two = 1; next }
        !two   { name[$1] = $2; pin[$1] = $4; next }
        $3 == "sdst" { sd[$1] = 1 }
        END {
            for (op in name)
                printf "insn %-22s op=0x%03X  pinw=%d  in %s..%s%s\n", name[op], op,
                       pin[op], tgt, tgt, (op in sd) ? "  is sdst" : ""
        }' | sort -t= -k2
else
    walk "$base" | awk -v tgt="$tgt" '
        { printf "insn %-22s op=0x%03X  pinw=%d  in %s..%s\n", $2, $1, $4, tgt, tgt }'
fi
