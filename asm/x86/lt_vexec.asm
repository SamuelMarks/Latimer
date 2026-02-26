; ======================================================================
;  lt_vexec.asm  --  EXEC lives in k1 to k4, and the wave-wide questions
;  are all just asking those four registers something.
;
;  A wave64 EXEC is 64 bits. AVX-512 mask registers are the natural home
;  for it, and the slicing matches lt_vld: k1 is lanes 0..15, k2 is
;  16..31, k3 is 32..47, k4 is 48..63. Same four quarters, same order,
;  every file in here.
;
;  The whole reason this is worth writing by hand is that a lane-serial
;  host answers ballot with a loop over 64 lanes and this answers it with
;  a kmovw and three shifts. vany and vall are a ktest each. That is not
;  a speedup, it is a different category of thing.
;
;  k5 is the scratch. k0 is left alone: it assembles fine as a source but
;  naming it as a write mask means "no mask", and a future reader
;  reaching for a spare register should not have to remember that at
;  three in the morning.
;
;  r10 and r11 are the only GPRs touched. Both are volatile on Win64 and
;  on SysV, so nothing here needs a prologue or a red zone.
; ======================================================================

%include "lt_abi.inc"

    section .text

; ---- lt_eget : EXEC as one 64-bit value ------------------------------
;
;  in    nothing
;  out   rax   lane n set means lane n is on
;
;  clobbers  rax, r10. Every argument register untouched.
;
;  kmovw zero-extends into the full 64-bit register, which is why the
;  shifts below can be 64-bit without masking first.

LT_FUNC lt_eget
    kmovw eax, k1
    kmovw r10d, k2
    shl   r10, 16
    or    rax, r10
    kmovw r10d, k3
    shl   r10, 32
    or    rax, r10
    kmovw r10d, k4
    shl   r10, 48
    or    rax, r10
    ret

; ---- lt_eset : put a 64-bit value back into EXEC ---------------------
;
;  in    LT_ARG0   the mask
;  out   k1-k4 replaced outright
;
;  clobbers  r10 and the four mask registers. LT_ARG0 preserved.
;
;  This is popexec and nothing else. It does not AND, it does not check
;  that the new mask is a subset of the old one, it replaces. Widening
;  EXEC is legal here because the only caller is a pop restoring a mask
;  this same code saved.

LT_FUNC lt_eset
    mov   r10, LT_ARG0
    kmovw k1, r10d
    shr   r10, 16
    kmovw k2, r10d
    shr   r10, 16
    kmovw k3, r10d
    shr   r10, 16
    kmovw k4, r10d
    ret

; ---- lt_eand : narrow EXEC by a predicate ----------------------------
;
;  in    LT_ARG0   predicate, lane n set means lane n passes
;  out   k1-k4 ANDed with it
;
;  clobbers  r10, k5 and the four mask registers. LT_ARG0 preserved.
;
;  andexec, which can only ever turn lanes off. A lane already off stays
;  off no matter what the predicate says, which is the property the whole
;  divergence model rests on and here it is for free in the instruction.

LT_FUNC lt_eand
    mov   r10, LT_ARG0
    kmovw k5, r10d
    kandw k1, k1, k5
    shr   r10, 16
    kmovw k5, r10d
    kandw k2, k2, k5
    shr   r10, 16
    kmovw k5, r10d
    kandw k3, k3, k5
    shr   r10, 16
    kmovw k5, r10d
    kandw k4, k4, k5
    ret

; ---- lt_ballot : which active lanes said yes -------------------------
;
;  in    LT_ARG0   predicate, one bit a lane
;  out   rax       predicate AND EXEC
;
;  clobbers  rax, r10. LT_ARG0 preserved.
;
;  An inactive lane contributes a nought
;  rather than whatever it last happened to hold, which is what AMD does
;  and what a lane-serial host has to be told to do. spec/ir/ops.spec
;  still has this written down as open, so if that gets settled the other
;  way, this line is the one that moves. so TODO for me :-)

LT_FUNC lt_ballot
    kmovw eax, k1
    kmovw r10d, k2
    shl   r10, 16
    or    rax, r10
    kmovw r10d, k3
    shl   r10, 32
    or    rax, r10
    kmovw r10d, k4
    shl   r10, 48
    or    rax, r10
    and   rax, LT_ARG0
    ret

; ---- lt_vany : did any active lane say yes ---------------------------
;
;  in    LT_ARG0   predicate
;  out   rax       0 or 1
;
;  clobbers  rax, r10. LT_ARG0 preserved.
;
;  No lanes active means no lanes said yes, and this falls out of the AND
;  without a special case.

LT_FUNC lt_vany
    kmovw eax, k1
    kmovw r10d, k2
    shl   r10, 16
    or    rax, r10
    kmovw r10d, k3
    shl   r10, 32
    or    rax, r10
    kmovw r10d, k4
    shl   r10, 48
    or    rax, r10
    and   rax, LT_ARG0
    setne al
    movzx eax, al
    ret

; ---- lt_vall : did every active lane say yes -------------------------
;
;  in    LT_ARG0   predicate
;  out   rax       0 or 1
;
;  clobbers  rax, r10, r11. LT_ARG0 preserved.
;
;  Every active lane, not every lane. With no lanes active this answers
;  yes, which is the vacuous truth and is what a wave machine does. If
;  that ever looks like a bug, it is not, and this paragraph is why.

LT_FUNC lt_vall
    kmovw eax, k1
    kmovw r10d, k2
    shl   r10, 16
    or    rax, r10
    kmovw r10d, k3
    shl   r10, 32
    or    rax, r10
    kmovw r10d, k4
    shl   r10, 48
    or    rax, r10
    mov   r11, rax
    and   r11, LT_ARG0
    cmp   r11, rax
    sete  al
    movzx eax, al
    ret

    LT_ENDFILE
