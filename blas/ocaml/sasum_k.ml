(* BLAS level 1 sasum, o[0] := sum |x|. One lane folds in index order, so the
   summation order is the same on every host.
   (c) 2026 Zane Hambly. *)

open Kernel

let sasum (x : f32 garray) (o : f32 garray) (n : i32) =
  let i = block_id () * block_dim () + thread_id () in
  if i = int 0 then begin
    let s = ref (float 0.) in
    loop (int 0) n (fun k -> s := !s +. fabsf (get x k));
    set o (int 0) !s
  end
