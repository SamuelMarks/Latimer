(* BLAS level 3 hgemm, C := alpha*op(A)*op(B) + beta*C over half-precision
   data. The subset has i32 and f32 and no half, so a halfword is taken apart
   and rebuilt in f32. eb is the exponent width, five for f16 and eight for
   bf16, and everything else about the layout follows from it. The dot product
   folds in index order exactly as sgemm folds it.
   (c) 2026 Zane Hambly. *)

open Kernel

let[@device] p2n (z : i32) =
  let q3 = z lsr int 6 in
  let q2 = (z lsr int 4) land int 3 in
  let q1 = (z lsr int 2) land int 3 in
  let q0 = z land int 3 in
  let s0 = to_f32 (int 1 lsl q3) *. float 0.25 in
  let b0 = (s0 *. s0) *. (s0 *. s0) in
  let s1 = b0 *. to_f32 (int 1 lsl q2) in
  let b1 = (s1 *. s1) *. (s1 *. s1) in
  let s2 = b1 *. to_f32 (int 1 lsl q1) in
  let a2 = s2 *. s2 in
  let h2 = a2 *. float 2. in
  (h2 *. h2) *. to_f32 (int 1 lsl q0)

let[@device] wide (h : i32) (eb : i32) =
  let mb = int 15 - eb in
  let em = (int 1 lsl eb) - int 1 in
  let mk = (int 1 lsl mb) - int 1 in
  let ex = (h lsr mb) land em in
  let mn = h land mk in
  let nz = (ex + em) lsr eb in
  let sq = mn + (nz lsl mb) in
  let ee = ex + (int 1 - nz) in
  let bi = (int 1 lsl (eb - int 1)) - int 1 in
  let sn = float 1. -. to_f32 ((h lsr int 15) land int 1) *. float 2. in
  let iy = (ex + int 1) lsr eb in
  let my = (mn + mk) lsr mb in
  let ad = to_f32 (iy * my) *. float 3.4028234663852886e38 in
  let v = (to_f32 sq /. to_f32 (int 1 lsl mb)) *. p2n ((ee - bi) + int 126) in
  let vb = v *. (float 1. +. to_f32 iy *. float 3.4028234663852886e38) in
  (vb -. ad *. ad) *. sn

let hgemm (a : i32 garray) (b : i32 garray) (c : i32 garray) (d : f32 garray)
          (alph : f32) (beta : f32) (m : i32) (n : i32) (k : i32)
          (ars : i32) (acs : i32) (brs : i32) (bcs : i32) (ldc : i32)
          (bz : i32) (eb : i32) (cw : i32) (aof : i32) (bof : i32)
          (cof : i32) =
  let i = block_id () * block_dim () + thread_id () in
  let j = block_id_y () in
  if i < m then
    if j < n then begin
      let s = ref (float 0.) in
      loop (int 0) k (fun l ->
        let pa = aof + i * ars + l * acs in
        let pb = bof + l * brs + j * bcs in
        let ha = (get a (pa asr int 1) lsr ((pa land int 1) * int 16))
                 land int 65535 in
        let hb = (get b (pb asr int 1) lsr ((pb land int 1) * int 16))
                 land int 65535 in
        s := !s +. wide ha eb *. wide hb eb);
      let o = cof + i + j * ldc in
      let p = ref (alph *. !s) in
      if bz = int 0 then
        if cw = int 1 then
          p := !p +. beta *. wide ((get c (o asr int 1)
                                    lsr ((o land int 1) * int 16))
                                   land int 65535) eb
        else p := !p +. beta *. get d o;
      if cw = int 1 then begin
        let bi = (int 1 lsl (eb - int 1)) - int 1 in
        let mb = int 15 - eb in
        let em = (int 1 lsl eb) - int 1 in
        let en = int 1 - bi in
        let av = fabsf !p in
        let sn = ref (int 0) in
        let hr = ref (int 0) in
        let kk = ref (int 0) in
        let sc = ref (float 1.) in
        if !p <. float 0. then sn := int 32768;
        if (float 1. /. !p) <. float 0. then sn := int 32768;
        if !p <=. !p then begin
          if av <. p2n (en + int 126) then begin
            let cc = p2n (((en - mb) + int 23) + int 126) in
            let r = (av +. cc) -. cc in
            let g1 = (mb - en) asr int 1 in
            let g2 = (mb - en) - g1 in
            hr := to_i32 ((r *. p2n (g1 + int 126)) *. p2n (g2 + int 126))
          end else begin
            loop (int 0) (int 16) (fun _ ->
              if av >=. !sc *. float 65536. then begin
                sc := !sc *. float 65536.;
                kk := !kk + int 16
              end);
            loop (int 0) (int 16) (fun _ ->
              if av <. !sc then
                if (!kk - int 16) >= en then begin
                  sc := !sc /. float 65536.;
                  kk := !kk - int 16
                end);
            loop (int 0) (int 17) (fun _ ->
              if av <. !sc then
                if (!kk - int 1) >= en then begin
                  sc := !sc /. float 2.;
                  kk := !kk - int 1
                end);
            loop (int 0) (int 17) (fun _ ->
              if av >=. !sc *. float 2. then begin
                sc := !sc *. float 2.;
                kk := !kk + int 1
              end);
            let cb = to_f32 (int 1 lsl (int 23 - mb)) in
            let r0 = ((av /. !sc) +. cb) -. cb in
            let q = ref (to_i32 (r0 *. to_f32 (int 1 lsl mb))) in
            if !q = (int 1 lsl (mb + int 1)) then begin
              q := int 1 lsl mb;
              kk := !kk + int 1
            end;
            if (!kk + bi) >= em then hr := em lsl mb
            else hr := ((!kk + bi) lsl mb) lor (!q - (int 1 lsl mb))
          end
        end else hr := (em lsl mb) lor (int 1 lsl (mb - int 1));
        let sh = (o land int 1) * int 16 in
        ignore (atomic_and c (o asr int 1)
                  ((int 0 - int 1) lxor (int 65535 lsl sh)));
        ignore (atomic_or c (o asr int 1) ((!hr lor !sn) lsl sh))
      end else set d o !p
    end
