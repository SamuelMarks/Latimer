(* BLAS level 1 srot, the plane rotation applied to x and y.
   (c) 2026 Zane Hambly. *)

open Kernel

let srot (x : f32 garray) (y : f32 garray) (c : f32) (s : f32) (n : i32) =
  let i = block_id () * block_dim () + thread_id () in
  if i < n then begin
    let xi = get x i in
    let yi = get y i in
    set x i (c *. xi +. s *. yi);
    set y i (c *. yi -. s *. xi)
  end
