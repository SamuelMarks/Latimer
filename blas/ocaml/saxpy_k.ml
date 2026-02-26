(* BLAS level 1 saxpy, y := a*x + y. One lane per element.
   (c) 2026 Zane Hambly. *)

open Kernel

let saxpy (x : f32 garray) (y : f32 garray) (a : f32) (n : i32) =
  let i = block_id () * block_dim () + thread_id () in
  if i < n then set y i (a *. get x i +. get y i)
