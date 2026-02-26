(* nvx3000.ml — the NVIDIA Extractor 3000, the first part of the Nvidia mega
   guzzler.

   Writes a PTX kernel per probe, JITs it through pythia/tools/mkcub and reads
   it back with pythia/tools/sdump. If the probe has a $V hole it flips one bit
   at a time to see which bits of the word move. NVIDIA don't document any of
   this and nothing here reads a disassembler, so it just asks the card.

   (c) 2026 Zane Hambly. *)

let die msg = prerr_endline ("nvx3000: " ^ msg); exit 1

let obj = "obj/nvx"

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

let spit path text =
  let oc = open_out_bin path in
  output_string oc text;
  close_out oc

(* ---- One kernel around one instruction ---- *)

let starts s p = String.length s >= String.length p
                 && String.sub s 0 (String.length p) = p

let store reg =
  if starts reg "%fd" then "st.global.f64"
  else if starts reg "%f" then "st.global.f32"
  else if starts reg "%rd" then "st.global.u64"
  else if starts reg "%p" then "st.global.u32"
  else "st.global.u32"

let ver = ref "8.0"

let kernel body res =
  let tail =
    if starts res "%p"
    then ["\tselp.u32 %r7, 1, 0, " ^ res ^ ";";
          "\tst.global.u32 [%rd1], %r7;"]
    else ["\t" ^ store res ^ " [%rd1], " ^ res ^ ";"] in
  String.concat "\n" ([
    ".version " ^ !ver; ".target sm_89"; ".address_size 64";
    ".entry probe (.param .u64 po)"; "{";
    "\t.reg .pred %p<4>;";
    "\t.reg .u32 %r<8>;";
    "\t.reg .u64 %rd<8>;";
    "\t.reg .f32 %f<8>;";
    "\t.reg .f64 %fd<8>;";
    "\tld.param.u64 %rd1, [po];";
    "\tld.global.u32 %r1, [%rd1];";
    "\tld.global.u32 %r2, [%rd1+4];";
    "\tld.global.f32 %f1, [%rd1+8];";
    "\tld.global.f32 %f2, [%rd1+12];";
    "\tld.global.f64 %fd1, [%rd1+16];";
    "\tld.global.f64 %fd2, [%rd1+24];";
    "\tld.global.u64 %rd2, [%rd1+32];";
    "\tld.global.u64 %rd3, [%rd1+40];";
    "\t" ^ body ] @ tail @ ["\tret;"; "}"; ""])

let build name body res =
  let p = obj ^ "/" ^ name in
  spit (p ^ ".ptx") (kernel body res);
  if sh (exe "mkcub" ^ " " ^ p ^ ".ptx " ^ p ^ ".cubin > " ^ obj ^ "/log") <> 0
  then None else Some (p ^ ".cubin")

let words cub =
  if sh (exe "sdump" ^ " -o " ^ cub ^ " > " ^ obj ^ "/ops.txt") <> 0 then []
  else
    List.filter_map (fun l ->
      match String.split_on_char ' ' l with
      | _ :: op :: rest -> Some (op, String.concat " " rest)
      | _ -> None) (slurp (obj ^ "/ops.txt"))

let spans a b =
  if sh (exe "sdump" ^ " -d " ^ a ^ " " ^ b ^ " > " ^ obj ^ "/dif.txt") <> 0 then []
  else
    List.filter_map (fun l -> if has l "bits" then Some (after l "bits") else None)
      (slurp (obj ^ "/dif.txt"))

(* ---- The probe file ---- *)

type probe = { pname : string; pres : string; pbody : string }

let regs ty =
  match ty with
  | "s64" | "u64" | "b64" -> ("%rd4", "%rd2", "%rd3")
  | "f64"                 -> ("%fd3", "%fd1", "%fd2")
  | "f32"                 -> ("%f3", "%f1", "%f2")
  | _                     -> ("%r3", "%r1", "%r2")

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

let fill tmpl ty =
  let (d, a, b) = regs ty in
  rep (rep (rep (rep tmpl "$T" ty) "%D" d) "%A" a) "%B" b

let read_probes path =
  let acc = ref [] in
  List.iter (fun l ->
    let l = match String.index_opt l '#' with
      | Some i -> String.sub l 0 i
      | None -> l in
    let w = String.split_on_char ' '
              (String.map (fun c -> if c = '\t' then ' ' else c) (String.trim l))
            |> List.filter (fun s -> s <> "") in
    match w with
    | [] -> ()
    | "isa" :: _ | "format" :: _ | "source" :: _ -> ()
    | "version" :: v :: _ -> ver := v
    | "probe" :: n :: r :: rest when rest <> [] ->
      acc := { pname = n; pres = r; pbody = String.concat " " rest } :: !acc
    | "sweep" :: tys :: n :: rest when rest <> [] ->
      List.iter (fun ty ->
        let (d, _, _) = regs ty in
        acc := { pname = n ^ "_" ^ ty; pres = d;
                 pbody = fill (String.concat " " rest) ty } :: !acc)
        (String.split_on_char ',' tys)
    | x :: _ -> die (path ^ ": unexpected " ^ x)) (slurp path);
  List.rev !acc

let put b v =
  let i = find b "$V" in
  String.sub b 0 i ^ string_of_int v
  ^ String.sub b (i + 2) (String.length b - i - 2)

let sweep p =
  match build (p.pname ^ "_c") (put p.pbody 0x555555) p.pres with
  | None -> print_endline "    the control did not compile"
  | Some ctl ->
    for k = 0 to 23 do
      let v = 0x555555 lxor (1 lsl k) in
      match build (Printf.sprintf "%s_%d" p.pname k) (put p.pbody v) p.pres with
      | None -> ()
      | Some cub ->
        (match spans ctl cub with
         | [] -> ()
         | s :: _ -> Printf.printf "    bit %-2d -> %s\n" k s)
    done

let one p =
  Printf.printf "%s\n" p.pname;
  let body = if has p.pbody "$V" then put p.pbody 2 else p.pbody in
  match build p.pname body p.pres with
  | None -> print_endline "    did not compile"
  | Some cub ->
    let ws = words cub in
    let uk = List.filter (fun (_, m) -> m = "?") ws in
    Printf.printf "    %d instructions, %d unnamed\n"
      (List.length ws) (List.length uk);
    List.iter (fun (op, _) -> Printf.printf "    unnamed op %s\n" op) uk;
    if has p.pbody "$V" then sweep p

let () =
  let path = if Array.length Sys.argv > 1 then Sys.argv.(1)
             else "pythia/spec/probe.spec" in
  Nvgard.arm "nvx3000";
  if not (Sys.file_exists (exe "mkcub")) then die "make mkcub sdump first";
  if not (Sys.file_exists obj) then ignore (Sys.command ("mkdir " ^ String.concat (String.make 1 (Char.chr 92)) (String.split_on_char (Char.chr 47) obj)));
  List.iter one (read_probes path)
