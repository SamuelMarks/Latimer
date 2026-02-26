(* nvo5000.ml — the NVIDIA Annihilator 5000, the Extractor 3000 with a type
   checker in front of it.

   Probes are OCaml. ocamlc checks them against Booth's Kernel module, kcomp
   lowers the .cmt to BIR and Booth emits the PTX. After that it's the same
   road as nvx3000, mkcub then sdump. No disassembler, and it won't run while
   a CUDA toolkit binary is reachable.

   (c) 2026 Zane Hambly. *)

let die msg = prerr_endline ("nvo5000: " ^ msg); exit 1

let obj = "obj/nvo"

let find hay needle =
  let n = String.length needle and h = String.length hay in
  let rec go i =
    if i + n > h then raise Not_found
    else if String.sub hay i n = needle then i
    else go (i + 1)
  in
  go 0

let has hay needle = try ignore (find hay needle); true with Not_found -> false

let exe n =
  if Sys.os_type = "Win32"
  then "." ^ String.make 1 (Char.chr 92) ^ n ^ ".exe"
  else "./" ^ n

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

let log = obj ^ "/log"

let sh cmd = Sys.command (cmd ^ " > " ^ log ^ " 2>&1")

let gripe () =
  match readq log with
  | [] -> "no message"
  | l :: r ->
    let l = if String.trim l = "" then (match r with x :: _ -> x | [] -> l) else l in
    String.trim l

let rep hay needle now =
  let rec go s =
    match (try Some (find s needle) with Not_found -> None) with
    | None -> s
    | Some i ->
      go (String.sub s 0 i ^ now
          ^ String.sub s (i + String.length needle)
              (String.length s - i - String.length needle))
  in
  go hay

let toks s =
  List.filter (fun x -> x <> "")
    (String.split_on_char ' '
       (String.map (fun c -> if c = '\t' then ' ' else c) s))

type kit = { kcmp : string; kath : string; kern : string; occ : string }

let quo s = "\"" ^ s ^ "\""

let kitof root occ =
  { kcmp = root ^ "/src/ocaml/_build/default/kcomp.exe";
    kath = root ^ "/kath.exe";
    kern = root ^ "/src/ocaml/_build/default/.kernel.objs/byte";
    occ }

let kitok k =
  let want p what =
    if not (Sys.file_exists p) then
      die (what ^ " is not at " ^ p ^ ", build Booth first: "
           ^ "cd src/ocaml && dune build") in
  want k.kcmp "kcomp";
  want k.kath "kath";
  want (k.kern ^ "/kernel.cmi") "Booth's Kernel interface"

(* ---- The probe file ---- *)

type prb = { pnam : string; parg : string; pbod : string }

let bar l =
  let rec go acc cur i =
    if i >= String.length l then List.rev (String.trim cur :: acc)
    else if l.[i] = '|' then go (String.trim cur :: acc) "" (i + 1)
    else go acc (cur ^ String.make 1 l.[i]) (i + 1) in
  go [] "" 0

let rdprb path =
  let acc = ref [] in
  List.iter (fun l ->
    let l = match String.index_opt l '#' with
      | Some i -> String.sub l 0 i | None -> l in
    match toks l with
    | [] -> ()
    | "isa" :: _ | "format" :: _ | "source" :: _ -> ()
    | "oprobe" :: _ ->
      (match bar l with
       | h :: a :: b :: _ when b <> "" ->
         (match toks h with
          | _ :: n :: _ -> acc := { pnam = n; parg = a; pbod = b } :: !acc
          | _ -> die (path ^ ": an oprobe with no name"))
       | _ -> die (path ^ ": " ^ String.trim l ^ " wants name | args | body"))
    | x :: _ -> die (path ^ ": unexpected " ^ x)) (slurp path);
  List.rev !acc

let wrap p =
  "open Kernel\n\nlet " ^ p.pnam ^ " " ^ p.parg ^ " =\n  " ^ p.pbod ^ "\n"

type out = Ok | Types | Subset | Noptx | Nojit | Nosass

let onam = function
  | Ok -> "ok" | Types -> "types" | Subset -> "subset"
  | Noptx -> "noptx" | Nojit -> "nojit" | Nosass -> "nosass"

let vof = ref 2

let step k p =
  let s = obj ^ "/" ^ p.pnam in
  let src = if has p.pbod "$V" then rep p.pbod "$V" (string_of_int !vof)
            else p.pbod in
  spit (s ^ ".ml") (wrap { p with pbod = src });
  if sh (k.occ ^ " -bin-annot -I " ^ quo k.kern ^ " -c " ^ s ^ ".ml") <> 0
  then Types
  else if sh (quo k.kcmp ^ " " ^ s ^ ".cmt -o " ^ s ^ ".bir") <> 0 then Subset
  else if sh (quo k.kath ^ " --bir-in --nvidia-ptx " ^ s ^ ".bir -o "
              ^ s ^ ".ptx") <> 0 then Noptx
  else if sh (exe "mkcub" ^ " " ^ s ^ ".ptx " ^ s ^ ".cubin") <> 0 then Nojit
  else if sh (exe "sdump" ^ " -o " ^ s ^ ".cubin") <> 0 then Nosass
  else Ok

let ops cub =
  if sh (exe "sdump" ^ " -o " ^ cub) <> 0 then []
  else List.filter_map (fun l ->
         match toks l with
         | _ :: op :: mn :: _ -> Some (op, mn)
         | _ -> None) (readq log)

(* ---- Against the hand written one ---- *)

let dump tool cub =
  if sh (exe tool ^ " " ^ cub) <> 0 then None else Some (readq log)

let rows ls = match ls with _ :: r -> r | [] -> []

let twin p dir =
  let a = obj ^ "/" ^ p.pnam ^ ".cubin" and b = dir ^ "/" ^ p.pnam ^ ".cubin" in
  if not (Sys.file_exists b) then "none"
  else match dump "sdump" a, dump "sdump" b with
    | Some x, Some y when rows x = rows y -> "same"
    | Some _, Some _ -> "differs"
    | _ -> "unread"

(* ---- What it must refuse ---- *)

let bads = [
  ("wideg", "(g : f64 garray)", "set g (int 0) (get g (int 1))", Types);
  ("mixty", "(g : f32 garray)", "set g (int 0) (int 1)", Types);
  ("loopw", "(h : i32 garray)",
   "let r = ref (int 0) in while !r < int 3 do r := !r + int 1 done; " ^
   "set h (int 0) !r", Subset) ]

let negate k =
  let bad = ref 0 in
  List.iter (fun (n, a, b, e) ->
    let o = step k { pnam = n; parg = a; pbod = b } in
    if o <> e then incr bad;
    Printf.printf "%-8s wanted %-7s got %-7s %s\n" n (onam e) (onam o)
      (if o = e then gripe () else "NOT REFUSED THE WAY IT SHOULD BE")) bads;
  Printf.printf "nvo5000: %d of %d refusals landed where they should\n"
    (List.length bads - !bad) (List.length bads);
  if !bad > 0 then exit 1

let () =
  let path = ref "pythia/spec/oprobe.spec" and root = ref ""
  and occ = ref "ocamlc" and dir = ref "" and only = ref "" and adt = ref false in
  let neg = ref false in
  let rec arg = function
    | [] -> ()
    | "--booth" :: v :: r -> root := v; arg r
    | "--ocamlc" :: v :: r -> occ := v; arg r
    | "--twin" :: v :: r -> dir := v; arg r
    | "--only" :: v :: r -> only := v; arg r
    | "--audit" :: r -> adt := true; arg r
    | "--negate" :: r -> neg := true; arg r
    | "--spec" :: v :: r -> path := v; arg r
    | x :: _ -> die ("what is " ^ x) in
  arg (List.tl (Array.to_list Sys.argv));
  if !root = "" then die "pass --booth, or run make nvo BOOTH=";
  if not (Sys.file_exists obj) then die (obj ^ " is not there, mkdir it");
  if !adt then (Nvgard.audit "nvo5000"; exit 0);
  Nvgard.arm "nvo5000";
  if not (Sys.file_exists (exe "mkcub")) then die "make mkcub sdump first";
  let k = kitof !root !occ in
  kitok k;
  if !neg then (negate k; exit 0);
  let ps = rdprb !path in
  let ps = if !only = "" then ps
           else List.filter (fun p -> p.pnam = !only) ps in
  let tal = Hashtbl.create 8 in
  let jrn = Buffer.create 8192 in
  List.iter (fun p ->
    let o = step k p in
    let n = onam o in
    Hashtbl.replace tal n (1 + (try Hashtbl.find tal n with Not_found -> 0));
    match o with
    | Ok ->
      let ws = ops (obj ^ "/" ^ p.pnam ^ ".cubin") in
      let uk = List.filter (fun (_, m) -> m = "?") ws in
      let t = if !dir = "" then "" else " twin=" ^ twin p !dir in
      Printf.printf "%-10s ok      %2d instructions, %d unnamed%s\n%!"
        p.pnam (List.length ws) (List.length uk) t;
      List.iter (fun (op, _) ->
        Printf.printf "%-10s unnamed op %s\n" p.pnam op) uk;
      Buffer.add_string jrn
        (Printf.sprintf "%s ok %d %s%s\n" p.pnam (List.length ws)
           (String.concat "," (List.map fst ws))
           (if !dir = "" then "" else " " ^ twin p !dir))
    | _ ->
      Printf.printf "%-10s %-7s %s\n%!" p.pnam n (gripe ());
      Buffer.add_string jrn (Printf.sprintf "%s %s\n" p.pnam n)) ps;
  spit (obj ^ "/oprobe.jrnl") (Buffer.contents jrn);
  print_string "nvo5000:";
  List.iter (fun n ->
    match Hashtbl.find_opt tal n with
    | Some c -> Printf.printf " %s=%d" n c
    | None -> ())
    ["ok"; "types"; "subset"; "noptx"; "nojit"; "nosass"];
  Printf.printf " of %d\n" (List.length ps)
