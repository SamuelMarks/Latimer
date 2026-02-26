# Probes written in OCaml instead of PTX. Each line is a name, the kernel's
# parameters and its body, split by bars. nvo5000 wraps each in a file, ocamlc
# checks it against Booth's Kernel module, kcomp lowers the .cmt to BIR and
# Booth emits the PTX. Nothing of NVIDIA's compiles any of it.
#
# The point is that PTX has no type checker and this does. Sixteen of the
# twenty seven probes the driver refused in the last sweep were PTX that
# spec/sass/corpus.spec got wrong, all mistakes ocamlc would have caught.
#
# The first block mirrors the hand written probe of the same name. One
# parameter keeps the pointer at c[0][0x160] like the hand written kernel, and
# f32 pairs read elements 2 and 3, integer pairs 0 and 1, to hit the same
# bytes. Twenty four of the thirty come back identical, so the driver folds
# Booth's shape and nvcc's onto the same words. The six that don't:
#
#   sqrt_f32 rcp_f32   sqrtf and rcpf are the approximate forms, one mufu. The
#                      hand written ones ask for sqrt.rn and rcp.rn, which
#                      ptxas turns into a thirty two instruction Newton
#                      refinement. The subset has no IEEE rounded sqrt, so
#                      that one can't be ported and isn't claimed to be.
#   sin cos            Booth multiplies by 1/2pi then 2pi before sin.approx,
#                      which ptxas won't fold as mul.rn doesn't reassociate.
#                      Same mufu, two extra fmul in front.
#   i2f f2i            the extra .param, see below.
#
# The second block has no twins. Booth's output is a different shape, so it can
# reach things the hand written ones don't. bidx, bidy, guard and mixed give
# umov 0xC82 and the constant bank forms of imad 0xA24 and imad64 0x625, which
# none of the 654 hand written probes ever produced. All three were already
# named, so it's reach into the encoding space rather than new instructions.

isa     sass
format  oprobe
source  latimer

# Ported, one hand written probe each.

oprobe add_f32   | (g : f32 garray) | set g (int 0) (get g (int 2) +. get g (int 3))
oprobe sub_f32   | (g : f32 garray) | set g (int 0) (get g (int 2) -. get g (int 3))
oprobe mul_f32   | (g : f32 garray) | set g (int 0) (get g (int 2) *. get g (int 3))
oprobe fdiv_f32  | (g : f32 garray) | set g (int 0) (get g (int 2) /. get g (int 3))
oprobe min_f32   | (g : f32 garray) | set g (int 0) (fminf (get g (int 2)) (get g (int 3)))
oprobe max_f32   | (g : f32 garray) | set g (int 0) (fmaxf (get g (int 2)) (get g (int 3)))
oprobe abs_f32   | (g : f32 garray) | set g (int 0) (fabsf (get g (int 2)))
oprobe sqrt_f32  | (g : f32 garray) | set g (int 0) (sqrtf (get g (int 2)))
oprobe rcp_f32   | (g : f32 garray) | set g (int 0) (rcpf (get g (int 2)))
oprobe rsqrt     | (g : f32 garray) | set g (int 0) (rsqf (get g (int 2)))
oprobe sin       | (g : f32 garray) | set g (int 0) (sinf (get g (int 2)))
oprobe cos       | (g : f32 garray) | set g (int 0) (cosf (get g (int 2)))
oprobe lg2       | (g : f32 garray) | set g (int 0) (log2f (get g (int 2)))
oprobe ex2       | (g : f32 garray) | set g (int 0) (exp2f (get g (int 2)))
oprobe flr_f32   | (g : f32 garray) | set g (int 0) (floorf (get g (int 2)))
oprobe cel_f32   | (g : f32 garray) | set g (int 0) (ceilf (get g (int 2)))

oprobe add_s32   | (h : i32 garray) | set h (int 0) (get h (int 0) + get h (int 1))
oprobe sub_s32   | (h : i32 garray) | set h (int 0) (get h (int 0) - get h (int 1))
oprobe mullo_s32 | (h : i32 garray) | set h (int 0) (get h (int 0) * get h (int 1))
oprobe div_s32   | (h : i32 garray) | set h (int 0) (get h (int 0) / get h (int 1))
oprobe rem_s32   | (h : i32 garray) | set h (int 0) (get h (int 0) mod get h (int 1))
oprobe and_b32   | (h : i32 garray) | set h (int 0) (get h (int 0) land get h (int 1))
oprobe or_b32    | (h : i32 garray) | set h (int 0) (get h (int 0) lor get h (int 1))
oprobe xor_b32   | (h : i32 garray) | set h (int 0) (get h (int 0) lxor get h (int 1))
oprobe shl_b32   | (h : i32 garray) | set h (int 0) (get h (int 0) lsl int 3)
oprobe shr_u32   | (h : i32 garray) | set h (int 0) (get h (int 0) lsr int 3)
oprobe shr_s32   | (h : i32 garray) | set h (int 0) (get h (int 0) asr int 3)
oprobe iadd_imm  | (h : i32 garray) | set h (int 0) (get h (int 0) + int $V)

# A conversion reads one type and writes another, and the subset won't let one
# array be both, so these take two parameters. That second .param costs two
# instructions of prologue and is the only difference from their twins. i2fc
# and f2i themselves are the same word.

oprobe i2f       | (g : f32 garray) (h : i32 garray) | set g (int 0) (to_f32 (get h (int 0)))
oprobe f2i       | (g : f32 garray) (h : i32 garray) | set h (int 0) (to_i32 (get g (int 2)))

# No hand written twin.

oprobe brif      | (h : i32 garray) | if get h (int 0) < get h (int 1) then set h (int 0) (int 7) else set h (int 0) (int 9)
oprobe brflt     | (g : f32 garray) | if get g (int 2) <. get g (int 3) then set g (int 0) (float 1.) else set g (int 0) (float 2.)
oprobe loop8     | (h : i32 garray) | let a = ref (int 0) in loop (int 0) (int 8) (fun i -> a := !a + get h i); set h (int 0) !a
oprobe accum     | (g : f32 garray) | let a = ref (float 0.) in loop (int 0) (int 16) (fun i -> a := !a +. get g i); set g (int 0) !a
oprobe shmix     | (h : i32 garray) | let s = shared 64 in sset s (thread_id ()) (get h (int 0)); barrier (); set h (int 1) (sget s (int 0))
oprobe shflt     | (g : f32 garray) | let s = shared 64 in sset s (thread_id ()) (get g (int 2)); barrier (); set g (int 0) (sget s (int 0))
oprobe aadd      | (h : i32 garray) | set h (int 2) (atomic_add h (int 0) (get h (int 1)))
oprobe asub      | (h : i32 garray) | set h (int 2) (atomic_sub h (int 0) (get h (int 1)))
oprobe aand      | (h : i32 garray) | set h (int 2) (atomic_and h (int 0) (get h (int 1)))
oprobe aor       | (h : i32 garray) | set h (int 2) (atomic_or h (int 0) (get h (int 1)))
oprobe axor      | (h : i32 garray) | set h (int 2) (atomic_xor h (int 0) (get h (int 1)))
oprobe axchg     | (h : i32 garray) | set h (int 2) (atomic_xchg h (int 0) (get h (int 1)))
oprobe aaddf     | (g : f32 garray) | set g (int 1) (atomic_add g (int 0) (get g (int 2)))
oprobe bidx      | (h : i32 garray) | set h (block_id () * block_dim () + thread_id ()) (get h (int 0))
oprobe bidy      | (h : i32 garray) | set h (int 0) (block_id_y () * block_dim_y () + thread_id_y () + grid_dim_z ())
oprobe mixed     | (g : f32 garray) (h : i32 garray) | let t = block_id () * block_dim () + thread_id () in let w = get h (int 0) in set g (t / w) (to_f32 (t mod w) *. get g (t / w))
oprobe nest      | (h : i32 garray) | let a = ref (int 0) in loop (int 0) (int 4) (fun i -> loop (int 0) (int 4) (fun j -> a := !a + (i * j))); set h (int 0) !a
oprobe guard     | (h : i32 garray) | let t = block_id () * block_dim () + thread_id () in if t < get h (int 0) then set h t (t * int 3)
