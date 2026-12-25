#include <caml/alloc.h>
#include <caml/bigarray.h>
#include <caml/callback.h>
#include <caml/memory.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


enum cpdf_papersize {
  cpdf_a0portrait,
  cpdf_a1portrait,
  cpdf_a2portrait,
  cpdf_a3portrait,
  cpdf_a4portrait,
  cpdf_a5portrait,
  cpdf_a0landscape,
  cpdf_a1landscape,
  cpdf_a2landscape,
  cpdf_a3landscape,
  cpdf_a4landscape,
  cpdf_a5landscape,
  cpdf_usletterportrait,
  cpdf_usletterlandscape,
  cpdf_uslegalportrait,
  cpdf_uslegallandscape
};

enum cpdf_permission {
  cpdf_noEdit,
  cpdf_noPrint,
  cpdf_noCopy,
  cpdf_noAnnot,
  cpdf_noForms,
  cpdf_noExtract,
  cpdf_noAssemble,
  cpdf_noHqPrint
};

enum cpdf_encryptionMethod {
  cpdf_pdf40bit,
  cpdf_pdf218bit,
  cpdf_aes128bitfalse,
  cpdf_aes128bittrue,
  cpdf_aes256bitfalse,
  cpdf_aes256bittrue,
  cpdf_aes256bitisofalse,
  cpdf_aes256bitisotrue
};

enum cpdf_anchor {
  cpdf_posCentre,
  cpdf_posLeft,
  cpdf_posRight,
  cpdf_top,
  cpdf_topLeft,
  cpdf_topRight,
  cpdf_left,
  cpdf_bottomLeft,
  cpdf_bottom,
  cpdf_bottomRight,
  cpdf_right,
  cpdf_diagonal,
  cpdf_reversediagonal
};

struct cpdf_position {
  int cpdf_anchor;
  double cpdf_coord1;
  double cpdf_coord2;
};

enum cpdf_justification {
  cpdf_leftJustify,
  cpdf_centreJustify,
  cpdf_rightJustify
};

enum cpdf_pageLabelStyle {
  cpdf_decimalArabic,
  cpdf_uppercaseRoman,
  cpdf_lowercaseRoman,
  cpdf_uppercaseLetters,
  cpdf_lowercaseLetters,
  cpdf_noLabelPrefixOnly
};

enum cpdf_layout {
  cpdf_singlePage,
  cpdf_oneColumn,
  cpdf_twoColumnLeft,
  cpdf_twoColumnRight,
  cpdf_twoPageLeft,
  cpdf_twoPageRight
};

enum cpdf_pageMode {
  cpdf_useNone,
  cpdf_useOutlines,
  cpdf_useThumbs,
  cpdf_useOC,
  cpdf_useAttachments
};

enum cpdf_cap {
  cpdf_capButt,
  cpdf_capRound,
  cpdf_capSquare
};

enum cpdf_join {
  cpdf_joinMiter,
  cpdf_joinRound,
  cpdf_joinBevel
};

/* These must match the definitions in cpdflibwrapper.h */
struct cpdf_bookmark {
  int level;
  int page;
  char *text;
  int open;
};

struct cpdf_pageLabel {
  int style;
  char *prefix;
  int startpage;
  int startvalue;
};

struct cpdf_attachment {
  char *name;
  int page;
  char *description;
  char *relationship;
  void *data;
  int length;
};

struct cpdf_image {
  int objnum;
  char *pages;
  char *name;
  int width;
  int height;
  int size;
  int bpc;
  char *colspace;
  char *filter;
};

struct cpdf_imageResolution {
  int page;
  char *name;
  int xpixels;
  int ypixels;
  double xres;
  double yres;
  int objnum;
};

struct cpdf_font {
  int page;
  char *name;
  char *type;
  char *encoding;
};

struct cpdf_missingFont {
  int page;
  char *name;
  char *type;
  char *basefont;
  char *encoding;
};

struct cpdf_fontTableEntry {
  int code;
  char *unicode;
  char *utf8;
  char *unicodename;
  char *glyphname;
};

/* CHAPTER 0. Preliminaries */

/* The argv given is ignored: the library never reads it, and on Windows
 * caml_startup takes wide strings (char_os is wchar_t), so passing the
 * caller's char** through would make OCaml misread it. */
void cpdf_startup(char **argv) {
  static char_os progname[] = {'c', 'p', 'd', 'f', 'l', 'i', 'b', 0};
  static char_os *fixed_argv[] = {progname, NULL};
  (void)argv;
  caml_startup(fixed_argv);
  return;
}

int cpdf_lastError = 0;
char *cpdf_lastErrorString = "";

/* For .NET and Java, which can't access data in DLLs, only functions. */
int cpdf_fLastError(void) { return cpdf_lastError; }

char *cpdf_fLastErrorString(void) { return cpdf_lastErrorString; }

/* Free memory returned by cpdflib. Exposed for .NET etc., which cannot call
 * the C library's free directly. */
void cpdf_free(void *ptr) { free(ptr); }

/* Copy a string into newly-allocated memory. */
static char *copy_string(const char *s) {
  size_t len = strlen(s) + 1;
  char *r = malloc(len);
  if (r != NULL) memcpy(r, s, len);
  return r;
}

/* Copy data supplied by the caller into a new bigarray managed by OCaml. Some
 * functions (e.g. cpdf_fromMemoryLazy, cpdf_drawJPEGMemory,
 * cpdf_attachFileFromMemory) keep the data as part of the PDF, so it must not
 * alias the caller's buffer, which the caller is free to release or reuse as
 * soon as the call returns. */
static value bigarray_of_data(void *data, int len) {
  if (len < 0) len = 0;
  value ba =
      caml_ba_alloc_dims(CAML_BA_UINT8 | CAML_BA_C_LAYOUT, 1, NULL, (intnat)len);
  if (len > 0) memcpy(Caml_ba_data_val(ba), data, len);
  return ba;
}

/*
 * Functions which return an array of structs (cpdf_getBookmarks etc.) return
 * a single block of memory, holding the structs followed by any strings or
 * data they point to, so that the caller can free everything with one call
 * to cpdf_free. A packfield describes one pointer field of such a struct: the
 * offset of the pointer and, for binary data, the offset of the int field
 * holding its length. For a NUL-terminated string, len_offset is -1.
 */
struct packfield {
  size_t ptr_offset;
  long len_offset;
};

static size_t packfield_size(char *item, const struct packfield *f) {
  char *p = *(char **)(item + f->ptr_offset);
  if (p == NULL) return 0;
  if (f->len_offset < 0) return strlen(p) + 1;
  return (size_t) * (int *)(item + f->len_offset);
}

/*
 * pack(items, n, size, fields, nfields) takes n structs of the given size,
 * whose pointer fields point to separately malloc'd memory, and builds the
 * single block. The originals, and the items array itself, are freed.
 */
static void *pack(void *items, int n, size_t size,
                  const struct packfield *fields, int nfields) {
  size_t total = (size_t)n * size;
  for (int i = 0; i < n; i++)
    for (int f = 0; f < nfields; f++)
      total += packfield_size((char *)items + i * size, &fields[f]);
  char *block = malloc(total > 0 ? total : 1);
  char *pool = block + (size_t)n * size;
  if (block != NULL && n > 0) memcpy(block, items, (size_t)n * size);
  for (int i = 0; i < n; i++)
    for (int f = 0; f < nfields; f++) {
      char *orig = (char *)items + i * size;
      char **orig_p = (char **)(orig + fields[f].ptr_offset);
      if (block != NULL && *orig_p != NULL) {
        size_t len = packfield_size(orig, &fields[f]);
        memcpy(pool, *orig_p, len);
        *(char **)(block + i * size + fields[f].ptr_offset) = pool;
        pool += len;
      }
      free(*orig_p);
    }
  free(items);
  return block;
}

/* Pack an array of n strings. */
static char **pack_strings(char **strings, int n) {
  const struct packfield f[] = {{0, -1}};
  return pack(strings, n, sizeof(char *), f, 1);
}

/*
 * The aggregate functions call several OCaml functions in turn. Errors are
 * sticky until cpdf_clearError, so a call failed if there was no error
 * beforehand but there is one afterwards.
 */
#define FAILED_SINCE(prior) ((prior) == 0 && cpdf_lastError != 0)

/*
 * Get the latest error from OCaml and replicate it here in C. Also update
 * the lastErrorString, This function is not exposed in the interface
 */
void updateLastError(void) {
  CAMLparam0();
  CAMLlocal3(getLastError_v, unit_v, result_v);
  CAMLlocal2(getLastErrorString_v, string_result_v);
  getLastError_v = *caml_named_value("getLastError");
  unit_v = Val_unit;
  result_v = caml_callback(getLastError_v, unit_v);
  cpdf_lastError = Int_val(result_v);
  getLastErrorString_v = *caml_named_value("getLastErrorString");
  string_result_v = caml_callback(getLastErrorString_v, unit_v);
  cpdf_lastErrorString = (char *)String_val(string_result_v);
  CAMLreturn0;
}

char *cpdf_version() {
  CAMLparam0();
  CAMLlocal1(version);
  version = *caml_named_value("version");
  char *str = (char *)String_val(version);
  CAMLreturnT(char *, str);
}

void cpdf_clearError(void) {
  CAMLparam0();
  CAMLlocal3(clearError_v, unit_v, result_v);
  clearError_v = *caml_named_value("clearError");
  unit_v = Val_unit;
  result_v = caml_callback(clearError_v, unit_v);
  cpdf_lastError = 0;
  cpdf_lastErrorString = "";
  CAMLreturn0;
}

void cpdf_setFast(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("setFast");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setSlow(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("setSlow");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
void cpdf_embedStd14(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("embedStd14");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_embedStd14Dir(char *a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("embedStd14Dir");
  args[0] = caml_copy_string(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setKern(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("setKern");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_onExit(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("onExit");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}

/* CHAPTER 1. Basics */

int cpdf_fromFile(char *a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("fromFile");
  args[0] = caml_copy_string(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
int cpdf_fromFileLazy(char *a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("fromFileLazy");
  args[0] = caml_copy_string(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
int cpdf_fromMemory(void *data, int len, char *userpw) {
  CAMLparam0();
  CAMLlocal4(pdf_v, bytestream, fn, userpw_v);
  bytestream =
      bigarray_of_data(data, len);
  fn = *caml_named_value("fromMemory");
  userpw_v = caml_copy_string(userpw);
  pdf_v = caml_callback2(fn, bytestream, userpw_v);
  updateLastError();
  CAMLreturnT(int, Int_val(pdf_v));
}
int cpdf_fromMemoryLazy(void *data, int len, char *userpw) {
  CAMLparam0();
  CAMLlocal4(pdf_v, bytestream, fn, userpw_v);
  bytestream =
      bigarray_of_data(data, len);
  fn = *caml_named_value("fromMemoryLazy");
  userpw_v = caml_copy_string(userpw);
  pdf_v = caml_callback2(fn, bytestream, userpw_v);
  updateLastError();
  CAMLreturnT(int, Int_val(pdf_v));
}
void cpdf_deletePdf(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("deletePdf");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_replacePdf(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("replacePdf");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
static int cpdf_startEnumeratePDFs(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("startEnumeratePDFs");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static int cpdf_enumeratePDFsKey(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("enumeratePDFsKey");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static void cpdf_endEnumeratePDFs(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("endEnumeratePDFs");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}

int *cpdf_enumeratePDFs(int *n) {
  int prior = cpdf_lastError;
  int count = cpdf_startEnumeratePDFs();
  int *keys = malloc((count > 0 ? count : 1) * sizeof(int));
  for (int i = 0; i < count; i++) keys[i] = cpdf_enumeratePDFsKey(i);
  cpdf_endEnumeratePDFs();
  if (FAILED_SINCE(prior)) {
    free(keys);
    *n = 0;
    return NULL;
  }
  *n = count;
  return keys;
}
double cpdf_ptOfCm(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("ptOfCm");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(double, Double_val(result_v));
}
double cpdf_ptOfMm(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("ptOfMm");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(double, Double_val(result_v));
}
double cpdf_ptOfIn(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("ptOfIn");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(double, Double_val(result_v));
}
double cpdf_cmOfPt(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("cmOfPt");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(double, Double_val(result_v));
}
double cpdf_mmOfPt(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("mmOfPt");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(double, Double_val(result_v));
}
double cpdf_inOfPt(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("inOfPt");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(double, Double_val(result_v));
}
int *cpdf_parsePagespec(int pdf, char *range, int *n) {
  CAMLparam0();
  CAMLlocal2(fn, result_v);
  fn = *caml_named_value("parsePagespec");
  result_v = caml_callback2(fn, Val_int(pdf), caml_copy_string(range));
  updateLastError();
  int len = Wosize_val(result_v);
  int *pages = malloc((len > 0 ? len : 1) * sizeof(int));
  for (int i = 0; i < len; i++) pages[i] = Int_val(Field(result_v, i));
  *n = len;
  CAMLreturnT(int *, pages);
}

int cpdf_validatePagespec(char *a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("validatePagespec");
  args[0] = caml_copy_string(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
int cpdf_pages(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("pages");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
int cpdf_pagesFast(char *a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("pagesFast");
  args[0] = caml_copy_string(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}

void cpdf_toFile(int pdf, char *filename, int linearize, int make_id) {
  CAMLparam0();
  CAMLlocal2(fn, unit);
  CAMLlocalN(args, 4);
  args[0] = Val_int(pdf);
  args[1] = caml_copy_string(filename);
  args[2] = Val_int(linearize);
  args[3] = Val_int(make_id);
  fn = *caml_named_value("toFile");
  unit = caml_callbackN(fn, 4, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_toFileExt(int pdf, char *filename, int linearize, int make_id,
                    int preserve_objstm, int create_objstm,
                    int compress_objstm) {
  CAMLparam0();
  CAMLlocal2(fn, unit);
  CAMLlocalN(args, 7);
  fn = *caml_named_value("toFileExt");
  args[0] = Val_int(pdf);
  args[1] = caml_copy_string(filename);
  args[2] = Val_int(linearize);
  args[3] = Val_int(make_id);
  args[4] = Val_bool(preserve_objstm);
  args[5] = Val_bool(create_objstm);
  args[6] = Val_bool(compress_objstm);
  unit = caml_callbackN(fn, 7, args);
  updateLastError();
  CAMLreturn0;
}

/* Copy a bigarray result to newly-allocated C memory, filling in its length. */
static void *copy_bytestream(value bytestream, int *retlen, const char *name) {
  int size = Caml_ba_array_val(bytestream)->dim[0];
  char *memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "%s: failed", name);
  if (size > 0) memcpy(memory, Caml_ba_data_val(bytestream), size);
  *retlen = size;
  return memory;
}

void *cpdf_toMemoryExt(int pdf, int linearize, int make_id,
                       int preserve_objstm, int generate_objstm,
                       int compress_objstm, int *retlen) {
  CAMLparam0();
  CAMLlocal2(fn, bytestream);
  CAMLlocalN(args, 6);
  args[0] = Val_int(pdf);
  args[1] = Val_bool(linearize);
  args[2] = Val_bool(make_id);
  args[3] = Val_bool(preserve_objstm);
  args[4] = Val_bool(generate_objstm);
  args[5] = Val_bool(compress_objstm);
  fn = *caml_named_value("toFileMemoryExt");
  bytestream = caml_callbackN(fn, 6, args);
  updateLastError();
  CAMLreturnT(void *, copy_bytestream(bytestream, retlen, "toMemoryExt"));
}

static value permissions_of_array(int *ps, int len) {
  CAMLparam0();
  CAMLlocal1(permissions);
  permissions = caml_alloc(len, 0);
  for (int x = 0; x < len; x++) Store_field(permissions, x, Val_int(ps[x]));
  CAMLreturn(permissions);
}

void *cpdf_toMemoryEncrypted(int pdf, int e, int *ps, int len, char *owner,
                             char *user, int linearize, int makeid,
                             int *retlen) {
  CAMLparam0();
  CAMLlocal2(fn, bytestream);
  CAMLlocalN(args, 7);
  args[0] = Val_int(pdf);
  args[1] = Val_int(e);
  args[2] = permissions_of_array(ps, len);
  args[3] = caml_copy_string(owner);
  args[4] = caml_copy_string(user);
  args[5] = Val_bool(linearize);
  args[6] = Val_bool(makeid);
  fn = *caml_named_value("toFileMemoryEncrypted");
  bytestream = caml_callbackN(fn, 7, args);
  updateLastError();
  CAMLreturnT(void *, copy_bytestream(bytestream, retlen, "toMemoryEncrypted"));
}

void *cpdf_toMemoryEncryptedExt(int pdf, int e, int *ps, int len, char *owner,
                                char *user, int linearize, int makeid,
                                int preserve_objstm, int generate_objstm,
                                int compress_objstm, int *retlen) {
  CAMLparam0();
  CAMLlocal2(fn, bytestream);
  CAMLlocalN(args, 10);
  args[0] = Val_int(pdf);
  args[1] = Val_int(e);
  args[2] = permissions_of_array(ps, len);
  args[3] = caml_copy_string(owner);
  args[4] = caml_copy_string(user);
  args[5] = Val_bool(linearize);
  args[6] = Val_bool(makeid);
  args[7] = Val_bool(preserve_objstm);
  args[8] = Val_bool(generate_objstm);
  args[9] = Val_bool(compress_objstm);
  fn = *caml_named_value("toFileMemoryEncryptedExt");
  bytestream = caml_callbackN(fn, 10, args);
  updateLastError();
  CAMLreturnT(void *,
              copy_bytestream(bytestream, retlen, "toMemoryEncryptedExt"));
}

int cpdf_pagesFastMemory(char *password, void *data, int len) {
  CAMLparam0();
  CAMLlocal4(fn, password_v, bytestream, result_v);
  password_v = caml_copy_string(password);
  bytestream =
      bigarray_of_data(data, len);
  fn = *caml_named_value("pagesFastMemory");
  result_v = caml_callback2(fn, password_v, bytestream);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}

void *cpdf_toMemory(int pdf, int linearize, int make_id, int *retlen) {
  CAMLparam0();
  CAMLlocal5(fn, bytestream, pdf_v, linearize_v, make_id_v);
  fn = *caml_named_value("toFileMemory");
  pdf_v = Val_int(pdf);
  linearize_v = Val_bool(linearize);
  make_id_v = Val_bool(make_id);
  bytestream = caml_callback3(fn, pdf_v, linearize_v, make_id_v);
  updateLastError();
  char *memory = NULL;
  int size = Caml_ba_array_val(bytestream)->dim[0];
  memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "toMemory: failed");
  if (size > 0) {
    int x;
    char *indata = Caml_ba_data_val(bytestream);
    for (x = 0; x < size; x++) {
      memory[x] = indata[x];
    };
  }
  *retlen = size;
  CAMLreturnT(void *, memory);
}

int cpdf_isEncrypted(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("isEncrypted");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
void cpdf_decryptPdf(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("decryptPdf");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_decryptPdfOwner(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("decryptPdfOwner");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_toFileEncrypted(int pdf, int e, int *ps, int len, char *owner,
                          char *user, int linearize, int makeid,
                          char *filename) {
  CAMLparam0();
  CAMLlocal4(unit, fn, temp, permissions);
  CAMLlocalN(args, 8);
  permissions = caml_alloc(len, 0);
  int x;
  for (x = 0; x < len; x++) {
    temp = Val_int(ps[x]);
    Store_field(permissions, x, temp);
  };
  args[0] = Val_int(pdf);
  args[1] = Val_int(e);
  args[2] = permissions;
  args[3] = caml_copy_string(owner);
  args[4] = caml_copy_string(user);
  args[5] = Val_int(linearize);
  args[6] = Val_int(makeid);
  args[7] = caml_copy_string(filename);
  fn = *caml_named_value("toFileEncrypted");
  unit = caml_callbackN(fn, 8, args);
  updateLastError();
  CAMLreturn0;
}

/* FIXME: Extend for recrypting at some point? */
void cpdf_toFileEncryptedExt(int pdf, int e, int *ps, int len, char *owner,
                             char *user, int linearize, int makeid,
                             int preserve_objstm, int generate_objstm,
                             int compress_objstm, char *filename) {
  CAMLparam0();
  CAMLlocal4(unit, fn, temp, permissions);
  CAMLlocalN(args, 11);
  permissions = caml_alloc(len, 0);
  int x;
  for (x = 0; x < len; x++) {
    temp = Val_int(ps[x]);
    Store_field(permissions, x, temp);
  };
  args[0] = Val_int(pdf);
  args[1] = Val_int(e);
  args[2] = permissions;
  args[3] = caml_copy_string(owner);
  args[4] = caml_copy_string(user);
  args[5] = Val_int(linearize);
  args[6] = Val_int(makeid);
  args[7] = Val_bool(preserve_objstm);
  args[8] = Val_bool(generate_objstm);
  args[9] = Val_bool(compress_objstm);
  args[10] = caml_copy_string(filename);
  fn = *caml_named_value("toFileEncryptedExt");
  unit = caml_callbackN(fn, 11, args);
  updateLastError();
  CAMLreturn0;
}

int cpdf_hasPermission(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("hasPermission");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
int cpdf_encryptionKind(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("encryptionKind");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}

int cpdf_numberRevisions(char *a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("numberRevisions");
  args[0] = caml_copy_string(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
int cpdf_fromFileRevision(char *a0, char *a1, int a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("fromFileRevision");
  args[0] = caml_copy_string(a0);
  args[1] = caml_copy_string(a1);
  args[2] = Val_int(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
void cpdf_setToolPath(char *a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setToolPath");
  args[0] = caml_copy_string(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}

/* CHAPTER 2. Merging and Splitting */

int cpdf_mergeSimple(int *pdfs, int len) {
  CAMLparam0();
  CAMLlocal4(fn, array, temp, out);
  array = caml_alloc(len, 0);
  int x;
  for (x = 0; x < len; x++) {
    temp = Val_int(pdfs[x]);
    Store_field(array, x, temp);
  };
  fn = *caml_named_value("mergeSimple");
  out = caml_callback(fn, array);
  updateLastError();
  CAMLreturnT(int, Int_val(out));
}

int cpdf_merge(int *pdfs, int len, int retain_numbering,
               int remove_duplicate_fonts) {
  CAMLparam0();
  CAMLlocal5(fn, array, temp, len_v, retain_numbering_v);
  CAMLlocal2(remove_duplicate_fonts_v, out);
  array = caml_alloc(len, 0);
  int x;
  for (x = 0; x < len; x++) {
    temp = Val_int(pdfs[x]);
    Store_field(array, x, temp);
  };
  fn = *caml_named_value("merge");
  retain_numbering_v = Val_int(retain_numbering);
  remove_duplicate_fonts_v = Val_int(remove_duplicate_fonts);
  out = caml_callback3(fn, array, retain_numbering_v, remove_duplicate_fonts_v);
  updateLastError();
  CAMLreturnT(int, Int_val(out));
}

int cpdf_mergeSame(int *pdfs, int len, int retain_numbering,
                   int remove_duplicate_fonts, char **ranges) {
  CAMLparam0();
  CAMLlocal3(array, rangearray, fn);
  CAMLlocal2(temp, out);
  CAMLlocalN(args, 4);
  array = caml_alloc(len, 0);
  rangearray = caml_alloc(len, 0);
  int x;
  for (x = 0; x < len; x++) {
    temp = Val_int(pdfs[x]);
    Store_field(array, x, temp);
  };
  for (x = 0; x < len; x++) {
    temp = caml_copy_string(ranges[x]);
    Store_field(rangearray, x, temp);
  };
  fn = *caml_named_value("mergeSame");
  args[0] = array;
  args[1] = Val_int(retain_numbering);
  args[2] = Val_int(remove_duplicate_fonts);
  args[3] = rangearray;
  out = caml_callbackN(fn, 4, args);
  updateLastError();
  CAMLreturnT(int, Int_val(out));
}

int cpdf_selectPages(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("selectPages");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}

int *cpdf_splitOnBookmarks(int pdf, int level, int *n) {
  CAMLparam0();
  CAMLlocal2(fn, result_v);
  fn = *caml_named_value("splitOnBookmarks");
  result_v = caml_callback2(fn, Val_int(pdf), Val_int(level));
  updateLastError();
  int len = Wosize_val(result_v);
  int *pdfs = malloc((len > 0 ? len : 1) * sizeof(int));
  for (int i = 0; i < len; i++) pdfs[i] = Int_val(Field(result_v, i));
  *n = len;
  CAMLreturnT(int *, pdfs);
}

/* CHAPTER 3. Pages */

void cpdf_scalePages(int a0, char *a1, double a2, double a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("scalePages");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_scaleToFit(int a0, char *a1, double a2, double a3, double a4, int a5) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 6);
  fn_v = *caml_named_value("scaleToFit");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  args[4] = caml_copy_double(a4);
  args[5] = Val_int(a5);
  result_v = caml_callbackN(fn_v, 6, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_scaleToFitPaper(int a0, char *a1, int a2, double a3, int a4) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 5);
  fn_v = *caml_named_value("scaleToFitPaper");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = Val_int(a2);
  args[3] = caml_copy_double(a3);
  args[4] = Val_int(a4);
  result_v = caml_callbackN(fn_v, 5, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_scaleContents(int pdf, char *range, struct cpdf_position pos,
                        double scale) {
  CAMLparam0();
  CAMLlocalN(args, 6);
  CAMLlocal3(unit, camlpos, fn);
  args[0] = Val_int(pdf);
  args[1] = caml_copy_string(range);
  args[2] = Val_int(pos.cpdf_anchor);
  args[3] = caml_copy_double(pos.cpdf_coord1);
  args[4] = caml_copy_double(pos.cpdf_coord2);
  args[5] = caml_copy_double(scale);
  fn = *caml_named_value("scaleContents");
  unit = caml_callbackN(fn, 6, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_shiftContents(int a0, char *a1, double a2, double a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("shiftContents");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_shiftBoxes(int a0, char *a1, double a2, double a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("shiftBoxes");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_rotate(int a0, char *a1, int a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("rotate");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = Val_int(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_rotateBy(int a0, char *a1, int a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("rotateBy");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = Val_int(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_rotateContents(int a0, char *a1, double a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("rotateContents");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_double(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_upright(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("upright");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_hFlip(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("hFlip");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_vFlip(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("vFlip");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_crop(int a0, char *a1, double a2, double a3, double a4, double a5) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 6);
  fn_v = *caml_named_value("crop");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  args[4] = caml_copy_double(a4);
  args[5] = caml_copy_double(a5);
  result_v = caml_callbackN(fn_v, 6, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeCrop(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("removeCrop");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeTrim(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("removeTrim");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeArt(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("removeArt");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeBleed(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("removeBleed");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_trimMarks(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("trimMarks");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_showBoxes(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("showBoxes");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_hardBox(int a0, char *a1, char *a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("hardBox");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_string(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_copyBox(int a0, char *a1, char *a2, char *a3, int a4) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 5);
  fn_v = *caml_named_value("copyBox");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_string(a2);
  args[3] = caml_copy_string(a3);
  args[4] = Val_int(a4);
  result_v = caml_callbackN(fn_v, 5, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_centerToFit(int a0, char *a1, double a2, double a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("centerToFit");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_centerToFitPaper(int a0, char *a1, int a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("centerToFitPaper");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = Val_int(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_stretch(int a0, char *a1, double a2, double a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("stretch");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}

/* CHAPTER 5. Compression */

void cpdf_compress(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("compress");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_decompress(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("decompress");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_squeezeInMemory(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("squeezeInMemory");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}

/* CHAPTER 6. Bookmarks */

static void cpdf_startGetBookmarkInfo(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("startGetBookmarkInfo");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
static int cpdf_numberBookmarks(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("numberBookmarks");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static int cpdf_getBookmarkLevel(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getBookmarkLevel");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static int cpdf_getBookmarkPage(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("getBookmarkPage");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static char *cpdf_getBookmarkText(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getBookmarkText");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static int cpdf_getBookmarkOpenStatus(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getBookmarkOpenStatus");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static void cpdf_endGetBookmarkInfo(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("endGetBookmarkInfo");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
static void cpdf_startSetBookmarkInfo(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("startSetBookmarkInfo");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
static void cpdf_setBookmarkLevel(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setBookmarkLevel");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
static void cpdf_setBookmarkPage(int a0, int a1, int a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("setBookmarkPage");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  args[2] = Val_int(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
static void cpdf_setBookmarkOpenStatus(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setBookmarkOpenStatus");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
static void cpdf_setBookmarkText(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setBookmarkText");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
static void cpdf_endSetBookmarkInfo(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("endSetBookmarkInfo");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}

struct cpdf_bookmark *cpdf_getBookmarks(int pdf, int *n) {
  int prior = cpdf_lastError;
  cpdf_startGetBookmarkInfo(pdf);
  int count = cpdf_numberBookmarks();
  struct cpdf_bookmark *bs = calloc(count > 0 ? count : 1, sizeof(*bs));
  for (int i = 0; i < count; i++) {
    bs[i].level = cpdf_getBookmarkLevel(i);
    bs[i].page = cpdf_getBookmarkPage(pdf, i);
    bs[i].text = copy_string(cpdf_getBookmarkText(i));
    bs[i].open = cpdf_getBookmarkOpenStatus(i);
  }
  cpdf_endGetBookmarkInfo();
  const struct packfield f[] = {
      {offsetof(struct cpdf_bookmark, text), -1}};
  bs = pack(bs, count, sizeof(*bs), f, 1);
  if (FAILED_SINCE(prior)) {
    free(bs);
    *n = 0;
    return NULL;
  }
  *n = count;
  return bs;
}

void cpdf_setBookmarks(int pdf, struct cpdf_bookmark *bs, int n) {
  cpdf_startSetBookmarkInfo(n);
  for (int i = 0; i < n; i++) {
    cpdf_setBookmarkLevel(i, bs[i].level);
    cpdf_setBookmarkPage(pdf, i, bs[i].page);
    cpdf_setBookmarkOpenStatus(i, bs[i].open);
    cpdf_setBookmarkText(i, bs[i].text);
  }
  cpdf_endSetBookmarkInfo(pdf);
}
void *cpdf_getBookmarksJSON(int filesize, int pdf, int *retlen) {
  CAMLparam0();
  CAMLlocal4(fn, filesize_v, bytestream, pdf_v);
  fn = *caml_named_value("getBookmarksJSON");
  pdf_v = Val_int(pdf);
  filesize_v = Val_int(filesize);
  bytestream = caml_callback2(fn, filesize_v, pdf_v);
  updateLastError();
  char *memory = NULL;
  int size = Caml_ba_array_val(bytestream)->dim[0];
  memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "getBookmarksJSON: failed");
  if (size > 0) {
    int x;
    char *indata = Caml_ba_data_val(bytestream);
    for (x = 0; x < size; x++) {
      memory[x] = indata[x];
    };
  }
  *retlen = size;
  CAMLreturnT(void *, memory);
}
void cpdf_setBookmarksJSON(int pdf, void *data, int len) {
  CAMLparam0();
  CAMLlocal4(unit, bytestream, fn, valpdf);
  bytestream =
      bigarray_of_data(data, len);
  fn = *caml_named_value("setBookmarksJSON");
  valpdf = Val_int(pdf);
  unit = caml_callback2(fn, valpdf, bytestream);
  updateLastError();
  CAMLreturn0;
}
void cpdf_bookmarksOpenToLevel(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("bookmarksOpenToLevel");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_tableOfContents(int pdf, char *font, double fontsize, char *title,
                          int bookmark, int dotleader) {
  CAMLparam0();
  CAMLlocal2(fn_v, out_v);
  CAMLlocalN(args, 6);
  args[0] = Val_int(pdf);
  args[1] = caml_copy_string(font);
  args[2] = caml_copy_double(fontsize);
  args[3] = caml_copy_string(title);
  args[4] = Val_bool(bookmark);
  args[5] = Val_bool(dotleader);
  fn_v = *caml_named_value("tableOfContents");
  out_v = caml_callbackN(fn_v, 6, args);
  updateLastError();
  CAMLreturn0;
}

/* CHAPTER 7. Presentations */

void cpdf_presentation(int pdf, char *range, char *transition, double duration,
                       int horizontal, int inward, int direction,
                       double effect_duration) {
  CAMLparam0();
  CAMLlocal2(fn, unit);
  CAMLlocalN(args, 8);
  args[0] = Val_int(pdf);
  args[1] = caml_copy_string(range);
  args[2] = caml_copy_string(transition);
  args[3] = caml_copy_double(duration);
  args[4] = Val_bool(horizontal);
  args[5] = Val_bool(inward);
  args[6] = Val_int(direction);
  args[7] = caml_copy_double(effect_duration);
  fn = *caml_named_value("presentation");
  unit = caml_callbackN(fn, 8, args);
  updateLastError();
  CAMLreturn0;
}

/* CHAPTER 8. Logos, Watermarks and Stamps */

void cpdf_stampOn(int a0, int a1, char *a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("stampOn");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  args[2] = caml_copy_string(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_stampUnder(int a0, int a1, char *a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("stampUnder");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  args[2] = caml_copy_string(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_stampExtended(int pdf, int pdf2, char *range, int isover,
                        int scale_stamp_to_fit, struct cpdf_position pos,
                        char *relative_to_box) {
  CAMLparam0();
  CAMLlocal2(fn, unit);
  CAMLlocalN(args, 9);
  fn = *caml_named_value("stampExtended");
  args[0] = Val_int(pdf);
  args[1] = Val_int(pdf2);
  args[2] = caml_copy_string(range);
  args[3] = Val_int(isover);
  args[4] = Val_int(scale_stamp_to_fit);
  args[5] = caml_copy_double(pos.cpdf_coord1);
  args[6] = caml_copy_double(pos.cpdf_coord2);
  args[7] = Val_int(pos.cpdf_anchor);
  args[8] = caml_copy_string(relative_to_box);
  unit = caml_callbackN(fn, 9, args);
  updateLastError();
  CAMLreturn0;
}

int cpdf_combinePages(int under, int over, int scale_to_fit, int underneath) {
  CAMLparam0();
  CAMLlocal2(fn, pdf_v);
  CAMLlocalN(args, 4);
  args[0] = Val_int(under);
  args[1] = Val_int(over);
  args[2] = Val_bool(scale_to_fit);
  args[3] = Val_bool(underneath);
  fn = *caml_named_value("combinePages");
  pdf_v = caml_callbackN(fn, 4, args);
  updateLastError();
  CAMLreturnT(int, Int_val(pdf_v));
}

void cpdf_addText(int metrics, int pdf, char *range, char *text,
                  struct cpdf_position pos, double linespacing, int bates,
                  int bates_pad_to, char *font, double fontsize, double r,
                  double g, double b, int underneath, char *relative_to_box,
                  int outline, double opacity,
                  enum cpdf_justification justification, int midline,
                  int topline, int rotation, int url_border, char *filename,
                  double linewidth) {
  CAMLparam0();
  CAMLlocal2(fn, unit);
  CAMLlocalN(args, 26);
  fn = *caml_named_value("addText");
  args[0] = Val_bool(metrics);
  args[1] = Val_int(pdf);
  args[2] = caml_copy_string(range);
  args[3] = caml_copy_string(text);
  args[4] = Val_int(pos.cpdf_anchor);
  args[5] = caml_copy_double(pos.cpdf_coord1);
  args[6] = caml_copy_double(pos.cpdf_coord2);
  args[7] = caml_copy_double(linespacing);
  args[8] = Val_int(bates);
  args[9] = Val_int(bates_pad_to);
  args[10] = caml_copy_string(font);
  args[11] = caml_copy_double(fontsize);
  args[12] = caml_copy_double(r);
  args[13] = caml_copy_double(g);
  args[14] = caml_copy_double(b);
  args[15] = Val_bool(underneath);
  args[16] = caml_copy_string(relative_to_box);
  args[17] = Val_bool(outline);
  args[18] = caml_copy_double(opacity);
  args[19] = Val_int(justification);
  args[20] = Val_bool(midline);
  args[21] = Val_bool(topline);
  args[22] = Val_int(rotation);
  args[23] = Val_bool(url_border);
  args[24] = caml_copy_string(filename);
  args[25] = caml_copy_double(linewidth);
  unit = caml_callbackN(fn, 26, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_addRectangle(int pdf, char *range, double w, double h,
                       struct cpdf_position pos, double r, double g, double b,
                       int outline, double linewidth, double opacity,
                       char *relative_to_box, int underneath) {
  CAMLparam0();
  CAMLlocal2(fn, unit);
  CAMLlocalN(args, 15);
  fn = *caml_named_value("addRectangle");
  args[0] = Val_int(pdf);
  args[1] = caml_copy_string(range);
  args[2] = caml_copy_double(w);
  args[3] = caml_copy_double(h);
  args[4] = Val_int(pos.cpdf_anchor);
  args[5] = caml_copy_double(pos.cpdf_coord1);
  args[6] = caml_copy_double(pos.cpdf_coord2);
  args[7] = caml_copy_double(r);
  args[8] = caml_copy_double(g);
  args[9] = caml_copy_double(b);
  args[10] = Val_bool(outline);
  args[11] = caml_copy_double(linewidth);
  args[12] = caml_copy_double(opacity);
  args[13] = caml_copy_string(relative_to_box);
  args[14] = Val_bool(underneath);
  unit = caml_callbackN(fn, 15, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_addTextSimple(int pdf, char *range, char *text,
                        struct cpdf_position pos, char *font,
                        double fontsize) {
  cpdf_addText(0,               /* Add text, rather than collecting metrics */
               pdf, range, text, pos,
               1.0,             /* Normal line spacing */
               0,               /* Starting bates number */
               0,               /* No bates padding */
               font, fontsize,
               0.0, 0.0, 0.0,   /* Black */
               0,               /* Not underneath */
               "/MediaBox",     /* Relative to media box */
               0,               /* Not outlined */
               1.0,             /* Opaque */
               cpdf_leftJustify,
               0,               /* Baseline, not midline */
               0,               /* Baseline, not topline */
               0,               /* Not rotated */
               0,               /* No URL border */
               "",              /* No file name */
               0.0);            /* Line width */
}

void cpdf_removeText(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("removeText");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
int cpdf_textWidth(char *a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("textWidth");
  args[0] = caml_copy_string(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
void cpdf_addContent(char *a0, int a1, int a2, char *a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("addContent");
  args[0] = caml_copy_string(a0);
  args[1] = Val_int(a1);
  args[2] = Val_int(a2);
  args[3] = caml_copy_string(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}
char *cpdf_stampAsXObject(int a0, char *a1, int a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("stampAsXObject");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = Val_int(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}

/* CHAPTER 9. Multipage facilities */

void cpdf_impose(int pdf, const char range[], double x, double y, int fit,
                 int columns, int rtl, int btt, int center, double margin,
                 double spacing, double linewidth) {
  CAMLparam0();
  CAMLlocalN(args, 12);
  args[0] = Val_int(pdf);
  args[1] = caml_copy_string(range);
  args[2] = caml_copy_double(x);
  args[3] = caml_copy_double(y);
  args[4] = Val_bool(fit);
  args[5] = Val_bool(columns);
  args[6] = Val_bool(rtl);
  args[7] = Val_bool(btt);
  args[8] = Val_bool(center);
  args[9] = caml_copy_double(margin);
  args[10] = caml_copy_double(spacing);
  args[11] = caml_copy_double(linewidth);
  CAMLlocal2(fn, out_v);
  fn = *caml_named_value("impose");
  out_v = caml_callbackN(fn, 12, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_twoUp(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("twoUp");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_twoUpStack(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("twoUpStack");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_chop(int a0, char *a1, int a2, int a3, int a4, int a5, int a6) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 7);
  fn_v = *caml_named_value("chop");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = Val_int(a2);
  args[3] = Val_int(a3);
  args[4] = Val_int(a4);
  args[5] = Val_int(a5);
  args[6] = Val_int(a6);
  result_v = caml_callbackN(fn_v, 7, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_chopH(int a0, char *a1, int a2, double a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("chopH");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = Val_int(a2);
  args[3] = caml_copy_double(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_chopV(int a0, char *a1, int a2, double a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("chopV");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = Val_int(a2);
  args[3] = caml_copy_double(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_padBefore(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("padBefore");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_padAfter(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("padAfter");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_padEvery(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("padEvery");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_padMultiple(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("padMultiple");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_padMultipleBefore(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("padMultipleBefore");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}

/* CHAPTER 10. Annotations */

void *cpdf_annotationsJSON(int pdf, char *range, char *subtypes,
                           char *subtypes_no, int *retlen) {
  CAMLparam0();
  CAMLlocal2(fn, bytestream);
  CAMLlocalN(args, 4);
  args[0] = Val_int(pdf);
  args[1] = caml_copy_string(range);
  args[2] = caml_copy_string(subtypes);
  args[3] = caml_copy_string(subtypes_no);
  fn = *caml_named_value("annotationsJSON");
  bytestream = caml_callbackN(fn, 4, args);
  updateLastError();
  CAMLreturnT(void *, copy_bytestream(bytestream, retlen, "annotationsJSON"));
}
void cpdf_removeAnnotations(int a0, char *a1, char *a2, char *a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("removeAnnotations");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_string(a2);
  args[3] = caml_copy_string(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setAnnotationsJSON(int pdf, void *data, int len) {
  CAMLparam0();
  CAMLlocal4(unit, bytestream, fn, valpdf);
  bytestream =
      bigarray_of_data(data, len);
  fn = *caml_named_value("setAnnotationsJSON");
  valpdf = Val_int(pdf);
  unit = caml_callback2(fn, valpdf, bytestream);
  updateLastError();
  CAMLreturn0;
}
void cpdf_flattenAnnotations(int a0, char *a1, char *a2, char *a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("flattenAnnotations");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_string(a2);
  args[3] = caml_copy_string(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_copyAnnotations(int a0, int a1, char *a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("copyAnnotations");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  args[2] = caml_copy_string(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_addRedactionAnnotation(int pdf, char *range, double minx, double miny,
                                 double maxx, double maxy, char *overlay,
                                 char *font, double fontsize) {
  CAMLparam0();
  CAMLlocal2(fn, unit);
  CAMLlocalN(args, 9);
  args[0] = Val_int(pdf);
  args[1] = caml_copy_string(range);
  args[2] = caml_copy_double(minx);
  args[3] = caml_copy_double(miny);
  args[4] = caml_copy_double(maxx);
  args[5] = caml_copy_double(maxy);
  args[6] = caml_copy_string(overlay);
  args[7] = caml_copy_string(font);
  args[8] = caml_copy_double(fontsize);
  fn = *caml_named_value("addRedactionAnnotation");
  unit = caml_callbackN(fn, 9, args);
  updateLastError();
  CAMLreturn0;
}

/* CHAPTER 11. Document Information and Metadata */

int cpdf_isLinearized(char *a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("isLinearized");
  args[0] = caml_copy_string(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
int cpdf_hasObjectStreams(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("hasObjectStreams");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
char *cpdf_id1(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("id1");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
char *cpdf_id2(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("id2");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
int cpdf_hasAcroForm(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("hasAcroForm");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static int cpdf_startGetSubformats(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("startGetSubformats");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static char *cpdf_getSubformat(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getSubformat");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static void cpdf_endGetSubformats(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("endGetSubformats");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}

char **cpdf_getSubformats(int pdf, int *n) {
  int prior = cpdf_lastError;
  int count = cpdf_startGetSubformats(pdf);
  char **ss = calloc(count > 0 ? count : 1, sizeof(char *));
  for (int i = 0; i < count; i++) ss[i] = copy_string(cpdf_getSubformat(i));
  cpdf_endGetSubformats();
  ss = pack_strings(ss, count);
  if (FAILED_SINCE(prior)) {
    free(ss);
    *n = 0;
    return NULL;
  }
  *n = count;
  return ss;
}
int cpdf_getVersion(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getVersion");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
int cpdf_getMajorVersion(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getMajorVersion");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
char *cpdf_getTitle(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getTitle");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
char *cpdf_getAuthor(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getAuthor");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
char *cpdf_getSubject(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getSubject");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
char *cpdf_getKeywords(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getKeywords");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
char *cpdf_getCreator(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getCreator");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
char *cpdf_getProducer(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getProducer");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
char *cpdf_getCreationDate(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getCreationDate");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
char *cpdf_getModificationDate(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getModificationDate");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
char *cpdf_getTitleXMP(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getTitleXMP");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
char *cpdf_getAuthorXMP(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getAuthorXMP");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
char *cpdf_getSubjectXMP(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getSubjectXMP");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
char *cpdf_getKeywordsXMP(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getKeywordsXMP");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
char *cpdf_getCreatorXMP(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getCreatorXMP");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
char *cpdf_getProducerXMP(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getProducerXMP");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
char *cpdf_getCreationDateXMP(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getCreationDateXMP");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
char *cpdf_getModificationDateXMP(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getModificationDateXMP");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
void cpdf_setTitle(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setTitle");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setAuthor(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setAuthor");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setSubject(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setSubject");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setKeywords(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setKeywords");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setCreator(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setCreator");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setProducer(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setProducer");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setCreationDate(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setCreationDate");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setModificationDate(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setModificationDate");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setTitleXMP(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setTitleXMP");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setAuthorXMP(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setAuthorXMP");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setSubjectXMP(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setSubjectXMP");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setKeywordsXMP(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setKeywordsXMP");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setCreatorXMP(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setCreatorXMP");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setProducerXMP(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setProducerXMP");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setCreationDateXMP(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setCreationDateXMP");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setModificationDateXMP(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setModificationDateXMP");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_getDateComponents(char *date, int *year, int *month, int *day,
                            int *hour, int *minute, int *second,
                            int *hour_offset, int *minute_offset) {
  CAMLparam0();
  CAMLlocal5(fn, str_v, out_v, year_v, month_v);
  CAMLlocal5(day_v, hour_v, minute_v, second_v, hour_offset_v);
  CAMLlocal1(minute_offset_v);
  fn = *caml_named_value("getDateComponents");
  str_v = caml_copy_string(date);
  out_v = caml_callback(fn, str_v);
  updateLastError();
  year_v = Field(out_v, 0);
  month_v = Field(out_v, 1);
  day_v = Field(out_v, 2);
  hour_v = Field(out_v, 3);
  minute_v = Field(out_v, 4);
  second_v = Field(out_v, 5);
  hour_offset_v = Field(out_v, 6);
  minute_offset_v = Field(out_v, 7);
  *year = Int_val(year_v);
  *month = Int_val(month_v);
  *day = Int_val(day_v);
  *hour = Int_val(hour_v);
  *minute = Int_val(minute_v);
  *second = Int_val(second_v);
  *hour_offset = Int_val(hour_offset_v);
  *minute_offset = Int_val(minute_offset_v);
  CAMLreturn0;
}

char *cpdf_dateStringOfComponents(int year, int month, int day, int hour,
                                  int minute, int second, int hour_offset,
                                  int minute_offset) {
  CAMLparam0();
  CAMLlocalN(args, 8);
  CAMLlocal2(fn, string_out);
  args[0] = Val_int(year);
  args[1] = Val_int(month);
  args[2] = Val_int(day);
  args[3] = Val_int(hour);
  args[4] = Val_int(minute);
  args[5] = Val_int(second);
  args[6] = Val_int(hour_offset);
  args[7] = Val_int(minute_offset);
  fn = *caml_named_value("dateStringOfComponents");
  string_out = caml_callbackN(fn, 8, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(string_out));
}

int cpdf_getPageRotation(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("getPageRotation");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
int cpdf_numAnnots(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("numAnnots");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
int cpdf_hasBox(int a0, int a1, char *a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("hasBox");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  args[2] = caml_copy_string(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
void cpdf_getMediaBox(int pdf, int pagenumber, double *minx, double *maxx,
                      double *miny, double *maxy) {
  CAMLparam0();
  CAMLlocal5(fn, pdf_v, pagenumber_v, tuple_v, minx_v);
  CAMLlocal3(maxx_v, miny_v, maxy_v);
  fn = *caml_named_value("getMediaBox");
  pdf_v = Val_int(pdf);
  pagenumber_v = Val_int(pagenumber);
  tuple_v = caml_callback2(fn, pdf_v, pagenumber_v);
  updateLastError();
  minx_v = Field(tuple_v, 0);
  maxx_v = Field(tuple_v, 1);
  miny_v = Field(tuple_v, 2);
  maxy_v = Field(tuple_v, 3);
  *minx = Double_val(minx_v);
  *maxx = Double_val(maxx_v);
  *miny = Double_val(miny_v);
  *maxy = Double_val(maxy_v);
  CAMLreturn0;
}
void cpdf_getCropBox(int pdf, int pagenumber, double *minx, double *maxx,
                      double *miny, double *maxy) {
  CAMLparam0();
  CAMLlocal5(fn, pdf_v, pagenumber_v, tuple_v, minx_v);
  CAMLlocal3(maxx_v, miny_v, maxy_v);
  fn = *caml_named_value("getCropBox");
  pdf_v = Val_int(pdf);
  pagenumber_v = Val_int(pagenumber);
  tuple_v = caml_callback2(fn, pdf_v, pagenumber_v);
  updateLastError();
  minx_v = Field(tuple_v, 0);
  maxx_v = Field(tuple_v, 1);
  miny_v = Field(tuple_v, 2);
  maxy_v = Field(tuple_v, 3);
  *minx = Double_val(minx_v);
  *maxx = Double_val(maxx_v);
  *miny = Double_val(miny_v);
  *maxy = Double_val(maxy_v);
  CAMLreturn0;
}
void cpdf_getTrimBox(int pdf, int pagenumber, double *minx, double *maxx,
                      double *miny, double *maxy) {
  CAMLparam0();
  CAMLlocal5(fn, pdf_v, pagenumber_v, tuple_v, minx_v);
  CAMLlocal3(maxx_v, miny_v, maxy_v);
  fn = *caml_named_value("getTrimBox");
  pdf_v = Val_int(pdf);
  pagenumber_v = Val_int(pagenumber);
  tuple_v = caml_callback2(fn, pdf_v, pagenumber_v);
  updateLastError();
  minx_v = Field(tuple_v, 0);
  maxx_v = Field(tuple_v, 1);
  miny_v = Field(tuple_v, 2);
  maxy_v = Field(tuple_v, 3);
  *minx = Double_val(minx_v);
  *maxx = Double_val(maxx_v);
  *miny = Double_val(miny_v);
  *maxy = Double_val(maxy_v);
  CAMLreturn0;
}
void cpdf_getArtBox(int pdf, int pagenumber, double *minx, double *maxx,
                      double *miny, double *maxy) {
  CAMLparam0();
  CAMLlocal5(fn, pdf_v, pagenumber_v, tuple_v, minx_v);
  CAMLlocal3(maxx_v, miny_v, maxy_v);
  fn = *caml_named_value("getArtBox");
  pdf_v = Val_int(pdf);
  pagenumber_v = Val_int(pagenumber);
  tuple_v = caml_callback2(fn, pdf_v, pagenumber_v);
  updateLastError();
  minx_v = Field(tuple_v, 0);
  maxx_v = Field(tuple_v, 1);
  miny_v = Field(tuple_v, 2);
  maxy_v = Field(tuple_v, 3);
  *minx = Double_val(minx_v);
  *maxx = Double_val(maxx_v);
  *miny = Double_val(miny_v);
  *maxy = Double_val(maxy_v);
  CAMLreturn0;
}
void cpdf_getBleedBox(int pdf, int pagenumber, double *minx, double *maxx,
                      double *miny, double *maxy) {
  CAMLparam0();
  CAMLlocal5(fn, pdf_v, pagenumber_v, tuple_v, minx_v);
  CAMLlocal3(maxx_v, miny_v, maxy_v);
  fn = *caml_named_value("getBleedBox");
  pdf_v = Val_int(pdf);
  pagenumber_v = Val_int(pagenumber);
  tuple_v = caml_callback2(fn, pdf_v, pagenumber_v);
  updateLastError();
  minx_v = Field(tuple_v, 0);
  maxx_v = Field(tuple_v, 1);
  miny_v = Field(tuple_v, 2);
  maxy_v = Field(tuple_v, 3);
  *minx = Double_val(minx_v);
  *maxx = Double_val(maxx_v);
  *miny = Double_val(miny_v);
  *maxy = Double_val(maxy_v);
  CAMLreturn0;
}
void cpdf_setMediabox(int a0, char *a1, double a2, double a3, double a4, double a5) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 6);
  fn_v = *caml_named_value("setMediabox");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  args[4] = caml_copy_double(a4);
  args[5] = caml_copy_double(a5);
  result_v = caml_callbackN(fn_v, 6, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setCropBox(int a0, char *a1, double a2, double a3, double a4, double a5) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 6);
  fn_v = *caml_named_value("setCropBox");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  args[4] = caml_copy_double(a4);
  args[5] = caml_copy_double(a5);
  result_v = caml_callbackN(fn_v, 6, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setTrimBox(int a0, char *a1, double a2, double a3, double a4, double a5) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 6);
  fn_v = *caml_named_value("setTrimBox");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  args[4] = caml_copy_double(a4);
  args[5] = caml_copy_double(a5);
  result_v = caml_callbackN(fn_v, 6, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setArtBox(int a0, char *a1, double a2, double a3, double a4, double a5) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 6);
  fn_v = *caml_named_value("setArtBox");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  args[4] = caml_copy_double(a4);
  args[5] = caml_copy_double(a5);
  result_v = caml_callbackN(fn_v, 6, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setBleedBox(int a0, char *a1, double a2, double a3, double a4, double a5) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 6);
  fn_v = *caml_named_value("setBleedBox");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  args[4] = caml_copy_double(a4);
  args[5] = caml_copy_double(a5);
  result_v = caml_callbackN(fn_v, 6, args);
  updateLastError();
  CAMLreturn0;
}
void *cpdf_pageInfoJSON(int pdf, int *retlen) {
  CAMLparam0();
  CAMLlocal3(fn, bytestream, pdf_v);
  fn = *caml_named_value("pageInfoJSON");
  pdf_v = Val_int(pdf);
  bytestream = caml_callback(fn, pdf_v);
  updateLastError();
  char *memory = NULL;
  int size = Caml_ba_array_val(bytestream)->dim[0];
  memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "pageInfoJSON: failed");
  if (size > 0) {
    int x;
    char *indata = Caml_ba_data_val(bytestream);
    for (x = 0; x < size; x++) {
      memory[x] = indata[x];
    };
  }
  *retlen = size;
  CAMLreturnT(void *, memory);
}
void cpdf_markTrapped(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("markTrapped");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_markUntrapped(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("markUntrapped");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_markTrappedXMP(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("markTrappedXMP");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_markUntrappedXMP(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("markUntrappedXMP");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setPageLayout(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setPageLayout");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
int cpdf_getPageLayout(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getPageLayout");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
void cpdf_setPageMode(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setPageMode");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
int cpdf_getPageMode(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getPageMode");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
int cpdf_getHideToolbar(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getHideToolbar");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
void cpdf_hideToolbar(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("hideToolbar");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
int cpdf_getHideMenubar(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getHideMenubar");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
void cpdf_hideMenubar(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("hideMenubar");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
int cpdf_getHideWindowUi(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getHideWindowUi");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
void cpdf_hideWindowUi(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("hideWindowUi");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
int cpdf_getFitWindow(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getFitWindow");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
void cpdf_fitWindow(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("fitWindow");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
int cpdf_getCenterWindow(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getCenterWindow");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
void cpdf_centerWindow(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("centerWindow");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
int cpdf_getDisplayDocTitle(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getDisplayDocTitle");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
void cpdf_displayDocTitle(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("displayDocTitle");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_openAtPage(int a0, int a1, int a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("openAtPage");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  args[2] = Val_int(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_openAtPageCustom(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("openAtPageCustom");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
int cpdf_getNonFullScreenPageMode(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getNonFullScreenPageMode");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
void cpdf_nonFullScreenPageMode(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("nonFullScreenPageMode");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setMetadataFromFile(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setMetadataFromFile");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setMetadataFromByteArray(int pdf, void *data, int len) {
  CAMLparam0();
  CAMLlocal4(unit, bytestream, fn, valpdf);
  bytestream =
      bigarray_of_data(data, len);
  fn = *caml_named_value("setMetadataFromByteArray");
  valpdf = Val_int(pdf);
  unit = caml_callback2(fn, valpdf, bytestream);
  updateLastError();
  CAMLreturn0;
}
void *cpdf_getMetadata(int pdf, int *retlen) {
  CAMLparam0();
  CAMLlocal3(fn, bytestream, pdf_v);
  fn = *caml_named_value("getMetadata");
  pdf_v = Val_int(pdf);
  bytestream = caml_callback(fn, pdf_v);
  updateLastError();
  char *memory = NULL;
  int size = Caml_ba_array_val(bytestream)->dim[0];
  memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "getMetadata: failed");
  if (size > 0) {
    int x;
    char *indata = Caml_ba_data_val(bytestream);
    for (x = 0; x < size; x++) {
      memory[x] = indata[x];
    };
  }
  *retlen = size;
  CAMLreturnT(void *, memory);
}
void cpdf_removeMetadata(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removeMetadata");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_createMetadata(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("createMetadata");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setMetadataDate(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setMetadataDate");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_addPageLabels(int a0, int a1, char *a2, int a3, char *a4, int a5) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 6);
  fn_v = *caml_named_value("addPageLabels");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  args[2] = caml_copy_string(a2);
  args[3] = Val_int(a3);
  args[4] = caml_copy_string(a4);
  args[5] = Val_int(a5);
  result_v = caml_callbackN(fn_v, 6, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removePageLabels(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removePageLabels");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
static int cpdf_startGetPageLabels(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("startGetPageLabels");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static void cpdf_endGetPageLabels(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("endGetPageLabels");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
static int cpdf_getPageLabelOffset(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getPageLabelOffset");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static int cpdf_getPageLabelStyle(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getPageLabelStyle");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static int cpdf_getPageLabelRange(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getPageLabelRange");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static char *cpdf_getPageLabelPrefix(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getPageLabelPrefix");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}

struct cpdf_pageLabel *cpdf_getPageLabels(int pdf, int *n) {
  int prior = cpdf_lastError;
  int count = cpdf_startGetPageLabels(pdf);
  struct cpdf_pageLabel *ls = calloc(count > 0 ? count : 1, sizeof(*ls));
  for (int i = 0; i < count; i++) {
    ls[i].style = cpdf_getPageLabelStyle(i);
    ls[i].prefix = copy_string(cpdf_getPageLabelPrefix(i));
    /* NB the OCaml getPageLabelOffset gives the start page, and
     * getPageLabelRange the start value. */
    ls[i].startpage = cpdf_getPageLabelOffset(i);
    ls[i].startvalue = cpdf_getPageLabelRange(i);
  }
  cpdf_endGetPageLabels();
  const struct packfield f[] = {
      {offsetof(struct cpdf_pageLabel, prefix), -1}};
  ls = pack(ls, count, sizeof(*ls), f, 1);
  if (FAILED_SINCE(prior)) {
    free(ls);
    *n = 0;
    return NULL;
  }
  *n = count;
  return ls;
}
char *cpdf_getPageLabelStringForPage(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("getPageLabelStringForPage");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
void *cpdf_compositionJSON(int filesize, int pdf, int *retlen) {
  CAMLparam0();
  CAMLlocal4(fn, filesize_v, bytestream, pdf_v);
  fn = *caml_named_value("compositionJSON");
  pdf_v = Val_int(pdf);
  filesize_v = Val_int(filesize);
  bytestream = caml_callback2(fn, filesize_v, pdf_v);
  updateLastError();
  char *memory = NULL;
  int size = Caml_ba_array_val(bytestream)->dim[0];
  memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "compositionJSON: failed");
  if (size > 0) {
    int x;
    char *indata = Caml_ba_data_val(bytestream);
    for (x = 0; x < size; x++) {
      memory[x] = indata[x];
    };
  }
  *retlen = size;
  CAMLreturnT(void *, memory);
}
void cpdf_setLanguage(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setLanguage");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
char *cpdf_getLanguage(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getLanguage");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
void cpdf_removeAllMetadata(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removeAllMetadata");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_addPageLabelsJSON(int pdf, void *data, int len) {
  CAMLparam0();
  CAMLlocal4(unit, bytestream, fn, valpdf);
  bytestream =
      bigarray_of_data(data, len);
  fn = *caml_named_value("addPageLabelsJSON");
  valpdf = Val_int(pdf);
  unit = caml_callback2(fn, valpdf, bytestream);
  updateLastError();
  CAMLreturn0;
}
void *cpdf_signatureInfoJSON(int pdf, int *retlen) {
  CAMLparam0();
  CAMLlocal3(fn, bytestream, pdf_v);
  fn = *caml_named_value("signatureInfoJSON");
  pdf_v = Val_int(pdf);
  bytestream = caml_callback(fn, pdf_v);
  updateLastError();
  char *memory = NULL;
  int size = Caml_ba_array_val(bytestream)->dim[0];
  memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "signatureInfoJSON: failed");
  if (size > 0) {
    int x;
    char *indata = Caml_ba_data_val(bytestream);
    for (x = 0; x < size; x++) {
      memory[x] = indata[x];
    };
  }
  *retlen = size;
  CAMLreturnT(void *, memory);
}

/* CHAPTER 12. File Attachments */

void cpdf_attachFile(char *a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("attachFile");
  args[0] = caml_copy_string(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_attachFileToPage(char *a0, int a1, int a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("attachFileToPage");
  args[0] = caml_copy_string(a0);
  args[1] = Val_int(a1);
  args[2] = Val_int(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_attachFileFromMemory(void *data, int length, char *filename,
                               int pdf) {
  CAMLparam0();
  CAMLlocal5(unit_v, fn, filename_v, bytestream_v, pdf_v);
  fn = *caml_named_value("attachFileFromMemory");
  bytestream_v =
      bigarray_of_data(data, length);
  filename_v = caml_copy_string(filename);
  pdf_v = Val_int(pdf);
  unit_v = caml_callback3(fn, bytestream_v, filename_v, pdf_v);
  updateLastError();
  CAMLreturn0;
}

void cpdf_attachFileToPageFromMemory(void *data, int length, char *filename,
                                     int pdf, int page) {
  CAMLparam0();
  CAMLlocal3(unit_v, fn, filename_v);
  CAMLlocal3(bytestream_v, pdf_v, page_v);
  CAMLlocalN(args, 4);
  fn = *caml_named_value("attachFileToPageFromMemory");
  args[0] = bytestream_v =
      bigarray_of_data(data, length);
  args[1] = filename_v = caml_copy_string(filename);
  args[2] = Val_int(pdf);
  args[3] = Val_int(page);
  unit_v = caml_callbackN(fn, 4, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_removeAttachedFiles(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removeAttachedFiles");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
static void cpdf_startGetAttachments(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("startGetAttachments");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
static int cpdf_numberGetAttachments(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("numberGetAttachments");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static char *cpdf_getAttachmentName(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getAttachmentName");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static int cpdf_getAttachmentPage(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getAttachmentPage");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static void *cpdf_getAttachmentData(int pdf, int *retlen) {
  CAMLparam0();
  CAMLlocal3(fn, bytestream, pdf_v);
  fn = *caml_named_value("getAttachmentData");
  pdf_v = Val_int(pdf);
  bytestream = caml_callback(fn, pdf_v);
  updateLastError();
  char *memory = NULL;
  int size = Caml_ba_array_val(bytestream)->dim[0];
  memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "getAttachmentData: failed");
  if (size > 0) {
    int x;
    char *indata = Caml_ba_data_val(bytestream);
    for (x = 0; x < size; x++) {
      memory[x] = indata[x];
    };
  }
  *retlen = size;
  CAMLreturnT(void *, memory);
}
static char *cpdf_getAttachmentDescription(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getAttachmentDescription");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static char *cpdf_getAttachmentRelationship(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getAttachmentRelationship");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static void cpdf_endGetAttachments(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("endGetAttachments");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}

struct cpdf_attachment *cpdf_getAttachments(int pdf, int *n) {
  int prior = cpdf_lastError;
  cpdf_startGetAttachments(pdf);
  int count = cpdf_numberGetAttachments();
  struct cpdf_attachment *as = calloc(count > 0 ? count : 1, sizeof(*as));
  for (int i = 0; i < count; i++) {
    as[i].name = copy_string(cpdf_getAttachmentName(i));
    as[i].page = cpdf_getAttachmentPage(i);
    as[i].description = copy_string(cpdf_getAttachmentDescription(i));
    as[i].relationship = copy_string(cpdf_getAttachmentRelationship(i));
    as[i].data = cpdf_getAttachmentData(i, &as[i].length);
  }
  cpdf_endGetAttachments();
  const struct packfield f[] = {
      {offsetof(struct cpdf_attachment, name), -1},
      {offsetof(struct cpdf_attachment, description), -1},
      {offsetof(struct cpdf_attachment, relationship), -1},
      {offsetof(struct cpdf_attachment, data),
       offsetof(struct cpdf_attachment, length)}};
  as = pack(as, count, sizeof(*as), f, 4);
  if (FAILED_SINCE(prior)) {
    free(as);
    *n = 0;
    return NULL;
  }
  *n = count;
  return as;
}

void cpdf_attachFileExtended(char *filename, int pdf, int pagenumber,
                             char *relationship, char *description) {
  CAMLparam0();
  CAMLlocal2(fn, unit);
  CAMLlocalN(args, 5);
  args[0] = caml_copy_string(filename);
  args[1] = Val_int(pdf);
  args[2] = Val_int(pagenumber);
  args[3] = caml_copy_string(relationship);
  args[4] = caml_copy_string(description);
  fn = *caml_named_value("attachFileExtended");
  unit = caml_callbackN(fn, 5, args);
  updateLastError();
  CAMLreturn0;
}

void *cpdf_attachmentsJSON(int filesize, int pdf, int *retlen) {
  CAMLparam0();
  CAMLlocal4(fn, filesize_v, bytestream, pdf_v);
  fn = *caml_named_value("attachmentsJSON");
  pdf_v = Val_int(pdf);
  filesize_v = Val_int(filesize);
  bytestream = caml_callback2(fn, filesize_v, pdf_v);
  updateLastError();
  char *memory = NULL;
  int size = Caml_ba_array_val(bytestream)->dim[0];
  memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "attachmentsJSON: failed");
  if (size > 0) {
    int x;
    char *indata = Caml_ba_data_val(bytestream);
    for (x = 0; x < size; x++) {
      memory[x] = indata[x];
    };
  }
  *retlen = size;
  CAMLreturnT(void *, memory);
}
void cpdf_addAttachmentsJSON(int pdf, void *data, int len) {
  CAMLparam0();
  CAMLlocal4(unit, bytestream, fn, valpdf);
  bytestream =
      bigarray_of_data(data, len);
  fn = *caml_named_value("addAttachmentsJSON");
  valpdf = Val_int(pdf);
  unit = caml_callback2(fn, valpdf, bytestream);
  updateLastError();
  CAMLreturn0;
}

/* CHAPTER 13. Images */

static int cpdf_startGetImages(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("startGetImages");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static int cpdf_getImageObjNum(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getImageObjNum");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static char *cpdf_getImagePages(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getImagePages");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static char *cpdf_getImageName(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getImageName");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static int cpdf_getImageWidth(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getImageWidth");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static int cpdf_getImageHeight(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getImageHeight");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static int cpdf_getImageSize(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getImageSize");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static int cpdf_getImageBPC(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getImageBPC");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static char *cpdf_getImageColSpace(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getImageColSpace");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static char *cpdf_getImageFilter(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getImageFilter");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static void cpdf_endGetImages(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("endGetImages");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}

struct cpdf_image *cpdf_getImages(int pdf, int inline_images, int *n) {
  int prior = cpdf_lastError;
  int count = cpdf_startGetImages(pdf, inline_images);
  struct cpdf_image *is = calloc(count > 0 ? count : 1, sizeof(*is));
  for (int i = 0; i < count; i++) {
    is[i].objnum = cpdf_getImageObjNum(i);
    is[i].pages = copy_string(cpdf_getImagePages(i));
    is[i].name = copy_string(cpdf_getImageName(i));
    is[i].width = cpdf_getImageWidth(i);
    is[i].height = cpdf_getImageHeight(i);
    is[i].size = cpdf_getImageSize(i);
    is[i].bpc = cpdf_getImageBPC(i);
    is[i].colspace = copy_string(cpdf_getImageColSpace(i));
    is[i].filter = copy_string(cpdf_getImageFilter(i));
  }
  cpdf_endGetImages();
  const struct packfield f[] = {{offsetof(struct cpdf_image, pages), -1},
                                {offsetof(struct cpdf_image, name), -1},
                                {offsetof(struct cpdf_image, colspace), -1},
                                {offsetof(struct cpdf_image, filter), -1}};
  is = pack(is, count, sizeof(*is), f, 4);
  if (FAILED_SINCE(prior)) {
    free(is);
    *n = 0;
    return NULL;
  }
  *n = count;
  return is;
}

static int cpdf_startGetImageResolution(int a0, double a1, int a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("startGetImageResolution");
  args[0] = Val_int(a0);
  args[1] = caml_copy_double(a1);
  args[2] = Val_int(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static int cpdf_getImageResolutionPageNumber(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getImageResolutionPageNumber");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static char *cpdf_getImageResolutionImageName(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getImageResolutionImageName");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static int cpdf_getImageResolutionXPixels(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getImageResolutionXPixels");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static int cpdf_getImageResolutionYPixels(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getImageResolutionYPixels");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static double cpdf_getImageResolutionXRes(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getImageResolutionXRes");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(double, Double_val(result_v));
}
static double cpdf_getImageResolutionYRes(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getImageResolutionYRes");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(double, Double_val(result_v));
}
static int cpdf_getImageResolutionObjNum(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getImageResolutionObjNum");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static void cpdf_endGetImageResolution(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("endGetImageResolution");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}

struct cpdf_imageResolution *cpdf_getImageResolution(int pdf, double min_res,
                                                     int inline_images,
                                                     int *n) {
  int prior = cpdf_lastError;
  int count = cpdf_startGetImageResolution(pdf, min_res, inline_images);
  struct cpdf_imageResolution *rs = calloc(count > 0 ? count : 1, sizeof(*rs));
  for (int i = 0; i < count; i++) {
    rs[i].page = cpdf_getImageResolutionPageNumber(i);
    rs[i].name = copy_string(cpdf_getImageResolutionImageName(i));
    rs[i].xpixels = cpdf_getImageResolutionXPixels(i);
    rs[i].ypixels = cpdf_getImageResolutionYPixels(i);
    rs[i].xres = cpdf_getImageResolutionXRes(i);
    rs[i].yres = cpdf_getImageResolutionYRes(i);
    rs[i].objnum = cpdf_getImageResolutionObjNum(i);
  }
  cpdf_endGetImageResolution();
  const struct packfield f[] = {
      {offsetof(struct cpdf_imageResolution, name), -1}};
  rs = pack(rs, count, sizeof(*rs), f, 1);
  if (FAILED_SINCE(prior)) {
    free(rs);
    *n = 0;
    return NULL;
  }
  *n = count;
  return rs;
}
void *cpdf_imageResolutionJSON(int pdf, int *retlen, double res,
                               int inline_images) {
  CAMLparam0();
  CAMLlocal3(fn, res_v, bytestream);
  fn = *caml_named_value("imageResolutionJSON");
  res_v = caml_copy_double(res);
  bytestream = caml_callback3(fn, Val_int(pdf), res_v, Val_bool(inline_images));
  updateLastError();
  CAMLreturnT(void *,
              copy_bytestream(bytestream, retlen, "imageResolutionJSON"));
}
void *cpdf_imagesJSON(int filesize, int pdf, int *retlen) {
  CAMLparam0();
  CAMLlocal4(fn, filesize_v, bytestream, pdf_v);
  fn = *caml_named_value("imagesJSON");
  pdf_v = Val_int(pdf);
  filesize_v = Val_int(filesize);
  bytestream = caml_callback2(fn, filesize_v, pdf_v);
  updateLastError();
  char *memory = NULL;
  int size = Caml_ba_array_val(bytestream)->dim[0];
  memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "imagesJSON: failed");
  if (size > 0) {
    int x;
    char *indata = Caml_ba_data_val(bytestream);
    for (x = 0; x < size; x++) {
      memory[x] = indata[x];
    };
  }
  *retlen = size;
  CAMLreturnT(void *, memory);
}
void cpdf_extractImages(int pdf, char *range, char *spec, int merge_masks,
                        int inline_images) {
  CAMLparam0();
  CAMLlocal2(fn, unit);
  CAMLlocalN(args, 5);
  args[0] = Val_int(pdf);
  args[1] = caml_copy_string(range);
  args[2] = caml_copy_string(spec);
  args[3] = Val_bool(merge_masks);
  args[4] = Val_bool(inline_images);
  fn = *caml_named_value("extractImages");
  unit = caml_callbackN(fn, 5, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_extractSingleImage(int pdf, int objnum, char *filename,
                             int merge_masks) {
  CAMLparam0();
  CAMLlocal2(fn, unit);
  CAMLlocalN(args, 4);
  args[0] = Val_int(pdf);
  args[1] = Val_int(objnum);
  args[2] = caml_copy_string(filename);
  args[3] = Val_bool(merge_masks);
  fn = *caml_named_value("extractSingleImage");
  unit = caml_callbackN(fn, 4, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_processImages(int pdf, char *range, double jpeg_quality,
                        double jpeg_quality_lossless,
                        double jpeg2000_quality_lossless,
                        char *onebppmethod, double dpi_threshold,
                        double resample_factor, double jpeg_to_jpeg_scale,
                        double jpeg_to_jpeg_dpi, int force) {
  CAMLparam0();
  CAMLlocal2(fn, unit);
  CAMLlocalN(args, 11);
  args[0] = Val_int(pdf);
  args[1] = caml_copy_string(range);
  args[2] = caml_copy_double(jpeg_quality);
  args[3] = caml_copy_double(jpeg_quality_lossless);
  args[4] = caml_copy_double(jpeg2000_quality_lossless);
  args[5] = caml_copy_string(onebppmethod);
  args[6] = caml_copy_double(dpi_threshold);
  args[7] = caml_copy_double(resample_factor);
  args[8] = caml_copy_double(jpeg_to_jpeg_scale);
  args[9] = caml_copy_double(jpeg_to_jpeg_dpi);
  args[10] = Val_bool(force);
  fn = *caml_named_value("processImages");
  unit = caml_callbackN(fn, 11, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_rasterize(int pdf, char *range, char *device, double resolution) {
  CAMLparam0();
  CAMLlocal2(fn, unit);
  CAMLlocalN(args, 4);
  args[0] = Val_int(pdf);
  args[1] = caml_copy_string(range);
  args[2] = caml_copy_string(device);
  args[3] = caml_copy_double(resolution);
  fn = *caml_named_value("rasterize");
  unit = caml_callbackN(fn, 4, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_outputImages(int pdf, char *range, char *spec, char *device,
                       double resolution) {
  CAMLparam0();
  CAMLlocal2(fn, unit);
  CAMLlocalN(args, 5);
  args[0] = Val_int(pdf);
  args[1] = caml_copy_string(range);
  args[2] = caml_copy_string(spec);
  args[3] = caml_copy_string(device);
  args[4] = caml_copy_double(resolution);
  fn = *caml_named_value("outputImages");
  unit = caml_callbackN(fn, 5, args);
  updateLastError();
  CAMLreturn0;
}

/* CHAPTER 14. Fonts */

static void cpdf_startGetFontInfo(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("startGetFontInfo");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
static int cpdf_numberFonts(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("numberFonts");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static int cpdf_getFontPage(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getFontPage");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static char *cpdf_getFontName(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getFontName");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static char *cpdf_getFontType(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getFontType");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static char *cpdf_getFontEncoding(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getFontEncoding");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static void cpdf_endGetFontInfo(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("endGetFontInfo");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}

struct cpdf_font *cpdf_getFonts(int pdf, int *n) {
  int prior = cpdf_lastError;
  cpdf_startGetFontInfo(pdf);
  int count = cpdf_numberFonts();
  struct cpdf_font *fs = calloc(count > 0 ? count : 1, sizeof(*fs));
  for (int i = 0; i < count; i++) {
    fs[i].page = cpdf_getFontPage(i);
    fs[i].name = copy_string(cpdf_getFontName(i));
    fs[i].type = copy_string(cpdf_getFontType(i));
    fs[i].encoding = copy_string(cpdf_getFontEncoding(i));
  }
  cpdf_endGetFontInfo();
  const struct packfield f[] = {{offsetof(struct cpdf_font, name), -1},
                                {offsetof(struct cpdf_font, type), -1},
                                {offsetof(struct cpdf_font, encoding), -1}};
  fs = pack(fs, count, sizeof(*fs), f, 3);
  if (FAILED_SINCE(prior)) {
    free(fs);
    *n = 0;
    return NULL;
  }
  *n = count;
  return fs;
}
void *cpdf_fontsJSON(int pdf, int *retlen) {
  CAMLparam0();
  CAMLlocal3(fn, bytestream, pdf_v);
  fn = *caml_named_value("fontsJSON");
  pdf_v = Val_int(pdf);
  bytestream = caml_callback(fn, pdf_v);
  updateLastError();
  char *memory = NULL;
  int size = Caml_ba_array_val(bytestream)->dim[0];
  memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "fontsJSON: failed");
  if (size > 0) {
    int x;
    char *indata = Caml_ba_data_val(bytestream);
    for (x = 0; x < size; x++) {
      memory[x] = indata[x];
    };
  }
  *retlen = size;
  CAMLreturnT(void *, memory);
}
void cpdf_removeFonts(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removeFonts");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_copyFont(int a0, int a1, char *a2, int a3, char *a4) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 5);
  fn_v = *caml_named_value("copyFont");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  args[2] = caml_copy_string(a2);
  args[3] = Val_int(a3);
  args[4] = caml_copy_string(a4);
  result_v = caml_callbackN(fn_v, 5, args);
  updateLastError();
  CAMLreturn0;
}

static int cpdf_startGetMissingFonts(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("startGetMissingFonts");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static int cpdf_getMissingFontPage(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getMissingFontPage");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static char *cpdf_getMissingFontName(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getMissingFontName");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static char *cpdf_getMissingFontType(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getMissingFontType");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static char *cpdf_getMissingFontBaseFont(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getMissingFontBaseFont");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static char *cpdf_getMissingFontEncoding(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getMissingFontEncoding");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static void cpdf_endGetMissingFonts(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("endGetMissingFonts");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}

struct cpdf_missingFont *cpdf_getMissingFonts(int pdf, char *range, int *n) {
  int prior = cpdf_lastError;
  int count = cpdf_startGetMissingFonts(pdf, range);
  struct cpdf_missingFont *fs = calloc(count > 0 ? count : 1, sizeof(*fs));
  for (int i = 0; i < count; i++) {
    fs[i].page = cpdf_getMissingFontPage(i);
    fs[i].name = copy_string(cpdf_getMissingFontName(i));
    fs[i].type = copy_string(cpdf_getMissingFontType(i));
    fs[i].basefont = copy_string(cpdf_getMissingFontBaseFont(i));
    fs[i].encoding = copy_string(cpdf_getMissingFontEncoding(i));
  }
  cpdf_endGetMissingFonts();
  const struct packfield f[] = {
      {offsetof(struct cpdf_missingFont, name), -1},
      {offsetof(struct cpdf_missingFont, type), -1},
      {offsetof(struct cpdf_missingFont, basefont), -1},
      {offsetof(struct cpdf_missingFont, encoding), -1}};
  fs = pack(fs, count, sizeof(*fs), f, 4);
  if (FAILED_SINCE(prior)) {
    free(fs);
    *n = 0;
    return NULL;
  }
  *n = count;
  return fs;
}

void cpdf_embedMissingFonts(char *a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("embedMissingFonts");
  args[0] = caml_copy_string(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}

void *cpdf_extractFontFile(int pdf, int pagenumber, char *fontname,
                           int *retlen) {
  CAMLparam0();
  CAMLlocal2(fn, bytestream);
  fn = *caml_named_value("extractFontFile");
  bytestream = caml_callback3(fn, Val_int(pdf), Val_int(pagenumber),
                              caml_copy_string(fontname));
  updateLastError();
  int size = Caml_ba_array_val(bytestream)->dim[0];
  char *memory = malloc(size > 0 ? size : 1);
  if (memory != NULL && size > 0)
    memcpy(memory, Caml_ba_data_val(bytestream), size);
  *retlen = size;
  CAMLreturnT(void *, memory);
}

static int cpdf_startGetFontTable(int a0, int a1, char *a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("startGetFontTable");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  args[2] = caml_copy_string(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static int cpdf_getFontTableCode(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getFontTableCode");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static char *cpdf_getFontTableUnicode(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getFontTableUnicode");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static char *cpdf_getFontTableUTF8(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getFontTableUTF8");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static char *cpdf_getFontTableUnicodeName(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getFontTableUnicodeName");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static char *cpdf_getFontTableGlyphName(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getFontTableGlyphName");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static void cpdf_endGetFontTable(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("endGetFontTable");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}

struct cpdf_fontTableEntry *cpdf_getFontTable(int pdf, int pagenumber,
                                              char *fontname, int *n) {
  int prior = cpdf_lastError;
  int count = cpdf_startGetFontTable(pdf, pagenumber, fontname);
  struct cpdf_fontTableEntry *es = calloc(count > 0 ? count : 1, sizeof(*es));
  for (int i = 0; i < count; i++) {
    es[i].code = cpdf_getFontTableCode(i);
    es[i].unicode = copy_string(cpdf_getFontTableUnicode(i));
    es[i].utf8 = copy_string(cpdf_getFontTableUTF8(i));
    es[i].unicodename = copy_string(cpdf_getFontTableUnicodeName(i));
    es[i].glyphname = copy_string(cpdf_getFontTableGlyphName(i));
  }
  cpdf_endGetFontTable();
  const struct packfield f[] = {
      {offsetof(struct cpdf_fontTableEntry, unicode), -1},
      {offsetof(struct cpdf_fontTableEntry, utf8), -1},
      {offsetof(struct cpdf_fontTableEntry, unicodename), -1},
      {offsetof(struct cpdf_fontTableEntry, glyphname), -1}};
  es = pack(es, count, sizeof(*es), f, 4);
  if (FAILED_SINCE(prior)) {
    free(es);
    *n = 0;
    return NULL;
  }
  *n = count;
  return es;
}

/* CHAPTER 15. PDF and JSON */

void cpdf_JSONUTF8(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("JSONUTF8");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setProcessStructTrees(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("setProcessStructTrees");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_outputJSON(char *filename, int parse_content, int no_stream_data,
                     int decompress_streams, int pdf) {
  CAMLparam0();
  CAMLlocal2(fn, out);
  CAMLlocalN(args, 5);
  args[0] = caml_copy_string(filename);
  args[1] = Val_int(parse_content);
  args[2] = Val_int(no_stream_data);
  args[3] = Val_int(decompress_streams);
  args[4] = Val_int(pdf);
  fn = *caml_named_value("outputJSON");
  out = caml_callbackN(fn, 5, args);
  CAMLreturn0;
}

void *cpdf_outputJSONMemory(int pdf, int parse_content, int no_stream_data,
                            int decompress_streams, int *retlen) {
  CAMLparam0();
  CAMLlocal2(fn, bytestream);
  CAMLlocalN(args, 4);
  args[0] = Val_int(parse_content);
  args[1] = Val_int(no_stream_data);
  args[2] = Val_int(decompress_streams);
  args[3] = Val_int(pdf);
  fn = *caml_named_value("outputJSONMemory");
  bytestream = caml_callbackN(fn, 4, args);
  updateLastError();
  char *memory = NULL;
  int size = Caml_ba_array_val(bytestream)->dim[0];
  memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "outputJSONMemory: failed");
  if (size > 0) {
    int x;
    char *indata = Caml_ba_data_val(bytestream);
    for (x = 0; x < size; x++) {
      memory[x] = indata[x];
    };
  }
  *retlen = size;
  CAMLreturnT(void *, memory);
}

int cpdf_fromJSON(char *a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("fromJSON");
  args[0] = caml_copy_string(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}

int cpdf_fromJSONMemory(void *data, int len) {
  CAMLparam0();
  CAMLlocal3(pdf_v, bytestream, fn);
  bytestream =
      bigarray_of_data(data, len);
  fn = *caml_named_value("fromJSONMemory");
  pdf_v = caml_callback(fn, bytestream);
  updateLastError();
  CAMLreturnT(int, Int_val(pdf_v));
}

void *cpdf_pageContentJSON(int pdf, char *str, int *retlen) {
  CAMLparam0();
  CAMLlocal4(fn, bytestream, pdf_v, str_v);
  fn = *caml_named_value("pageContentJSON");
  pdf_v = Val_int(pdf);
  str_v = caml_copy_string(str);
  bytestream = caml_callback2(fn, pdf_v, str_v);
  updateLastError();
  char *memory = NULL;
  int size = Caml_ba_array_val(bytestream)->dim[0];
  memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "pageContentJSON: failed");
  if (size > 0) {
    int x;
    char *indata = Caml_ba_data_val(bytestream);
    for (x = 0; x < size; x++) {
      memory[x] = indata[x];
    };
  }
  *retlen = size;
  CAMLreturnT(void *, memory);
}

/* CHAPTER 16. Optional Content Groups */

static int cpdf_startGetOCGList(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("startGetOCGList");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static char *cpdf_OCGListEntry(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("OCGListEntry");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static void cpdf_endGetOCGList(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("endGetOCGList");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}

char **cpdf_getOCGList(int pdf, int *n) {
  int prior = cpdf_lastError;
  int count = cpdf_startGetOCGList(pdf);
  char **ss = calloc(count > 0 ? count : 1, sizeof(char *));
  for (int i = 0; i < count; i++) ss[i] = copy_string(cpdf_OCGListEntry(i));
  cpdf_endGetOCGList();
  ss = pack_strings(ss, count);
  if (FAILED_SINCE(prior)) {
    free(ss);
    *n = 0;
    return NULL;
  }
  *n = count;
  return ss;
}
int cpdf_OCGCoalesce(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("OCGCoalesce");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
void cpdf_OCGRename(int a0, char *a1, char *a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("OCGRename");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_string(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_OCGOrderAll(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("OCGOrderAll");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_OCGRemove(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("OCGRemove");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_OCGReplace(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("OCGReplace");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}


/* CHAPTER 17. Creating New PDFs */

int cpdf_blankDocument(double a0, double a1, int a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("blankDocument");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  args[2] = Val_int(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
int cpdf_blankDocumentPaper(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("blankDocumentPaper");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
int cpdf_textToPDF(double w, double h, char *font, double fontsize, double r,
                   double g, double b, double margin, char *filename) {
  CAMLparam0();
  CAMLlocal2(fn, pdf_v);
  CAMLlocalN(args, 9);
  args[0] = caml_copy_double(w);
  args[1] = caml_copy_double(h);
  args[2] = caml_copy_string(font);
  args[3] = caml_copy_double(fontsize);
  args[4] = caml_copy_double(r);
  args[5] = caml_copy_double(g);
  args[6] = caml_copy_double(b);
  args[7] = caml_copy_double(margin);
  args[8] = caml_copy_string(filename);
  fn = *caml_named_value("textToPDF");
  pdf_v = caml_callbackN(fn, 9, args);
  updateLastError();
  CAMLreturnT(int, Int_val(pdf_v));
}

int cpdf_textToPDFPaper(int papersize, char *font, double fontsize, double r,
                        double g, double b, double margin, char *filename) {
  CAMLparam0();
  CAMLlocal2(fn, pdf_v);
  CAMLlocalN(args, 8);
  args[0] = Val_int(papersize);
  args[1] = caml_copy_string(font);
  args[2] = caml_copy_double(fontsize);
  args[3] = caml_copy_double(r);
  args[4] = caml_copy_double(g);
  args[5] = caml_copy_double(b);
  args[6] = caml_copy_double(margin);
  args[7] = caml_copy_string(filename);
  fn = *caml_named_value("textToPDFPaper");
  pdf_v = caml_callbackN(fn, 8, args);
  updateLastError();
  CAMLreturnT(int, Int_val(pdf_v));
}
int cpdf_fromPNG(char *a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("fromPNG");
  args[0] = caml_copy_string(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
int cpdf_fromJPEG(char *a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("fromJPEG");
  args[0] = caml_copy_string(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}

int cpdf_textToPDFMemory(double w, double h, char *font, double fontsize,
                         double r, double g, double b, double margin,
                         void *data, int len) {
  CAMLparam0();
  CAMLlocal2(fn, pdf_v);
  CAMLlocalN(args, 9);
  args[0] = caml_copy_double(w);
  args[1] = caml_copy_double(h);
  args[2] = caml_copy_string(font);
  args[3] = caml_copy_double(fontsize);
  args[4] = caml_copy_double(r);
  args[5] = caml_copy_double(g);
  args[6] = caml_copy_double(b);
  args[7] = caml_copy_double(margin);
  args[8] = bigarray_of_data(data, len);
  fn = *caml_named_value("textToPDFMemory");
  pdf_v = caml_callbackN(fn, 9, args);
  updateLastError();
  CAMLreturnT(int, Int_val(pdf_v));
}

int cpdf_textToPDFPaperMemory(int papersize, char *font, double fontsize,
                              double r, double g, double b, double margin,
                              void *data, int len) {
  CAMLparam0();
  CAMLlocal2(fn, pdf_v);
  CAMLlocalN(args, 8);
  args[0] = Val_int(papersize);
  args[1] = caml_copy_string(font);
  args[2] = caml_copy_double(fontsize);
  args[3] = caml_copy_double(r);
  args[4] = caml_copy_double(g);
  args[5] = caml_copy_double(b);
  args[6] = caml_copy_double(margin);
  args[7] = bigarray_of_data(data, len);
  fn = *caml_named_value("textToPDFPaperMemory");
  pdf_v = caml_callbackN(fn, 8, args);
  updateLastError();
  CAMLreturnT(int, Int_val(pdf_v));
}

int cpdf_fromPNGMemory(void *data, int len) {
  CAMLparam0();
  CAMLlocal3(pdf_v, bytestream, fn);
  bytestream =
      bigarray_of_data(data, len);
  fn = *caml_named_value("fromPNGMemory");
  pdf_v = caml_callback(fn, bytestream);
  updateLastError();
  CAMLreturnT(int, Int_val(pdf_v));
}

int cpdf_fromJPEGMemory(void *data, int len) {
  CAMLparam0();
  CAMLlocal3(pdf_v, bytestream, fn);
  bytestream =
      bigarray_of_data(data, len);
  fn = *caml_named_value("fromJPEGMemory");
  pdf_v = caml_callback(fn, bytestream);
  updateLastError();
  CAMLreturnT(int, Int_val(pdf_v));
}

int cpdf_blankDocumentPDFUA(int subformat, char *title, int papersize,
                            int pages) {
  CAMLparam0();
  CAMLlocal2(fn, pdf_v);
  CAMLlocalN(args, 4);
  args[0] = Val_int(subformat);
  args[1] = caml_copy_string(title);
  args[2] = Val_int(papersize);
  args[3] = Val_int(pages);
  fn = *caml_named_value("blankDocumentPDFUA");
  pdf_v = caml_callbackN(fn, 4, args);
  updateLastError();
  CAMLreturnT(int, Int_val(pdf_v));
}

static value string_array(char **strings, int n) {
  CAMLparam0();
  CAMLlocal2(arr, s);
  arr = caml_alloc(n, 0);
  for (int i = 0; i < n; i++) {
    s = caml_copy_string(strings == NULL ? "" : strings[i]);
    Store_field(arr, i, s);
  }
  CAMLreturn(arr);
}

void cpdf_portfolio(int pdf, char **filenames, char **relationships,
                    char **descriptions, int n) {
  CAMLparam0();
  CAMLlocal2(fn, unit);
  CAMLlocalN(args, 4);
  args[0] = Val_int(pdf);
  args[1] = string_array(filenames, n);
  args[2] = string_array(relationships, n);
  args[3] = string_array(descriptions, n);
  fn = *caml_named_value("portfolio");
  unit = caml_callbackN(fn, 4, args);
  updateLastError();
  CAMLreturn0;
}

/* CHAPTER 18. Drawing on PDFs */

void cpdf_drawBegin(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("drawBegin");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawEnd(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("drawEnd");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawEndExtended(int a0, char *a1, int a2, int a3, char *a4) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 5);
  fn_v = *caml_named_value("drawEndExtended");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = Val_int(a2);
  args[3] = Val_int(a3);
  args[4] = caml_copy_string(a4);
  result_v = caml_callbackN(fn_v, 5, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawRect(double a0, double a1, double a2, double a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("drawRect");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawTo(double a0, double a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("drawTo");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawLine(double a0, double a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("drawLine");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawBez(double a0, double a1, double a2, double a3, double a4, double a5) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 6);
  fn_v = *caml_named_value("drawBez");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  args[4] = caml_copy_double(a4);
  args[5] = caml_copy_double(a5);
  result_v = caml_callbackN(fn_v, 6, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawBez23(double a0, double a1, double a2, double a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("drawBez23");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawBez13(double a0, double a1, double a2, double a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("drawBez13");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawCircle(double a0, double a1, double a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("drawCircle");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  args[2] = caml_copy_double(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawStrokeColGrey(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawStrokeColGrey");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawStrokeColRGB(double a0, double a1, double a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("drawStrokeColRGB");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  args[2] = caml_copy_double(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawStrokeColCYMK(double a0, double a1, double a2, double a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("drawStrokeColCYMK");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawFillColGrey(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawFillColGrey");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawFillColRGB(double a0, double a1, double a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("drawFillColRGB");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  args[2] = caml_copy_double(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawFillColCYMK(double a0, double a1, double a2, double a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("drawFillColCYMK");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawStroke(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("drawStroke");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawFill(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("drawFill");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawFillEo(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("drawFillEo");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawStrokeFill(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("drawStrokeFill");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawStrokeFillEo(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("drawStrokeFillEo");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawClose(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("drawClose");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawClip(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("drawClip");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawClipEo(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("drawClipEo");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawThick(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawThick");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawCap(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawCap");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawJoin(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawJoin");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawMiter(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawMiter");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawDash(char *a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawDash");
  args[0] = caml_copy_string(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawPush(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("drawPush");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawPop(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("drawPop");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawMatrix(double a0, double a1, double a2, double a3, double a4, double a5) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 6);
  fn_v = *caml_named_value("drawMatrix");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  args[4] = caml_copy_double(a4);
  args[5] = caml_copy_double(a5);
  result_v = caml_callbackN(fn_v, 6, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawMTrans(double a0, double a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("drawMTrans");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawMRot(double a0, double a1, double a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("drawMRot");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  args[2] = caml_copy_double(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawMScale(double a0, double a1, double a2, double a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("drawMScale");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawMShearX(double a0, double a1, double a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("drawMShearX");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  args[2] = caml_copy_double(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawMShearY(double a0, double a1, double a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("drawMShearY");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  args[2] = caml_copy_double(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawXObjBBox(double a0, double a1, double a2, double a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("drawXObjBBox");
  args[0] = caml_copy_double(a0);
  args[1] = caml_copy_double(a1);
  args[2] = caml_copy_double(a2);
  args[3] = caml_copy_double(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawXObj(char *a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawXObj");
  args[0] = caml_copy_string(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawEndXObj(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("drawEndXObj");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawUse(char *a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawUse");
  args[0] = caml_copy_string(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawJPEG(char *a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("drawJPEG");
  args[0] = caml_copy_string(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawPNG(char *a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("drawPNG");
  args[0] = caml_copy_string(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}

int cpdf_drawJPEGMemory(char *name, void *data, int len) {
  CAMLparam0();
  CAMLlocal4(pdf_v, name_v, bytestream, fn);
  name_v = caml_copy_string(name);
  bytestream =
      bigarray_of_data(data, len);
  fn = *caml_named_value("drawJPEGMemory");
  pdf_v = caml_callback2(fn, name_v, bytestream);
  updateLastError();
  CAMLreturnT(int, Int_val(pdf_v));
}

int cpdf_drawPNGMemory(char *name, void *data, int len) {
  CAMLparam0();
  CAMLlocal4(pdf_v, name_v, bytestream, fn);
  name_v = caml_copy_string(name);
  bytestream =
      bigarray_of_data(data, len);
  fn = *caml_named_value("drawPNGMemory");
  pdf_v = caml_callback2(fn, name_v, bytestream);
  updateLastError();
  CAMLreturnT(int, Int_val(pdf_v));
}

void cpdf_drawImage(char *a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawImage");
  args[0] = caml_copy_string(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawFillOpacity(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawFillOpacity");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawStrokeOpacity(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawStrokeOpacity");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawBT(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("drawBT");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawET(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("drawET");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
void cpdf_loadFont(char *a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("loadFont");
  args[0] = caml_copy_string(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawFont(char *a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawFont");
  args[0] = caml_copy_string(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawFontSize(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawFontSize");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawText(char *a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawText");
  args[0] = caml_copy_string(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawSText(char *a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawSText");
  args[0] = caml_copy_string(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawLeading(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawLeading");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawCharSpace(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawCharSpace");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawWordSpace(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawWordSpace");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawTextScale(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawTextScale");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawRenderMode(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawRenderMode");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawRise(double a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("drawRise");
  args[0] = caml_copy_double(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawNL(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("drawNL");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}
void cpdf_drawNewPage(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("drawNewPage");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}

/* CHAPTER 19. Miscellaneous */

void cpdf_draft(int a0, char *a1, int a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("draft");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = Val_int(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeAllText(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("removeAllText");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_blackText(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("blackText");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_blackLines(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("blackLines");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_blackFills(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("blackFills");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_revealText(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("revealText");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}

static int cpdf_startGetSpotColours(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("startGetSpotColours");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
static char *cpdf_getSpotColour(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("getSpotColour");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(char *, (char *)String_val(result_v));
}
static void cpdf_endGetSpotColours(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("endGetSpotColours");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}

char **cpdf_getSpotColours(int pdf, int *n) {
  int prior = cpdf_lastError;
  int count = cpdf_startGetSpotColours(pdf);
  char **ss = calloc(count > 0 ? count : 1, sizeof(char *));
  for (int i = 0; i < count; i++) ss[i] = copy_string(cpdf_getSpotColour(i));
  cpdf_endGetSpotColours();
  ss = pack_strings(ss, count);
  if (FAILED_SINCE(prior)) {
    free(ss);
    *n = 0;
    return NULL;
  }
  *n = count;
  return ss;
}
void cpdf_thinLines(int a0, char *a1, double a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("thinLines");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_double(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_copyId(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("copyId");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeId(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removeId");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setVersion(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("setVersion");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_setFullVersion(int a0, int a1, int a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("setFullVersion");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  args[2] = Val_int(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeDictEntry(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("removeDictEntry");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeDictEntrySearch(int a0, char *a1, char *a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("removeDictEntrySearch");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_string(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_replaceDictEntry(int a0, char *a1, char *a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("replaceDictEntry");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_string(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_replaceDictEntrySearch(int a0, char *a1, char *a2, char *a3) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 4);
  fn_v = *caml_named_value("replaceDictEntrySearch");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_string(a2);
  args[3] = caml_copy_string(a3);
  result_v = caml_callbackN(fn_v, 4, args);
  updateLastError();
  CAMLreturn0;
}

void *cpdf_getDictEntries(int pdf, char *key, int *retlen) {
  CAMLparam0();
  CAMLlocal4(fn, bytestream, pdf_v, key_v);
  fn = *caml_named_value("getDictEntries");
  pdf_v = Val_int(pdf);
  key_v = caml_copy_string(key);
  bytestream = caml_callback2(fn, pdf_v, key_v);
  updateLastError();
  char *memory = NULL;
  int size = Caml_ba_array_val(bytestream)->dim[0];
  memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "getDictEntries: failed");
  if (size > 0) {
    int x;
    char *indata = Caml_ba_data_val(bytestream);
    for (x = 0; x < size; x++) {
      memory[x] = indata[x];
    };
  }
  *retlen = size;
  CAMLreturnT(void *, memory);
}

void cpdf_removeClipping(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("removeClipping");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeJavaScript(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removeJavaScript");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
int cpdf_containsJavaScript(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("containsJavaScript");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturnT(int, Int_val(result_v));
}
void cpdf_removeArticleThreads(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removeArticleThreads");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removePagePiece(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removePagePiece");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeSearchIndex(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removeSearchIndex");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeOutputIntents(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removeOutputIntents");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeWebCapture(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removeWebCapture");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeProcsets(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removeProcsets");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeAcroForm(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removeAcroForm");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeThumbnails(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removeThumbnails");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removePageComments(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removePageComments");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_sanitize(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("sanitize");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeMarkedContent(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("removeMarkedContent");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void *cpdf_getObjJSON(int pdf, char *str, int *retlen) {
  CAMLparam0();
  CAMLlocal4(fn, bytestream, pdf_v, str_v);
  fn = *caml_named_value("getObjJSON");
  pdf_v = Val_int(pdf);
  str_v = caml_copy_string(str);
  bytestream = caml_callback2(fn, pdf_v, str_v);
  updateLastError();
  char *memory = NULL;
  int size = Caml_ba_array_val(bytestream)->dim[0];
  memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "getObjJSON: failed");
  if (size > 0) {
    int x;
    char *indata = Caml_ba_data_val(bytestream);
    for (x = 0; x < size; x++) {
      memory[x] = indata[x];
    };
  }
  *retlen = size;
  CAMLreturnT(void *, memory);
}
void cpdf_replaceObj(int a0, char *a1, char *a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("replaceObj");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_string(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeObj(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("removeObj");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_replaceStream(int a0, char *a1, char *a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("replaceStream");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_string(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}

void *cpdf_extractStream(int pdf, char *objspec, int decompress, int *retlen) {
  CAMLparam0();
  CAMLlocal5(fn, bytestream, pdf_v, objspec_v, decompress_v);
  fn = *caml_named_value("extractStream");
  pdf_v = Val_int(pdf);
  objspec_v = caml_copy_string(objspec);
  decompress_v = Val_bool(decompress);
  bytestream = caml_callback3(fn, pdf_v, objspec_v, decompress_v);
  updateLastError();
  char *memory = NULL;
  int size = Caml_ba_array_val(bytestream)->dim[0];
  memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "extractStream: failed");
  if (size > 0) {
    int x;
    char *indata = Caml_ba_data_val(bytestream);
    for (x = 0; x < size; x++) {
      memory[x] = indata[x];
    };
  }
  *retlen = size;
  CAMLreturnT(void *, memory);
}

/* CHAPTER 20. Accessibility (PDF/UA) */

void *cpdf_verifyJSON(int pdf, char *str, int *retlen) {
  CAMLparam0();
  CAMLlocal4(fn, bytestream, pdf_v, str_v);
  fn = *caml_named_value("verifyJSON");
  pdf_v = Val_int(pdf);
  str_v = caml_copy_string(str);
  bytestream = caml_callback2(fn, pdf_v, str_v);
  updateLastError();
  char *memory = NULL;
  int size = Caml_ba_array_val(bytestream)->dim[0];
  memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "verifyJSON: failed");
  if (size > 0) {
    int x;
    char *indata = Caml_ba_data_val(bytestream);
    for (x = 0; x < size; x++) {
      memory[x] = indata[x];
    };
  }
  *retlen = size;
  CAMLreturnT(void *, memory);
}
void cpdf_markAs(int a0, int a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("markAs");
  args[0] = Val_int(a0);
  args[1] = Val_int(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeMark(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removeMark");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void *cpdf_extractStructTree(int pdf, int *retlen) {
  CAMLparam0();
  CAMLlocal3(fn, bytestream, pdf_v);
  fn = *caml_named_value("extractStructTree");
  pdf_v = Val_int(pdf);
  bytestream = caml_callback(fn, pdf_v);
  updateLastError();
  char *memory = NULL;
  int size = Caml_ba_array_val(bytestream)->dim[0];
  memory = calloc(size, sizeof(char));
  if (memory == NULL && size > 0) fprintf(stderr, "extractStructTree: failed");
  if (size > 0) {
    int x;
    char *indata = Caml_ba_data_val(bytestream);
    for (x = 0; x < size; x++) {
      memory[x] = indata[x];
    };
  }
  *retlen = size;
  CAMLreturnT(void *, memory);
}
void cpdf_replaceStructTree(int pdf, void *data, int len) {
  CAMLparam0();
  CAMLlocal4(unit, bytestream, fn, valpdf);
  bytestream =
      bigarray_of_data(data, len);
  fn = *caml_named_value("replaceStructTree");
  valpdf = Val_int(pdf);
  unit = caml_callback2(fn, valpdf, bytestream);
  updateLastError();
  CAMLreturn0;
}
void cpdf_removeStructTree(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("removeStructTree");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_markAsArtifact(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("markAsArtifact");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}

/* CHAPTER 21. Redaction */

void cpdf_redactReset(void) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  fn_v = *caml_named_value("redactReset");
  result_v = caml_callback(fn_v, Val_unit);
  updateLastError();
  CAMLreturn0;
}

void cpdf_redactSetSpecs(char *text, char *images, char *inline_images,
                         char *vectors, char *annotations) {
  CAMLparam0();
  CAMLlocal2(fn, unit);
  CAMLlocalN(args, 5);
  args[0] = caml_copy_string(text);
  args[1] = caml_copy_string(images);
  args[2] = caml_copy_string(inline_images);
  args[3] = caml_copy_string(vectors);
  args[4] = caml_copy_string(annotations);
  fn = *caml_named_value("redactSetSpecs");
  unit = caml_callbackN(fn, 5, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_redactSetLinkSpecs(char *a0, char *a1, char *a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("redactSetLinkSpecs");
  args[0] = caml_copy_string(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_string(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_redactSetAppearance(int show, double r, double g, double b,
                              int outline, double opacity, double linewidth,
                              int underneath) {
  CAMLparam0();
  CAMLlocal2(fn, unit);
  CAMLlocalN(args, 8);
  args[0] = Val_bool(show);
  args[1] = caml_copy_double(r);
  args[2] = caml_copy_double(g);
  args[3] = caml_copy_double(b);
  args[4] = Val_bool(outline);
  args[5] = caml_copy_double(opacity);
  args[6] = caml_copy_double(linewidth);
  args[7] = Val_bool(underneath);
  fn = *caml_named_value("redactSetAppearance");
  unit = caml_callbackN(fn, 8, args);
  updateLastError();
  CAMLreturn0;
}

void cpdf_redactSetInvert(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("redactSetInvert");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_redactSetApplyAppearance(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("redactSetApplyAppearance");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_redactSetSanitize(int a0) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 1);
  fn_v = *caml_named_value("redactSetSanitize");
  args[0] = Val_int(a0);
  result_v = caml_callbackN(fn_v, 1, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_redactPages(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("redactPages");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_redactShape(int a0, char *a1, char *a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("redactShape");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_string(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_redactApply(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("redactApply");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_redactApplyType(int a0, char *a1, char *a2) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 3);
  fn_v = *caml_named_value("redactApplyType");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  args[2] = caml_copy_string(a2);
  result_v = caml_callbackN(fn_v, 3, args);
  updateLastError();
  CAMLreturn0;
}
void cpdf_showBoundingBoxes(int a0, char *a1) {
  CAMLparam0();
  CAMLlocal2(fn_v, result_v);
  CAMLlocalN(args, 2);
  fn_v = *caml_named_value("showBoundingBoxes");
  args[0] = Val_int(a0);
  args[1] = caml_copy_string(a1);
  result_v = caml_callbackN(fn_v, 2, args);
  updateLastError();
  CAMLreturn0;
}
