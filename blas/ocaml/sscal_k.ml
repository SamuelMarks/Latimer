(* BLAS level 1 sscal, x := a*x. One lane per element.
   (c) 2026 Zane Hambly. *)

open Kernel

let sscal (x : f32 garray) (a : f32) (n : i32) =
  let i = block_id () * block_dim () + thread_id () in
  if i < n then set x i (a *. get x i)
