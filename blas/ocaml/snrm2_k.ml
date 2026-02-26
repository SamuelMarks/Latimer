(* BLAS level 1 snrm2, o[0] := sqrt(x.x). Unscaled, so it holds only where
   the sum of squares neither overflows nor flushes; blas/README states the
   domain and the harness stays inside it.
   (c) 2026 Zane Hambly. *)

open Kernel

let snrm2 (x : f32 garray) (o : f32 garray) (n : i32) =
  let i = block_id () * block_dim () + thread_id () in
  if i = int 0 then begin
    let s = ref (float 0.) in
    loop (int 0) n (fun k -> let v = get x k in s := !s +. v *. v);
    set o (int 0) (sqrtf !s)
  end
