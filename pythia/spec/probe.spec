# What to ask the driver. Each line is a PTX instruction, the register its
# answer goes in, and optionally a $V the extractor flips a bit at a time to
# find where that operand sits in the word. Operands come from memory and the
# answer is stored so the optimiser leaves it alone. An immediate of zero
# folds away and you end up diffing two different programs.

isa     sass
format  probe
source  latimer

probe iadd_imm  %r3   add.s32 %r3, %r1, $V;
probe dmin      %fd3  min.f64 %fd3, %fd1, %fd2;
probe dmax      %fd3  max.f64 %fd3, %fd1, %fd2;
probe dsetp     %p1   setp.lt.f64 %p1, %fd1, %fd2;
probe fmin      %f3   min.f32 %f3, %f1, %f2;
probe popc      %r3   popc.b32 %r3, %r1;
probe brev      %r3   brev.b32 %r3, %r1;
probe clz       %r3   clz.b32 %r3, %r1;
probe shfl      %r3   shfl.sync.bfly.b32 %r3, %r1, 1, 31, -1;
probe vote      %r3   vote.sync.ballot.b32 %r3, %p1, -1;

probe syncwarp   %r3   bar.warp.sync -1; mov.u32 %r3, %r1;
probe actmask    %r3   activemask.b32 %r3;
probe nanosleep  %r3   nanosleep.u32 100; mov.u32 %r3, %r1;
probe membar     %r3   membar.gl; mov.u32 %r3, %r1;
probe dabs       %fd3  abs.f64 %fd3, %fd1;
probe dfma       %fd3  fma.rn.f64 %fd3, %fd1, %fd2, %fd1;
probe drcp       %fd3  rcp.rn.f64 %fd3, %fd1;
probe dsqrt      %fd3  sqrt.rn.f64 %fd3, %fd1;
probe d2f        %f3   cvt.rn.f32.f64 %f3, %fd1;
probe sext16     %r3   cvt.s32.s16 %r3, %r1;
probe bfe        %r3   bfe.u32 %r3, %r1, 4, 8;
probe bfi        %r3   bfi.b32 %r3, %r1, %r2, 4, 8;
probe prmt       %r3   prmt.b32 %r3, %r1, %r2, 291;
probe fslct      %f3   slct.f32.s32 %f3, %f1, %f2, %r1;
probe copysign   %f3   copysign.f32 %f3, %f1, %f2;
probe fmin_ftz   %f3   min.ftz.f32 %f3, %f1, %f2;

# The pair that named fsel. Same select over the same two registers, once as
# an integer and once as a float, and the two cubins differ in one nibble.
probe selint    %rd4  setp.lt.u32 %p1, %r1, %r2; selp.b64 %rd4, %rd2, %rd3, %p1;
probe selflt    %rd4  setp.lt.u32 %p1, %r1, %r2; mov.b64 %fd4, %rd2; mov.b64 %fd5, %rd3; selp.f64 %fd6, %fd4, %fd5, %p1; mov.b64 %rd4, %fd6;
probe fdivrn    %f3   div.rn.f32 %f3, %f1, %f2;

# Barriers for a wave of sixty-four. With both operands immediate bar sits at
# 0xb1d, index at 57:54 and thread count at 53:42. An index in a register
# moves it to 0x51d with the register in the usual src slot, count unmoved.
# bar.arrive is the same word with bit 77 instead of bit 80, and bar.red picks
# its reduction at 75:74 with bit 78 set.
probe barsy     %r3   bar.sync 3, 64; mov.u32 %r3, %r1;
probe barsr     %r3   bar.sync %r1, 64; mov.u32 %r3, %r2;
probe barar     %r3   bar.arrive 3, 64; mov.u32 %r3, %r1;
probe barred    %r3   setp.ne.u32 %p1, %r1, %r2; bar.red.or.pred %p2, 3, 64, %p1; selp.u32 %r3, 1, 0, %p2;

probe ci2f_f32_s32  %f3   cvt.rn.f32.s32 %f3, %r1;
probe ci2f_f32_u32  %f3   cvt.rn.f32.u32 %f3, %r1;
probe ci2f_f32_s64  %f3   cvt.rn.f32.s64 %f3, %rd2;
probe ci2f_f32_u64  %f3   cvt.rn.f32.u64 %f3, %rd2;
probe ci2f_f64_s32  %fd3  cvt.rn.f64.s32 %fd3, %r1;
probe ci2f_f64_u32  %fd3  cvt.rn.f64.u32 %fd3, %r1;
probe ci2f_f64_s64  %fd3  cvt.rn.f64.s64 %fd3, %rd2;
probe ci2f_f64_u64  %fd3  cvt.rn.f64.u64 %fd3, %rd2;
probe ci2f_f64_s64z %fd3  cvt.rz.f64.s64 %fd3, %rd2;
probe ci2f_f32_s16  %f3   cvt.rn.f32.s16 %f3, %r1;
probe ci2f_f32_u8   %f3   cvt.rn.f32.u8 %f3, %r1;
probe ei_f64_s16    %fd3  cvt.rn.f64.s16 %fd3, %r1;
probe ei_f64_u8     %fd3  cvt.rn.f64.u8 %fd3, %r1;
probe ei_f32_s64r   %f3   cvt.rp.f32.s64 %f3, %rd2;
probe dz_s32_f32    %r3   cvt.rzi.s32.f32 %r3, %f1;
probe dz_u32_f32    %r3   cvt.rzi.u32.f32 %r3, %f1;
probe dz_s64_f32    %rd4  cvt.rzi.s64.f32 %rd4, %f1;
probe dz_u64_f32    %rd4  cvt.rzi.u64.f32 %rd4, %f1;
probe dz_u32_f64    %r3   cvt.rzi.u32.f64 %r3, %fd1;
probe dz_s64_f64    %rd4  cvt.rzi.s64.f64 %rd4, %fd1;
probe dz_u64_f64    %rd4  cvt.rzi.u64.f64 %rd4, %fd1;
probe dz_s16_f32    %r3   cvt.rzi.s16.f32 %r3, %f1;
probe dz_s16_f64    %r3   cvt.rzi.s16.f64 %r3, %fd1;
probe dz_u8_f64     %r3   cvt.rzi.u8.f64 %r3, %fd1;
probe dn_s64_f32    %rd4  cvt.rni.s64.f32 %rd4, %f1;
probe dp_u64_f64    %rd4  cvt.rpi.u64.f64 %rd4, %fd1;
probe ef_f64_f32    %fd3  cvt.f64.f32 %fd3, %f1;
probe cfrn_f32_f32  %f3   cvt.rmi.f32.f32 %f3, %f1;
probe cfrn_f64_f64  %fd3  cvt.rmi.f64.f64 %fd3, %fd1;
probe cfrz_f64_f64  %fd3  cvt.rzi.f64.f64 %fd3, %fd1;
probe fr_f32_rp     %f3   cvt.rpi.f32.f32 %f3, %f1;
probe fr_f64_rn     %fd3  cvt.rni.f64.f64 %fd3, %fd1;

# The rest of the f2i matrix, for which of 0x105 and 0x111 each rounding
# takes into a 32 or 64-bit integer from either float, and what bit 77 is.
# The dz, dn and dp probes above are the other nine.
probe dz_s32_f64    %r3   cvt.rzi.s32.f64 %r3, %fd1;
probe dn_s32_f32    %r3   cvt.rni.s32.f32 %r3, %f1;
probe dn_s32_f64    %r3   cvt.rni.s32.f64 %r3, %fd1;
probe dn_u32_f32    %r3   cvt.rni.u32.f32 %r3, %f1;
probe dn_u32_f64    %r3   cvt.rni.u32.f64 %r3, %fd1;
probe dn_s64_f64    %rd4  cvt.rni.s64.f64 %rd4, %fd1;
probe dn_u64_f32    %rd4  cvt.rni.u64.f32 %rd4, %f1;
probe dn_u64_f64    %rd4  cvt.rni.u64.f64 %rd4, %fd1;
probe dp_s32_f32    %r3   cvt.rpi.s32.f32 %r3, %f1;
probe dp_s32_f64    %r3   cvt.rpi.s32.f64 %r3, %fd1;
probe dp_u32_f32    %r3   cvt.rpi.u32.f32 %r3, %f1;
probe dp_u32_f64    %r3   cvt.rpi.u32.f64 %r3, %fd1;
probe dp_s64_f32    %rd4  cvt.rpi.s64.f32 %rd4, %f1;
probe dp_s64_f64    %rd4  cvt.rpi.s64.f64 %rd4, %fd1;
probe dp_u64_f32    %rd4  cvt.rpi.u64.f32 %rd4, %f1;
probe dm_s32_f32    %r3   cvt.rmi.s32.f32 %r3, %f1;
probe dm_s32_f64    %r3   cvt.rmi.s32.f64 %r3, %fd1;
probe dm_u32_f32    %r3   cvt.rmi.u32.f32 %r3, %f1;
probe dm_u32_f64    %r3   cvt.rmi.u32.f64 %r3, %fd1;
probe dm_s64_f32    %rd4  cvt.rmi.s64.f32 %rd4, %f1;
probe dm_s64_f64    %rd4  cvt.rmi.s64.f64 %rd4, %fd1;
probe dm_u64_f32    %rd4  cvt.rmi.u64.f32 %rd4, %f1;
probe dm_u64_f64    %rd4  cvt.rmi.u64.f64 %rd4, %fd1;

# Bit 77 is a question for the card, not the compile. obj/nvx/ntz has all
# thirty-two rebuilt to load their float from a second argument and store the
# integer. tools/hwrun runs each per input in its own process, once as the
# driver wrote it and once with bit 77 flipped. The runs are in
# obj/nvx/ntz.jrnl.
