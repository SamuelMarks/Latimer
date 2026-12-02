; lt_vld.asm -- move one guest VGPR between the register file and the four
; zmm quarters that hold it, under the EXEC mask. A wave64 VGPR is 64 lanes
; of 32 bits and a zmm holds 16, so it's four registers and four mask slices.

%include "lt_abi.inc"

    section .text

; ---- lt_vld : load one guest VGPR into zmm0-3 under EXEC ----
;
;  in    LT_ARG0   &wave.vgpr[n], 64-byte aligned
;        k1-k4     EXEC bits 0..15, 16..31, 32..47, 48..63
;  out   zmm0-3    guest lanes in the same four quarters
;  clobbers  zmm0-3 only. No stack use, so no LT_VPROLOGUE even on Win64.
;
;  {z} zeroes the lanes that are off. That's right for a fresh definition
;  and wrong for a partial update, where the old lanes have to survive.
;
;  vmovaps on purpose. The register file is 64-byte aligned from init, so a
;  fault here is a bug upstream in the allocator. Don't "fix" it to vmovups.

LT_FUNC lt_vld
    vmovaps zmm0{k1}{z}, [LT_ARG0]          ; lanes  0..15
    vmovaps zmm1{k2}{z}, [LT_ARG0 + 64]     ; lanes 16..31
    vmovaps zmm2{k3}{z}, [LT_ARG0 + 128]    ; lanes 32..47
    vmovaps zmm3{k4}{z}, [LT_ARG0 + 192]    ; lanes 48..63
    ret

; ---- lt_vst : store zmm0-3 back to one guest VGPR under EXEC ----
;
;  in    LT_ARG0   &wave.vgpr[n], 64-byte aligned
;        k1-k4     EXEC, sliced as above
;        zmm0-3    the value to write back
;  out   memory updated in the active lanes and nowhere else
;
;  No {z}. A lane that's off doesn't write, and NASM refuses {z} on a store,
;  which is the one kindness AVX-512 has ever extended to anybody.

LT_FUNC lt_vst
    vmovaps [LT_ARG0]{k1},       zmm0       ; lanes  0..15
    vmovaps [LT_ARG0 + 64]{k2},  zmm1       ; lanes 16..31
    vmovaps [LT_ARG0 + 128]{k3}, zmm2       ; lanes 32..47
    vmovaps [LT_ARG0 + 192]{k4}, zmm3       ; lanes 48..63
    ret

    LT_ENDFILE
