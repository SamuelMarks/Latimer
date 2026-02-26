; ====================================================================================================
;  lt_vld.asm  --  move one guest VGPR between the register file and the
;  four zmm quarters that hold it, under the EXEC mask.
;
;  A wave64 VGPR is 64 lanes of 32 bits. A zmm holds 16 of them.four registers, four mask slices, four
;  instructions. Eight instructions in the file and rather more prose
;  about why they are those eight.
; =====================================================================================================

%include "lt_abi.inc"

    section .text

; ---- lt_vld : load one guest VGPR into zmm0-3 under EXEC --------------
;
;  in    LT_ARG0   &wave.vgpr[n]   64-byte aligned
;        k1        EXEC bits  0..15
;        k2        EXEC bits 16..31
;        k3        EXEC bits 32..47
;        k4        EXEC bits 48..63
;
;  out   zmm0      guest lanes  0..15
;        zmm1      guest lanes 16..31
;        zmm2      guest lanes 32..47
;        zmm3      guest lanes 48..63
;
;  clobbers  zmm0-3 and nothing else. LT_ARG0 comes back untouched. No
;            stack use at all, so the SysV red zone below rsp is left
;            exactly as the caller left it.
;
;  This is the zeroing form, and the {z} is a promise rather than a
;  decoration. Inactive lanes arrive as zero instead of as whatever the
;  register was holding from the last wave through here. That is right
;  for a fresh guest definition and flatly wrong for a partial update,
;  where the old lanes are meant to survive. The merging form is lt_vldm,
;  and it is a separate entry point rather than a flag on purpose: a
;  caller has to say out loud which one it meant.
;
;  vmovaps, not vmovups, and this is not a micro-optimisation. The
;  register file is allocated 64-byte aligned at init and never moves, so
;  the alignment holds by construction. The strict form turns any future
;  breach of that into a fault instead of a silent slow path, and lt_vst
;  below is leaning on exactly that. If you got here because something
;  faulted, the bug is upstream in the allocator. Do not "fix" this line
;  to vmovups.
;
;  xmm6-15 never come into it, so no LT_VPROLOGUE even on Win64.

LT_FUNC lt_vld
    vmovaps zmm0{k1}{z}, [LT_ARG0]          ; lanes  0..15
    vmovaps zmm1{k2}{z}, [LT_ARG0 + 64]     ; lanes 16..31
    vmovaps zmm2{k3}{z}, [LT_ARG0 + 128]    ; lanes 32..47
    vmovaps zmm3{k4}{z}, [LT_ARG0 + 192]    ; lanes 48..63
    ret

; ---- lt_vst : store zmm0-3 back to one guest VGPR under EXEC ----------
;
;  in    LT_ARG0   &wave.vgpr[n]   64-byte aligned
;        k1-k4     EXEC, sliced as above
;        zmm0-3    the value to write back
;
;  out   nothing in registers. Memory updated in the active lanes, and
;        nowhere else.
;
;
;  No {z} here, and there could not be one. A masked store leaves the
;  inactive lanes in memory untouched, which is not a concession but the
;  guest semantics stated exactly: a lane that is off does not write.
;  Ask for {z} on a store and NASM refuses to assemble it, which is the
;  one kindness AVX-512 has ever extended to anybody.

LT_FUNC lt_vst
    vmovaps [LT_ARG0]{k1},       zmm0       ; lanes  0..15
    vmovaps [LT_ARG0 + 64]{k2},  zmm1       ; lanes 16..31
    vmovaps [LT_ARG0 + 128]{k3}, zmm2       ; lanes 32..47
    vmovaps [LT_ARG0 + 192]{k4}, zmm3       ; lanes 48..63
    ret

    LT_ENDFILE
