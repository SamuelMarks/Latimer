(* BLAS level 3 strsm, the triangular solve, in place so X leaves in B. One
   lane per independent row or column of B walks the triangle a step at a
   time and folds each step's correction in index order, so the order is the
   same on every host. Side, uplo and transpose arrive as a stride pair and a
   direction rather than as flags, the way sgemm takes op().
   (c) 2026 Zane Hambly. *)

open Kernel

let strsm (a : f32 garray) (x : f32 garray) (alph : f32) (mt : i32)
          (nn : i32) (xrs : i32) (xcs : i32) (ars : i32) (acs : i32)
          (bse : i32) (stp : i32) (un : i32) (aof : i32) (xof : i32) =
  let t = block_id () * block_dim () + thread_id () in
  if t < mt then
    loop (int 0) nn (fun s ->
      let ss = bse + stp * s in
      let xi = xof + t * xrs + ss * xcs in
      let r = ref (alph *. get x xi) in
      loop (int 0) s (fun q ->
        let qq = bse + stp * q in
        r := !r -. get x (xof + t * xrs + qq * xcs)
                   *. get a (aof + qq * ars + ss * acs));
      let dv = ref (float 1.) in
      if un = int 0 then dv := get a (aof + ss * ars + ss * acs);
      set x xi (!r /. !dv))
