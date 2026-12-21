(* CHAPTER 1. Basics *)
open Pdfutil

(* We need to poke Cpdfcommand to get its module initialisation to run: it seeds
the random number generator, sets Pdfe.suppress_adjacent_duplicates and puts
stdin and stdout into binary mode. *)
let () = Cpdfcommand.null ()

let fast = ref false

let embed_std14 = ref false
let embed_std14_dir = ref ""

let json_utf8 = ref false

(* If true, operations preserve PDF/UA structure trees where cpdf can. *)
let process_struct_trees = ref false

let setFast () =
  fast := true

let setSlow () =
  fast := false

let embedStd14 b =
  embed_std14 := b

let embedStd14Dir dir =
  embed_std14_dir := dir

let jsonUTF8 b =
  json_utf8 := b

let _ = Callback.register "setFast" setFast
let _ = Callback.register "setSlow" setSlow
let _ = Callback.register "embedStd14" embedStd14
let _ = Callback.register "embedStd14Dir" embedStd14Dir
let _ = Callback.register "JSONUTF8" jsonUTF8

let setProcessStructTrees b =
  process_struct_trees := b

let _ = Callback.register "setProcessStructTrees" setProcessStructTrees

let version = "2.7"

let _ = Callback.register "version" version

(* Error Handling *)
exception Cpdflib_error of string

let noerror = 0
let basicError = 1

(* The last error recorded. 0 = no error, else an error *)
let lastError = ref noerror

(* Return the last error recorded. *)
let getLastError () =
  !lastError

(* The Error string, valid if lastError <> 0 *)
let lastErrorString = ref ""

(* Return the last error string *)
let getLastErrorString () =
  !lastErrorString

(* Clear the error status *)
let clearError () =
  lastError := noerror;
  lastErrorString := ""

(* Used within all functions to wrap the error up *)
let handle_error fn e =
  let errstr = Printf.sprintf "ERROR: %s: %s" fn (Printexc.to_string e) in
    prerr_endline errstr;
    flush stderr;
    lastError := basicError;
    lastErrorString := errstr

let _ = Callback.register "getLastError" getLastError
let _ = Callback.register "getLastErrorString" getLastErrorString
let _ = Callback.register "clearError" clearError

(* Dummy return values for each possible return type *)
let err_int = 0
let err_float = 0.
let err_unit = ()
let err_bool = false
let err_string = ""
let err_date =
  {Pdfdate.year = 0;
   Pdfdate.month = 0;
   Pdfdate.day = 0;
   Pdfdate.hour = 0;
   Pdfdate.minute = 0;
   Pdfdate.second = 0;
   Pdfdate.hour_offset = 0;
   Pdfdate.minute_offset = 0}
let err_data = Pdfio.raw_of_bytes (Pdfio.mkbytes 0)
let err_box = (0., 0., 0., 0.)

(* Basic Types and Functions *)
let ptOfCm x =
  try Pdfunits.points x Pdfunits.Centimetre with e ->
    handle_error "ptOfCm" e; err_float

let ptOfMm x =
  try Pdfunits.points x Pdfunits.Millimetre with e ->
    handle_error "ptOfMm" e; err_float

let ptOfIn x =
  try Pdfunits.points x Pdfunits.Inch with e ->
    handle_error "ptOfIn" e; err_float

let cmOfPt x =
  try Pdfunits.centimetres x Pdfunits.PdfPoint with e ->
    handle_error "cmOfPt" e; err_float

let mmOfPt x =
  try Pdfunits.millimetres x Pdfunits.PdfPoint with e ->
    handle_error "mmOfPt" e; err_float

let inOfPt x =
  try Pdfunits.inches x Pdfunits.PdfPoint with e ->
    handle_error "inOfPt" e; err_float

let _ = Callback.register "ptOfCm" ptOfCm
let _ = Callback.register "ptOfMm" ptOfMm
let _ = Callback.register "ptOfIn" ptOfIn
let _ = Callback.register "cmOfPt" cmOfPt
let _ = Callback.register "mmOfPt" mmOfPt
let _ = Callback.register "inOfPt" inOfPt

(* A range is a page specification such as "1-3,end", interpreted with respect
   to a given PDF. *)
type range = string

type pdfdoc = Pdf.t

type pdf = int

type extra_encryption_info =
  Pdfcrypt.permission list *
  Pdfwrite.encryption_method option *
  string option (* user password *)

type encryption_status =
   | NotEncrypted
   | Encrypted
   | WasDecryptedWithUser of extra_encryption_info
   | WasDecryptedWithOwner of extra_encryption_info 

let initial_encryption_status pdf =
  if Pdfcrypt.is_encrypted pdf then Encrypted else NotEncrypted

(* Store the PDF and return the integer key *)
let pdfs = null_hash ()

let pdfkey = ref 0

let new_pdf ?channel pdf =
  incr pdfkey;
  Hashtbl.add pdfs !pdfkey ([], (pdf, initial_encryption_status pdf, channel), []);
  !pdfkey

let lookup_pdf i =
  match Hashtbl.find pdfs i with
  | (_, (pdf, _, _), _) -> pdf
  | exception Not_found -> failwith "lookup_pdf: not found"

let lookup_pdf_status i =
  match Hashtbl.find pdfs i with (_, (_, enc, _), _) -> enc

let set_pdf_status i status =
  let l, (pdf, _, channel), r = Hashtbl.find pdfs i in
    Hashtbl.replace pdfs i (l, (pdf, status, channel), r) 

let delete_pdf i =
  begin try
    begin match Hashtbl.find pdfs i with
    | (_, (_, _, Some ch), _) -> close_in ch
    | _ -> ()
    end
  with
    _ -> ()
  end;
  Hashtbl.remove pdfs i

let replace_pdf i pdf =
  let l, (_, enc, channel), r = Hashtbl.find pdfs i in
    Hashtbl.replace pdfs i (l, (pdf, enc, None), r)

let enumeratePairs = ref []

let info_of_pdf _ = "info"

let startEnumeratePDFs () =
  try
    Hashtbl.iter
      (fun k v -> enumeratePairs := (k, info_of_pdf v)::!enumeratePairs)
      pdfs;
    length !enumeratePairs
  with
    e -> handle_error "startEnumeratePDFs" e; err_int

let enumeratePDFsKey i =
  try fst (select (i + 1) !enumeratePairs) with e -> handle_error "enumeratePDFsKey" e; err_int

let enumeratePDFsInfo i =
  try snd (select (i + 1) !enumeratePairs) with e -> handle_error "enumeratePDFsInfo" e; err_string

let endEnumeratePDFs () =
  try enumeratePairs := [] with e -> handle_error "endEnumeratePDFs" e; err_unit

let deletePdf i =
  try delete_pdf i with e -> handle_error "deletePdf" e; err_unit

let replacePdf x y =
  try
    replace_pdf x (lookup_pdf y);
    delete_pdf y
  with e -> handle_error "replacePdf" e; err_unit

let flatten_encryptionKind = function
  | None | Some Pdfwrite.AlreadyEncrypted -> 0
  | Some Pdfwrite.PDF40bit -> 1
  | Some Pdfwrite.PDF128bit -> 2
  | Some Pdfwrite.AES128bit true -> 3
  | Some Pdfwrite.AES128bit false -> 4
  | Some Pdfwrite.AES256bit true -> 5
  | Some Pdfwrite.AES256bit false -> 6
  | Some Pdfwrite.AES256bitISO true -> 7
  | Some Pdfwrite.AES256bitISO false -> 8

let _ = Callback.register "startEnumeratePDFs" startEnumeratePDFs
let _ = Callback.register "enumeratePDFsKey" enumeratePDFsKey
let _ = Callback.register "enumeratePDFsInfo" enumeratePDFsInfo
let _ = Callback.register "endEnumeratePDFs" endEnumeratePDFs
let _ = Callback.register "deletePdf" deletePdf
let _ = Callback.register "replacePdf" replacePdf

(* The pages of a PDF described by a page specification. *)
let lookup_range pdf range =
  Cpdfpagespec.parse_pagespec (lookup_pdf pdf) range

let parsePagespec pdf range =
  try Array.of_list (lookup_range pdf range) with
    e -> handle_error "parsePagespec" e; [||]

let validatePagespec range =
  try ignore (Cpdfpagespec.parse_pagespec_without_pdf range); true with
    _ -> false

let _ = Callback.register "parsePagespec" parsePagespec
let _ = Callback.register "validatePagespec" validatePagespec

(* The names of all files read as input, so that we can detect output to the
same file, as cpdf does. *)
let input_filenames = ref []

let note_input_filename filename =
  if not (List.mem filename !input_filenames) then
    input_filenames := filename :: !input_filenames

(* Are two filenames the same file? If the files can be found, we compare device
and inode, so that differently-written names for the same file are caught. *)
let same_file a b =
  a = b ||
    try
      let sa = Unix.stat a and sb = Unix.stat b in
        sa.Unix.st_dev = sb.Unix.st_dev && sa.Unix.st_ino = sb.Unix.st_ino
    with _ -> false

(* Write output to a file with [write], which takes a filename. If the output
file is also a file we have read input from, we must not overwrite it while
writing, since the input may still be being read from (lazily). Even if not, a
failure part way through would destroy the input. So we write to a temporary
file in the same directory, and copy it over the output file only once it is
complete. We copy rather than rename so that the output file keeps its
permissions and links, and because on Windows a file which is open (here, for
reading) cannot be replaced by renaming, but can be overwritten. *)
let write_output_file outname write =
  if not (List.exists (same_file outname) !input_filenames) then write outname else
    let temp =
      Filename.temp_file ~temp_dir:(Filename.dirname outname) "cpdf" ".tmp"
    in
      begin try write temp with e -> (try Sys.remove temp with _ -> ()); raise e end;
      begin try
        let ic = open_in_bin temp in
          begin try
            let oc = open_out_bin outname in
              begin try
                let buf = Bytes.create 65536 in
                let rec copy () =
                  let n = input ic buf 0 65536 in
                    if n > 0 then (output oc buf 0 n; copy ())
                in
                  copy ();
                  close_out oc
              with e -> close_out_noerr oc; raise e end
          with e -> close_in_noerr ic; raise e end;
          close_in ic
      with e ->
        (* Keep the temporary file, since the output file may be damaged. *)
        Pdfe.log
          (Printf.sprintf
             "Failed to copy output to %s (%s). The complete output is in %s\n"
             outname (Printexc.to_string e) temp);
        raise e
      end;
      try Sys.remove temp with _ -> ()

(* Passwords for an AES256-encrypted file must be processed with SASLprep
before CamlPDF is given them (see Cpdfsaslprep). [is_aes256] says whether the
file is, and is called only if the password might need it. *)
let read_userpw is_aes256 userpw =
  fst (Cpdfsaslprep.prepare_for_read is_aes256 (Some userpw) None)

(* Read a file, no attempt at decryption, unless it's the blank user password. *)
let fromFile filename userpw =
  try
    note_input_filename filename;
    let userpw = read_userpw (fun () -> Cpdfsaslprep.file_is_aes256 filename) userpw in
      new_pdf (Pdfread.pdf_of_file userpw None filename)
  with
    e -> handle_error "fromFile" e; err_int

let fromMemory rawbytes userpw =
  try
    let bytes = Pdfio.bytes_of_raw rawbytes in
    let userpw = read_userpw (fun () -> Cpdfsaslprep.input_is_aes256 (Pdfio.input_of_bytes bytes)) userpw in
    new_pdf (Pdfread.pdf_of_input userpw None (Pdfio.input_of_bytes bytes))
  with
    e -> handle_error "fromMemory" e; err_int

(* Same, but don't attempt to decrypt, and read it lazily. Use only when
decryption not required at any time. *)
let fromFileLazy filename userpw =
  try
    note_input_filename filename;
    let fh = open_in_bin filename in
      try
        let userpw = read_userpw (fun () -> Cpdfsaslprep.channel_is_aes256 fh) userpw in
          new_pdf ~channel:fh (Pdfread.pdf_of_channel_lazy userpw None fh)
      with
        _ -> close_in fh; raise Exit
  with
    e -> handle_error "fromFileLazy" e; err_int

let fromMemoryLazy rawbytes userpw =
  try
    let bytes = Pdfio.bytes_of_raw rawbytes in
    let userpw = read_userpw (fun () -> Cpdfsaslprep.input_is_aes256 (Pdfio.input_of_bytes bytes)) userpw in
    new_pdf (Pdfread.pdf_of_input_lazy userpw None (Pdfio.input_of_bytes bytes))
  with
    e -> handle_error "fromMemoryLazy" e; err_int

(* Write a PDF to a file or to memory. If [linearize] is set, CamlPDF's
linearizer is used. Object streams are then used in the same circumstances as
for ordinary output. If the file cannot be linearized, it is written without
linearization instead, as cpdf does. *)
let object_streams_for pdf preserve_objstm generate_objstm =
  generate_objstm
  || preserve_objstm && Hashtbl.length pdf.Pdf.objects.Pdf.object_stream_ids > 0

let write_file
  ?(preserve_objstm = false) ?(generate_objstm = false) ?(compress_objstm = true)
  encrypt linearize make_id pdf filename
=
  (* Generate the /ID from the real output name, since we may write to a
  temporary file first. *)
  if make_id then Pdf.change_id pdf filename;
  write_output_file filename (fun filename ->
    let linearized =
      linearize &&
        try
          Pdflinearize.pdf_to_file
            ~mk_id:false
            ~object_streams:(object_streams_for pdf preserve_objstm generate_objstm)
            ~compress_objstm ?encrypt pdf filename;
          true
        with
          Pdf.PDFError _ -> false
    in
      if not linearized then
        Pdfwrite.pdf_to_file_options
          ~preserve_objstm ~generate_objstm ~compress_objstm
          encrypt false pdf filename)

let write_memory
  ?(preserve_objstm = false) ?(generate_objstm = false) ?(compress_objstm = true)
  encrypt linearize make_id pdf
=
  if make_id then Pdf.change_id pdf (string_of_float (Random.float 1.));
  let to_bytes f =
    let o, bytes = Pdfio.input_output_of_bytes (100 * 1024) in
      f o;
      Pdfio.raw_of_bytes (Pdfio.extract_bytes_from_input_output o bytes)
  in
  let linearized =
    if not linearize then None else
      try
        Some
          (to_bytes
            (Pdflinearize.pdf_to_output
               ~object_streams:(object_streams_for pdf preserve_objstm generate_objstm)
               ~compress_objstm ?encrypt pdf))
      with
        Pdf.PDFError _ -> None
  in
    match linearized with
    | Some data -> data
    | None ->
        to_bytes
          (Pdfwrite.pdf_to_output
             ~preserve_objstm ~generate_objstm ~compress_objstm
             encrypt false pdf)

(* Simple full write to a file *)
let toFile pdf filename linearize make_id =
  try
    let pdf = lookup_pdf pdf in
      Pdf.remove_unreferenced pdf;
      write_file None linearize make_id pdf filename
  with
    e -> handle_error "toFile" e; err_unit

let toFileExt
  pdf filename linearize make_id preserve_objstm generate_objstm compress_objstm
=
  try
    let pdf = lookup_pdf pdf in
      Pdf.remove_unreferenced pdf;
      write_file
        ~preserve_objstm ~generate_objstm ~compress_objstm
        None linearize make_id pdf filename
  with
    e -> handle_error "toFileExt" e; err_unit

(* Write to memory. *)
let toFileMemory pdf linearize make_id =
  try
    let pdf = lookup_pdf pdf in
      Pdf.remove_unreferenced pdf;
      write_memory None linearize make_id pdf
  with
    e -> handle_error "toFileMemory" e; err_data

let toFileMemoryExt
  pdf linearize make_id preserve_objstm generate_objstm compress_objstm
=
  try
    let pdf = lookup_pdf pdf in
      Pdf.remove_unreferenced pdf;
      write_memory
        ~preserve_objstm ~generate_objstm ~compress_objstm
        None linearize make_id pdf
  with
    e -> handle_error "toFileMemoryExt" e; err_data

(* Number of pages in a PDF *)
let pages i =
  try Pdfpage.endpage (lookup_pdf i) with
    e -> handle_error "pages" e; err_int

(* Get the number of pages in file. Doesn't need decryption. *)
let endpage_io ?revision i user_pw owner_pw =
  let pdf = Pdfread.pdf_of_input_lazy ?revision user_pw owner_pw i in
    Pdfpage.endpage pdf

let pagesFast password filename =
  try
    let channel = open_in_bin filename in
      try
        let password = read_userpw (fun () -> Cpdfsaslprep.channel_is_aes256 channel) password in
        let r = endpage_io (Pdfio.input_of_channel channel) password None in
          close_in channel;
          r
      with
        _ -> close_in channel; raise Exit
  with
    e -> handle_error "pagesfast" e; err_int

let pagesFastMemory password rawbytes =
  try
    let bytes = Pdfio.bytes_of_raw rawbytes in
    let password = read_userpw (fun () -> Cpdfsaslprep.input_is_aes256 (Pdfio.input_of_bytes bytes)) password in
    let r = endpage_io (Pdfio.input_of_bytes bytes) password None in
      r
  with
    e -> handle_error "pagesfast" e; err_int

let isEncrypted i =
  try Pdfcrypt.is_encrypted (lookup_pdf i) with
    e -> handle_error "isEncrypted" e; err_bool

let hasPermission pdf tocheck =
  try
    mem
      (match tocheck with
       | 0 -> Pdfcrypt.NoEdit
       | 1 -> Pdfcrypt.NoPrint
       | 2 -> Pdfcrypt.NoCopy
       | 3 -> Pdfcrypt.NoAnnot
       | 4 -> Pdfcrypt.NoForms
       | 5 -> Pdfcrypt.NoExtract
       | 6 -> Pdfcrypt.NoAssemble
       | 7 -> Pdfcrypt.NoHqPrint
       | _ -> raise (Failure "hasPermission"))
      (Pdfread.permissions (lookup_pdf pdf))
  with
    e -> handle_error "hasPermission" e; err_bool

let encryptionKind pdf =
  try
    flatten_encryptionKind (Pdfread.what_encryption (lookup_pdf pdf))
  with
    e -> handle_error "encryptionKind" e; err_int

let _ = Callback.register "hasPermission" hasPermission
let _ = Callback.register "encryptionKind" encryptionKind

(* If marked as encrypted, and we successfully decrypt, mark as
WasDecryptedWithUser, otherwise leave as is. *)
let decryptPdf i p =
  let decryptPdf_inner pdf password =
    match Pdfcrypt.decrypt_pdf (Cpdfsaslprep.prepare_for_pdf pdf password) pdf with
    | Some pdf, _ -> pdf
    | None, _ -> failwith "decrypt_pdf_inner"
  in
    try
      let before_status = lookup_pdf_status i
      and before_permissions = Pdfread.permissions (lookup_pdf i)
      and before_encryptionkind = Pdfread.what_encryption (lookup_pdf i) in
        replace_pdf i (decryptPdf_inner (lookup_pdf i) p);
        if not (isEncrypted i) && before_status = Encrypted
          then set_pdf_status i (WasDecryptedWithUser (before_permissions, before_encryptionkind, Some p))
    with
      e -> handle_error "decryptPdf" e; err_unit

(* If marked as encrypted, and we successfully decrypt, mark as
WasDecryptedWithOwner, otherwise leave as it. *)
let decryptPdfOwner i p =
  let decryptPdfOwner_inner pdf password =
    match Pdfcrypt.decrypt_pdf_owner (Cpdfsaslprep.prepare_for_pdf pdf password) pdf with
    | Some pdf -> pdf
    | None -> failwith "decrypt_pdf_owner"
  in
    try
      let before_status = lookup_pdf_status i
      and before_permissions = Pdfread.permissions (lookup_pdf i)
      and before_encryptionkind = Pdfread.what_encryption (lookup_pdf i) in
        replace_pdf i (decryptPdfOwner_inner (lookup_pdf i) p);
        if not (isEncrypted i) && before_status = Encrypted
          then set_pdf_status i (WasDecryptedWithOwner (before_permissions, before_encryptionkind, None))
    with
      e -> handle_error "decryptPdfOwner" e; err_unit

(* Errors propagate to the caller, which reports them. Passwords for AES256 are
processed with SASLprep (see Cpdfsaslprep). *)
let encryption_of encryption_method permissions owner_password user_password =
  let prepare pw =
    match encryption_method with
    | Pdfwrite.AES256bit _ | Pdfwrite.AES256bitISO _ -> Cpdfsaslprep.prepare pw
    | _ -> pw
  in
  {Pdfwrite.encryption_method = encryption_method;
   Pdfwrite.permissions = Array.to_list permissions;
   Pdfwrite.owner_password = prepare owner_password;
   Pdfwrite.user_password = prepare user_password}

let toFileEncrypted_inner
  ?(preserve_objstm = false) ?(generate_objstm = false)
  ?(compress_objstm = true)
  pdf encryption_method permissions owner_password user_password linearize makeid filename
=
  write_file
    ~preserve_objstm ~generate_objstm ~compress_objstm
    (Some (encryption_of encryption_method permissions owner_password user_password))
    linearize makeid pdf filename

let toFileMemoryEncrypted_inner
  ?(preserve_objstm = false) ?(generate_objstm = false)
  ?(compress_objstm = true)
  pdf encryption_method permissions owner_password user_password linearize makeid
=
  write_memory
    ~preserve_objstm ~generate_objstm ~compress_objstm
    (Some (encryption_of encryption_method permissions owner_password user_password))
    linearize makeid pdf

let read_method = function
  | 0 -> Pdfwrite.PDF40bit
  | 1 -> Pdfwrite.PDF128bit
  | 2 -> Pdfwrite.AES128bit false
  | 3 -> Pdfwrite.AES128bit true
  | 4 -> Pdfwrite.AES256bit false
  | 5 -> Pdfwrite.AES256bit true
  | 6 -> Pdfwrite.AES256bitISO false
  | 7 -> Pdfwrite.AES256bitISO true
  | _ -> failwith "bad encryption method"

let read_perms perms =
  Array.map
    (function
     | 0 -> Pdfcrypt.NoEdit
     | 1 -> Pdfcrypt.NoPrint
     | 2 -> Pdfcrypt.NoCopy
     | 3 -> Pdfcrypt.NoAnnot
     | 4 -> Pdfcrypt.NoForms
     | 5 -> Pdfcrypt.NoExtract
     | 6 -> Pdfcrypt.NoAssemble
     | 7 -> Pdfcrypt.NoHqPrint
     | _ -> failwith "unknown permission")
    perms

let toFileEncrypted i mthd perms owner user linearize makeid filename =
  try
    Pdf.remove_unreferenced (lookup_pdf i);
    toFileEncrypted_inner
      (lookup_pdf i) (read_method mthd) (read_perms perms) owner user linearize makeid filename
  with
    e -> handle_error "toFileEncrypted" e; err_unit

let toFileMemoryEncrypted i mthd perms owner user linearize makeid =
  try
    let pdf = lookup_pdf i in
      Pdf.remove_unreferenced pdf;
      toFileMemoryEncrypted_inner
        pdf (read_method mthd) (read_perms perms) owner user linearize makeid
  with
    e -> handle_error "toFileMemoryEncrypted" e; err_data

let toFileEncryptedExt
  i mthd perms owner user linearize makeid
  preserve_objstm generate_objstm compress_objstm filename
=
  try
    Pdf.remove_unreferenced (lookup_pdf i);
    toFileEncrypted_inner
      ~preserve_objstm ~generate_objstm ~compress_objstm
      (lookup_pdf i) (read_method mthd) (read_perms perms) owner user linearize makeid filename
  with
    e -> handle_error "toFileEncryptedExt" e; err_unit

let toFileMemoryEncryptedExt
  i mthd perms owner user linearize makeid 
  preserve_objstm generate_objstm compress_objstm
=
  try
    let pdf = lookup_pdf i in
      Pdf.remove_unreferenced pdf;
      toFileMemoryEncrypted_inner
        ~preserve_objstm ~generate_objstm ~compress_objstm
        pdf (read_method mthd) (read_perms perms) owner user linearize makeid
  with
    e -> handle_error "toFileMemoryEncryptedExt" e; err_data

let _ = Callback.register "fromFile" fromFile
let _ = Callback.register "fromFileLazy" fromFileLazy
let _ = Callback.register "fromMemory" fromMemory
let _ = Callback.register "fromMemoryLazy" fromMemoryLazy
let _ = Callback.register "decryptPdf" decryptPdf
let _ = Callback.register "decryptPdfOwner" decryptPdfOwner
let _ = Callback.register "toFile" toFile
let _ = Callback.register "toFileExt" toFileExt
let _ = Callback.register "toFileMemory" toFileMemory
let _ = Callback.register "toFileMemoryExt" toFileMemoryExt
let _ = Callback.register "toFileMemoryEncrypted" toFileMemoryEncrypted
let _ = Callback.register "toFileMemoryEncryptedExt" toFileMemoryEncryptedExt
let _ = Callback.register "pages" pages
let _ = Callback.register "pagesFast" pagesFast
let _ = Callback.register "pagesFastMemory" pagesFastMemory
let _ = Callback.register "isEncrypted" isEncrypted
let _ = Callback.register "toFileEncrypted" toFileEncrypted
let _ = Callback.register "toFileEncryptedExt" toFileEncryptedExt

(* Revisions *)
let numberRevisions filename =
  try
    let ch = open_in_bin filename in
      try
        let r = Pdfread.revisions (Pdfio.input_of_channel ch) in
          close_in ch;
          r
      with
        e -> close_in ch; raise e
  with
    e -> handle_error "numberRevisions" e; err_int

let fromFileRevision filename userpw revision =
  try
    note_input_filename filename;
    let userpw = read_userpw (fun () -> Cpdfsaslprep.file_is_aes256 ~revision filename) userpw in
      new_pdf (Pdfread.pdf_of_file ~revision userpw None filename)
  with
    e -> handle_error "fromFileRevision" e; err_int

let _ = Callback.register "numberRevisions" numberRevisions
let _ = Callback.register "fromFileRevision" fromFileRevision

(* Paths to external tools, used by image processing, rasterization and
   redaction. *)
let path_to_gs =
  ref (match Sys.os_type with "Unix" -> "gs" | _ -> "gswin64c.exe")

let path_to_im =
  ref (match Sys.os_type with "Unix" -> "magick" | _ -> "magick.exe")

let path_to_jbig2enc = ref ""
let path_to_jbig2dec = ref ""
let path_to_p2p = ref ""

let setToolPath tool path =
  try
    match tool with
    | "gs" -> path_to_gs := path
    | "magick" -> path_to_im := path
    | "jbig2enc" -> path_to_jbig2enc := path
    | "jbig2dec" -> path_to_jbig2dec := path
    | "pnmtopng" -> path_to_p2p := path
    | _ -> failwith ("setToolPath: unknown tool " ^ tool)
  with
    e -> handle_error "setToolPath" e; err_unit

let _ = Callback.register "setToolPath" setToolPath

(* CHAPTER 2. Merging and Splitting *)
let list_all pdf = ilist 1 (pages pdf)

let mergeSimple (pdfarr : pdfdoc array) pdfnums =
  match pdfarr with
  | [||] -> raise (Failure "merge_simple: no pdfs")
  | _ ->
      let pdfs = Array.to_list pdfarr in
        Pdfmerge.merge_pdfs
          true false (map string_of_int (ilist 1 (length pdfs))) pdfs
          (map list_all (Array.to_list pdfnums))

let mergeSimple pdfs =
  try
    new_pdf (mergeSimple (Array.map lookup_pdf pdfs) pdfs)
  with
    e -> handle_error "mergeSimple" e; err_int

let merge pdfarr retain_numbering remove_duplicate_fonts rawpdfs =
  match pdfarr with
  | [||] -> raise (Failure "merge: no pdfs")
  | _ ->
      let pdfs = Array.to_list pdfarr in
        Pdfmerge.merge_pdfs
          retain_numbering remove_duplicate_fonts (map string_of_int (ilist 1 (length pdfs)))
          pdfs (map list_all rawpdfs) 

let merge pdfs retain_numbering remove_duplicate_fonts =
  try
    new_pdf
      (merge (Array.map lookup_pdf pdfs) retain_numbering remove_duplicate_fonts (Array.to_list pdfs))
  with
    e -> handle_error "merge" e; err_int

(* For use when the selection of pages must be done here rather than previously *)
let mergeSameRange pdfarr retain_numbering remove_duplicate_fonts (names : string array) (ranges : int list list) =
  if Array.length pdfarr <> Array.length names || Array.length pdfarr <> length ranges || Array.length pdfarr = 0
    then raise (Failure "merge_same: incorrect array lengths");
  let pdfs = Array.to_list pdfarr
  and names = Array.to_list names in
    Pdfmerge.merge_pdfs retain_numbering remove_duplicate_fonts names pdfs ranges 

let mergeSame pdfs retain_numbering remove_duplicate_fonts ranges =
  try
    new_pdf
      (mergeSameRange
         (Array.map lookup_pdf pdfs)
            retain_numbering
            remove_duplicate_fonts
            (Array.map string_of_int pdfs)
            (List.map2 lookup_range (Array.to_list pdfs) (Array.to_list ranges)))
  with
    e -> handle_error "mergeSame" e; err_int

let selectPages pdf range =
  try
    new_pdf (Pdfpage.pdf_of_pages ~retain_numbering:true (lookup_pdf pdf) (lookup_range pdf range))
  with
    e -> handle_error "selectPages" e; err_int

(* Page numbers of bookmarks at a given level, in order, with no duplicates. *)
let bookmark_pages level pdf =
  let refnums = Pdf.page_reference_numbers pdf in
  let fastrefnums = hashtable_of_dictionary (combine refnums (indx refnums)) in
    setify_preserving_order
      (option_map
        (function
           l when l.Pdfmarks.level = level ->
             Some (Pdfpage.pagenumber_of_target ~fastrefnums pdf l.Pdfmarks.target)
         | _ -> None)
        (Pdfmarks.read_bookmarks ~preserve_actions:false pdf))

(* Split a document into one new document per bookmark at the given level, as
   cpdf -split-bookmarks does. Pages before the first such bookmark form a
   document of their own. *)
let splitOnBookmarks pdf level =
  try
    let pdf = lookup_pdf pdf in
    let endpage = Pdfpage.endpage pdf in
    let points =
      sort compare (lose (fun x -> x <= 0 || x >= endpage) (map pred (bookmark_pages level pdf)))
    in
      Array.of_list
        (map
           (fun range ->
              new_pdf
                (Pdfpage.pdf_of_pages
                   ~retain_numbering:false ~process_struct_tree:!process_struct_trees pdf range))
           (splitat points (ilist 1 endpage)))
  with
    e -> handle_error "splitOnBookmarks" e; [||]

let _ = Callback.register "splitOnBookmarks" splitOnBookmarks
let _ = Callback.register "mergeSimple" mergeSimple
let _ = Callback.register "merge" merge
let _ = Callback.register "mergeSame" mergeSame
let _ = Callback.register "selectPages" selectPages

(* CHAPTER 3. Pages *)
let read_position f1 f2 = function
  | 0 -> Cpdfposition.PosCentre (f1, f2)
  | 1 -> Cpdfposition.PosLeft (f1, f2)
  | 2 -> Cpdfposition.PosRight (f1, f2)
  | 3 -> Cpdfposition.Top f1
  | 4 -> Cpdfposition.TopLeft (f1, f1)
  | 5 -> Cpdfposition.TopRight (f1, f1)
  | 6 -> Cpdfposition.Left f1
  | 7 -> Cpdfposition.BottomLeft (f1, f1)
  | 8 -> Cpdfposition.Bottom f1
  | 9 -> Cpdfposition.BottomRight (f1, f1)
  | 10 -> Cpdfposition.Right f1
  | 11 -> Cpdfposition.Diagonal
  | 12 -> Cpdfposition.ReverseDiagonal
  | n -> failwith ("read_position" ^ string_of_int n)

let bl0_1, bl0_2, bl0_3 = 0., 0., 7

(* Boxes are given as "/MediaBox", "/CropBox", "/BleedBox", "/TrimBox" or
   "/ArtBox". The empty string means "/MediaBox". *)
let check_box = function
  | "" -> "/MediaBox"
  | ("/MediaBox" | "/CropBox" | "/BleedBox" | "/TrimBox" | "/ArtBox") as b -> b
  | b -> failwith ("unknown box " ^ b)

(* For turning functions which return a new PDF into ones which update the given
pdf. The PDF which is newly created should be thrown away. *)
let update_pdf (copyfrom : Pdf.t) (copyto : Pdf.t) =
  copyto.Pdf.major <- copyfrom.Pdf.major;
  copyto.Pdf.minor <- copyfrom.Pdf.minor;
  copyto.Pdf.root <- copyfrom.Pdf.root;
  copyto.Pdf.objects <- copyfrom.Pdf.objects;
  copyto.Pdf.trailerdict <- copyfrom.Pdf.trailerdict

let scalePages i range sx sy =
  try
    let sxsylist = many (sx, sy) (pages i) in
      update_pdf (Cpdfpage.scale_pdf ~fast:!fast sxsylist (lookup_pdf i) (lookup_range i range)) (lookup_pdf i)
  with
    e -> handle_error "scalePages" e; err_unit

(* Scale to fit, first rotating (by 90 or -90) any page whose orientation
   differs from the target's, if rotate is non-zero. *)
let scale_to_fit i range whlist scale rotate =
  if not (mem rotate [0; 90; -90]) then
    failwith (Printf.sprintf "bad rotation %i: must be 0, 90 or -90" rotate);
  let pdf = lookup_pdf i in
  let range = lookup_range i range in
  let rotated =
    if rotate = 0 then pdf else
      Cpdfpage.scale_to_fit_rotate ~fast:!fast whlist rotate pdf range
  in
    update_pdf
      (Cpdfpage.scale_to_fit_pdf
         ~fast:!fast (Cpdfposition.BottomLeft (0., 0.)) scale whlist () rotated range)
      pdf

let scaleToFit i range w h scale rotate =
  try scale_to_fit i range (many (w, h) (pages i)) scale rotate with
    e -> handle_error "scaleToFit" e; err_unit

let points_of_papersize p =
  let u = Pdfpaper.unit p in
  let w = Pdfunits.points (Pdfpaper.width p) u in
  let h = Pdfunits.points (Pdfpaper.height p) u in
    w, h

let papersize_of_int = function
  | 0 -> Pdfpaper.a0
  | 1 -> Pdfpaper.a1
  | 2 -> Pdfpaper.a2
  | 3 -> Pdfpaper.a3
  | 4 -> Pdfpaper.a4
  | 5 -> Pdfpaper.a5
  | 6 -> Pdfpaper.landscape Pdfpaper.a0
  | 7 -> Pdfpaper.landscape Pdfpaper.a1
  | 8 -> Pdfpaper.landscape Pdfpaper.a2
  | 9 -> Pdfpaper.landscape Pdfpaper.a3
  | 10 -> Pdfpaper.landscape Pdfpaper.a4
  | 11 -> Pdfpaper.landscape Pdfpaper.a5
  | 12 -> Pdfpaper.usletter
  | 13 -> Pdfpaper.landscape Pdfpaper.usletter
  | 14 -> Pdfpaper.uslegal
  | 15 -> Pdfpaper.landscape Pdfpaper.uslegal
  | _ -> raise (Failure "unknown papersize")

let scaleToFitPaper i range papersize scale rotate =
  try
    let w, h = points_of_papersize (papersize_of_int papersize) in
      scale_to_fit i range (many (w, h) (pages i)) scale rotate
  with
    e -> handle_error "scaleToFitPaper" e; err_unit

let shiftContents i range dx dy =
  try
    let dxdylist = many (dx, dy) (pages i) in
    update_pdf (Cpdfpage.shift_pdf ~fast:!fast dxdylist (lookup_pdf i) (lookup_range i range)) (lookup_pdf i)
  with
    e -> handle_error "shiftContents" e; err_unit

let shiftBoxes i range dx dy =
  try
    let dxdylist = many (dx, dy) (pages i) in
    update_pdf (Cpdfpage.shift_boxes dxdylist (lookup_pdf i) (lookup_range i range)) (lookup_pdf i)
  with
    e -> handle_error "shiftBoxes" e; err_unit

let scaleContents pdf range pos f1 f2 factor =
  try
    update_pdf (Cpdfpage.scale_contents ~fast:!fast (read_position f1 f2 pos) factor (lookup_pdf pdf) (lookup_range pdf range)) (lookup_pdf pdf)
  with
    e -> handle_error "scaleContents" e; err_unit

let rotate i range angle =
  try
    update_pdf (Cpdfpage.rotate_pdf angle (lookup_pdf i) (lookup_range i range)) (lookup_pdf i)
  with
    e -> handle_error "rotate" e; err_unit

let rotateBy i range angle =
  try
    update_pdf (Cpdfpage.rotate_pdf_by angle (lookup_pdf i) (lookup_range i range)) (lookup_pdf i)
  with
    e -> handle_error "rotateBy" e; err_unit

let rotateContents i range angle =
  try
    update_pdf (Cpdfpage.rotate_contents ~fast:!fast angle (lookup_pdf i) (lookup_range i range)) (lookup_pdf i)
  with
    e -> handle_error "rotateContents" e; err_unit

let upright i range =
  try
    update_pdf (Cpdfpage.upright ~fast:!fast (lookup_range i range) (lookup_pdf i)) (lookup_pdf i)
  with
    e -> handle_error "upright" e; err_unit

let hFlip i range =
  try
    update_pdf (Cpdfpage.hflip_pdf ~fast:!fast (lookup_pdf i) (lookup_range i range)) (lookup_pdf i)
  with
    e -> handle_error "hFlip" e; err_unit

let vFlip i range =
  try
    update_pdf (Cpdfpage.vflip_pdf ~fast:!fast (lookup_pdf i) (lookup_range i range)) (lookup_pdf i)
  with
    e -> handle_error "vFlip" e; err_unit

let crop i range x y w h =
  try
    let xywhlist = many (x, y, w, h) (pages i) in
    update_pdf (Cpdfpage.crop_pdf xywhlist (lookup_pdf i) (lookup_range i range)) (lookup_pdf i)
  with
    e -> handle_error "crop" e; err_unit

let removeCrop i range =
  try
    update_pdf (Cpdfpage.remove_cropping_pdf (lookup_pdf i) (lookup_range i range)) (lookup_pdf i)
  with
    e -> handle_error "removeCrop" e; err_unit

let removeTrim i range =
  try
    update_pdf (Cpdfpage.remove_trim_pdf (lookup_pdf i) (lookup_range i range)) (lookup_pdf i)
  with
    e -> handle_error "removeTrim" e; err_unit

let removeArt i range =
  try
    update_pdf (Cpdfpage.remove_art_pdf (lookup_pdf i) (lookup_range i range)) (lookup_pdf i)
  with
    e -> handle_error "removeArt" e; err_unit

let removeBleed i range =
  try
    update_pdf (Cpdfpage.remove_bleed_pdf (lookup_pdf i) (lookup_range i range)) (lookup_pdf i)
  with
    e -> handle_error "removeBleed" e; err_unit

let setMediabox i range minx maxx miny maxy =
  try
    let lst = many (minx, miny, maxx -. minx, maxy -. miny) (pages i) in
    update_pdf
      (Cpdfpage.set_mediabox lst (lookup_pdf i) (lookup_range i range)) 
      (lookup_pdf i)
  with
    e -> handle_error "setMediaBox" e; err_unit

let trimMarks i range =
  try
    update_pdf
      (Cpdfpage.trim_marks (lookup_pdf i) (lookup_range i range))
      (lookup_pdf i)
  with
    e -> handle_error "trimMarks" e; err_unit

let showBoxes i range =
  try
    update_pdf
      (Cpdfpage.show_boxes (lookup_pdf i) (lookup_range i range))
      (lookup_pdf i)
  with
    e -> handle_error "showBoxes" e; err_unit

let hardBox i range box =
  try
    update_pdf
      (Cpdfpage.hard_box (lookup_pdf i) (lookup_range i range) box false !fast)
      (lookup_pdf i)
  with
    e -> handle_error "hardBox" e; err_unit

let copyBox i range frombox tobox mediabox_if_missing =
  try
    update_pdf
      (Cpdfpage.copy_box frombox tobox mediabox_if_missing (lookup_pdf i) (lookup_range i range))
      (lookup_pdf i)
  with
    e -> handle_error "copyBox" e; err_unit

let _ = Callback.register "copyBox" copyBox
let _ = Callback.register "scalePages" scalePages
let _ = Callback.register "scaleToFit" scaleToFit
let _ = Callback.register "scaleToFitPaper" scaleToFitPaper
let _ = Callback.register "shiftContents" shiftContents
let _ = Callback.register "shiftBoxes" shiftBoxes
let _ = Callback.register "scaleContents" scaleContents
let _ = Callback.register "rotate" rotate
let _ = Callback.register "rotateBy" rotateBy
let _ = Callback.register "rotateContents" rotateContents
let _ = Callback.register "upright" upright
let _ = Callback.register "hFlip" hFlip
let _ = Callback.register "vFlip" vFlip
let _ = Callback.register "crop" crop
let _ = Callback.register "removeCrop" removeCrop
let _ = Callback.register "removeArt" removeArt
let _ = Callback.register "removeTrim" removeTrim
let _ = Callback.register "removeBleed" removeBleed
let _ = Callback.register "setMediabox" setMediabox
let _ = Callback.register "trimMarks" trimMarks
let _ = Callback.register "showBoxes" showBoxes
let _ = Callback.register "hardBox" hardBox

let centerToFit pdf range w h =
  try
    update_pdf
      (Cpdfpage.center_to_fit (many (w, h) (pages pdf)) (lookup_pdf pdf) (lookup_range pdf range))
      (lookup_pdf pdf)
  with
    e -> handle_error "centerToFit" e; err_unit

let centerToFitPaper pdf range papersize =
  try
    let w, h = points_of_papersize (papersize_of_int papersize) in
      update_pdf
        (Cpdfpage.center_to_fit (many (w, h) (pages pdf)) (lookup_pdf pdf) (lookup_range pdf range))
        (lookup_pdf pdf)
  with
    e -> handle_error "centerToFitPaper" e; err_unit

let stretch pdf range w h =
  try
    update_pdf
      (Cpdfpage.stretch ~fast:!fast (many (w, h) (pages pdf)) (lookup_pdf pdf) (lookup_range pdf range))
      (lookup_pdf pdf)
  with
    e -> handle_error "stretch" e; err_unit

let _ = Callback.register "centerToFit" centerToFit
let _ = Callback.register "centerToFitPaper" centerToFitPaper
let _ = Callback.register "stretch" stretch

(* CHAPTER 5. Compression *)
let compress pdf =
  try update_pdf (Cpdfsqueeze.recompress_pdf (lookup_pdf pdf)) (lookup_pdf pdf) with
    e -> handle_error "compress" e; err_unit

let decompress pdf =
  try update_pdf (Cpdfsqueeze.decompress_pdf (lookup_pdf pdf)) (lookup_pdf pdf) with
    e -> handle_error "decompress" e; err_unit

let _ = Callback.register "compress" compress
let _ = Callback.register "decompress" decompress

(* CHAPTER 6. Bookmarks *)
let bookmarkinfo = ref [||]

let startGetBookmarkInfo pdf =
  try
    bookmarkinfo := Array.of_list (Pdfmarks.read_bookmarks ~preserve_actions:false (lookup_pdf pdf))
  with
    e -> handle_error "startGetBookmarkInfo" e; err_unit

let endGetBookmarkInfo () =
  try
    bookmarkinfo := [||]
  with
    e -> handle_error "endGetBookmarkInfo" e; err_unit

let numberBookmarks () =
  try Array.length !bookmarkinfo with 
    e -> handle_error "numberBookmarks" e; err_int 

let getBookmarkPage pdf serial =
  try
    let page =
      Pdfpage.pagenumber_of_target (lookup_pdf pdf) !bookmarkinfo.(serial).Pdfmarks.target
    in
      page
  with
    e -> handle_error "getBookmarkPage" e; err_int

let getBookmarkLevel serial =
  try !bookmarkinfo.(serial).Pdfmarks.level with
    e -> handle_error "getBookmarkLevel" e; err_int

let getBookmarkText serial =
  try Pdftext.utf8_of_pdfdocstring !bookmarkinfo.(serial).Pdfmarks.text with
    e -> handle_error "getBookmarkText" e; err_string

let getBookmarkOpenStatus serial =
  try !bookmarkinfo.(serial).Pdfmarks.isopen with
    e -> handle_error "getBookmarkOpenStatus" e; err_bool

type mut_pdfmarks =
  {mutable mut_level : int;
   mutable mut_text : string;
   mutable mut_target : Pdfdest.t;
   mutable mut_isopen : bool}
                    
let setbookmarkinfo = ref [||]

let startSetBookmarkInfo num_bookmarks =
  setbookmarkinfo :=
    Array.init
      num_bookmarks
      (fun _ -> {mut_level = 0;
                 mut_text = "";
                 mut_target = Pdfdest.NullDestination;
                 mut_isopen = false})

let setBookmarkPage pdf serial pagenum =
  try
    !setbookmarkinfo.(serial).mut_target <-
      Pdfpage.target_of_pagenumber (lookup_pdf pdf) pagenum 
  with
    e -> handle_error "setBookmarkPage" e; err_unit

let setBookmarkLevel serial level =
  try
    !setbookmarkinfo.(serial).mut_level <- level
  with
    e -> handle_error "setBookmarkLevel" e; err_unit

let setBookmarkOpenStatus serial isopen =
  try
    !setbookmarkinfo.(serial).mut_isopen <- isopen
  with
    e -> handle_error "setBookmarkOpenStatus" e; err_unit

(* copied from cpdf.ml *)
let rec fixup_characters prev = function
  | [] -> rev prev
  | '\\'::'\\'::t -> fixup_characters ('\\'::prev) t
  | '\\'::'"'::t -> fixup_characters ('"'::prev) t
  | '\\'::'n'::t -> fixup_characters ('\n'::prev) t
  | h::t -> fixup_characters (h::prev) t

let setBookmarkText serial str =
  try
    !setbookmarkinfo.(serial).mut_text <-
      Pdftext.pdfdocstring_of_utf8 (implode (fixup_characters [] (explode str)))
  with
    e -> handle_error "setBookmarkText" e; err_unit

let endSetBookmarkInfo pdf =
  let convert {mut_level; mut_text; mut_target; mut_isopen} =
    {Pdfmarks.level = mut_level;
     Pdfmarks.text = mut_text;
     Pdfmarks.target = mut_target;
     Pdfmarks.isopen = mut_isopen;
     Pdfmarks.flags = 0;
     Pdfmarks.colour = (0., 0., 0.)}
  in
    try
      update_pdf (Pdfmarks.add_bookmarks (map convert (Array.to_list !setbookmarkinfo)) (lookup_pdf pdf)) (lookup_pdf pdf);
      setbookmarkinfo := [||]
    with
      e -> handle_error "endSetBookmarkInfo" e; err_unit

let getBookmarksJSON pdf preserve_actions =
  try
    Pdfio.raw_of_bytes (Cpdfbookmarks.get_bookmarks_json ~json_preserve_actions:preserve_actions (lookup_pdf pdf))
  with
    e -> handle_error "getBookmarksJSON" e; err_data

let setBookmarksJSON pdf data =
  try
    let i = Pdfio.input_of_bytes (Pdfio.bytes_of_raw data) in
      update_pdf (Cpdfbookmarks.add_bookmarks ~json:true false i (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "setBookmarksJSON" e; err_unit

let bookmarksOpenToLevel pdf level =
  try
    update_pdf (Cpdfbookmarks.bookmarks_open_to_level level (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "bookmarksOpenToLevel" e; err_unit

let _ = Callback.register "bookmarksOpenToLevel" bookmarksOpenToLevel

let fontpack_of_fontname fontname =
  match Pdftext.standard_font_of_name ("/" ^ fontname) with
  | Some standardfont ->
      Cpdfembed.PreMadeFontPack (Cpdfembed.fontpack_of_standardfont (Pdftext.StandardFont (standardfont, Pdftext.WinAnsiEncoding)))
  | None ->
      try snd (Hashtbl.find Cpdfdrawcontrol.ttfs fontname) with
        Not_found -> failwith "TTF font not found in table"

let tableOfContents pdf fontname fontsize title bookmark dotleader =
  try
    update_pdf
      (Cpdftoc.typeset_table_of_contents ~process_struct_tree:!process_struct_trees ~dotleader ~font:(fontpack_of_fontname fontname) ~fontsize ~title ~bookmark (lookup_pdf pdf))
      (lookup_pdf pdf)
  with
    e -> handle_error "tableOfContents" e; err_unit

let _ = Callback.register "startGetBookmarkInfo" startGetBookmarkInfo
let _ = Callback.register "endGetBookmarkInfo" endGetBookmarkInfo
let _ = Callback.register "numberBookmarks" numberBookmarks
let _ = Callback.register "getBookmarkPage" getBookmarkPage
let _ = Callback.register "getBookmarkLevel" getBookmarkLevel
let _ = Callback.register "getBookmarkText" getBookmarkText
let _ = Callback.register "getBookmarkOpenStatus" getBookmarkOpenStatus
let _ = Callback.register "startSetBookmarkInfo" startSetBookmarkInfo
let _ = Callback.register "endSetBookmarkInfo" endSetBookmarkInfo
let _ = Callback.register "setBookmarkPage" setBookmarkPage
let _ = Callback.register "setBookmarkLevel" setBookmarkLevel
let _ = Callback.register "setBookmarkText" setBookmarkText
let _ = Callback.register "setBookmarkOpenStatus" setBookmarkOpenStatus
let _ = Callback.register "getBookmarksJSON" getBookmarksJSON
let _ = Callback.register "setBookmarksJSON" setBookmarksJSON
let _ = Callback.register "tableOfContents" tableOfContents

(* CHAPTER 7. Presentations *)
let presentation pdf range transition duration horizontal inward direction effect_duration =
  try
    let p = lookup_pdf pdf in
    let p' =
      Cpdfpresent.presentation
        (lookup_range pdf range)
        (if transition = "" then None else Some transition)
        (if duration < 0. then None else Some duration)
        horizontal inward direction effect_duration p
    in
      if p'.Pdf.major = 1 then p'.Pdf.minor <- max p'.Pdf.minor 1;
      update_pdf p' p
  with
    e -> handle_error "presentation" e; err_unit

let _ = Callback.register "presentation" presentation

(* CHAPTER 8. Logos, Watermarks and Stamps *)
let stampExtended pdf pdf2 range isover scale_stamp_to_fit pos1 pos2 pos3 relative_to_box =
  try
    update_pdf
      (Cpdfpage.stamp
         ~process_struct_tree:!process_struct_trees
         (check_box relative_to_box)
         (read_position pos1 pos2 pos3)
         false
         false
         !fast
         scale_stamp_to_fit
         isover
         (lookup_range pdf2 range)
         (lookup_pdf pdf)
         (lookup_pdf pdf2))
      (lookup_pdf pdf2)
  with
    e -> handle_error "stampExtended" e; err_unit

let stampOn pdf pdf2 range =
  stampExtended pdf pdf2 range true false bl0_1 bl0_2 bl0_3 "/MediaBox"

let stampUnder pdf pdf2 range =
  stampExtended pdf pdf2 range false false bl0_1 bl0_2 bl0_3 "/MediaBox"

let combinePages under over scale_to_fit underneath =
  try
    new_pdf
      (Cpdfpage.combine_pages
         ~process_struct_tree:!process_struct_trees !fast
         (lookup_pdf under) (lookup_pdf over) scale_to_fit underneath)
  with
    e -> handle_error "combinePages" e; err_int

let removeText pdf range =
  try
    update_pdf (Cpdfremovetext.removetext (lookup_range pdf range) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "removeText" e; err_unit

type font = Pdftext.standard_font

type color = {r: float; g: float ; b: float}

let rgb r g b = {r = r; g = g; b = b}


let rotation_of_int = function
  | 0 -> Cpdfaddtext.Rot0
  | 90 -> Cpdfaddtext.Rot90
  | 180 -> Cpdfaddtext.Rot180
  | 270 -> Cpdfaddtext.Rot270
  | n -> failwith (Printf.sprintf "bad text rotation %i: must be 0, 90, 180 or 270" n)

let addText_inner
  metrics pdf range text position linespacing bates bates_pad fontname fontsize color underneath
  relative_to_box outline opacity justification midline topline rotation url_border filename linewidth
=
  let newpdf =
    (Cpdfaddtext.addtexts
       linewidth (* linewidth *)
       outline (* outline *)
       !fast (* fast *)
       fontname (* font name *)
       (fontpack_of_fontname fontname) (* font pack *)
       bates (* bates number *)
       (if bates_pad > 0 then Some bates_pad else None) (* pad bates *)
       (Cpdfutil.RGB (color.r, color.g, color.b)) (* colour *)
       position (* position *)
       linespacing (* line spacing *)
       fontsize (* font size *)
       underneath (* underneath *)
       text (* text *)
       (Array.to_list range) (* page range *)
       (check_box relative_to_box) (* relative to box *)
       opacity (* opacity *)
       justification (* justification *)
       midline (* relative to midline *)
       topline (* relative to topline *)
       (rotation_of_int rotation) (* rotation *)
       filename (* file name *)
       "0 0" (* shift *)
       ~raw:false
       url_border (* URL border *)
       pdf (* pdf *))
  in
    if not metrics then
      begin
        pdf.Pdf.root <- newpdf.Pdf.root;
        pdf.Pdf.objects <- newpdf.Pdf.objects;
        pdf.Pdf.trailerdict <- newpdf.Pdf.trailerdict
      end

let addText
  metrics pdf range text pos f1 f2 linespace bates bates_pad font size r g b
  underneath relative_to_box outline opacity justification midline topline rotation url_border filename linewidth
=
  try
    addText_inner metrics (lookup_pdf pdf) (Array.of_list (lookup_range pdf range)) text (read_position f1 f2 pos)
    linespace bates bates_pad font size (rgb r g b) underneath relative_to_box outline opacity justification midline topline
    rotation url_border filename linewidth
  with
    e -> handle_error "addText" e; err_unit

let addRectangle pdf range w h pos f1 f2 r g b outline linewidth opacity relative_to_box underneath =
  try
    update_pdf
      (Cpdfaddtext.addrectangle
         !fast (Printf.sprintf "%f %f" w h) (Cpdfutil.RGB (r, g, b)) outline linewidth opacity
         (read_position f1 f2 pos) (check_box relative_to_box) underneath
         (lookup_range pdf range) (lookup_pdf pdf))
      (lookup_pdf pdf)
  with
    e -> handle_error "addRectangle" e; err_unit

let _ = Callback.register "addRectangle" addRectangle

let textWidth fontname text =
  try
    match Pdftext.standard_font_of_name ("/" ^ fontname) with
    | Some font -> Pdfstandard14.textwidth false Pdftext.WinAnsiEncoding font text
    | None -> failwith "textWidth: not a standard font"
  with
    e -> handle_error "textWidth" e; err_int

let _ = Callback.register "stampOn" stampOn
let _ = Callback.register "stampUnder" stampUnder
let _ = Callback.register "stampExtended" stampExtended
let _ = Callback.register "combinePages" combinePages
let _ = Callback.register "removeText" removeText
let _ = Callback.register "addText" addText
let _ = Callback.register "textWidth" textWidth

let addContent s before pdf range =
  try
    update_pdf (Cpdftweak.append_page_content s before !fast (lookup_range pdf range) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "addContent" e; err_unit

let _ = Callback.register "addContent" addContent

let stampAsXObject pdf range stamp_pdf =
  try
     let pdf', name = Cpdfxobject.stamp_as_xobject (lookup_pdf pdf) (lookup_range pdf range) (lookup_pdf stamp_pdf) in
     update_pdf pdf' (lookup_pdf pdf);
     name
  with
    e -> handle_error "stampAsXObject" e; err_string

let _ = Callback.register "stampAsXObject" stampAsXObject

(* CHAPTER 9. Multipage facilities *)
let impose pdf x y fit columns rtl btt center margin spacing linewidth =
  try
    update_pdf (Cpdfimpose.impose ~process_struct_tree:!process_struct_trees ~x ~y ~fit ~columns ~rtl ~btt ~center ~margin ~spacing ~linewidth ~fast:!fast (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "impose" e; err_unit

let twoUp pdf =
  try
    update_pdf (Cpdfimpose.twoup ~process_struct_tree:!process_struct_trees !fast (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "twoUp" e; err_unit

let twoUpStack pdf =
  try
    update_pdf (Cpdfimpose.twoup_stack ~process_struct_tree:!process_struct_trees !fast (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "twoUpStack" e; err_unit

let chop pdf range x y columns rtl btt =
  try
    update_pdf (Cpdfchop.chop ~x ~y ~columns ~btt ~rtl (lookup_pdf pdf) (lookup_range pdf range)) (lookup_pdf pdf)
  with
    e -> handle_error "chop" e; err_unit

let chopH pdf range columns y =
  try
    update_pdf (Cpdfchop.chop_hv ~is_h:true ~line:y ~columns (lookup_pdf pdf) (lookup_range pdf range)) (lookup_pdf pdf)
  with
    e -> handle_error "chopH" e; err_unit

let chopV pdf range columns x =
  try
    update_pdf (Cpdfchop.chop_hv ~is_h:false ~line:x ~columns (lookup_pdf pdf) (lookup_range pdf range)) (lookup_pdf pdf)
  with
    e -> handle_error "chopV" e; err_unit

let padBefore pdf range =
  try
    update_pdf (Cpdfpad.padbefore (lookup_range pdf range) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "padBefore" e; err_unit
 
let padAfter pdf range =
  try
    update_pdf (Cpdfpad.padafter (lookup_range pdf range) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "padAfter" e; err_unit

let padEvery pdf n =
  try
    let pdf = lookup_pdf pdf in
    let range =
      match keep (function m -> m mod n = 0) (ilist 1 (Pdfpage.endpage pdf)) with
      | [] -> []
      | l -> if last l = Pdfpage.endpage pdf then all_but_last l else l
    in
      update_pdf (Cpdfpad.padafter range pdf) pdf
  with
    e -> handle_error "padEvery" e; err_unit

let padMultiple pdf n =
  try
    update_pdf (Cpdfpad.padmultiple n (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "padMultiple" e; err_unit

let padMultipleBefore pdf n =
  try
    update_pdf (Cpdfpad.padmultiple (-n) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "padMultipleBefore" e; err_unit

let _ = Callback.register "twoUp" twoUp
let _ = Callback.register "twoUpStack" twoUpStack
let _ = Callback.register "impose" impose
let _ = Callback.register "padBefore" padBefore
let _ = Callback.register "padAfter" padAfter
let _ = Callback.register "padEvery" padEvery
let _ = Callback.register "padMultiple" padMultiple
let _ = Callback.register "padMultipleBefore" padMultipleBefore
let _ = Callback.register "chop" chop
let _ = Callback.register "chopH" chopH
let _ = Callback.register "chopV" chopV

(* CHAPTER 10. Annotations *)
(* Annotation subtypes are given in PDF syntax e.g "/Link /Highlight". The
   empty string means no filter. As with cpdf's command line, both lists are
   always given, since Cpdfannot only consults subtypes_no when subtypes is
   Some []. *)
let annotation_subtypes s =
  match String.trim s with
  | "" -> Some []
  | s ->
      match Pdfread.parse_single_object ("[" ^ s ^ "]") with
      | Pdf.Array l ->
          Some (map (function Pdf.Name n -> Cpdfannot.subtype_of_string n | _ -> failwith ("bad annotation subtypes " ^ s)) l)
      | _ -> failwith ("bad annotation subtypes " ^ s)

let annotationsJSON pdf range subtypes subtypes_no =
  try
    Pdfio.raw_of_bytes
      (Cpdfannot.get_annotations_json
         ?subtypes:(annotation_subtypes subtypes) ?subtypes_no:(annotation_subtypes subtypes_no)
         (lookup_pdf pdf) (lookup_range pdf range))
  with
    e -> handle_error "annotationsJSON" e; err_data

let removeAnnotations pdf range subtypes subtypes_no =
  try
    update_pdf
      (Cpdfannot.remove_annotations
         ?subtypes:(annotation_subtypes subtypes) ?subtypes_no:(annotation_subtypes subtypes_no)
         (lookup_range pdf range) (lookup_pdf pdf))
      (lookup_pdf pdf)
  with
    e -> handle_error "removeAnnotations" e; err_unit

let setAnnotationsJSON pdf data =
  try
    let i = Pdfio.input_of_bytes (Pdfio.bytes_of_raw data) in
      Cpdfannot.set_annotations_json (lookup_pdf pdf) i
  with
    e -> handle_error "setAnnotationsJSON" e; err_unit

let _ = Callback.register "annotationsJSON" annotationsJSON
let _ = Callback.register "removeAnnotations" removeAnnotations
let _ = Callback.register "setAnnotationsJSON" setAnnotationsJSON

let flattenAnnotations pdf range subtypes subtypes_no =
  try
    update_pdf
      (Cpdfannot.flatten
         ?subtypes:(annotation_subtypes subtypes) ?subtypes_no:(annotation_subtypes subtypes_no)
         (lookup_pdf pdf) (lookup_range pdf range))
      (lookup_pdf pdf)
  with
    e -> handle_error "flattenAnnotations" e; err_unit

let copyAnnotations from_pdf to_pdf range =
  try
    Cpdfannot.copy_annotations (lookup_range to_pdf range) (lookup_pdf from_pdf) (lookup_pdf to_pdf)
  with
    e -> handle_error "copyAnnotations" e; err_unit

(* Colours used by cpdf for redaction annotations by default. *)
let redaction_red = Cpdfutil.RGB (0.858826, 0.203918, 0.145096)

let addRedactionAnnotation pdf range minx miny maxx maxy overlay fontname fontsize =
  try
    update_pdf
      (Cpdfannot.add_annotation
         (minx, miny, maxx, maxy)
         ~fill_color:(Cpdfutil.RGB (0., 0., 0.))
         ~outline_color:redaction_red
         ~applied_opacity:1.
         ~overlay:(if overlay = "" then None else Some overlay)
         ~overlay_text_colour:redaction_red
         ~overlay_justification:Cpdfutil.LeftJustify
         ~overlay_repeat:false
         ~overlay_auto_size:false
         ~font:(fontpack_of_fontname fontname)
         ~fontsize
         ~text_opacity:1.
         ~linespacing:1.
         ~linewidth:1.
         ~outline:false
         (lookup_pdf pdf)
         (lookup_range pdf range))
      (lookup_pdf pdf)
  with
    e -> handle_error "addRedactionAnnotation" e; err_unit

let _ = Callback.register "flattenAnnotations" flattenAnnotations
let _ = Callback.register "copyAnnotations" copyAnnotations
let _ = Callback.register "addRedactionAnnotation" addRedactionAnnotation

(* CHAPTER 11. Document Information and Metadata *)

let isLinearized string =
  try
    let ch = open_in_bin string in
      try
        Pdfread.is_linearized (Pdfio.input_of_channel ch)
      with
        _ -> close_in ch; raise Exit
  with
    e -> handle_error "isLinearized" e; err_bool

let hasObjectStreams pdf =
  try
    length (list_of_hashtbl (lookup_pdf pdf).Pdf.objects.Pdf.object_stream_ids) > 0
  with
    e -> handle_error "hasObjectStreams" e; err_bool

let id1 pdf =
  try
    let pdf = lookup_pdf pdf in
      match Pdf.lookup_direct pdf "/ID" pdf.Pdf.trailerdict with
      | Some (Pdf.Array [Pdf.String s; _]) ->
          implode (rev (tl (rev (tl (explode (Pdfwrite.make_hex_pdf_string s))))))
      | _ -> ""
  with
    e -> handle_error "id1" e; err_string

let id2 pdf =
  try
    let pdf = lookup_pdf pdf in
      match Pdf.lookup_direct pdf "/ID" pdf.Pdf.trailerdict with
      | Some (Pdf.Array [_; Pdf.String s]) ->
          implode (rev (tl (rev (tl (explode (Pdfwrite.make_hex_pdf_string s))))))
      | _ -> ""
  with
    e -> handle_error "id2" e; err_string

let hasAcroForm pdf =
  try
    let pdf = lookup_pdf pdf in
      match Pdf.lookup_direct pdf "/Root" pdf.Pdf.trailerdict with
      | Some catalog ->
          begin match Pdf.lookup_direct pdf "/AcroForm" catalog with
          | Some _ -> true
          | _ -> false
          end
      | _ -> false
  with
    e -> handle_error "hasAcroForm" e; err_bool


let subformats = ref []

let startGetSubformats pdf =
  try
    subformats := Cpdfmetadata.determine_subformats (lookup_pdf pdf);
    length !subformats
  with
    e -> handle_error "startGetSubformats" e; err_int

let getSubformat n =
  try
    List.nth !subformats n
  with
    e -> handle_error "getSubformat" e; err_string

let endGetSubformats () =
  subformats := []

let _ = Callback.register "isLinearized" isLinearized
let _ = Callback.register "hasObjectStreams" hasObjectStreams 
let _ = Callback.register "id1" id1 
let _ = Callback.register "id2" id2 
let _ = Callback.register "hasAcroForm" hasAcroForm 
let _ = Callback.register "startGetSubformats" startGetSubformats 
let _ = Callback.register "getSubformat" getSubformat
let _ = Callback.register "endGetSubformats" endGetSubformats 

let fontinfo = ref [||]

(* Actually get the font info and store in an array. *)
let startGetFontInfo pdf =
  try
    fontinfo := Array.of_list (Cpdffont.list_fonts (lookup_pdf pdf) (ilist 1 (Pdfpage.endpage (lookup_pdf pdf))))
  with
    e -> handle_error "startGetFontInfo" e; err_unit

(* Throw the information away. *)
let endGetFontInfo () =
  try fontinfo := [||] with e -> handle_error "endGetFontInfo" e; err_unit

let numberFonts () =
  try Array.length !fontinfo with e -> handle_error "numberFonts" e; err_int

let getFontPage serial =
  try let x, _, _, _, _, _ = !fontinfo.(serial) in x with e -> handle_error "getFontPage" e; err_int

let getFontName serial =
  try let _, _, _, x, _, _ = !fontinfo.(serial) in x with e -> handle_error "getFontName" e; err_string

let getFontType serial =
  try let _, _, x, _, _, _ = !fontinfo.(serial) in x with e -> handle_error "getFontType" e; err_string

let getFontEncoding serial =
  try let _, _, _, _, x, _ = !fontinfo.(serial) in x with e -> handle_error "getFontEncoding" e; err_string

let fontsJSON pdf =
  try
    Pdfio.raw_of_bytes (Pdfio.bytes_of_string (Cpdfyojson.Safe.pretty_to_string (Cpdffont.json_fonts (lookup_pdf pdf) (ilist 1 (Pdfpage.endpage (lookup_pdf pdf))))))
  with
    e -> handle_error "fontsJSON" e; err_data

let _ = Callback.register "numberFonts" numberFonts
let _ = Callback.register "getFontPage" getFontPage
let _ = Callback.register "getFontName" getFontName
let _ = Callback.register "getFontType" getFontType
let _ = Callback.register "getFontEncoding" getFontEncoding
let _ = Callback.register "startGetFontInfo" startGetFontInfo
let _ = Callback.register "endGetFontInfo" endGetFontInfo
let _ = Callback.register "fontsJSON" fontsJSON

let removeFonts pdf =
  try update_pdf (Cpdffont.remove_fonts (lookup_pdf pdf)) (lookup_pdf pdf) with
    e -> handle_error "removeFonts" e; err_unit

(* Check that a font name, e.g "/F0", or a chain through xobjects, e.g
   "/X1/F0", exists on a page, since Cpdffont.copy_font silently copies a null
   object if it does not. *)
let font_exists pdf name pagenumber =
  let page = select pagenumber (Pdfpage.pages_of_pagetree pdf) in
  let rec find resources = function
    | [] -> false
    | [f] -> Pdf.lookup_chain pdf resources ["/Font"; "/" ^ f] <> None
    | x::xs ->
        match Pdf.lookup_chain pdf resources ["/XObject"; "/" ^ x; "/Resources"] with
        | Some r -> find r xs
        | None -> false
  in
    match String.split_on_char '/' name with
    | "" :: chain -> find page.Pdfpage.resources chain
    | _ -> false

let copyFont pdf_from pdf_to range page name =
  try
    let from = lookup_pdf pdf_from in
      if not (font_exists from name page) then
        failwith (Printf.sprintf "copyFont: font %s not found on page %i" name page);
      update_pdf
        (Cpdffont.copy_font from name page (lookup_range pdf_to range) (lookup_pdf pdf_to))
        (lookup_pdf pdf_to)
  with
    e -> handle_error "copyFont" e; err_unit

let _ = Callback.register "removeFonts" removeFonts
let _ = Callback.register "copyFont" copyFont

(* Missing (unembedded) fonts: (page, name, subtype, basefont, encoding) *)
let missingfonts = ref [||]

let startGetMissingFonts pdf range =
  try
    missingfonts :=
      Array.of_list (rev (Cpdffont.missing_fonts_return (lookup_pdf pdf) (lookup_range pdf range)));
    Array.length !missingfonts
  with
    e -> handle_error "startGetMissingFonts" e; err_int

let getMissingFontPage n =
  try let x, _, _, _, _ = !missingfonts.(n) in x with
    e -> handle_error "getMissingFontPage" e; err_int

let getMissingFontName n =
  try let _, x, _, _, _ = !missingfonts.(n) in x with
    e -> handle_error "getMissingFontName" e; err_string

let getMissingFontType n =
  try let _, _, x, _, _ = !missingfonts.(n) in x with
    e -> handle_error "getMissingFontType" e; err_string

let getMissingFontBaseFont n =
  try let _, _, _, x, _ = !missingfonts.(n) in x with
    e -> handle_error "getMissingFontBaseFont" e; err_string

let getMissingFontEncoding n =
  try let _, _, _, _, x = !missingfonts.(n) in x with
    e -> handle_error "getMissingFontEncoding" e; err_string

let endGetMissingFonts () =
  missingfonts := [||]

let _ = Callback.register "startGetMissingFonts" startGetMissingFonts
let _ = Callback.register "getMissingFontPage" getMissingFontPage
let _ = Callback.register "getMissingFontName" getMissingFontName
let _ = Callback.register "getMissingFontType" getMissingFontType
let _ = Callback.register "getMissingFontBaseFont" getMissingFontBaseFont
let _ = Callback.register "getMissingFontEncoding" getMissingFontEncoding
let _ = Callback.register "endGetMissingFonts" endGetMissingFonts

(* Like Cpdffont.embed_missing_fonts, but reporting failure as an error rather
   than exiting. *)
let embedMissingFonts infile outfile =
  try
    if !path_to_gs = "" then failwith "no path to gs: use cpdf_setToolPath";
    Cpdfutil.check_injectible infile;
    Cpdfutil.check_injectible outfile;
    let gscall =
      Filename.quote_command
        !path_to_gs
        ["-dQUIET"; "-dNOPAUSE"; "-sDEVICE=pdfwrite"; "-sOUTPUTFILE=" ^ outfile; "-dBATCH"; infile]
    in
      match Sys.command gscall with
      | 0 -> ()
      | n -> failwith (Printf.sprintf "gs failed with exit code %i" n)
  with
    e -> handle_error "embedMissingFonts" e; err_unit

(* Find a font on the given page by its resource name, e.g "/F0", or a chain
   through Form XObjects, e.g "/X1/F0", or failing that by its base font name,
   e.g "/Times-Italic", searching the page's fonts and then those of its Form
   XObjects. This mirrors Cpdffont.font_from_name in newer cpdf versions. *)
let font_of_name pdf fontname pagenumber =
  let resources = (select pagenumber (Pdfpage.pages_of_pagetree pdf)).Pdfpage.resources in
  let rec by_resource_name resources = function
    | [f] -> Pdf.lookup_chain pdf resources ["/Font"; "/" ^ f]
    | x::xs ->
        begin match Pdf.lookup_chain pdf resources ["/XObject"; "/" ^ x; "/Resources"] with
        | Some r -> by_resource_name r xs
        | None -> None
        end
    | [] -> None
  in
  let visited = Hashtbl.create 16 in
  let rec by_base_name resources =
    let values key =
      match Pdf.lookup_direct pdf key resources with
      | Some (Pdf.Dictionary d) -> map snd d
      | _ -> []
    in
      match
        List.find_opt
          (fun f -> Pdf.lookup_direct pdf "/BaseFont" f = Some (Pdf.Name fontname))
          (values "/Font")
      with
      | Some f -> Some f
      | None ->
          List.fold_left
            (fun found x ->
               match found with
               | Some _ -> found
               | None ->
                   let seen = match x with Pdf.Indirect i -> Hashtbl.mem visited i | _ -> false in
                     if seen then None else begin
                       (match x with Pdf.Indirect i -> Hashtbl.add visited i () | _ -> ());
                       match Pdf.lookup_direct pdf "/Resources" x with
                       | Some r -> by_base_name r
                       | None -> None
                     end)
            None
            (values "/XObject")
  in
  let found =
    match String.split_on_char '/' fontname with
    | "" :: chain ->
        begin match by_resource_name resources chain with
        | Some f -> Some f
        | None -> by_base_name resources
        end
    | _ -> None
  in
    match found with
    | Some f -> f
    | None -> failwith (Printf.sprintf "font %s not found on page %i" fontname pagenumber)

let extractFontFile pdf pagenumber fontname =
  try
    let pdf = lookup_pdf pdf in
    let font = font_of_name pdf fontname pagenumber in
    let fontfile =
      match Pdftext.read_font pdf font with
      | Pdftext.CIDKeyedFont (_, {Pdftext.cid_fontdescriptor = {Pdftext.fontfile = Some f}}, _)
      | Pdftext.SimpleFont {Pdftext.fontdescriptor = Some {Pdftext.fontfile = Some f}} -> f
      | _ -> failwith "font not embedded, or unsupported font"
    in
    let objnum =
      match fontfile with
      | Pdftext.FontFile i | Pdftext.FontFile2 i | Pdftext.FontFile3 i -> i
    in
      match Pdf.lookup_obj pdf objnum with
      | Pdf.Stream s as obj ->
          Pdfcodec.decode_pdfstream pdf obj;
          begin match s with
          | {contents = (_, Pdf.Got bytes)} -> Pdfio.raw_of_bytes bytes
          | _ -> failwith "could not read font file"
          end
      | _ -> failwith "font file is not a stream"
  with
    e -> handle_error "extractFontFile" e; err_data

let _ = Callback.register "embedMissingFonts" embedMissingFonts
let _ = Callback.register "extractFontFile" extractFontFile

(* The encoding table of a font, as cpdf -print-font-table: (code, unicode
   codepoint in hex, UTF8, unicode character name, glyph name) for each code
   which maps to a glyph. *)
let fonttable = ref [||]

let font_table pdf fontname pagenumber =
  let pdftextfont = Pdftext.read_font pdf (font_of_name pdf fontname pagenumber) in
  let charset =
    match pdftextfont with
    | Pdftext.SimpleFont {Pdftext.fontdescriptor = Some {Pdftext.charset = Some cs}} -> Some cs
    | _ -> None
  in
  let extractor = Pdftext.text_extractor_of_font_real pdftextfont in
  let unicodetable = Hashtbl.create 16000 in
    iter
      (fun x ->
         Hashtbl.add
           unicodetable
           (int_of_string ("0x" ^ x.Cpdfunicodedata.code_value))
           (x.Cpdfunicodedata.code_value,
            x.Cpdfunicodedata.character_name,
            x.Cpdfunicodedata.general_category = "Cc"))
      (Cpdfunicodedata.unicodedata ());
    option_map
      (fun code ->
         let str = (if Pdftext.is_twobyte pdftextfont then "\000" else "") ^ string_of_char (char_of_int code) in
         let codepoints = Pdftext.codepoints_of_text extractor str in
         let unicodenumber, unicodename, is_control =
           match codepoints with
           | [c] -> (try Hashtbl.find unicodetable c with Not_found -> "", "", false)
           | _ -> "***multiple", "***multiple", false
         in
         let utf8 = if is_control then "<nonprintable>" else Pdftext.utf8_of_codepoints codepoints in
         let glyphnames = fold_left ( ^ ) "" (Pdftext.glyphnames_of_text extractor str) in
         let is_in_charset s = match charset with None -> true | Some cs -> mem s cs in
           if glyphnames <> ".notdef" && is_in_charset glyphnames
             then Some (code, unicodenumber, utf8, unicodename, glyphnames)
             else None)
      (ilist 0 255)

let startGetFontTable pdf pagenumber fontname =
  try
    fonttable := Array.of_list (font_table (lookup_pdf pdf) fontname pagenumber);
    Array.length !fonttable
  with
    e -> handle_error "startGetFontTable" e; err_int

let getFontTableCode n =
  try let x, _, _, _, _ = !fonttable.(n) in x with
    e -> handle_error "getFontTableCode" e; err_int

let getFontTableUnicode n =
  try let _, x, _, _, _ = !fonttable.(n) in x with
    e -> handle_error "getFontTableUnicode" e; err_string

let getFontTableUTF8 n =
  try let _, _, x, _, _ = !fonttable.(n) in x with
    e -> handle_error "getFontTableUTF8" e; err_string

let getFontTableUnicodeName n =
  try let _, _, _, x, _ = !fonttable.(n) in x with
    e -> handle_error "getFontTableUnicodeName" e; err_string

let getFontTableGlyphName n =
  try let _, _, _, _, x = !fonttable.(n) in x with
    e -> handle_error "getFontTableGlyphName" e; err_string

let endGetFontTable () =
  fonttable := [||]

let _ = Callback.register "startGetFontTable" startGetFontTable
let _ = Callback.register "getFontTableCode" getFontTableCode
let _ = Callback.register "getFontTableUnicode" getFontTableUnicode
let _ = Callback.register "getFontTableUTF8" getFontTableUTF8
let _ = Callback.register "getFontTableUnicodeName" getFontTableUnicodeName
let _ = Callback.register "getFontTableGlyphName" getFontTableGlyphName
let _ = Callback.register "endGetFontTable" endGetFontTable

let getVersion pdf =
  try (lookup_pdf pdf).Pdf.minor with e -> handle_error "getVersion" e; err_int

let getMajorVersion pdf =
  try (lookup_pdf pdf).Pdf.major with e -> handle_error "getMajorVersion" e; err_int

let getTitle pdf =
  try
    Cpdfmetadata.get_info_utf8 (lookup_pdf pdf) "/Title"
  with
    e -> handle_error "getTitle" e; err_string

let getAuthor pdf =
  try
    Cpdfmetadata.get_info_utf8 (lookup_pdf pdf) "/Author"
  with
    e -> handle_error "getAuthor" e; err_string

let getSubject pdf =
  try
    Cpdfmetadata.get_info_utf8 (lookup_pdf pdf) "/Subject"
  with
    e -> handle_error "getSubject" e; err_string

let getKeywords pdf =
  try
    Cpdfmetadata.get_info_utf8 (lookup_pdf pdf) "/Keywords"
  with
    e -> handle_error "getKeywords" e; err_string

let getCreator pdf =
  try
    Cpdfmetadata.get_info_utf8 (lookup_pdf pdf) "/Creator"
  with
    e -> handle_error "getCreator" e; err_string

let getProducer pdf =
  try
    Cpdfmetadata.get_info_utf8 (lookup_pdf pdf) "/Producer"
  with
    e -> handle_error "getProducer" e; err_string

let getCreationDate pdf =
  try
    Cpdfmetadata.get_info_utf8 (lookup_pdf pdf) "/CreationDate"
  with
    e -> handle_error "getCreationDate" e; err_string

let getModificationDate pdf =
  try
    Cpdfmetadata.get_info_utf8 (lookup_pdf pdf) "/ModDate"
  with
    e -> handle_error "getModificationDate" e; err_string

let getTitleXMP pdf =
  try
    Cpdfmetadata.get_info_utf8 (lookup_pdf pdf) "/Title"
  with
    e -> handle_error "getTitleXMP" e; err_string

let getAuthorXMP pdf =
  try
    Cpdfmetadata.get_xmp_info (lookup_pdf pdf) "/Author"
  with
    e -> handle_error "getAuthorXMP" e; err_string

let getSubjectXMP pdf =
  try
    Cpdfmetadata.get_xmp_info (lookup_pdf pdf) "/Subject"
  with
    e -> handle_error "getSubjectXMP" e; err_string

let getKeywordsXMP pdf =
  try
    Cpdfmetadata.get_xmp_info (lookup_pdf pdf) "/Keywords"
  with
    e -> handle_error "getKeywordsXMP" e; err_string

let getCreatorXMP pdf =
  try
    Cpdfmetadata.get_xmp_info (lookup_pdf pdf) "/Creator"
  with
    e -> handle_error "getCreatorXMP" e; err_string

let getProducerXMP pdf =
  try
    Cpdfmetadata.get_xmp_info (lookup_pdf pdf) "/Producer"
  with
    e -> handle_error "getProducerXMP" e; err_string

let getCreationDateXMP pdf =
  try
    Cpdfmetadata.get_xmp_info (lookup_pdf pdf) "/CreationDate"
  with
    e -> handle_error "getCreationDateXMP" e; err_string

let getModificationDateXMP pdf =
  try
    Cpdfmetadata.get_xmp_info (lookup_pdf pdf) "/ModDate"
  with
    e -> handle_error "getModificationDateXMP" e; err_string

let getDateComponents str =
  try Pdfdate.date_of_string str with
    e -> handle_error "getDateComponents" e; err_date

let dateStringOfComponents year month day hour minute second hour_offset minute_offset =
  try
    Pdfdate.string_of_date
      {Pdfdate.year = year;
       Pdfdate.month = month;
       Pdfdate.day = day;
       Pdfdate.hour = hour;
       Pdfdate.minute = minute;
       Pdfdate.second = second;
       Pdfdate.hour_offset = hour_offset;
       Pdfdate.minute_offset = minute_offset}
  with
    e -> handle_error "dateStringOfComponents" e; err_string

let setVersion pdf version =
  try
    (lookup_pdf pdf).Pdf.minor <- version
  with
    e -> handle_error "setVersion" e; err_unit

let setFullVersion pdf major minor =
  try
    (lookup_pdf pdf).Pdf.major <- major;
    (lookup_pdf pdf).Pdf.minor <- minor
  with
    e -> handle_error "setFullVersion" e; err_unit

let setTitle pdf title =
  try
    let title = Pdftext.pdfdocstring_of_utf8 title in
      update_pdf (Cpdfmetadata.set_pdf_info ("/Title", Pdf.String title, 1) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "setTitle" e; err_unit

let setAuthor pdf author =
  try
    let author = Pdftext.pdfdocstring_of_utf8 author in
      update_pdf (Cpdfmetadata.set_pdf_info ("/Author", Pdf.String author, 0) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "setAuthor" e; err_unit

let setSubject pdf subject =
  try
    let subject = Pdftext.pdfdocstring_of_utf8 subject in
      update_pdf (Cpdfmetadata.set_pdf_info ("/Subject", Pdf.String subject, 1) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "setSubject" e; err_unit

let setKeywords pdf keywords =
  try
    let keywords = Pdftext.pdfdocstring_of_utf8 keywords in
      update_pdf (Cpdfmetadata.set_pdf_info ("/Keywords", Pdf.String keywords, 1) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "setKeywords" e; err_unit

let setCreator pdf creator =
  try
    let creator = Pdftext.pdfdocstring_of_utf8 creator in
      update_pdf (Cpdfmetadata.set_pdf_info ("/Creator", Pdf.String creator, 0) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "SetCreator" e; err_unit

let setProducer pdf producer =
  try      
    let producer = Pdftext.pdfdocstring_of_utf8 producer in
      update_pdf (Cpdfmetadata.set_pdf_info ("/Producer", Pdf.String producer, 0) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "setProducer" e; err_unit

let setCreationDate pdf date =
  try
    let date = Pdftext.pdfdocstring_of_utf8 date in
      update_pdf (Cpdfmetadata.set_pdf_info ("/CreationDate", Pdf.String (Cpdfmetadata.expand_date date), 0) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "setCreationDate" e; err_unit

let setModificationDate pdf date =
  try
    let date = Pdftext.pdfdocstring_of_utf8 date in
      update_pdf (Cpdfmetadata.set_pdf_info ("/ModDate", Pdf.String (Cpdfmetadata.expand_date date), 0) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "setModificationDate" e; err_unit

let markTrapped pdf =
  try
    update_pdf (Cpdfmetadata.set_pdf_info ("/Trapped", Pdf.Boolean true, 3) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "markTrapped" e; err_unit

let markUntrapped pdf =
  try
    update_pdf (Cpdfmetadata.set_pdf_info ("/Trapped", Pdf.Boolean false, 3) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "markUntrapped" e; err_unit

let setTitleXMP pdf title =
  try
    let title = Pdftext.pdfdocstring_of_utf8 title in
      update_pdf (Cpdfmetadata.set_pdf_info ~xmp_just_set:true ("/Title", Pdf.String title, 1) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "setTitle" e; err_unit

let setAuthorXMP pdf author =
  try
    let author = Pdftext.pdfdocstring_of_utf8 author in
      update_pdf (Cpdfmetadata.set_pdf_info ~xmp_just_set:true ("/Author", Pdf.String author, 0) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "setAuthor" e; err_unit

let setSubjectXMP pdf subject =
  try
    let subject = Pdftext.pdfdocstring_of_utf8 subject in
      update_pdf (Cpdfmetadata.set_pdf_info ~xmp_just_set:true ("/Subject", Pdf.String subject, 1) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "setSubject" e; err_unit

let setKeywordsXMP pdf keywords =
  try
    let keywords = Pdftext.pdfdocstring_of_utf8 keywords in
      update_pdf (Cpdfmetadata.set_pdf_info ~xmp_just_set:true ("/Keywords", Pdf.String keywords, 1) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "setKeywords" e; err_unit

let setCreatorXMP pdf creator =
  try
    let creator = Pdftext.pdfdocstring_of_utf8 creator in
      update_pdf (Cpdfmetadata.set_pdf_info ~xmp_just_set:true ("/Creator", Pdf.String creator, 0) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "SetCreator" e; err_unit

let setProducerXMP pdf producer =
  try      
    let producer = Pdftext.pdfdocstring_of_utf8 producer in
      update_pdf (Cpdfmetadata.set_pdf_info ~xmp_just_set:true ("/Producer", Pdf.String producer, 0) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "setProducer" e; err_unit

let setCreationDateXMP pdf date =
  try
    let date = Pdftext.pdfdocstring_of_utf8 date in
      update_pdf (Cpdfmetadata.set_pdf_info ~xmp_just_set:true ("/CreationDate", Pdf.String (Cpdfmetadata.expand_date date), 0) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "setCreationDate" e; err_unit

let setModificationDateXMP pdf date =
  try
    let date = Pdftext.pdfdocstring_of_utf8 date in
      update_pdf (Cpdfmetadata.set_pdf_info ~xmp_just_set:true ("/ModDate", Pdf.String (Cpdfmetadata.expand_date date), 0) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "setModificationDate" e; err_unit

let markTrappedXMP pdf =
  try
    update_pdf (Cpdfmetadata.set_pdf_info ~xmp_just_set:true ("/Trapped", Pdf.Boolean true, 3) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "markTrapped" e; err_unit

let markUntrappedXMP pdf =
  try
    update_pdf (Cpdfmetadata.set_pdf_info ~xmp_just_set:true ("/Trapped", Pdf.Boolean false, 3) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "markUntrapped" e; err_unit

type layout =
  | SinglePage
  | OneColumn
  | TwoColumnLeft
  | TwoColumnRight
  | TwoPageLeft
  | TwoPageRight

let string_of_layout = function
  | SinglePage -> "SinglePage"
  | OneColumn -> "OneColumn"
  | TwoColumnLeft -> "TwoColumnLeft"
  | TwoColumnRight -> "TwoColumnRight"
  | TwoPageLeft -> "TwoPageLeft"
  | TwoPageRight -> "TwoPageRight"

let getPageLayout pdf =
  try
    match Cpdfmetadata.get_catalog_item "/PageLayout" (lookup_pdf pdf) with
    | "SinglePage" -> 0
    | "OneColumn" -> 1
    | "TwoColumnLeft" -> 2
    | "TwoColumnRight" -> 3
    | "TwoPageLeft" -> 4
    | "TwoPageRight" -> 5
    | _ -> 0
  with
    e -> handle_error "getPageLayout" e; err_int

let setPageLayout pdf layout =
  try
    let layout =
      match layout with
      | 0 -> SinglePage
      | 1 -> OneColumn
      | 2 -> TwoColumnLeft
      | 3 -> TwoColumnRight
      | 4 -> TwoPageLeft
      | 5 -> TwoPageRight
      | _ -> failwith "setPageLayout"
    in
      update_pdf (Cpdfmetadata.set_page_layout (lookup_pdf pdf) (string_of_layout layout)) (lookup_pdf pdf)
  with
    e -> handle_error "setPageLayout" e; err_unit

type pagemode =
  | UseNone
  | UseOutlines
  | UseThumbs
  | FullScreen
  | UseOC
  | UseAttachments

let string_of_mode = function
  | UseNone -> "UseNone"
  | UseOutlines -> "UseOutlines"
  | UseThumbs -> "UseThumbs"
  | FullScreen -> "FullScreen"
  | UseOC -> "UseOC"
  | UseAttachments -> "UseAttachments"

let getPageMode pdf =
  try
    match Cpdfmetadata.get_catalog_item "/PageMode" (lookup_pdf pdf) with
    | "UseNone" -> 0
    | "UseOutlines" -> 1
    | "UseThumbs" -> 2
    | "FullScreen" -> 3
    | "UseOC" -> 4
    | "UseAttachments" -> 5
    | _ -> 0
  with
    e -> handle_error "getPageMode" e; err_int

let setPageMode pdf mode =
  try
    let mode =
      match mode with
      | 0 -> UseNone
      | 1 -> UseOutlines
      | 2 -> UseThumbs
      | 3 -> FullScreen
      | 4 -> UseOC
      | 5 -> UseAttachments
      | _ -> failwith "setPageMode"
    in
      update_pdf (Cpdfmetadata.set_page_mode (lookup_pdf pdf) (string_of_mode mode)) (lookup_pdf pdf)
  with
    e -> handle_error "setPageMode" e; err_unit

let hideToolbar pdf b =
  try
    update_pdf (Cpdfmetadata.set_viewer_preference ("/HideToolbar", Pdf.Boolean b, 0) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "hideToolbar" e; err_unit

let getHideToolbar pdf =
  try
    match Cpdfmetadata.get_viewer_pref_item "/HideToolbar" (lookup_pdf pdf) with
    | "true" -> true
    | _ -> false
  with
    e -> handle_error "getHideToolbar" e; err_bool

let hideMenubar pdf b =
  try
    update_pdf (Cpdfmetadata.set_viewer_preference ("/HideMenubar", Pdf.Boolean b, 0) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "hideMenubar" e; err_unit

let getHideMenubar pdf =
  try
    match Cpdfmetadata.get_viewer_pref_item "/HideMenubar" (lookup_pdf pdf) with
    | "true" -> true
    | _ -> false
  with
    e -> handle_error "getHideMenubar" e; err_bool

let hideWindowUi pdf b =
  try
    update_pdf (Cpdfmetadata.set_viewer_preference ("/HideWindowUI", Pdf.Boolean b, 0) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "hideWindowUi" e; err_unit

let getHideWindowUi pdf =
  try
    match Cpdfmetadata.get_viewer_pref_item "/HideWindowUI" (lookup_pdf pdf) with
    | "true" -> true
    | _ -> false
  with
    e -> handle_error "getHideWindowUi" e; err_bool

let fitWindow pdf b =
  try
    update_pdf (Cpdfmetadata.set_viewer_preference ("/FitWindow", Pdf.Boolean b, 0) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "fitWindow" e; err_unit

let getFitWindow pdf =
  try
    match Cpdfmetadata.get_viewer_pref_item "/FitWindow" (lookup_pdf pdf) with
    | "true" -> true
    | _ -> false
  with
    e -> handle_error "getFitWindow" e; err_bool

let centerWindow pdf b =
  try
    update_pdf (Cpdfmetadata.set_viewer_preference ("/CenterWindow", Pdf.Boolean b, 0) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "centerWindow" e; err_unit

let getCenterWindow pdf =
  try
    match Cpdfmetadata.get_viewer_pref_item "/CenterWindow" (lookup_pdf pdf) with
    | "true" -> true
    | _ -> false
  with
    e -> handle_error "getCenterWindow" e; err_bool

let displayDocTitle pdf b =
  try
    update_pdf (Cpdfmetadata.set_viewer_preference ("/DisplayDocTitle", Pdf.Boolean b, 0) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "displayDocTitle" e; err_unit

let getDisplayDocTitle pdf =
  try
    match Cpdfmetadata.get_viewer_pref_item "/DisplayDocTitle" (lookup_pdf pdf) with
    | "true" -> true
    | _ -> false
  with
    e -> handle_error "getDisplayDocTitle" e; err_bool

let getNonFullScreenPageMode pdf =
  try
    match Cpdfmetadata.get_viewer_pref_item "/NonFullScreenPageMode" (lookup_pdf pdf) with
    | "UseNone" -> 0
    | "UseOutlines" -> 1
    | "UseThumbs" -> 2
    | "UseOC" -> 4
    | "UseAttachments" -> 5
    | _ -> 0
  with
    e -> handle_error "getNonFullScreenPageMode" e; err_int

let nonFullScreenPageMode pdf mode =
  try
    let mode =
      match mode with
      | 0 -> UseNone
      | 1 -> UseOutlines
      | 2 -> UseThumbs
      | 3 -> FullScreen
      | 4 -> UseOC
      | 5 -> UseAttachments
      | _ -> UseNone
    in
      update_pdf (Cpdfmetadata.set_non_full_screen_page_mode (lookup_pdf pdf) (string_of_mode mode)) (lookup_pdf pdf)
  with
    e -> handle_error "nonFullScreenPageMode" e; err_unit

let openAtPage pdf fit pagenum =
  try
    update_pdf (Cpdfmetadata.set_open_action (lookup_pdf pdf) fit pagenum) (lookup_pdf pdf)
  with
    e -> handle_error "openAtPage" e; err_unit

let openAtPageCustom pdf dest =
  try
    update_pdf (Cpdfmetadata.set_open_action ~dest (lookup_pdf pdf) false 1) (lookup_pdf pdf)
  with
    e -> handle_error "openAtPageCustom" e; err_unit

let setMetadataFromFile pdf filename =
  try
    update_pdf (Cpdfmetadata.set_metadata false filename (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "setMetadataFromFile" e; err_unit

let setMetadataFromByteArray pdf bytes =
  try
    update_pdf (Cpdfmetadata.set_metadata_from_bytes false (Pdfio.bytes_of_raw bytes) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "setMetadataFromByteArray" e; err_unit

let getMetadata pdf =
  try
    match Cpdfmetadata.get_metadata (lookup_pdf pdf) with
      None -> err_data
    | Some data -> Pdfio.raw_of_bytes data
  with
    e -> handle_error "getMetadata" e; err_data

let removeMetadata pdf =
  try
    update_pdf (Cpdfmetadata.remove_metadata (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "removeMetadata" e; err_unit

let createMetadata pdf =
  try
    update_pdf (Cpdfmetadata.create_metadata (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "createMetadata" e; err_unit

let setMetadataDate pdf date =
  try
    update_pdf (Cpdfmetadata.set_metadata_date (lookup_pdf pdf) date) (lookup_pdf pdf)
  with
    e -> handle_error "setMetadataDate" e; err_unit

let hasBox pdf pagenumber boxname =
  try Cpdfpage.hasbox (lookup_pdf pdf) pagenumber boxname with
    e -> handle_error "hasBox" e; err_bool

let getPageRotation pdf pagenumber =
  try 
    let pages = Pdfpage.pages_of_pagetree (lookup_pdf pdf) in
      Pdfpage.int_of_rotation (List.nth pages (pagenumber - 1)).Pdfpage.rotate
  with
    e -> handle_error "getPageRotation" e; err_int

let numAnnots pdf pagenumber =
  try 
    let pages = Pdfpage.pages_of_pagetree (lookup_pdf pdf) in
    let page = List.nth pages (pagenumber - 1) in
      match Pdf.lookup_direct (lookup_pdf pdf) "/Annots" page.Pdfpage.rest with
      | Some (Pdf.Array a) -> length a
      | _ -> 0
  with
    e -> handle_error "numAnnots" e; err_int

type box =
  {minx : float;
   maxx : float;
   miny : float;
   maxy : float}

type page_info =
  {pimediabox : box;
   cropbox : box;
   bleedbox : box;
   artbox : box;
   trimbox : box}

let getPageInfo pdf =
  Array.of_list
    (map
       (function (page : Pdfpage.t) ->
         let m_minx, m_miny, m_maxx, m_maxy =
           match page.Pdfpage.mediabox with
           | Pdf.Array [a; b; c; d] ->
               Pdf.getnum pdf a, Pdf.getnum pdf b, Pdf.getnum pdf c, Pdf.getnum pdf d
           | _ -> 0., 0., 0., 0.
         in
           let c_minx, c_miny, c_maxx, c_maxy =
             match Pdf.lookup_direct pdf "/CropBox" page.Pdfpage.rest with
             | Some (Pdf.Array [a; b; c; d]) ->
                 Pdf.getnum pdf a, Pdf.getnum pdf b, Pdf.getnum pdf c, Pdf.getnum pdf d
             | _ -> m_minx, m_miny, m_maxx, m_maxy
           in
             let getotherbox name =
               match Pdf.lookup_direct pdf name page.Pdfpage.rest with
                 | Some (Pdf.Array [a; b; c; d]) ->
                     Pdf.getnum pdf a, Pdf.getnum pdf b, Pdf.getnum pdf c, Pdf.getnum pdf d
                 | _ -> c_minx, c_miny, c_maxx, c_maxy
             in
             let t_minx, t_miny, t_maxx, t_maxy = getotherbox "/TrimBox"
             in let a_minx, a_miny, a_maxx, a_maxy = getotherbox "/ArtBox"
             in let b_minx, b_miny, b_maxx, b_maxy = getotherbox "/BleedBox"
             in
               {pimediabox = {minx = m_minx; maxx = m_maxx; miny = m_miny; maxy = m_maxy};
                cropbox = {minx = c_minx; maxx = c_maxx; miny = c_miny; maxy = c_maxy};
                trimbox = {minx = t_minx; maxx = t_maxx; miny = t_miny; maxy = t_maxy};
                artbox = {minx = a_minx; maxx = a_maxx; miny = a_miny; maxy = a_maxy};
                bleedbox = {minx = b_minx; maxx = b_maxx; miny = b_miny; maxy = b_maxy}}
       )
       (Pdfpage.pages_of_pagetree pdf))

let getMediaBox pdf pagenumber =
  try 
    let box =
      (getPageInfo (lookup_pdf pdf)).(pagenumber - 1).pimediabox
    in
      box.minx, box.maxx, box.miny, box.maxy
  with
    e -> handle_error "getMediaBox" e; err_box

let getCropBox pdf pagenumber =
  try
    let box =
      (getPageInfo (lookup_pdf pdf)).(pagenumber - 1).cropbox
    in
      box.minx, box.maxx, box.miny, box.maxy
  with
    e -> handle_error "getCropBox" e; err_box

let getTrimBox pdf pagenumber =
  try
    let box =
      (getPageInfo (lookup_pdf pdf)).(pagenumber - 1).trimbox
    in
      box.minx, box.maxx, box.miny, box.maxy
  with
    e -> handle_error "getTrimBox" e; err_box

let getArtBox pdf pagenumber =
  try
    let box =
      (getPageInfo (lookup_pdf pdf)).(pagenumber - 1).artbox
    in
      box.minx, box.maxx, box.miny, box.maxy
  with
    e -> handle_error "getArtBox" e; err_box

let getBleedBox pdf pagenumber =
  try
    let box =
      (getPageInfo (lookup_pdf pdf)).(pagenumber - 1).bleedbox
    in
      box.minx, box.maxx, box.miny, box.maxy
  with
    e -> handle_error "getBleedBox" e; err_box

let setArtBox pdf range minx maxx miny maxy =
  try
    update_pdf (Cpdfpage.setBox "/ArtBox" minx maxx miny maxy (lookup_pdf pdf) (lookup_range pdf range)) (lookup_pdf pdf)
  with
    e -> handle_error "setArtBox" e; err_unit

let setBleedBox pdf range minx maxx miny maxy =
  try
    update_pdf (Cpdfpage.setBox "/BleedBox" minx maxx miny maxy (lookup_pdf pdf) (lookup_range pdf range)) (lookup_pdf pdf)
  with
    e -> handle_error "setBleedBox" e; err_unit

let setTrimBox pdf range minx maxx miny maxy =
  try
    update_pdf (Cpdfpage.setBox "/TrimBox" minx maxx miny maxy (lookup_pdf pdf) (lookup_range pdf range)) (lookup_pdf pdf)
  with
    e -> handle_error "setTrimBox" e; err_unit

let setCropBox pdf range minx maxx miny maxy =
  try
    update_pdf (Cpdfpage.setBox "/CropBox" minx maxx miny maxy (lookup_pdf pdf) (lookup_range pdf range)) (lookup_pdf pdf)
  with
    e -> handle_error "setCropBox" e; err_unit

let pageInfoJSON pdf =
  try
    Pdfio.raw_of_bytes (Pdfio.bytes_of_string (Cpdfyojson.Safe.pretty_to_string (Cpdfpage.json_page_info (lookup_pdf pdf) (ilist 1 (Pdfpage.endpage (lookup_pdf pdf))) Pdfunits.PdfPoint)))
  with
    e -> handle_error "pageInfoJSON" e; err_data

let compositionJSON filesize pdf =
  try
    Pdfio.raw_of_bytes (Cpdfcomposition.show_composition_json_blob filesize (lookup_pdf pdf))
  with
    e -> handle_error "compositionJSON" e; err_data

let _ = Callback.register "getVersion" getVersion
let _ = Callback.register "getMajorVersion" getMajorVersion
let _ = Callback.register "getTitle" getTitle
let _ = Callback.register "getAuthor" getAuthor
let _ = Callback.register "getSubject" getSubject
let _ = Callback.register "getKeywords" getKeywords
let _ = Callback.register "getCreator" getCreator
let _ = Callback.register "getProducer" getProducer
let _ = Callback.register "getCreationDate" getCreationDate
let _ = Callback.register "getModificationDate" getModificationDate
let _ = Callback.register "getTitleXMP" getTitleXMP
let _ = Callback.register "getAuthorXMP" getAuthorXMP
let _ = Callback.register "getSubjectXMP" getSubjectXMP
let _ = Callback.register "getKeywordsXMP" getKeywordsXMP
let _ = Callback.register "getCreatorXMP" getCreatorXMP
let _ = Callback.register "getProducerXMP" getProducerXMP
let _ = Callback.register "getCreationDateXMP" getCreationDateXMP
let _ = Callback.register "getModificationDateXMP" getModificationDateXMP
let _ = Callback.register "getDateComponents" getDateComponents
let _ = Callback.register "dateStringOfComponents" dateStringOfComponents
let _ = Callback.register "setVersion" setVersion
let _ = Callback.register "setFullVersion" setFullVersion
let _ = Callback.register "setTitle" setTitle
let _ = Callback.register "setAuthor" setAuthor
let _ = Callback.register "setSubject" setSubject
let _ = Callback.register "setKeywords" setKeywords
let _ = Callback.register "setCreator" setCreator
let _ = Callback.register "setProducer" setProducer
let _ = Callback.register "setCreationDate" setCreationDate
let _ = Callback.register "setModificationDate" setModificationDate
let _ = Callback.register "markTrapped" markTrapped
let _ = Callback.register "markUntrapped" markUntrapped
let _ = Callback.register "setTitleXMP" setTitleXMP
let _ = Callback.register "setAuthorXMP" setAuthorXMP
let _ = Callback.register "setSubjectXMP" setSubjectXMP
let _ = Callback.register "setKeywordsXMP" setKeywordsXMP
let _ = Callback.register "setCreatorXMP" setCreatorXMP
let _ = Callback.register "setProducerXMP" setProducerXMP
let _ = Callback.register "setCreationDateXMP" setCreationDateXMP
let _ = Callback.register "setModificationDateXMP" setModificationDateXMP
let _ = Callback.register "markTrappedXMP" markTrappedXMP
let _ = Callback.register "markUntrappedXMP" markUntrappedXMP
let _ = Callback.register "getPageMode" getPageMode
let _ = Callback.register "setPageMode" setPageMode
let _ = Callback.register "getPageLayout" getPageLayout
let _ = Callback.register "setPageLayout" setPageLayout
let _ = Callback.register "hasBox" hasBox
let _ = Callback.register "numAnnots" numAnnots
let _ = Callback.register "getPageRotation" getPageRotation
let _ = Callback.register "getMediaBox" getMediaBox
let _ = Callback.register "getCropBox" getCropBox
let _ = Callback.register "getArtBox" getArtBox
let _ = Callback.register "getTrimBox" getTrimBox
let _ = Callback.register "getBleedBox" getBleedBox
let _ = Callback.register "setArtBox" setArtBox
let _ = Callback.register "setCropBox" setCropBox
let _ = Callback.register "setTrimBox" setTrimBox
let _ = Callback.register "setBleedBox" setBleedBox
let _ = Callback.register "hideToolbar" hideToolbar
let _ = Callback.register "getHideToolbar" getHideToolbar
let _ = Callback.register "hideMenubar" hideMenubar
let _ = Callback.register "getHideMenubar" getHideMenubar
let _ = Callback.register "hideWindowUi" hideWindowUi
let _ = Callback.register "getHideWindowUi" getHideWindowUi
let _ = Callback.register "fitWindow" fitWindow
let _ = Callback.register "getFitWindow" getFitWindow
let _ = Callback.register "centerWindow" centerWindow
let _ = Callback.register "getCenterWindow" getCenterWindow
let _ = Callback.register "displayDocTitle" displayDocTitle
let _ = Callback.register "getDisplayDocTitle" getDisplayDocTitle
let _ = Callback.register "nonFullScreenPageMode" nonFullScreenPageMode
let _ = Callback.register "getNonFullScreenPageMode" getNonFullScreenPageMode
let _ = Callback.register "openAtPage" openAtPage
let _ = Callback.register "openAtPageCustom" openAtPageCustom
let _ = Callback.register "setMetadataFromFile" setMetadataFromFile
let _ = Callback.register "removeMetadata" removeMetadata
let _ = Callback.register "createMetadata" createMetadata
let _ = Callback.register "setMetadataDate" setMetadataDate
let _ = Callback.register "setMetadataFromByteArray" setMetadataFromByteArray
let _ = Callback.register "getMetadata" getMetadata
let _ = Callback.register "pageInfoJSON" pageInfoJSON
let _ = Callback.register "compositionJSON" compositionJSON

let setLanguage pdf language =
  try Cpdfmetadata.set_language (lookup_pdf pdf) language with
    e -> handle_error "setLanguage" e; err_unit

let getLanguage pdf =
  try
    match Cpdfmetadata.language (lookup_pdf pdf) with Some l -> l | None -> ""
  with
    e -> handle_error "getLanguage" e; err_string

let removeAllMetadata pdf =
  try update_pdf (Cpdfmetadata.remove_all_metadata (lookup_pdf pdf)) (lookup_pdf pdf) with
    e -> handle_error "removeAllMetadata" e; err_unit

let addPageLabelsJSON pdf data =
  try
    let json = Cpdfyojson.Safe.from_string (Pdfio.string_of_bytes (Pdfio.bytes_of_raw data)) in
      Cpdfpagelabels.add_page_labels_json (lookup_pdf pdf) json
  with
    e -> handle_error "addPageLabelsJSON" e; err_unit

(* Basic digital signature information, as JSON. Follows the -sig-info
   implementation in cpdfcommand.ml. *)
let signatureInfoJSON pdf =
  try
    let pdf = lookup_pdf pdf in
    let name_or_empty d k =
      match Pdf.lookup_direct pdf k d with Some (Pdf.Name n) -> n | _ -> ""
    in
    let sigs = ref [] in
      Pdf.objiter
        (fun _ obj ->
           match Pdf.lookup_direct pdf "/FT" obj with
           | Some (Pdf.Name "/Sig") ->
               begin match Pdf.lookup_direct pdf "/V" obj with
               | Some d ->
                   let sigtype = match name_or_empty d "/Type" with "" -> "Sig" | n -> n in
                   let signame =
                     match Pdf.lookup_direct pdf "/Name" d with
                     | Some (Pdf.String s) -> (try Pdftext.utf8_of_pdfdocstring s with _ -> "")
                     | _ -> ""
                   in
                     sigs :=
                       `Assoc [("/Type", `String sigtype);
                               ("/Filter", `String (name_or_empty d "/Filter"));
                               ("/SubFilter", `String (name_or_empty d "/SubFilter"));
                               ("/Name", `String signame)]
                       :: !sigs
               | None -> ()
               end
           | _ -> ())
        pdf;
      Pdfio.raw_of_bytes (Pdfio.bytes_of_string (Cpdfyojson.Safe.pretty_to_string (`List (rev !sigs))))
  with
    e -> handle_error "signatureInfoJSON" e; err_data

let _ = Callback.register "setLanguage" setLanguage
let _ = Callback.register "getLanguage" getLanguage
let _ = Callback.register "removeAllMetadata" removeAllMetadata
let _ = Callback.register "addPageLabelsJSON" addPageLabelsJSON
let _ = Callback.register "signatureInfoJSON" signatureInfoJSON

(* CHAPTER 12. File Attachments *)
let attachFile filename pdf =
  try
    update_pdf
      (Cpdfattach.attach_file false None (lookup_pdf pdf) None None filename)
      (lookup_pdf pdf);
  with
    e -> handle_error "attachFile" e; err_unit

let attachFileFromMemory rawbytes filename pdf =
  try
    update_pdf
      (Cpdfattach.attach_file ~memory:(Pdfio.bytes_of_raw rawbytes) false None (lookup_pdf pdf) None None filename)
      (lookup_pdf pdf)
  with
    e -> handle_error "attachFileFromMemory" e; err_unit

let attachFileToPage filename pdf pagenumber =
  try
    update_pdf
      (Cpdfattach.attach_file false (Some pagenumber) (lookup_pdf pdf) None None filename)
      (lookup_pdf pdf)
  with
    e -> handle_error "attachFileToPage" e; err_unit

let attachFileToPageFromMemory rawbytes filename pdf pagenumber =
  try
    update_pdf
      (Cpdfattach.attach_file ~memory:(Pdfio.bytes_of_raw rawbytes) false (Some pagenumber) (lookup_pdf pdf) None None filename)
      (lookup_pdf pdf)
  with
    e -> handle_error "attachFileToPageFromMemory" e; err_unit

let removeAttachedFiles pdf =
  try
    update_pdf (Cpdfattach.remove_attached_files (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "removeAttachedFiles" e; err_unit

let attachments = ref []

let startGetAttachments pdf =
  try
    attachments := Cpdfattach.list_attached_files (lookup_pdf pdf)
  with
    e -> handle_error "startGetAttachments" e; err_unit

let endGetAttachments () =
  try attachments := [] with
    e -> handle_error "endGetAttachments" e; err_unit

let numberGetAttachments () =
  try length !attachments with e -> handle_error "numberGetAttachments" e; err_int

let getAttachmentName serial =
  try
    (select (serial + 1) !attachments).Cpdfattach.name
  with e ->
    handle_error "getAttachmentName" e; err_string

let getAttachmentPage serial =
  try
    (select (serial + 1) !attachments).Cpdfattach.pagenumber
  with e ->
    handle_error "getAttachmentPage" e; err_int

let getAttachmentData serial =
  try
    Pdfio.raw_of_bytes
      ((select (serial + 1) !attachments).Cpdfattach.data ())
  with e ->
    handle_error "getAttachmentData" e; err_data

let _ = Callback.register "attachFile" attachFile
let _ = Callback.register "attachFileToPage" attachFileToPage
let _ = Callback.register "attachFileFromMemory" attachFileFromMemory
let _ = Callback.register "attachFileToPageFromMemory" attachFileToPageFromMemory
let _ = Callback.register "removeAttachedFiles" removeAttachedFiles
let _ = Callback.register "startGetAttachments" startGetAttachments
let _ = Callback.register "endGetAttachments" endGetAttachments
let _ = Callback.register "numberGetAttachments" numberGetAttachments
let _ = Callback.register "getAttachmentName" getAttachmentName
let _ = Callback.register "getAttachmentPage" getAttachmentPage
let _ = Callback.register "getAttachmentData" getAttachmentData

let attachFileExtended filename pdf pagenumber relationship description =
  try
    update_pdf
      (Cpdfattach.attach_file
         false
         (if pagenumber < 1 then None else Some pagenumber)
         (lookup_pdf pdf)
         (if relationship = "" then None else Some relationship)
         (if description = "" then None else Some description)
         filename)
      (lookup_pdf pdf)
  with
    e -> handle_error "attachFileExtended" e; err_unit

let getAttachmentDescription serial =
  try
    match (select (serial + 1) !attachments).Cpdfattach.description with
    | Some d -> d
    | None -> ""
  with e ->
    handle_error "getAttachmentDescription" e; err_string

let getAttachmentRelationship serial =
  try
    match (select (serial + 1) !attachments).Cpdfattach.relationship with
    | Some r -> r
    | None -> ""
  with e ->
    handle_error "getAttachmentRelationship" e; err_string

let _ = Callback.register "attachFileExtended" attachFileExtended
let _ = Callback.register "getAttachmentDescription" getAttachmentDescription
let _ = Callback.register "getAttachmentRelationship" getAttachmentRelationship

(* The JSON format is that of cpdf -list-attached-files -json, with the data
   included if include_data is true. *)
let attachmentsJSON pdf include_data =
  try
    let json_of_attachment a =
      let string_or_null = function None -> `Null | Some s -> `String s in
      `Assoc
        ([("Page", `Int a.Cpdfattach.pagenumber);
          ("Name", `String a.Cpdfattach.name);
          ("Description", string_or_null a.Cpdfattach.description);
          ("Relationship", string_or_null a.Cpdfattach.relationship)]
         @
         if include_data then [("Data", `String (Pdfio.string_of_bytes (a.Cpdfattach.data ())))] else [])
    in
    let json = `List (map json_of_attachment (Cpdfattach.list_attached_files (lookup_pdf pdf))) in
      Pdfio.raw_of_bytes (Pdfio.bytes_of_string (Cpdfyojson.Safe.pretty_to_string json))
  with
    e -> handle_error "attachmentsJSON" e; err_data

(* Add attachments from JSON in the format produced by attachmentsJSON (with
   data), as cpdf -add-attached-files-json does. *)
let addAttachmentsJSON pdf data =
  try
    let attachment_of_json = function
      | `Assoc l ->
          let string_or_null k =
            match List.assoc_opt k l with
            | None | Some `Null -> None
            | Some (`String s) -> Some s
            | _ -> failwith ("addAttachmentsJSON: bad " ^ k)
          in
          let page =
            match List.assoc_opt "Page" l with
            | None | Some (`Int 0) -> None
            | Some (`Int n) -> Some n
            | _ -> failwith "addAttachmentsJSON: bad Page"
          in
          let name =
            match List.assoc_opt "Name" l with
            | Some (`String s) -> Pdftext.pdfdocstring_of_utf8 s
            | _ -> failwith "addAttachmentsJSON: missing or bad Name"
          in
          let data =
            match List.assoc_opt "Data" l with
            | Some (`String s) -> Pdfio.bytes_of_string s
            | _ -> failwith "addAttachmentsJSON: missing or bad Data"
          in
            (page, name, string_or_null "Description", string_or_null "Relationship", data)
      | _ -> failwith "addAttachmentsJSON: bad attachment"
    in
    let attachments =
      match Cpdfyojson.Safe.from_string (Pdfio.string_of_bytes (Pdfio.bytes_of_raw data)) with
      | `List l -> map attachment_of_json l
      | _ -> failwith "addAttachmentsJSON: top-level list expected"
    in
      update_pdf
        (fold_left
           (fun pdf (page, name, description, relationship, data) ->
              Cpdfattach.attach_file ~memory:data false page pdf relationship description name)
           (lookup_pdf pdf)
           attachments)
        (lookup_pdf pdf)
  with
    e -> handle_error "addAttachmentsJSON" e; err_unit

let _ = Callback.register "attachmentsJSON" attachmentsJSON
let _ = Callback.register "addAttachmentsJSON" addAttachmentsJSON

(* CHAPTER 13. Images *)
let imagejson = ref `Null

let startGetImages pdf inline =
  try
    imagejson := Cpdfimage.images ~inline (lookup_pdf pdf) (ilist 1 (Pdfpage.endpage (lookup_pdf pdf)));
    match !imagejson with `List l -> length l | _ -> 0
  with e ->
    handle_error "startGetImages" e; err_int

(* Look up a field of the nth image, by name. *)
let image_field s name =
  match !imagejson with
  | `List l ->
      begin match List.nth l s with
      | `Assoc fields -> (try List.assoc name fields with Not_found -> raise Exit)
      | _ -> raise Exit
      end
  | _ -> raise Exit

let getImageObjNum s =
  try
    match image_field s "Object" with `Int i -> i | _ -> raise Exit
  with e ->
    handle_error "getImageObjNum" e; err_int

let combine_with_spaces strs =
  String.trim
    (fold_left (fun x y -> x ^ (if x <> "" then " " else "") ^ y) "" strs)

let getImagePages s =
  try
    match image_field s "Pages" with
    | `List pages ->
        combine_with_spaces (map (function `Int i -> string_of_int i | _ -> "") pages)
    | _ -> raise Exit
  with e ->
    handle_error "getImagePages" e; err_string

let getImageName s =
  try
    match image_field s "Name" with `String name -> name | _ -> raise Exit
  with e ->
    handle_error "getImageName" e; err_string

let getImageWidth s =
  try
    match image_field s "Width" with `Int w -> w | _ -> raise Exit
  with e ->
    handle_error "getImageWidth" e; err_int

let getImageHeight s =
  try
    match image_field s "Height" with `Int h -> h | _ -> raise Exit
  with e ->
    handle_error "getImageHeight" e; err_int

let getImageSize s =
  try
    match image_field s "Bytes" with `Int size -> size | _ -> raise Exit
  with e ->
    handle_error "getImageSize" e; err_int

let getImageBPC s =
  try
    match image_field s "BitsPerComponent" with `Int bpc -> bpc | _ -> raise Exit
  with e ->
    handle_error "getImageBPC" e; err_int

let getImageColSpace s =
  try
    match image_field s "Colourspace" with `String cs -> cs | _ -> raise Exit
  with e ->
    handle_error "getImageColSpace" e; err_string

let getImageFilter s =
  try
    match image_field s "Filter" with `String filter -> filter | _ -> raise Exit
  with e ->
    handle_error "getImageFilter" e; err_string

let endGetImages () =
  imagejson := `Null

let images = ref [||]

let startGetImageResolution pdf res inline =
  try
    images :=
      Array.of_list
        (Cpdfimage.image_resolution ~inline (lookup_pdf pdf) (ilist 1 (Pdfpage.endpage (lookup_pdf pdf))) res);
    Array.length !images
  with
    e -> handle_error "startGetImageResolution" e; err_int

let endGetImageResolution () =
  images := [||]

let getImageResolutionPageNumber serial =
  try
    begin match !images.(serial) with r, _, _, _, _, _, _ -> r end
  with e ->
    handle_error "getImageResolutionPageNumber" e; err_int

let getImageResolutionImageName serial =
  try
    begin match !images.(serial) with _, r, _, _, _, _, _ -> r end
  with e ->
    handle_error "getImageResolutionImageName" e; err_string

let getImageResolutionXPixels serial =
  try
    begin match !images.(serial) with _, _, r, _, _, _, _ -> r end
  with e ->
    handle_error "getImageResolutionXPixels" e; err_int

let getImageResolutionYPixels serial =
  try
    begin match !images.(serial) with _, _, _, r, _, _, _ -> r end
  with e ->
    handle_error "getImageResolutionYPixels" e; err_int

let getImageResolutionXRes serial =
  try
    begin match !images.(serial) with _, _, _, _, r, _, _ -> r end
  with e ->
    handle_error "getImageResolutionXRes" e; err_float

let getImageResolutionYRes serial =
  try
    begin match !images.(serial) with _, _, _, _, _, r, _ -> r end
  with e ->
    handle_error "getImageResolutionYRes" e; err_float

let getImageResolutionObjNum serial =
  try
    begin match !images.(serial) with _, _, _, _, _, _, r -> r end
  with e ->
    handle_error "getImageResolutionObjNum" e; err_int

let imageResolutionJSON pdf res inline =
  try
    Pdfio.raw_of_bytes (Cpdfimage.image_resolution_json ~inline (lookup_pdf pdf) (ilist 1 (Pdfpage.endpage (lookup_pdf pdf))) res)
  with
    e -> handle_error "imageResolutionJSON" e; err_data

let imagesJSON pdf inline =
  try
    Pdfio.raw_of_bytes (Pdfio.bytes_of_string (Cpdfyojson.Safe.pretty_to_string (Cpdfimage.images ~inline (lookup_pdf pdf) (ilist 1 (Pdfpage.endpage (lookup_pdf pdf))))))
  with
    e -> handle_error "imagesJSON" e; err_data

let _ = Callback.register "startGetImages" startGetImages
let _ = Callback.register "getImageObjNum" getImageObjNum
let _ = Callback.register "getImagePages" getImagePages
let _ = Callback.register "getImageName" getImageName
let _ = Callback.register "getImageHeight" getImageHeight
let _ = Callback.register "getImageWidth" getImageWidth
let _ = Callback.register "getImageSize" getImageSize
let _ = Callback.register "getImageBPC" getImageBPC
let _ = Callback.register "getImageColSpace" getImageColSpace
let _ = Callback.register "getImageFilter" getImageFilter
let _ = Callback.register "endGetImages" endGetImages
let _ = Callback.register "startGetImageResolution" startGetImageResolution
let _ = Callback.register "endGetImageResolution" endGetImageResolution
let _ = Callback.register "getImageResolutionPageNumber" getImageResolutionPageNumber
let _ = Callback.register "getImageResolutionImageName" getImageResolutionImageName
let _ = Callback.register "getImageResolutionXPixels" getImageResolutionXPixels
let _ = Callback.register "getImageResolutionYPixels" getImageResolutionYPixels
let _ = Callback.register "getImageResolutionXRes" getImageResolutionXRes
let _ = Callback.register "getImageResolutionYRes" getImageResolutionYRes
let _ = Callback.register "getImageResolutionObjNum" getImageResolutionObjNum
let _ = Callback.register "imageResolutionJSON" imageResolutionJSON
let _ = Callback.register "imagesJSON" imagesJSON

(* Add page labels of a given style, prefix and offset in a given range. *)
let addPageLabels pdf style prefix offset range progress =
  try
    let style =
      match style with
      | 0 -> Pdfpagelabels.DecimalArabic
      | 1 -> Pdfpagelabels.UppercaseRoman
      | 2 -> Pdfpagelabels.LowercaseRoman
      | 3 -> Pdfpagelabels.UppercaseLetters
      | 4 -> Pdfpagelabels.LowercaseLetters
      | 5 -> Pdfpagelabels.NoLabelPrefixOnly
      | _ -> failwith "Unknown page label style"
    and prefix =
      if prefix = "" then None else Some (Pdftext.pdfdocstring_of_utf8 prefix)
    in
      Cpdfpagelabels.add_page_labels (lookup_pdf pdf) progress style prefix offset (lookup_range pdf range)
  with
    e -> handle_error "addPageLabels" e; err_unit

let removePageLabels pdf =
  try
    Pdfpagelabels.remove (lookup_pdf pdf)
  with
    e -> handle_error "removePageLabels\n" e; err_unit

let labels = ref [||]

let startGetPageLabels pdf =
  try
    labels := Array.of_list (Pdfpagelabels.read (lookup_pdf pdf));
    Array.length !labels
  with
    e -> handle_error "startGetPageLabels\n" e; err_int

let int_of_labelstyle = function
  | Pdfpagelabels.DecimalArabic -> 0
  | Pdfpagelabels.UppercaseRoman -> 1
  | Pdfpagelabels.LowercaseRoman -> 2
  | Pdfpagelabels.UppercaseLetters -> 3
  | Pdfpagelabels.LowercaseLetters -> 4
  | Pdfpagelabels.NoLabelPrefixOnly -> 5

let getPageLabelStyle n =
  try
    int_of_labelstyle (!labels.(n).Pdfpagelabels.labelstyle)
  with
    e -> handle_error "getPageLabelStyle\n" e; err_int

let getPageLabelPrefix n =
  try
    match !labels.(n).Pdfpagelabels.labelprefix with
    | None -> ""
    | Some x -> Pdftext.utf8_of_pdfdocstring x
  with
    e -> handle_error "getPageLabelPrefix\n" e; err_string

let getPageLabelOffset n =
  try
    !labels.(n).Pdfpagelabels.startpage
  with
    e -> handle_error "getPageLabelOffset\n" e; err_int

let getPageLabelRange n =
  try
    !labels.(n).Pdfpagelabels.startvalue
  with
    e -> handle_error "getPageLabelRange\n" e; err_int

let endGetPageLabels () =
  labels := [||]

let getPageLabelStringForPage pdf n =
  let labels = Pdfpagelabels.read (lookup_pdf pdf) in
  try
    begin try Pdfpagelabels.pagelabeltext_of_pagenumber n labels with Not_found -> "" end
  with
    e -> handle_error "getPageLabelStringForPage\n" e; err_string

let _ = Callback.register "addPageLabels" addPageLabels
let _ = Callback.register "removePageLabels" removePageLabels
let _ = Callback.register "startGetPageLabels" startGetPageLabels
let _ = Callback.register "getPageLabelStyle" getPageLabelStyle
let _ = Callback.register "getPageLabelPrefix" getPageLabelPrefix
let _ = Callback.register "getPageLabelOffset" getPageLabelOffset
let _ = Callback.register "getPageLabelRange" getPageLabelRange
let _ = Callback.register "endGetPageLabels" endGetPageLabels
let _ = Callback.register "getPageLabelStringForPage" getPageLabelStringForPage

(* Look up the pdf, squeeze it with Cpdf.squeeze *)
let squeezeInMemory pdf =
  try
    Cpdfsqueeze.squeeze ~logto:"nolog" ~reprocess:false ~pagedata:true (lookup_pdf pdf);
    update_pdf (lookup_pdf pdf) (lookup_pdf pdf)
  with
    e -> handle_error "squeezeInMemory" e; err_unit

let _ = Callback.register "squeezeInMemory" squeezeInMemory

(* Images: extraction, processing and rasterization *)
let none_if_empty = function "" -> None | x -> Some x

let extractImages pdf range output_spec merge_masks inline =
  try
    Cpdfimage.extract_images
      ~merge_masks ~inline ~raw:false
      ?path_to_p2p:(none_if_empty !path_to_p2p) ?path_to_im:(none_if_empty !path_to_im)
      Cpdfmetadata.Stripped false false
      (lookup_pdf pdf) (lookup_range pdf range) output_spec
  with
    e -> handle_error "extractImages" e; err_unit

let extractSingleImage pdf objnum output_spec merge_masks =
  try
    Cpdfimage.extract_single_image
      ~merge_masks ~raw:false
      ?path_to_p2p:(none_if_empty !path_to_p2p) ?path_to_im:(none_if_empty !path_to_im)
      Cpdfmetadata.Stripped (lookup_pdf pdf) objnum output_spec
  with
    e -> handle_error "extractSingleImage" e; err_unit

(* Defaults for those parameters not exposed are those of cpdf. *)
let processImages
  pdf range q qlossless qlossless2000 onebppmethod dpi_threshold factor
  jpeg_to_jpeg_scale jpeg_to_jpeg_dpi force
=
  try
    Cpdfimage.process
      ~force ~q ~qlossless ~qlossless2000 ~onebppmethod
      ~jbig2_lossy_threshold:0.85 ~length_threshold:100 ~percentage_threshold:99.
      ~pixel_threshold:25 ~dpi_threshold ~factor ~interpolate:false
      ~jpeg_to_jpeg_scale ~jpeg_to_jpeg_dpi
      ~path_to_jbig2dec:!path_to_jbig2dec ~path_to_jbig2enc:!path_to_jbig2enc
      ~path_to_convert:!path_to_im
      (lookup_range pdf range) (lookup_pdf pdf)
  with
    e -> handle_error "processImages" e; err_unit

let with_tempfiles f =
  let tempfiles = ref [] in
    Fun.protect
      ~finally:(fun () -> iter (fun x -> try Sys.remove x with _ -> ()) !tempfiles)
      (fun () -> f tempfiles)

let rasterize pdf range device resolution =
  try
    with_tempfiles
      (fun tempfiles ->
        update_pdf
          (Cpdfrasterize.rasterize
             tempfiles !path_to_gs true !path_to_im false
             true false device resolution false 75
             (lookup_pdf pdf) (lookup_range pdf range))
          (lookup_pdf pdf))
  with
    e -> handle_error "rasterize" e; err_unit

let outputImages pdf range output_spec device resolution =
  try
    with_tempfiles
      (fun tempfiles ->
         Cpdfrasterize.write_images
           tempfiles !path_to_gs true device resolution 75 None false true false
           output_spec (lookup_pdf pdf) (lookup_range pdf range))
  with
    e -> handle_error "outputImages" e; err_unit

let _ = Callback.register "extractImages" extractImages
let _ = Callback.register "extractSingleImage" extractSingleImage
let _ = Callback.register "processImages" processImages
let _ = Callback.register "rasterize" rasterize
let _ = Callback.register "outputImages" outputImages

(* CHAPTER 15. PDF and JSON *)
let outputJSON filename parse_content no_stream_data decompress_streams pdf =
  try
    let pdf = lookup_pdf pdf in
      write_output_file filename (fun filename ->
        let handle = open_out_bin filename in
          try
            Cpdfjson.to_output
              (Pdfio.output_of_channel handle) ~utf8:!json_utf8 ~parse_content ~no_stream_data ~decompress_streams pdf;
            close_out handle
          with
            e -> close_out_noerr handle; raise e)
  with
    e -> handle_error "outputJSON" e; err_unit

let outputJSONMemory parse_content no_stream_data decompress_streams pdf =
  try
    let o, bytes = Pdfio.input_output_of_bytes (100 * 1024) in
      Cpdfjson.to_output o ~utf8:!json_utf8 ~parse_content ~no_stream_data ~decompress_streams (lookup_pdf pdf);
      Pdfio.raw_of_bytes (Pdfio.extract_bytes_from_input_output o bytes)
  with
    e -> handle_error "outputJSONMemory" e; err_data

let _ = Callback.register "outputJSON" outputJSON
let _ = Callback.register "outputJSONMemory" outputJSONMemory

let fromJSON filename =
  try
    note_input_filename filename;
    let fh = open_in_bin filename in
      try
        let pdf = Cpdfjson.of_input (Pdfio.input_of_channel fh) in
          close_in fh;
          new_pdf pdf
      with
        _ -> close_in fh; raise Exit
  with
    e -> handle_error "fromJSON" e; err_int

let fromJSONMemory rawbytes =
  try
    new_pdf (Cpdfjson.of_input (Pdfio.input_of_bytes (Pdfio.bytes_of_raw rawbytes)))
  with
    e -> handle_error "fromJSONMemory" e; err_int

let _ = Callback.register "fromJSON" fromJSON
let _ = Callback.register "fromJSONMemory" fromJSONMemory

let pageContentJSON pdf range =
  try
    let range = lookup_range pdf range in
    let pdf = lookup_pdf pdf in
    let jsons =
      option_map2
        (fun page pnum ->
           if mem pnum range then
             Some
               (`Assoc
                  [("page", `Int pnum);
                   ("contents",
                     Cpdfcontent.to_json
                       ~pdf
                       ~mediabox:(Pdf.parse_rectangle pdf page.Pdfpage.mediabox)
                       ~resources:page.Pdfpage.resources
                       (Pdfops.parse_operators pdf page.Pdfpage.resources page.Pdfpage.content))])
           else
             None)
        (Pdfpage.pages_of_pagetree pdf)
        (ilist 1 (Pdfpage.endpage pdf))
    in
      Pdfio.raw_of_bytes (Pdfio.bytes_of_string (Cpdfyojson.Safe.pretty_to_string (`List jsons)))
  with
    e -> handle_error "pageContentJSON" e; err_data

let _ = Callback.register "pageContentJSON" pageContentJSON

(* CHAPTER 16. Optional Content Groups *)
let ocgnamelist = ref [||]

let startGetOCGList pdf =
  try
    ocgnamelist := Array.of_list (Cpdfocg.ocg_get_list (lookup_pdf pdf));
    Array.length !ocgnamelist;
  with
    e -> handle_error "startGetOCGList" e; err_int

let ocgListEntry n =
  try
    Array.get !ocgnamelist n
  with
    e -> handle_error "ocgListEntry" e; err_string

let endGetOCGList () =
  try
    ocgnamelist := [||]
  with
    e -> handle_error "endGetOCGList" e; err_unit

let _ = Callback.register "startGetOCGList" startGetOCGList
let _ = Callback.register "OCGListEntry" ocgListEntry
let _ = Callback.register "endGetOCGList" endGetOCGList

let ocgCoalesce pdf =
  try
    Cpdfocg.ocg_coalesce (lookup_pdf pdf)
  with
    e -> handle_error "ocgCoalesce" e; err_unit

let _ = Callback.register "OCGCoalesce" ocgCoalesce

let ocgRename pdf f t =
  try
    Cpdfocg.ocg_rename f t (lookup_pdf pdf) 
  with
    e -> handle_error "ocgRename" e; err_unit

let _ = Callback.register "OCGRename" ocgRename

let ocgOrderAll pdf =
  try
    Cpdfocg.ocg_order_all (lookup_pdf pdf)
  with
    e -> handle_error "ocgOrderAll" e; err_unit

let _ = Callback.register "OCGOrderAll" ocgOrderAll

let ocgRemove pdf =
  try Cpdfocg.ocg_remove (lookup_pdf pdf) with
    e -> handle_error "OCGRemove" e; err_unit

let ocgReplace pdf filename =
  try Cpdfocg.ocg_replace filename (lookup_pdf pdf) with
    e -> handle_error "OCGReplace" e; err_unit

let _ = Callback.register "OCGRemove" ocgRemove
let _ = Callback.register "OCGReplace" ocgReplace

(* CHAPTER 17. Creating new PDFs *)
let blankDocument width height pages =
  try new_pdf (Cpdfcreate.blank_document width height pages) with
    e -> handle_error "blankDocument" e; err_int

let blankDocumentPaper papersize pages =
  try new_pdf (Cpdfcreate.blank_document_paper (papersize_of_int papersize) pages) with
    e -> handle_error "blankDocumentPaper" e; err_int

let contents_of_file filename =
  let ch = open_in_bin filename in
    try
      let s = really_input_string ch (in_channel_length ch) in
        close_in ch;
        (Pdfio.bytes_of_string s)
    with
      _ -> close_in ch; raise Exit

let textToPDF width height fontname fontsize r g b margin filename =
  try
    new_pdf
      (Cpdftexttopdf.typeset
         ~process_struct_tree:!process_struct_trees
         ~papersize:(Pdfpaper.make Pdfunits.PdfPoint width height)
         ?margin:(if margin < 0. then None else Some margin)
         ~font:(fontpack_of_fontname fontname)
         ~fontsize ~colour:(Cpdfutil.RGB (r, g, b)) ~opacity:1. ~linespacing:1. ~linewidth:1. ~outline:false (contents_of_file filename))
  with
    e -> handle_error "textToPDF" e; err_int

let textToPDFPaper papersize fontname fontsize r g b margin filename =
  try
    new_pdf
      (Cpdftexttopdf.typeset
         ~process_struct_tree:!process_struct_trees
         ~papersize:(papersize_of_int papersize)
         ?margin:(if margin < 0. then None else Some margin)
         ~font:(fontpack_of_fontname fontname)
         ~fontsize ~colour:(Cpdfutil.RGB (r, g, b)) ~opacity:1. ~linespacing:1. ~linewidth:1. ~outline:false (contents_of_file filename)) with
    e -> handle_error "textToPDFPaper" e; err_int

let textToPDFMemory width height fontname fontsize r g b margin rawbytes =
  try
    new_pdf
      (Cpdftexttopdf.typeset
         ~process_struct_tree:!process_struct_trees
         ~papersize:(Pdfpaper.make Pdfunits.PdfPoint width height)
         ?margin:(if margin < 0. then None else Some margin)
         ~font:(fontpack_of_fontname fontname)
         ~fontsize ~colour:(Cpdfutil.RGB (r, g, b)) ~opacity:1. ~linespacing:1. ~linewidth:1. ~outline:false (Pdfio.bytes_of_raw rawbytes)) with
    e -> handle_error "textToPDFMemory" e; err_int

let textToPDFPaperMemory papersize fontname fontsize r g b margin rawbytes =
  try
    new_pdf
      (Cpdftexttopdf.typeset
         ~process_struct_tree:!process_struct_trees
         ~papersize:(papersize_of_int papersize)
         ?margin:(if margin < 0. then None else Some margin)
         ~font:(fontpack_of_fontname fontname)
         ~fontsize ~colour:(Cpdfutil.RGB (r, g, b)) ~opacity:1. ~linespacing:1. ~linewidth:1. ~outline:false (Pdfio.bytes_of_raw rawbytes)) with
    e -> handle_error "textToPDFPaperMemory" e; err_int

let fromJPEGMemory rawbytes =
  try
    new_pdf
      (Cpdfimage.image_of_input ~process_struct_tree:!process_struct_trees (fun _ -> Cpdfimage.obj_of_jpeg_data ~path_to_im:"") (Pdfio.input_of_bytes (Pdfio.bytes_of_raw rawbytes)))
  with
    e -> handle_error "fromJPEGMemory" e; err_int

let fromPNGMemory rawbytes =
  try
    new_pdf
      (Cpdfimage.image_of_input ~process_struct_tree:!process_struct_trees (fun pdf -> Cpdfimage.obj_of_png_data pdf) (Pdfio.input_of_bytes (Pdfio.bytes_of_raw rawbytes)))
  with
    e -> handle_error "fromPNGMemory" e; err_int

let fromJPEG filename =
  try
    let input = Pdfio.input_of_bytes (contents_of_file filename) in
      new_pdf (Cpdfimage.image_of_input ~process_struct_tree:!process_struct_trees (fun _ -> Cpdfimage.obj_of_jpeg_data ~path_to_im:"") input)
  with
    e -> handle_error "fromJPEG" e; err_int

let fromPNG filename =
  try
    let input = Pdfio.input_of_bytes (contents_of_file filename) in
      new_pdf (Cpdfimage.image_of_input ~process_struct_tree:!process_struct_trees (fun pdf -> Cpdfimage.obj_of_png_data pdf) input)
  with
    e -> handle_error "fromPNG" e; err_int

let _ = Callback.register "blankDocument" blankDocument
let _ = Callback.register "blankDocumentPaper" blankDocumentPaper
let _ = Callback.register "textToPDF" textToPDF
let _ = Callback.register "textToPDFPaper" textToPDFPaper
let _ = Callback.register "textToPDFMemory" textToPDFMemory
let _ = Callback.register "textToPDFPaperMemory" textToPDFPaperMemory
let _ = Callback.register "fromJPEG" fromJPEG
let _ = Callback.register "fromPNG" fromPNG
let _ = Callback.register "fromJPEGMemory" fromJPEGMemory
let _ = Callback.register "fromPNGMemory" fromPNGMemory

let subformat_of_int = function
  | 0 -> Cpdfua.PDFUA1
  | 1 -> Cpdfua.PDFUA2
  | _ -> failwith "unknown PDF/UA subformat"

let blankDocumentPDFUA subformat title papersize pages =
  try
    let paper = papersize_of_int papersize in
      new_pdf
        (match subformat_of_int subformat with
         | Cpdfua.PDFUA1 -> Cpdfua.create_pdfua1 title paper pages
         | Cpdfua.PDFUA2 -> Cpdfua.create_pdfua2 title paper pages)
  with
    e -> handle_error "blankDocumentPDFUA" e; err_int


let portfolio pdf filenames relationships descriptions =
  try
    if Array.length relationships <> Array.length filenames
    || Array.length descriptions <> Array.length filenames
      then failwith "portfolio: array lengths differ";
    let files =
      Array.to_list
        (Array.mapi
          (fun i filename ->
             {Cpdfportfolio.filename;
              Cpdfportfolio.relationship = none_if_empty relationships.(i);
              Cpdfportfolio.description = none_if_empty descriptions.(i)})
          filenames)
    in
      Cpdfportfolio.portfolio (lookup_pdf pdf) files
  with
    e -> handle_error "portfolio" e; err_unit

let _ = Callback.register "blankDocumentPDFUA" blankDocumentPDFUA
let _ = Callback.register "portfolio" portfolio

(* CHAPTER 18. Drawing on PDFs *)
let drawBegin () =
  try
    Cpdfdrawcontrol.drawops := [("_MAIN", [])];
    Cpdfdrawcontrol.drawing := true;
    Cpdfdrawcontrol.embedstd14 := if !embed_std14 then Some !embed_std14_dir else None
  with
    e -> handle_error "drawBegin" e; err_unit

let drawEnd pdf range =
  try
    match !Cpdfdrawcontrol.drawops with
    | [("_MAIN", ops)] ->
        update_pdf
          (Cpdfdraw.draw ~struct_tree:false ~fast:!fast ~underneath:false ~filename:"" ~bates:0 ~batespad:None (lookup_range pdf range) (lookup_pdf pdf) (rev ops))
          (lookup_pdf pdf)
    | _ -> failwith "not enough -end-xobj or -et"
  with
    e -> handle_error "drawEnd" e; err_unit

let drawEndExtended pdf range underneath bates filename =
  try
    match !Cpdfdrawcontrol.drawops with
    | [("_MAIN", ops)] ->
        update_pdf
          (Cpdfdraw.draw ~struct_tree:false ~fast:!fast ~underneath ~filename ~bates ~batespad:None (lookup_range pdf range) (lookup_pdf pdf) (rev ops))
          (lookup_pdf pdf)
    | _ -> failwith "not enough -end-xobj or -et"
  with
    e -> handle_error "drawEnd" e; err_unit

let one = Printf.sprintf "%f"
let two = Printf.sprintf "%f %f"
let three = Printf.sprintf "%f %f %f"
let four = Printf.sprintf "%f %f %f %f"
let six = Printf.sprintf "%f %f %f %f %f %f"

let drawTo a b =
  try Cpdfdrawcontrol.addto (two a b) with
    e -> handle_error "drawTo" e; err_unit

let drawLine a b =
  try Cpdfdrawcontrol.addline (two a b) with
    e -> handle_error "drawLine" e; err_unit

let drawStroke () =
  try Cpdfdrawcontrol.stroke () with
    e -> handle_error "drawStroke" e; err_unit

let drawRect a b c d =
  try Cpdfdrawcontrol.addrect (four a b c d) with
    e -> handle_error "drawRect" e; err_unit

let drawBez a b c d e f =
  try Cpdfdrawcontrol.addbezier (six a b c d e f) with
    e -> handle_error "drawBez" e; err_unit

let drawBez23 a b c d =
  try Cpdfdrawcontrol.addbezier23 (four a b c d) with
    e -> handle_error "drawBez23" e; err_unit

let drawBez13 a b c d =
  try Cpdfdrawcontrol.addbezier13 (four a b c d) with
    e -> handle_error "drawBez13" e; err_unit

let drawCircle a b c =
  try Cpdfdrawcontrol.addcircle (three a b c) with
    e -> handle_error "drawCircle" e; err_unit

let drawStrokeColGrey a =
  try Cpdfdrawcontrol.setstroke (one a) with
    e -> handle_error "drawStrokeColGrey" e; err_unit

let drawStrokeColRGB a b c =
  try Cpdfdrawcontrol.setstroke (three a b c) with
    e -> handle_error "drawStrokeColRGB" e; err_unit

let drawStrokeColCYMK a b c d =
  try Cpdfdrawcontrol.setstroke (four a b c d) with
    e -> handle_error "drawStrokeColCYMK" e; err_unit

let drawFillColGrey a =
  try Cpdfdrawcontrol.setfill (one a) with
    e -> handle_error "drawFillColGrey" e; err_unit

let drawFillColRGB a b c =
  try Cpdfdrawcontrol.setfill (three a b c) with
    e -> handle_error "drawFillColRGB" e; err_unit

let drawFillColCYMK a b c d =
  try Cpdfdrawcontrol.setfill (four a b c d) with
    e -> handle_error "drawFillColCYMK" e; err_unit

let drawFill () =
  try Cpdfdrawcontrol.fill () with
    e -> handle_error "drawFill" e; err_unit

let drawFillEo () =
  try Cpdfdrawcontrol.fillevenodd () with
    e -> handle_error "drawFillEo" e; err_unit

let drawStrokeFill () =
  try Cpdfdrawcontrol.strokefill () with
    e -> handle_error "drawStrokeFill" e; err_unit

let drawStrokeFillEo () =
  try Cpdfdrawcontrol.strokefillevenodd () with
    e -> handle_error "drawStrokeFillEo" e; err_unit

let drawClose () =
  try Cpdfdrawcontrol.closepath () with
    e -> handle_error "drawClose" e; err_unit

let drawClip () =
  try Cpdfdrawcontrol.clip () with
    e -> handle_error "drawClip" e; err_unit

let drawClipEo () =
  try Cpdfdrawcontrol.clipevenodd () with
    e -> handle_error "drawClipEo" e; err_unit

let drawThick a =
  try Cpdfdrawcontrol.setthickness (one a) with
    e -> handle_error "drawThick" e; err_unit

let cap = function
  0 -> "butt"
| 1 -> "round"
| 2 -> "square"
| _ -> failwith "cap"

let drawCap a =
  try Cpdfdrawcontrol.setcap (cap a) with
    e -> handle_error "drawCap" e; err_unit

let join = function
   0 -> "miter"
 | 1 -> "round"
 | 2 -> "bevel"
 | _ -> failwith "join"

let drawJoin a =
  try Cpdfdrawcontrol.setjoin (join a) with
    e -> handle_error "drawJoin" e; err_unit

let drawMiter a =
  try Cpdfdrawcontrol.setmiter (one a) with
    e -> handle_error "drawMiter" e; err_unit

let drawDash a =
  try Cpdfdrawcontrol.setdash a with
    e -> handle_error "drawDash" e; err_unit

let drawPush () =
  try Cpdfdrawcontrol.push () with
    e -> handle_error "drawPush" e; err_unit

let drawPop () =
  try Cpdfdrawcontrol.pop () with
    e -> handle_error "drawPop" e; err_unit

let drawMatrix a b c d e f =
  try Cpdfdrawcontrol.setmatrix (six a b c d e f) with
    e -> handle_error "drawMatrix" e; err_unit

let drawMTrans a b =
  try Cpdfdrawcontrol.setmtranslate (two a b) with
    e -> handle_error "drawMTrans" e; err_unit

let drawMRot a b c =
  try Cpdfdrawcontrol.setmrotate (three a b c) with
    e -> handle_error "drawMRot" e; err_unit

let drawMScale a b c d =
  try Cpdfdrawcontrol.setmscale (four a b c d) with
    e -> handle_error "drawMScale" e; err_unit

let drawMShearX a b c =
  try Cpdfdrawcontrol.setmshearx (three a b c) with
    e -> handle_error "drawMShearX" e; err_unit

let drawMShearY a b c =
  try Cpdfdrawcontrol.setmsheary (three a b c) with
    e -> handle_error "drawMShearY" e; err_unit

let drawXObjBBox a b c d = 
  try Cpdfdrawcontrol.xobjbbox (four a b c d) with
    e -> handle_error "drawXObjBBox" e; err_unit

let drawXObj a =
  try Cpdfdrawcontrol.startxobj a with
    e -> handle_error "drawXObj" e; err_unit

let drawEndXObj () =
  try Cpdfdrawcontrol.endxobj () with
    e -> handle_error "drawEndXObj" e; err_unit

let drawUse a =
  try Cpdfdrawcontrol.usexobj a with
    e -> handle_error "drawUse" e; err_unit

let drawJPEG a b =
  try Cpdfdrawcontrol.addjpeg (Printf.sprintf "%s=%s" a b) ~path_to_im:"" with
    e -> handle_error "drawJPEG" e; err_unit

let drawJPEGMemory a b =
  try Cpdfdrawcontrol.addjpeg ~data:b a ~path_to_im:"" with
    e -> handle_error "drawJPEGMemory" e; err_unit

let drawPNG a b =
  try Cpdfdrawcontrol.addpng (Pdf.empty ()) (Printf.sprintf "%s=%s" a b) with
    e -> handle_error "drawPNG" e; err_unit

let drawPNGMemory a b =
  try Cpdfdrawcontrol.addpng (Pdf.empty ()) ~data:b a with
    e -> handle_error "drawPNGMemory" e; err_unit

let drawImage a =
  try Cpdfdrawcontrol.addimage a with
    e -> handle_error "drawImage" e; err_unit

let drawFillOpacity a =
  try Cpdfdrawcontrol.addopacity a with
    e -> handle_error "drawFillOpacity" e; err_unit

let drawStrokeOpacity a =
  try Cpdfdrawcontrol.addsopacity a with
    e -> handle_error "drawStrokeOpacity" e; err_unit

let drawBT a =
  try Cpdfdrawcontrol.addbt () with
    e -> handle_error "drawBT" e; err_unit

let drawET a =
  try Cpdfdrawcontrol.addet () with
    e -> handle_error "drawET" e; err_unit

let loadFont a b =
  try Cpdfdrawcontrol.loadttfseparate a b with
    e -> handle_error "loadFont" e; err_unit

let drawFont n =
  try Cpdfdrawcontrol.setfont n with
    e -> handle_error "drawFont" e; err_unit

let drawFontSize f =
  try Cpdfdrawcontrol.fontsize := f with
    e -> handle_error "drawFontSize" e; err_unit

let drawText a =
  try Cpdfdrawcontrol.addtext a with
    e -> handle_error "drawText" e; err_unit

let drawSText a =
  try Cpdfdrawcontrol.addspecialtext a with
    e -> handle_error "drawSText" e; err_unit

let drawLeading a =
  try Cpdfdrawcontrol.addleading a with
    e -> handle_error "drawLeading" e; err_unit

let drawCharSpace a =
  try Cpdfdrawcontrol.addcharspace a with
    e -> handle_error "drawCharSpace" e; err_unit

let drawWordSpace a =
  try Cpdfdrawcontrol.addwordspace a with
    e -> handle_error "drawWordSpace" e; err_unit

let drawTextScale a =
  try Cpdfdrawcontrol.addtextscale a with
    e -> handle_error "drawTextScale" e; err_unit

let drawRenderMode a =
  try Cpdfdrawcontrol.addrendermode a with
    e -> handle_error "drawRenderMode" e; err_unit

let drawRise a = 
  try Cpdfdrawcontrol.addrise a with e -> handle_error "drawRise" e; err_unit

let drawNL a =
  try Cpdfdrawcontrol.addnewline () with
    e -> handle_error "drawNL" e; err_unit

let drawNewPage () =
  try Cpdfdrawcontrol.addnewpage ()
    with e -> handle_error "drawNewPage" e; err_unit

let _ = Callback.register "drawBegin" drawBegin
let _ = Callback.register "drawEnd" drawEnd
let _ = Callback.register "drawEndExtended" drawEndExtended
let _ = Callback.register "drawTo" drawTo
let _ = Callback.register "drawLine" drawLine
let _ = Callback.register "drawStroke" drawStroke
let _ = Callback.register "drawRect" drawRect
let _ = Callback.register "drawBez" drawBez
let _ = Callback.register "drawBez23" drawBez23
let _ = Callback.register "drawBez13" drawBez13
let _ = Callback.register "drawCircle" drawCircle
let _ = Callback.register "drawStrokeColGrey" drawStrokeColGrey
let _ = Callback.register "drawStrokeColRGB" drawStrokeColRGB
let _ = Callback.register "drawStrokeColCYMK" drawStrokeColCYMK
let _ = Callback.register "drawFillColGrey" drawFillColGrey
let _ = Callback.register "drawFillColRGB" drawFillColRGB
let _ = Callback.register "drawFillColCYMK" drawFillColCYMK
let _ = Callback.register "drawFill" drawFill
let _ = Callback.register "drawFillEo" drawFillEo
let _ = Callback.register "drawStrokeFill" drawStrokeFill
let _ = Callback.register "drawStrokeFillEo" drawStrokeFillEo
let _ = Callback.register "drawClose" drawClose
let _ = Callback.register "drawClip" drawClip
let _ = Callback.register "drawClipEo" drawClipEo
let _ = Callback.register "drawThick" drawThick
let _ = Callback.register "drawCap" drawCap
let _ = Callback.register "drawJoin" drawJoin
let _ = Callback.register "drawMiter" drawMiter
let _ = Callback.register "drawDash" drawDash
let _ = Callback.register "drawPush" drawPush
let _ = Callback.register "drawPop" drawPop
let _ = Callback.register "drawMatrix" drawMatrix
let _ = Callback.register "drawMTrans" drawMTrans
let _ = Callback.register "drawMRot" drawMRot
let _ = Callback.register "drawMScale" drawMScale
let _ = Callback.register "drawMShearX" drawMShearX
let _ = Callback.register "drawMShearY" drawMShearY
let _ = Callback.register "drawXObjBBox" drawXObjBBox
let _ = Callback.register "drawXObj" drawXObj
let _ = Callback.register "drawEndXObj" drawEndXObj
let _ = Callback.register "drawUse" drawUse
let _ = Callback.register "drawJPEG" drawJPEG
let _ = Callback.register "drawJPEGMemory" drawJPEGMemory
let _ = Callback.register "drawPNG" drawPNG
let _ = Callback.register "drawPNGMemory" drawPNGMemory
let _ = Callback.register "drawImage" drawImage
let _ = Callback.register "drawFillOpacity" drawFillOpacity
let _ = Callback.register "drawStrokeOpacity" drawStrokeOpacity
let _ = Callback.register "drawBT" drawBT
let _ = Callback.register "drawET" drawET
let _ = Callback.register "loadFont" loadFont
let _ = Callback.register "drawFont" drawFont
let _ = Callback.register "drawFontSize" drawFontSize
let _ = Callback.register "drawText" drawText
let _ = Callback.register "drawSText" drawSText
let _ = Callback.register "drawLeading" drawLeading
let _ = Callback.register "drawCharSpace" drawCharSpace
let _ = Callback.register "drawWordSpace" drawWordSpace  
let _ = Callback.register "drawTextScale" drawTextScale
let _ = Callback.register "drawRenderMode" drawRenderMode
let _ = Callback.register "drawRise" drawRise
let _ = Callback.register "drawNL" drawNL
let _ = Callback.register "drawNewPage" drawNewPage

(* CHAPTER 19. Miscellaneous *)
let draft pdf range boxes =
  try
    update_pdf (Cpdfdraft.draft None boxes (lookup_range pdf range) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "draft" e; err_unit

let blackText pdf range =
  try
    update_pdf (Cpdftweak.blacktext (Cpdfutil.RGB (0., 0., 0.)) (lookup_range pdf range) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "blackText" e; err_unit

let blackLines pdf range =
  try
    update_pdf (Cpdftweak.blacklines (Cpdfutil.RGB (0., 0., 0.)) (lookup_range pdf range) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "blackLines" e; err_unit

let blackFills pdf range =
  try
    update_pdf (Cpdftweak.blackfills (Cpdfutil.RGB (0., 0., 0.)) (lookup_range pdf range) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "blackFills" e; err_unit

let thinLines pdf range thickness =
  try
    update_pdf (Cpdftweak.thinlines (lookup_range pdf range) thickness (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "thinLines" e; err_unit

let copyId from_pdf to_pdf =
  try
    update_pdf (Cpdfmetadata.copy_id false (lookup_pdf from_pdf) (lookup_pdf to_pdf)) (lookup_pdf to_pdf)
  with
    e -> handle_error "copyId" e; err_unit

let removeAllText pdf range =
  try
    update_pdf (Cpdfremovetext.remove_all_text (lookup_range pdf range) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "removeAllText" e; err_unit

let removeId pdf =
  try
    (lookup_pdf pdf).Pdf.trailerdict <- Pdf.remove_dict_entry (lookup_pdf pdf).Pdf.trailerdict "/ID"
  with
    e -> handle_error "removeId" e; err_unit

let removeDictEntry pdf key =
  try
    Cpdfutil.remove_dict_entry (lookup_pdf pdf) key None
  with
    e -> handle_error "removeDictEntry" e; err_unit

let removeDictEntrySearch pdf key searchterm =
  try
    Cpdfutil.remove_dict_entry (lookup_pdf pdf) key (Some (Cpdfjson.object_of_json (Cpdfyojson.Safe.from_string searchterm)))
  with
    e -> handle_error "removeDictEntrySearch" e; err_unit

let replaceDictEntry pdf key value =
  try
    Cpdfutil.replace_dict_entry (lookup_pdf pdf) key (Cpdfjson.object_of_json (Cpdfyojson.Safe.from_string value)) None
  with
    e -> handle_error "replaceDictEntry" e; err_unit

let replaceDictEntrySearch pdf key value searchterm =
  try
    let a = lookup_pdf pdf in
    let b = (Cpdfjson.object_of_json (Cpdfyojson.Safe.from_string value)) in
    let c = (Some (Cpdfjson.object_of_json (Cpdfyojson.Safe.from_string searchterm))) in
    Cpdfutil.replace_dict_entry a key b c 
  with
    e -> handle_error "replaceDictEntrySearch" e; err_unit

let getDictEntries pdf key =
  try
    Pdfio.raw_of_bytes (Cpdftweak.get_dict_entries ~utf8:!json_utf8 (lookup_pdf pdf) key)
  with
    e -> handle_error "getDictEntries" e; err_data

let removeClipping pdf range =
  try
    update_pdf (Cpdftweak.remove_clipping (lookup_pdf pdf) (lookup_range pdf range)) (lookup_pdf pdf)
  with
    e -> handle_error "removeClipping" e; err_unit

let revealText pdf range =
  try
    update_pdf (Cpdftweak.reveal_hidden_text (lookup_range pdf range) (lookup_pdf pdf)) (lookup_pdf pdf)
  with
    e -> handle_error "revealText" e; err_unit

(* Separation colour names, as cpdf -list-spot-colours, but without
   duplicates. *)
let spotcolours = ref [||]

let startGetSpotColours pdf =
  try
    let pdf = lookup_pdf pdf in
    let cols = ref [] in
      Pdf.objiter
        (fun _ obj ->
           match obj with
           | Pdf.Array (Pdf.Name "/Separation"::x::_) ->
               begin match Pdf.direct pdf x with
               | Pdf.Name col -> cols := col :: !cols
               | _ -> ()
               end
           | _ -> ())
        pdf;
      spotcolours := Array.of_list (setify_preserving_order (rev !cols));
      Array.length !spotcolours
  with
    e -> handle_error "startGetSpotColours" e; err_int

let getSpotColour n =
  try !spotcolours.(n) with
    e -> handle_error "getSpotColour" e; err_string

let endGetSpotColours () =
  spotcolours := [||]

let _ = Callback.register "revealText" revealText
let _ = Callback.register "startGetSpotColours" startGetSpotColours
let _ = Callback.register "getSpotColour" getSpotColour
let _ = Callback.register "endGetSpotColours" endGetSpotColours
let _ = Callback.register "draft" draft
let _ = Callback.register "blackText" blackText
let _ = Callback.register "blackLines" blackLines
let _ = Callback.register "blackFills" blackFills
let _ = Callback.register "thinLines" thinLines
let _ = Callback.register "copyId" copyId
let _ = Callback.register "removeAllText" removeAllText
let _ = Callback.register "removeId" removeId
let _ = Callback.register "removeDictEntry" removeDictEntry
let _ = Callback.register "removeDictEntrySearch" removeDictEntrySearch
let _ = Callback.register "replaceDictEntry" replaceDictEntry
let _ = Callback.register "replaceDictEntrySearch" replaceDictEntrySearch
let _ = Callback.register "getDictEntries" getDictEntries
let _ = Callback.register "removeClipping" removeClipping

(* Clean-up functions. Those which are private to cpdfcommand.ml are
   reproduced here. *)
let in_place name f pdf =
  try f (lookup_pdf pdf) with e -> handle_error name e; err_unit

let replacing name f pdf =
  try update_pdf (f (lookup_pdf pdf)) (lookup_pdf pdf) with e -> handle_error name e; err_unit

let remove_dict_entry_everywhere key pdf = Cpdfutil.remove_dict_entry pdf key None

(* Remove, everywhere in the document, dictionary and array entries which are
   references to the objects whose numbers are in the given hash set. As
   Cpdfredact.remove_references, which is not exported by the cpdf release we
   build against. *)
let remove_references pdf h =
  let remove_dict_entry = lose (function (_, Pdf.Indirect i) -> Hashtbl.mem h i | _ -> false) in
  let remove_array_entry = lose (function (Pdf.Indirect i) -> Hashtbl.mem h i | _ -> false) in
  let rec remove_reference_single_object = function
  | (Pdf.Dictionary d) -> Pdf.recurse_dict remove_reference_single_object (remove_dict_entry d)
  | (Pdf.Stream {contents = (Pdf.Dictionary dict, data)}) ->
      Pdf.Stream {contents = (Pdf.recurse_dict remove_reference_single_object (remove_dict_entry dict), data)}
  | Pdf.Array a -> Pdf.recurse_array remove_reference_single_object (remove_array_entry a)
  | x -> x
  in
    Pdf.objselfmap remove_reference_single_object pdf

let remove_acroform pdf =
  ignore (Pdf.remove_chain pdf ["/Root"; "/AcroForm"]);
  ignore (Pdf.remove_chain pdf ["/Root"; "/NeedsRendering"]);
  let widgets = ref [] in
    Pdf.objiter
      (fun i o -> if Pdf.lookup_direct pdf "/Subtype" o = Some (Pdf.Name "/Widget") then widgets := i :: !widgets)
      pdf;
    remove_references pdf (hashset_of_list !widgets);
    iter (Pdf.removeobj pdf) !widgets

let remove_page_comments pdf =
  let state = !Pdfops.write_comments in
    Pdfops.write_comments := false;
    Fun.protect
      ~finally:(fun () -> Pdfops.write_comments := state)
      (fun () -> Cpdftweak.append_page_content "" false false (ilist 1 (Pdfpage.endpage pdf)) pdf)

let sanitize_pdf pdf =
  let pdf = Cpdfattach.remove_attached_files pdf in
  let pdf = remove_page_comments pdf in
  Cpdfjs.remove_javascript pdf;
  let pdf = Cpdfmetadata.remove_all_metadata pdf in
  let pdf =
    fold_left
      (fun pdf k -> Cpdfmetadata.set_pdf_info (k, Pdf.String "", 0) pdf)
      pdf
      ["/Title"; "/Author"; "/Subject"; "/Keywords"; "/Creator"; "/Producer"]
  in
  let now = Pdf.String (Cpdfmetadata.expand_date "now") in
  let pdf = Cpdfmetadata.set_pdf_info ("/CreationDate", now, 0) pdf in
  let pdf = Cpdfmetadata.set_pdf_info ("/ModDate", now, 0) pdf in
  Cpdfutil.remove_dict_entry pdf "/Thumb" None;
  let pdf = Cpdfannot.remove_annotations ~subtypes:[Pdfannot.Link] (ilist 1 (Pdfpage.endpage pdf)) pdf in
    Cpdfremovetext.remove_all_text ~only_invisible:true (ilist 1 (Pdfpage.endpage pdf)) pdf

let removeJavaScript = in_place "removeJavaScript" Cpdfjs.remove_javascript

let containsJavaScript pdf =
  try Cpdfjs.contains_javascript (lookup_pdf pdf) with
    e -> handle_error "containsJavaScript" e; err_bool

let removeArticleThreads = in_place "removeArticleThreads" (remove_dict_entry_everywhere "/Threads")
let removePagePiece = in_place "removePagePiece" (remove_dict_entry_everywhere "/PieceInfo")
let removeOutputIntents = in_place "removeOutputIntents" (remove_dict_entry_everywhere "/OutputIntents")
let removeProcsets = in_place "removeProcsets" (remove_dict_entry_everywhere "/ProcSet")
let removeThumbnails = in_place "removeThumbnails" (remove_dict_entry_everywhere "/Thumb")

let removeSearchIndex =
  in_place "removeSearchIndex" (fun pdf -> ignore (Pdf.remove_chain pdf ["/Root"; "/PieceInfo"; "/SearchIndex"]))

let removeWebCapture =
  in_place "removeWebCapture"
    (fun pdf -> iter (fun k -> remove_dict_entry_everywhere k pdf) ["/SpiderInfo"; "/IDS"; "/URLS"])

let removeAcroForm = in_place "removeAcroForm" remove_acroform
let removePageComments = replacing "removePageComments" remove_page_comments
let sanitize = replacing "sanitize" sanitize_pdf

let removeMarkedContent pdf range =
  try
    update_pdf (Cpdftweak.remove_marked_content (lookup_pdf pdf) (lookup_range pdf range)) (lookup_pdf pdf)
  with
    e -> handle_error "removeMarkedContent" e; err_unit

(* Low-level object manipulation. Object specifications are as for cpdf's
   -obj: an object number, or a chain such as "/Root/Pages". *)
let getObjJSON pdf objspec =
  try
    let pdf = lookup_pdf pdf in
    let obj = Cpdftweak.find_obj pdf objspec in
    let json =
      Cpdfjson.json_of_object
        ~utf8:true pdf (fun _ -> ()) ~no_stream_data:false ~parse_content:false obj
    in
      Pdfio.raw_of_bytes (Pdfio.bytes_of_string (Cpdfyojson.Safe.pretty_to_string json))
  with
    e -> handle_error "getObjJSON" e; err_data

let replaceObj pdf objspec json =
  try
    Cpdftweak.replace_obj
      (lookup_pdf pdf) objspec (Cpdfjson.object_of_json (Cpdfyojson.Safe.from_string json))
  with
    e -> handle_error "replaceObj" e; err_unit

let removeObj pdf objspec =
  try Cpdftweak.remove_obj (lookup_pdf pdf) objspec with
    e -> handle_error "removeObj" e; err_unit

let extractStream pdf objspec decompress =
  try
    let pdf = lookup_pdf pdf in
    let obj = Cpdftweak.find_obj pdf objspec in
      Pdf.getstream obj;
      if decompress then Pdfcodec.decode_pdfstream_until_unknown pdf obj;
      match obj with
      | Pdf.Stream {contents = (_, Pdf.Got data)} -> Pdfio.raw_of_bytes data
      | _ -> failwith "not a stream"
  with
    e -> handle_error "extractStream" e; err_data

let replaceStream pdf objspec filename =
  try Cpdftweak.replace_stream (lookup_pdf pdf) objspec filename with
    e -> handle_error "replaceStream" e; err_unit

let _ = Callback.register "removeJavaScript" removeJavaScript
let _ = Callback.register "containsJavaScript" containsJavaScript
let _ = Callback.register "removeArticleThreads" removeArticleThreads
let _ = Callback.register "removePagePiece" removePagePiece
let _ = Callback.register "removeOutputIntents" removeOutputIntents
let _ = Callback.register "removeProcsets" removeProcsets
let _ = Callback.register "removeThumbnails" removeThumbnails
let _ = Callback.register "removeSearchIndex" removeSearchIndex
let _ = Callback.register "removeWebCapture" removeWebCapture
let _ = Callback.register "removeAcroForm" removeAcroForm
let _ = Callback.register "removePageComments" removePageComments
let _ = Callback.register "sanitize" sanitize
let _ = Callback.register "removeMarkedContent" removeMarkedContent
let _ = Callback.register "getObjJSON" getObjJSON
let _ = Callback.register "replaceObj" replaceObj
let _ = Callback.register "removeObj" removeObj
let _ = Callback.register "extractStream" extractStream
let _ = Callback.register "replaceStream" replaceStream

(* CHAPTER 20. Accessibility (PDF/UA) *)
let json_data json =
  Pdfio.raw_of_bytes (Pdfio.bytes_of_string (Cpdfyojson.Safe.pretty_to_string json))

let verifyJSON pdf testname =
  try json_data (Cpdfua.test_matterhorn_json (lookup_pdf pdf) testname) with
    e -> handle_error "verifyJSON" e; err_data

let markAs pdf subformat =
  try
    match subformat_of_int subformat with
    | Cpdfua.PDFUA1 -> Cpdfua.mark (lookup_pdf pdf)
    | Cpdfua.PDFUA2 -> Cpdfua.mark2 2024 (lookup_pdf pdf)
  with
    e -> handle_error "markAs" e; err_unit

let removeMark = in_place "removeMark" Cpdfua.remove_mark

let extractStructTree pdf =
  try json_data (Cpdfua.extract_struct_tree (lookup_pdf pdf)) with
    e -> handle_error "extractStructTree" e; err_data

let replaceStructTree pdf data =
  try
    Cpdfua.replace_struct_tree
      (lookup_pdf pdf)
      (Cpdfyojson.Safe.from_string (Pdfio.string_of_bytes (Pdfio.bytes_of_raw data)))
  with
    e -> handle_error "replaceStructTree" e; err_unit

let removeStructTree = replacing "removeStructTree" Cpdfpage.remove_struct_tree
let markAsArtifact = replacing "markAsArtifact" Cpdfpage.mark_all_as_artifact

let _ = Callback.register "verifyJSON" verifyJSON
let _ = Callback.register "markAs" markAs
let _ = Callback.register "removeMark" removeMark
let _ = Callback.register "extractStructTree" extractStructTree
let _ = Callback.register "replaceStructTree" replaceStructTree
let _ = Callback.register "removeStructTree" removeStructTree
let _ = Callback.register "markAsArtifact" markAsArtifact

(* CHAPTER 21. Redaction *)

(* Parse a redaction specification such as "remove,touches" or "chop,covers50".
   As parse_redaction_spec in cpdfcommand.ml. *)
let parse_redaction_spec s =
  let bad () = failwith ("bad redaction specification " ^ s) in
  let before, after = cleavewhile (neq ',') (explode s) in
  let op =
    match implode before with
    | "remove" -> Cpdfredact.Remove
    | "chop" -> Cpdfredact.Chop
    | "leave" -> Cpdfredact.Leave
    | _ -> bad ()
  in
  let detection =
    match implode (if after = [] then [] else tl after) with
    | "" -> if op = Cpdfredact.Leave then None else Some Cpdfredact.Touching
    | _ when op = Cpdfredact.Leave -> bad ()
    | "touches" -> Some Cpdfredact.Touching
    | "encloses" -> Some Cpdfredact.Enclosing
    | d when String.length d > 6 && String.sub d 0 6 = "covers" ->
        begin match int_of_string_opt (String.sub d 6 (String.length d - 6)) with
        | Some n when n >= 0 && n <= 99 -> Some (Cpdfredact.Covering (float_of_int n))
        | _ -> bad ()
        end
    | _ -> bad ()
  in
    (op, detection)

let parse_link_redaction_spec = function
  | "remove,touches" -> Cpdfredact.LinkRemoveTouching
  | "remove,page" -> Cpdfredact.LinkRemovePage
  | "leave" -> Cpdfredact.LinkLeave
  | s -> failwith ("bad link redaction specification " ^ s)

let parse_structure_redaction_spec = function
  | "leave" -> Cpdfredact.StructLeave
  | "remove,innermost" -> Cpdfredact.StructRemoveInnermost
  | "remove,containing" -> Cpdfredact.StructRemoveContaining
  | "remove,all" -> Cpdfredact.StructRemoveAll
  | s -> failwith ("bad structure redaction specification " ^ s)

(* Redaction settings, with cpdf's defaults. *)
type redaction_settings =
  {mutable text : Cpdfredact.spec;
   mutable images : Cpdfredact.spec;
   mutable inline_images : Cpdfredact.spec;
   mutable vectors : Cpdfredact.spec;
   mutable annotations : Cpdfredact.spec;
   mutable bookmarks : Cpdfredact.link_spec;
   mutable links : Cpdfredact.link_spec;
   mutable structure : Cpdfredact.struct_spec;
   mutable invert : bool;
   mutable show : bool;
   mutable color : Cpdfutil.colour;
   mutable outline : bool;
   mutable opacity : float;
   mutable linewidth : float;
   mutable underneath : bool;
   mutable apply_appearance : bool;
   mutable sanitize : bool}

let default_redaction_settings () =
  {text = (Cpdfredact.Remove, Some (Cpdfredact.Covering 25.));
   images = (Cpdfredact.Leave, None);
   inline_images = (Cpdfredact.Leave, None);
   vectors = (Cpdfredact.Leave, None);
   annotations = (Cpdfredact.Leave, None);
   bookmarks = Cpdfredact.LinkLeave;
   links = Cpdfredact.LinkLeave;
   structure = Cpdfredact.StructLeave;
   invert = false;
   show = true;
   color = Cpdfutil.RGB (0., 0., 0.);
   outline = false;
   opacity = 1.;
   linewidth = 1.;
   underneath = false;
   apply_appearance = false;
   sanitize = false}

let redaction = ref (default_redaction_settings ())

let redactReset () =
  try redaction := default_redaction_settings () with
    e -> handle_error "redactReset" e; err_unit

let redactSetSpecs text images inline_images vectors annotations =
  try
    let r = !redaction in
    let text = parse_redaction_spec text in
    let images = parse_redaction_spec images in
    let inline_images = parse_redaction_spec inline_images in
    let vectors = parse_redaction_spec vectors in
    let annotations = parse_redaction_spec annotations in
      r.text <- text;
      r.images <- images;
      r.inline_images <- inline_images;
      r.vectors <- vectors;
      r.annotations <- annotations
  with
    e -> handle_error "redactSetSpecs" e; err_unit

let redactSetLinkSpecs bookmarks links structure =
  try
    let r = !redaction in
    let bookmarks = parse_link_redaction_spec bookmarks in
    let links = parse_link_redaction_spec links in
    let structure = parse_structure_redaction_spec structure in
      r.bookmarks <- bookmarks;
      r.links <- links;
      r.structure <- structure
  with
    e -> handle_error "redactSetLinkSpecs" e; err_unit

let redactSetAppearance show r g b outline opacity linewidth underneath =
  try
    let s = !redaction in
      s.show <- show;
      s.color <- Cpdfutil.RGB (r, g, b);
      s.outline <- outline;
      s.opacity <- opacity;
      s.linewidth <- linewidth;
      s.underneath <- underneath
  with
    e -> handle_error "redactSetAppearance" e; err_unit

let redactSetInvert b = (!redaction).invert <- b
let redactSetApplyAppearance b = (!redaction).apply_appearance <- b
let redactSetSanitize b = (!redaction).sanitize <- b

let finish_redaction p pdf =
  update_pdf (if (!redaction).sanitize then sanitize_pdf p else p) (lookup_pdf pdf)

let redactPages pdf range =
  try
    let r = !redaction in
      finish_redaction
        (Cpdfredact.redact_whole_page
           ~struct_spec:r.structure ~link_spec:r.links ~bookmark_spec:r.bookmarks
           (lookup_pdf pdf) (lookup_range pdf range))
        pdf
  with
    e -> handle_error "redactPages" e; err_unit

let redactShape pdf range rectangles =
  try
    let r = !redaction in
    let p = lookup_pdf pdf in
    let paths =
      map
        (fun (minx, miny, w, h) -> (minx, miny, minx +. w, miny +. h))
        (Cpdfcoord.parse_rectangles p rectangles)
    in
      finish_redaction
        (Cpdfredact.redact p
           ~text_spec:r.text ~image_spec:r.images ~inline_image_spec:r.inline_images
           ~vector_spec:r.vectors ~annotation_spec:r.annotations
           ~bookmark_spec:r.bookmarks ~link_spec:r.links ~struct_spec:r.structure
           ~path_to_jbig2dec:!path_to_jbig2dec ~path_to_convert:!path_to_im
           ~path_to_jbig2enc:!path_to_jbig2enc
           ~paths ~invert:r.invert ~show:r.show ~color:r.color ~outline:r.outline
           ~opacity:r.opacity ~linewidth:r.linewidth ~underneath:r.underneath
           (lookup_range pdf range))
        pdf
  with
    e -> handle_error "redactShape" e; err_unit

let redact_apply ?typ pdf range =
  let r = !redaction in
    finish_redaction
      (Cpdfredact.apply (lookup_pdf pdf)
         ~appearance:r.apply_appearance
         ~text_spec:r.text ~image_spec:r.images ~inline_image_spec:r.inline_images
         ~vector_spec:r.vectors ~annotation_spec:r.annotations
         ~bookmark_spec:r.bookmarks ~link_spec:r.links ~struct_spec:r.structure
         ~path_to_jbig2dec:!path_to_jbig2dec ~path_to_convert:!path_to_im
         ~path_to_jbig2enc:!path_to_jbig2enc
         ?typ ~invert:r.invert ~show:r.show ~color:r.color ~outline:r.outline
         ~opacity:r.opacity ~linewidth:r.linewidth ~underneath:r.underneath
         (lookup_range pdf range))
      pdf

let redactApply pdf range =
  try redact_apply pdf range with
    e -> handle_error "redactApply" e; err_unit

let redactApplyType pdf range typ =
  try redact_apply ~typ pdf range with
    e -> handle_error "redactApplyType" e; err_unit

let showBoundingBoxes pdf range =
  try
    let p = lookup_pdf pdf in
      update_pdf
        (Cpdfredact.show_bounding_boxes
           ~fast:!fast ~paths:(map (fun _ -> None) (ilist 1 (Pdfpage.endpage p))) ~light:false
           p (lookup_range pdf range))
        p
  with
    e -> handle_error "showBoundingBoxes" e; err_unit

let _ = Callback.register "redactReset" redactReset
let _ = Callback.register "redactSetSpecs" redactSetSpecs
let _ = Callback.register "redactSetLinkSpecs" redactSetLinkSpecs
let _ = Callback.register "redactSetAppearance" redactSetAppearance
let _ = Callback.register "redactSetInvert" redactSetInvert
let _ = Callback.register "redactSetApplyAppearance" redactSetApplyAppearance
let _ = Callback.register "redactSetSanitize" redactSetSanitize
let _ = Callback.register "redactPages" redactPages
let _ = Callback.register "redactShape" redactShape
let _ = Callback.register "redactApply" redactApply
let _ = Callback.register "redactApplyType" redactApplyType
let _ = Callback.register "showBoundingBoxes" showBoundingBoxes


let onexit () =
  Printf.printf "There are %i PDFs on exit:\n" (Hashtbl.length pdfs);
  Hashtbl.iter (fun k v -> Printf.printf "%i, " k) pdfs;
  print_string "\n";
  flush stdout

let _ = Callback.register "onExit" onexit
