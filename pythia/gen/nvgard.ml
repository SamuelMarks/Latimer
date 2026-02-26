(* nvgard.ml — the sourcing guard.

   The CUDA toolkit is forbidden in this project, so every tool that talks to
   the driver refuses to start while nvcc, nvdisasm, cuobjdump or ptxas is
   reachable on the PATH it would hand its own children.

   (c) 2026 Zane Hambly. *)

let bad = ["nvcc"; "nvdisasm"; "cuobjdump"; "ptxas"]

let sep = if Sys.os_type = "Win32" then ';' else ':'

let exts () =
  if Sys.os_type <> "Win32" then [""]
  else
    let e = match Sys.getenv_opt "PATHEXT" with
      | Some s -> String.split_on_char ';' (String.lowercase_ascii s)
      | None -> [".exe"; ".bat"; ".cmd"; ".com"] in
    "" :: List.filter (fun x -> x <> "") e

let dirs () =
  let p = match Sys.getenv_opt "PATH" with Some s -> s | None -> "" in
  let d = List.filter (fun x -> x <> "") (String.split_on_char sep p) in
  if Sys.os_type = "Win32" then "." :: d else d

let there f =
  try Sys.file_exists f && not (Sys.is_directory f) with Sys_error _ -> false

let hits () =
  let out = ref [] in
  let ex = exts () in
  List.iter (fun d ->
    List.iter (fun n ->
      List.iter (fun e ->
        let f = Filename.concat d (n ^ e) in
        if there f then out := f :: !out) ex) bad) (dirs ());
  List.rev !out

let arm who =
  match hits () with
  | [] -> ()
  | h ->
    List.iter (fun f -> prerr_endline (who ^ ": taint " ^ f)) h;
    prerr_endline (who ^ ": refusing to run, the CUDA toolkit is on this PATH");
    exit 3

let audit who =
  let d = dirs () and e = exts () in
  Printf.printf "%s: guard swept %d directories for %d names in %d forms\n"
    who (List.length d) (List.length bad) (List.length e);
  List.iter (fun n -> Printf.printf "%s: guard bars %s\n" who n) bad;
  match hits () with
  | [] -> Printf.printf "%s: guard clean, no toolkit binary is reachable\n" who
  | h -> List.iter (fun f -> Printf.printf "%s: guard TAINT %s\n" who f) h
