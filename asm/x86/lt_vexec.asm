; lt_vexec.asm -- EXEC lives in k1 to k4, and the wave-wide questions are all
; just asking those four registers something.
;
;  The slicing matches lt_vld: k1 is lanes 0..15, k2 16..31, k3 32..47 and
;  k4 48..63. A lane-serial host answers ballot with a loop over 64 lanes,
;  and this answers it with a kmovw and three shifts.
;
;  k5 is the scratch. k0 is left alone, because naming it as a write mask
;  means "no mask". r10 and r11 are the only GPRs touched and both are
;  volatile on Win64 and SysV, so nothing here needs a prologue.

%include "lt_abi.inc"

    section .text

; ---- lt_eget : EXEC as one 64-bit value ----
;
;  out   rax   lane n set means lane n is on
;  clobbers  rax, r10
;
;  kmovw zero-extends, which is why the shifts can be 64-bit.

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

; ---- lt_eset : put a 64-bit value back into EXEC ----
;
;  in    LT_ARG0   the mask
;  out   k1-k4 replaced outright
;  clobbers  r10, k1-k4
;
;  This is popexec. It replaces and doesn't AND, so it can widen EXEC, and
;  that's fine because the only caller is a pop restoring a saved mask.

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

; ---- lt_eand : narrow EXEC by a predicate ----
;
;  in    LT_ARG0   predicate, lane n set means lane n passes
;  out   k1-k4 ANDed with it
;  clobbers  r10, k5, k1-k4
;
;  andexec. It can only ever turn lanes off.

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

; ---- lt_ballot : which active lanes said yes ----
;
;  in    LT_ARG0   predicate, one bit a lane
;  out   rax       predicate AND EXEC
;  clobbers  rax, r10
;
;  A lane that's off contributes a nought, which is what AMD does.
;  spec/ir/ops.spec still has this as open, so if it gets settled the other
;  way this is the line that moves. TODO for me :-)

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

; ---- lt_vany : did any active lane say yes ----
;
;  in    LT_ARG0   predicate
;  out   rax       0 or 1. No lanes active is 0.
;  clobbers  rax, r10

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

; ---- lt_vall : did every active lane say yes ----
;
;  in    LT_ARG0   predicate
;  out   rax       0 or 1
;  clobbers  rax, r10, r11
;
;  Every active lane, not every lane. No lanes active answers yes, which is
;  what a wave machine does, and it isn't a bug.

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
