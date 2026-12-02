; lt_abi.inc -- one source, two calling conventions. Every .asm file
; includes it, and nothing below here cares which one it woke up on.
;
;  The two ABIs disagree about four things.
;
;    1. Argument registers.
;         Win64  rcx  rdx  r8   r9              four, then the stack
;         SysV   rdi  rsi  rdx  rcx  r8  r9     six
;       Use the LT_ARGn names and never the hardware ones.
;
;    2. Win64 has 32 bytes of shadow space above the return address.
;       SysV has a 128-byte red zone below rsp instead.
;
;    3. Callee-saved integer registers.
;         both   rbx rbp r12 r13 r14 r15
;         Win64  also rsi and rdi
;
;    4. Callee-saved vector registers.
;         SysV   none
;         Win64  xmm6-xmm15, low 128 bits only
;       Ignore this and you corrupt your caller on Windows and pass every
;       test on Linux. Use LT_VPROLOGUE.
;
;  There's no macro for calling a C function. Cross that boundary in C.

%ifndef LT_ABI_INC
%define LT_ABI_INC

    default rel                 ; RIP-relative addressing everywhere. Both
                                ; platforms want it, and absolute addressing
                                ; breaks position-independent linking.

; ---- Which world are we in ----
; NASM can't say, so the Makefile passes -DLT_WIN64 on Windows and silence
; means SysV.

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

; ---- Function entry ----

%macro LT_FUNC 1
  %ifdef LT_WIN64
    global %1
  %else
    global %1:function      ; ELF wants the symbol type; win64 rejects it
  %endif
  %1:
%endmacro

; ---- Preserving callee-saved vector state ----
; LT_VPROLOGUE n spills xmm6 .. xmm(5+n) on Win64 and vanishes on SysV.
; LT_VEPILOGUE n must be handed the same n, and nothing checks that.
;
; Nothing uses these yet, and they aren't right as written. At entry rsp is
; 8 off a 16-byte boundary and the movaps wants it aligned, so sort that out
; before the first caller.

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

; ---- Non-executable stack ----
; ELF only. Leave it out and the linker marks the whole image as needing an
; executable stack, and it doesn't tell you.

%macro LT_ENDFILE 0
  %ifndef LT_WIN64
    section .note.GNU-stack noalloc noexec nowrite progbits
  %endif
%endmacro

%endif ; LT_ABI_INC
