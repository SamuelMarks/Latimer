(* ltherd.ml -- what a memory model allows a litmus test to do.

   Reads a test from spec/mm and a model beside it, enumerates every candidate
   execution, keeps the ones the model's axioms permit, and reports the final
   states those executions reach. The answer goes into tables/ so the harness
   that runs the same test on a card can diff what it saw against what is
   allowed without carrying any of this. *)

let die w m = prerr_endline ("ltherd: " ^ w ^ ": " ^ m); exit 1

let lines path =
  let ic = try open_in path with _ -> die path "cannot open" in
  let out = ref [] in
  (try
     while true do
       let l = input_line ic in
       let cut = match String.index_opt l '#' with
         | Some i -> String.sub l 0 i | None -> l in
       let ws = String.split_on_char ' ' (String.map
         (fun c -> if c = '\t' then ' ' else c) cut) in
       let ws = List.filter (fun w -> w <> "") ws in
       if ws <> [] then out := ws :: !out
     done
   with End_of_file -> close_in ic);
  List.rev !out

(* ---- Relations as bitsets ---- *)

type rel = int array          (* rel.(i) is the set of j with i -> j *)

let empty n : rel = Array.make n 0
let mem r i j = r.(i) land (1 lsl j) <> 0
let set r i j = r.(i) <- r.(i) lor (1 lsl j)
let union a b = Array.mapi (fun i x -> x lor b.(i)) a
let inter a b = Array.mapi (fun i x -> x land b.(i)) a
let diff  a b = Array.mapi (fun i x -> x land (lnot b.(i))) a

let seq n a b =
  let r = empty n in
  for i = 0 to n - 1 do
    for k = 0 to n - 1 do
      if mem a i k then r.(i) <- r.(i) lor b.(k)
    done
  done; r

let inv n a =
  let r = empty n in
  for i = 0 to n - 1 do
    for j = 0 to n - 1 do if mem a i j then set r j i done
  done; r

let tclose n a =
  let r = Array.copy a in
  for k = 0 to n - 1 do
    for i = 0 to n - 1 do
      if mem r i k then r.(i) <- r.(i) lor r.(k)
    done
  done; r

let idon n s =
  let r = empty n in
  for i = 0 to n - 1 do if s land (1 lsl i) <> 0 then set r i i done; r

let irreflexive n a =
  let bad = ref false in
  for i = 0 to n - 1 do if mem a i i then bad := true done; not !bad

let acyclic n a = irreflexive n (tclose n a)
let isempty n a = let e = ref true in
  for i = 0 to n - 1 do if a.(i) <> 0 then e := false done; ignore n; !e
let subset n a b =
  let ok = ref true in
  for i = 0 to n - 1 do if a.(i) land (lnot b.(i)) <> 0 then ok := false done;
  ignore n; !ok


(* The two ladders, in the order spec/ir/ops.spec states them. A rung's index
   is its strength, so a scope reaches further the higher it sits. *)

let ordn = [| "weak"; "relaxed"; "acquire"; "release"; "acqrel"; "sc" |]
let scpn = [| "lane"; "wave"; "group"; "cluster"; "agent"; "system" |]

let idx_of nm a x =
  let r = ref (-1) in
  Array.iteri (fun i y -> if y = x then r := i) a;
  if !r < 0 then die nm (x ^ " is not one of the " ^ nm ^ " ladder") else !r

let ordi o = idx_of "ordering" ordn o
let scpi s = idx_of "scope" scpn s

(* ---- The test ---- *)

type ev = { eth : int; ekind : char; eloc : int; edst : string;
            esrc : string; eval : int; eord : string; escp : string;
            eop : string }

type test = { tnm : string; tplc : string list; tloc : string array;
              tini : (int * int) list; tevs : ev array;
              tcnd : ((int * string) * int) list; tmdl : string list }

let strip c s = let n = String.length s in
  if n > 0 && s.[n - 1] = c then String.sub s 0 (n - 1) else s

let isreg t = String.length t > 1 && t.[0] = 'r'
              && int_of_string_opt (String.sub t 1 (String.length t - 1))
                 <> None

let thno path s =
  if String.length s < 2 || s.[0] <> 'p' then die path (s ^ " is not a thread");
  match int_of_string_opt (String.sub s 1 (String.length s - 1)) with
  | Some i -> i | None -> die path (s ^ " is not a thread")

let read_test path =
  let nm = ref "" and plc = ref [] and locs = ref [] and ini = ref [] in
  let evs = ref [] and cnd = ref [] and mdl = ref [] in
  let lidx l =
    let rec go i = function
      | [] -> die path (l ^ " is not a declared location")
      | x :: r -> if x = l then i else go (i + 1) r in
    go 0 (List.rev !locs) in
  List.iter (fun w -> match w with
    | "source" :: _ | "isa" :: _ | "format" :: _ -> ()
    | "test" :: t :: _ -> nm := t
    | "model" :: r -> mdl := !mdl @ r
    | "place" :: r -> plc := r
    | "loc" :: l :: _ -> locs := l :: !locs
    | "init" :: l :: v :: _ -> ini := (lidx l, int_of_string v) :: !ini
    | "exists" :: r ->
      let rec scan = function
        | a :: "=" :: v :: rest ->
          (match String.index_opt a ':' with
           | None -> die path (a ^ " is not thread:register")
           | Some i ->
             cnd := ((thno path (String.sub a 0 i),
                      String.sub a (i + 1) (String.length a - i - 1)),
                     int_of_string v) :: !cnd);
          (match rest with [] -> () | "and" :: r -> scan r
           | x :: _ -> die path ("only and joins a condition, not " ^ x))
        | [] -> () | x :: _ -> die path ("cannot read condition at " ^ x) in
      scan r
    | th :: "fence" :: o :: sc :: _ when String.length th > 1 && th.[0] = 'p' ->
      evs := { eth = thno path th; ekind = 'F'; eloc = -1; edst = "";
               esrc = ""; eval = 0; eord = o; escp = sc; eop = "" } :: !evs
    | th :: "rmw" :: op :: d :: l :: v :: o :: sc :: _
      when String.length th > 1 && th.[0] = 'p' ->
      if op <> "add" && op <> "exch" then
        die path (op ^ " is not an rmw operation");
      evs := { eth = thno path th; ekind = 'A'; eloc = lidx (strip ',' l);
               edst = strip ',' d; esrc = ""; eval = int_of_string v;
               eord = o; escp = sc; eop = op } :: !evs
    | th :: k :: a :: b :: o :: sc :: _
      when String.length th > 1 && th.[0] = 'p' ->
      let a = strip ',' a in
      let e = match k with
        | "st" -> { eth = thno path th; ekind = 'W'; eloc = lidx a; edst = "";
                    esrc = (if isreg b then b else "");
                    eval = (if isreg b then 0 else int_of_string b);
                    eord = o; escp = sc; eop = "" }
        | "ld" -> { eth = thno path th; ekind = 'R'; eloc = lidx b; edst = a;
                    esrc = ""; eval = 0; eord = o; escp = sc; eop = "" }
        | _ -> die path ("unknown litmus operation " ^ k) in
      evs := e :: !evs
    | w :: _ -> die path ("unexpected directive " ^ w)
    | [] -> ()) (lines path);
  if !nm = "" then die path "no test line";
  if !plc = [] then die path "no place line";
  { tnm = !nm; tplc = !plc; tloc = Array.of_list (List.rev !locs);
    tini = List.rev !ini; tevs = Array.of_list (List.rev !evs);
    tcnd = List.rev !cnd; tmdl = !mdl }

(* ---- The model ---- *)

type expr =
  | Base of string
  | Idon of expr
  | Uni  of expr * expr
  | Int  of expr * expr
  | Dif  of expr * expr
  | Seq  of expr * expr
  | Inv  of expr
  | Plus of expr

type chk = { ckind : string; cexp : expr; cnm : string }
type model = { mnm : string; mrel : (string * expr) list; mchk : chk list;
               mscp : string list; mord : string list;
               msrc : string; mtgt : (string * string) list;
               mfsc : string; mrol : string }

let tokens s =
  let out = ref [] and buf = Buffer.create 16 in
  let flush () =
    if Buffer.length buf > 0 then
      (out := Buffer.contents buf :: !out; Buffer.clear buf) in
  String.iter (fun c ->
    match c with
    | '(' | ')' | '[' | ']' | '|' | '&' | ';' | '+' | '~' | '\\' ->
      flush (); out := String.make 1 c :: !out
    | ' ' | '\t' -> flush ()
    | c -> Buffer.add_char buf c) s;
  flush ();
  List.rev !out

(* union and difference bind loosest and equally, then intersection, then
   composition, then the postfix and bracket forms. *)

let parse path ts =
  let ts = ref ts in
  let peek () = match !ts with [] -> "" | t :: _ -> t in
  let eat t = match !ts with
    | x :: r when x = t -> ts := r
    | _ -> die path ("expected " ^ t ^ " and found " ^ peek ()) in
  let rec p_uni () =
    let l = ref (p_int ()) in
    let rec go () = match peek () with
      | "|" -> eat "|"; l := Uni (!l, p_int ()); go ()
      | "\\" -> eat "\\"; l := Dif (!l, p_int ()); go ()
      | _ -> () in
    go (); !l
  and p_int () =
    let l = ref (p_seq ()) in
    while peek () = "&" do eat "&"; l := Int (!l, p_seq ()) done; !l
  and p_seq () =
    let l = ref (p_post ()) in
    while peek () = ";" do eat ";"; l := Seq (!l, p_post ()) done; !l
  and p_post () =
    let e = ref (p_atom ()) in
    let rec go () = match peek () with
      | "+" -> eat "+"; e := Plus !e; go ()
      | "~" -> eat "~"; e := Inv !e; go ()
      | _ -> () in
    go (); !e
  and p_atom () = match peek () with
    | "(" -> eat "("; let e = p_uni () in eat ")"; e
    | "[" -> eat "["; let e = p_uni () in eat "]"; Idon e
    | "" -> die path "the expression ended early"
    | t -> eat t; Base t in
  let e = p_uni () in
  if !ts <> [] then die path ("trailing " ^ peek ());
  e

(* A line opening with an operator continues the one before it, so a long
   rule can be laid out over several lines. *)

let joined path =
  let out = ref [] in
  List.iter (fun w -> match w, !out with
    | (op :: _), (prev :: rest)
      when op = "|" || op = "&" || op = ";" -> out := (prev @ w) :: rest
    | _, _ -> out := w :: !out) (lines path);
  List.rev !out

let read_model path =
  let rels = ref [] and chks = ref [] in
  let scps = ref [] and ords = ref [] in
  let src = ref "" and tgts = ref [] and fsc = ref "fence" in
  let rol = ref "guest" in
  List.iter (fun w -> match w with
    | "isa" :: _ | "format" :: _ -> ()
    | "source" :: v :: _ -> src := v
    | "target" :: t :: sec :: _ -> tgts := !tgts @ [(t, sec)]
    | "sctotal" :: v :: _ ->
      if v <> "fence" && v <> "all" && v <> "none" then
        die path (v ^ " is not fence, all or none");
      fsc := v
    | "role" :: v :: _ ->
      if v <> "guest" && v <> "host" then
        die path (v ^ " is not guest or host");
      rol := v
    | "scope" :: r -> List.iter (fun s -> ignore (scpi s)) r;
                      scps := !scps @ r
    | "order" :: r -> List.iter (fun o -> ignore (ordi o)) r;
                      ords := !ords @ r
    | "rel" :: n :: r -> rels := (n, parse path (tokens (String.concat " " r)))
                                 :: !rels
    | k :: r when k = "acyclic" || k = "irreflexive" || k = "empty" ->
      (match List.rev r with
       | nm :: body ->
         chks := { ckind = k; cnm = nm;
                   cexp = parse path (tokens (String.concat " " (List.rev body)))
                 } :: !chks
       | [] -> die path (k ^ " has no expression"))
    | "subset" :: r ->
      (match List.rev r with
       | nm :: b :: body ->
         chks := { ckind = "subset"; cnm = nm;
                   cexp = Dif (parse path
                                 (tokens (String.concat " " (List.rev body))),
                               Base b) } :: !chks
       | _ -> die path "subset needs two expressions and a name")
    | w :: _ -> die path ("unexpected directive " ^ w)
    | [] -> ()) (joined path);
  if !chks = [] then die path "the model states no axioms";
  if !src = "" then die path "no source directive, so nothing says where it came from";
  { mnm = Filename.remove_extension (Filename.basename path);
    mrel = List.rev !rels; mchk = List.rev !chks;
    mscp = !scps; mord = !ords; msrc = !src; mtgt = !tgts; mfsc = !fsc;
    mrol = !rol }

(* ---- How a guest's ordering reaches a host ---- *)

(* A lowering is what src/be/<host> emits for each rung of the two ladders,
   read off that emitter rather than off the host model, since the emitter is
   the thing being checked. `any` matches any rung and the first row that
   matches wins. A rung no row matches is a hole and stops the run. *)

type hfen = { hfnm : string; hford : string; hfscp : string }

type lrow = { rord : string; rscp : string; rpre : string;
              rhord : string; rhscp : string; rpost : string }

type lower = { lnm : string; lmod : string; lsrc : string; lhf : hfen list;
               lfen : (string * string * string) list; lacc : lrow list;
               lref : string list }

let rung o sc =
  if o <> "any" then ignore (ordi o);
  if sc <> "any" then ignore (scpi sc)

let read_lower path =
  let mdl = ref "" and src = ref "" and refu = ref [] in
  let hf = ref [] and fen = ref [] and acc = ref [] in
  List.iter (fun w -> match w with
    | "isa" :: _ | "format" :: _ -> ()
    | "source" :: v :: _ -> src := v
    | "model" :: v :: _ -> mdl := v
    | "refuse" :: v :: _ ->
      if v <> "rmw" then die path (v ^ " is not something a lowering refuses");
      refu := !refu @ [v]
    | "hfen" :: nm :: o :: sc :: _ ->
      if nm = "nofence" then die path "nofence is the reserved name for none";
      ignore (ordi o); ignore (scpi sc);
      hf := !hf @ [{ hfnm = nm; hford = o; hfscp = sc }]
    | "fence" :: o :: sc :: f :: _ ->
      rung o sc; fen := !fen @ [(o, sc, f)]
    | "acc" :: o :: sc :: pre :: ho :: hs :: post :: _ ->
      rung o sc; ignore (ordi ho); ignore (scpi hs);
      acc := !acc @ [{ rord = o; rscp = sc; rpre = pre;
                       rhord = ho; rhscp = hs; rpost = post }]
    | w :: _ -> die path ("unexpected directive " ^ w)
    | [] -> ()) (lines path);
  if !mdl = "" then die path "no model directive, so nothing says which host";
  if !src = "" then die path "no source directive";
  if !acc = [] then die path "nothing says what an access becomes";
  { lnm = Filename.remove_extension (Filename.basename path);
    lmod = !mdl; lsrc = !src; lhf = !hf; lfen = !fen; lacc = !acc;
    lref = !refu }

let hfind path lw nm =
  if nm = "nofence" then None
  else match List.find_opt (fun h -> h.hfnm = nm) lw.lhf with
    | Some h -> Some (h.hford, h.hfscp)
    | None -> die path (nm ^ " is not a fence this lowering declares")

let fitrow want got = want = "any" || want = got

let lowfen path lw o sc =
  let rec go = function
    | [] -> die path ("nothing says what a fence at " ^ o ^ " " ^ sc
                      ^ " becomes")
    | (a, b, f) :: r -> if fitrow a o && fitrow b sc then f else go r in
  go lw.lfen

let lowacc path lw o sc =
  let rec go = function
    | [] -> die path ("nothing says what an access at " ^ o ^ " " ^ sc
                      ^ " becomes")
    | r :: rest -> if fitrow r.rord o && fitrow r.rscp sc then r else go rest in
  go lw.lacc

(* The lowered test is the same program with the host's own annotations and
   with whatever fences the emitter puts around each access. Which model may
   answer it is settled by the host, so the guest's own restriction goes. *)

let lowtest path lw t =
  let mkf e nm = match hfind path lw nm with
    | None -> []
    | Some (o, s) -> [{ e with ekind = 'F'; eloc = -1; edst = ""; esrc = "";
                        eval = 0; eord = o; escp = s; eop = "" }] in
  let one e =
    if e.ekind = 'F' then
      match hfind path lw (lowfen path lw e.eord e.escp) with
      | None -> []
      | Some (o, s) -> [{ e with eord = o; escp = s }]
    else
      let r = lowacc path lw e.eord e.escp in
      mkf e r.rpre @ [{ e with eord = r.rhord; escp = r.rhscp }]
      @ mkf e r.rpost in
  { t with tmdl = [];
    tevs = Array.of_list (List.concat_map one (Array.to_list t.tevs)) }

(* ---- Events, and what a placement makes reachable ---- *)

(* Event 0..ninit-1 are the initial writes, one per location, all on a thread
   of their own that every scope reaches. The test's own operations follow in
   program order. *)

type world = { evs : ev array; n : int; ninit : int }

let build t =
  let ini = Array.mapi (fun i _ ->
    let v = try List.assoc i t.tini with Not_found -> 0 in
    { eth = -1; ekind = 'W'; eloc = i; edst = ""; esrc = "";
      eval = v; eord = "relaxed"; escp = "system"; eop = "" }) t.tloc in
  let evs = Array.append ini t.tevs in
  { evs; n = Array.length evs; ninit = Array.length ini }

(* A scope reaches the thread executing the other operation. samewave puts both
   threads in one wave, so every scope from wave upward covers them; samegroup
   needs group; crossgroup needs agent. An initial write is reachable from
   everywhere, which is what gives a read the option of seeing it. *)

let reaches place a b =
  if a.eth = -1 || b.eth = -1 then true
  else if a.eth = b.eth then true
  else
    let need = match place with
      | "samewave"   -> scpi "wave"
      | "samegroup"  -> scpi "group"
      | "crossgroup" -> scpi "agent"
      | p -> die "place" (p ^ " is not a placement") in
    scpi a.escp >= need && scpi b.escp >= need

let strongp e = ordi e.eord > ordi "weak"

let base w place =
  let n = w.n and e = w.evs in
  let r = Hashtbl.create 32 in
  let mk f = let x = empty n in
    for i = 0 to n - 1 do for j = 0 to n - 1 do
      if f i j then set x i j done done; x in
  let sthd = mk (fun i j -> i <> j && e.(i).eth = e.(j).eth && e.(i).eth >= 0) in
  let po = mk (fun i j -> i < j && i >= w.ninit && e.(i).eth = e.(j).eth) in
  let sloc = mk (fun i j -> e.(i).eloc >= 0 && e.(i).eloc = e.(j).eloc) in
  let memp i = e.(i).ekind <> 'F' in
  let isw_ i = e.(i).ekind = 'W' || e.(i).ekind = 'A' in
  let isr_ i = e.(i).ekind = 'R' || e.(i).ekind = 'A' in
  let ovlap = mk (fun i j ->
    if memp i && memp j then e.(i).eloc = e.(j).eloc else true) in
  let reach = mk (fun i j -> i <> j && reaches place e.(i) e.(j)) in
  let dep = mk (fun i j ->
    i < j && e.(i).eth = e.(j).eth && e.(i).ekind = 'R'
    && e.(j).esrc <> "" && e.(j).esrc = e.(i).edst) in
  let sel p = let s = ref 0 in
    for i = 0 to n - 1 do if p i then s := !s lor (1 lsl i) done; !s in
  Hashtbl.replace r "sthd" sthd;
  Hashtbl.replace r "neq" (mk (fun i j -> i <> j));
  Hashtbl.replace r "po" po;
  Hashtbl.replace r "posloc" (inter po sloc);
  Hashtbl.replace r "sloc" sloc;
  Hashtbl.replace r "ovlap" ovlap;
  Hashtbl.replace r "reach" reach;
  Hashtbl.replace r "dep" dep;
  Hashtbl.replace r "ww" (mk (fun i j -> isw_ i && isw_ j));
  Hashtbl.replace r "scfpair" (mk (fun i j ->
    e.(i).ekind = 'F' && e.(j).ekind = 'F'
    && e.(i).eord = "sc" && e.(j).eord = "sc"));
  Hashtbl.replace r "scpair" (mk (fun i j ->
    i <> j && e.(i).eord = "sc" && e.(j).eord = "sc"));
  let sets = [
    "strong",   sel (fun i -> strongp e.(i));
    "strongw",  sel (fun i -> strongp e.(i) && isw_ i);
    "strongr",  sel (fun i -> strongp e.(i) && isr_ i);
    "rel_",     sel (fun i -> e.(i).ekind <> 'F'
                              && (e.(i).eord = "release"));
    "acq_",     sel (fun i -> e.(i).ekind <> 'F'
                              && (e.(i).eord = "acquire"));
    "acqrel",   sel (fun i -> e.(i).eord = "acqrel");
    "relfence", sel (fun i -> e.(i).ekind = 'F'
                              && (e.(i).eord = "release" || e.(i).eord = "acqrel"));
    "acqfence", sel (fun i -> e.(i).ekind = 'F'
                              && (e.(i).eord = "acquire" || e.(i).eord = "acqrel"));
    "rmw",      sel (fun i -> e.(i).ekind = 'A');
    "initw",    sel (fun i -> i < w.ninit);
    "ev.r",     sel isr_;
    "ev.w",     sel isw_;
    "ev.m",     sel memp;
    "ev.f",     sel (fun i -> e.(i).ekind = 'F') ] in
  List.iter (fun (nm, s) -> Hashtbl.replace r nm (idon n s)) sets;
  Array.iter (fun o -> Hashtbl.replace r ("ord." ^ o)
    (idon n (sel (fun i -> e.(i).eord = o)))) ordn;
  Array.iter (fun p -> Hashtbl.replace r ("scp." ^ p)
    (idon n (sel (fun i -> e.(i).escp = p)))) scpn;
  r

(* ---- Evaluating a model against one candidate ---- *)

let rec eval path n env e = match e with
  | Base b -> (match Hashtbl.find_opt env b with
      | Some r -> r
      | None -> die path (b ^ " is not a relation the engine or the model defines"))
  | Idon x -> let r = eval path n env x in
      let s = ref 0 in
      for i = 0 to n - 1 do if mem r i i then s := !s lor (1 lsl i) done;
      idon n !s
  | Uni (a, b) -> union (eval path n env a) (eval path n env b)
  | Int (a, b) -> inter (eval path n env a) (eval path n env b)
  | Dif (a, b) -> diff (eval path n env a) (eval path n env b)
  | Seq (a, b) -> seq n (eval path n env a) (eval path n env b)
  | Inv a -> inv n (eval path n env a)
  | Plus a -> tclose n (eval path n env a)

let holds path n env c =
  let r = eval path n env c.cexp in
  match c.ckind with
  | "acyclic"     -> acyclic n r
  | "irreflexive" -> irreflexive n r
  | "empty"       -> isempty n r
  | "subset"      -> isempty n r
  | k -> die path ("unknown check " ^ k)

(* ---- Candidate executions ---- *)

(* A candidate is a choice of which write each read observes, a coherence
   order over the writes to each location, and an order over the morally
   strong fence.sc pairs. Coherence order is a partial order by 8.9.6, not a
   total one, so every strict partial order over a location's writes is a
   candidate and the model's 8.9.6 rules throw out the wrong shapes. Which
   pairs may be related depends on cause, which depends on rf, so the shape
   cannot be settled before the model runs. *)

let rec perms = function
  | [] -> [[]]
  | l -> List.concat_map (fun x ->
      List.map (fun r -> x :: r) (perms (List.filter (fun y -> y <> x) l))) l

(* Every strict partial order over one list of events, as a transitively
   closed edge list. Each pair is unrelated or taken one way or the other. *)

let porder ws =
  let a = Array.of_list ws in
  let m = Array.length a in
  let rel = Array.make m 0 in
  let clo () =
    let r = Array.copy rel in
    for k = 0 to m - 1 do
      for i = 0 to m - 1 do
        if r.(i) land (1 lsl k) <> 0 then r.(i) <- r.(i) lor r.(k)
      done
    done; r in
  let out = ref [] in
  let emit () =
    let c = clo () in
    let ok = ref true in
    for i = 0 to m - 1 do
      if c.(i) <> rel.(i) || c.(i) land (1 lsl i) <> 0 then ok := false
    done;
    if !ok then begin
      let es = ref [] in
      for i = m - 1 downto 0 do
        for j = m - 1 downto 0 do
          if rel.(i) land (1 lsl j) <> 0 then es := (a.(i), a.(j)) :: !es
        done
      done;
      out := !es :: !out
    end in
  let rec go = function
    | [] -> emit ()
    | (i, j) :: rest ->
      let add x y =
        let c = clo () in
        if c.(y) land (1 lsl x) = 0 then begin
          rel.(x) <- rel.(x) lor (1 lsl y);
          go rest;
          rel.(x) <- rel.(x) land (lnot (1 lsl y))
        end in
      go rest; add i j; add j i in
  let pairs = ref [] in
  for i = m - 1 downto 0 do
    for j = m - 1 downto i + 1 do pairs := (i, j) :: !pairs done
  done;
  go !pairs;
  List.rev !out

let isw e = e.ekind = 'W' || e.ekind = 'A'
let isr e = e.ekind = 'R' || e.ekind = 'A'

let writes w loc =
  let out = ref [] in
  Array.iteri (fun i e -> if isw e && e.eloc = loc then
    out := i :: !out) w.evs;
  List.rev !out

let reads w =
  let out = ref [] in
  Array.iteri (fun i e -> if isr e then out := i :: !out) w.evs;
  List.rev !out

let rec choices = function
  | [] -> [[]]
  | (r, ws) :: rest ->
    List.concat_map (fun c -> List.map (fun x -> (r, x) :: c) ws)
      (choices rest)

(* ---- Running one test against one model ---- *)

let value w rf i =
  (* what a read observes, following the write it reads from. A write of a
     register holds whatever that register held, which for these tests is the
     value of the read that fed it. *)
  let rec vw seen j =
    if List.mem j seen then 0
    else if w.evs.(j).ekind = 'A' then begin
      let old = match List.assoc_opt j rf with
        | Some k -> vw (j :: seen) k | None -> 0 in
      if w.evs.(j).eop = "add" then old + w.evs.(j).eval else w.evs.(j).eval
    end
    else if w.evs.(j).esrc = "" then w.evs.(j).eval
    else
      let src = ref 0 in
      Array.iteri (fun k e ->
        if k < j && (e.ekind = 'R' || e.ekind = 'A')
           && e.eth = w.evs.(j).eth
           && e.edst = w.evs.(j).esrc then src := k) w.evs;
      (match List.assoc_opt !src rf with
       | Some x -> vw (j :: seen) x
       | None -> 0) in
  match List.assoc_opt i rf with Some j -> vw [i] j | None -> 0

let final w t rf =
  List.map (fun ((th, rg), _) ->
    let e = ref (-1) in
    Array.iteri (fun i x ->
      if (x.ekind = 'R' || x.ekind = 'A') && x.eth = th && x.edst = rg then
        e := i) w.evs;
    if !e < 0 then die t.tnm (rg ^ " is read by no operation on that thread");
    ((th, rg), value w rf !e)) t.tcnd

let verbose = ref false
let quiet = ref false
let out = ref ""

let run path model t place =
  let w = build t in
  let n = w.n in
  let rds = reads w in
  let opts = List.map (fun r -> (r, writes w w.evs.(r).eloc)) rds in
  let nloc = Array.length t.tloc in
  (* 8.2.6: the initial write happens before any thread starts, so it is
     first in coherence order and the other writes permute after it. *)
  let colists = List.init nloc (fun l ->
    match writes w l with
    | i0 :: rest when w.evs.(i0).eth = -1 ->
      List.map (fun p -> List.map (fun j -> (i0, j)) rest @ p) (porder rest)
    | ws -> porder ws) in
  let seen = Hashtbl.create 16 in
  let nex = ref 0 in
  (* 8.9.3: Fence-SC order is an acyclic order over the fence.sc operations,
     chosen at runtime, so it is a third dimension of the search. The model
     narrows it to morally strong pairs where that matters. *)
  let scf = ref [] in
  Array.iteri (fun i e ->
    if model.mfsc <> "none" && e.eord = "sc" && i >= w.ninit
       && (model.mfsc = "all" || e.ekind = 'F') then scf := i :: !scf) w.evs;
  let fscs = perms (List.rev !scf) in
  let rec cos ls acc k = match ls with
    | [] -> k (List.rev acc)
    | o :: rest -> List.iter (fun p -> cos rest (p :: acc) k) o in
  List.iter (fun rf ->
    cos colists [] (fun ords ->
     List.iter (fun forder ->
      let env = base w place in
      let fscr = empty n in
      let rec fgo = function
        | a :: (_ :: _ as rest) ->
          List.iter (fun b -> set fscr a b) rest; fgo rest
        | _ -> () in
      fgo forder;
      let rfr = empty n and cor = empty n in
      List.iter (fun (r, x) -> set rfr x r) rf;
      List.iter (List.iter (fun (a, b) -> set cor a b)) ords;
      let frr = seq n (inv n rfr) cor in
      Hashtbl.replace env "rf" rfr;
      Hashtbl.replace env "co" cor;
      Hashtbl.replace env "fr" (diff frr (idon n (lnot 0)));
      Hashtbl.replace env "fsc" fscr;
      List.iter (fun (nm, e) ->
        Hashtbl.replace env nm (eval path n env e)) model.mrel;
      if !verbose then begin
        Printf.printf "    cand rf=[%s] co=[%s]
"
          (String.concat "," (List.map (fun (r, x) ->
             Printf.sprintf "%d<-%d" r x) rf))
          (String.concat "," (List.concat_map (fun o ->
             List.map (fun (a, b) ->
               Printf.sprintf "%d<%d" a b) o) ords));
        List.iter (fun c ->
          Printf.printf "      %-12s %s
" c.cnm
            (if holds path n env c then "ok" else "REJECT")) model.mchk
      end;
      if List.for_all (holds path n env) model.mchk then begin
        incr nex;
        let st = final w t rf in
        let key = String.concat " " (List.map (fun ((th, rg), v) ->
          Printf.sprintf "p%d:%s=%d" th rg v) st) in
        Hashtbl.replace seen key st
      end) fscs))
    (choices opts);
  (Hashtbl.fold (fun k v a -> (k, v) :: a) seen [], !nex)

(* ---- The answer, as a table the harness can diff against ---- *)

let placei = function
  | "samewave" -> 0 | "samegroup" -> 1 | "crossgroup" -> 2
  | p -> die "place" (p ^ " is not a placement")

(* Every target spec/gcn/targets.spec names must have a memory model section
   said about it, or a target arrives and quietly inherits a neighbour's
   ordering rules. A model naming no target at all is not making the claim. *)

let tgtchk path m =
  if m.mtgt <> [] then begin
    let want = List.filter_map (fun w -> match w with
      | "target" :: t :: _ -> Some t | _ -> None)
      (lines "spec/gcn/targets.spec") in
    List.iter (fun t ->
      if not (List.mem_assoc t m.mtgt) then
        die path (t ^ " is a target with no memory model section")) want;
    List.iter (fun (t, _) ->
      if not (List.mem t want) then
        die path (t ^ " is not a target spec/gcn/targets.spec names")) m.mtgt
  end

let emit path mods rows lows =
  let c = open_out_bin path in
  output_string c "/* Generated from the litmus tests in spec/mm by gen/ltherd.ml. Do not edit. */\n";
  output_string c "/* If this is wrong then the model or the test is wrong. Fix that one. */\n\n";
  output_string c "#include \"lt_mm.h\"\n\n";
  output_string c "const char *const lt_lm_astate[] = {\n";
  let ns = ref 0 in
  List.iter (fun (_, _, _, _, states) ->
    List.iter (fun st ->
      Printf.fprintf c "    \"%s\",\n" st; incr ns) states) rows;
  let lat = ref !ns in
  List.iter (fun (_, _, _, _, _, _, states) ->
    List.iter (fun st ->
      Printf.fprintf c "    \"%s\",\n" st; incr ns) states) lows;
  output_string c "};\n\nconst lt_mallow_t lt_lm_allow[] = {\n";
  let off = ref 0 in
  List.iter (fun (mn, tn, pl, hit, states) ->
    Printf.fprintf c "    { \"%s\", \"%s\", %du, %du, %du, %du },\n"
      mn tn (placei pl) (if hit then 1 else 0) !off (List.length states);
    off := !off + List.length states) rows;
  output_string c "};\n\nconst lt_mlow_t lt_lm_low[] = {\n";
  List.iter (fun (gn, hn, tn, pl, win, hit, states) ->
    Printf.fprintf c "    { \"%s\", \"%s\", \"%s\", %du, %du, %du, %du, %du },\n"
      gn hn tn (placei pl) (if win then 1 else 0) (if hit then 1 else 0)
      !lat (List.length states);
    lat := !lat + List.length states) lows;
  output_string c "};\n\nconst lt_mmod_t lt_lm_model[] = {\n";
  List.iter (fun m ->
    Printf.fprintf c "    { \"%s\", \"%s\", \"%s\" },\n" m.mnm m.msrc m.mrol)
    mods;
  output_string c "};\n\nconst lt_mgen_t lt_lm_gen[] = {\n";
  let ng = ref 0 in
  List.iter (fun m -> List.iter (fun (t, sec) ->
    Printf.fprintf c "    { \"%s\", \"%s\", \"%s\" },\n" m.mnm t sec;
    incr ng) m.mtgt) mods;
  output_string c "};\n\n";
  Printf.fprintf c "const uint32_t lt_lm_allown = %du;\n" (List.length rows);
  Printf.fprintf c "const uint32_t lt_lm_lown = %du;\n" (List.length lows);
  Printf.fprintf c "const uint32_t lt_lm_astaten = %du;\n" !ns;
  Printf.fprintf c "const uint32_t lt_lm_nmodel = %du;\n" (List.length mods);
  Printf.fprintf c "const uint32_t lt_lm_ngen = %du;\n" !ng;
  close_out c;
  (List.length rows, !ns)

(* ---- Main ---- *)

(* A model states which rungs of the two ladders its target has. A test that
   names one the model does not is left unanswered rather than answered with a
   strength that target cannot express, and the run says which. *)

let covers m t =
  let has l x = l = [] || List.mem x l in
  (t.tmdl = [] || List.mem m.mnm t.tmdl)
  && Array.for_all (fun e -> has m.mscp e.escp && has m.mord e.eord) t.tevs

let wanted t =
  String.concat " " (List.sort compare
    (List.map (fun ((th, rg), v) -> Printf.sprintf "p%d:%s=%d" th rg v) t.tcnd))

let reached t states =
  let w = wanted t in
  List.exists (fun k ->
    String.concat " " (List.sort compare (String.split_on_char ' ' k)) = w)
    states

let () =
  let dir = "spec/mm" in
  let mpath = ref "" in
  let only = ref "" in
  Arg.parse
    [ "-model", Arg.Set_string mpath, "one model file, rather than every one";
      "-test",  Arg.Set_string only,  "run one test by name";
      "-v",     Arg.Set verbose,      "say which axiom rejected each candidate";
      "-emit",  Arg.Set_string out,   "write the allowed states to a table";
      "-q",     Arg.Set quiet,        "table only, no per-test listing" ]
    (fun a -> die "argument" ("unexpected " ^ a))
    "ltherd [-model spec/mm/ptx.model] [-test name]";
  let all suf = Sys.readdir dir |> Array.to_list |> List.sort compare
                |> List.filter (fun f -> Filename.check_suffix f suf)
                |> List.map (fun f -> dir ^ "/" ^ f) in
  let mfiles = if !mpath = "" then all ".model" else [!mpath] in
  if mfiles = [] then die dir "no model here";
  let models = List.map (fun f -> (f, read_model f)) mfiles in
  List.iter (fun (f, m) -> tgtchk f m) models;
  let mods = List.map snd models in
  let tests = List.map read_test (all ".litmus") in
  let mine = List.filter (fun t -> !only = "" || !only = t.tnm) tests in
  let rows = ref [] and gsts = Hashtbl.create 64 in
  List.iter (fun (mf, model) ->
    Printf.printf "ltherd: %s, %s, %d axioms, %s\n" model.mnm model.mrol
      (List.length model.mchk) model.msrc;
    if model.mrol = "guest" then begin
      List.iter (fun t ->
        if not (covers model t) then begin
          if not !quiet then
            Printf.printf "  %-8s %-11s the model does not reach this test\n"
              t.tnm ""
        end else
        List.iter (fun place ->
          let (states, nex) = run mf model t place in
          let ks = List.sort compare (List.map fst states) in
          let hit = reached t ks in
          Hashtbl.replace gsts (model.mnm, t.tnm, place) ks;
          rows := (model.mnm, t.tnm, place, hit, ks) :: !rows;
          if not !quiet then begin
            Printf.printf "  %-8s %-11s %2d executions, %d states, exists %s"
              t.tnm place nex (List.length ks)
              (if hit then "ALLOWED" else "forbidden");
            print_newline ();
            List.iter (fun k -> print_string "        "; print_endline k) ks
          end)
          t.tplc)
        mine
    end)
    models;
  (* Every lowering, held against every guest model that answers the test. A
     state the host admits and the guest forbids is a wrong translation. *)
  let lows = ref [] and outside = ref 0 in
  List.iter (fun lf ->
    let lw = read_lower lf in
    let hm = match List.find_opt (fun m -> m.mnm = lw.lmod) mods with
      | Some m -> m
      | None -> die lf (lw.lmod ^ " is not a model in " ^ dir) in
    if hm.mrol <> "host" then die lf (lw.lmod ^ " is not a host model");
    Printf.printf "ltherd: %s lowered onto %s, %s\n" lw.lnm hm.mnm lw.lsrc;
    List.iter (fun t ->
      if List.mem "rmw" lw.lref
         && Array.exists (fun e -> e.ekind = 'A') t.tevs then begin
        if not !quiet then
          Printf.printf "  %-8s %-11s the lowering refuses it, see the file
"
            t.tnm ""
      end else
      let lt = lowtest lf lw t in
      if not (covers hm lt) then begin
        if not !quiet then
          Printf.printf "  %-8s %-11s the host model does not reach it\n"
            t.tnm ""
      end else
      List.iter (fun place ->
        let (states, _) = run lf hm lt place in
        let hs = List.sort compare (List.map fst states) in
        let hit = reached t hs in
        List.iter (fun g ->
          if g.mrol = "guest" then
            match Hashtbl.find_opt gsts (g.mnm, t.tnm, place) with
            | None -> ()
            | Some gs ->
              let win = List.for_all (fun s -> List.mem s gs) hs in
              if not win then incr outside;
              lows := (g.mnm, hm.mnm, t.tnm, place, win, hit, hs) :: !lows;
              if not !quiet then
                Printf.printf "  %-8s %-11s %-4s %d states, %s\n"
                  t.tnm place g.mnm (List.length hs)
                  (if win then "within" else "OUTSIDE THE GUEST MODEL"))
          mods)
        t.tplc)
      mine)
    (all ".lower");
  if !outside <> 0 then
    Printf.printf "ltherd: %d lowerings admit a state the guest forbids\n"
      !outside;
  if !out <> "" then begin
    let (nr, ns) = emit !out mods (List.rev !rows) (List.rev !lows) in
    Printf.printf
      "ltherd: %d test placements, %d allowed states, %d models, %d lowerings"
      nr ns (List.length mods) (List.length !lows);
    print_newline ()
  end
