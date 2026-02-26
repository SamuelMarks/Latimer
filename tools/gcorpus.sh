#!/bin/sh
# gcorpus.sh -- build the AMDGCN kernels spec/gcn/corpus.spec asks for.
#
#   sh tools/gcorpus.sh [outdir]
#
# BOOTH and CLANG name the two compilers. Either may be missing; the corpus
# is then thinner and the run says so.

set -u

SPEC=spec/gcn/corpus.spec
OUT=${1:-obj/gcx}

BOOTH=${BOOTH:-}
CLANG=${CLANG:-}

# ---- Compilers ----

if [ -z "$BOOTH" ]; then
    for p in kath kath.exe; do
        q=$(command -v "$p" 2>/dev/null) && { BOOTH=$q; break; }
    done
fi
if [ -z "$CLANG" ]; then
    for p in /c/LLVM/bin/clang.exe clang; do
        q=$(command -v "$p" 2>/dev/null) && { CLANG=$q; break; }
    done
fi
if [ -n "$CLANG" ]; then
    "$CLANG" --print-targets 2>/dev/null | grep -q amdgcn || CLANG=
fi

[ -n "$BOOTH" ] && echo "gcorpus: booth $BOOTH" || echo "gcorpus: no booth"
[ -n "$CLANG" ] && echo "gcorpus: clang $CLANG" || echo "gcorpus: no clang with an amdgcn target"
if [ -z "$BOOTH" ] && [ -z "$CLANG" ]; then
    echo "gcorpus: nothing on this machine compiles for AMD"
    exit 1
fi

[ -f "$SPEC" ] || { echo "gcorpus: no $SPEC"; exit 1; }
rm -rf "$OUT" 2>/dev/null
mkdir -p "$OUT"

CLOPT="-x cl -Xclang -finclude-default-header -cl-std=CL2.0 -nogpulib -O2 -Wno-everything"

# ---- Types ----

cuty() {
    case $1 in
        i32) echo int ;;         u32) echo unsigned ;;
        i64) echo "long long" ;; u64) echo "unsigned long long" ;;
        f32) echo float ;;       f64) echo double ;;
        *)   echo "" ;;
    esac
}

clty() {
    case $1 in
        i32) echo int ;;   u32) echo uint ;;
        i64) echo long ;;  u64) echo ulong ;;
        f32) echo float ;; f64) echo double ;;
        *)   echo "" ;;
    esac
}

# ---- One kernel ----

cub() {
    {
        printf '__global__ void %s(%s *a, %s *b, %s *c, int n)\n{\n' "$1" "$CT" "$CT" "$CT"
        printf '    int i = blockIdx.x * blockDim.x + threadIdx.x;\n'
        printf '    if (i < n) { %s }\n}\n' "$CB"
    } > "$OUT/$1.cu"
    if "$BOOTH" --amdgpu-bin "--$2" -o "$OUT/$1.hsaco" "$OUT/$1.cu" >/dev/null 2>&1
    then echo o >> "$OUT/tally"
    else echo x >> "$OUT/tally"; rm -f "$OUT/$1.hsaco"; fi
}

clb() {
    {
        printf '__kernel void %s(__global %s *a, __global %s *b, __global %s *c, int n)\n{\n' "$1" "$LT" "$LT" "$LT"
        printf '    int i = (int)(__builtin_amdgcn_workgroup_id_x() * 64u\n'
        printf '                  + __builtin_amdgcn_workitem_id_x());\n'
        printf '    if (i < n) { %s }\n}\n' "$LB"
    } > "$OUT/$1.cl"
    if "$CLANG" $CLOPT --target=amdgcn-amd-amdhsa "-mcpu=$2" \
         -o "$OUT/$1.hsaco" "$OUT/$1.cl" >/dev/null 2>&1
    then echo o >> "$OUT/tally"
    else echo x >> "$OUT/tally"; rm -f "$OUT/$1.hsaco"; fi
}

# ---- The spec ----

TGTS=$(awk '/^target/ { $1 = ""; print; exit }' "$SPEC")
[ -n "$TGTS" ] || { echo "gcorpus: $SPEC names no target"; exit 1; }

echo "gcorpus: targets$TGTS"
: > "$OUT/tally"

sed 's/#.*//' "$SPEC" | while read -r kind tys name body; do
    case ${kind:-} in
        op|cu|cl) ;;
        *) continue ;;
    esac
    [ -n "${body:-}" ] || continue

    for ty in $(echo "$tys" | tr ',' ' '); do
        CT=$(cuty "$ty"); LT=$(clty "$ty")
        [ -n "$CT" ] || continue
        CB=$(printf '%s' "$body" | sed "s/[\$]T/$CT/g")
        LB=$(printf '%s' "$body" | sed "s/[\$]T/$LT/g")

        for tgt in $TGTS; do
            case $kind in
                op) [ -n "$BOOTH" ] && cub "cu_${name}_${ty}_${tgt}" "$tgt"
                    [ -n "$CLANG" ] && clb "cl_${name}_${ty}_${tgt}" "$tgt" ;;
                cu) [ -n "$BOOTH" ] && cub "cu_${name}_${ty}_${tgt}" "$tgt" ;;
                cl) [ -n "$CLANG" ] && clb "cl_${name}_${ty}_${tgt}" "$tgt" ;;
            esac
        done
    done
    printf '  %-3s %-7s %s\n' "$kind" "$name" "$tys"
done

n=$(grep -c o "$OUT/tally" 2>/dev/null || echo 0)
x=$(grep -c x "$OUT/tally" 2>/dev/null || echo 0)
rm -f "$OUT/tally"
printf 'gcorpus: %s built, %s refused to compile, in %s\n' "$n" "$x" "$OUT"
