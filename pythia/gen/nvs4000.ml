(* nvs4000.ml — the NVIDIA Sifter 4000, or the mega nvidia guzzler
   extraordinaire, depending on the day.

   Sweeps the twelve bit opcode field for instructions no source names. Each
   candidate word goes into a kernel for the driver's loader, and if the card
   is free it runs against a baseline with a nop in that slot to see which
   registers and memory moved.

   --body picks how the kernel gets built. scav lifts the driver's words from a
   hand written PTX template, ocaml from one in Booth's OCaml subset, and lat
   has Latimer emit the lot with no compiler at all. --xcheck runs all three
   and shows where they disagree.

   Nothing here reads a disassembler. Being a nerd who reads terms and
   conditions also pays off (sometimes)

   (c) 2026 Zane Hambly. *)

let die msg = prerr_endline ("nvs4000: " ^ msg); exit 1

let obj = "obj/sift"

let find hay needle =
  let n = String.length needle and h = String.length hay in
  let rec go i =
    if i + n > h then raise Not_found
    else if String.sub hay i n = needle then i
    else go (i + 1)
  in
  go 0

let has hay needle = try ignore (find hay needle); true with Not_found -> false

let after hay needle =
  let i = find hay needle + String.length needle in
  String.trim (String.sub hay i (String.length hay - i))

let exe n =
  if Sys.os_type = "Win32"
  then "." ^ String.make 1 (Char.chr 92) ^ n ^ ".exe"
  else "./" ^ n

let sh cmd = Sys.command (cmd ^ " 2> " ^ obj ^ "/err")

let slurp path =
  let ic = try open_in path with Sys_error _ -> die ("cannot read " ^ path) in
  let rec go acc =
    match input_line ic with
    | l -> go (l :: acc)
    | exception End_of_file -> close_in ic; List.rev acc
  in
  go []

let readq path = if Sys.file_exists path then slurp path else []

let spit path text =
  let oc = open_out_bin path in
  output_string oc text;
  close_out oc

let toks s = List.filter (fun x -> x <> "") (String.split_on_char ' ' s)

let hexof s = int_of_string ("0x" ^ s)

(* ---- The opcode space ---- *)

let bits s =
  match String.index_opt s ':' with
  | Some i -> (int_of_string (String.sub s 0 i),
               int_of_string (String.sub s (i + 1) (String.length s - i - 1)))
  | None -> let n = int_of_string s in (n, n)

let fmask s =
  let one acc p =
    if has p ".." then begin
      let i = find p ".." in
      let a = int_of_string (String.sub p 0 i)
      and b = int_of_string (String.sub p (i + 2) (String.length p - i - 2)) in
      let r = ref acc in
      for f = a to b do r := !r lor (1 lsl f) done;
      !r
    end else acc lor (1 lsl int_of_string p) in
  List.fold_left one 0 (String.split_on_char ',' s)

type spc = { fld : (string * (int * int)) list; used : (int, string) Hashtbl.t;
             ext : (string, int * int) Hashtbl.t; ophi : int; fmhi : int }

let readspec () =
  let f = ref [] and u = Hashtbl.create 512 and e = Hashtbl.create 256 in
  let ophi = ref (-1) and fmhi = ref (-1) and fmlo = ref (-1) in
  let kv pre x =
    match String.index_opt x '=' with
    | Some i ->
        let k = String.sub x 0 i
        and v = String.sub x (i + 1) (String.length x - i - 1) in
        (try Hashtbl.replace e (pre ^ "." ^ k) (bits v) with _ -> ())
    | None -> () in
  let line path l =
    let l = match String.index_opt l '#' with
      | Some i -> String.sub l 0 i | None -> l in
    match toks l with
    | "field" :: n :: r :: _ ->
        let (hi, lo) = bits r in
        f := (n, (hi, lo)) :: !f;
        if n = "op" then ophi := hi;
        if n = "form" then (fmhi := hi; fmlo := lo)
    | "slot" :: s :: r -> List.iter (kv ("slot." ^ s)) r
    | "insn" :: n :: r ->
        List.iter (kv n) r;
        let op = ref (-1) and fix = ref false and fm = ref 0 in
        let rec go = function
          | [] -> ()
          | x :: t when String.length x > 3 && String.sub x 0 3 = "op=" ->
              op := hexof (String.sub x 5 (String.length x - 5)); go t
          | "fixed" :: t -> fix := true; go t
          | "alu" :: s :: t -> fm := fmask s; go t
          | _ :: t -> go t in
        go r;
        if !op < 0 then die (path ^ ": " ^ n ^ " has no opcode");
        if !fix then Hashtbl.replace u !op n
        else
          for k = 1 to 7 do
            if (!fm lsr k) land 1 = 1 then
              Hashtbl.replace u (!op lor (k lsl !fmlo)) n
          done
    | _ -> () in
  List.iter (fun p -> List.iter (line p) (slurp p))
    ["spec/sass/sm70.spec"; "spec/sass/sm70p.spec"];
  if !ophi < 0 || !fmhi < 0 then die "sm70.spec names no op or form field";
  if !fmlo <> !ophi + 1 then die "form does not sit directly above op";
  { fld = !f; used = u; ext = e; ophi = !ophi; fmhi = !fmhi }

let fat sp n =
  try List.assoc n sp.fld with Not_found -> die ("sm70.spec has no field " ^ n)

let eat sp n =
  match Hashtbl.find_opt sp.ext n with
  | Some b -> b
  | None -> die ("sm70.spec has no " ^ n)

let wof lo hi =
  let h s a = hexof (String.sub s a 8) in
  [| h lo 8; h lo 0; h hi 8; h hi 0 |]

let wput w (hi, lo) v =
  for b = lo to hi do
    let x = (v lsr (b - lo)) land 1 in
    let i = b / 32 and s = b mod 32 in
    w.(i) <- ((w.(i) land (lnot (1 lsl s))) lor (x lsl s)) land 0xFFFFFFFF
  done

let wget w (hi, lo) =
  let r = ref 0 in
  for b = hi downto lo do
    let i = b / 32 and s = b mod 32 in
    r := (!r lsl 1) lor ((w.(i) lsr s) land 1)
  done;
  !r

let wlo w = Printf.sprintf "%08X%08X" w.(1) w.(0)
let whi w = Printf.sprintf "%08X%08X" w.(3) w.(2)

(* ---- The template ---- *)

let nseed = 50
let nfill = 90
let mark  = 3000

let tplptx () =
  let b = Buffer.create 8192 in
  let p s = Buffer.add_string b s; Buffer.add_char b '\n' in
  p ".version 8.0";
  p ".target sm_89";
  p ".address_size 64";
  p ".visible .entry sift (.param .u64 pa, .param .u64 pb)";
  p "{";
  p "\t.reg .u32 %r<80>;";
  p "\t.reg .u64 %rd<4>;";
  p "\tld.param.u64 %rd1, [pa];";
  p "\tld.param.u64 %rd2, [pb];";
  for i = 1 to nseed do
    p (Printf.sprintf "\tld.global.u32 %%r%d, [%%rd2+%d];" i (i * 4))
  done;
  p "\tbar.sync 0;";
  p "\tmov.u32 %r70, 305419896;";
  p "\tst.global.u32 [%rd1+3000], %r70;";
  for i = 1 to nseed do
    p (Printf.sprintf "\tst.global.u32 [%%rd1+%d], %%r%d;" (i * 4) i)
  done;
  for i = 1 to nfill do
    p (Printf.sprintf "\tst.global.u32 [%%rd1+%d], %%r%d;" (1024 + i * 4)
         ((i mod nseed) + 1))
  done;
  p "\tst.global.u64 [%rd1+0], %rd2;";
  p "\tret;";
  p "}";
  Buffer.contents b

let otplml () =
  let b = Buffer.create 4096 in
  let p s = Buffer.add_string b s; Buffer.add_char b '\n' in
  p "open Kernel";
  p "";
  p "let sift (o : i32 garray) (s : i32 garray) =";
  p (Printf.sprintf "  set o (int %d) (int %d);" (mark / 4) 0x12345678);
  p (Printf.sprintf "  set o (int %d) (get s (int 0));" (mark / 4 - 1));
  p (Printf.sprintf
       "  loop (int 0) (int %d) (fun i -> set o (i * int 7 + int 1) (i * int 3 + int 5))"
       nfill);
  Buffer.contents b

let jit () =
  if sh (exe "mkcub" ^ " " ^ obj ^ "/tpl.ptx " ^ obj ^ "/tpl.cubin > "
         ^ obj ^ "/log") <> 0
  then die "mkcub would not build the template"

let root = ref ""
let occ = ref "ocamlc"

let quo s = "\"" ^ s ^ "\""

let booth () =
  if !root = "" then die "pass --booth, or run make nvsift BOOTH=";
  let kc = !root ^ "/src/ocaml/_build/default/kcomp.exe"
  and ka = !root ^ "/kath.exe"
  and ki = !root ^ "/src/ocaml/_build/default/.kernel.objs/byte" in
  List.iter (fun (f, w) ->
    if not (Sys.file_exists f) then die (w ^ " is not at " ^ f))
    [(kc, "kcomp"); (ka, "kath"); (ki ^ "/kernel.cmi", "Booth's Kernel")];
  let s = obj ^ "/otpl" in
  spit (s ^ ".ml") (otplml ());
  if sh (!occ ^ " -bin-annot -I " ^ quo ki ^ " -c " ^ s ^ ".ml") <> 0
  then die "ocamlc would not take the OCaml template";
  if sh (quo kc ^ " " ^ s ^ ".cmt -o " ^ s ^ ".bir") <> 0
  then die "kcomp would not lower the OCaml template";
  if sh (quo ka ^ " --bir-in --nvidia-ptx " ^ s ^ ".bir -o " ^ obj ^ "/tpl.ptx")
     <> 0
  then die "Booth would not emit PTX for the OCaml template";
  jit ()

let mkcub () =
  spit (obj ^ "/tpl.ptx") (tplptx ());
  jit ()

type tpl = { code : int; slots : (int * int array * string) list }

let readtpl path =
  if sh (exe "sdump" ^ " " ^ path ^ " > " ^ obj ^ "/tpl.txt") <> 0
  then die ("sdump would not read " ^ path);
  let ls = slurp (obj ^ "/tpl.txt") in
  let hd = match ls with h :: _ -> h | [] -> die "empty template dump" in
  if not (has hd "start at 0x") then die "sdump did not name the code offset";
  let code = hexof (after hd "start at 0x") in
  let row l =
    match toks l with
    | a :: lo :: hi :: r when String.length lo = 16 && String.length hi = 16 ->
        Some (hexof a, wof lo hi, String.concat " " r)
    | _ -> None in
  { code; slots = List.filter_map row (List.tl ls) }

let pick t want =
  let rec go = function
    | [] -> None
    | (o, w, txt) :: r -> if want w txt then Some (o, w) else go r in
  go t.slots

let need t what tst =
  match pick t tst with
  | Some (_, w) -> Array.copy w
  | None -> die ("the template holds no " ^ what)

let offof t what tst =
  match pick t tst with
  | Some (o, _) -> o
  | None -> die ("the template holds no " ^ what)

let ismn txt m =
  match toks txt with x :: _ -> x = m | [] -> false

type shp = { pstk : int array; puldc : int array; pcb : int array;
             pimm : int array; pstg : int array; pnop : int array;
             pexit : int }

let shapes sp t =
  let soff = eat sp "stg.off" in
  { pstk  = need t "stack prologue" (fun _ s -> has s "c[0][0x28]");
    puldc = need t "uldc" (fun _ s -> ismn s "uldc");
    pcb   = need t "constant bank read" (fun _ s -> has s "c[0][0x160]");
    pimm  = need t "immediate move" (fun _ s -> has s "#0x12345678");
    pstg  = need t "store of one word"
              (fun w s -> ismn s "stg" && wget w soff = mark);
    pnop  = need t "nop" (fun _ s -> ismn s "nop");
    pexit = offof t "exit" (fun _ s -> ismn s "exit") }

let sched sp w wt =
  wput w (fat sp "delay") 15;
  wput w (fat sp "yld") 0;
  wput w (fat sp "wrb") 7;
  wput w (fat sp "rdb") 7;
  wput w (fat sp "wtm") wt;
  wput w (fat sp "reuse") 0;
  wput w (fat sp "pred") 7;
  wput w (fat sp "pnot") 0

let seedv i = 0x5EED0000 lor i

let body sp sh cand =
  let dst = eat sp "mov.dst" and cbo = eat sp "slot.b.cbo"
  and imm = eat sp "slot.b.imm" in
  let ra = eat sp "stg.ra" and rb = eat sp "stg.rb" and off = eat sp "stg.off" in
  let out = ref [] in
  let put w = out := w :: !out in
  let cb d o = let w = Array.copy sh.pcb in
               wput w dst d; wput w cbo o; sched sp w 0; w in
  let mi d v = let w = Array.copy sh.pimm in
               wput w dst d; wput w imm v; sched sp w 0; w in
  let st r o wt = let w = Array.copy sh.pstg in
                  wput w ra 2; wput w rb r; wput w off o; sched sp w wt; w in
  let nop () = let w = Array.copy sh.pnop in sched sp w 0; w in
  put (Array.copy sh.pstk);
  put (Array.copy sh.puldc);
  put (cb 2 0x160); put (cb 3 0x164);
  put (cb 4 0x168); put (cb 5 0x16c);
  put (mi 0 (seedv 0));
  for i = 6 to 55 do put (mi i (seedv i)) done;
  put (nop ()); put (nop ());
  let at = List.length !out in
  put cand;
  for _ = 1 to 6 do put (nop ()) done;
  for i = 0 to 55 do put (st i (i * 4) (if i = 0 then 0x3f else 0)) done;
  if List.length !out * 16 > sh.pexit then die "the body outgrew the template";
  while List.length !out * 16 < sh.pexit do put (nop ()) done;
  (List.rev !out, at)

let fill = ref 0

let modb sp =
  let (chi, _) = eat sp "slot.c.reg" in
  (chi + 8, chi + 1)

let cand sp key =
  let w = Array.copy [| 0; 0; 0; 0 |] in
  wput w (fat sp "op") (key land ((1 lsl (sp.ophi + 1)) - 1));
  wput w (fat sp "form") (key lsr (sp.ophi + 1));
  wput w (eat sp "slot.a.reg") 6;
  wput w (eat sp "slot.b.reg") 7;
  wput w (eat sp "slot.c.reg") 8;
  wput w (eat sp "mov.dst") 48;
  wput w (modb sp) !fill;
  sched sp w 0;
  w

let base sp sh =
  let (ws, at) = body sp sh (let w = Array.copy sh.pnop in sched sp w 0; w) in
  (ws, at)

let write sp t sh dst =
  let (ws, at) = base sp sh in
  let ic = open_in_bin (obj ^ "/tpl.cubin") in
  let n = in_channel_length ic in
  let b = Bytes.create n in
  really_input ic b 0 n;
  close_in ic;
  List.iteri (fun i w ->
    let o = t.code + i * 16 in
    for k = 0 to 3 do
      for j = 0 to 3 do
        Bytes.set b (o + k * 4 + j)
          (Char.chr ((w.(k) lsr (j * 8)) land 0xFF))
      done
    done) ws;
  let oc = open_out_bin dst in
  output_bytes oc b;
  close_out oc;
  t.code + at * 16

(* ---- Three ways to build the body ---- *)

type bse = { bfil : string; bslt : int; bnop : int array }

let rdw path off =
  let ic = open_in_bin path in
  seek_in ic off;
  let b = Bytes.create 16 in
  really_input ic b 0 16;
  close_in ic;
  Array.init 4 (fun k ->
    let g j = Char.code (Bytes.get b (k * 4 + j)) in
    g 0 lor (g 1 lsl 8) lor (g 2 lsl 16) lor (g 3 lsl 24))

let codof path =
  if sh (exe "sdump" ^ " " ^ path ^ " > " ^ obj ^ "/hd.txt") <> 0
  then die ("sdump would not read " ^ path);
  match readq (obj ^ "/hd.txt") with
  | h :: _ when has h "start at 0x" -> hexof (after h "start at 0x")
  | _ -> die (path ^ ": sdump did not name the code offset")

let lift sp dst =
  let t = readtpl (obj ^ "/tpl.cubin") in
  let sp' = shapes sp t in
  let at = write sp t sp' dst in
  { bfil = dst; bslt = at; bnop = rdw dst at }

let latb dst =
  if sh (exe "nvpack" ^ " -sift " ^ dst ^ " > " ^ obj ^ "/np.txt") <> 0
  then die "nvpack would not emit the sifter body";
  let ix = List.fold_left (fun a l ->
    if has l "slot at " then
      match toks (after l "slot at ") with
      | n :: _ ->
        let d = ref 0 in
        String.iter (fun c ->
          if c >= '0' && c <= '9' then d := !d * 10 + (Char.code c - 48)) n;
        !d
      | [] -> a
    else a) (-1) (readq (obj ^ "/np.txt")) in
  if ix < 0 then die "nvpack did not name the slot";
  let at = codof dst + ix * 16 in
  { bfil = dst; bslt = at; bnop = rdw dst at }

let mkbse sp how dst =
  match how with
  | "scav"  -> mkcub (); lift sp dst
  | "ocaml" -> booth (); lift sp dst
  | "lat"   -> latb dst
  | x       -> die ("--body takes scav, ocaml or lat, not " ^ x)

let nopof sp b =
  wget b.bnop (fat sp "op")
  lor (wget b.bnop (fat sp "form") lsl (sp.ophi + 1))

let jpath p = obj ^ "/" ^ p ^ ".jrnl"

let torn f =
  if not (Sys.file_exists f) then false
  else begin
    let ic = open_in_bin f in
    let n = in_channel_length ic in
    let r = if n = 0 then false
            else (seek_in ic (n - 1); input_char ic <> '\n') in
    close_in ic;
    r
  end

let whole p =
  let ls = readq (jpath p) in
  if torn (jpath p) && ls <> [] then List.filteri (fun i _ ->
    i < List.length ls - 1) ls
  else ls

let done_of p =
  let h = Hashtbl.create 4096 in
  List.iter (fun l ->
    match toks l with
    | k :: _ :: _ ->
        (match int_of_string_opt ("0x" ^ k) with
         | Some n -> Hashtbl.replace h n l
         | None -> ())
    | _ -> ())
    (whole p);
  h

let note p line =
  let f = jpath p in
  let nl = torn f in
  let oc = open_out_gen [Open_append; Open_creat; Open_binary] 0o644 f in
  if nl then output_char oc '\n';
  output_string oc (line ^ "\n");
  close_out oc

(* ---- Pass one ---- *)

let batch = 256

let jtag p = if !fill = 0 then p else Printf.sprintf "%s-fill%02X" p !fill

let pass1 sp b keys =
  let seen = done_of (jtag "pass1") in
  let todo = List.filter (fun k -> not (Hashtbl.mem seen k)) keys in
  Printf.printf "pass1: %d to put to the loader, %d already journalled\n%!"
    (List.length todo) (Hashtbl.length seen);
  let rec chunk l =
    if l = [] then () else begin
      let rec take n xs = if n = 0 then ([], xs) else
        match xs with [] -> ([], []) | y :: r ->
          let (a, b) = take (n - 1) r in (y :: a, b) in
      let (now, rest) = take batch l in
      let bf = Buffer.create 8192 in
      List.iter (fun k ->
        let w = cand sp k in
        Buffer.add_string bf
          (Printf.sprintf "%03X %X %s %s\n" k b.bslt (wlo w) (whi w))) now;
      spit (obj ^ "/b.txt") (Buffer.contents bf);
      let rc = sh (exe "nvload" ^ " " ^ b.bfil ^ " " ^ obj
                   ^ "/b.txt sift > " ^ obj ^ "/b.out") in
      let got = Hashtbl.create batch in
      List.iter (fun l ->
        match toks l with
        | k :: r -> Hashtbl.replace got (hexof k) (String.concat " " r)
        | [] -> ()) (readq (obj ^ "/b.out"));
      List.iter (fun k ->
        let nm = try " " ^ Hashtbl.find sp.used k with Not_found -> "" in
        match Hashtbl.find_opt got k with
        | Some "0 0 0" -> note (jtag "pass1") (Printf.sprintf "%03X accept%s" k nm)
        | Some r -> note (jtag "pass1") (Printf.sprintf "%03X reject %s%s" k r nm)
        | None -> note (jtag "pass1") (Printf.sprintf "%03X lost rc=%d%s" k rc nm)) now;
      Printf.printf "pass1: %03X done\n%!" (List.hd now);
      chunk rest
    end in
  chunk todo

(* ---- Pass two ---- *)

let ms = ref 20000

let dump path =
  let ic = try open_in_bin path with Sys_error _ -> die ("no dump " ^ path) in
  let n = in_channel_length ic in
  let b = Bytes.create n in
  really_input ic b 0 n;
  close_in ic;
  b

let w32 b i =
  Char.code (Bytes.get b i)
  lor (Char.code (Bytes.get b (i + 1)) lsl 8)
  lor (Char.code (Bytes.get b (i + 2)) lsl 16)
  lor (Char.code (Bytes.get b (i + 3)) lsl 24)

let diff a b =
  let n = min (Bytes.length a) (Bytes.length b) in
  let regs = ref [] and mem = ref 0 in
  let i = ref 0 in
  while !i + 4 <= n do
    if w32 a !i <> w32 b !i then begin
      if !i < 56 * 4 then regs := (!i / 4) :: !regs else incr mem
    end;
    i := !i + 4
  done;
  (List.rev !regs, !mem)

let seeded i = i = 0 || (i >= 6 && i <= 55)

let selfok b =
  let ok = ref true in
  for i = 0 to 55 do
    if seeded i && w32 b (i * 4) <> seedv i then ok := false
  done;
  !ok

let mkfake path n f =
  let b = Bytes.make n '\000' in
  let i = ref 0 in
  while !i + 4 <= n do
    let v = f (!i / 4) in
    for j = 0 to 3 do
      Bytes.set b (!i + j) (Char.chr ((v lsr (j * 8)) land 0xFF))
    done;
    i := !i + 4
  done;
  let oc = open_out_bin path in
  output_bytes oc b;
  close_out oc

let selftest () =
  let d = obj ^ "/t" in
  if not (Sys.file_exists d) then Sys.mkdir d 0o755;
  let good i = if seeded i then seedv i else 0x11111111 in
  let ok = ref true in
  let say n c =
    if not c then ok := false;
    Printf.printf "  %-38s %s
" n (if c then "yes" else "NO") in
  mkfake (d ^ "/a.bin") 4096 good;
  mkfake (d ^ "/b.bin") 4096 good;
  mkfake (d ^ "/c.bin") 4096 (fun i -> if i = 48 then 0xDEAD else good i);
  mkfake (d ^ "/e.bin") 4096 (fun i -> if i = 600 then 0xDEAD else good i);
  mkfake (d ^ "/f.bin") 4096 (fun i -> if i = 30 then 0 else good i);
  mkfake (d ^ "/g.bin") 4096 (fun i -> if i = 9 || i = 55 || i = 700 then 0
                                       else good i);
  let a = dump (d ^ "/a.bin") in
  say "a baseline reads its seeds back" (selfok a);
  say "a torn baseline is caught" (not (selfok (dump (d ^ "/f.bin"))));
  say "two equal dumps are quiet" (diff a (dump (d ^ "/b.bin")) = ([], 0));
  say "a changed register is named" (diff a (dump (d ^ "/c.bin")) = ([48], 0));
  say "a changed word of memory is counted"
    (diff a (dump (d ^ "/e.bin")) = ([], 1));
  say "both at once, in register order"
    (diff a (dump (d ^ "/g.bin")) = ([9; 55], 1));
  Printf.printf "selftest: %s
%!"
    (if !ok then "the recovery holds" else "something failed");
  if not !ok then exit 1

let dumpof tag = Printf.sprintf "%s/%s.bin" obj tag

let cmdw b w tag =
  Printf.sprintf "%s %s sift %X %s %s %s %d"
    (exe "nvfire") b.bfil b.bslt (wlo w) (whi w) (dumpof tag) !ms

let cmdof sp b key tag = cmdw b (cand sp key) tag

let firew b w tag =
  let op = dumpof tag in
  (try Sys.remove op with Sys_error _ -> ());
  (try Sys.remove (op ^ ".res") with Sys_error _ -> ());
  let rc = sh (cmdw b w tag ^ " > " ^ obj ^ "/f.out") in
  let st = match readq (op ^ ".res") with
    | l :: _ -> (match toks l with
                 | a :: b :: _ -> a ^ " " ^ b
                 | a :: _ -> a
                 | [] -> "lost")
    | [] -> "lost" in
  (rc, st, op)

let fire sp b key tag = firew b (cand sp key) tag

let dryrun sp b keys =
  Printf.printf "pass2 dry: %d survivors, nothing launched\n" (List.length keys);
  Printf.printf "  baseline  %s\n" (cmdof sp b (nopof sp b) "base");
  List.iteri (fun i k ->
    if i < 3 then Printf.printf "  %03X       %s\n" k (cmdof sp b k "c"))
    keys;
  Printf.printf "  it would append to %s\n%!" (jpath (jtag "pass2"))

let pass2 sp b keys =
  Printf.printf "pass2: baseline first\n%!";
  let bk = nopof sp b in
  let (_, bst, bp) = fire sp b bk "base" in
  if bst <> "ran 0" then die ("the baseline would not run, it said " ^ bst);
  let bl = dump bp in
  if not (selfok bl) then
    die "the baseline ran but the seeds did not reach memory, the body is wrong";
  Printf.printf "pass2: baseline ran and all fifty seeds came back\n%!";
  let seen = done_of (jtag "pass2") in
  let todo = List.filter (fun k -> not (Hashtbl.mem seen k)) keys in
  Printf.printf "pass2: %d to launch, %d already journalled\n%!"
    (List.length todo) (Hashtbl.length seen);
  List.iter (fun k ->
    let nm = try " " ^ Hashtbl.find sp.used k with Not_found -> "" in
    let (rc, st, op) = fire sp b k "c" in
    let line =
      match st with
      | "hung 0" -> Printf.sprintf "%03X hung%s" k nm
      | "ran 0" ->
          if not (Sys.file_exists op) then Printf.sprintf "%03X lost nodump%s" k nm
          else begin
            let d = dump op in
            let (regs, mem) = diff bl d in
            if regs = [] && mem = 0 then Printf.sprintf "%03X quiet%s" k nm
            else Printf.sprintf "%03X wrote regs=%s mem=%d%s" k
                   (if regs = [] then "-"
                    else String.concat "," (List.map (Printf.sprintf "R%d") regs))
                   mem nm
          end
      | "lost" -> Printf.sprintf "%03X lost rc=%d%s" k rc nm
      | s -> Printf.sprintf "%03X %s%s" k (String.concat "_" (toks s)) nm in
    note (jtag "pass2") line;
    print_string (line ^ "\n");
    flush stdout) todo

(* ---- Checking the named ones ---- *)

let hows = ["scav"; "ocaml"; "lat"]

let bnam h = obj ^ "/base-" ^ h ^ ".cubin"

let vset () =
  if sh (exe "nvpack" ^ " -vset > " ^ obj ^ "/vset.txt") <> 0
  then die "nvpack would not print the validation set";
  List.filter_map (fun l ->
    match toks l with
    | n :: lo :: hi :: e :: _ -> Some (n, wof lo hi, e)
    | _ -> None) (readq (obj ^ "/vset.txt"))

let patch b w dst =
  let ic = open_in_bin b.bfil in
  let n = in_channel_length ic in
  let by = Bytes.create n in
  really_input ic by 0 n;
  close_in ic;
  for k = 0 to 3 do
    for j = 0 to 3 do
      Bytes.set by (b.bslt + k * 4 + j)
        (Char.chr ((w.(k) lsr (j * 8)) land 0xFF))
    done
  done;
  let oc = open_out_bin dst in
  output_bytes oc by;
  close_out oc

let mnem b w =
  let f = obj ^ "/v.cubin" in
  patch b w f;
  if sh (exe "sdump" ^ " -o " ^ f ^ " > " ^ obj ^ "/v.txt") <> 0 then "unread"
  else
    let at = (b.bslt - codof b.bfil) / 16 in
    let ls = readq (obj ^ "/v.txt") in
    match List.nth_opt ls at with
    | Some l -> (match toks l with _ :: _ :: m :: _ -> m | _ -> "unread")
    | None -> "short"

let vwant e =
  match String.index_opt e '=' with
  | None -> ("quiet", 0, 0)
  | Some i ->
    let k = String.sub e 0 i
    and v = hexof (String.sub e (i + 1) (String.length e - i - 1)) in
    if k = "R48" then ("reg", 48, v)
    else ("mem", hexof (String.sub k 1 (String.length k - 1)), v)

let vsaw bl d e =
  let (regs, mem) = diff bl d in
  match vwant e with
  | ("quiet", _, _) ->
    if regs = [] && mem = 0 then "quiet" else
      Printf.sprintf "wrote regs=%s mem=%d"
        (String.concat "," (List.map (Printf.sprintf "R%d") regs)) mem
  | ("reg", r, v) ->
    if regs = [r] && mem = 0 && w32 d (r * 4) = v then e
    else Printf.sprintf "regs=%s mem=%d R%d=%08X"
           (String.concat "," (List.map (Printf.sprintf "R%d") regs)) mem r
           (w32 d (r * 4))
  | (_, o, v) ->
    if regs = [] && w32 d o = v then e
    else Printf.sprintf "regs=%s mem=%d M%X=%08X"
           (String.concat "," (List.map (Printf.sprintf "R%d") regs)) mem o
           (w32 d o)

let vld1 sp b gate =
  let cs = vset () in
  let bl =
    if gate <> "fire" then Bytes.empty
    else begin
      let (_, st, bp) = firew b (Array.copy b.bnop) "vbase" in
      if st <> "ran 0" then die ("the baseline said " ^ st);
      let d = dump bp in
      if not (selfok d) then die "the baseline lost its seeds";
      d
    end in
  List.map (fun (n, w, e) ->
    let m = mnem b w in
    if gate <> "fire" then (n, m, e, "notrun", false)
    else
      let (rc, st, op) = firew b w "vc" in
      let got = match st with
        | "ran 0" when Sys.file_exists op -> vsaw bl (dump op) e
        | "hung 0" -> "hung"
        | "lost" -> Printf.sprintf "lost rc=%d" rc
        | x -> String.concat "_" (toks x) in
      (n, m, e, got, got = e)) cs

let valid sp keys gate =
  ignore keys;
  let bs = List.map (fun h -> (h, mkbse sp h (bnam h))) hows in
  List.iter (fun (h, b) ->
    Printf.printf "nvs4000: %s harness against the named set\n" h;
    let rs = vld1 sp b gate in
    let ok = ref 0 and no = ref 0 in
    List.iter (fun (n, m, e, got, good) ->
      if gate = "fire" then (if good then incr ok else incr no);
      Printf.printf "  %-8s decodes %-7s spec says %-16s saw %s %s\n"
        n m e got
        (if gate <> "fire" then "" else if good then "" else "MISMATCH")) rs;
    if gate = "fire" then
      Printf.printf "nvs4000: %s %d matched, %d did not\n%!" h !ok !no
    else
      Printf.printf "nvs4000: %s decoded %d words, nothing launched\n%!"
        h (List.length rs)) bs

(* ---- All three at once ---- *)

let opsof path =
  if sh (exe "sdump" ^ " -o " ^ path ^ " > " ^ obj ^ "/x.txt") <> 0 then []
  else List.filter_map (fun l ->
         match toks l with
         | _ :: o :: r -> Some (o, String.concat " " r)
         | _ -> None) (readq (obj ^ "/x.txt"))

let tally ws =
  let h = Hashtbl.create 64 in
  List.iter (fun (_, m) ->
    Hashtbl.replace h m (1 + (try Hashtbl.find h m with Not_found -> 0))) ws;
  List.sort compare (Hashtbl.fold (fun k v a -> (k, v) :: a) h [])

let shape b =
  let ws = opsof b.bfil in
  let at = (b.bslt - codof b.bfil) / 16 in
  (List.length ws, at, tally ws)

let ldone sp b keys =
  let bf = Buffer.create 8192 in
  List.iter (fun k ->
    let w = cand sp k in
    Buffer.add_string bf
      (Printf.sprintf "%03X %X %s %s\n" k b.bslt (wlo w) (whi w))) keys;
  spit (obj ^ "/x.txt") (Buffer.contents bf);
  let rc = sh (exe "nvload" ^ " " ^ b.bfil ^ " " ^ obj ^ "/x.txt sift > "
               ^ obj ^ "/x.out") in
  let h = Hashtbl.create 64 in
  List.iter (fun l ->
    match toks l with
    | k :: r ->
      let v = String.concat " " r in
      Hashtbl.replace h (hexof k)
        (if v = "0 0 0" then "accept" else "reject " ^ v)
    | [] -> ()) (readq (obj ^ "/x.out"));
  List.iter (fun k ->
    if not (Hashtbl.mem h k) then
      Hashtbl.replace h k (Printf.sprintf "lost rc=%d" rc)) keys;
  h

let frone sp b keys =
  let bk = nopof sp b in
  let (_, bst, bp) = fire sp b bk "xbase" in
  if bst <> "ran 0" then die ("the " ^ b.bfil ^ " baseline said " ^ bst);
  let bl = dump bp in
  if not (selfok bl) then die (b.bfil ^ ": the seeds did not reach memory");
  let h = Hashtbl.create 64 in
  List.iter (fun k ->
    let (rc, st, op) = fire sp b k "xc" in
    let v = match st with
      | "ran 0" when Sys.file_exists op ->
        let (regs, mem) = diff bl (dump op) in
        if regs = [] && mem = 0 then "quiet"
        else Printf.sprintf "wrote regs=%s mem=%d"
               (if regs = [] then "-"
                else String.concat "," (List.map (Printf.sprintf "R%d") regs))
               mem
      | "hung 0" -> "hung"
      | "lost" -> Printf.sprintf "lost rc=%d" rc
      | x -> String.concat "_" (toks x) in
    Hashtbl.replace h k v) keys;
  h

let xchk sp keys gate =
  let bs = List.map (fun h -> (h, mkbse sp h (bnam h))) hows in
  print_endline "nvs4000: bodies";
  List.iter (fun (h, b) ->
    let (n, at, t) = shape b in
    Printf.printf "  %-6s %3d instructions, slot at %d, %s\n" h n at
      (String.concat " "
         (List.map (fun (m, c) -> Printf.sprintf "%s=%d" m c) t))) bs;
  let res = List.map (fun (h, b) ->
    (h, if gate = "fire" then frone sp b keys else ldone sp b keys)) bs in
  Printf.printf "nvs4000: %s gate, %d candidates through %d harnesses\n"
    gate (List.length keys) (List.length hows);
  let agree = ref 0 and split = ref 0 in
  List.iter (fun k ->
    let vs = List.map (fun (h, r) ->
      (h, try Hashtbl.find r k with Not_found -> "missing")) res in
    let one = List.map snd vs in
    let same = List.for_all (fun x -> x = List.hd one) one in
    if same then incr agree else incr split;
    let nm = try " " ^ Hashtbl.find sp.used k with Not_found -> "" in
    Printf.printf "  %03X%-10s %s  %s\n" k nm
      (if same then "agree   " else "DISAGREE")
      (String.concat " | " (List.map (fun (h, v) -> h ^ "=" ^ v) vs))) keys;
  Printf.printf "nvs4000: %d agree, %d disagree\n%!" !agree !split

let () =
  let sp = readspec () in
  let nop12 = 1 lsl (sp.fmhi + 1) in
  let all = ref false and two = ref false and fresh = ref false in
  let test = ref false and dry = ref false in
  let how = ref "scav" and xck = ref false and adt = ref false in
  let vld = ref false in
  let gate = ref "load" and want = ref [] in
  let lo = ref 0 and hi = ref (nop12 - 1) in
  let rec arg = function
    | [] -> ()
    | "--body" :: v :: r -> how := v; arg r
    | "--booth" :: v :: r -> root := v; arg r
    | "--ocamlc" :: v :: r -> occ := v; arg r
    | "--xcheck" :: r -> xck := true; arg r
    | "--valid" :: r -> vld := true; arg r
    | "--gate" :: v :: r -> gate := v; arg r
    | "--key" :: v :: r -> want := hexof v :: !want; arg r
    | "--audit" :: r -> adt := true; arg r
    | "--all" :: r -> all := true; arg r
    | "--pass2" :: r -> two := true; arg r
    | "--fresh" :: r -> fresh := true; arg r
    | "--selftest" :: r -> test := true; arg r
    | "--dry" :: r -> dry := true; arg r
    | "--from" :: v :: r -> lo := int_of_string ("0x" ^ v); arg r
    | "--to" :: v :: r -> hi := int_of_string ("0x" ^ v); arg r
    | "--ms" :: v :: r -> ms := int_of_string v; arg r
    | "--fill" :: v :: r -> fill := hexof v; arg r
    | x :: _ -> die ("what is " ^ x) in
  arg (List.tl (Array.to_list Sys.argv));
  if not (Sys.file_exists obj) then Sys.mkdir obj 0o755;
  if !adt then (Nvgard.audit "nvs4000"; exit 0);
  Nvgard.arm "nvs4000";
  if !test then (selftest (); exit 0);
  if !fresh then
    List.iter (fun p -> try Sys.remove (jpath p) with Sys_error _ -> ())
      [jtag "pass1"; jtag "pass2"];
  Printf.printf "nvs4000: op is %d bits wide, so the space is %d\n"
    (sp.fmhi + 1) nop12;
  Printf.printf "nvs4000: %d of them are named, %d are not\n%!"
    (Hashtbl.length sp.used) (nop12 - Hashtbl.length sp.used);
  let keys = ref [] in
  for k = !hi downto !lo do
    if !all || not (Hashtbl.mem sp.used k) then keys := k :: !keys
  done;
  if !want <> [] then keys := List.rev !want;
  if !vld then begin
    if !gate = "fire" && not !all then
      die "the fire gate launches a kernel, say --all as well to mean it";
    valid sp !keys !gate;
    exit 0
  end;
  if !xck then begin
    if !gate = "fire" && not !all then
      die "the fire gate launches a kernel, say --all as well to mean it";
    xchk sp !keys !gate;
    exit 0
  end;
  let b = mkbse sp !how (obj ^ "/base.cubin") in
  Printf.printf "nvs4000: %s body, slot at 0x%X\n%!" !how b.bslt;
  if !two then begin
    let ok = Hashtbl.create 4096 in
    let js = match whole (jtag "pass1") with
      | [] ->
          let f = whole "pass1" in
          if f <> [] && !fill <> 0 then
            Printf.printf
              "pass2: no pass1 at this fill, taking the zero fill accept map\n";
          f
      | l -> l in
    if js = [] then die "pass2 wants pass1's journal and there is not one";
    List.iter (fun l ->
      match toks l with
      | k :: "accept" :: _ -> Hashtbl.replace ok (hexof k) true
      | _ -> ()) js;
    let live = List.filter (Hashtbl.mem ok) !keys in
    if !dry then dryrun sp b live else pass2 sp b live
  end else pass1 sp b !keys
