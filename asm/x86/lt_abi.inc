; ======================================================================
;  lt_abi.inc  --  one source, two calling conventions.
;
;  Included by every .asm file. Nothing below this header knows or cares
;  whether it woke up on Windows or on System V, which is the entire
;  point of the file.
; ======================================================================
;
;  Two ABIs, four disagreements. That is the whole surface, which is a
;  smaller number than it feels like at three in the morning.
;
;    1. Which registers hold the arguments.
;         Win64  rcx  rdx  r8   r9              four, then the stack
;         SysV   rdi  rsi  rdx  rcx  r8  r9     six
;       Both conventions use rdx and rcx and neither agrees on where.
;       An argument that is first on Windows is fourth on Linux. Use the
;       LT_ARGn names below and never the hardware ones.
;
;    2. Shadow space. Win64 makes the CALLER reserve 32 bytes above the
;       return address so the callee has somewhere to spill its first
;       four arguments. The callee need not want them. It gets them.
;       SysV declined to invent this and hands you a 128-byte red zone
;       below rsp instead, which signal handlers promise not to tread on.
;
;    3. Callee-saved integer registers.
;         both   rbx rbp r12 r13 r14 r15
;         Win64  ALSO rsi and rdi
;       Which is to say the two registers SysV passes your first two
;       arguments in are the two Windows wants handed back unharmed.
;
;    4. Callee-saved vector registers. This is the one that actually
;       costs us.
;         SysV   none. Every xmm/ymm/zmm is scratch, take what you like.
;         Win64  xmm6-xmm15 must come back intact, low 128 bits only.
;       A vector-heavy runtime that ignores this corrupts its caller on
;       Windows and passes every test on Linux. It does not fail where
;       anyone is looking. Use LT_VPROLOGUE.
;
;  There is deliberately no macro for "call a C function". Cross that
;  boundary in C, where a compiler that already knows all four of these
;  rules can get them right on your behalf.
; ======================================================================

%ifndef LT_ABI_INC
%define LT_ABI_INC

    default rel                 ; RIP-relative addressing everywhere. Both
                                ; platforms want it, and absolute addressing
                                ; breaks position-independent linking.

; ---- Which world are we in --------------------------------------------
; NASM has no built-in that answers this, and could not: emitting win64
; objects does not oblige anyone to use the Win64 convention. So the
; Makefile says -DLT_WIN64 on the Windows path, and silence means SysV.

%ifdef LT_WIN64
  %define LT_ARG0 rcx
  %define LT_ARG1 rdx
  %define LT_ARG2 r8
  %define LT_ARG3 r9
%else
  %define LT_ARG0 rdi
  %define LT_ARG1 rsi
  %define LT_ARG2 rdx
  %define LT_ARG3 rcx
%endif

; ---- Function entry ----------------------------------------------------
; No underscore prefix on either platform, unlike win32, so the name you
; write is the name the linker sees. The only difference is the ELF
; symbol type: SysV wants it, and win64 treats it as an error rather than
; ignoring it politely, so it goes out only where it exists.

%macro LT_FUNC 1
  %ifdef LT_WIN64
    global %1
  %else
    global %1:function      ; ELF wants the symbol type; win64 rejects it
  %endif
  %1:
%endmacro

; ---- Preserving callee-saved vector state ------------------------------
; LT_VPROLOGUE n  spills xmm6 .. xmm(5+n) on Win64 and vanishes on SysV.
; LT_VEPILOGUE n  must be handed the same n. Nothing checks that for you,
; and mismatching the two returns to your caller with rsp somewhere it
; did not leave it.
;
; Only the low 128 bits are callee-saved on Win64, even when the register
; involved is a zmm. So the xmm view with movaps is both correct and
; cheaper than vmovdqa64, and the upper 384 bits are nobody's business.
;
; rsp stays 16-aligned because every spill is a whole 16 bytes.

%macro LT_VPROLOGUE 1
  %ifdef LT_WIN64
    %if %1 > 0
      sub     rsp, 16 * %1
      %assign %%o 0
      %assign %%r 6
      %rep %1
        movaps  [rsp + %%o], xmm %+ %%r
        %assign %%o %%o + 16
        %assign %%r %%r + 1
      %endrep
    %endif
  %endif
%endmacro

%macro LT_VEPILOGUE 1
  %ifdef LT_WIN64
    %if %1 > 0
      %assign %%o 0
      %assign %%r 6
      %rep %1
        movaps  xmm %+ %%r, [rsp + %%o]
        %assign %%o %%o + 16
        %assign %%r %%r + 1
      %endrep
      add     rsp, 16 * %1
    %endif
  %endif
%endmacro

; ---- Non-executable stack ---------------------------------------------
; ELF only, and easy to forget because forgetting it is silent. Leave it
; out and the linker marks the whole image as requiring an executable
; stack on the grounds that one object file failed to say otherwise.
; A hardening regression handed over by omission.

%macro LT_ENDFILE 0
  %ifndef LT_WIN64
    section .note.GNU-stack noalloc noexec nowrite progbits
  %endif
%endmacro

%endif ; LT_ABI_INC
