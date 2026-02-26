(* BLAS level 3 sgemm, C := alpha*op(A)*op(B) + beta*C. One lane per output
   element folds the dot product in index order, so the summation order is the
   same on every host. op() arrives as a stride pair rather than a flag, and
   bz says beta is exactly zero, which is when C may not be read.
   (c) 2026 Zane Hambly. *)

open Kernel

let sgemm (a : f32 garray) (b : f32 garray) (c : f32 garray)
          (alph : f32) (beta : f32) (m : i32) (n : i32) (k : i32)
          (ars : i32) (acs : i32) (brs : i32) (bcs : i32) (ldc : i32)
          (bz : i32) =
  let i = block_id () * block_dim () + thread_id () in
  let j = block_id_y () in
  if i < m then
    if j < n then begin
      let s = ref (float 0.) in
      loop (int 0) k (fun l ->
        s := !s +. get a (i * ars + l * acs) *. get b (l * brs + j * bcs));
      let o = i + j * ldc in
      let p = alph *. !s in
      if bz = int 1 then set c o p else set c o (p +. beta *. get c o)
    end
