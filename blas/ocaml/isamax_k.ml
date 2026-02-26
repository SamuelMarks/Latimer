(* BLAS level 1 isamax, o[0] := the zero-based index of the first largest
   |x|. One lane scans in index order, so ties break the same on every host.
   (c) 2026 Zane Hambly. *)

open Kernel

let isamax (x : f32 garray) (o : i32 garray) (n : i32) =
  let i = block_id () * block_dim () + thread_id () in
  if i = int 0 then begin
    let bi = ref (int 0) in
    let bv = ref (float 0.) in
    loop (int 0) n (fun k ->
      let a = fabsf (get x k) in
      if a >. !bv then begin bv := a; bi := k end);
    set o (int 0) !bi
  end
