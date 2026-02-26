(* BLAS level 1 sswap, x <-> y. One lane per element.
   (c) 2026 Zane Hambly. *)

open Kernel

let sswap (x : f32 garray) (y : f32 garray) (n : i32) =
  let i = block_id () * block_dim () + thread_id () in
  if i < n then begin
    let t = get x i in
    set x i (get y i);
    set y i t
  end
