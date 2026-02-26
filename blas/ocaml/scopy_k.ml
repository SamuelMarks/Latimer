(* BLAS level 1 scopy, y := x. One lane per element.
   (c) 2026 Zane Hambly. *)

open Kernel

let scopy (x : f32 garray) (y : f32 garray) (n : i32) =
  let i = block_id () * block_dim () + thread_id () in
  if i < n then set y i (get x i)
