(* AUTO *)
open Pdfutil

let contents_of_file filename =
  let ch = open_in_bin filename in
  let s = really_input_string ch (in_channel_length ch) in
    close_in ch;
    s

let contents_to_file filename contents =
  let ch = open_out_bin filename in
    output_string ch contents;
    close_out ch

let lines contents =
  map implode (split_around (eq '\n') (explode contents))

let rec return_lines_until a s = function
  | [] -> (rev a, [])
  | h::t when h = s -> (rev a, t)
  | h::t -> return_lines_until (h::a) s t 

let autos = null_hash ()

let store_auto h t =
  let typ = implode (drop (explode h) 13) in
  let autodef, more = return_lines_until [] "" t in
    Hashtbl.add autos typ (rev (tl (rev autodef)));
    more

(* For a signature made only of int, float, string and unit, we can synthesize
   the wrapper rather than needing an __AUTODEF. Signatures with pointer types
   still need an __AUTODEF. *)
let c_type = function
  | "int" -> Some "int"
  | "float" -> Some "double"
  | "string" -> Some "char *"
  | "unit" -> Some "void"
  | _ -> None

let synthesize typ =
  let parts = String.split_on_char '-' (string_replace_all "->" "-" typ) in
  let args, ret = all_but_last parts, last parts in
  if not (List.for_all (fun x -> c_type x <> None) parts) then None else
  let args = if args = ["unit"] then [] else args in
  let n = List.length args in
  let params =
    match args with
    | [] -> "void"
    | _ -> String.concat ", " (List.mapi (fun i t -> Printf.sprintf "%s%sa%i" (unopt (c_type t)) (if t = "string" then "" else " ") i) args)
  in
  let conv i t =
    match t with
    | "int" -> Printf.sprintf "  args[%i] = Val_int(a%i);" i i
    | "float" -> Printf.sprintf "  args[%i] = caml_copy_double(a%i);" i i
    | _ -> Printf.sprintf "  args[%i] = caml_copy_string(a%i);" i i
  in
  let ret_type = match ret with "string" -> "char *" | r -> unopt (c_type r) ^ " " in
  let result =
    match ret with
    | "unit" -> "  CAMLreturn0;"
    | "int" -> "  CAMLreturnT(int, Int_val(result_v));"
    | "float" -> "  CAMLreturnT(double, Double_val(result_v));"
    | _ -> "  CAMLreturnT(char *, (char *)String_val(result_v));"
  in
    Some
      ([Printf.sprintf "%scpdf_~(%s) {" ret_type params;
        "  CAMLparam0();";
        "  CAMLlocal2(fn_v, result_v);"]
       @ (if n > 0 then [Printf.sprintf "  CAMLlocalN(args, %i);" n] else [])
       @ ["  fn_v = *caml_named_value(\"~\");"]
       @ List.mapi conv args
       @ [if n = 0
            then "  result_v = caml_callback(fn_v, Val_unit);"
            else Printf.sprintf "  result_v = caml_callbackN(fn_v, %i, args);" n;
          "  updateLastError();";
          result;
          "}"])

let use_auto ?(static=false) h =
  let name, typ =
    let both = drop (explode h) (if static then 16 else 10) in
    let name, more = cleavewhile (neq ' ') both in
    let typ, _ = cleavewhile (neq ' ') (tl more) in
      implode name, implode typ
  in
  let lines =
    map
      (string_replace_all "~" name)
      (try Hashtbl.find autos typ with Not_found ->
         match synthesize typ with
         | Some lines -> lines
         | None -> prerr_endline ("Missing auto: " ^ typ); exit 1)
  in
    (* An __AUTOSTATIC is an internal helper, not part of the library's
       interface. *)
    match lines with
    | h::t when static -> ("static " ^ h)::t
    | _ -> lines

let rec process a = function
  | [] -> rev (map (fun x -> x ^ "\n") a)
  | h::t ->
      if starts_with "/* __AUTODEF" h then
        let t = store_auto h t in
          process a t
      else if starts_with "/* __AUTOSTATIC" h then
        let auto = use_auto ~static:true h in
          process (rev auto @ a) t
      else if starts_with "/* __AUTO" h then
        let auto = use_auto h in
          process (rev auto @ a) t
      else process (h::a) t

let go infile outfile =
  let indata = lines (contents_of_file infile) in
  let processed = process [] indata in
    contents_to_file outfile (fold_left ( ^ ) "" processed)

let () = go "cpdflibwrapper.auto.c" "cpdflibwrapper.c"
