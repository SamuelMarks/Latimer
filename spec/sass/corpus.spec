# Kernels to build a corpus out of. A sweep is one PTX template repeated once
# per type, with %D %A %B standing for the registers that type uses and $T for
# the type itself. The point is breadth: real cubins tell you what compilers
# emit often, and these tell you what the machine can do at all.
#
# Everything below the first block is a walk through the PTX instruction set,
# one probe per instruction at every type and modifier the driver would take.
# A probe that produces nothing new is still worth keeping, because it is a
# record of what the driver does with a thing it does have.
#
# The version is 8.4 because fp8 conversion and fp8 mma want 8.1 and 8.4. It
# was checked against 8.0 over the first block and every cubin came back
# identical, so nothing older is being lost by asking for a newer header.
#
# Twenty-seven probes were written that the driver refused, and eleven of
# those are the interesting kind. At sm_89 it has no scalar bf16 add, no
# bf16x2 add or multiply, no setp.bf16x2, no cvt.bf16.f64, no cvt.tf32.f32.rz,
# no elect, no griddepcontrol.wait, no mbarrier.arrive.expect_tx and no
# mbarrier.try_wait; every one of those wants sm_90. The remaining sixteen
# were PTX this file got wrong rather than anything about the machine, and
# they are not here.

isa     sass
format  probe
source  latimer
version 8.4


sweep s32,u32,s64,u64,f32,f64  add    add.$T %D, %A, %B;
sweep s32,u32,s64,u64,f32,f64  sub    sub.$T %D, %A, %B;
sweep f32,f64                  mul    mul.$T %D, %A, %B;
sweep s32,u32,s64,u64          mullo  mul.lo.$T %D, %A, %B;
sweep s32,u32,s64,u64          mulhi  mul.hi.$T %D, %A, %B;
sweep s32,u32,s64,u64          div    div.$T %D, %A, %B;
sweep s32,u32,s64,u64          rem    rem.$T %D, %A, %B;
sweep f32,f64                  fdiv   div.rn.$T %D, %A, %B;
sweep s32,u32,s64,u64,f32,f64  min    min.$T %D, %A, %B;
sweep s32,u32,s64,u64,f32,f64  max    max.$T %D, %A, %B;
sweep s32,s64,f32,f64          abs    abs.$T %D, %A;
sweep s32,s64,f32,f64          neg    neg.$T %D, %A;
sweep b32,b64                  and    and.$T %D, %A, %B;
sweep b32,b64                  or     or.$T %D, %A, %B;
sweep b32,b64                  xor    xor.$T %D, %A, %B;
sweep b32,b64                  not    not.$T %D, %A;
sweep b32,b64                  shl    shl.$T %D, %A, 3;
sweep u32,u64,s32,s64          shr    shr.$T %D, %A, 3;
sweep f32,f64                  fma    fma.rn.$T %D, %A, %B, %A;
sweep f32,f64                  sqrt   sqrt.rn.$T %D, %A;
sweep f32,f64                  rcp    rcp.rn.$T %D, %A;
sweep f32,f64                  rnd    cvt.rni.$T.$T %D, %A;
sweep f32,f64                  flr    cvt.rmi.$T.$T %D, %A;
sweep f32,f64                  cel    cvt.rpi.$T.$T %D, %A;
sweep f32,f64                  trc    cvt.rzi.$T.$T %D, %A;
sweep s32,u32,s64,u64,f32,f64  selp   setp.lt.$T %p1, %A, %B; selp.$T %D, %A, %B, %p1;

probe popc32   %r3   popc.b32 %r3, %r1;
probe popc64   %r3   popc.b64 %r3, %rd2;
probe clz32    %r3   clz.b32 %r3, %r1;
probe clz64    %r3   clz.b64 %r3, %rd2;
probe brev32   %r3   brev.b32 %r3, %r1;
probe brev64   %rd4  brev.b64 %rd4, %rd2;
probe sin      %f3   sin.approx.f32 %f3, %f1;
probe cos      %f3   cos.approx.f32 %f3, %f1;
probe lg2      %f3   lg2.approx.f32 %f3, %f1;
probe ex2      %f3   ex2.approx.f32 %f3, %f1;
probe rsqrt    %f3   rsqrt.approx.f32 %f3, %f1;
probe f2i      %r3   cvt.rzi.s32.f32 %r3, %f1;
probe i2f      %f3   cvt.rn.f32.s32 %f3, %r1;
probe d2i      %r3   cvt.rzi.s32.f64 %r3, %fd1;
probe i2d      %fd3  cvt.rn.f64.s32 %fd3, %r1;
probe f2d      %fd3  cvt.f64.f32 %fd3, %f1;
probe d2f      %f3   cvt.rn.f32.f64 %f3, %fd1;
probe atomadd  %r3   atom.global.add.u32 %r3, [%rd1], %r1;
probe atomcas  %r3   atom.global.cas.b32 %r3, [%rd1], %r1, %r2;
probe atommin  %r3   atom.global.min.s32 %r3, [%rd1], %r1;
probe atomexch %r3   atom.global.exch.b32 %r3, [%rd1], %r1;
probe shmem    %r3   .shared .align 4 .b8 sm[64]; st.shared.u32 [sm], %r1; bar.sync 0; ld.shared.u32 %r3, [sm];
probe lmem     %r3   .local .align 4 .b8 lm[64]; st.local.u32 [lm], %r1; ld.local.u32 %r3, [lm];
probe branch   %r3   setp.lt.u32 %p1, %r1, %r2; mov.u32 %r3, %r1; @%p1 add.s32 %r3, %r3, 1;
probe loop     %r3   mov.u32 %r3, 0; L1: add.s32 %r3, %r3, %r1; setp.lt.u32 %p1, %r3, %r2; @%p1 bra L1;
probe bigloop  %r3   .local .align 4 .b8 lm[20000]; mov.u64 %rd5, lm; mov.u32 %r4, 0; L1: cvt.u64.u32 %rd6, %r4; mad.lo.u64 %rd7, %rd6, 4, %rd5; st.local.u32 [%rd7], %r4; add.s32 %r4, %r4, 1; setp.lt.s32 %p1, %r4, 5000; @%p1 bra L1; ld.local.u32 %r3, [%rd5+16];
probe shflbfly %r3   shfl.sync.bfly.b32 %r3, %r1, 1, 31, -1;
probe shflup   %r3   shfl.sync.up.b32 %r3, %r1, 1, 0, -1;
probe shfldn   %r3   shfl.sync.down.b32 %r3, %r1, 1, 31, -1;
probe shflidx  %r3   shfl.sync.idx.b32 %r3, %r1, 2, 31, -1;
probe voteall  %r3   setp.lt.u32 %p1, %r1, %r2; vote.sync.all.pred %p2, %p1, -1; selp.u32 %r3, 1, 0, %p2;
probe voteany  %r3   setp.lt.u32 %p1, %r1, %r2; vote.sync.any.pred %p2, %p1, -1; selp.u32 %r3, 1, 0, %p2;
probe redux    %r3   redux.sync.add.s32 %r3, %r1, -1;
probe matchany %r3   match.any.sync.b32 %r3, %r1, -1;

# Integer arithmetic, extended precision and bit manipulation

probe mad32     %r3   mad.lo.s32 %r3, %r1, %r2, %r1;
probe madhi32   %r3   mad.hi.s32 %r3, %r1, %r2, %r1;
probe mad64     %rd4  mad.lo.s64 %rd4, %rd2, %rd3, %rd2;
probe madhi64   %rd4  mad.hi.s64 %rd4, %rd2, %rd3, %rd2;
probe mul24     %r3   mul24.lo.s32 %r3, %r1, %r2;
probe mul24hi   %r3   mul24.hi.s32 %r3, %r1, %r2;
probe mad24     %r3   mad24.lo.s32 %r3, %r1, %r2, %r1;
probe sad32     %r3   sad.s32 %r3, %r1, %r2, %r1;
probe sadu32    %r3   sad.u32 %r3, %r1, %r2, %r1;
probe addcc     %r3   add.cc.s32 %r3, %r1, %r2; addc.s32 %r3, %r3, %r2;
probe subcc     %r3   sub.cc.s32 %r3, %r1, %r2; subc.s32 %r3, %r3, %r2;
probe madcc     %r3   mad.lo.cc.s32 %r3, %r1, %r2, %r1; madc.lo.s32 %r3, %r1, %r2, %r3;
probe bfind32   %r3   bfind.u32 %r3, %r1;
probe bfinds32  %r3   bfind.s32 %r3, %r1;
probe bfindsh   %r3   bfind.shiftamt.u32 %r3, %r1;
probe bfind64   %r3   bfind.u64 %r3, %rd2;
probe fns       %r3   fns.b32 %r3, %r1, %r2, 3;
probe bmsk      %r3   bmsk.clamp.b32 %r3, %r1, %r2;
probe bmskw     %r3   bmsk.wrap.b32 %r3, %r1, %r2;
probe szext     %r3   szext.clamp.s32 %r3, %r1, %r2;
probe szextw    %r3   szext.wrap.s32 %r3, %r1, %r2;
probe dp4a      %r3   dp4a.s32.s32 %r3, %r1, %r2, %r1;
probe dp4au     %r3   dp4a.u32.u32 %r3, %r1, %r2, %r1;
probe dp4amix   %r3   dp4a.s32.u32 %r3, %r1, %r2, %r1;
probe dp2alo    %r3   dp2a.lo.s32.s32 %r3, %r1, %r2, %r1;
probe dp2ahi    %r3   dp2a.hi.s32.s32 %r3, %r1, %r2, %r1;
probe shflc     %r3   shf.l.clamp.b32 %r3, %r1, %r2, 4;
probe shflw     %r3   shf.l.wrap.b32 %r3, %r1, %r2, 4;
probe shfrc     %r3   shf.r.clamp.b32 %r3, %r1, %r2, 4;
probe shfrw     %r3   shf.r.wrap.b32 %r3, %r1, %r2, 4;
probe bfe64     %rd4  bfe.u64 %rd4, %rd2, 4, 8;
probe bfes32    %r3   bfe.s32 %r3, %r1, 4, 8;
probe bfi64     %rd4  bfi.b64 %rd4, %rd2, %rd3, 4, 8;
probe cnot      %r3   cnot.b32 %r3, %r1;
probe testp     %r3   testp.finite.f32 %p1, %f1; selp.u32 %r3, 1, 0, %p1;
probe testpn    %r3   testp.number.f32 %p1, %f1; selp.u32 %r3, 1, 0, %p1;
probe testpsub  %r3   testp.subnormal.f64 %p1, %fd1; selp.u32 %r3, 1, 0, %p1;
probe sads      %r3   sad.s32 %r3, %r1, %r2, %r1;
probe sadu      %r3   sad.u32 %r3, %r1, %r2, %r1;
probe sadi      %r3   sad.s32 %r3, %r1, 1234, %r1;
probe sadc      %r3   sad.s32 %r3, %r1, %r2, 5678;
probe vabsd4u   %r3   vabsdiff4.u32.u32.u32 %r3, %r1, %r2, %r1;
probe vabsd4s   %r3   vabsdiff4.s32.s32.s32 %r3, %r1, %r2, %r1;
probe vabsd4m   %r3   vabsdiff4.u32.s32.u32 %r3, %r1, %r2, %r1;
probe vabsd4sa  %r3   vabsdiff4.u32.u32.u32.add %r3, %r1, %r2, %r1;
probe vabsd2u   %r3   vabsdiff2.u32.u32.u32 %r3, %r1, %r2, %r1;
probe vabsd2s   %r3   vabsdiff2.s32.s32.s32 %r3, %r1, %r2, %r1;
probe sadp      %r3   ld.param.u64 %rd5, [po]; cvt.u32.u64 %r4, %rd5; sad.s32 %r3, %r1, %r4, %r2;
probe sadp2     %r3   ld.param.u64 %rd5, [po]; cvt.u32.u64 %r4, %rd5; sad.s32 %r3, %r1, %r2, %r4;
probe vab4a     %r3   vabsdiff4.u32.u32.u32.add %r3, %r1, %r2, %r1;
probe vab4s0    %r3   vabsdiff4.u32.u32.u32 %r3.b0, %r1, %r2, %r1;

# Single and double precision at every rounding mode and modifier

probe faddrz    %f3   add.rz.f32 %f3, %f1, %f2;
probe faddrm    %f3   add.rm.f32 %f3, %f1, %f2;
probe faddrp    %f3   add.rp.f32 %f3, %f1, %f2;
probe faddftz   %f3   add.rn.ftz.f32 %f3, %f1, %f2;
probe faddsat   %f3   add.rn.sat.f32 %f3, %f1, %f2;
probe fmulrz    %f3   mul.rz.f32 %f3, %f1, %f2;
probe ffmasat   %f3   fma.rn.sat.f32 %f3, %f1, %f2, %f1;
probe ffmaftz   %f3   fma.rn.ftz.f32 %f3, %f1, %f2, %f1;
probe fdivapx   %f3   div.approx.f32 %f3, %f1, %f2;
probe fdivfull  %f3   div.full.f32 %f3, %f1, %f2;
probe frcpapx   %f3   rcp.approx.f32 %f3, %f1;
probe frcpftz   %f3   rcp.approx.ftz.f32 %f3, %f1;
probe fsqrtapx  %f3   sqrt.approx.f32 %f3, %f1;
probe ftanh     %f3   tanh.approx.f32 %f3, %f1;
probe fex2ftz   %f3   ex2.approx.ftz.f32 %f3, %f1;
probe fneg      %f3   neg.f32 %f3, %f1;
probe fabsneg   %f3   abs.f32 %f3, %f1; neg.f32 %f3, %f3;
probe fminnan   %f3   min.NaN.f32 %f3, %f1, %f2;
probe fmaxnan   %f3   max.NaN.f32 %f3, %f1, %f2;
probe fminxor   %f3   min.xorsign.abs.f32 %f3, %f1, %f2;
probe dsub      %fd3  sub.rn.f64 %fd3, %fd1, %fd2;
probe dneg      %fd3  neg.f64 %fd3, %fd1;
probe dmulrz    %fd3  mul.rz.f64 %fd3, %fd1, %fd2;
probe drsqrt    %fd3  rsqrt.approx.f64 %fd3, %fd1;
probe drcpapx   %fd3  rcp.approx.ftz.f64 %fd3, %fd1;
probe dsqrtrn   %fd3  sqrt.rn.f64 %fd3, %fd1;
probe fsetlt    %f3   set.lt.f32.f32 %f3, %f1, %f2;
probe setu32f   %r3   set.lt.u32.f32 %r3, %f1, %f2;
probe sets32f   %r3   set.gt.s32.f32 %r3, %f1, %f2;
probe setftz    %r3   set.lt.ftz.u32.f32 %r3, %f1, %f2;
probe setu32d   %r3   set.lt.u32.f64 %r3, %fd1, %fd2;
probe setu32i   %r3   set.lt.u32.s32 %r3, %r1, %r2;
probe setpand   %r3   setp.lt.and.f32 %p1, %f1, %f2, %p2; selp.u32 %r3, 1, 0, %p1;
probe setpxor   %r3   setp.lt.xor.u32 %p1, %r1, %r2, %p2; selp.u32 %r3, 1, 0, %p1;
probe setpnum   %r3   setp.num.f32 %p1, %f1, %f2; selp.u32 %r3, 1, 0, %p1;
probe setpnan   %r3   setp.nan.f64 %p1, %fd1, %fd2; selp.u32 %r3, 1, 0, %p1;
probe setp64    %r3   setp.lt.s64 %p1, %rd2, %rd3; selp.u32 %r3, 1, 0, %p1;
probe slctf     %f3   slct.f32.f32 %f3, %f1, %f2, %f1;
probe slctd     %fd3  slct.f64.s32 %fd3, %fd1, %fd2, %r1;
probe slct64    %rd4  slct.b64.s32 %rd4, %rd2, %rd3, %r1;
probe copysgnd  %fd3  copysign.f64 %fd3, %fd1, %fd2;

# Half precision and bfloat16

probe hadd      %r3   .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; add.rn.f16 %h3, %h1, %h2; mov.b32 %r3, {%h3,%h3};
probe hsub      %r3   .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; sub.rn.f16 %h3, %h1, %h2; mov.b32 %r3, {%h3,%h3};
probe hmul      %r3   .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; mul.rn.f16 %h3, %h1, %h2; mov.b32 %r3, {%h3,%h3};
probe hfma      %r3   .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; fma.rn.f16 %h3, %h1, %h2, %h1; mov.b32 %r3, {%h3,%h3};
probe hmin      %r3   .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; min.f16 %h3, %h1, %h2; mov.b32 %r3, {%h3,%h3};
probe hmax      %r3   .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; max.f16 %h3, %h1, %h2; mov.b32 %r3, {%h3,%h3};
probe hneg      %r3   .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; neg.f16 %h3, %h1; mov.b32 %r3, {%h3,%h3};
probe habs      %r3   .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; abs.f16 %h3, %h1; mov.b32 %r3, {%h3,%h3};
probe htanh     %r3   .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; tanh.approx.f16 %h3, %h1; mov.b32 %r3, {%h3,%h3};
probe hex2      %r3   .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; ex2.approx.f16 %h3, %h1; mov.b32 %r3, {%h3,%h3};
probe hsetp     %r3   .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; setp.lt.f16 %p1, %h1, %h2; selp.u32 %r3, 1, 0, %p1;
probe hset      %r3   .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; set.lt.u32.f16 %r3, %h1, %h2;
probe bffma     %r3   .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; fma.rn.bf16 %h3, %h1, %h2, %h1; mov.b32 %r3, {%h3,%h3};
probe cvth2f    %f3   .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; cvt.f32.f16 %f3, %h1;
probe cvtf2h    %r3   .reg .b16 %h<4>; cvt.rn.f16.f32 %h1, %f1; mov.b32 %r3, {%h1,%h1};
probe cvtf2bf   %r3   .reg .b16 %h<4>; cvt.rn.bf16.f32 %h1, %f1; mov.b32 %r3, {%h1,%h1};
probe cvtbf2f   %f3   .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; cvt.f32.bf16 %f3, %h1;
probe cvtpku8   %r3   cvt.pack.sat.u8.s32.b32 %r3, %r1, %r2, %r1;
probe h2add     %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; mov.b32 %q2, %r2; add.rn.f16x2 %q3, %q1, %q2; mov.b32 %r3, %q3;
probe h2sub     %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; mov.b32 %q2, %r2; sub.rn.f16x2 %q3, %q1, %q2; mov.b32 %r3, %q3;
probe h2mul     %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; mov.b32 %q2, %r2; mul.rn.f16x2 %q3, %q1, %q2; mov.b32 %r3, %q3;
probe h2fma     %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; mov.b32 %q2, %r2; fma.rn.f16x2 %q3, %q1, %q2, %q1; mov.b32 %r3, %q3;
probe h2fmasat  %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; mov.b32 %q2, %r2; fma.rn.sat.f16x2 %q3, %q1, %q2, %q1; mov.b32 %r3, %q3;
probe h2fmarl   %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; mov.b32 %q2, %r2; fma.rn.relu.f16x2 %q3, %q1, %q2, %q1; mov.b32 %r3, %q3;
probe h2min     %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; mov.b32 %q2, %r2; min.f16x2 %q3, %q1, %q2; mov.b32 %r3, %q3;
probe h2max     %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; mov.b32 %q2, %r2; max.f16x2 %q3, %q1, %q2; mov.b32 %r3, %q3;
probe h2mnan    %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; mov.b32 %q2, %r2; min.NaN.f16x2 %q3, %q1, %q2; mov.b32 %r3, %q3;
probe h2mxor    %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; mov.b32 %q2, %r2; min.xorsign.abs.f16x2 %q3, %q1, %q2; mov.b32 %r3, %q3;
probe h2neg     %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; neg.f16x2 %q3, %q1; mov.b32 %r3, %q3;
probe h2abs     %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; abs.f16x2 %q3, %q1; mov.b32 %r3, %q3;
probe h2set     %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; mov.b32 %q2, %r2; set.lt.f16x2.f16x2 %q3, %q1, %q2; mov.b32 %r3, %q3;
probe h2tanh    %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; tanh.approx.f16x2 %q3, %q1; mov.b32 %r3, %q3;
probe h2ex2     %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; ex2.approx.f16x2 %q3, %q1; mov.b32 %r3, %q3;
probe bf2fma    %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; mov.b32 %q2, %r2; fma.rn.bf16x2 %q3, %q1, %q2, %q1; mov.b32 %r3, %q3;
probe bf2max    %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; mov.b32 %q2, %r2; max.bf16x2 %q3, %q1, %q2; mov.b32 %r3, %q3;
probe cvtf2h2   %r3   .reg .b32 %q<4>; cvt.rn.f16x2.f32 %q1, %f1, %f2; mov.b32 %r3, %q1;
probe cvtf2bf2  %r3   .reg .b32 %q<4>; cvt.rn.bf16x2.f32 %q1, %f1, %f2; mov.b32 %r3, %q1;
probe cvte4m3   %r3   .reg .b16 %h<4>; cvt.rn.satfinite.e4m3x2.f32 %h1, %f1, %f2; mov.b32 %r3, {%h1,%h1};
probe cvte5m2   %r3   .reg .b16 %h<4>; cvt.rn.satfinite.e5m2x2.f32 %h1, %f1, %f2; mov.b32 %r3, {%h1,%h1};
probe cvtf16e4  %r3   .reg .b32 %q<4>; .reg .b16 %h<4>; mov.b32 %q1, %r1; cvt.rn.satfinite.e4m3x2.f16x2 %h1, %q1; mov.b32 %r3, {%h1,%h1};
probe cvte4f16  %r3   .reg .b32 %q<4>; .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; cvt.rn.f16x2.e4m3x2 %q1, %h1; mov.b32 %r3, %q1;
probe cvte5f16  %r3   .reg .b32 %q<4>; .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; cvt.rn.f16x2.e5m2x2 %q1, %h1; mov.b32 %r3, %q1;
probe h2setp    %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; mov.b32 %q2, %r2; setp.lt.f16x2 %p1|%p2, %q1, %q2; selp.u32 %r3, 1, 0, %p1;
probe h2setpa   %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; mov.b32 %q2, %r2; setp.lt.and.f16x2 %p1|%p2, %q1, %q2, %p3; selp.u32 %r3, 1, 0, %p1;
probe cvtpks16  %r3   .reg .b32 %q<4>; cvt.pack.sat.s16.s32 %q1, %r1, %r2; mov.b32 %r3, %q1;
probe cvtpku16  %r3   .reg .b32 %q<4>; cvt.pack.sat.u16.s32 %q1, %r1, %r2; mov.b32 %r3, %q1;
probe cvtpks8   %r3   cvt.pack.sat.s8.s32.b32 %r3, %r1, %r2, %r1;

# Conversion, special registers and the permute modes

probe cvts8s32  %r3   cvt.s32.s8 %r3, %r1;
probe cvts16s64 %rd4  cvt.s64.s16 %rd4, %r1;
probe cvtu32u64 %rd4  cvt.u64.u32 %rd4, %r1;
probe cvts32s64 %rd4  cvt.s64.s32 %rd4, %r1;
probe cvtu64u32 %r3   cvt.u32.u64 %r3, %rd2;
probe cvtsat8   %r3   cvt.sat.s8.s32 %r3, %r1;
probe cvtsatu8  %r3   cvt.sat.u8.s32 %r3, %r1;
probe cvtf32u8  %f3   cvt.rn.f32.u8 %f3, %r1;
probe cvtf32s64 %f3   cvt.rn.f32.s64 %f3, %rd2;
probe cvtf32u64 %f3   cvt.rn.f32.u64 %f3, %rd2;
probe cvtf64s64 %fd3  cvt.rn.f64.s64 %fd3, %rd2;
probe cvtf64u64 %fd3  cvt.rn.f64.u64 %fd3, %rd2;
probe cvts64f32 %rd4  cvt.rzi.s64.f32 %rd4, %f1;
probe cvtu64f32 %rd4  cvt.rzi.u64.f32 %rd4, %f1;
probe cvts64f64 %rd4  cvt.rzi.s64.f64 %rd4, %fd1;
probe cvtu32f64 %r3   cvt.rzi.u32.f64 %r3, %fd1;
probe cvts16f32 %r3   cvt.rzi.s16.f32 %r3, %f1;
probe cvtu8f32  %r3   cvt.rzi.u8.f32 %r3, %f1;
probe cvtsatf32 %f3   cvt.sat.f32.f32 %f3, %f1;
probe cvtftzf32 %f3   cvt.ftz.f32.f32 %f3, %f1;
probe cvtf32f64 %f3   cvt.rz.f32.f64 %f3, %fd1;
probe cvtrmf32  %f3   cvt.rm.f32.f64 %f3, %fd1;
probe cvts32f32 %r3   cvt.rmi.s32.f32 %r3, %f1;
probe cvtrpi    %r3   cvt.rpi.u32.f32 %r3, %f1;
probe cvtrni    %r3   cvt.rni.s32.f32 %r3, %f1;
probe cvtftzi   %r3   cvt.rzi.ftz.s32.f32 %r3, %f1;
probe cvtaf32   %r3   cvt.rzi.s32.f32 %r3, %f1;
probe movpred   %r3   setp.lt.u32 %p1, %r1, %r2; selp.u32 %r3, %r1, %r2, %p1;
probe callfn    %r3   mov.u32 %r3, %r1;
probe exitp     %r3   setp.lt.u32 %p1, %r1, %r2; mov.u32 %r3, %r1; @%p1 exit;
probe reti      %r3   mov.u32 %r3, %r1;
probe sregtid   %r3   mov.u32 %r3, %tid.x;
probe sregnt    %r3   mov.u32 %r3, %ntid.y;
probe sregctaid %r3   mov.u32 %r3, %ctaid.z;
probe sreglane  %r3   mov.u32 %r3, %laneid;
probe sregwarp  %r3   mov.u32 %r3, %warpid;
probe sregsm    %r3   mov.u32 %r3, %smid;
probe sregclk   %r3   mov.u32 %r3, %clock;
probe sregclk64 %rd4  mov.u64 %rd4, %clock64;
probe sreggclk  %rd4  mov.u64 %rd4, %globaltimer;
probe sregtot   %r3   mov.u32 %r3, %total_smem_size;
probe sregdyn   %r3   mov.u32 %r3, %dynamic_smem_size;
probe sreglmask %r3   mov.u32 %r3, %lanemask_lt;
probe sregnsm   %r3   mov.u32 %r3, %nsmid;
probe sreggrid  %r3   mov.u32 %r3, %nctaid.x;
probe sregenv   %r3   mov.u32 %r3, %envreg3;
probe sreggridid %rd4 mov.u64 %rd4, %gridid;
probe prmtf4e   %r3   prmt.b32.f4e %r3, %r1, %r2, 291;
probe prmtb4e   %r3   prmt.b32.b4e %r3, %r1, %r2, 291;
probe prmtrc8   %r3   prmt.b32.rc8 %r3, %r1, %r2, 291;
probe prmtecl   %r3   prmt.b32.ecl %r3, %r1, %r2, 291;
probe prmtecr   %r3   prmt.b32.ecr %r3, %r1, %r2, 291;
probe prmtrc16  %r3   prmt.b32.rc16 %r3, %r1, %r2, 291;
probe i2is8     %r3   cvt.sat.s8.s32 %r3, %r1;
probe i2iu8     %r3   cvt.sat.u8.s32 %r3, %r1;
probe i2is16    %r3   cvt.sat.s16.s32 %r3, %r1;
probe i2iu16    %r3   cvt.sat.u16.s32 %r3, %r1;
probe i2is8u    %r3   cvt.sat.s8.u32 %r3, %r1;
probe cpks16    %r3   .reg .b32 %q<4>; cvt.pack.sat.s16.s32 %q1, %r1, %r2; mov.b32 %r3, %q1;
probe cpku16    %r3   .reg .b32 %q<4>; cvt.pack.sat.u16.s32 %q1, %r1, %r2; mov.b32 %r3, %q1;
probe cpks8     %r3   cvt.pack.sat.s8.s32.b32 %r3, %r1, %r2, %r1;
probe cpku8     %r3   cvt.pack.sat.u8.s32.b32 %r3, %r1, %r2, %r1;
probe f2iu8     %r3   cvt.rzi.u8.f32 %r3, %f1;
probe f2is8     %r3   cvt.rzi.s8.f32 %r3, %f1;
probe f2iu8rn   %r3   cvt.rni.u8.f32 %r3, %f1;
probe f2iu16    %r3   cvt.rzi.u16.f32 %r3, %f1;
probe f2iu8d    %r3   cvt.rzi.u8.f64 %r3, %fd1;
probe i2ia      %r3   ld.global.u32 %r4, [%rd1+8]; cvt.sat.s8.s32 %r3, %r1; add.s32 %r3, %r3, %r4;
probe i2ib      %r3   ld.global.u32 %r4, [%rd1+8]; cvt.sat.s8.s32 %r3, %r4; add.s32 %r3, %r3, %r1;
probe isspg     %r3   isspacep.global %p1, %rd1; selp.u32 %r3, 1, 0, %p1;
probe isspsh    %r3   isspacep.shared %p1, %rd1; selp.u32 %r3, 1, 0, %p1;
probe issplo    %r3   isspacep.local %p1, %rd1; selp.u32 %r3, 1, 0, %p1;
probe isspco    %r3   isspacep.const %p1, %rd1; selp.u32 %r3, 1, 0, %p1;

# Memory in every space, with every cache and scope qualifier

probe ldv2      %r3   .reg .u32 %q<4>; ld.global.v2.u32 {%q1,%q2}, [%rd1]; add.s32 %r3, %q1, %q2;
probe ldv4      %r3   .reg .u32 %q<6>; ld.global.v4.u32 {%q1,%q2,%q3,%q4}, [%rd1]; add.s32 %r3, %q1, %q4;
probe stv2      %r3   st.global.v2.u32 [%rd1+64], {%r1,%r2}; mov.u32 %r3, %r1;
probe stv4      %r3   st.global.v4.u32 [%rd1+64], {%r1,%r2,%r1,%r2}; mov.u32 %r3, %r1;
probe ldu8      %r3   ld.global.u8 %r3, [%rd1];
probe lds8      %r3   ld.global.s8 %r3, [%rd1];
probe ldu16     %r3   ld.global.u16 %r3, [%rd1];
probe lds16     %r3   ld.global.s16 %r3, [%rd1];
probe ld64      %rd4  ld.global.u64 %rd4, [%rd1];
probe ldv2_64   %rd4  .reg .u64 %qd<4>; ld.global.v2.u64 {%qd1,%qd2}, [%rd1]; add.u64 %rd4, %qd1, %qd2;
probe stu8      %r3   st.global.u8 [%rd1+64], %r1; mov.u32 %r3, %r1;
probe stu16     %r3   st.global.u16 [%rd1+64], %r1; mov.u32 %r3, %r1;
probe ldca      %r3   ld.global.ca.u32 %r3, [%rd1];
probe ldcg      %r3   ld.global.cg.u32 %r3, [%rd1];
probe ldcs      %r3   ld.global.cs.u32 %r3, [%rd1];
probe ldlu      %r3   ld.global.lu.u32 %r3, [%rd1];
probe ldcv      %r3   ld.global.cv.u32 %r3, [%rd1];
probe ldnc      %r3   ld.global.nc.u32 %r3, [%rd1];
probe ldncca    %r3   ld.global.nc.ca.u32 %r3, [%rd1];
probe stwb      %r3   st.global.wb.u32 [%rd1+64], %r1; mov.u32 %r3, %r1;
probe stcg      %r3   st.global.cg.u32 [%rd1+64], %r1; mov.u32 %r3, %r1;
probe stcs      %r3   st.global.cs.u32 [%rd1+64], %r1; mov.u32 %r3, %r1;
probe stwt      %r3   st.global.wt.u32 [%rd1+64], %r1; mov.u32 %r3, %r1;
probe ldrelcta  %r3   ld.relaxed.cta.global.u32 %r3, [%rd1];
probe ldacqcta  %r3   ld.acquire.cta.global.u32 %r3, [%rd1];
probe ldacqgpu  %r3   ld.acquire.gpu.global.u32 %r3, [%rd1];
probe ldacqsys  %r3   ld.acquire.sys.global.u32 %r3, [%rd1];
probe ldvolat   %r3   ld.volatile.global.u32 %r3, [%rd1];
probe strelcta  %r3   st.relaxed.cta.global.u32 [%rd1+64], %r1; mov.u32 %r3, %r1;
probe strelgpu  %r3   st.release.gpu.global.u32 [%rd1+64], %r1; mov.u32 %r3, %r1;
probe strelsys  %r3   st.release.sys.global.u32 [%rd1+64], %r1; mov.u32 %r3, %r1;
probe ldu       %r3   ldu.global.u32 %r3, [%rd1];
probe ldgen     %r3   ld.u32 %r3, [%rd1];
probe stgen     %r3   st.u32 [%rd1+64], %r1; mov.u32 %r3, %r1;
probe prefetch  %r3   prefetch.global.L1 [%rd1]; mov.u32 %r3, %r1;
probe prefetch2 %r3   prefetch.global.L2 [%rd1]; mov.u32 %r3, %r1;
probe prefetchu %r3   prefetchu.L1 [%rd1]; mov.u32 %r3, %r1;
probe isspacep  %r3   isspacep.global %p1, %rd1; selp.u32 %r3, 1, 0, %p1;
probe cvtatog   %rd4  cvta.global.u64 %rd4, %rd1;
probe cvtatol   %rd4  .local .align 4 .b8 lm[64]; cvta.local.u64 %rd4, %rd1;
probe cvtatosh  %r3   .shared .align 4 .b8 sm[64]; mov.u64 %rd4, sm; cvta.shared.u64 %rd5, %rd4; cvt.u32.u64 %r3, %rd5;
probe discard   %r3   discard.global.L2 [%rd1], 128; mov.u32 %r3, %r1;
probe applypri  %r3   applypriority.global.L2::evict_normal [%rd1], 128; mov.u32 %r3, %r1;
probe createpol %rd4  createpolicy.fractional.L2::evict_last.b64 %rd4, 1.0;
probe ldsv4     %r3   .shared .align 16 .b8 sm[256]; .reg .u32 %q<6>; st.shared.u32 [sm], %r1; bar.sync 0; ld.shared.v4.u32 {%q1,%q2,%q3,%q4}, [sm]; add.s32 %r3, %q1, %q4;
probe ldsu8     %r3   .shared .align 4 .b8 sm[64]; st.shared.u32 [sm], %r1; bar.sync 0; ld.shared.u8 %r3, [sm];
probe ldl64     %rd4  .local .align 8 .b8 lm[64]; st.local.u64 [lm], %rd2; ld.local.u64 %rd4, [lm];
probe ldparam   %r3   ld.param.u64 %rd4, [po]; cvt.u32.u64 %r3, %rd4;
probe ldconst   %r3   .const .align 4 .u32 cv[4]; ld.const.u32 %r3, [cv];
probe ldconsti  %r3   .const .align 4 .u32 cv[64]; mov.u64 %rd4, cv; mad.lo.u64 %rd5, %rd2, 4, %rd4; ld.const.u32 %r3, [%rd5];
probe gld0      %r3   ld.u32 %r3, [%rd1];
probe gld4      %r3   ld.u32 %r3, [%rd1+4];
probe gld8      %r3   ld.u32 %r3, [%rd1+256];
probe gld64     %rd4  ld.u64 %rd4, [%rd1];
probe gld8b     %r3   ld.u8 %r3, [%rd1];
probe gldv2     %r3   .reg .u32 %q<4>; ld.v2.u32 {%q1,%q2}, [%rd1]; add.s32 %r3, %q1, %q2;
probe gst0      %r3   st.u32 [%rd1+64], %r1; mov.u32 %r3, %r1;
probe gst4      %r3   st.u32 [%rd1+68], %r1; mov.u32 %r3, %r1;
probe gst64     %r3   st.u64 [%rd1+64], %rd2; mov.u32 %r3, %r1;
probe gstr2     %r3   st.u32 [%rd1+64], %r2; mov.u32 %r3, %r1;
probe gatom0    %r3   atom.add.u32 %r3, [%rd1], %r1;
probe gatom4    %r3   atom.add.u32 %r3, [%rd1+4], %r1;
probe gatomand  %r3   atom.and.b32 %r3, [%rd1], %r1;
probe gatommin  %r3   atom.min.s32 %r3, [%rd1], %r1;
probe gatom64   %rd4  atom.add.u64 %rd4, [%rd1], %rd2;
probe pmev1     %r3   pmevent 1; mov.u32 %r3, %r1;
probe pmev7     %r3   pmevent 7; mov.u32 %r3, %r1;
probe pmevm     %r3   pmevent.mask 5; mov.u32 %r3, %r1;
probe cpaG1     %r3   .shared .align 16 .b8 sm[256]; cp.async.ca.shared.global [sm], [%rd1+2048], 4; cp.async.commit_group; cp.async.wait_group 0; bar.sync 0; ld.shared.u32 %r3, [sm];
probe cpaG2     %r3   .shared .align 16 .b8 sm[256]; cp.async.ca.shared.global [sm], [%rd1+1048576], 4; cp.async.commit_group; cp.async.wait_group 0; bar.sync 0; ld.shared.u32 %r3, [sm];
probe cpaS1     %r3   .shared .align 16 .b8 sm[32768]; cp.async.ca.shared.global [sm+16384], [%rd1], 4; cp.async.commit_group; cp.async.wait_group 0; bar.sync 0; ld.shared.u32 %r3, [sm];
probe cpw5      %r3   .shared .align 16 .b8 sm[256]; cp.async.ca.shared.global [sm], [%rd1], 4; cp.async.commit_group; cp.async.commit_group; cp.async.commit_group; cp.async.commit_group; cp.async.commit_group; cp.async.commit_group; cp.async.wait_group 5; bar.sync 0; ld.shared.u32 %r3, [sm];
probe pmevmm    %r3   pmevent.mask 61680; mov.u32 %r3, %r1;
probe pmevm2    %r3   pmevent.mask 32768; mov.u32 %r3, %r1;
probe gstc      %r3   ld.global.u32 %r4, [%rd1+8]; st.u32 [%rd1+64], %r1; add.s32 %r3, %r4, %r2;
probe gstd      %r3   ld.global.u32 %r4, [%rd1+8]; st.u32 [%rd1+64], %r4; add.s32 %r3, %r1, %r2;
probe satomi    %r3   .shared .align 4 .b8 sm[64]; atom.shared.add.u32 %r3, [sm+16], %r1;
probe satomr    %r3   .shared .align 4 .b8 sm[1024]; mov.u32 %r4, sm; add.s32 %r4, %r4, %r2; atom.shared.add.u32 %r3, [%r4], %r1;
probe satomx    %r3   .shared .align 4 .b8 sm[64]; atom.shared.exch.b32 %r3, [sm], %r1;
probe mmio0     %r3   ld.mmio.relaxed.sys.global.u32 %r3, [%rd1];
probe mmio4     %r3   ld.mmio.relaxed.sys.global.u32 %r3, [%rd1+4];
probe mmio64    %rd4  ld.mmio.relaxed.sys.global.u64 %rd4, [%rd1];
probe mmiost    %r3   st.mmio.relaxed.sys.global.u32 [%rd1+64], %r1; mov.u32 %r3, %r1;
probe gldadr    %r3   ld.u32 %r3, [%rd2];
probe gldadr2   %r3   add.u64 %rd5, %rd1, %rd2; ld.u32 %r3, [%rd5];
probe sadcb     %r3   sad.s32 %r3, %r1, %r2, %r1;

# Atomics and reductions

probe atomand   %r3   atom.global.and.b32 %r3, [%rd1], %r1;
probe atomor    %r3   atom.global.or.b32 %r3, [%rd1], %r1;
probe atomxor   %r3   atom.global.xor.b32 %r3, [%rd1], %r1;
probe atominc   %r3   atom.global.inc.u32 %r3, [%rd1], %r1;
probe atomdec   %r3   atom.global.dec.u32 %r3, [%rd1], %r1;
probe atommaxu  %r3   atom.global.max.u32 %r3, [%rd1], %r1;
probe atomadd64 %rd4  atom.global.add.u64 %rd4, [%rd1], %rd2;
probe atomaddf  %f3   atom.global.add.f32 %f3, [%rd1], %f1;
probe atomaddd  %fd3  atom.global.add.f64 %fd3, [%rd1], %fd1;
probe atomcas64 %rd4  atom.global.cas.b64 %rd4, [%rd1], %rd2, %rd3;
probe atomcasu  %r3   atom.global.cas.b32 %r3, [%rd1], %r1, %r2;
probe atomexch6 %rd4  atom.global.exch.b64 %rd4, [%rd1], %rd2;
probe atomsh    %r3   .shared .align 4 .b8 sm[64]; atom.shared.add.u32 %r3, [sm], %r1;
probe atomshcas %r3   .shared .align 4 .b8 sm[64]; atom.shared.cas.b32 %r3, [sm], %r1, %r2;
probe atomgen   %r3   atom.add.u32 %r3, [%rd1], %r1;
probe atomrelax %r3   atom.relaxed.gpu.global.add.u32 %r3, [%rd1], %r1;
probe atomacq   %r3   atom.acquire.gpu.global.add.u32 %r3, [%rd1], %r1;
probe atomrel   %r3   atom.release.sys.global.add.u32 %r3, [%rd1], %r1;
probe atomacqrl %r3   atom.acq_rel.cta.global.add.u32 %r3, [%rd1], %r1;
probe redadd    %r3   red.global.add.u32 [%rd1], %r1; mov.u32 %r3, %r1;
probe redand    %r3   red.global.and.b32 [%rd1], %r1; mov.u32 %r3, %r1;
probe redmax    %r3   red.global.max.s32 [%rd1], %r1; mov.u32 %r3, %r1;
probe redaddf   %r3   red.global.add.f32 [%rd1], %f1; mov.u32 %r3, %r1;
probe redsh     %r3   .shared .align 4 .b8 sm[64]; red.shared.add.u32 [sm], %r1; mov.u32 %r3, %r1;
probe redaddd   %r3   red.global.add.f64 [%rd1], %fd1; mov.u32 %r3, %r1;
probe atomincsh %r3   .shared .align 4 .b8 sm[64]; atom.shared.inc.u32 %r3, [sm], %r1;

# Warp level operations, barriers and fences

probe voteuni   %r3   setp.lt.u32 %p1, %r1, %r2; vote.sync.uni.pred %p2, %p1, -1; selp.u32 %r3, 1, 0, %p2;
probe matchall  %r3   match.all.sync.b32 %r3, %r1, -1;
probe matchallp %r3   match.all.sync.b32 %r3|%p1, %r1, -1;
probe match64   %r3   match.any.sync.b64 %r3, %rd2, -1;
probe reduxand  %r3   redux.sync.and.b32 %r3, %r1, -1;
probe reduxmin  %r3   redux.sync.min.u32 %r3, %r1, -1;
probe reduxmax  %r3   redux.sync.max.s32 %r3, %r1, -1;
probe reduxor   %r3   redux.sync.or.b32 %r3, %r1, -1;
probe reduxxor  %r3   redux.sync.xor.b32 %r3, %r1, -1;
probe shflp     %r3   shfl.sync.idx.b32 %r3|%p1, %r1, 2, 31, -1;
probe shflreg   %r3   shfl.sync.idx.b32 %r3, %r1, %r2, 31, -1;
probe shflregc  %r3   shfl.sync.idx.b32 %r3, %r1, %r2, %r1, -1;
probe barsync1  %r3   bar.sync 1; mov.u32 %r3, %r1;
probe barsyncn  %r3   bar.sync %r1, 32; mov.u32 %r3, %r1;
probe bararrive %r3   bar.arrive 0, 32; mov.u32 %r3, %r1;
probe barred    %r3   setp.lt.u32 %p1, %r1, %r2; bar.red.popc.u32 %r3, 0, %p1;
probe barredand %r3   setp.lt.u32 %p1, %r1, %r2; bar.red.and.pred %p2, 0, %p1; selp.u32 %r3, 1, 0, %p2;
probe barwarp   %r3   barrier.sync 0; mov.u32 %r3, %r1;
probe fencecta  %r3   fence.sc.cta; mov.u32 %r3, %r1;
probe fencegpu  %r3   fence.sc.gpu; mov.u32 %r3, %r1;
probe fencesys  %r3   fence.sc.sys; mov.u32 %r3, %r1;
probe fenceacq  %r3   fence.acq_rel.gpu; mov.u32 %r3, %r1;
probe fenceprx  %r3   fence.proxy.alias; mov.u32 %r3, %r1;
probe membarcta %r3   membar.cta; mov.u32 %r3, %r1;
probe membarsys %r3   membar.sys; mov.u32 %r3, %r1;
probe brkpt     %r3   mov.u32 %r3, %r1; brkpt;
probe trapp     %r3   setp.lt.u32 %p1, %r1, %r2; mov.u32 %r3, %r1; @%p1 trap;
probe pmevent   %r3   pmevent 3; mov.u32 %r3, %r1;
probe nanoslp   %r3   nanosleep.u32 %r1; mov.u32 %r3, %r1;
probe actmask2  %r3   activemask.b32 %r3;
probe vtball    %r3   vote.sync.ballot.b32 %r3, %p1, %r1;
probe callind   %r3   mov.u32 %r3, %r1;
probe fnsccta   %r3   fence.sc.cta; mov.u32 %r3, %r1;
probe fnscgpu   %r3   fence.sc.gpu; mov.u32 %r3, %r1;
probe fnscsys   %r3   fence.sc.sys; mov.u32 %r3, %r1;
probe fnarcta   %r3   fence.acq_rel.cta; mov.u32 %r3, %r1;
probe fnargpu   %r3   fence.acq_rel.gpu; mov.u32 %r3, %r1;
probe fnarsys   %r3   fence.acq_rel.sys; mov.u32 %r3, %r1;
probe mbcta     %r3   membar.cta; mov.u32 %r3, %r1;
probe mbgl      %r3   membar.gl; mov.u32 %r3, %r1;
probe mbsys     %r3   membar.sys; mov.u32 %r3, %r1;

# Video SIMD, async copy and the matrix loads

probe vadd      %r3   vadd.u32.u32.u32 %r3, %r1, %r2;
probe vaddsat   %r3   vadd.u32.u32.u32.sat %r3, %r1, %r2;
probe vsub      %r3   vsub.s32.s32.s32 %r3, %r1, %r2;
probe vabsdiff  %r3   vabsdiff.u32.u32.u32 %r3, %r1, %r2;
probe vmin      %r3   vmin.s32.s32.s32 %r3, %r1, %r2;
probe vmax      %r3   vmax.u32.u32.u32 %r3, %r1, %r2;
probe vshl      %r3   vshl.u32.u32.u32.clamp %r3, %r1, %r2;
probe vshr      %r3   vshr.u32.u32.u32.clamp %r3, %r1, %r2;
probe vmad      %r3   vmad.u32.u32.u32 %r3, %r1, %r2, %r1;
probe vset      %r3   vset.u32.u32.lt %r3, %r1, %r2;
probe vadd2     %r3   vadd2.u32.u32.u32 %r3, %r1, %r2, %r1;
probe vadd4     %r3   vadd4.u32.u32.u32 %r3, %r1, %r2, %r1;
probe vsub4     %r3   vsub4.s32.s32.s32 %r3, %r1, %r2, %r1;
probe vavrg2    %r3   vavrg2.u32.u32.u32 %r3, %r1, %r2, %r1;
probe vavrg4    %r3   vavrg4.u32.u32.u32 %r3, %r1, %r2, %r1;
probe vabsdif2  %r3   vabsdiff2.u32.u32.u32 %r3, %r1, %r2, %r1;
probe vabsdif4  %r3   vabsdiff4.u32.u32.u32 %r3, %r1, %r2, %r1;
probe vmin2     %r3   vmin2.s32.s32.s32 %r3, %r1, %r2, %r1;
probe vmax4     %r3   vmax4.u32.u32.u32 %r3, %r1, %r2, %r1;
probe vset2     %r3   vset2.u32.u32.lt %r3, %r1, %r2, %r1;
probe vset4     %r3   vset4.u32.u32.lt %r3, %r1, %r2, %r1;
probe cpasync   %r3   .shared .align 16 .b8 sm[256]; cp.async.ca.shared.global [sm], [%rd1], 4; cp.async.commit_group; cp.async.wait_group 0; bar.sync 0; ld.shared.u32 %r3, [sm];
probe cpasync16 %r3   .shared .align 16 .b8 sm[256]; cp.async.cg.shared.global [sm], [%rd1], 16; cp.async.commit_group; cp.async.wait_group 0; bar.sync 0; ld.shared.u32 %r3, [sm];
probe cpasyncz  %r3   .shared .align 16 .b8 sm[256]; cp.async.ca.shared.global [sm], [%rd1], 4, %r1; cp.async.commit_group; cp.async.wait_all; bar.sync 0; ld.shared.u32 %r3, [sm];
probe mbarrier  %r3   .shared .align 8 .b8 mb[8]; mbarrier.init.shared.b64 [mb], 32; bar.sync 0; mbarrier.arrive.shared.b64 %rd4, [mb]; mov.u32 %r3, %r1;
probe ldmatrix  %r3   .shared .align 16 .b8 sm[1024]; .reg .b32 %q<8>; st.shared.u32 [sm], %r1; bar.sync 0; ldmatrix.sync.aligned.m8n8.x1.shared.b16 {%q1}, [sm]; mov.b32 %r3, %q1;
probe ldmatx4   %r3   .shared .align 16 .b8 sm[1024]; .reg .b32 %q<8>; st.shared.u32 [sm], %r1; bar.sync 0; ldmatrix.sync.aligned.m8n8.x4.shared.b16 {%q1,%q2,%q3,%q4}, [sm]; mov.b32 %r3, %q1;
probe ldmatrt   %r3   .shared .align 16 .b8 sm[1024]; .reg .b32 %q<8>; st.shared.u32 [sm], %r1; bar.sync 0; ldmatrix.sync.aligned.m8n8.x1.trans.shared.b16 {%q1}, [sm]; mov.b32 %r3, %q1;
probe movmatrix %r3   .reg .b32 %q<4>; mov.b32 %q1, %r1; movmatrix.sync.aligned.m8n8.trans.b16 %q2, %q1; mov.b32 %r3, %q2;
probe cpa4      %r3   .shared .align 16 .b8 sm[256]; cp.async.ca.shared.global [sm], [%rd1], 4; cp.async.commit_group; cp.async.wait_group 0; bar.sync 0; ld.shared.u32 %r3, [sm];
probe cpa8      %r3   .shared .align 16 .b8 sm[256]; cp.async.ca.shared.global [sm], [%rd1], 8; cp.async.commit_group; cp.async.wait_group 0; bar.sync 0; ld.shared.u32 %r3, [sm];
probe cpa16     %r3   .shared .align 16 .b8 sm[256]; cp.async.ca.shared.global [sm], [%rd1], 16; cp.async.commit_group; cp.async.wait_group 0; bar.sync 0; ld.shared.u32 %r3, [sm];
probe cpg16     %r3   .shared .align 16 .b8 sm[256]; cp.async.cg.shared.global [sm], [%rd1], 16; cp.async.commit_group; cp.async.wait_group 0; bar.sync 0; ld.shared.u32 %r3, [sm];
probe cpa4o     %r3   .shared .align 16 .b8 sm[256]; cp.async.ca.shared.global [sm+16], [%rd1], 4; cp.async.commit_group; cp.async.wait_group 0; bar.sync 0; ld.shared.u32 %r3, [sm];
probe cpa4g     %r3   .shared .align 16 .b8 sm[256]; cp.async.ca.shared.global [sm], [%rd1+32], 4; cp.async.commit_group; cp.async.wait_group 0; bar.sync 0; ld.shared.u32 %r3, [sm];
probe cpw1      %r3   .shared .align 16 .b8 sm[256]; cp.async.ca.shared.global [sm], [%rd1], 4; cp.async.commit_group; cp.async.commit_group; cp.async.wait_group 1; bar.sync 0; ld.shared.u32 %r3, [sm];
probe cpw2      %r3   .shared .align 16 .b8 sm[256]; cp.async.ca.shared.global [sm], [%rd1], 4; cp.async.commit_group; cp.async.commit_group; cp.async.commit_group; cp.async.wait_group 2; bar.sync 0; ld.shared.u32 %r3, [sm];
probe mmb1a     %r3   .reg .b32 %q<8>; mov.b32 %q1, %r1; mma.sync.aligned.m8n8k128.row.col.s32.b1.b1.s32.xor.popc {%r3,%r4}, {%q1}, {%q1}, {%r1,%r2};
probe mmb1b     %r3   .reg .b32 %q<8>; mov.b32 %q1, %r2; mma.sync.aligned.m8n8k128.row.col.s32.b1.b1.s32.xor.popc {%r3,%r4}, {%q1}, {%q1}, {%r2,%r1};
probe qmma      %f3   .reg .b32 %q<8>; mov.b32 %q1, %r1; mma.sync.aligned.m16n8k32.row.col.f32.e4m3.e4m3.f32 {%f3,%f4,%f5,%f6}, {%q1,%q1,%q1,%q1}, {%q1,%q1}, {%f1,%f2,%f1,%f2};
probe qmma5     %f3   .reg .b32 %q<8>; mov.b32 %q1, %r1; mma.sync.aligned.m16n8k32.row.col.f32.e5m2.e5m2.f32 {%f3,%f4,%f5,%f6}, {%q1,%q1,%q1,%q1}, {%q1,%q1}, {%f1,%f2,%f1,%f2};
probe pmevm5    %r3   pmevent.mask 5; mov.u32 %r3, %r1;
probe gsta      %r3   st.u32 [%rd1+64], %r1; add.s32 %r3, %r1, %r2;
probe gstb      %r3   st.u32 [%rd1+64], %r2; add.s32 %r3, %r1, %r2;

# Texture, surface and the tensor cores

probe tex1d     %f3   .reg .f32 %g<8>; tex.1d.v4.f32.s32 {%g1,%g2,%g3,%g4}, [%rd2, {%r1}]; add.f32 %f3, %g1, %g4;
probe tex2d     %f3   .reg .f32 %g<8>; tex.2d.v4.f32.f32 {%g1,%g2,%g3,%g4}, [%rd2, {%f1,%f2}]; add.f32 %f3, %g1, %g4;
probe tex3d     %f3   .reg .f32 %g<8>; tex.3d.v4.f32.f32 {%g1,%g2,%g3,%g4}, [%rd2, {%f1,%f2,%f1,%f2}]; add.f32 %f3, %g1, %g4;
probe texlod    %f3   .reg .f32 %g<8>; tex.level.2d.v4.f32.f32 {%g1,%g2,%g3,%g4}, [%rd2, {%f1,%f2}], %f1; add.f32 %f3, %g1, %g4;
probe texgrad   %f3   .reg .f32 %g<8>; tex.grad.2d.v4.f32.f32 {%g1,%g2,%g3,%g4}, [%rd2, {%f1,%f2}], {%f1,%f2}, {%f1,%f2}; add.f32 %f3, %g1, %g4;
probe tld4       %f3   .reg .f32 %g<8>; tld4.r.2d.v4.f32.f32 {%g1,%g2,%g3,%g4}, [%rd2, {%f1,%f2}]; add.f32 %f3, %g1, %g4;
probe texfetch  %f3   .reg .f32 %g<8>; tex.1d.v4.f32.s32 {%g1,%g2,%g3,%g4}, [%rd2, {%r1}]; add.f32 %f3, %g1, %g2;
probe txq       %r3   txq.width.b32 %r3, [%rd2];
probe suld1d    %r3   suld.b.1d.b32.trap %r3, [%rd2, {%r1}];
probe suld2d    %r3   suld.b.2d.b32.trap %r3, [%rd2, {%r1,%r2}];
probe sust1d    %r3   sust.b.1d.b32.trap [%rd2, {%r1}], %r2; mov.u32 %r3, %r1;
probe sured1d   %r3   sured.b.add.1d.u32.trap [%rd2, {%r1}], %r2; mov.u32 %r3, %r1;
probe suq       %r3   suq.width.b32 %r3, [%rd2];
probe wmmald    %f3   .shared .align 32 .b8 sm[4096]; .reg .b32 %q<16>; bar.sync 0; wmma.load.a.sync.aligned.row.m16n16k16.shared.f16 {%q1,%q2,%q3,%q4,%q5,%q6,%q7,%q8}, [sm]; mov.b32 %f3, %q1;
probe mma1688   %f3   .reg .b32 %q<8>; mov.b32 %q1, %r1; mma.sync.aligned.m16n8k16.row.col.f32.f16.f16.f32 {%f3,%f4,%f5,%f6}, {%q1,%q1,%q1,%q1}, {%q1,%q1}, {%f1,%f2,%f1,%f2};
probe mma884    %f3   .reg .b32 %q<8>; mov.b32 %q1, %r1; mma.sync.aligned.m8n8k4.row.col.f32.f16.f16.f32 {%f3,%f4,%f5,%f6,%f1,%f2,%f1,%f2}, {%q1,%q1}, {%q1,%q1}, {%f1,%f2,%f1,%f2,%f1,%f2,%f1,%f2};
probe mmaint8   %r3   .reg .b32 %q<8>; mov.b32 %q1, %r1; mma.sync.aligned.m16n8k16.row.col.s32.s8.s8.s32 {%r3,%r4,%r5,%r6}, {%q1,%q1}, {%q1}, {%r1,%r2,%r1,%r2};
probe mmatf32   %f3   .reg .b32 %q<8>; mov.b32 %q1, %r1; mma.sync.aligned.m16n8k8.row.col.f32.tf32.tf32.f32 {%f3,%f4,%f5,%f6}, {%q1,%q1,%q1,%q1}, {%q1,%q1}, {%f1,%f2,%f1,%f2};
probe mmabf16   %f3   .reg .b32 %q<8>; mov.b32 %q1, %r1; mma.sync.aligned.m16n8k16.row.col.f32.bf16.bf16.f32 {%f3,%f4,%f5,%f6}, {%q1,%q1,%q1,%q1}, {%q1,%q1}, {%f1,%f2,%f1,%f2};
probe mmab1     %r3   .reg .b32 %q<8>; mov.b32 %q1, %r1; mma.sync.aligned.m8n8k128.row.col.s32.b1.b1.s32.xor.popc {%r3,%r4}, {%q1}, {%q1}, {%r1,%r2};
probe mmau4     %r3   .reg .b32 %q<8>; mov.b32 %q1, %r1; mma.sync.aligned.m16n8k32.row.col.s32.u4.u4.s32 {%r3,%r4,%r5,%r6}, {%q1,%q1}, {%q1}, {%r1,%r2,%r1,%r2};
probe mmae4m3   %f3   .reg .b32 %q<8>; mov.b32 %q1, %r1; mma.sync.aligned.m16n8k32.row.col.f32.e4m3.e4m3.f32 {%f3,%f4,%f5,%f6}, {%q1,%q1,%q1,%q1}, {%q1,%q1}, {%f1,%f2,%f1,%f2};
probe mmae5m2   %f3   .reg .b32 %q<8>; mov.b32 %q1, %r1; mma.sync.aligned.m16n8k32.row.col.f32.e5m2.e5m2.f32 {%f3,%f4,%f5,%f6}, {%q1,%q1,%q1,%q1}, {%q1,%q1}, {%f1,%f2,%f1,%f2};
probe mma16816  %f3   .reg .b32 %q<8>; mov.b32 %q1, %r1; mma.sync.aligned.m16n8k8.row.col.f32.f16.f16.f32 {%f3,%f4,%f5,%f6}, {%q1,%q1}, {%q1}, {%f1,%f2,%f1,%f2};
probe mmaf16out %r3   .reg .b32 %q<8>; mov.b32 %q1, %r1; mma.sync.aligned.m16n8k16.row.col.f16.f16.f16.f16 {%q2,%q3}, {%q1,%q1,%q1,%q1}, {%q1,%q1}, {%q1,%q1}; mov.b32 %r3, %q2;
probe mmas4     %r3   .reg .b32 %q<8>; mov.b32 %q1, %r1; mma.sync.aligned.m16n8k32.row.col.s32.s4.s4.s32 {%r3,%r4,%r5,%r6}, {%q1,%q1}, {%q1}, {%r1,%r2,%r1,%r2};
probe mmas8k32  %r3   .reg .b32 %q<8>; mov.b32 %q1, %r1; mma.sync.aligned.m16n8k32.row.col.s32.s8.s8.s32 {%r3,%r4,%r5,%r6}, {%q1,%q1,%q1,%q1}, {%q1,%q1}, {%r1,%r2,%r1,%r2};
probe mmab1and  %r3   .reg .b32 %q<8>; mov.b32 %q1, %r1; mma.sync.aligned.m16n8k256.row.col.s32.b1.b1.s32.and.popc {%r3,%r4,%r5,%r6}, {%q1,%q1,%q1,%q1}, {%q1,%q1}, {%r1,%r2,%r1,%r2};
probe wmmam16   %f3   .reg .b32 %q<16>; mov.b32 %q1, %r1; wmma.mma.sync.aligned.row.row.m16n16k16.f32.f32 {%f3,%f4,%f5,%f6,%f1,%f2,%f3,%f4}, {%q1,%q1,%q1,%q1,%q1,%q1,%q1,%q1}, {%q1,%q1,%q1,%q1,%q1,%q1,%q1,%q1}, {%f1,%f2,%f1,%f2,%f1,%f2,%f1,%f2};
probe wmmast    %r3   .shared .align 32 .b8 sm[4096]; bar.sync 0; wmma.store.d.sync.aligned.row.m16n16k16.shared.f32 [sm], {%f1,%f2,%f1,%f2,%f1,%f2,%f1,%f2}; bar.sync 0; ld.shared.u32 %r3, [sm];
probe wmmaldb   %r3   .shared .align 32 .b8 sm[4096]; .reg .b32 %q<16>; bar.sync 0; wmma.load.b.sync.aligned.col.m16n16k16.shared.f16 {%q1,%q2,%q3,%q4,%q5,%q6,%q7,%q8}, [sm]; mov.b32 %r3, %q1;
probe wmmaldc   %f3   .shared .align 32 .b8 sm[4096]; .reg .f32 %g<16>; bar.sync 0; wmma.load.c.sync.aligned.row.m16n16k16.shared.f32 {%g1,%g2,%g3,%g4,%g5,%g6,%g7,%g8}, [sm]; add.f32 %f3, %g1, %g8;
probe wmmas8    %r3   .reg .b32 %q<16>; mov.b32 %q1, %r1; wmma.mma.sync.aligned.row.col.m16n16k16.s32.s8.s8.s32 {%r3,%r4,%r5,%r6,%r1,%r2,%r3,%r4}, {%q1,%q1}, {%q1,%q1}, {%r1,%r2,%r1,%r2,%r1,%r2,%r1,%r2};

# Sixteen bit integers, cache hints and mbarrier

probe adds16    %r3   .reg .u16 %s<4>; cvt.u16.u32 %s1, %r1; cvt.u16.u32 %s2, %r2; add.s16 %s3, %s1, %s2; cvt.u32.u16 %r3, %s3;
probe muls16    %r3   .reg .u16 %s<4>; cvt.u16.u32 %s1, %r1; cvt.u16.u32 %s2, %r2; mul.lo.s16 %s3, %s1, %s2; cvt.u32.u16 %r3, %s3;
probe mins16    %r3   .reg .u16 %s<4>; cvt.u16.u32 %s1, %r1; cvt.u16.u32 %s2, %r2; min.s16 %s3, %s1, %s2; cvt.u32.u16 %r3, %s3;
probe mulwide16 %r3   .reg .u16 %s<4>; cvt.u16.u32 %s1, %r1; cvt.u16.u32 %s2, %r2; mul.wide.s16 %r3, %s1, %s2;
probe mulwide32 %rd4  mul.wide.s32 %rd4, %r1, %r2;
probe mulwideu  %rd4  mul.wide.u32 %rd4, %r1, %r2;
probe madwide   %rd4  mad.wide.u32 %rd4, %r1, %r2, %rd2;
probe abss16    %r3   .reg .u16 %s<4>; cvt.u16.u32 %s1, %r1; abs.s16 %s2, %s1; cvt.u32.u16 %r3, %s2;
probe setp16    %r3   .reg .u16 %s<4>; cvt.u16.u32 %s1, %r1; cvt.u16.u32 %s2, %r2; setp.lt.s16 %p1, %s1, %s2; selp.u32 %r3, 1, 0, %p1;
probe lop3imm   %r3   lop3.b32 %r3, %r1, %r2, 15, 0x2A;
probe ldevict   %r3   ld.global.L1::evict_last.u32 %r3, [%rd1];
probe ldevictf  %r3   ld.global.L1::evict_first.u32 %r3, [%rd1];
probe ldnalloc  %r3   ld.global.L1::no_allocate.u32 %r3, [%rd1];
probe ldL2pri   %r3   ld.global.L2::256B.u32 %r3, [%rd1];
probe stevict   %r3   st.global.L1::evict_last.u32 [%rd1+64], %r1; mov.u32 %r3, %r1;
probe ldmmio    %r3   ld.mmio.relaxed.sys.global.u32 %r3, [%rd1];
probe atomshcta %r3   .shared .align 4 .b8 sm[64]; atom.shared::cta.add.u32 %r3, [sm], %r1;
probe mbarrtw   %r3   .shared .align 8 .b8 mb[8]; mbarrier.init.shared.b64 [mb], 32; bar.sync 0; mbarrier.arrive.shared.b64 %rd4, [mb]; mbarrier.test_wait.shared.b64 %p1, [mb], %rd4; selp.u32 %r3, 1, 0, %p1;
probe mbarrinv  %r3   .shared .align 8 .b8 mb[8]; mbarrier.init.shared.b64 [mb], 32; bar.sync 0; mbarrier.inval.shared.b64 [mb]; mov.u32 %r3, %r1;
probe mbarrpend %r3   .shared .align 8 .b8 mb[8]; mbarrier.init.shared.b64 [mb], 32; bar.sync 0; mbarrier.pending_count.b64 %r3, %rd2;
probe barwarps  %r3   bar.warp.sync %r1; mov.u32 %r3, %r1;
probe barredor  %r3   setp.lt.u32 %p1, %r1, %r2; bar.red.or.pred %p2, 0, %p1; selp.u32 %r3, 1, 0, %p2;
probe barredp   %r3   setp.lt.u32 %p1, %r1, %r2; bar.red.popc.u32 %r3, 0, %r1, %p1;
probe barsyncr  %r3   bar.sync %r1; mov.u32 %r3, %r1;
probe txqlevel  %r3   txq.level.width.b32 %r3, [%rd2], %r1;
probe texa2d    %f3   .reg .f32 %g<8>; tex.a2d.v4.f32.f32 {%g1,%g2,%g3,%g4}, [%rd2, {%r1,%f1,%f2,%f2}]; add.f32 %f3, %g1, %g4;
probe texcube   %f3   .reg .f32 %g<8>; tex.cube.v4.f32.f32 {%g1,%g2,%g3,%g4}, [%rd2, {%f1,%f2,%f1,%f2}]; add.f32 %f3, %g1, %g4;
probe tld4b     %f3   .reg .f32 %g<8>; tld4.a.2d.v4.f32.f32 {%g1,%g2,%g3,%g4}, [%rd2, {%f1,%f2}]; add.f32 %f3, %g1, %g4;
probe texdepth  %f3   .reg .f32 %g<8>; tex.level.2d.v4.f32.f32 {%g1,%g2,%g3,%g4}, [%rd2, {%f1,%f2}], %f2; add.f32 %f3, %g1, %g2;
probe cvttf32   %r3   .reg .b32 %q<4>; cvt.rna.tf32.f32 %q1, %f1; mov.b32 %r3, %q1;
probe cvtf16f64 %r3   .reg .b16 %h<4>; cvt.rn.f16.f64 %h1, %fd1; mov.b32 %r3, {%h1,%h1};
probe cvtf64f16 %fd3  .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; cvt.f64.f16 %fd3, %h1;
probe cvtf16s32 %r3   .reg .b16 %h<4>; cvt.rn.f16.s32 %h1, %r1; mov.b32 %r3, {%h1,%h1};
probe cvts32f16 %r3   .reg .b16 %h<4>; mov.b32 {%h1,%h2}, %r1; cvt.rzi.s32.f16 %r3, %h1;
probe cvtf16u16 %r3   .reg .b16 %h<4>; .reg .u16 %s<4>; cvt.u16.u32 %s1, %r1; cvt.rn.f16.u16 %h1, %s1; mov.b32 %r3, {%h1,%h1};
probe sinftz    %f3   sin.approx.ftz.f32 %f3, %f1;
probe lg2ftz    %f3   lg2.approx.ftz.f32 %f3, %f1;
probe rsqrtftz  %f3   rsqrt.approx.ftz.f32 %f3, %f1;
probe sqrtftz   %f3   sqrt.approx.ftz.f32 %f3, %f1;
probe tanhf     %f3   tanh.approx.f32 %f3, %f1;
probe ldncv4    %f3   .reg .f32 %g<8>; ld.global.nc.v4.f32 {%g1,%g2,%g3,%g4}, [%rd1]; add.f32 %f3, %g1, %g4;
probe ldv2f64   %fd3  .reg .f64 %gd<4>; ld.global.v2.f64 {%gd1,%gd2}, [%rd1]; add.f64 %fd3, %gd1, %gd2;
probe stv2f64   %r3   st.global.v2.f64 [%rd1+64], {%fd1,%fd2}; mov.u32 %r3, %r1;
probe redshmax  %r3   .shared .align 4 .b8 sm[64]; red.shared.max.u32 [sm], %r1; mov.u32 %r3, %r1;
probe atomshf   %f3   .shared .align 4 .b8 sm[64]; atom.shared.add.f32 %f3, [sm], %f1;
probe atomshexc %r3   .shared .align 4 .b8 sm[64]; atom.shared.exch.b32 %r3, [sm], %r1;
probe atomsh64  %rd4  .shared .align 8 .b8 sm[64]; atom.shared.add.u64 %rd4, [sm], %rd2;
probe negabs    %f3   neg.f32 %f3, %f1; abs.f32 %f3, %f3;
probe mufucos   %f3   cos.approx.f32 %f3, %f1;
probe mufutanh  %f3   tanh.approx.f32 %f3, %f2;
probe divrz     %f3   div.rz.f32 %f3, %f1, %f2;
probe divrmd    %fd3  div.rm.f64 %fd3, %fd1, %fd2;
probe sqrtrzd   %fd3  sqrt.rz.f64 %fd3, %fd1;
probe rcprzd    %fd3  rcp.rz.f64 %fd3, %fd1;
probe fmard     %f3   fma.rz.f32 %f3, %f1, %f2, %f1;
probe sust3d    %r3   sust.b.3d.b32.trap [%rd2, {%r1,%r2,%r1,%r2}], %r2; mov.u32 %r3, %r1;
probe suredmin  %r3   sured.b.min.1d.s32.trap [%rd2, {%r1}], %r2; mov.u32 %r3, %r1;
probe sustp     %r3   sust.p.1d.v4.b32.trap [%rd2, {%r1}], {%f1,%f2,%f1,%f2}; mov.u32 %r3, %r1;
probe suldzero  %r3   suld.b.1d.b32.zero %r3, [%rd2, {%r1}];
probe suldclamp %r3   suld.b.1d.b32.clamp %r3, [%rd2, {%r1}];

# Jump table branch

probe brxb      %r3   .reg .u32 %q<4>; mov.u32 %r3, 0; and.b32 %q1, %r1, 3; LT: .branchtargets L1, L2, L3, L4; brx.idx %q1, LT; L1: add.s32 %r3, %r3, 1; bra L5; L2: add.s32 %r3, %r3, 2; bra L5; L3: add.s32 %r3, %r3, 3; bra L5; L4: add.s32 %r3, %r3, 4; bra L5; L5: add.s32 %r3, %r3, %r2;
probe brxc      %r3   .reg .u32 %q<4>; mov.u32 %r3, 0; and.b32 %q1, %r1, 3; LT: .branchtargets L1, L2, L3, L4; brx.idx %q1, LT; L1: add.s32 %r3, %r3, 1; mul.lo.s32 %r3, %r3, 7; xor.b32 %r3, %r3, 9; bra L5; L2: add.s32 %r3, %r3, 2; bra L5; L3: add.s32 %r3, %r3, 3; bra L5; L4: add.s32 %r3, %r3, 4; bra L5; L5: add.s32 %r3, %r3, %r2;
probe brxd      %r3   .reg .u32 %q<4>; mov.u32 %r3, 0; and.b32 %q1, %r1, 7; LT: .branchtargets L1, L2, L3, L4, L1, L2, L3, L4; brx.idx %q1, LT; L1: add.s32 %r3, %r3, 1; bra L5; L2: add.s32 %r3, %r3, 2; bra L5; L3: add.s32 %r3, %r3, 3; bra L5; L4: add.s32 %r3, %r3, 4; bra L5; L5: add.s32 %r3, %r3, %r2;
