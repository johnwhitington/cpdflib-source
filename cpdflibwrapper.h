/*
 * A C wrapper to cpdf PDF tools library. Free for non-commercial use. See
 * LICENSE for details. To purchase a license, please visit
 * http://www.coherentpdf.com/
 *
 * Text arguments and results are in UTF8.
 *
 * Functions which take a buffer of data (pointer and length) copy it, so the
 * caller may free or reuse the buffer as soon as the function returns.
 */

/* CHAPTER 0. Preliminaries */

/* The function cpdf_startup(argv) must be called before using the library.
 * The argument is ignored, and may be NULL. */
void cpdf_startup(char**);

/* Return the version of the cpdflib library as a string */
char* cpdf_version();

/*
 * Some operations have a fast mode. The default is 'slow' mode, which works
 * even on old-fashioned files. For more details, see section 1.13 of the
 * CPDF manual. These functions set the mode globally.
 */
void cpdf_setFast();
void cpdf_setSlow();

/* Calling this function with a true argument sets embedding for the Standard
 * 14 fonts.  You must also set the directory to load them from with the
 * cpdf_embedStd14Dir function. Default value: false. */
void cpdf_embedStd14(int);

/* Set the directory to load Standard 14 fonts for embedding. */
void cpdf_embedStd14Dir(char*);

/* Calling this function with a false argument prevents the kerning of text in
 * the Standard 14 fonts, and in TrueType fonts containing kerning data, as
 * cpdf's -no-kern. Default value: true. */
void cpdf_setKern(int);

/* Calling this function with a true argument makes operations which can do so
 * (stamping, combining pages, imposition, adding text, tables of contents,
 * text-to-PDF, image-to-PDF) preserve or create PDF/UA structure trees, as
 * cpdf's -process-struct-trees. Default: false. */
void cpdf_setProcessStructTrees(int);

/*
 * Errors. cpdf_lastError and cpdf_lastErrorString hold information about the
 * last error to have occurred. They should be consulted after each call. If
 * cpdf_lastError is non-zero, there was an error, and cpdf_lastErrorString
 * gives details. If cpdf_lastError is zero, there was no error on the most
 * recent cpdf call.
 */
extern int cpdf_lastError;
extern char* cpdf_lastErrorString;

/* In some contexts, for example, .NET or JNI, constants in DLLs can be
 * difficult or impossible to access. We provide functions in addition. */
int cpdf_fLastError(void);
char* cpdf_fLastErrorString(void);

/* cpdf_clearError clears the current error state. */
void cpdf_clearError(void);

/*
 * Memory. Functions which return a buffer (e.g. cpdf_toMemory) or an array
 * (e.g. cpdf_getBookmarks) allocate it afresh, and the caller must free it
 * with cpdf_free. An array of structs is returned as a single block, together
 * with any strings or data its elements point to, so one call to cpdf_free
 * frees everything. On error, such functions return NULL and set the length
 * to zero.
 *
 * Strings returned directly (char*) belong to the library, and are valid only
 * until the next cpdf call. Copy them if they are needed for longer.
 */
void cpdf_free(void*);

/*
 * cpdf_onExit is a debug function which prints some information about
 * resource usage. This can be used to detect if PDFs or ranges are being
 * deallocated properly. Contrary to its name, it may be run at any time.
 */
void cpdf_onExit(void);

/* CHAPTER 1. Basics */

/*
 * cpdf_fromFile(filename, userpw) loads a PDF file from a given file. Supply
 * a user password (possibly blank) in case the file is encrypted. It won't be
 * decrypted, but sometimes the password is needed just to load the file.
 */
int cpdf_fromFile(const char[], const char[]);

/*
 * cpdf_fromFileLazy(pdf, userpw) loads a PDF from a file, doing only minimal
 * parsing. The objects will be read and parsed when they are actually
 * needed. Use this when the whole file won't be required. Also supply a user
 * password (possibly blank) in case the file is encrypted. It won't be
 * decrypted, but sometimes the password is needed just to load the file.
 */
int cpdf_fromFileLazy(const char[], const char[]);

/*
 * cpdf_fromMemory(data, length, userpw) loads a file from memory, given a
 * pointer and a length, and the user password.
 */
int cpdf_fromMemory(void*, int, const char[]);

/*
 * cpdf_fromMemoryLazy(data, length, userpw) loads a file from memory, given a
 * pointer and a length, and the user password, but lazily like
 * cpdf_fromFileLazy.
 */
int cpdf_fromMemoryLazy(void*, int, const char[]);

/* Remove a PDF from memory, given its number. */
void cpdf_deletePdf(int);

/*
 * Calling cpdf_replacePdf(a, b) places PDF b under number a. Number b is no
 * longer available.
 */
void cpdf_replacePdf(int, int);

/* cpdf_enumeratePDFs(n) returns the numbers of the currently allocated PDFs,
 * filling in how many there are. Free the result with cpdf_free. */
int* cpdf_enumeratePDFs(int*);

/* Convert a figure in centimetres to points (72 points to 1 inch) */
double cpdf_ptOfCm(double);

/* Convert a figure in millimetres to points (72 points to 1 inch) */
double cpdf_ptOfMm(double);

/* Convert a figure in inches to points (72 points to 1 inch) */
double cpdf_ptOfIn(double);

/* Convert a figure in points to centimetres (72 points to 1 inch) */
double cpdf_cmOfPt(double);

/* Convert a figure in points to millimetres (72 points to 1 inch) */
double cpdf_mmOfPt(double);

/* Convert a figure in points to inches (72 points to 1 inch) */
double cpdf_inOfPt(double);

/*
 * Functions which operate on some of the pages of a document take a page
 * range: a string such as "1-12,18-end", interpreted with respect to the
 * document in question. Here is the syntax:
 *
 * o A range must contain no spaces.
 *
 * o A dash (-) defines ranges, e.g. 1-5 or 6-3.
 *
 * o A comma (,) allows one to specify several ranges, e.g. 1-2,4-5.
 *
 * o The word end represents the last page number.
 *
 * o The words odd and even can be used in place of or at the end of a page
 * range to restrict to just the odd or even pages.
 *
 * o The words portrait and landscape can be used in place of or at the end of
 * a page range to restrict to just those pages which are portrait or
 * landscape. Note that the meaning of "portrait" and "landscape" does not
 * take account of any viewing rotation in place (use cpdf_upright first, if
 * required). A page with equal width and height is considered neither
 * portrait nor landscape.
 *
 * o The word reverse is the same as end-1.
 *
 * o The word all is the same as 1-end.
 *
 * o A tilde (~) defines a page number counting from the end of the document
 * rather than the beginning. Page ~1 is the last page, ~2 the penultimate
 * page etc.
 *
 * A range which refers to pages which do not exist in the document is an
 * error.
 */

/*
 * cpdf_parsePagespec(pdf, range, n) returns the page numbers which a page
 * range describes for a given PDF, filling in how many there are. Free the
 * result with cpdf_free.
 */
int* cpdf_parsePagespec(int, const char[], int*);

/*
 * cpdf_validatePagespec(range) returns true if the page range is
 * syntactically valid. It is not checked against any particular document.
 */
int cpdf_validatePagespec(const char[]);

/* cpdf_pages(pdf) returns the number of pages in a PDF. */
int cpdf_pages(int);

/*
 * cpdf_pagesFast(password, filename) returns the number of pages in a given
 * PDF, with given user encryption password. It tries to do this as fast as
 * possible, without loading the whole file.
 */
int cpdf_pagesFast(const char[], const char[]);

/*
 * cpdf_toFile (pdf, filename, linearize, make_id) writes the file to a given
 * filename. If linearize is true, it will be linearized. If it cannot be
 * linearized, it is written without linearization. If make_id is true, it will
 * be given a new ID.
 *
 * It is safe to write to a file which was read from (even lazily): the output
 * is then written to a temporary file, and copied over the original only once
 * it is complete.
 *
 * NB: Unlike with the command line tool, cpdf, streams decompressed during
 * processing will not automatically be compressed when writing. Call
 * cpdf_compress() first.
 */
void cpdf_toFile(int, const char[], int, int);

/*
 * cpdf_toFileExt (pdf, filename, linearize, make_id, preserve_objstm,
 * generate_objstm, compress_objstm) writes the file to a given filename. If
 * make_id is true, it will be given a new ID.  If preserve_objstm is true,
 * existing object streams will be preserved. If generate_objstm is true,
 * object streams will be generated even if not originally present. If
 * compress_objstm is true, object streams will be compressed (what we
 * usually want). When linearizing, object streams are used if generate_objstm
 * is true, or if preserve_objstm is true and the file had them. WARNING: the
 * pdf argument will be invalid after this call, and should be discarded.
 */
void cpdf_toFileExt(int, const char[], int, int, int, int, int);

/*
 * cpdf_toFileMemory (pdf, linearize, make_id, sizse) writes a PDF file it
 * and returns the buffer. The buffer length is filled in.
 *
 * NB: Unlike with the command line tool, cpdf, streams decompressed during
 * processing will not automatically be compressed when writing. Call
 * cpdf_compress() first.
 */
void* cpdf_toMemory(int, int, int, int*);

/* cpdf_toMemoryExt(pdf, linearize, make_id, preserve_objstm, generate_objstm,
 * compress_objstm, length) is as cpdf_toMemory, with the object stream
 * options of cpdf_toFileExt. */
void* cpdf_toMemoryExt(int, int, int, int, int, int, int*);

/* cpdf_pagesFastMemory(password, data, length) is as cpdf_pagesFast, but
 * reads from memory. */
int cpdf_pagesFastMemory(const char[], void*, int);

/*
 * cpdf_isEncrypted(pdf) returns true if a documented is encrypted, false
 * otherwise.
 */
int cpdf_isEncrypted(int);

/*
 * cpdf_decryptPdf(pdf, userpw) attempts to decrypt a PDF using the given
 * user password. The error code is non-zero if the decryption fails.
 */
void cpdf_decryptPdf(int, const char[]);

/*
 * cpdf_decryptPdfOwner(pdf, ownerpw) attempts to decrypt a PDF using the
 * given owner password. The error code is non-zero if the decryption fails.
 */
void cpdf_decryptPdfOwner(int, const char[]);

/*
 * File permissions. These are inverted, in the sense that the presence of
 * one of them indicates a restriction.
 */
enum cpdf_permission {
  cpdf_noEdit,     /* Cannot edit the document */
  cpdf_noPrint,    /* Cannot print the document */
  cpdf_noCopy,     /* Cannot copy the document */
  cpdf_noAnnot,    /* Cannot annotate the document */
  cpdf_noForms,    /* Cannot edit forms in the document */
  cpdf_noExtract,  /* Cannot extract information */
  cpdf_noAssemble, /* Cannot assemble into a bigger document */
  cpdf_noHqPrint   /* Cannot print high quality */
};

/*
 * Encryption methods. Suffixes 'false' and 'true' indicates lack of or
 * presence of encryption for XMP metadata streams.
 */
enum cpdf_encryptionMethod {
  cpdf_pdf40bit,          /* 40 bit RC4 encryption */
  cpdf_pdf128bit,         /* 128 bit RC4 encryption */
  cpdf_aes128bitfalse,    /* 128 bit AES encryption, do not encrypt
                           * metadata. */
  cpdf_aes128bittrue,     /* 128 bit AES encryption, encrypt metadata */
  cpdf_aes256bitfalse,    /* Deprecated. Do not use for new files */
  cpdf_aes256bittrue,     /* Deprecated. Do not use for new files */
  cpdf_aes256bitisofalse, /* 256 bit AES encryption, do not encrypt
                           * metadata. */
  cpdf_aes256bitisotrue   /* 256 bit AES encryption, encrypt metadata */
};

/*
 * cpdf_toFileEncrypted(pdf, encryption_method, permissions,
 * permission_length, owner_password, user password, linearize, makeid,
 * filename) writes a file as encrypted.
 */
void cpdf_toFileEncrypted(int, int, int*, int, const char[], const char[], int,
                          int, const char[]);

/*
 * cpdf_toFileEncryptedExt(pdf, encryption_method, permissions,
 * permission_length, owner_password, user_password, linearize, makeid,
 * preserve_objstm, generate_objstm, compress_objstm, filename) WARNING: the
 * pdf argument will be invalid after this call, and should be discarded.
 */
void cpdf_toFileEncryptedExt(int, int, int*, int, const char[], const char[],
                             int, int, int, int, int, const char[]);

/* cpdf_toMemoryEncrypted(pdf, encryption_method, permissions,
 * permission_length, owner_password, user password, linearize, makeid,
 * length) writes to memory as encrypted, filling in the length. */
void* cpdf_toMemoryEncrypted(int, int, int*, int, const char[], const char[],
                             int, int, int*);

/* cpdf_toMemoryEncryptedExt(pdf, encryption_method, permissions,
 * permission_length, owner_password, user_password, linearize, makeid,
 * preserve_objstm, generate_objstm, compress_objstm, length) is as
 * cpdf_toMemoryEncrypted with the object stream options of
 * cpdf_toFileEncryptedExt. */
void* cpdf_toMemoryEncryptedExt(int, int, int*, int, const char[], const char[],
                                int, int, int, int, int, int*);

/*
 * cpdf_hasPermission(pdf, permission) returns true if the given permission
 * (restriction) is present.
 */
int cpdf_hasPermission(int, enum cpdf_permission);

/*
 * cpdf_encryptionKind(pdf) return the encryption method currently in use on
 * a document.
 */
enum cpdf_encryptionMethod cpdf_encryptionKind(int);

/* cpdf_numberRevisions(filename) returns the number of revisions in a PDF
 * file. A PDF with no incremental updates has one revision. */
int cpdf_numberRevisions(const char[]);

/* cpdf_fromFileRevision(filename, userpw, revision) loads a given revision of
 * a PDF file, counting from 1 (the earliest). */
int cpdf_fromFileRevision(const char[], const char[], int);

/* cpdf_setToolPath(tool, path) sets the path to an external tool used by some
 * functions. Tools are "gs" (Ghostscript, default "gs"), "magick"
 * (ImageMagick, default "magick"), "jbig2enc", "jbig2dec" and "pnmtopng" (all
 * default unset). */
void cpdf_setToolPath(const char[], const char[]);

/* cpdf_loadFont(name, filename) loads a TrueType font from the given file
 * name, and names it. It may then be used when adding text or drawing, using
 * the name in place of a standard font name. */
void cpdf_loadFont(char*, char*);

/* CHAPTER 2. Merging and Splitting */

/*
 * cpdf_mergeSimple(pdfs, length) given an array of PDFs, and its length,
 * merges the files into a new one, which is returned.
 */
int cpdf_mergeSimple(int*, int);

/*
 * cpdf_merge(pdfs, len, retain_numbering, remove_duplicate_fonts) merges the
 * PDFs. If retain_numbering is true page labels are not rewritten. If
 * remove_duplicate_fonts is true, duplicate fonts are merged. This is useful
 * when the source documents for merging originate from the same source.
 */
int cpdf_merge(int*, int, int, int);

/*
 * cpdf_mergeSame(pdfs, len, retain_numbering, remove_duplicate_fonts,
 * ranges) is the same as cpdf_merge, except that it has an additional
 * argument - an array of len page ranges, e.g {"1-3", "all"}. This is used to
 * select the pages to pick from each PDF. This avoids duplication of
 * information when multiple discrete parts of a source PDF are included.
 */
int cpdf_mergeSame(int*, int, int, int, const char**);

/*
 * cpdf_selectPages(pdf, range) returns a new document which just those pages
 * in the page range.
 */
int cpdf_selectPages(int, const char[]);

/*
 * cpdf_splitOnBookmarks(pdf, level, n) splits a document at the pages of its
 * bookmarks at the given level (0 = top level), returning an array of new
 * documents and filling in how many there are. Any pages before the first
 * such bookmark form a document of their own. Free the array with cpdf_free,
 * and each document with cpdf_deletePdf.
 */
int* cpdf_splitOnBookmarks(int, int, int*);

/* CHAPTER 3. Pages */

/*
 * cpdf_scalePages(pdf, range, x scale, y scale) scales the page dimensions
 * and content by the given scale, about (0, 0). Other boxes (crop etc. are
 * altered as appropriate)
 */
void cpdf_scalePages(int, const char[], double, double);

/*
 * cpdf_scaleToFit(pdf, range, width, height, scale, rotate) scales the content
 * to fit new page dimensions (width x height) multiplied by scale (typically
 * 1.0). Other boxes (crop etc. are altered as appropriate). If rotate is 90
 * or -90, pages whose orientation (portrait or landscape) differs from the
 * new page dimensions are first rotated by that amount, clockwise, and made
 * upright. If rotate is 0, no pages are rotated.
 */
void cpdf_scaleToFit(int, const char[], double, double, double, int);

/* Standard page sizes. */
enum cpdf_papersize {
  cpdf_a0portrait,        /* A0 portrait */
  cpdf_a1portrait,        /* A1 portrait */
  cpdf_a2portrait,        /* A2 portrait */
  cpdf_a3portrait,        /* A3 portrait */
  cpdf_a4portrait,        /* A4 portrait */
  cpdf_a5portrait,        /* A5 portrait */
  cpdf_a0landscape,       /* A0 landscape */
  cpdf_a1landscape,       /* A1 landscape */
  cpdf_a2landscape,       /* A2 landscape */
  cpdf_a3landscape,       /* A3 landscape */
  cpdf_a4landscape,       /* A4 landscape */
  cpdf_a5landscape,       /* A5 landscape */
  cpdf_usletterportrait,  /* US Letter portrait */
  cpdf_usletterlandscape, /* US Letter landscape */
  cpdf_uslegalportrait,   /* US Legal portrait */
  cpdf_uslegallandscape   /* US Legal landscape */
};

/*
 * cpdf_scaleToFitPaper(pdf, range, papersize, scale, rotate) scales the page
 * content to fit the given page size, possibly multiplied by scale (typically
 * 1.0). The rotate argument is as for cpdf_scaleToFit.
 */
void cpdf_scaleToFitPaper(int, const char[], enum cpdf_papersize, double, int);

/* Positions on the page. Used for scaling about a point, and adding text. */
enum cpdf_anchor {
  cpdf_posCentre,      /* Absolute centre */
  cpdf_posLeft,        /* Absolute left */
  cpdf_posRight,       /* Absolute right */
  cpdf_top,            /* Top top centre of the page */
  cpdf_topLeft,        /* The top left of the page */
  cpdf_topRight,       /* The top right of the page */
  cpdf_left,           /* The left hand side of the page, halfway
                        * down */
  cpdf_bottomLeft,     /* The bottom left of the page */
  cpdf_bottom,         /* The bottom middle of the page */
  cpdf_bottomRight,    /* The bottom right of the page */
  cpdf_right,          /* The right hand side of the page, halfway
                        * down */
  cpdf_diagonal,       /* Diagonal, bottom left to top right */
  cpdf_reverseDiagonal /* Diagonal, top left to bottom right */
};

/*
 * A cpdf_position is an anchor (above) and zero or one or two parameters
 * (cpdf_coord1, cpdf_coord2).
 *
 * cpdf_posCentre: Two parameters, x and y
 *
 * cpdf_posLeft: Two parameters, x and y
 *
 * cpdf_posRight: Two parameters, x and y
 *
 * cpdf_top: One parameter -- distance from top
 *
 * cpdf_topLeft: One parameter -- distance from top left
 *
 * cpdf_topRight: One parameter -- distance from top right
 *
 * cpdf_left: One parameter -- distance from left middle
 *
 * cpdf_bottomLeft: One parameter -- distance from bottom left
 *
 * cpdf_bottom: One parameter -- distance from bottom
 *
 * cpdf_bottomRight: One parameter -- distance from bottom right
 *
 * cpdf_right: One parameter -- distance from right
 *
 * cpdf_diagonal: Zero parameters
 *
 * cpdf_reverseDiagonal: Zero parameters
 */
struct cpdf_position {
  int cpdf_anchor;    /* Position anchor */
  double cpdf_coord1; /* Parameter one */
  double cpdf_coord2; /* Parameter two */
};

/*
 * cpdf_scaleContents(pdf, range, position, scale) scales the contents of the
 * pages in the range about the point given by the cpdf_position, by the
 * scale given.
 */
void cpdf_scaleContents(int, const char[], struct cpdf_position, double);

/*
 * cpdf_shiftContents(pdf, range, dx, dy) shifts the content of the pages in
 * the range.
 */
void cpdf_shiftContents(int, const char[], double, double);

/*
 * cpdf_shiftContents(pdf, range, dx, dy) shifts the boxes of the pages in
 * the range.
 */
void cpdf_shiftBoxes(int, const char[], double, double);

/*
 * cpdf_rotate(pdf, range, rotation) changes the viewing rotation to an
 * absolute value. Appropriate rotations are 0, 90, 180, 270.
 */
void cpdf_rotate(int, const char[], int);

/*
 * cpdf_rotateBy(pdf, range, rotation) changes the viewing rotation by a
 * given number of degrees. Appropriate values are 90, 180, 270.
 */
void cpdf_rotateBy(int, const char[], int);

/*
 * cpdf_rotateContents(pdf, range, angle) rotates the content about the
 * centre of the page by the given number of degrees, in a clockwise
 * direction.
 */
void cpdf_rotateContents(int, const char[], double);

/*
 * cpdf_upright(pdf, range) changes the viewing rotation of the pages in the
 * range, counter-rotating the dimensions and content such that there is no
 * visual change.
 */
void cpdf_upright(int, const char[]);

/* cpdf_hFlip(pdf, range) flips horizontally the pages in the range. */
void cpdf_hFlip(int, const char[]);

/* cpdf_vFlip(pdf, range) flips vertically the pages in the range. */
void cpdf_vFlip(int, const char[]);

/*
 * cpdf_crop(pdf, range, x, y, w, h) crops a page, replacing any existing
 * crop box. The dimensions are in points.
 */
void cpdf_crop(int, const char[], double, double, double, double);

/* cpdf_removeCrop(pdf, range) removes any crop box from pages in the range. */
void cpdf_removeCrop(int, const char[]);

/* cpdf_removeTrim(pdf, range) removes any trim box from pages in the range. */
void cpdf_removeTrim(int, const char[]);

/* cpdf_removeArt(pdf, range) removes any art box from pages in the range. */
void cpdf_removeArt(int, const char[]);

/* cpdf_removeBleed(pdf, range) removes any bleed box from pages in the range.
 */
void cpdf_removeBleed(int, const char[]);

/*
 * cpdf_trimMarks(pdf, range) adds trim marks to the given pages, if the
 * trimbox exists.
 */
void cpdf_trimMarks(int, const char[]);

/* cpdf_showBoxes(pdf, range) shows the boxes on the given pages, for debug. */
void cpdf_showBoxes(int, const char[]);

/* cpdf_hardBox makes a given box a 'hard box' i.e clips it explicitly. */
void cpdf_hardBox(int, const char[], const char[]);

/*
 * cpdf_copyBox(pdf, range, from, to, mediabox_if_missing) copies one box to
 * another on the given pages, e.g. from "/MediaBox" to "/CropBox". If
 * mediabox_if_missing is true, the media box is used when the 'from' box is
 * missing from a page.
 */
void cpdf_copyBox(int, const char[], const char[], const char[], int);

/* cpdf_centerToFit(pdf, range, width, height) centers the pages in the range
 * on new pages of the given size, without scaling. */
void cpdf_centerToFit(int, const char[], double, double);

/* cpdf_centerToFitPaper(pdf, range, papersize) centers the pages in the range
 * on new pages of the given paper size, without scaling. */
void cpdf_centerToFitPaper(int, const char[], enum cpdf_papersize);

/* cpdf_stretch(pdf, range, width, height) scales pages in the range to the
 * given size, without preserving aspect ratio. */
void cpdf_stretch(int, const char[], double, double);

/* CHAPTER 4. Encryption */

/* Encryption covered under Chapter 1 in cpdflib. */

/* CHAPTER 5. Compression */

/*
 * cpdf_compress(pdf) compresses any uncompressed streams in the given PDF
 * using the Flate algorithm.
 */
void cpdf_compress(int);

/*
 * cpdf_decompress(pdf) decompresses any streams in the given PDF, so long as
 * the compression method is supported.
 */
void cpdf_decompress(int);

/* cpdf_squeezeInMemory(pdf) squeezes a pdf in memory. */
void cpdf_squeezeInMemory(int);

/* CHAPTER 6. Bookmarks */

/* A bookmark. */
struct cpdf_bookmark {
  int level;  /* Level, 0 being the top level */
  int page;   /* Target page number */
  char* text; /* Text, in UTF8 */
  int open;   /* True if open (its children are shown) */
};

/* cpdf_getBookmarks(pdf, n) returns the bookmarks of a PDF, in order, filling
 * in how many there are. Free the result with cpdf_free. */
struct cpdf_bookmark* cpdf_getBookmarks(int, int*);

/* cpdf_setBookmarks(pdf, bookmarks, n) replaces the bookmarks of a PDF with
 * the n bookmarks given. */
void cpdf_setBookmarks(int, const struct cpdf_bookmark*, int);

/* cpdf_getBookmarksJSON(pdf, preserve_actions, length) returns the bookmark
 * data and sets the length. If preserve_actions is true, the original
 * destinations and actions are preserved, rather than simplified, so that
 * they round-trip through cpdf_setBookmarksJSON. */
void* cpdf_getBookmarksJSON(int, int, int*);

/* cpdf_setBookmarksJSON(pdf, data, datalength) sets the bookmarks from JSON
 * bookmark data. */
void cpdf_setBookmarksJSON(int, void*, int);

/*
 * cpdf_bookmarksOpenToLevel(pdf, level) sets the bookmarks to be open down to
 * the given level (0 = all closed, 1 = top level open etc.), and closed below
 * it.
 */
void cpdf_bookmarksOpenToLevel(int, int);

/* cpdf_tableOfContents(pdf, font, fontsize, title, bookmark, dotleader)
 * typesets a table of contents from existing bookmarks and prepends it to the
 * document. If bookmark is set, the table of contents gets its own bookmark.
 * If dotleader is set, entries are joined to their page numbers by dots. */
void cpdf_tableOfContents(int, const char[], double, const char[], int, int);

/* CHAPTER 7. Presentations */

/* cpdf_presentation(pdf, range, transition, duration, horizontal, inward,
 * direction, effect_duration) adds presentation transitions to pages in the
 * range. transition is one of "Split", "Blinds", "Box", "Wipe", "Dissolve",
 * "Glitter" or "" for none. duration is the time in seconds each page is
 * displayed, or negative for no automatic advance. horizontal and inward
 * apply to "Split", "Blinds" and "Box". direction is in degrees (0, 90, 180,
 * 270 or 315) for "Wipe" and "Glitter". effect_duration is the length of the
 * transition itself in seconds. */
void cpdf_presentation(int, const char[], const char[], double, int, int, int,
                       double);

/* CHAPTER 8. Logos, Watermarks and Stamps */

/*
 * cpdf_stampOn(stamp_pdf, pdf, range) stamps stamp_pdf on top of all the
 * pages in the document which are in the range. The stamp is placed with its
 * origin at the origin of the target document.
 */
void cpdf_stampOn(int, int, const char[]);

/*
 * cpdf_stampUnder(stamp_pdf, pdf, range) stamps stamp_pdf under all the
 * pages in the document which are in the range. The stamp is placed with its
 * origin at the origin of the target document.
 */
void cpdf_stampUnder(int, int, const char[]);

/*
 * cpdf_stampExtended(pdf, pdf2, range, isover, scale_stamp_to_fit, pos,
 * relative_to_box) is a stamping function with extra features:
 * - isover true, pdf goes over pdf2, isover false, pdf goes under pdf2
 * - scale_stamp_to_fit scales the stamp to fit the page
 * - pos gives the position to put the stamp
 * - relative_to_box: the box pos is relative to: "/MediaBox", "/CropBox",
 *   "/BleedBox", "/TrimBox" or "/ArtBox".
 */
void cpdf_stampExtended(int, int, const char[], int, int, struct cpdf_position,
                        const char[]);

/*
 * cpdf_combinePages(under, over, scale_to_fit, underneath) combines the PDFs
 * page-by-page, putting each page of 'over' over each page of 'under'. If
 * scale_to_fit is true, the 'over' pages are scaled to fit. If underneath is
 * true, 'over' is instead put underneath 'under'. Returns a new PDF.
 */
int cpdf_combinePages(int, int, int, int);

/* Adding text. */

/*
 * Special codes
 *
 * %Page     Page number in arabic notation (1, 2, 3...)
 *
 * %roman    Page number in lower-case roman notation (i, ii, iii...)
 *
 * %Roman    Page number in upper-case roman notation (I, II, III...)
 *
 * %EndPage  Last page of document in arabic notation
 *
 * %Label    The page label of the page
 *
 * %EndLabel The page label of the last page
 *
 * %Filename The file name
 *
 * %a        Abbreviated weekday name (Sun, Mon etc.)
 *
 * %A        Full weekday name (Sunday, Monday etc.)
 *
 * %b        Abbreviated month name (Jan, Feb etc.)
 *
 * %B        Full month name (January, February etc.)
 *
 * %d        Day of the month (01-31)
 *
 * %e        Day of the month (1-31)
 *
 * %H        Hour in 24-hour clock (00-23)
 *
 * %I        Hour in 12-hour clock (01-12)
 *
 * %j        Day of the year (001-366)
 *
 * %m        Month of the year (01-12)
 *
 * %M        Minute of the hour (00-59)
 *
 * %p        "a.m" or "p.m"
 *
 * %S        Second of the minute (00-61)
 *
 * %T        Same as %H:%M:%S
 *
 * %u        Weekday (1-7, 1 = Monday)
 *
 * %w        Weekday (0-6, 0 = Monday)
 *
 * %Y        Year (0000-9999)
 *
 * %%        The % character
 */

/* The standard fonts */
char* cpdf_timesRoman = "Times-Roman";
char* cpdf_timesBold = "Times-Bold";
char* cpdf_timesItalic = "Times-Italic";
char* cpdf_timesBoldItalic = "Times-BoldItalic";
char* cpdf_helvetica = "Helvetica";
char* cpdf_helveticaBold = "Helvetica-Bold";
char* cpdf_helveticaOblique = "Helvetica-Oblique";
char* cpdf_helveticaBoldOblique = "Helvetica-BoldOblique";
char* cpdf_courier = "Courier";
char* cpdf_courierBold = "Courier-Bold";
char* cpdf_courierOblique = "Courier-Oblique";
char* cpdf_courierBoldOblique = "Courier-BoldOblique";

/* Justifications for multi line text */
enum cpdf_justification {
  cpdf_leftJustify,   /* Left justify */
  cpdf_centreJustify, /* Centre justify */
  cpdf_rightJustify   /* Right justify */
};

/* Add text */
void cpdf_addText(int,                  /* If true, don't actually add text but
                                         * collect metrics. */
                  int,                  /* Document */
                  const char[],         /* Page range */
                  const char[],         /* The text to add */
                  struct cpdf_position, /* Position to add text at */
                  double,               /* Linespacing, 1.0 = normal */
                  int,                  /* Starting Bates number */
                  int,                  /* Pad Bates numbers with leading
                                         * zeros to this width (0 = none) */
                  const char[],         /* Font */
                  double,               /* Font size in points */
                  double,               /* Red component of colour, 0.0 - 1.0 */
                  double,       /* Green component of colour, 0.0 - 1.0 */
                  double,       /* Blue component of colour, 0.0 - 1.0 */
                  int,          /* If true, text is added underneath rather
                                 * than on top */
                  const char[], /* Box position is relative to: "/MediaBox",
                                 * "/CropBox", "/BleedBox", "/TrimBox" or
                                 * "/ArtBox" */
                  int,          /* If true, text is outline rather than
                                 * filled */
                  double,       /* Opacity, 1.0 = opaque, 0.0 = wholly
                                 * transparent */
                  enum cpdf_justification, /* Justification */
                  int,          /* If true, position is relative to midline
                                 * of text, not baseline */
                  int,          /* If true, position is relative to topline
                                 * of text, not baseline */
                  int,          /* Rotation of text: 0, 90, 180 or 270 */
                  int,          /* If true, add a border to %URL links */
                  const char[], /* filename that this document was read from
                                 * (optional) */
                  double        /* line width */
);

/* cpdf_addRectangle(pdf, range, w, h, pos, r, g, b, outline, linewidth,
 * opacity, relative_to_box, underneath) adds a rectangle of size w * h at the
 * given position to each page in the range. Boxes are as for cpdf_addText. */
void cpdf_addRectangle(int, const char[], double, double, struct cpdf_position,
                       double, double, double, int, double, double,
                       const char[], int);

/* Add text, with most parameters default. NB %filename cannot be used here. */
void cpdf_addTextSimple(int,                  /* Document */
                        const char[],         /* Page range */
                        const char[],         /* The text to add */
                        struct cpdf_position, /* Position to add text
                                               * at */
                        const char[],         /* font */
                        double);              /* font size */

/*
 * cpdf_removeText(pdf, range) will remove any text added by libcpdf from the
 * given pages.
 */
void cpdf_removeText(int, const char[]);

/*
 * Return the width of a given UTF8 string in the given font (a standard font,
 * or one loaded with cpdf_loadFont) in thousandths of a point, for a font size
 * of one point. This includes any kerning, unless turned off with cpdf_setKern.
 */
int cpdf_textWidth(const char[], const char[]);

/* cpdf_addContent(content, before, pdf, range) adds page content before (if
 * true) or after (if false) the existing content to pages in the given range
 * in the given PDF. */
void cpdf_addContent(const char[], int, int, const char[]);

/* cpdf_stampAsXObject(pdf, range, stamp_pdf) stamps stamp_pdf onto the pages
 * in the given range in pdf as a shared Form XObject. The name of the
 * newly-created XObject is returned. */
char* cpdf_stampAsXObject(int, const char[], int);

/* CHAPTER 9. Multipage facilities */

/*
 * cpdf_padBefore(pdf, range) adds a blank page before each page in the given
 * range.
 */
void cpdf_padBefore(int, const char[]);

/*
 * cpdf_padAfter(pdf, range) adds a blank page after each page in the given
 * range.
 */
void cpdf_padAfter(int, const char[]);

/* cpdf_padEvery(pdf, n) adds a blank page after every n pages. */
void cpdf_padEvery(int, int);

/*
 * cpdf_padMultiple(pdf, n) adds pages at the end to pad the file to a
 * multiple of n pages in length.
 */
void cpdf_padMultiple(int, int);

/*
 * cpdf_padMultiple(pdf, n) adds pages at the beginning to pad the file to a
 * multiple of n pages in length.
 */
void cpdf_padMultipleBefore(int, int);

/* cpdf_impose(pdf, range, x, y, fit, columns, rtl, btt, center, margin,
 * spacing, linewidth) imposes the pages in the range, which must be contiguous
 * and in order. Other pages are left alone. Use "all" for the whole
 * document. There are two modes: imposing x * y, or imposing
 * to fit a page of size x * y. This is controlled by fit. Columns imposes by
 * columns rather than rows. rtl is right-to-left, btt bottom-to-top. Center is
 * unused for now. Margin is the margin around the output, spacing the spacing
 * between imposed inputs. */
void cpdf_impose(int, const char[], double, double, int, int, int, int, int,
                 double, double, double);

/* cpdf_chop(pdf, range, x, y, columns, rtl, btt) chops each page in the range
 * into x * y pieces. If columns is set, the pieces go by columns instead of
 * rows. If rtl is set, the pieces are taken right-to-left. If btt is set, the
 * pieces are taken from bottom to top. */
void cpdf_chop(int, const char[], int, int, int, int, int);

/* cpdf_chopH(pdf, range, columns, y) chops each page in the range horizontally
 * at position y. If columns is set, the pieces are arranged in reverse order.
 * */
void cpdf_chopH(int, const char[], int, double);

/* cpdf_chopV(pdf, range, columns, x) chops each page in the range vertically
 * at position x. If columns is set, the pieces are arranged in reverse order.
 * */
void cpdf_chopV(int, const char[], int, double);

/*
 * Impose the pages in the range two up. The range must be contiguous and in
 * order, and other pages are left alone. cpdf_twoUp does so by retaining the
 * existing page size, scaling pages down. cpdf_twoUpStack does so by doubling
 * the page size, to fit two pages on one.
 */
void cpdf_twoUp(int, const char[]);
void cpdf_twoUpStack(int, const char[]);

/* CHAPTER 10. Annotations */

/* Annotation subtypes, for the functions below which take them, are given in
 * PDF syntax, e.g "/Link /Highlight". The first such argument selects only
 * those subtypes, the second excludes those subtypes. In each case, "" means
 * no filter. */

/* cpdf_annotationsJSON(pdf, range, subtypes, subtypes_no, length) returns the
 * annotations on pages in the range in JSON format, filling in its length. */
void* cpdf_annotationsJSON(int, const char[], const char[], const char[], int*);

/* cpdf_removeAnnotations(pdf, range, subtypes, subtypes_no) removes
 * annotations from pages in the given range. */
void cpdf_removeAnnotations(int, const char[], const char[], const char[]);

/* cpdf_setAnnotationsJSON(pdf, data, length) adds the annotations given in
 * JSON format to the PDF, on top of any existing annotations. */
void cpdf_setAnnotationsJSON(int, void*, int);

/* cpdf_flattenAnnotations(pdf, range, subtypes, subtypes_no) flattens the
 * annotations on pages in the range, burning their appearances into the page
 * content. */
void cpdf_flattenAnnotations(int, const char[], const char[], const char[]);

/* cpdf_copyAnnotations(from, to, range) copies the annotations on the given
 * pages from one PDF to another. */
void cpdf_copyAnnotations(int, int, const char[]);

/* cpdf_addRedactionAnnotation(pdf, range, minx, miny, maxx, maxy,
 * overlay_text, font, fontsize) adds a redaction annotation covering the
 * given rectangle to each page in the range. It can later be applied with
 * cpdf_redactApply. overlay_text, if not "", is shown in the given font and
 * size once applied. */
void cpdf_addRedactionAnnotation(int, const char[], double, double, double,
                                 double, const char[], const char[], double);

/* CHAPTER 11. Document Information and Metadata */

/*
 * cpdf_isLinearized(filename) finds out if a document is linearized as
 * quickly as possible without loading it.
 */
int cpdf_isLinearized(const char[]);

/* cpdf_hasObjectStreams(pdf) finds out if a document was written using object
 * streams. */
int cpdf_hasObjectStreams(int);

/* cpdf_id1(pdfs) returns the first ID string of the PDF, if any, in
 * hexadecimal string format. */
char* cpdf_id1(int);

/* cpdf_id2(pdfs) returns the second ID string of the PDF, if any, in
 * hexadecimal string format. */
char* cpdf_id2(int);

/* cpdf_hasAcroForm returns true if the document has an AcroForm */
int cpdf_hasAcroForm(int);

/* cpdf_getSubformats(pdf, n) returns the subformats of a PDF (if any), such
 * as "PDF/UA-1", filling in how many there are. Free the result with
 * cpdf_free. */
char** cpdf_getSubformats(int, int*);

/* cpdf_getVersion(pdf) returns the minor version number of a document. */
int cpdf_getVersion(int);

/* cpdf_getMajorVersion(pdf) returns the minor version number of a document. */
int cpdf_getMajorVersion(int);

/* cpdf_getTitle(pdf) returns the title of a document. */
char* cpdf_getTitle(int);

/* cpdf_getAuthor(pdf) returns the author of a document. */
char* cpdf_getAuthor(int);

/* cpdf_getSubject(pdf) returns the subject of a document. */
char* cpdf_getSubject(int);

/* cpdf_getKeywords(pdf) returns the keywords of a document. */
char* cpdf_getKeywords(int);

/* cpdf_getCreator(pdf) returns the creator of a document. */
char* cpdf_getCreator(int);

/* cpdf_getProducer(pdf) returns the producer of a document. */
char* cpdf_getProducer(int);

/* cpdf_getCreationDate(pdf) returns the creation date of a document. */
char* cpdf_getCreationDate(int);

/* cpdf_getModificationDate(pdf) returns the modification date of a document. */
char* cpdf_getModificationDate(int);

/* cpdf_getTitleXMP(pdf) returns the XMP title of a document. */
char* cpdf_getTitleXMP(int);

/* cpdf_getAuthorXMP(pdf) returns the XMP author of a document. */
char* cpdf_getAuthorXMP(int);

/* cpdf_getSubjectXMP(pdf) returns the XMP subject of a document. */
char* cpdf_getSubjectXMP(int);

/* cpdf_getKeywordsXMP(pdf) returns the XMP keywords of a document. */
char* cpdf_getKeywordsXMP(int);

/* cpdf_getCreatorXMP(pdf) returns the XMP creator of a document. */
char* cpdf_getCreatorXMP(int);

/* cpdf_getProducerXMP(pdf) returns the XMP producer of a document. */
char* cpdf_getProducerXMP(int);

/* cpdf_getCreationDateXMP(pdf) returns the XMP creation date of a document. */
char* cpdf_getCreationDateXMP(int);

/*
 * cpdf_getModificationDateXMP(pdf) returns the XMP modification date of a
 * document.
 */
char* cpdf_getModificationDateXMP(int);

/* cpdf_setTitle(pdf) sets the title of a document. */
void cpdf_setTitle(int, const char[]);

/* cpdf_setAuthor(pdf) sets the author of a document. */
void cpdf_setAuthor(int, const char[]);

/* cpdf_setSubject(pdf) sets the subject of a document. */
void cpdf_setSubject(int, const char[]);

/* cpdf_setKeywords(pdf) sets the keywords of a document. */
void cpdf_setKeywords(int, const char[]);

/* cpdf_setCreator(pdf) sets the creator of a document. */
void cpdf_setCreator(int, const char[]);

/* cpdf_setProducer(pdf) sets the producer of a document. */
void cpdf_setProducer(int, const char[]);

/* cpdf_setCreationDate(pdf) sets the creation date of a document. */
void cpdf_setCreationDate(int, const char[]);

/* cpdf_setModificationDate(pdf) sets the modifcation date of a document. */
void cpdf_setModificationDate(int, const char[]);

/* cpdf_setTitleXMP(pdf) sets the XMP title of a document. */
void cpdf_setTitleXMP(int, const char[]);

/* cpdf_setAuthorXMP(pdf) sets the XMP author of a document. */
void cpdf_setAuthorXMP(int, const char[]);

/* cpdf_setSubjectXMP(pdf) sets the XMP subject of a document. */
void cpdf_setSubjectXMP(int, const char[]);

/* cpdf_setKeywordsXMP(pdf) sets the XMP keywords of a document. */
void cpdf_setKeywordsXMP(int, const char[]);

/* cpdf_setCreatorXMP(pdf) sets the XMP creator of a document. */
void cpdf_setCreatorXMP(int, const char[]);

/* cpdf_setProducerXMP(pdf) sets the XMP producer of a document. */
void cpdf_setProducerXMP(int, const char[]);

/* cpdf_setCreationDateXMP(pdf) sets the XMP creation date of a document. */
void cpdf_setCreationDateXMP(int, const char[]);

/*
 * cpdf_setModificationDateXMP(pdf) sets the XMP modification date of a
 * document.
 */
void cpdf_setModificationDateXMP(int, const char[]);

/*
 * Dates: Month 1-31, day 1-31, hours (0-23), minutes (0-59), seconds (0-59),
 * hour_offset is the offset from UT in hours (-23 to 23); minute_offset is
 * the offset from UT in minutes (-59 to 59).
 */

/*
 * cpdf_getDateComponents(datestring, year, month, day, hour, minute, second,
 * hour_offset, minute_offset) returns the components from a PDF date string.
 */
void cpdf_getDateComponents(const char[], int*, int*, int*, int*, int*, int*,
                            int*, int*);

/*
 * cpdf_dateStringOfComponents(year, month, day, hour, minute, second,
 * hour_offset, minute_offset) builds a PDF date string from individual
 * components.
 */
char* cpdf_dateStringOfComponents(int, int, int, int, int, int, int, int);

/*
 * cpdf_getPageRotation(pdf, pagenumber) gets the viewing rotation for a
 * given page.
 */
int cpdf_getPageRotation(int, int);

/*
 * cpdf_numAnnots(pdf, pagenumber) returns the number of annotations on
 * a given page.
 */
int cpdf_numAnnots(int, int);

/*
 * cpdf_hasBox(pdf, pagenumber, boxname) returns true, if that page has the
 * given box. E.g "/CropBox".
 */
int cpdf_hasBox(int, int, const char[]);

/*
 * These functions get a box given the document, page number, min x, max x,
 * min y, max y in points. Only succeeds if such a box exists, as checked by
 * cpdf_hasBox.
 */
void cpdf_getMediaBox(int, int, double*, double*, double*, double*);
void cpdf_getCropBox(int, int, double*, double*, double*, double*);
void cpdf_getTrimBox(int, int, double*, double*, double*, double*);
void cpdf_getArtBox(int, int, double*, double*, double*, double*);
void cpdf_getBleedBox(int, int, double*, double*, double*, double*);

/*
 * These functions set a box given the document, page range, min x, max x,
 * min y, max y in points.
 */
void cpdf_setMediabox(int, const char[], double, double, double, double);
void cpdf_setCropBox(int, const char[], double, double, double, double);
void cpdf_setTrimBox(int, const char[], double, double, double, double);
void cpdf_setArtBox(int, const char[], double, double, double, double);
void cpdf_setBleedBox(int, const char[], double, double, double, double);

/* cpdf_pageInfoJSON(pdf, size) returns JSON data for the page
information, and fills in the return length. */
void* cpdf_pageInfoJSON(int, int*);

/* cpdf_markTrapped(pdf) marks a document as trapped. */
void cpdf_markTrapped(int);

/* cpdf_markUntrapped(pdf) marks a document as untrapped. */
void cpdf_markUntrapped(int);

/* cpdf_markTrappedXMP(pdf) marks a document as trapped in XMP metadata. */
void cpdf_markTrappedXMP(int);

/* cpdf_markUntrappedXMP(pdf) marks a document as untrapped in XMP metadata. */
void cpdf_markUntrappedXMP(int);

/* Document Layouts. */
enum cpdf_layout {
  cpdf_singlePage,
  cpdf_oneColumn,
  cpdf_twoColumnLeft,
  cpdf_twoColumnRight,
  cpdf_twoPageLeft,
  cpdf_twoPageRight
};

/* cpdf_setPageLayout(pdf, layout) sets the page layout for a document. */
void cpdf_setPageLayout(int, enum cpdf_layout);

enum cpdf_layout cpdf_getPageLayout(int);

/* Document page modes. */
enum cpdf_pageMode {
  cpdf_useNone,
  cpdf_useOutlines,
  cpdf_useThumbs,
  cpdf_useOC,
  cpdf_useAttachments
};

/* cpdf_setPageMode(pdf, mode) sets the page mode for a document. */
void cpdf_setPageMode(int, enum cpdf_pageMode);

/* cpdf_getPageMode(pdf) returns the page mode for a document. */
enum cpdf_pageMode cpdf_getPageMode(int);

/* cpdf_hideToolbar(pdf, flag) sets the hide toolbar flag. */
void cpdf_hideToolbar(int, int);

/* cpdf_getHideToolbar(pdf) gets the hide toolbar flag. */
int cpdf_getHideToolbar(int);

/* cpdf_hideMenubar(pdf, flag) sets the hide menu bar flag. */
void cpdf_hideMenubar(int, int);

/* cpdf_getHideMenubar(pdf) gets the hide menu bar flag. */
int cpdf_getHideMenubar(int);

/* cpdf_hideWindowUi(pdf, flag) sets the hide window UI flag. */
void cpdf_hideWindowUi(int, int);

/* cpdf_getHideWindowUi(pdf) gets the hide window UI flag. */
int cpdf_getHideWindowUi(int);

/* cpdf_fitWindow(pdf, flag) sets the fit window flag. */
void cpdf_fitWindow(int, int);

/* cpdf_getFitWindow(pdf) gets the fit window flag. */
int cpdf_getFitWindow(int);

/* cpdf_centerWindow(pdf, flag) sets the center window flag. */
void cpdf_centerWindow(int, int);

/* cpdf_getCenterWindow(pdf) gets the center window flag. */
int cpdf_getCenterWindow(int);

/* cpdf_displayDocTitle(pdf, flag) sets the display document title flag. */
void cpdf_displayDocTitle(int, int);

/* cpdf_getDisplayDocTitle(pdf) gets the display document title flag. */
int cpdf_getDisplayDocTitle(int);

/* cpdf_nonFullScreenPageMode(pdf, pagemode) sets the non full screen page
 * mode. */
void cpdf_nonFullScreenPageMode(int, enum cpdf_pageMode);

/* cpdf_getNonFullScreenPageMode(pdf) gets the non full screen page mode. */
enum cpdf_pageMode cpdf_getNonFullScreenPageMode(int);

/* cpdf_openAtPage(pdf, fit, pagenumber) sets the PDF to open, possibly with
 * zoom-to-fit, at the given page number. */
void cpdf_openAtPage(int, int, int);

/* cpdf_openAtPageCustom(pdf, destination) sets the PDF to open at the
 * destination described by the string. */
void cpdf_openAtPageCustom(int, char*);

/*
 * cpdf_setMetadataFromFile(pdf, filename) set the XMP metadata of a
 * document, given a file name.
 */
void cpdf_setMetadataFromFile(int, const char[]);

/*
 * cpdf_setMetadataFromByteArray(pdf, data, length) set the XMP metadata from
 * an array of bytes.
 */
void cpdf_setMetadataFromByteArray(int, void*, int);

/*
 * cpdf_getMetadata(pdf, length) returns the XMP metadata and fills in
 * length.
 */
void* cpdf_getMetadata(int, int*);

/* cpdf_removeMetadata(pdf) removes the XMP metadata from a document. */
void cpdf_removeMetadata(int);

/*
 * cpdf_createMetadata(pdf) builds fresh metadata as best it can from
 * existing metadata in the document.
 */
void cpdf_createMetadata(int);

/*
 * cpdf_setMetadataDate(pdf, date) sets the metadata date for a PDF. The date
 * is given in PDF date format -- cpdf will convert it to XMP format. The
 * date 'now' means now.
 */
void cpdf_setMetadataDate(int, const char[]);

/* Styles of page label */
enum cpdf_pageLabelStyle {
  cpdf_decimalArabic,    /* 1, 2, 3... */
  cpdf_uppercaseRoman,   /* I, II, III... */
  cpdf_lowercaseRoman,   /* i, ii, iii... */
  cpdf_uppercaseLetters, /* A, B, C... */
  cpdf_lowercaseLetters, /* a, b, c... */
  cpdf_noLabelPrefixOnly /* No number, just the prefix */
};

/*
 * Add page labels.
 *
 * cpdf_addPageLabels(pdf, style, prefix, startval, range, progress)
 *
 * The prefix is prefix text for each label. The range is the page range the
 * labels apply to. Startval is the number given to the first page of the
 * range (usually 1). If progress is true, the numbering continues across each
 * part of a range with gaps; otherwise each part restarts at startval.
 */
void cpdf_addPageLabels(int, enum cpdf_pageLabelStyle, const char[], int,
                        const char[], int);

/* cpdf_removePageLabels(pdf) removes the page labels from the document. */
void cpdf_removePageLabels(int);

/*
 * cpdf_getPageLabelStringForPage(pdf, page number) calculates the full label
 * string for a given page, and returns it.
 */
char* cpdf_getPageLabelStringForPage(int, int);

/*
 * A page label definition. It applies from startpage until the start page of
 * the next definition, or the end of the document.
 *
 * For example, a document might have five pages of introduction with roman
 * numerals, followed by the rest of the pages in decimal arabic, numbered from
 * one:
 *
 * style = cpdf_lowercaseRoman, prefix = "", startpage = 1, startvalue = 1
 * style = cpdf_decimalArabic, prefix = "", startpage = 6, startvalue = 1
 */
struct cpdf_pageLabel {
  enum cpdf_pageLabelStyle style; /* Style of numbering */
  char* prefix;                   /* Prefix text for each label */
  int startpage;                  /* First page to which it applies */
  int startvalue;                 /* Number given to that first page */
};

/* cpdf_getPageLabels(pdf, n) returns the page label definitions of a PDF,
 * filling in how many there are. Free the result with cpdf_free. */
struct cpdf_pageLabel* cpdf_getPageLabels(int, int*);

/* cpdf_compositionJSON(filesize, pdf, size) returns the composition data in
 * JSON format, filling in the return length. */
void* cpdf_compositionJSON(int, int, int*);

/* cpdf_setLanguage(pdf, language) sets the document's language, for example
 * "en-US". */
void cpdf_setLanguage(int, const char[]);

/* cpdf_getLanguage(pdf) returns the document's language, or "" if not set. */
char* cpdf_getLanguage(int);

/* cpdf_removeAllMetadata(pdf) removes all metadata streams from the document,
 * not just the document-level one. */
void cpdf_removeAllMetadata(int);

/* cpdf_addPageLabelsJSON(pdf, data, length) adds page labels given in the
 * JSON format used by "cpdf -print-page-labels-json". */
void cpdf_addPageLabelsJSON(int, void*, int);

/* cpdf_signatureInfoJSON(pdf, length) returns basic information about any
 * digital signatures in the document as a JSON array, and fills in its
 * length. */
void* cpdf_signatureInfoJSON(int, int*);

/* CHAPTER 12. File Attachments */

/*
 * cpdf_attachFile(filename, pdf) attaches a file to the pdf. It is attached
 * at document level.
 */
void cpdf_attachFile(const char[], int);

/*
 * cpdf_attachFileToPage(filename, pdf, pagenumber) attaches a file, given
 * its file name, pdf, and the page number to which it should be attached.
 */
void cpdf_attachFileToPage(const char[], int, int);

/*
 * cpdf_attachFileFromMemory(memory, length, filename, pdf) attaches from
 * memory, just like cpdf_attachFile.
 */
void cpdf_attachFileFromMemory(void*, int, const char[], int);

/*
 * cpdf_attachFileToPageFromMemory(memory, length, filename, pdf, pagenumber)
 * attaches from memory, just like cpdf_attachFileToPage.
 */
void cpdf_attachFileToPageFromMemory(void*, int, const char[], int, int);

/* Remove all page- and document-level attachments from a document. */
void cpdf_removeAttachedFiles(int);

/* An attachment. */
struct cpdf_attachment {
  char* name;         /* File name */
  int page;           /* Page number, or 0 if attached to the document */
  char* description;  /* Description, or "" if none */
  char* relationship; /* Associated file relationship e.g "Source", or "" */
  void* data;         /* The file's contents */
  int length;         /* Length of data in bytes */
};

/* cpdf_getAttachments(pdf, n) returns the page- and document-level
 * attachments of a PDF, including their data, filling in how many there are.
 * Free the result with cpdf_free. */
struct cpdf_attachment* cpdf_getAttachments(int, int*);

/* cpdf_attachFileExtended(filename, pdf, pagenumber, relationship,
 * description) attaches a file, with an optional associated file relationship
 * and description ("" for none). If pagenumber is zero, it is attached to the
 * document, otherwise to the given page. */
void cpdf_attachFileExtended(const char[], int, int, const char[],
                             const char[]);

/*
 * cpdf_attachmentsJSON(pdf, include_data, retlen) returns the attachments of
 * a PDF as JSON, in the format of cpdf -list-attached-files -json, including
 * their data if include_data is true. The return length is filled in.
 */
void* cpdf_attachmentsJSON(int, int, int*);

/*
 * cpdf_addAttachmentsJSON(pdf, data, length) adds attachments from JSON in
 * the format returned by cpdf_attachmentsJSON with include_data true. "Name"
 * and "Data" are required; "Page" (0 or absent = document-level),
 * "Description" and "Relationship" are optional.
 */
void cpdf_addAttachmentsJSON(int, void*, int);

/* CHAPTER 13. Images. */

/* An image. */
struct cpdf_image {
  int objnum;     /* Object number, or 0 for an inline image */
  char* pages;    /* Pages on which it is used, as a page range */
  char* name;     /* Name */
  int width;      /* Width in pixels */
  int height;     /* Height in pixels */
  int size;       /* Size of the image data in bytes */
  int bpc;        /* Bits per component */
  char* colspace; /* Colour space */
  char* filter;   /* Compression filter */
};

/* cpdf_getImages(pdf, inline, n) returns the images in a PDF, including
 * inline images if inline is true, filling in how many there are. Free the
 * result with cpdf_free. */
struct cpdf_image* cpdf_getImages(int, int, int*);

/* A use of an image on a page, and its resolution there. */
struct cpdf_imageResolution {
  int page;    /* Page number */
  char* name;  /* Image name */
  int xpixels; /* Width in pixels */
  int ypixels; /* Height in pixels */
  double xres; /* Horizontal resolution in dpi */
  double yres; /* Vertical resolution in dpi */
  int objnum;  /* Object number, or 0 for an inline image */
};

/* cpdf_getImageResolution(pdf, min_required_resolution, inline, n) returns
 * every use of an image whose resolution is below min_required_resolution
 * (so a very high value returns all uses), including inline images if inline
 * is true, filling in how many there are. Free the result with cpdf_free. */
struct cpdf_imageResolution* cpdf_getImageResolution(int, double, int, int*);

/* cpdf_imageResolutionJSON(pdf, length, min_required_resolution, inline) gets
 * image resolution data in JSON format, including inline images if inline is
 * true. */
void* cpdf_imageResolutionJSON(int, int*, double, int);

/* cpdf_imagesJSON(pdf, inline, length) gets image data in JSON format,
 * including inline images if inline is true. */
void* cpdf_imagesJSON(int, int, int*);

/* cpdf_extractImages(pdf, range, output_spec, merge_masks, inline) extracts
 * the images on pages in the range to files. output_spec is as for cpdf's
 * -extract-images -o, e.g "out/image%%%" to number them. If merge_masks is
 * true, soft masks are combined with their images. If inline is true, inline
 * images are extracted too. */
void cpdf_extractImages(int, const char[], const char[], int, int);

/* cpdf_extractSingleImage(pdf, objnum, filename, merge_masks) extracts the
 * image with the given object number (as returned by cpdf_imagesJSON) to the
 * given file (without extension). */
void cpdf_extractSingleImage(int, int, const char[], int);

/* cpdf_processImages(pdf, range, jpeg_quality, jpeg_quality_lossless,
 * jpeg2000_quality_lossless, onebppmethod, dpi_threshold, resample_factor,
 * jpeg_to_jpeg_scale, jpeg_to_jpeg_dpi, force) recompresses or resamples
 * images on pages in the range. Qualities are 0..100, with 101 meaning "do not
 * convert" for the lossless options. onebppmethod is "JBIG2",
 * "JBIG2Lossy", "CCITT", "CCITTG4" or "None". resample_factor is a percentage
 * (101 means do not resample) applied to images above dpi_threshold dpi (0
 * means all). jpeg_to_jpeg_scale (percentage, 100 = none) and
 * jpeg_to_jpeg_dpi (0 = none) rescale JPEGs. force processes images even if
 * the result is larger. Needs ImageMagick for most operations, and jbig2enc
 * for JBIG2; see cpdf_setToolPath. */
void cpdf_processImages(int, const char[], double, double, double, const char[],
                        double, double, double, double, int);

/* cpdf_rasterize(pdf, range, device, resolution) replaces pages in the range
 * with images of themselves, using Ghostscript. device is a Ghostscript
 * device, e.g "png16m", "png16malpha", "pnggray", "pngmono", "jpeg",
 * "jpeggray". Resolution is in dpi. */
void cpdf_rasterize(int, const char[], const char[], double);

/* cpdf_outputImages(pdf, range, output_spec, device, resolution) renders pages
 * in the range to image files using Ghostscript. output_spec is as for cpdf's
 * -output-image -o, e.g "out/page%%%.png". */
void cpdf_outputImages(int, const char[], const char[], const char[], double);

/* CHAPTER 14. Fonts. */

/* A use of a font on a page. */
struct cpdf_font {
  int page;       /* Page number */
  char* name;     /* Font name */
  char* type;     /* Font type, e.g "/TrueType" */
  char* encoding; /* Encoding */
};

/* cpdf_getFonts(pdf, n) returns the fonts used on each page of a PDF,
 * filling in how many there are. Free the result with cpdf_free. */
struct cpdf_font* cpdf_getFonts(int, int*);

/* cpdf_fontsJSON(pdf, size) returns JSON data for the font list, and fills
 * in the return length. */
void* cpdf_fontsJSON(int, int*);

/* cpdf_removeFonts(pdf) removes all font data from a file. */
void cpdf_removeFonts(int);

/*
 * cpdf_copyFont(from, to, range, pagenumber, fontname) copies the font with
 * the given resource name (e.g "/F0", as reported by cpdf_getFonts) from the
 * given page of the 'from' PDF to the pages in the range of the 'to' PDF. The
 * name may be a chain through Form XObjects, e.g "/X1/F0". The new font is
 * stored under its /BaseFont name. It is an error if the font is not found.
 */
void cpdf_copyFont(int, int, const char[], int, const char[]);

/* A font which is used but not embedded. */
struct cpdf_missingFont {
  int page;       /* Page number */
  char* name;     /* Resource name, e.g "/F0" */
  char* type;     /* Font type, e.g "/Type1" */
  char* basefont; /* Base font, e.g "/Helvetica" */
  char* encoding; /* Encoding, or "Built-in" */
};

/*
 * cpdf_getMissingFonts(pdf, range, n) returns the fonts used but not embedded
 * on the given pages, filling in how many there are. Free the result with
 * cpdf_free.
 */
struct cpdf_missingFont* cpdf_getMissingFonts(int, const char[], int*);

/*
 * cpdf_embedMissingFonts(infile, outfile) embeds missing fonts by running the
 * file through Ghostscript, writing the result to outfile. Set the path to gs
 * with cpdf_setToolPath("gs", ...) if it is not on the PATH.
 */
void cpdf_embedMissingFonts(const char[], const char[]);

/*
 * cpdf_extractFontFile(pdf, pagenumber, fontname, retlen) returns the
 * embedded font file of the given font on the given page, filling in its
 * length. The font is given by its resource name (e.g "/F0", or a chain
 * through Form XObjects, e.g "/X1/F0") or its base font name (e.g
 * "/Times-Italic"). It is an error if the font is not found or not embedded.
 */
void* cpdf_extractFontFile(int, int, const char[], int*);

/* An entry in a font's encoding table. */
struct cpdf_fontTableEntry {
  int code;          /* Character code, 0-255 */
  char* unicode;     /* Unicode codepoint in hex, e.g "0041", "" if unknown */
  char* utf8;        /* The character as UTF8, or "<nonprintable>" */
  char* unicodename; /* Unicode character name, e.g "LATIN CAPITAL LETTER A" */
  char* glyphname;   /* Glyph name, e.g "A" */
};

/*
 * cpdf_getFontTable(pdf, pagenumber, fontname, n) returns the encoding table
 * of the given font (named as for cpdf_extractFontFile) on the given page,
 * as cpdf -print-font-table does: an entry for each code which maps to a
 * glyph. It fills in how many entries there are. Free the result with
 * cpdf_free.
 */
struct cpdf_fontTableEntry* cpdf_getFontTable(int, int, const char[], int*);

/* CHAPTER 15. PDF and JSON */

/* Set the JSON output format. If true, the newer UTF8 format is used. Default:
 * false. */
void cpdf_JSONUTF8(int);

/* cpdf_outputJSON(filename, parse_content, no_stream_data, pdf) outputs a PDF
 * in JSON format to the given filename. If parse_content is true, page content
 * is parsed. If no_stream_data is true, all stream data is suppressed entirely.
 * */
void cpdf_outputJSON(const char[], int, int, int, int);

/* cpdf_outputJSONMemory(pdf, parse_content, no_stream_data,
 * decompress_streams, length) is like outputJSON, but it writes to a buffer in
 * memory. The length is filled in. */
void* cpdf_outputJSONMemory(int, int, int, int, int*);

/* Load a PDF from a JSON file given its filename. */
int cpdf_fromJSON(const char[]);

/* Load a PDF from a JSON file in memory, given the buffer and its length. */
int cpdf_fromJSONMemory(void*, int);

/* cpdf_pageContentJSON(pdf, range, length) returns the content of pages in
 * the range, interpreted, as JSON, and fills in its length. */
void* cpdf_pageContentJSON(int, const char[], int*);

/* CHAPTER 16. Optional Content Groups */

/* cpdf_getOCGList(pdf, n) returns the names of the optional content groups
 * in a PDF, filling in how many there are. Free the result with cpdf_free. */
char** cpdf_getOCGList(int, int*);

/* cpdf_OCGRename(pdf, from, to) will rename an optional content group. */
void cpdf_OCGRename(int, const char[], const char[]);

/* Ensure that every optional content group appears in the OCG order list. */
void cpdf_OCGOrderAll(int);

/* cpdf_OCGRemove(pdf) removes all optional content from a document. */
void cpdf_OCGRemove(int);

/* cpdf_OCGReplace(pdf, filename) replaces the optional content information of
 * a document with that from a JSON file in the format output by "cpdf
 * -ocg-list-json". */
void cpdf_OCGReplace(int, const char[]);

/* Coalesce optional content groups. For example, if we merge or stamp two
 * files both with an OCG called "Layer 1", we will have two different optional
 * content groups. This function will merge the two into a single optional
 * content group. */
void cpdf_OCGCoalesce(int);

/* CHAPTER 17. Creating New PDFs */

/* cpdf_blankDocument(width, height, num_pages) creates a blank document with
 * pages of the given width (in points), height (in points), and number of
 * pages.
 */
int cpdf_blankDocument(double, double, int);

/*
 * cpdf_blankDocumentPaper(papersize, num_pages) makes a blank document given
 * a page size and number of pages.
 */
int cpdf_blankDocumentPaper(enum cpdf_papersize, int);

/* cpdf_textToPDF(w, h, font, fontsize, r, g, b, margin, filename) typesets a
 * UTF8 text file ragged right on a page of size w * h in points in the given
 * font, font size and colour, with the given margin in points (negative for
 * the default). */
int cpdf_textToPDF(double, double, const char[], double, double, double, double,
                   double, const char[]);

/* cpdf_textToPDFMemory(w, h, font, fontsize, r, g, b, margin, data, length) is
 * as cpdf_textToPDF, but reading the text from memory. */
int cpdf_textToPDFMemory(double, double, const char[], double, double, double,
                         double, double, void*, int);

/* cpdf_textToPDFPaper(papersize, font, fontsize, r, g, b, margin, filename) is
 * as cpdf_textToPDF, but using a paper size. */
int cpdf_textToPDFPaper(int, const char[], double, double, double, double,
                        double, const char[]);

/* cpdf_textToPDFPaperMemory(papersize, font, fontsize, r, g, b, margin, data,
 * length) is as cpdf_textToPDFPaper, but reading the text from memory. */
int cpdf_textToPDFPaperMemory(int, const char[], double, double, double, double,
                              double, void*, int);

/* cpdf_fromPNG(filename) builds a PDF from a non-interlaced non-transparent
 * PNG. */
int cpdf_fromPNG(const char[]);

/* cpdf_fromPNGMemory(data, length) builds a PDF from a non-interlaced
 * non-transparent PNG. */
int cpdf_fromPNGMemory(void*, int);

/* cpdf_fromJPEG(filename) builds a PDF from a JPEG. */
int cpdf_fromJPEG(const char[]);

/* cpdf_fromJPEGMemory(data, length) builds a PDF from a JPEG. */
int cpdf_fromJPEGMemory(void*, int);

/* PDF/UA subformats */
enum cpdf_pdfuaSubformat {
  cpdf_PDFUA1, /* PDF/UA-1 */
  cpdf_PDFUA2  /* PDF/UA-2 */
};

/* cpdf_blankDocumentPDFUA(subformat, title, papersize, pages) creates a blank
 * PDF/UA document of the given subformat with the given title, paper size and
 * number of pages. */
int cpdf_blankDocumentPDFUA(enum cpdf_pdfuaSubformat, const char[],
                            enum cpdf_papersize, int);

/* cpdf_portfolio(pdf, filenames, relationships, descriptions, n) makes the
 * PDF into a PDF portfolio containing the n files given. relationships and
 * descriptions are arrays of n strings, any of which may be "", or may
 * themselves be NULL if none are required. */
void cpdf_portfolio(int, const char**, const char**, const char**, int);

/* CHAPTER 18. Drawing on PDFs */

/* cpdf_drawBegin sets up the drawing process. It must be called before any
 * other cpdf_draw* function. */
void cpdf_drawBegin(void);

/* cpdf_drawEnd(pdf, range) commits the drawing to the given PDF on pages in
 * the given range. */
void cpdf_drawEnd(int, const char[]);

/* cpdf_drawEndExtended(pdf, range, underneath, bates, filename) is the same as
 * cpdf_drawEnd, but provides the special parameters which may be required when
 * using cpdf_drawSText. */
void cpdf_drawEndExtended(int, const char[], int, int, char*);

/* cpdf_drawRect(x, y, w, h) adds a rectangle to the current path. */
void cpdf_drawRect(double, double, double, double);

/* cpdf_drawTo(x, y) moves the current point to (x, y). */
void cpdf_drawTo(double, double);

/* cpdf_drawLine(x, y) adds a line from the current point to (x, y) to the
 * current path. */
void cpdf_drawLine(double, double);

/* cpdf_drawBez(x1, y1, x2, y2, x3, y3) adds a bezier curve to the current
 * path. */
void cpdf_drawBez(double, double, double, double, double, double);

/* cpdf_drawBez23(x2, y2, x3, y3) add a bezier curve with (x1, y1) = current
 * point. */
void cpdf_drawBez23(double, double, double, double);

/* cpdf_drawBez13(x1, y1, x3, y3) add a bezier curve with (x3, y3) = new
 * current point. */
void cpdf_drawBez13(double, double, double, double);

/* cpdf_drawCircle(x, y, r) adds a circle to the current path. */
void cpdf_drawCircle(double, double, double);

/* cpdf_drawStroke() strokes the curent path, and clears it. */
void cpdf_drawStroke(void);

/* cpdf_drawFill() fills the current path with a non-zero winding rule, and
 * clears it. */
void cpdf_drawFill(void);

/* cpdf_drawFillEo() fills the current path with an even-odd winding rule, and
 * clears it. */
void cpdf_drawFillEo(void);

/* cpdf_drawStrokeFill() fills and then strokes the current path with a
 * non-zero winding rule, and clears it. */
void cpdf_drawStrokeFill(void);

/* cpdf_drawStrokeFillEo() fills and then strokes the current path with an even
 * odd winding rule, and clears it. */
void cpdf_drawStrokeFillEo(void);

/* cpdf_drawClose closes the current path by appending a straight line segment
 * from the current point to the starting point of the subpath. */
void cpdf_drawClose(void);

/* cpdf_drawClip uses the current path as a clipping region, using the non-zero
 * winding rule. */
void cpdf_drawClip(void);

/* cpdf_drawClipEo uses the current path as a clipping region, using the
 * even-odd winding rule. */
void cpdf_drawClipEo(void);

/* cpdf_drawStrokeColGrey(g) changes to a greyscale stroke colourspace and sets
 * the stroke colour. */
void cpdf_drawStrokeColGrey(double);

/* cpdf_drawStrokeColRGB(r, g, b) changes to an RGB stroke colourspace and sets
 * the stroke colour. */
void cpdf_drawStrokeColRGB(double, double, double);

/* cpdf_drawStrokeColCYMK(c, y, m, k) changes to a CYMK stroke colourspace and
 * sets the stroke colour. */
void cpdf_drawStrokeColCYMK(double, double, double, double);

/* cpdf_drawFillColGrey(g) changes to a greyscale fill colourspace and sets the
 * fill colour. */
void cpdf_drawFillColGrey(double);

/* cpdf_drawFillColRGB(r, g, b) changes to an RGB fill colourspace and sets the
 * fill colour. */
void cpdf_drawFillColRGB(double, double, double);

/* cpdf_drawFillColCYMK(c, y, m, k) changes to a CYMK fill colourspace and sets
 * the fill colour. */
void cpdf_drawFillColCYMK(double, double, double, double);

/* cpdf_drawThick(thickness) sets the line thickness. */
void cpdf_drawThick(double);

/* Line caps. */
enum cpdf_cap { cpdf_capButt, cpdf_capRound, cpdf_capSquare };

/* cpdf_drawCap(captype) sets the line cap. */
void cpdf_drawCap(enum cpdf_cap);

/* Line joins. */
enum cpdf_join { cpdf_joinMiter, cpdf_joinRound, cpdf_joinBevel };

/* cpdf_drawJoin(jointype) sets the line join type. */
void cpdf_drawJoin(enum cpdf_join);

/* cpdf_drawMiter(m) sets the miter limit. */
void cpdf_drawMiter(double);

/* cpdf_drawDash(dash description) sets the line dash style. */
void cpdf_drawDash(char*);

/* cpdf_drawPush() saves the current graphics state on the stack. */
void cpdf_drawPush(void);

/* cpdf_drawPop() restores the graphics state from the stack. */
void cpdf_drawPop(void);

/* cpdf_drawMatrix(a, b, c, d, e, f) appends the given matrix to the Current
 * Transformation Matrix. */
void cpdf_drawMatrix(double, double, double, double, double, double);

/* cpdf_drawMTrans(tx, ty) appends a translation by (tx, ty) to the Current
 * Transformation Matrix. */
void cpdf_drawMTrans(double, double);

/* cpdf_drawMRot(x, y, a) appends a rotation by a around (a, y) to the Current
 * Transformation Matrix. */
void cpdf_drawMRot(double, double, double);

/* cpdf_drawMScale(x, y, sx, sy) appends a scaling by (sx, sy) around (x, y) to
 * the Current Transformation Matrix. */
void cpdf_drawMScale(double, double, double, double);

/* cpdf_drawMShearX(x, y, a) appends an X shearing of angle a around (x, y) to
 * the Current Transformation Matrix. */
void cpdf_drawMShearX(double, double, double);

/* cpdf_drawMShearY(x, y, a) appends an Y shearing of angle a around (x, y) to
 * the Current Transformation Matrix. */
void cpdf_drawMShearY(double, double, double);

/* cpdf_drawXObjBBox(x, y, w, h) sets the XObject bounding box. */
void cpdf_drawXObjBBox(double, double, double, double);

/* cpdf_drawXObj(name) begins the storing of an XObject. */
void cpdf_drawXObj(char*);

/* cpdf_drawEndXObj() ends the storing of an XObject. */
void cpdf_drawEndXObj(void);

/* cpdf_drawUse(name) uses the named XObject. */
void cpdf_drawUse(char*);

/* cpdf_drawJPEG(name, filename) loads a JPEG from the given file, storing it
 * under the given name. */
void cpdf_drawJPEG(char*, char*);

/* cpdf_drawJPEGMemory(name, data, length) loads a JPEG from memory, storing
 * it under the given name. */
void cpdf_drawJPEGMemory(char*, void*, int);

/* cpdf_drawPNG(name, filename) loads a non-interlaced non-transparent
 * PNG from the given file, storing it under the given name. */
void cpdf_drawPNG(char*, char*);

/* cpdf_drawPNGMemory(name, data, length) loads a non-interlaced
 * non-transparent PNG from memory, storing it under the given name. */
void cpdf_drawPNGMemory(char*, void*, int);

/* cpdf_drawImage(name) draws a stored image. To draw at the expected size, it
 * is required to scale the Current Transformation Matrix by the width and
 * height of the image. */
void cpdf_drawImage(char*);

/* cpdf_drawFillOpacity(n) sets the fill opacity. */
void cpdf_drawFillOpacity(double);

/* cpdf_drawStrokeOpacity(n) sets the stroke opacity. */
void cpdf_drawStrokeOpacity(double);

/* cpdf_drawBT() begins a text section. */
void cpdf_drawBT(void);

/* cpdf_drawET() ends a text section. */
void cpdf_drawET(void);

/* cpdf_drawFont(fontname) sets the font. */
void cpdf_drawFont(char*);

/* cpdf_drawFontSize(n) sets the font size. */
void cpdf_drawFontSize(double);

/* cpdf_drawText(text) draws text. */
void cpdf_drawText(char*);

/* cpdf_drawSText(text) draws text with %Specials. You may need to use
 * cpdf_drawEndExtended instead of cpdf_drawEnd later, to provide the extra
 * information required. */
void cpdf_drawSText(char*);

/* cpdf_drawLeading(n) sets the leading. */
void cpdf_drawLeading(double);

/* cpdf_drawCharSpace(n) sets the character spacing. */
void cpdf_drawCharSpace(double);

/* cpdf_drawWordSpace(n) sets the word spacing. */
void cpdf_drawWordSpace(double);

/* cpdf_drawTextScale(n) sets the text scaling. */
void cpdf_drawTextScale(double);

/* cpdf_drawRenderMode(n) sets the text rendering mode. */
void cpdf_drawRenderMode(int);

/* cpdf_drawRise(n) sets the text rise. */
void cpdf_drawRise(double);

/* cpdf_drawNL() moves to the next line. */
void cpdf_drawNL(void);

/* cpdf_drawNewPage() moves to the next page, creating it if necessary, and
 * setting the range to just that new page. */
void cpdf_drawNewPage(void);

/* CHAPTER 19. Miscellaneous */

/*
 * cpdf_draft(pdf, range, boxes) removes images on the given pages, replacing
 * them with crossed boxes if 'boxes' is true.
 */
void cpdf_draft(int, const char[], int);

/*
 * cpdf_removeAllText(pdf, range) removes all text from the given pages in a
 * given document.
 */
void cpdf_removeAllText(int, const char[]);

/* cpdf_blackText(pdf, range) blackens all text on the given pages. */
void cpdf_blackText(int, const char[]);

/* cpdf_blackLines(pdf, range) blackens all lines on the given pages. */
void cpdf_blackLines(int, const char[]);

/* cpdf_blackFills(pdf, range) blackens all fills on the given pages. */
void cpdf_blackFills(int, const char[]);

/*
 * cpdf_revealText(pdf, range) reveals hidden text on the given pages, such
 * as the invisible text layer of an OCR'd scan, by removing all text
 * rendering mode operators, so text is drawn in the default (fill) mode.
 */
void cpdf_revealText(int, const char[]);

/*
 * cpdf_getSpotColours(pdf, n) returns the names of the separation (spot)
 * colours used in a PDF, without duplicates, filling in how many there are.
 * Free the result with cpdf_free.
 */
char** cpdf_getSpotColours(int, int*);

/*
 * cpdf_thinLines(pdf, range, min_thickness) thickens every line less than
 * min_thickness to min_thickness. Thickness given in points.
 */
void cpdf_thinLines(int, const char[], double);

/* cpdf_copyId(from, to) copies the /ID from one document to another. */
void cpdf_copyId(int, int);

/* cpdf_removeId(pdf) removes a document's /ID. */
void cpdf_removeId(int);

/* cpdf_setVersion(pdf, version) sets the minor version number of a document. */
void cpdf_setVersion(int, int);

/* cpdf_setFullVersion(pdf, major_version, minor_version) sets the full version
 * number of a document. */
void cpdf_setFullVersion(int, int, int);

/*
 * cpdf_removeDictEntry(pdf, key) removes any dictionary entry with the given
 * key anywhere in the document.
 */
void cpdf_removeDictEntry(int, const char[]);

/* cpdf_removeDictEntrySearch(pdf, key, seachterm) removes any dictionary entry
 * with the given key whose value matches the given search term. */
void cpdf_removeDictEntrySearch(int, const char[], const char[]);

/* cpdf_replaceDictEntry(pdf, key, newvalue) replaces the value associated with
 * the given key. */
void cpdf_replaceDictEntry(int, const char[], const char[]);

/* cpdf_replaceDictEntry(pdf, key, newvalue, searchterm) replaces the value
 * associated with the given key if the existing value matches the search term.
 */
void cpdf_replaceDictEntrySearch(int, const char[], const char[], const char[]);

/* cpdf_getDictEntries(pdf, key, length) returns a JSON array containing any
 * and all values associated with the given key, and fills in its length. */
void* cpdf_getDictEntries(int, const char[], int*);

/*
 * cpdf_removeClipping(pdf, range) removes all clipping from pages in the
 * given range.
 */
void cpdf_removeClipping(int, const char[]);

/* The following functions remove various parts of a document:
 * cpdf_removeJavaScript(pdf) removes all JavaScript.
 * cpdf_removeArticleThreads(pdf) removes article threads.
 * cpdf_removePagePiece(pdf) removes page piece dictionaries.
 * cpdf_removeSearchIndex(pdf) removes any search index.
 * cpdf_removeOutputIntents(pdf) removes output intents.
 * cpdf_removeWebCapture(pdf) removes web capture information.
 * cpdf_removeProcsets(pdf) removes procedure sets.
 * cpdf_removeAcroForm(pdf) removes the interactive form and its fields.
 * cpdf_removeThumbnails(pdf) removes page thumbnails.
 * cpdf_removePageComments(pdf) removes comments in page content streams. */
void cpdf_removeJavaScript(int);
void cpdf_removeArticleThreads(int);
void cpdf_removePagePiece(int);
void cpdf_removeSearchIndex(int);
void cpdf_removeOutputIntents(int);
void cpdf_removeWebCapture(int);
void cpdf_removeProcsets(int);
void cpdf_removeAcroForm(int);
void cpdf_removeThumbnails(int);
void cpdf_removePageComments(int);

/* cpdf_containsJavaScript(pdf) returns true if the document contains
 * JavaScript. */
int cpdf_containsJavaScript(int);

/* cpdf_sanitize(pdf) removes attachments, JavaScript, metadata, link
 * annotations, thumbnails, page comments and invisible text, and blanks the
 * document information dictionary. */
void cpdf_sanitize(int);

/* cpdf_removeMarkedContent(pdf, range) removes marked content from pages in
 * the range. */
void cpdf_removeMarkedContent(int, const char[]);

/* Object specifications for the following functions are as for cpdf's -obj:
 * an object number e.g "4", a chain of keys from the trailer e.g
 * "/Root/Pages", from an object number e.g "4/Resources", or from a page
 * e.g "P1/Contents". */

/* cpdf_getObjJSON(pdf, objspec, length) returns the object in JSON format and
 * fills in its length. */
void* cpdf_getObjJSON(int, const char[], int*);

/* cpdf_replaceObj(pdf, chain, json) replaces the object at the given chain of
 * keys from the trailer, e.g "/Root/PageMode", with the one given in CPDFJSON
 * format, e.g "{\"N\": \"/UseThumbs\"}" for a name. */
void cpdf_replaceObj(int, const char[], const char[]);

/* cpdf_removeObj(pdf, objnum) removes the object with the given number, given
 * as a string e.g "4". */
void cpdf_removeObj(int, const char[]);

/* cpdf_extractStream(pdf, objspec, decompress, length) returns the data of a
 * stream object, optionally decompressed, and fills in its length. */
void* cpdf_extractStream(int, const char[], int, int*);

/* cpdf_replaceStream(pdf, objspec, filename) replaces the data of a stream
 * object with the contents of the given file. */
void cpdf_replaceStream(int, const char[], const char[]);

/* CHAPTER 20. Accessibility (PDF/UA) */

/* cpdf_verifyJSON(pdf, test, length) runs the PDF/UA-1 Matterhorn protocol
 * tests, or only the named one (e.g "01-005") if test is not "", returning
 * failures as a JSON array, and filling in its length. */
void* cpdf_verifyJSON(int, const char[], int*);

/* cpdf_markAs(pdf, subformat) marks the document as conforming to PDF/UA-1 or
 * PDF/UA-2. It does not check conformance. */
void cpdf_markAs(int, enum cpdf_pdfuaSubformat);

/* cpdf_removeMark(pdf) removes any PDF/UA conformance mark. */
void cpdf_removeMark(int);

/* cpdf_extractStructTree(pdf, length) returns the structure tree as JSON, and
 * fills in its length. */
void* cpdf_extractStructTree(int, int*);

/* cpdf_replaceStructTree(pdf, data, length) replaces the structure tree with
 * one, edited, from cpdf_extractStructTree. */
void cpdf_replaceStructTree(int, void*, int);

/* cpdf_removeStructTree(pdf) removes the whole structure tree. */
void cpdf_removeStructTree(int);

/* cpdf_markAsArtifact(pdf) marks all page content as artifact. */
void cpdf_markAsArtifact(int);

/* CHAPTER 21. Redaction */

/*
 * Redaction is controlled by settings which persist between calls until
 * changed or reset with cpdf_redactReset.
 */

/* cpdf_redactReset() restores the default redaction settings. */
void cpdf_redactReset(void);

/* cpdf_redactSetSpecs(text, images, inline_images, vectors, annotations) sets
 * what happens to each kind of content within the redacted area. Each is
 * "leave", or "remove" or "chop" optionally followed by ",touches",
 * ",encloses" or ",covers<n>" (n a percentage 0..99) e.g "remove,encloses".
 * Defaults: text "remove,covers25", others "leave". */
void cpdf_redactSetSpecs(const char[], const char[], const char[], const char[],
                         const char[]);

/* cpdf_redactSetLinkSpecs(bookmarks, links, structure) sets what happens to
 * bookmarks and links ("leave", "remove,touches" or "remove,page") and to the
 * structure tree ("leave", "remove,innermost", "remove,containing" or
 * "remove,all"). Defaults: all "leave". */
void cpdf_redactSetLinkSpecs(const char[], const char[], const char[]);

/* cpdf_redactSetAppearance(show, r, g, b, outline, opacity, linewidth,
 * underneath) sets whether and how redacted areas are drawn: colour, whether
 * outlined (with line width) rather than filled, opacity, and whether
 * underneath the remaining content. Defaults: show, black, filled, opacity 1,
 * linewidth 1, not underneath. */
void cpdf_redactSetAppearance(int, double, double, double, int, double, double,
                              int);

/* cpdf_redactSetInvert(invert) redacts everything outside the shapes rather
 * than inside. Default: false. */
void cpdf_redactSetInvert(int);

/* cpdf_redactSetApplyAppearance(b) uses the appearance from redaction
 * annotations when applying them. Default: false. */
void cpdf_redactSetApplyAppearance(int);

/* cpdf_redactSetSanitize(b) additionally sanitizes the document (see
 * cpdf_sanitize) after redacting. Default: false. */
void cpdf_redactSetSanitize(int);

/* cpdf_redactPages(pdf, range) redacts the whole of each page in the range. */
void cpdf_redactPages(int, const char[]);

/* cpdf_redactShape(pdf, range, rectangles) redacts the given rectangles on
 * each page in the range. Rectangles are as for cpdf's -redact-shape e.g "100
 * 100 200 300" (x y w h) or several separated by semicolons. */
void cpdf_redactShape(int, const char[], const char[]);

/* cpdf_redactApply(pdf, range) applies the redaction annotations on pages in
 * the range. */
void cpdf_redactApply(int, const char[]);

/* cpdf_redactApplyType(pdf, range, subtype) applies annotations of another
 * subtype, e.g "Square" or "Highlight", as redactions. */
void cpdf_redactApplyType(int, const char[], const char[]);

/* cpdf_showBoundingBoxes(pdf, range) draws the bounding boxes of page content
 * on pages in the range, which can help in choosing redaction shapes. */
void cpdf_showBoundingBoxes(int, const char[]);
