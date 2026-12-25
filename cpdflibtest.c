/* Uses every function in cpdflibwrapper.h */
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "cpdflibwrapper.h"

void prerr(void) {
  if (cpdf_lastError > 0)
    printf("(%i | %s)\n", cpdf_lastError, cpdf_lastErrorString);
  cpdf_clearError();
}

int main(int argc, char** argv) {
  /* CHAPTER 0. Preliminaries */
  printf("***** CHAPTER 0. Preliminaries\n");
  printf("---cpdf_startup()\n");
  cpdf_startup(argv);
  prerr();
  printf("---cpdf_version()\n");
  printf("version = %s\n", cpdf_version());
  prerr();
  printf("---cpdf_setFast()\n");
  cpdf_setFast();
  prerr();
  printf("---cpdf_setSlow()\n");
  cpdf_setSlow();
  prerr();
  printf("---cpdf_embedStd14()\n");
  cpdf_embedStd14(true);
  prerr();
  printf("---cpdf_embedStd14Dir()\n");
  cpdf_embedStd14Dir("fonts");
  prerr();
  printf("---cpdf_setKern()\n");
  cpdf_setKern(true);
  prerr();
  printf("---cpdf_JSONUTF8()\n");
  cpdf_JSONUTF8(true);
  prerr();
  printf("---cpdf_clearError()\n");
  cpdf_clearError();
  prerr();

  /* CHAPTER 1. Basics */
  printf("***** CHAPTER 1. Basics\n");
  printf("---cpdf_fromFile()\n");
  int f = cpdf_fromFile("cpdflibmanual.pdf", "");
  prerr();
  printf("---cpdf_fromFileLazy()\n");
  int f2 = cpdf_fromFileLazy("cpdflibmanual.pdf", "");
  prerr();
  int buflen;
  printf("---cpdf_toMemory()\n");
  void* buf = cpdf_toMemory(f, false, false, &buflen);
  printf("---cpdf_fromMemory()\n");
  int frommem = cpdf_fromMemory(buf, buflen, "");
  cpdf_toFile(frommem, "testoutputs/01fromMemory.pdf", false, false);
  prerr();
  printf("---cpdf_fromMemoryLazy()\n");
  int frommemlazy = cpdf_fromMemoryLazy(buf, buflen, "");
  prerr();
  cpdf_toFile(frommemlazy, "testoutputs/01fromMemoryLazy.pdf", false, false);
  cpdf_deletePdf(f);
  prerr();
  cpdf_replacePdf(f2, frommem);
  prerr();
  printf("---cpdf_enumeratePDFs()\n");
  int numpdfs;
  int* pdfkeys = cpdf_enumeratePDFs(&numpdfs);
  prerr();
  printf("There are %i PDFs\n", numpdfs);
  cpdf_free(pdfkeys);
  printf("---cpdf_ptOfIn()\n");
  printf("One inch is %f points\n", cpdf_ptOfIn(1.0));
  prerr();
  printf("---cpdf_ptOfCm()\n");
  printf("One centimetre is %f points\n", cpdf_ptOfCm(1.0));
  prerr();
  printf("---cpdf_ptOfMm()\n");
  printf("One millimetre is %f points\n", cpdf_ptOfMm(1.0));
  prerr();
  printf("---cpdf_inOfPt()\n");
  printf("One point is %f inches\n", cpdf_inOfPt(1.0));
  prerr();
  printf("---cpdf_cmOfPt()\n");
  printf("One point is %f centimetres\n", cpdf_cmOfPt(1.0));
  prerr();
  printf("---cpdf_mmOfPt()\n");
  printf("One point is %f millimetres\n", cpdf_mmOfPt(1.0));
  prerr();
  printf("---cpdf_parsePagespec()\n");
  int npages;
  int* pages = cpdf_parsePagespec(f2, "1-3,end", &npages);
  prerr();
  printf("1-3,end is");
  for (int x = 0; x < npages; x++) printf(" %i", pages[x]);
  printf("\n");
  cpdf_free(pages);
  printf("---cpdf_validatePagespec()\n");
  printf("Validating 1-3,end: %i\n", cpdf_validatePagespec("1-3,end"));
  printf("Validating 1-3,,: %i\n", cpdf_validatePagespec("1-3,,"));
  prerr();
  printf("---cpdf_pages()\n");
  printf("Pages = %i\n", cpdf_pages(f2));
  prerr();
  printf("---cpdf_pagesFast()\n");
  printf("Pages = %i\n", cpdf_pagesFast("", "cpdflibmanual.pdf"));
  prerr();
  printf("---cpdf_toFile()\n");
  int fout = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_toFile(fout, "testoutputs/01tofile.pdf", false, false);
  prerr();
  printf("---cpdf_toFile() linearized\n");
  cpdf_toFile(fout, "testoutputs/01tofilelinearized.pdf", true, false);
  prerr();
  printf("islinearized:%i\n",
         cpdf_isLinearized("testoutputs/01tofilelinearized.pdf"));
  printf("---cpdf_toMemory() linearized\n");
  int linlen;
  void* linbuf = cpdf_toMemory(fout, true, false, &linlen);
  prerr();
  int linpdf = cpdf_fromMemory(linbuf, linlen, "");
  prerr();
  printf("Pages = %i\n", cpdf_pages(linpdf));
  cpdf_deletePdf(linpdf);
  cpdf_free(linbuf);
  printf("---cpdf_toFileEncrypted() linearized\n");
  int linperms = cpdf_noEdit;
  int linenc = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_toFileEncrypted(linenc, cpdf_aes256bitisotrue, &linperms, 1, "owner",
                       "user", true, false,
                       "testoutputs/01tofilelinearizedencrypted.pdf");
  prerr();
  printf("islinearized:%i\n",
         cpdf_isLinearized("testoutputs/01tofilelinearizedencrypted.pdf"));
  cpdf_deletePdf(linenc);
  prerr();
  printf("---cpdf_toFileExt()\n");
  cpdf_toFileExt(fout, "testoutputs/01tofileext.pdf", false, true, true, true,
                 true);
  cpdf_deletePdf(f2);
  cpdf_deletePdf(fout);
  prerr();
  int f3 = cpdf_fromFile("cpdflibmanual.pdf", "");
  printf("---cpdf_isEncrypted()\n");
  printf("isencrypted:%i\n", cpdf_isEncrypted(f3));
  prerr();
  printf("---cpdf_isLinearized()\n");
  printf("islinearized:%i\n", cpdf_isLinearized("cpdflibmanual.pdf"));
  prerr();
  printf("---cpdf_hasObjectStreams()\n");
  printf("hasObjectStreams:%i\n", cpdf_hasObjectStreams(f3));
  prerr();
  /* FIXME move this stuff to Chapter 11 */
  printf("---cpdf_id1()\n");
  printf("id1:%s\n", cpdf_id1(f3));
  prerr();
  printf("---cpdf_id2()\n");
  printf("id2:%s\n", cpdf_id2(f3));
  prerr();
  printf("---cpdf_hasAcroForm()\n");
  printf("hasAcroForm:%i\n", cpdf_hasAcroForm(f3));
  prerr();
  printf("---cpdf_getSubformats()\n");
  int numsubs;
  char** subs = cpdf_getSubformats(f3, &numsubs);
  printf("n subformats: %i\n", numsubs);
  prerr();
  for (int x = 0; x < numsubs; x++) {
    printf("Subformat: %s\n", subs[x]);
  };
  cpdf_free(subs);
  printf("---cpdf_toFileEncrypted()\n");
  int permissions = {cpdf_noEdit};
  int encmethod = cpdf_pdf40bit;
  cpdf_toFileEncrypted(f3, encmethod, &permissions, 1, "owner", "user", false,
                       false, "testoutputs/01encrypted.pdf");
  prerr();
  printf("---cpdf_toFileEncryptedExt()\n");
  cpdf_toFileEncryptedExt(f3, encmethod, &permissions, 1, "owner", "user",
                          false, false, true, true, true,
                          "testoutputs/01encryptedext.pdf");
  prerr();
  cpdf_deletePdf(f3);
  int pdfenc = cpdf_fromFile("testoutputs/01encrypted.pdf", "user");
  printf("---cpdf_hasPermission()\n");
  printf("Haspermission %i, %i\n", cpdf_hasPermission(pdfenc, cpdf_noEdit),
         cpdf_hasPermission(pdfenc, cpdf_noCopy));
  prerr();
  printf("---cpdf_encryptionKind()\n");
  printf("encryption kind is %i\n", cpdf_encryptionKind(pdfenc));
  prerr();
  printf("---cpdf_decryptPdf()\n");
  cpdf_decryptPdf(pdfenc, "user");
  prerr();
  printf("---cpdf_decryptPdfOwner()\n");
  int pdfenc3 = cpdf_fromFile("testoutputs/01encrypted.pdf", "");
  cpdf_decryptPdfOwner(pdfenc3, "owner");
  prerr();
  cpdf_deletePdf(frommemlazy);
  cpdf_deletePdf(pdfenc);
  cpdf_deletePdf(pdfenc3);

  /* CHAPTER 2. Merging and Splitting */
  printf("***** CHAPTER 2. Merging and Splitting\n");
  int mergepdf = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pdfs[] = {mergepdf, mergepdf, mergepdf};
  printf("---cpdf_mergeSimple()\n");
  int merged = cpdf_mergeSimple(pdfs, 3);
  prerr();
  cpdf_toFile(merged, "testoutputs/02merged.pdf", false, false);
  printf("---cpdf_merge()\n");
  int merged2 = cpdf_merge(pdfs, 3, false, false);
  prerr();
  cpdf_toFile(merged2, "testoutputs/02merged2.pdf", false, false);
  const char* ranges[] = {"all", "all", "all"};
  printf("---cpdf_mergeSame()\n");
  int merged3 = cpdf_mergeSame(pdfs, 3, false, false, ranges);
  prerr();
  cpdf_toFile(merged3, "testoutputs/02merged3.pdf", false, false);
  printf("---cpdf_selectPages()\n");
  const char* range_select = "1-3";
  int selected = cpdf_selectPages(mergepdf, range_select);
  prerr();
  cpdf_toFile(selected, "testoutputs/02selected.pdf", false, false);
  cpdf_deletePdf(mergepdf);
  cpdf_deletePdf(merged);
  cpdf_deletePdf(merged2);
  cpdf_deletePdf(merged3);
  cpdf_deletePdf(selected);
  printf("---cpdf_splitOnBookmarks()\n");
  int splitpdf = cpdf_fromFile("cpdflibmanual.pdf", "");
  int n_split;
  int* splits = cpdf_splitOnBookmarks(splitpdf, 0, &n_split);
  prerr();
  printf("Split into %i documents\n", n_split);
  for (int x = 0; x < n_split; x++) {
    if (x < 3) printf("Document %i has %i pages\n", x, cpdf_pages(splits[x]));
    cpdf_deletePdf(splits[x]);
  }
  cpdf_free(splits);
  cpdf_deletePdf(splitpdf);

  /* CHAPTER 3. Pages */
  printf("***** CHAPTER 3. Pages\n");
  int pagespdf1 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf2 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf3 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf4 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf5 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf6 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf7 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf8 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf9 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf10 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf11 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf12 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf13 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf14 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf15 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf16 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf17 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf18 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pagespdf19 = cpdf_fromFile("cpdflibmanual.pdf", "");
  const char* r3 = "all";
  printf("---cpdf_scalePages()\n");
  cpdf_scalePages(pagespdf1, r3, 1.5, 1.8);
  prerr();
  cpdf_toFile(pagespdf1, "testoutputs/03scalepages.pdf", false, false);
  printf("---cpdf_scaleToFit()\n");
  cpdf_scaleToFit(pagespdf2, r3, 1.5, 1.8, 0.9, 0);
  prerr();
  cpdf_toFile(pagespdf2, "testoutputs/03scaletofit.pdf", false, false);
  printf("---cpdf_scaleToFitPaper()\n");
  cpdf_scaleToFitPaper(pagespdf3, r3, cpdf_a4portrait, 0.8, 0);
  prerr();
  cpdf_toFile(pagespdf3, "testoutputs/03scaletofitpaper.pdf", false, false);
  printf("---cpdf_scaleToFitPaper() with rotation\n");
  int rotatepdf = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_scaleToFitPaper(rotatepdf, r3, cpdf_a4landscape, 1.0, 90);
  prerr();
  cpdf_toFile(rotatepdf, "testoutputs/03scaletofitrotate.pdf", false, false);
  printf("Page 1 rotation is now %i\n", cpdf_getPageRotation(rotatepdf, 1));
  printf("---cpdf_scaleToFit() with a bad rotation\n");
  cpdf_scaleToFit(rotatepdf, r3, 100, 100, 1.0, 45);
  prerr();
  cpdf_deletePdf(rotatepdf);
  printf("---cpdf_scaleContents()\n");
  struct cpdf_position p = {
      .cpdf_anchor = cpdf_topLeft, .cpdf_coord1 = 20, .cpdf_coord2 = 20};
  cpdf_scaleContents(pagespdf4, r3, p, 2.0);
  prerr();
  cpdf_toFile(pagespdf4, "testoutputs/03scalecontents.pdf", false, false);
  printf("---cpdf_shiftContents()\n");
  cpdf_shiftContents(pagespdf5, r3, 1.5, 1.25);
  prerr();
  cpdf_toFile(pagespdf5, "testoutputs/03shiftcontents.pdf", false, false);
  printf("---cpdf_shiftBoxes()\n");
  cpdf_shiftBoxes(pagespdf5, r3, 100, 100);
  prerr();
  cpdf_toFile(pagespdf5, "testoutputs/03shiftboxes.pdf", false, false);
  printf("---cpdf_rotate()\n");
  cpdf_rotate(pagespdf6, r3, 90);
  prerr();
  cpdf_toFile(pagespdf6, "testoutputs/03rotate.pdf", false, false);
  printf("---cpdf_rotateBy()\n");
  cpdf_rotateBy(pagespdf7, r3, 90);
  prerr();
  cpdf_toFile(pagespdf7, "testoutputs/03rotateby.pdf", false, false);
  printf("---cpdf_rotateContents()\n");
  cpdf_rotateContents(pagespdf8, r3, 35.0);
  prerr();
  cpdf_toFile(pagespdf8, "testoutputs/03rotatecontents.pdf", false, false);
  printf("---cpdf_upright()\n");
  cpdf_upright(pagespdf9, r3);
  prerr();
  cpdf_toFile(pagespdf9, "testoutputs/03upright.pdf", false, false);
  printf("---cpdf_hFlip()\n");
  cpdf_hFlip(pagespdf10, r3);
  prerr();
  cpdf_toFile(pagespdf10, "testoutputs/03hflip.pdf", false, false);
  printf("---cpdf_vFlip()\n");
  cpdf_vFlip(pagespdf11, r3);
  prerr();
  cpdf_toFile(pagespdf11, "testoutputs/03vflip.pdf", false, false);
  printf("---cpdf_crop()\n");
  cpdf_crop(pagespdf12, r3, 0.0, 0.0, 400.0, 500.0);
  prerr();
  cpdf_toFile(pagespdf12, "testoutputs/03crop.pdf", false, false);
  printf("---cpdf_trimMarks()\n");
  cpdf_trimMarks(pagespdf13, r3);
  prerr();
  cpdf_toFile(pagespdf13, "testoutputs/03trim_marks.pdf", false, false);
  printf("---cpdf_showBoxes()\n");
  cpdf_showBoxes(pagespdf14, r3);
  prerr();
  cpdf_toFile(pagespdf14, "testoutputs/03show_boxes.pdf", false, false);
  printf("---cpdf_hardBox()\n");
  cpdf_hardBox(pagespdf15, r3, "/MediaBox");
  prerr();
  cpdf_toFile(pagespdf15, "testoutputs/03hard_box.pdf", false, false);
  printf("---cpdf_copyBox()\n");
  int copyboxpdf = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_setCropBox(copyboxpdf, r3, 50, 400, 50, 400);
  cpdf_copyBox(copyboxpdf, r3, "/CropBox", "/TrimBox", false);
  prerr();
  double tminx, tmaxx, tminy, tmaxy;
  cpdf_getTrimBox(copyboxpdf, 1, &tminx, &tmaxx, &tminy, &tmaxy);
  printf("Trim box is now %f %f %f %f\n", tminx, tmaxx, tminy, tmaxy);
  cpdf_toFile(copyboxpdf, "testoutputs/03copybox.pdf", false, false);
  cpdf_deletePdf(copyboxpdf);
  printf("---cpdf_removeCrop()\n");
  cpdf_removeCrop(pagespdf16, r3);
  prerr();
  cpdf_toFile(pagespdf16, "testoutputs/03remove_crop.pdf", false, false);
  printf("---cpdf_removeTrim()\n");
  cpdf_removeTrim(pagespdf17, r3);
  prerr();
  cpdf_toFile(pagespdf17, "testoutputs/03remove_trim.pdf", false, false);
  printf("---cpdf_removeArt()\n");
  cpdf_removeArt(pagespdf18, r3);
  prerr();
  cpdf_toFile(pagespdf18, "testoutputs/03remove_art.pdf", false, false);
  printf("---cpdf_removeBleed()\n");
  cpdf_removeBleed(pagespdf19, r3);
  prerr();
  cpdf_toFile(pagespdf19, "testoutputs/03remove_bleed.pdf", false, false);
  cpdf_deletePdf(pagespdf1);
  cpdf_deletePdf(pagespdf2);
  cpdf_deletePdf(pagespdf3);
  cpdf_deletePdf(pagespdf4);
  cpdf_deletePdf(pagespdf5);
  cpdf_deletePdf(pagespdf6);
  cpdf_deletePdf(pagespdf7);
  cpdf_deletePdf(pagespdf8);
  cpdf_deletePdf(pagespdf9);
  cpdf_deletePdf(pagespdf10);
  cpdf_deletePdf(pagespdf11);
  cpdf_deletePdf(pagespdf12);
  cpdf_deletePdf(pagespdf13);
  cpdf_deletePdf(pagespdf14);
  cpdf_deletePdf(pagespdf15);
  cpdf_deletePdf(pagespdf16);
  cpdf_deletePdf(pagespdf17);
  cpdf_deletePdf(pagespdf18);
  cpdf_deletePdf(pagespdf19);

  /* CHAPTER 4. Encryption */
  /* Encryption covered under Chapter 1 in cpdflib. */

  /* CHAPTER 5. Compression */
  printf("***** CHAPTER 5. Compression\n");
  int tocompress = cpdf_fromFile("cpdflibmanual.pdf", "");
  printf("---cpdf_compress()\n");
  cpdf_compress(tocompress);
  prerr();
  cpdf_toFile(tocompress, "testoutputs/05compressed.pdf", false, false);
  printf("---cpdf_decompress()\n");
  cpdf_decompress(tocompress);
  prerr();
  cpdf_toFile(tocompress, "testoutputs/05decompressed.pdf", false, false);
  printf("---cpdf_squeezeInMemory()\n");
  cpdf_squeezeInMemory(tocompress);
  cpdf_toFile(tocompress, "testoutputs/05squeezedinmemory.pdf", false, false);
  prerr();
  cpdf_deletePdf(tocompress);

  /* CHAPTER 6. Bookmarks */
  printf("***** CHAPTER 6. Bookmarks\n");
  int markspdf = cpdf_fromFile("cpdflibmanual.pdf", "");
  printf("---cpdf_getBookmarks()\n");
  int n_marks;
  struct cpdf_bookmark* marks = cpdf_getBookmarks(markspdf, &n_marks);
  prerr();
  printf("There are %i bookmarks\n", n_marks);
  for (int x = 0; x < 1; x++) {
    printf(
        "Bookmark at level %i points to page %i and has text \"%s\" and open "
        "%i\n",
        marks[x].level, marks[x].page, marks[x].text, marks[x].open);
  }
  cpdf_free(marks);
  printf("---cpdf_setBookmarks()\n");
  struct cpdf_bookmark newmarks[] = {{0, 20, "New bookmark!", true}};
  cpdf_setBookmarks(markspdf, newmarks, 1);
  prerr();
  cpdf_toFile(markspdf, "testoutputs/06newmarks.pdf", false, false);
  prerr();
  cpdf_deletePdf(markspdf);
  printf("---cpdf_getBookmarksJSON()\n");
  int marksjson = cpdf_fromFile("cpdflibmanual.pdf", "");
  int markslength;
  void* marksdata = cpdf_getBookmarksJSON(marksjson, false, &markslength);
  printf("Contains %i bytes of data\n", markslength);
  printf("---cpdf_setBookmarksJSON()\n");
  cpdf_setBookmarksJSON(marksjson, marksdata, markslength);
  cpdf_toFile(marksjson, "testoutputs/06jsonmarks.pdf", false, false);
  printf("---cpdf_tableOfContents()\n");
  int tocfile = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_loadFont("A", "testinputs/NotoSans-Black.ttf");
  cpdf_tableOfContents(tocfile, "A", 12.0, "Table of Contents", false, true);
  cpdf_toFile(tocfile, "testoutputs/06toc.pdf", false, false);
  printf("---cpdf_bookmarksOpenToLevel()\n");
  cpdf_bookmarksOpenToLevel(tocfile, 1);
  prerr();
  int n_opened;
  struct cpdf_bookmark* opened = cpdf_getBookmarks(tocfile, &n_opened);
  int n_open = 0;
  for (int x = 0; x < n_opened; x++)
    if (opened[x].open) n_open++;
  printf("%i of %i bookmarks are now open\n", n_open, n_opened);
  cpdf_free(opened);
  cpdf_deletePdf(tocfile);
  cpdf_deletePdf(marksjson);

  /* CHAPTER 7. Presentations */
  /* Not included in the library version */

  /* CHAPTER 8. Logos, Watermarks and Stamps */
  printf("***** CHAPTER 8. Logos, Watermarks and Stamps\n");
  struct cpdf_position textpos = {
      .cpdf_anchor = cpdf_topLeft, .cpdf_coord1 = 20, .cpdf_coord2 = 20};
  int textfile = cpdf_fromFile("cpdflibmanual.pdf", "");
  const char* textfile_all = "all";
  cpdf_loadFont("A", "testinputs/NotoSans-Black.ttf");
  printf("---cpdf_addText()\n");
  cpdf_addText(false,                  /* Just get metrics, don't add text */
               textfile,               /* pdf */
               textfile_all,           /* range */
               "Some Text~~~~~~~~~~!", /* text */
               textpos,                /* position */
               1.0,                    /* line spacing */
               1,                      /* starting bates number */
               0,                      /* bates padding */
               "A",                    /* font */
               20,                     /* font size */
               0.5,                    /* r */
               0.5,                    /* g */
               0.5,                    /* b */
               false,                  /* underneath */
               "/CropBox",             /* relative to crop box */
               true,                   /* outline text */
               0.5,                    /* opacity */
               cpdf_leftJustify,       /* justification */
               false,                  /* midline */
               false,                  /* topline */
               0,                      /* rotation */
               false,                  /* URL border */
               "",                     /* filename */
               1.0);                   /* line width */
  prerr();
  printf("---cpdf_addText() rotated, Bates numbered\n");
  struct cpdf_position rotpos = {
      .cpdf_anchor = cpdf_left, .cpdf_coord1 = 30.0, .cpdf_coord2 = 0.0};
  cpdf_addText(false, textfile, textfile_all, "Page %Bates", rotpos, 1.0, 7, 6,
               "Helvetica", 14.0, 0.0, 0.0, 1.0, false, "/MediaBox", false, 1.0,
               cpdf_centreJustify, true, false, 90, false, "", 1.0);
  prerr();
  printf("---cpdf_addText() bad rotation\n");
  cpdf_addText(false, textfile, textfile_all, "x", rotpos, 1.0, 0, 0,
               "Helvetica", 14.0, 0.0, 0.0, 0.0, false, "/MediaBox", false, 1.0,
               cpdf_leftJustify, false, false, 45, false, "", 1.0);
  printf("(expected error) ");
  prerr();
  printf("---cpdf_addRectangle()\n");
  struct cpdf_position rectpos = {
      .cpdf_anchor = cpdf_bottomLeft, .cpdf_coord1 = 20.0, .cpdf_coord2 = 0.0};
  cpdf_addRectangle(textfile, textfile_all, 100.0, 50.0, rectpos, 1.0, 0.0, 0.0,
                    true, 2.0, 0.8, "/CropBox", false);
  prerr();
  printf("---cpdf_addTextSimple()\n");
  cpdf_addTextSimple(textfile, textfile_all, "The text!", textpos,
                     cpdf_timesRoman, 50.0);
  prerr();
  cpdf_toFile(textfile, "testoutputs/08added_text.pdf", false, false);
  printf("---cpdf_removeText()\n");
  cpdf_removeText(textfile, textfile_all);
  cpdf_toFile(textfile, "testoutputs/08removed_text.pdf", false, false);
  prerr();
  printf("---cpdf_textWidth()\n");
  int width = cpdf_textWidth(cpdf_timesRoman, "What is the width of this?");
  printf("width is %i thousandths of a point\n", width);
  int stamp = cpdf_fromFile("logo.pdf", "");
  int stampee = cpdf_fromFile("cpdflibmanual.pdf", "");
  const char* stamp_range = "all";
  printf("---cpdf_stampOn()\n");
  cpdf_stampOn(stamp, stampee, stamp_range);
  prerr();
  printf("---cpdf_stampUnder()\n");
  cpdf_stampUnder(stamp, stampee, stamp_range);
  prerr();
  struct cpdf_position pos = {
      .cpdf_anchor = cpdf_topLeft, .cpdf_coord1 = 20, .cpdf_coord2 = 20};
  printf("---cpdf_stampExtended()\n");
  cpdf_stampExtended(stamp, stampee, stamp_range, true, true, pos, "/CropBox");
  prerr();
  cpdf_toFile(stamp, "testoutputs/08stamp_after.pdf", false, false);
  cpdf_toFile(stampee, "testoutputs/08stampee_after.pdf", false, false);
  int c1 = cpdf_fromFile("logo.pdf", "");
  int c2 = cpdf_fromFile("cpdflibmanual.pdf", "");
  printf("---cpdf_combinePages()\n");
  int c3 = cpdf_combinePages(c1, c2, false, false);
  prerr();
  cpdf_toFile(c3, "testoutputs/08c3after.pdf", false, false);
  int c4 = cpdf_combinePages(c2, c1, true, true);
  prerr();
  cpdf_toFile(c4, "testoutputs/08c4underneath.pdf", false, false);
  cpdf_deletePdf(c4);
  cpdf_deletePdf(stamp);
  cpdf_deletePdf(stampee);
  cpdf_deletePdf(c1);
  cpdf_deletePdf(c2);
  cpdf_deletePdf(c3);
  cpdf_deletePdf(textfile);

  int undoc = cpdf_fromFile("cpdflibmanual.pdf", "");
  int logo = cpdf_fromFile("logo.pdf", "");
  const char* r_undoc = "all";
  printf("---cpdf_stampAsXObject()\n");
  char* name = cpdf_stampAsXObject(undoc, r_undoc, logo);
  prerr();
  char content[200];
  sprintf(content,
          "q 1 0 0 1 100 100 cm %s Do Q q 1 0 0 1 300 300 cm %s Do Q q 1 0 0 1 "
          "500 500 cm %s Do Q",
          name, name, name);
  printf("---cpdf_addContent()\n");
  cpdf_addContent(content, true, undoc, r_undoc);
  prerr();
  cpdf_toFile(undoc, "testoutputs/08demo.pdf", false, false);
  cpdf_deletePdf(undoc);
  cpdf_deletePdf(logo);

  /* CHAPTER 9. Multipage facilities */
  printf("***** CHAPTER 9. Multipage facilities\n");
  const char* all25abc = "all";
  int mp = cpdf_fromFile("cpdflibmanual.pdf", "");
  printf("---cpdf_twoUp()\n");
  cpdf_twoUp(mp, all25abc);
  prerr();
  cpdf_toFile(mp, "testoutputs/09mp.pdf", false, false);
  printf("---cpdf_twoUpStack()\n");
  int mp2 = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_twoUpStack(mp2, all25abc);
  prerr();
  cpdf_toFile(mp2, "testoutputs/09mp2.pdf", false, false);
  printf("---cpdf_impose()\n");
  int mp25 = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_impose(mp25, all25abc, 5.0, 4.0, false, false, false, false, false, 40.0,
              20.0, 2.0);
  prerr();
  cpdf_toFile(mp25, "testoutputs/09mp25.pdf", false, false);
  int mp26 = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_impose(mp26, all25abc, 2000, 1000, true, false, false, false, false,
              40.0, 20.0, 2.0);
  prerr();
  cpdf_toFile(mp26, "testoutputs/09mp26.pdf", false, false);
  int mp27 = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_impose(mp27, "2-5", 2.0, 1.0, false, false, false, false, false, 0.0,
              0.0, 0.0);
  prerr();
  cpdf_toFile(mp27, "testoutputs/09mp27.pdf", false, false);
  printf("---cpdf_chop()\n");
  int mp25a = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_chop(mp25a, all25abc, 2, 3, false, false, false);
  prerr();
  cpdf_toFile(mp25a, "testoutputs/09mp25a.pdf", false, false);
  printf("---cpdf_chopH()\n");
  int mp25b = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_chopH(mp25b, all25abc, false, 200.);
  prerr();
  cpdf_toFile(mp25b, "testoutputs/09mp25b.pdf", false, false);
  printf("---cpdf_chopV()\n");
  int mp25c = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_chopV(mp25c, all25abc, true, 300.);
  prerr();
  cpdf_toFile(mp25c, "testoutputs/09mp25c.pdf", false, false);
  printf("---cpdf_padBefore()\n");
  const char* r = "1-10";
  int mp3 = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_padBefore(mp3, r);
  prerr();
  cpdf_toFile(mp3, "testoutputs/09mp3.pdf", false, false);
  printf("---cpdf_padAfter()\n");
  int mp4 = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_padAfter(mp4, r);
  prerr();
  cpdf_toFile(mp4, "testoutputs/09mp4.pdf", false, false);
  printf("---cpdf_padEvery()\n");
  int mp5 = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_padEvery(mp5, 5);
  prerr();
  cpdf_toFile(mp5, "testoutputs/09mp5.pdf", false, false);
  printf("---cpdf_padMultiple()\n");
  int mp6 = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_padMultiple(mp6, 10);
  prerr();
  cpdf_toFile(mp6, "testoutputs/09mp6.pdf", false, false);
  printf("---cpdf_padMultipleBefore()\n");
  int mp7 = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_padMultipleBefore(mp7, 23);
  prerr();
  cpdf_toFile(mp7, "testoutputs/09mp7.pdf", false, false);
  cpdf_deletePdf(mp);
  cpdf_deletePdf(mp2);
  cpdf_deletePdf(mp3);
  cpdf_deletePdf(mp4);
  cpdf_deletePdf(mp5);
  cpdf_deletePdf(mp6);
  cpdf_deletePdf(mp7);
  cpdf_deletePdf(mp25);
  cpdf_deletePdf(mp25a);
  cpdf_deletePdf(mp25b);
  cpdf_deletePdf(mp25c);
  cpdf_deletePdf(mp26);

  /* CHAPTER 10. Annotations */
  printf("***** CHAPTER 10. Annotations\n");
  int annot = cpdf_fromFile("cpdflibmanual.pdf", "");
  int annotlength;
  printf("---cpdf_annotationsJSON()\n");
  const char* annot_all = "all";
  void* data = cpdf_annotationsJSON(annot, annot_all, "", "", &annotlength);
  prerr();
  printf("---cpdf_annotationsJSON() links only\n");
  const char* annot_p1 = "1";
  cpdf_addRedactionAnnotation(annot, annot_p1, 10.0, 10.0, 50.0, 50.0, "",
                              "Helvetica", 10.0);
  free(data);
  data = cpdf_annotationsJSON(annot, annot_all, "", "", &annotlength);
  int linklength;
  void* linkdata =
      cpdf_annotationsJSON(annot, annot_all, "/Link", "", &linklength);
  prerr();
  int nonlinklength;
  void* nonlinkdata =
      cpdf_annotationsJSON(annot, annot_all, "", "/Link", &nonlinklength);
  prerr();
  printf("all > links only > non-links > empty: %i\n",
         annotlength > linklength && linklength > nonlinklength &&
             nonlinklength > 10);
  free(linkdata);
  free(nonlinkdata);
  printf("Contains %i bytes of data\n", annotlength);
  printf("---cpdf_removeAnnotations()\n");
  const char* r_annot = "1";
  cpdf_removeAnnotations(annot, r_annot, "", "");
  printf("---cpdf_setAnnotationsJSON()\n");
  cpdf_setAnnotationsJSON(annot, data, annotlength);
  cpdf_deletePdf(annot);

  /* CHAPTER 11. Document Information and Metadata */
  printf("***** CHAPTER 11. Document Information and Metadata\n");
  int info = cpdf_fromFile("cpdflibmanual.pdf", "");
  const char* r_info = "all";
  printf("---cpdf_getVersion()\n");
  printf("minor version:%i\n", cpdf_getVersion(info));
  prerr();
  printf("---cpdf_getMajorVersion()\n");
  printf("major version:%i\n", cpdf_getMajorVersion(info));
  prerr();
  printf("---cpdf_getTitle()\n");
  char* title = cpdf_getTitle(info);
  printf("title: %s\n", title);
  printf("---cpdf_getAuthor()\n");
  char* author = cpdf_getAuthor(info);
  printf("author: %s\n", author);
  printf("---cpdf_getSubject()\n");
  char* subject = cpdf_getSubject(info);
  printf("subject: %s\n", subject);
  printf("---cpdf_getKeywords()\n");
  char* keywords = cpdf_getKeywords(info);
  printf("keywords: %s\n", keywords);
  printf("---cpdf_getCreator()\n");
  char* creator = cpdf_getCreator(info);
  printf("creator: %s\n", creator);
  printf("---cpdf_getProducer()\n");
  char* producer = cpdf_getProducer(info);
  printf("producer: %s\n", producer);
  printf("---cpdf_getCreationDate()\n");
  char* creationdate = cpdf_getCreationDate(info);
  printf("creationdate: %s\n", creationdate);
  printf("---cpdf_getModificationDate()\n");
  char* modificationdate = cpdf_getModificationDate(info);
  printf("modificationdate: %s\n", modificationdate);
  printf("---cpdf_getTitleXMP()\n");
  char* titleXMP = cpdf_getTitleXMP(info);
  printf("titleXMP: %s\n", titleXMP);
  printf("---cpdf_getAuthorXMP()\n");
  char* authorXMP = cpdf_getAuthorXMP(info);
  printf("authorXMP: %s\n", authorXMP);
  printf("---cpdf_getSubjectXMP()\n");
  char* subjectXMP = cpdf_getSubjectXMP(info);
  printf("subjectXMP: %s\n", subjectXMP);
  printf("---cpdf_getKeywordsXMP()\n");
  char* keywordsXMP = cpdf_getKeywordsXMP(info);
  printf("keywordsXMP: %s\n", keywordsXMP);
  printf("---cpdf_getCreatorXMP()\n");
  char* creatorXMP = cpdf_getCreatorXMP(info);
  printf("creatorXMP: %s\n", creatorXMP);
  printf("---cpdf_getProducerXMP()\n");
  char* producerXMP = cpdf_getProducerXMP(info);
  printf("producerXMP: %s\n", producerXMP);
  printf("---cpdf_getCreationDateXMP()\n");
  char* creationdateXMP = cpdf_getCreationDateXMP(info);
  printf("creationdateXMP: %s\n", creationdateXMP);
  printf("---cpdf_getModificationDateXMP()\n");
  char* modificationdateXMP = cpdf_getModificationDateXMP(info);
  printf("modificationdateXMP: %s\n", modificationdateXMP);
  prerr();
  printf("---cpdf_pageInfoJSON()\n");
  int pijson = cpdf_fromFile("cpdflibmanual.pdf", "");
  int pilength;
  void* pidata = cpdf_pageInfoJSON(pijson, &pilength);
  printf("Contains %i bytes of data\n", pilength);
  printf("---cpdf_setTitle()\n");
  cpdf_setTitle(info, "title");
  prerr();
  printf("---cpdf_setAuthor()\n");
  cpdf_setAuthor(info, "author");
  prerr();
  printf("---cpdf_setSubject()\n");
  cpdf_setSubject(info, "subject");
  prerr();
  printf("---cpdf_setKeywords()\n");
  cpdf_setKeywords(info, "keywords");
  prerr();
  printf("---cpdf_setCreator()\n");
  cpdf_setCreator(info, "creator");
  prerr();
  printf("---cpdf_setProducer()\n");
  cpdf_setProducer(info, "producer");
  prerr();
  printf("---cpdf_setCreationDate()\n");
  cpdf_setCreationDate(info, "now");
  prerr();
  printf("---cpdf_setModificationDate()\n");
  cpdf_setModificationDate(info, "now");
  prerr();
  printf("---cpdf_setTitleXMP()\n");
  cpdf_setTitleXMP(info, "title");
  prerr();
  printf("---cpdf_setAuthorXMP()\n");
  cpdf_setAuthorXMP(info, "author");
  prerr();
  printf("---cpdf_setSubjectXMP()\n");
  cpdf_setSubjectXMP(info, "subject");
  prerr();
  printf("---cpdf_setKeywordsXMP()\n");
  cpdf_setKeywordsXMP(info, "keywords");
  prerr();
  printf("---cpdf_setCreatorXMP()\n");
  cpdf_setCreatorXMP(info, "creator");
  prerr();
  printf("---cpdf_setProducerXMP()\n");
  cpdf_setProducerXMP(info, "producer");
  prerr();
  printf("---cpdf_setCreationDateXMP()\n");
  cpdf_setCreationDateXMP(info, "now");
  prerr();
  printf("---cpdf_setModificationDateXMP()\n");
  cpdf_setModificationDateXMP(info, "now");
  prerr();
  cpdf_toFile(info, "testoutputs/11setinfo.pdf", false, false);
  printf("---cpdf_getDateComponents()\n");
  int year, month, day, hour, minute, second, hour_offset, minute_offset;
  cpdf_getDateComponents("D:20061108125017Z", &year, &month, &day, &hour,
                         &minute, &second, &hour_offset, &minute_offset);
  prerr();
  printf("D:20061108125017Z = %i, %i, %i, %i, %i, %i, %i, %i\n", year, month,
         day, hour, minute, second, hour_offset, minute_offset);
  printf("---cpdf_dateStringOfComponents()\n");
  char* datestring = cpdf_dateStringOfComponents(
      year, month, day, hour, minute, second, hour_offset, minute_offset);
  printf("%s\n", datestring);
  printf("---cpdf_getPageRotation()\n");
  int rotation = cpdf_getPageRotation(info, 1);
  prerr();
  printf("/Rotate on page 1 = %i\n", rotation);
  printf("---cpdf_hasBox()\n");
  int hasbox = cpdf_hasBox(info, 1, "/CropBox");
  prerr();
  printf("hasbox: %i\n", hasbox);
  printf("---cpdf_numAnnots()\n");
  int numAnnots = cpdf_numAnnots(info, 1);
  prerr();
  printf("numAnnots: %i\n", numAnnots);
  double minx, maxx, miny, maxy;
  printf("---cpdf_getMediaBox()\n");
  cpdf_getMediaBox(info, 1, &minx, &maxx, &miny, &maxy);
  prerr();
  printf("Media: %f %f %f %f\n", minx, maxx, miny, maxy);
  printf("---cpdf_getCropBox()\n");
  cpdf_getCropBox(info, 1, &minx, &maxx, &miny, &maxy);
  prerr();
  printf("Crop: %f %f %f %f\n", minx, maxx, miny, maxy);
  printf("---cpdf_getBleedBox()\n");
  cpdf_getBleedBox(info, 1, &minx, &maxx, &miny, &maxy);
  prerr();
  printf("Bleed: %f %f %f %f\n", minx, maxx, miny, maxy);
  printf("---cpdf_getArtBox()\n");
  cpdf_getArtBox(info, 1, &minx, &maxx, &miny, &maxy);
  prerr();
  printf("Art: %f %f %f %f\n", minx, maxx, miny, maxy);
  printf("---cpdf_getTrimBox()\n");
  cpdf_getTrimBox(info, 1, &minx, &maxx, &miny, &maxy);
  prerr();
  printf("Trim: %f %f %f %f\n", minx, maxx, miny, maxy);
  printf("---cpdf_setMediaBox()\n");
  cpdf_setMediabox(info, r_info, 100, 500, 150, 550);
  prerr();
  printf("---cpdf_setCropBox()\n");
  cpdf_setCropBox(info, r_info, 100, 500, 150, 550);
  prerr();
  printf("---cpdf_setTrimBox()\n");
  cpdf_setTrimBox(info, r_info, 100, 500, 150, 550);
  prerr();
  printf("---cpdf_setArtBox()\n");
  cpdf_setArtBox(info, r_info, 100, 500, 150, 550);
  prerr();
  printf("---cpdf_setBleedBox()\n");
  cpdf_setBleedBox(info, r_info, 100, 500, 150, 550);
  prerr();
  cpdf_toFile(info, "testoutputs/11setboxes.pdf", false, false);
  printf("---cpdf_markTrapped()\n");
  cpdf_markTrapped(info);
  prerr();
  printf("---cpdf_markTrappedXMP()\n");
  cpdf_markTrappedXMP(info);
  prerr();
  cpdf_toFile(info, "testoutputs/11trapped.pdf", false, false);
  printf("---cpdf_markUntrapped()\n");
  cpdf_markUntrapped(info);
  prerr();
  printf("---cpdf_markUntrappedXMP()\n");
  cpdf_markUntrappedXMP(info);
  prerr();
  cpdf_toFile(info, "testoutputs/11untrapped.pdf", false, false);
  printf("---cpdf_setPageLayout()\n");
  cpdf_setPageLayout(info, cpdf_twoColumnLeft);
  prerr();
  printf("---cpdf_getPageLayout()\n");
  int pagelayout = cpdf_getPageLayout(info);
  prerr();
  printf("---cpdf_setPageMode()\n");
  cpdf_setPageMode(info, cpdf_useOutlines);
  prerr();
  printf("---cpdf_getPageMode()\n");
  int pagemode = cpdf_getPageMode(info);
  prerr();
  printf("---cpdf_hideToolbar()\n");
  cpdf_hideToolbar(info, true);
  prerr();
  printf("---cpdf_getHideToolbar()\n");
  int hidetoolbar = cpdf_getHideToolbar(info);
  prerr();
  printf("---cpdf_hideMenubar()\n");
  cpdf_hideMenubar(info, true);
  prerr();
  printf("---cpdf_getHideMenubar()\n");
  int hidemenubar = cpdf_getHideMenubar(info);
  prerr();
  printf("---cpdf_hideWindowUi()\n");
  cpdf_hideWindowUi(info, true);
  prerr();
  printf("---cpdf_getHideWindowUi()\n");
  int windowui = cpdf_getHideWindowUi(info);
  prerr();
  printf("---cpdf_fitWindow()\n");
  cpdf_fitWindow(info, true);
  prerr();
  printf("---cpdf_getFitWindow()\n");
  int fitwindow = cpdf_getFitWindow(info);
  prerr();
  printf("---cpdf_centerWindow()\n");
  cpdf_centerWindow(info, true);
  prerr();
  printf("---cpdf_getCenterWindow()\n");
  int centerwindow = cpdf_getCenterWindow(info);
  prerr();
  printf("---cpdf_displayDocTitle()\n");
  cpdf_displayDocTitle(info, true);
  prerr();
  printf("---cpdf_getDisplayDocTitle()\n");
  int displaydoc = cpdf_getDisplayDocTitle(info);
  prerr();
  printf("---cpdf_nonFullScreenPageMode()\n");
  cpdf_nonFullScreenPageMode(info, cpdf_useOutlines);
  prerr();
  printf("---cpdf_getNonFullScreenPageMode()\n");
  int nonfullscreenpagemode = cpdf_getNonFullScreenPageMode(info);
  prerr();
  printf("---cpdf_openAtPage()\n");
  cpdf_openAtPage(info, true, 4);
  prerr();
  printf("---cpdf_openAtPageCustom()\n");
  cpdf_openAtPageCustom(info, "[4 /FitR 100 100 300 300]");
  prerr();
  cpdf_toFile(info, "testoutputs/11open.pdf", false, false);
  printf("---cpdf_setMetadataFromFile()\n");
  cpdf_setMetadataFromFile(info, "cpdflibmanual.pdf");
  prerr();
  cpdf_toFile(info, "testoutputs/11metadata1.pdf", false, false);
  printf("---cpdf_setMetadataFromByteArray()\n");
  cpdf_setMetadataFromByteArray(info, "BYTEARRAY", 9);
  prerr();
  cpdf_toFile(info, "testoutputs/11metadata2.pdf", false, false);
  int metadata_length;
  printf("---cpdf_getMetadata()\n");
  void* metadata;
  metadata = cpdf_getMetadata(info, &metadata_length);
  prerr();
  printf("---cpdf_removeMetadata()\n");
  cpdf_removeMetadata(info);
  prerr();
  printf("---cpdf_createMetadata()\n");
  cpdf_createMetadata(info);
  prerr();
  cpdf_toFile(info, "testoutputs/11metadata3.pdf", false, false);
  printf("---cpdf_setMetadataDate()\n");
  cpdf_setMetadataDate(info, "now");
  prerr();
  cpdf_toFile(info, "testoutputs/11metadata4.pdf", false, false);
  printf("---cpdf_addPageLabels()\n");
  cpdf_addPageLabels(info, cpdf_uppercaseRoman, "PREFIX-", 1, r_info, false);
  prerr();
  printf("---cpdf_getPageLabels()\n");
  int pln;
  struct cpdf_pageLabel* labels = cpdf_getPageLabels(info, &pln);
  printf("There are %i labels\n", pln);
  prerr();
  printf("Page label: %i, %s, %i, %i\n", labels[0].style, labels[0].prefix,
         labels[0].startpage, labels[0].startvalue);
  cpdf_free(labels);
  printf("---cpdf_removePageLabels()\n");
  cpdf_removePageLabels(info);
  prerr();
  cpdf_toFile(info, "testoutputs/11pagelabels.pdf", false, false);
  printf("---cpdf_getPageLabelStringForPage()\n");
  char* pllabel = cpdf_getPageLabelStringForPage(info, 1);
  prerr();
  printf("Label string is %s\n", pllabel);
  printf("---cpdf_compositionJSON()\n");
  int compjson = cpdf_fromFile("cpdflibmanual.pdf", "");
  int complength;
  void* compdata = cpdf_compositionJSON(1000000, compjson, &complength);
  printf("Contains %i bytes of data\n", complength);
  cpdf_deletePdf(compjson);
  cpdf_deletePdf(info);
  cpdf_deletePdf(pijson);

  /* CHAPTER 12. File Attachments */
  printf("***** CHAPTER 12. File Attachments\n");
  int attachments = cpdf_fromFile("testinputs/has_attachments.pdf", "");
  printf("---cpdf_attachFile()\n");
  cpdf_attachFile("testinputs/image.pdf", attachments);
  prerr();
  printf("---cpdf_attachFileToPage()\n");
  cpdf_attachFileToPage("testinputs/image.pdf", attachments, 1);
  prerr();
  printf("---cpdf_attachFileFromMemory()\n");
  cpdf_attachFileFromMemory((void*)0, 0, "metadata.txt", attachments);
  prerr();
  printf("---cpdf_attachFileToPageFromMemory()\n");
  cpdf_attachFileToPageFromMemory((void*)0, 0, "metadata.txt", attachments, 1);
  prerr();
  cpdf_toFile(attachments, "testoutputs/12with_attachments.pdf", false, false);
  printf("---cpdf_getAttachments()\n");
  int numatt;
  struct cpdf_attachment* atts = cpdf_getAttachments(attachments, &numatt);
  prerr();
  printf("There are %i attachments to get\n", numatt);
  for (int x = 0; x < numatt; x++) {
    printf("Attachment %i is named %s\n", x, atts[x].name);
    printf("It is on page %i\n", atts[x].page);
    printf("Contains %i bytes of data\n", atts[x].length);
  };
  cpdf_free(atts);
  printf("---cpdf_attachmentsJSON()\n");
  int attjsonlen;
  void* attjson = cpdf_attachmentsJSON(attachments, true, &attjsonlen);
  prerr();
  printf("Contains %i bytes of data\n", attjsonlen);
  int attjsonlen_nodata;
  void* attjson_nodata =
      cpdf_attachmentsJSON(attachments, false, &attjsonlen_nodata);
  prerr();
  printf("Without data: %.*s\n", attjsonlen_nodata, (char*)attjson_nodata);
  cpdf_free(attjson_nodata);
  printf("---cpdf_removeAttachedFiles()\n");
  cpdf_removeAttachedFiles(attachments);
  prerr();
  cpdf_toFile(attachments, "testoutputs/12removed_attachments.pdf", false,
              false);
  printf("---cpdf_addAttachmentsJSON()\n");
  cpdf_addAttachmentsJSON(attachments, attjson, attjsonlen);
  prerr();
  cpdf_free(attjson);
  struct cpdf_attachment* readded = cpdf_getAttachments(attachments, &numatt);
  printf("There are %i attachments after adding from JSON\n", numatt);
  for (int x = 0; x < numatt; x++)
    printf("%s on page %i, %i bytes\n", readded[x].name, readded[x].page,
           readded[x].length);
  cpdf_free(readded);
  cpdf_toFile(attachments, "testoutputs/12attachmentsjson.pdf", false, false);
  printf("---cpdf_addAttachmentsJSON() with bad JSON\n");
  cpdf_addAttachmentsJSON(attachments, "[{\"Page\": 0}]", 13);
  prerr();
  cpdf_deletePdf(attachments);

  /* CHAPTER 13. Images */
  printf("***** CHAPTER 13. Images\n");
  printf("---cpdf_getImages()\n");
  int images2 = cpdf_fromFile("testinputs/image.pdf", "");
  int n2;
  struct cpdf_image* imgs = cpdf_getImages(images2, true, &n2);
  prerr();
  for (int x = 0; x < n2; x++) {
    struct cpdf_image* i = &imgs[x];
    printf("IMAGE: %i, %s, %s, %i, %i, %i, %i, %s, %s\n", i->objnum, i->pages,
           i->name, i->width, i->height, i->size, i->bpc, i->colspace,
           i->filter);
  }
  cpdf_free(imgs);
  printf("---cpdf_getImageResolution()\n");
  int images = cpdf_fromFile("testinputs/image.pdf", "");
  int n;
  struct cpdf_imageResolution* res =
      cpdf_getImageResolution(images, 500000., true, &n);
  prerr();
  for (int x = 0; x < n; x++) {
    struct cpdf_imageResolution* r = &res[x];
    printf("IMAGE: %i, %s, %i, %i, %f, %f, %i\n", r->page, r->name, r->xpixels,
           r->ypixels, r->xres, r->yres, r->objnum);
  }
  cpdf_free(res);
  printf("---cpdf_imageResolutionJSON()\n");
  int irlength;
  void* irdata = cpdf_imageResolutionJSON(images, &irlength, 300., true);
  printf("Contains %i bytes of data\n", irlength);
  prerr();
  printf("---cpdf_imagesJSON()\n");
  void* irdata2 = cpdf_imagesJSON(images, true, &irlength);
  printf("Contains %i bytes of data\n", irlength);
  cpdf_deletePdf(images);
  cpdf_deletePdf(images2);

  /* CHAPTER 14. Fonts */
  printf("***** CHAPTER 14. Fonts\n");
  int fonts = cpdf_fromFile("cpdflibmanual.pdf", "");
  int fonts2 = cpdf_fromFile("testinputs/frontmatter.pdf", "");
  printf("---cpdf_getFonts()\n");
  int n_fonts;
  struct cpdf_font* fontlist = cpdf_getFonts(fonts, &n_fonts);
  prerr();
  for (int x = 0; x < 1; x++) {
    printf("Page %i, font %s has type %s and encoding %s\n", fontlist[x].page,
           fontlist[x].name, fontlist[x].type, fontlist[x].encoding);
  };
  cpdf_free(fontlist);
  printf("---cpdf_fontsJSON()\n");
  int fontsjson = cpdf_fromFile("cpdflibmanual.pdf", "");
  int fontslength;
  void* fontsdata = cpdf_fontsJSON(fontsjson, &fontslength);
  printf("Contains %i bytes of data\n", fontslength);
  printf("---cpdf_copyFont()\n");
  cpdf_copyFont(fonts, fonts2, "all", 1, "/F55");
  prerr();
  cpdf_toFile(fonts2, "testoutputs/14copy_font.pdf", false, false);
  int n_copied;
  struct cpdf_font* copied = cpdf_getFonts(fonts2, &n_copied);
  for (int x = 0; x < n_copied; x++)
    if (copied[x].page == 1)
      printf("After copy, page 1 has font %s\n", copied[x].name);
  cpdf_free(copied);
  printf("---cpdf_copyFont() with a missing font\n");
  cpdf_copyFont(fonts, fonts2, "all", 1, "/NoSuchFont");
  prerr();
  printf("---cpdf_getMissingFonts()\n");
  int hello = cpdf_fromFile("hello.pdf", "");
  int n_missing;
  struct cpdf_missingFont* missing =
      cpdf_getMissingFonts(hello, "all", &n_missing);
  prerr();
  printf("There are %i missing fonts\n", n_missing);
  for (int x = 0; x < n_missing; x++)
    printf("Page %i, font %s, type %s, basefont %s, encoding %s\n",
           missing[x].page, missing[x].name, missing[x].type,
           missing[x].basefont, missing[x].encoding);
  cpdf_free(missing);
  cpdf_deletePdf(hello);
  printf("---cpdf_embedMissingFonts()\n");
  cpdf_setToolPath("gs", "/no/such/gs");
  cpdf_embedMissingFonts("hello.pdf", "testoutputs/14embedded.pdf");
  printf("(expected error) ");
  prerr();
  cpdf_setToolPath("gs", "gs");
  printf("---cpdf_extractFontFile()\n");
  int fontfilelen;
  void* fontfile = cpdf_extractFontFile(fonts, 1, "/F55", &fontfilelen);
  prerr();
  printf("Font file has %i bytes\n", fontfilelen);
  cpdf_free(fontfile);
  printf("---cpdf_extractFontFile() by base font name\n");
  fontfile =
      cpdf_extractFontFile(fonts, 1, "/MBTGWJ+NimbusSanL-Bold", &fontfilelen);
  prerr();
  printf("Font file has %i bytes\n", fontfilelen);
  cpdf_free(fontfile);
  printf("---cpdf_extractFontFile() with a missing font\n");
  fontfile = cpdf_extractFontFile(fonts, 1, "/NoSuchFont", &fontfilelen);
  printf("(expected error) ");
  prerr();
  cpdf_free(fontfile);
  printf("---cpdf_getFontTable()\n");
  int n_table;
  struct cpdf_fontTableEntry* table =
      cpdf_getFontTable(fonts, 1, "/F55", &n_table);
  prerr();
  printf("Font table has %i entries\n", n_table);
  for (int x = 0; x < n_table && x < 3; x++)
    printf("%i = U+%s (%s - %s) = %s\n", table[x].code, table[x].unicode,
           table[x].utf8, table[x].unicodename, table[x].glyphname);
  cpdf_free(table);
  printf("---cpdf_getFontTable() by base font name\n");
  table = cpdf_getFontTable(fonts, 1, "/MBTGWJ+NimbusSanL-Bold", &n_table);
  prerr();
  printf("Font table has %i entries\n", n_table);
  cpdf_free(table);
  printf("---cpdf_removeFonts()\n");
  cpdf_removeFonts(fonts);
  prerr();
  cpdf_toFile(fonts, "testoutputs/14remove_fonts.pdf", false, false);
  cpdf_deletePdf(fonts);
  cpdf_deletePdf(fonts2);
  cpdf_deletePdf(fontsjson);

  /* CHAPTER 15. PDF and JSON */
  printf("***** CHAPTER 15. PDF and JSON\n");
  printf("---cpdf_outputJSON()\n");
  // int json =
  // cpdf_fromFile("/Users/john/Dropbox/___massimoutf8/2440525_5_PP_2850x2005_x44.pdf",
  // ""); cpdf_outputJSON("testoutputs/15json.json", false, false, false, json);
  // prerr();
  // cpdf_outputJSON("testoutputs/15jsonnostream.json", false, true, false,
  // json); prerr(); cpdf_outputJSON("testoutputs/15jsonparsed.json", true,
  // true, true, json);
  prerr();
  // cpdf_outputJSON("testoutputs/15jsondecomp.json", false, false, true, json);
  // prerr();
  // printf("---cpdf_fromJSON()\n");
  // int jsonpdf = cpdf_fromJSON("testoutputs/15jsonparsed.json");
  // prerr();
  // cpdf_toFile(jsonpdf, "testoutputs/15fromjson.pdf", false, false);
  // int jbuflen;
  // printf("---cpdf_outputJSONMemory()\n");
  // void *jbuf = cpdf_outputJSONMemory(jsonpdf, false, false, false, &jbuflen);
  // printf("---cpdf_fromJSONMemory()\n");
  // int jfrommem = cpdf_fromJSONMemory(jbuf, jbuflen);
  // cpdf_toFile(jfrommem, "testoutputs/15fromJSONMemory.pdf", false, false);
  // prerr();
  // cpdf_deletePdf(json);
  // cpdf_deletePdf(jsonpdf);
  // cpdf_deletePdf(jfrommem);

  /* CHAPTER 16. Optional Content Groups */
  int ocg = cpdf_fromFile("testinputs/has_ocgs.pdf", "");
  printf("***** CHAPTER 16. Optional Content Groups\n");
  printf("---cpdf_getOCGList()\n");
  int nocgs;
  char** ocgs = cpdf_getOCGList(ocg, &nocgs);
  prerr();
  printf("%s", ocgs[0]);
  printf("\n");
  cpdf_free(ocgs);
  printf("---cpdf_OCGCoalesce()\n");
  cpdf_OCGCoalesce(ocg);
  prerr();
  printf("---cpdf_OCGRename()\n");
  cpdf_OCGRename(ocg, "Layer 1", "Layer 2");
  prerr();
  printf("---cpdf_OCGOrderAll()\n");
  cpdf_OCGOrderAll(ocg);
  prerr();
  cpdf_deletePdf(ocg);

  /* CHAPTER 17. Creating New PDFs */
  printf("***** CHAPTER 17. Creating New PDFs\n");
  printf("---cpdf_blankDocument()\n");
  int blankdoc = cpdf_blankDocument(100.0, 200.0, 20);
  prerr();
  cpdf_toFile(blankdoc, "testoutputs/17blank.pdf", false, false);
  printf("---cpdf_blankDocumentPaper()\n");
  int blanksized = cpdf_blankDocumentPaper(cpdf_a4portrait, 10);
  prerr();
  cpdf_toFile(blanksized, "testoutputs/17blanka4.pdf", false, false);
  printf("---cpdf_textToPDF()\n");
  int ttpdf = cpdf_textToPDF(500.0, 600.0, "A", 8.0, 0.0, 0.0, 0.5, 72.0,
                             "cpdflibtest.c");
  cpdf_toFile(ttpdf, "testoutputs/17ttpdf.pdf", false, false);
  printf("---cpdf_textToPDFMemory()\n");
  char* str = "Hello, World!";
  int ttpdf2 = cpdf_textToPDFMemory(500.0, 600.0, "A", 8.0, 0.0, 0.0, 0.0, -1.0,
                                    (void*)str, 13);
  cpdf_toFile(ttpdf2, "testoutputs/17ttpdf2.pdf", false, false);
  printf("---cpdf_textToPDFPaper()\n");
  int ttpdfpaper = cpdf_textToPDFPaper(cpdf_a4portrait, "A", 10.0, 0.0, 0.0,
                                       0.0, -1.0, "cpdflibtest.c");
  cpdf_toFile(ttpdfpaper, "testoutputs/17ttpdfpaper.pdf", false, false);
  printf("---cpdf_textToPDFPaperMemory()\n");
  int ttpdfpaper2 = cpdf_textToPDFPaperMemory(cpdf_a4portrait, "A", 10.0, 1.0,
                                              0.0, 0.0, 36.0, (void*)str, 13);
  cpdf_toFile(ttpdfpaper2, "testoutputs/17ttpdfpaper2.pdf", false, false);
  printf("---cpdf_fromPNG()\n");
  int png = cpdf_fromPNG("testinputs/png.png");
  cpdf_toFile(png, "testoutputs/17png.pdf", false, false);
  printf("---cpdf_fromPNGMemory()\n");
  int fd = open("testinputs/png.png", O_RDONLY);
  int len = lseek(fd, 0, SEEK_END);
  void* pngfile = mmap(0, len, PROT_READ, MAP_PRIVATE, fd, 0);
  int png2 = cpdf_fromPNGMemory(pngfile, len);
  cpdf_toFile(png2, "testoutputs/17png2.pdf", false, false);
  printf("---cpdf_fromJPEG()\n");
  int jpg = cpdf_fromJPEG("testinputs/jpg.jpg");
  cpdf_toFile(jpg, "testoutputs/17jpg.pdf", false, false);
  printf("---cpdf_fromJPEGMemory()\n");
  int fd2 = open("testinputs/jpg.jpg", O_RDONLY);
  int len2 = lseek(fd2, 0, SEEK_END);
  void* jpgfile = mmap(0, len2, PROT_READ, MAP_PRIVATE, fd2, 0);
  int jpg2 = cpdf_fromJPEGMemory(jpgfile, len2);
  cpdf_toFile(jpg2, "testoutputs/17jpg2.pdf", false, false);
  cpdf_deletePdf(ttpdf);
  cpdf_deletePdf(ttpdfpaper);
  cpdf_deletePdf(ttpdf2);
  cpdf_deletePdf(ttpdfpaper2);
  cpdf_deletePdf(blankdoc);
  cpdf_deletePdf(blanksized);
  cpdf_deletePdf(png);
  cpdf_deletePdf(jpg);
  cpdf_deletePdf(png2);
  cpdf_deletePdf(jpg2);

  /* CHAPTER 18. Drawing on PDFs */
  printf("***** CHAPTER 18. Drawing on PDFs\n");
  int draw = cpdf_fromFile("hello.pdf", "");
  const char* drawall = "all";
  printf("---cpdf_drawBegin()\n");
  cpdf_drawBegin();
  prerr();
  printf("---cpdf_drawTo()\n");
  cpdf_drawTo(0, 0);
  prerr();
  printf("---cpdf_drawLine()\n");
  cpdf_drawLine(100, 100);
  prerr();
  printf("---cpdf_drawStroke()\n");
  cpdf_drawStroke();
  prerr();
  printf("---cpdf_drawRect()\n");
  cpdf_drawRect(200.0, 200.0, 300.0, 300.0);
  prerr();
  cpdf_drawFill();
  printf("---cpdf_drawBez()\n");
  cpdf_drawTo(300.0, 300.0);
  cpdf_drawStrokeColRGB(1.0, 0.0, 0.0);
  cpdf_drawBez(100.0, 200.0, 100.0, 100.0, 200.0, 250.0);
  prerr();
  printf("---cpdf_drawBez23()\n");
  cpdf_drawBez23(50.0, 450.0, 200.0, 50.0);
  prerr();
  printf("---cpdf_drawBez13()\n");
  cpdf_drawBez13(75.0, 150.0, 123.0, 456.0);
  prerr();
  cpdf_drawStroke();
  printf("---cpdf_drawCircle()\n");
  cpdf_drawFillColRGB(0.0, 1.0, 0.5);
  cpdf_drawCircle(500.0, 400.0, 50.0);
  prerr();
  cpdf_drawFill();
  printf("---cpdf_drawStrokeColGrey()\n");
  cpdf_drawStrokeColGrey(0.5);
  prerr();
  cpdf_drawCircle(500.0, 420.0, 50.0);
  cpdf_drawStroke();
  printf("---cpdf_drawStrokeColRGB()\n");
  cpdf_drawStrokeColRGB(0.5, 0.0, 0.5);
  prerr();
  cpdf_drawCircle(500.0, 440.0, 50.0);
  cpdf_drawStroke();
  printf("---cpdf_drawStrokeColCYMK()\n");
  cpdf_drawStrokeColCYMK(0.3, 0.4, 0.5, 0.1);
  prerr();
  cpdf_drawCircle(500.0, 460.0, 50.0);
  cpdf_drawStroke();
  printf("---cpdf_drawFillColGrey()\n");
  cpdf_drawFillColGrey(0.5);
  prerr();
  cpdf_drawCircle(500.0, 480.0, 50.0);
  cpdf_drawFill();
  printf("---cpdf_drawFillColRGB()\n");
  cpdf_drawFillColRGB(0.5, 0.0, 0.5);
  prerr();
  cpdf_drawCircle(500.0, 500.0, 50.0);
  cpdf_drawFill();
  printf("---cpdf_drawFillColCYMK()\n");
  cpdf_drawFillColCYMK(0.3, 0.4, 0.5, 0.1);
  prerr();
  cpdf_drawCircle(500.0, 520.0, 50.0);
  cpdf_drawFill();
  printf("---cpdf_drawFill()\n");
  cpdf_drawFill();
  prerr();
  cpdf_drawTo(100, 100);
  cpdf_drawLine(100, 300);
  cpdf_drawLine(200, 100);
  cpdf_drawLine(0, 200);
  cpdf_drawLine(200, 200);
  cpdf_drawClose();
  printf("---cpdf_drawFillEo()\n");
  cpdf_drawFill();
  prerr();
  cpdf_drawFillColRGB(0, 0.5, 0);
  cpdf_drawTo(100, 100);
  cpdf_drawLine(100, 300);
  cpdf_drawLine(200, 100);
  cpdf_drawLine(0, 200);
  cpdf_drawLine(200, 200);
  cpdf_drawClose();
  printf("---cpdf_drawFillEo()\n");
  cpdf_drawFillEo();
  cpdf_drawTo(300, 300);
  cpdf_drawLine(300, 500);
  cpdf_drawLine(400, 300);
  cpdf_drawLine(200, 400);
  cpdf_drawLine(400, 400);
  cpdf_drawClose();
  printf("---cpdf_drawStrokeFill()\n");
  cpdf_drawStrokeFill();
  prerr();
  cpdf_drawFillColRGB(0, 0, 0.5);
  cpdf_drawStrokeColRGB(0, 0.5, 0.5);
  cpdf_drawFillEo();
  cpdf_drawTo(300, 300);
  cpdf_drawLine(300, 500);
  cpdf_drawLine(400, 300);
  cpdf_drawLine(200, 400);
  cpdf_drawLine(400, 400);
  cpdf_drawClose();
  printf("---cpdf_drawStrokeFillEo()\n");
  cpdf_drawStrokeFillEo();
  prerr();
  printf("---cpdf_drawClose()\n");
  cpdf_drawClose();
  prerr();
  cpdf_drawPush();
  cpdf_drawCircle(300, 300, 100);
  printf("---cpdf_drawClip()\n");
  cpdf_drawClip();
  prerr();
  cpdf_drawCircle(300, 350, 100);
  cpdf_drawFill();
  cpdf_drawCircle(500, 500, 300);
  printf("---cpdf_drawClipEo()\n");
  cpdf_drawClipEo();
  prerr();
  cpdf_drawCircle(500, 550, 300);
  cpdf_drawFill();
  cpdf_drawPop();
  printf("---cpdf_drawThick()\n");
  cpdf_drawThick(20.0);
  prerr();
  cpdf_drawTo(0, 0);
  cpdf_drawLine(100, 50);
  cpdf_drawStroke();
  printf("---cpdf_drawCap()\n");
  cpdf_drawCap(cpdf_capRound);
  prerr();
  cpdf_drawTo(100, 100);
  cpdf_drawLine(150, 100);
  cpdf_drawStroke();
  printf("---cpdf_drawJoin()\n");
  cpdf_drawJoin(cpdf_joinRound);
  prerr();
  cpdf_drawTo(200, 200);
  cpdf_drawLine(250, 200);
  cpdf_drawLine(350, 0);
  cpdf_drawStroke();
  printf("---cpdf_drawMiter()\n");
  cpdf_drawMiter(0.0);
  prerr();
  printf("---cpdf_drawDash()\n");
  cpdf_drawDash("30 20 10");
  prerr();
  cpdf_drawStrokeColRGB(0, 0.0, 0.9);
  cpdf_drawTo(200, 200);
  cpdf_drawLine(250, 200);
  cpdf_drawLine(350, 0);
  cpdf_drawStroke();
  /* Here, we will use push/pop and the translation functions to draw a
   * rectangle, transformed */
  cpdf_drawThick(5);
  cpdf_drawRect(100, 500, 100, 100);
  cpdf_drawStroke();
  printf("---cpdf_drawPush()\n");
  cpdf_drawPush();
  prerr();
  printf("---cpdf_drawPop()\n");
  cpdf_drawPop();
  prerr();
  printf("---cpdf_drawMTrans()\n");
  cpdf_drawPush();
  cpdf_drawMTrans(20.0, 20.0);
  cpdf_drawRect(100, 500, 100, 100);
  cpdf_drawStroke();
  prerr();
  cpdf_drawPop();
  printf("---cpdf_drawMRot()\n");
  cpdf_drawPush();
  cpdf_drawMRot(0.0, 0.0, 0.1);
  cpdf_drawRect(100, 500, 100, 100);
  cpdf_drawStroke();
  prerr();
  cpdf_drawPop();
  printf("---cpdf_drawMScale()\n");
  cpdf_drawPush();
  cpdf_drawMScale(0.0, 0.0, 0.9, 1.1);
  cpdf_drawRect(100, 500, 100, 100);
  cpdf_drawStroke();
  prerr();
  cpdf_drawPop();
  printf("---cpdf_drawShearX()\n");
  cpdf_drawPush();
  cpdf_drawMShearX(100.0, 500.0, 0.5);
  cpdf_drawRect(100, 500, 100, 100);
  cpdf_drawStroke();
  prerr();
  cpdf_drawPop();
  printf("---cpdf_drawShearY()\n");
  cpdf_drawPush();
  cpdf_drawMShearY(100.0, 500.0, 0.5);
  cpdf_drawRect(100, 500, 100, 100);
  cpdf_drawStroke();
  prerr();
  cpdf_drawPop();
  printf("---cpdf_drawMatrix()\n");
  cpdf_drawPush();
  cpdf_drawMatrix(0.0, 1.0, 2.0, 3.0, 4.0, 5.0);
  cpdf_drawRect(100, 500, 100, 100);
  cpdf_drawStroke();
  prerr();
  cpdf_drawPop();
  printf("---cpdf_drawXObjBBox()\n");
  cpdf_drawXObjBBox(0.0, 0.0, 1000.0, 1000.0);
  prerr();
  printf("---cpdf_drawXObj()\n");
  cpdf_drawXObj("A");
  prerr();
  cpdf_drawCircle(0.0, 0.0, 200.0);
  cpdf_drawStroke();
  printf("---cpdf_drawEndXObj()\n");
  cpdf_drawEndXObj();
  prerr();
  printf("---cpdf_drawUse()\n");
  cpdf_drawUse("A");
  prerr();
  cpdf_drawMTrans(100, 100);
  cpdf_drawUse("A");
  cpdf_drawPush();
  cpdf_drawMScale(0, 0, 100, 100);
  prerr();
  printf("---cpdf_drawJPEG()\n");
  cpdf_drawJPEG("A", "testinputs/jpg.jpg");
  prerr();
  printf("---cpdf_drawJPEGMemory()\n");
  int fd3 = open("testinputs/jpg.jpg", O_RDONLY);
  int len3 = lseek(fd3, 0, SEEK_END);
  void* jpgfile2 = mmap(0, len3, PROT_READ, MAP_PRIVATE, fd3, 0);
  cpdf_drawJPEGMemory("A2", jpgfile2, len3);
  printf("---cpdf_drawPNG()\n");
  cpdf_drawPNG("B", "testinputs/png.png");
  prerr();
  printf("---cpdf_drawPNGMemory()\n");
  int fd4 = open("testinputs/png.png", O_RDONLY);
  int len4 = lseek(fd4, 0, SEEK_END);
  void* pngfile2 = mmap(0, len4, PROT_READ, MAP_PRIVATE, fd4, 0);
  cpdf_drawPNGMemory("B2", pngfile2, len4);
  printf("---cpdf_drawImage()\n");
  cpdf_drawImage("A");
  cpdf_drawMScale(0, 0, 0.95, 0.95);
  cpdf_drawImage("B");
  cpdf_drawMScale(0, 0, 0.95, 0.95);
  cpdf_drawImage("A2");
  cpdf_drawMScale(0, 0, 0.95, 0.95);
  cpdf_drawImage("B2");
  prerr();
  cpdf_drawPop();
  printf("---cpdf_drawFillOpacity()\n");
  cpdf_drawFillOpacity(0.5);
  prerr();
  printf("---cpdf_drawStrokeOpacity()\n");
  cpdf_drawStrokeOpacity(0.5);
  prerr();
  cpdf_drawCircle(0., 0., 300.);
  cpdf_drawStrokeFill();
  printf("---cpdf_drawBT()\n");
  cpdf_drawBT();
  prerr();
  printf("---cpdf_loadFont()\n");
  cpdf_loadFont("A", "testinputs/NotoSans-Black.ttf");
  prerr();
  printf("---cpdf_drawFont()\n");
  cpdf_drawFont("Times-Roman");
  prerr();
  printf("---cpdf_drawFontSize()\n");
  cpdf_drawFontSize(15.0);
  prerr();
  printf("---cpdf_drawText()\n");
  cpdf_drawText("Hello!");
  prerr();
  cpdf_drawFont("A");
  printf("---cpdf_drawSText()\n");
  cpdf_drawSText("Page %Page with bates |%Bates|");
  prerr();
  printf("---cpdf_drawET()\n");
  cpdf_drawET();
  prerr();
  cpdf_drawMTrans(100, 100);
  cpdf_drawDash("0");
  cpdf_drawStrokeColGrey(1.0);
  cpdf_drawThick(0.5);
  printf("---cpdf_drawCharSpace()\n");
  cpdf_drawCharSpace(10.0);
  prerr();
  printf("---cpdf_drawWordSpace()\n");
  cpdf_drawWordSpace(20.0);
  prerr();
  printf("---cpdf_drawTextScale()\n");
  cpdf_drawTextScale(70.0);
  prerr();
  printf("---cpdf_drawRenderMode()\n");
  cpdf_drawRenderMode(1);
  prerr();
  printf("---cpdf_drawRise()\n");
  cpdf_drawRise(10.0);
  prerr();
  cpdf_drawBT();
  cpdf_drawText("With parameters...");
  printf("---cpdf_drawLeading()\n");
  cpdf_drawLeading(30.0);
  prerr();
  printf("---cpdf_drawNL()\n");
  cpdf_drawNL();
  cpdf_drawText("another line...");
  prerr();
  cpdf_drawNL();
  cpdf_drawText("and yet more......");
  cpdf_drawET();
  printf("---cpdf_drawNewPage()\n");
  cpdf_drawNewPage();
  prerr();
  cpdf_drawBT();
  cpdf_drawText("Another page");
  cpdf_drawET();
  /*printf("---cpdf_drawEnd()\n");
  cpdf_drawEnd(draw, drawall);*/
  printf("---cpdf_drawEndExtended()\n");
  cpdf_drawEndExtended(draw, drawall, true, 10, "filename.txt");
  prerr();
  cpdf_toFile(draw, "testoutputs/drawn.pdf", false, false);
  cpdf_deletePdf(draw);

  /* CHAPTER 19. Miscellaneous */
  printf("***** CHAPTER 19. Miscellaneous\n");
  int misc = cpdf_fromFile("cpdflibmanual.pdf", "");
  int misc2 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int misc3 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int misc4 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int misc5 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int misc6 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int misc7 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int misc8 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int misc9 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int misc10 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int misc11 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int misc12 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int misclogo = cpdf_fromFile("logo.pdf", "");
  const char* misc_r = "all";
  printf("---cpdf_draft()\n");
  cpdf_draft(misc, misc_r, true);
  prerr();
  cpdf_toFile(misc, "testoutputs/99draft.pdf", false, false);
  printf("---cpdf_removeAllText()\n");
  cpdf_removeAllText(misc2, misc_r);
  prerr();
  cpdf_toFile(misc2, "testoutputs/99removealltext.pdf", false, false);
  printf("---cpdf_blackText()\n");
  cpdf_blackText(misc3, misc_r);
  prerr();
  cpdf_toFile(misc3, "testoutputs/99blacktext.pdf", false, false);
  printf("---cpdf_blackLines()\n");
  cpdf_blackLines(misc4, misc_r);
  prerr();
  cpdf_toFile(misc4, "testoutputs/99blacklines.pdf", false, false);
  printf("---cpdf_blackFills()\n");
  cpdf_blackFills(misc5, misc_r);
  prerr();
  printf("---cpdf_revealText()\n");
  int reveal = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_revealText(reveal, misc_r);
  prerr();
  cpdf_toFile(reveal, "testoutputs/99revealtext.pdf", false, false);
  printf("---cpdf_getSpotColours()\n");
  cpdf_deletePdf(reveal);
  int spot = cpdf_fromFile("testinputs/spot.pdf", "");
  int n_spot;
  char** spots = cpdf_getSpotColours(spot, &n_spot);
  prerr();
  printf("There are %i spot colours\n", n_spot);
  for (int x = 0; x < n_spot; x++) printf("Spot colour %s\n", spots[x]);
  cpdf_free(spots);
  cpdf_deletePdf(spot);
  cpdf_toFile(misc5, "testoutputs/99blackfills.pdf", false, false);
  printf("---cpdf_thinLines()\n");
  cpdf_thinLines(misc6, misc_r, 2.0);
  prerr();
  cpdf_toFile(misc6, "testoutputs/99thinlines.pdf", false, false);
  printf("---cpdf_copyId()\n");
  cpdf_copyId(misclogo, misc7);
  prerr();
  cpdf_toFile(misc7, "testoutputs/99copyid.pdf", false, false);
  printf("---cpdf_removeId()\n");
  cpdf_removeId(misc8);
  prerr();
  cpdf_toFile(misc8, "testoutputs/99removeid.pdf", false, false);
  printf("---cpdf_setVersion()\n");
  cpdf_setVersion(misc9, 1);
  prerr();
  cpdf_toFile(misc9, "testoutputs/99setversion.pdf", false, false);
  printf("---cpdf_setFullVersion()\n");
  cpdf_setFullVersion(misc10, 2, 0);
  prerr();
  cpdf_toFile(misc10, "testoutputs/99setfullversion.pdf", false, false);
  printf("---cpdf_removeDictEntry()\n");
  int misc13 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int misc14 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int misc15 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int misc16 = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_removeDictEntry(misc11, "/Producer");
  prerr();
  cpdf_toFile(misc11, "testoutputs/99removedictentry.pdf", false, false);
  printf("---cpdf_removeDictEntrySearch()\n");
  cpdf_removeDictEntrySearch(misc13, "/Producer", "1");
  prerr();
  cpdf_toFile(misc13, "testoutputs/99removedictentrysearch.pdf", false, false);
  printf("---cpdf_replaceDictEntry()\n");
  cpdf_replaceDictEntry(misc14, "/Producer", "\"NewProducer\"");
  prerr();
  cpdf_toFile(misc14, "testoutputs/99replacedictentry.pdf", false, false);
  printf("---cpdf_replaceDictEntrySearch()\n");
  cpdf_replaceDictEntrySearch(misc15, "/Producer", "\"NewProducer2\"",
                              "\"pdfTeX-1.40.22\"");
  prerr();
  cpdf_toFile(misc15, "testoutputs/99replacedictentrysearch.pdf", false, false);
  printf("---cpdf_getDictEntries()\n");
  int gedlength;
  void* geddata = cpdf_getDictEntries(misc16, "/Producer", &gedlength);
  printf("length of entries data = %i\n", gedlength);
  prerr();
  printf("---cpdf_removeClipping()\n");
  cpdf_removeClipping(misc12, misc_r);
  prerr();
  cpdf_toFile(misc12, "testoutputs/99removeclipping.pdf", false, false);
  cpdf_deletePdf(misc);
  cpdf_deletePdf(misc2);
  cpdf_deletePdf(misc3);
  cpdf_deletePdf(misc4);
  cpdf_deletePdf(misc5);
  cpdf_deletePdf(misc6);
  cpdf_deletePdf(misc7);
  cpdf_deletePdf(misc8);
  cpdf_deletePdf(misc9);
  cpdf_deletePdf(misc10);
  cpdf_deletePdf(misc11);
  cpdf_deletePdf(misc12);
  cpdf_deletePdf(misc13);
  cpdf_deletePdf(misc14);
  cpdf_deletePdf(misc15);
  cpdf_deletePdf(misc16);
  cpdf_deletePdf(misclogo);

  /* Functions added for cpdf 2.8 - 2.9.3, by chapter */
  printf("***** NEW FUNCTIONS (cpdf 2.8 - 2.9.3)\n");

  /* CHAPTER 1. Basics */
  printf("---cpdf_numberRevisions()\n");
  printf("revisions = %i\n", cpdf_numberRevisions("cpdflibmanual.pdf"));
  prerr();
  printf("---cpdf_fromFileRevision()\n");
  int rev = cpdf_fromFileRevision("cpdflibmanual.pdf", "", 1);
  prerr();
  printf("pages = %i\n", cpdf_pages(rev));
  cpdf_deletePdf(rev);
  printf("---cpdf_setToolPath()\n");
  cpdf_setToolPath("gs", "gs");
  prerr();
  cpdf_setToolPath("magick", "magick");
  prerr();
  cpdf_setToolPath("nosuchtool", "x");
  printf("(expected error) ");
  prerr();

  printf("---cpdf_toMemoryExt()\n");
  int n1 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int memlen;
  void* mem = cpdf_toMemoryExt(n1, false, false, true, true, true, &memlen);
  prerr();
  printf("---cpdf_pagesFastMemory()\n");
  printf("pages = %i\n", cpdf_pagesFastMemory("", mem, memlen));
  prerr();
  free(mem);
  int perms[] = {cpdf_noEdit, cpdf_noCopy};
  printf("---cpdf_toMemoryEncrypted()\n");
  cpdf_deletePdf(n1);
  n1 = cpdf_fromFile("cpdflibmanual.pdf", "");
  mem = cpdf_toMemoryEncrypted(n1, cpdf_aes256bitisotrue, perms, 2, "owner",
                               "user", false, false, &memlen);
  prerr();
  int fromenc = cpdf_fromMemory(mem, memlen, "user");
  prerr();
  printf("encrypted in memory, read back with user password: %i pages\n",
         cpdf_pagesFastMemory("user", mem, memlen));
  cpdf_deletePdf(fromenc);
  free(mem);
  printf("---cpdf_toMemoryEncryptedExt()\n");
  int n1b = cpdf_fromFile("cpdflibmanual.pdf", "");
  mem = cpdf_toMemoryEncryptedExt(n1b, cpdf_aes128bittrue, perms, 2, "owner",
                                  "", false, false, true, true, true, &memlen);
  prerr();
  printf("encrypted length > 0: %i\n", memlen > 0);
  free(mem);
  cpdf_deletePdf(n1);
  cpdf_deletePdf(n1b);

  /* CHAPTER 0. Preliminaries */
  printf("---cpdf_setProcessStructTrees()\n");
  cpdf_setProcessStructTrees(true);
  prerr();
  int uastamp = cpdf_blankDocumentPDFUA(cpdf_PDFUA2, "Stamped PDF/UA-2",
                                        cpdf_a4portrait, 1);
  const char* uastamp_r = "all";
  struct cpdf_position uapos = {
      .cpdf_anchor = cpdf_top, .cpdf_coord1 = 50.0, .cpdf_coord2 = 0.0};
  cpdf_addTextSimple(uastamp, uastamp_r, "Added with struct tree processing",
                     uapos, "Helvetica", 20.0);
  prerr();
  cpdf_toFile(uastamp, "testoutputs/00processstructtrees.pdf", false, false);
  cpdf_setProcessStructTrees(false);
  cpdf_deletePdf(uastamp);

  /* CHAPTER 6. Bookmarks */
  printf("---cpdf_getBookmarksJSON() preserving actions\n");
  int n6 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int n6len;
  void* n6data = cpdf_getBookmarksJSON(n6, true, &n6len);
  prerr();
  cpdf_setBookmarksJSON(n6, n6data, n6len);
  prerr();
  cpdf_toFile(n6, "testoutputs/06bookmarksjsonactions.pdf", false, false);
  free(n6data);
  cpdf_deletePdf(n6);

  /* CHAPTER 3. Pages */
  int n3 = cpdf_fromFile("cpdflibmanual.pdf", "");
  const char* n3r = "all";
  printf("---cpdf_centerToFit()\n");
  cpdf_centerToFit(n3, n3r, 800.0, 900.0);
  prerr();
  cpdf_toFile(n3, "testoutputs/03centertofit.pdf", false, false);
  printf("---cpdf_centerToFitPaper()\n");
  cpdf_centerToFitPaper(n3, n3r, cpdf_a3portrait);
  prerr();
  cpdf_toFile(n3, "testoutputs/03centertofitpaper.pdf", false, false);
  printf("---cpdf_stretch()\n");
  cpdf_stretch(n3, n3r, 300.0, 600.0);
  prerr();
  cpdf_toFile(n3, "testoutputs/03stretch.pdf", false, false);
  cpdf_deletePdf(n3);

  /* CHAPTER 7. Presentations */
  printf("---cpdf_presentation()\n");
  int n7 = cpdf_fromFile("cpdflibmanual.pdf", "");
  const char* n7r = "1-5";
  cpdf_presentation(n7, n7r, "Split", 10.0, true, true, 0, 1.0);
  prerr();
  cpdf_toFile(n7, "testoutputs/07presentation.pdf", false, false);
  cpdf_deletePdf(n7);

  /* CHAPTER 10. Annotations */
  int n10 = cpdf_fromFile("cpdflibmanual.pdf", "");
  int n10b = cpdf_fromFile("cpdflibmanual.pdf", "");
  const char* n10r = "all";
  const char* n10one = "1";
  printf("---cpdf_flattenAnnotations()\n");
  cpdf_flattenAnnotations(n10, n10r, "", "/Link");
  prerr();
  cpdf_toFile(n10, "testoutputs/10flattened.pdf", false, false);
  printf("---cpdf_copyAnnotations()\n");
  cpdf_removeAnnotations(n10b, n10r, "", "");
  cpdf_copyAnnotations(n10, n10b, n10r);
  prerr();
  cpdf_toFile(n10b, "testoutputs/10copyannotations.pdf", false, false);
  printf("---cpdf_addRedactionAnnotation()\n");
  int n10c = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_addRedactionAnnotation(n10c, n10one, 100.0, 100.0, 300.0, 200.0,
                              "REDACTED", "Helvetica", 14.0);
  prerr();
  printf("annotations on page 1 = %i\n", cpdf_numAnnots(n10c, 1));
  cpdf_toFile(n10c, "testoutputs/10redactionannotation.pdf", false, false);
  cpdf_deletePdf(n10);
  cpdf_deletePdf(n10b);
  cpdf_deletePdf(n10c);

  /* CHAPTER 11. Document Information and Metadata */
  int n11 = cpdf_fromFile("cpdflibmanual.pdf", "");
  printf("---cpdf_setLanguage()\n");
  cpdf_setLanguage(n11, "en-GB");
  prerr();
  printf("---cpdf_getLanguage()\n");
  printf("language = %s\n", cpdf_getLanguage(n11));
  prerr();
  printf("---cpdf_removeAllMetadata()\n");
  cpdf_removeAllMetadata(n11);
  prerr();
  cpdf_toFile(n11, "testoutputs/11removeallmetadata.pdf", false, false);
  printf("---cpdf_addPageLabelsJSON()\n");
  char pljson[] =
      "[{\"labelstyle\": \"UppercaseRoman\", \"labelprefix\": \"Intro-\", "
      "\"startpage\": 1, \"startvalue\": 1}, "
      "{\"labelstyle\": \"DecimalArabic\", \"labelprefix\": null, "
      "\"startpage\": 3, \"startvalue\": 1}]";
  cpdf_removePageLabels(n11);
  cpdf_addPageLabelsJSON(n11, pljson, strlen(pljson));
  prerr();
  printf("label for page 2 = %s\n", cpdf_getPageLabelStringForPage(n11, 2));
  cpdf_toFile(n11, "testoutputs/11pagelabelsjson.pdf", false, false);
  printf("---cpdf_signatureInfoJSON()\n");
  int siglen;
  void* sigdata = cpdf_signatureInfoJSON(n11, &siglen);
  prerr();
  printf("signature info: %.*s\n", siglen, (char*)sigdata);
  free(sigdata);
  cpdf_deletePdf(n11);

  /* CHAPTER 12. File Attachments */
  int n12 = cpdf_fromFile("cpdflibmanual.pdf", "");
  printf("---cpdf_attachFileExtended()\n");
  cpdf_attachFileExtended("testinputs/OFL.txt", n12, 0, "Supplement",
                          "The font licence");
  prerr();
  cpdf_attachFileExtended("testinputs/png.png", n12, 1, "", "");
  prerr();
  cpdf_toFile(n12, "testoutputs/12attachextended.pdf", false, false);
  printf("---cpdf_getAttachments()\n");
  int n12n;
  struct cpdf_attachment* n12a = cpdf_getAttachments(n12, &n12n);
  prerr();
  for (int x = 0; x < n12n; x++) {
    printf("attachment %s, page %i, description '%s', relationship '%s'\n",
           n12a[x].name, n12a[x].page, n12a[x].description,
           n12a[x].relationship);
  }
  cpdf_free(n12a);
  cpdf_deletePdf(n12);

  /* CHAPTER 13. Images */
  int n13 = cpdf_fromFile("testinputs/image.pdf", "");
  const char* n13r = "all";
  printf("---cpdf_extractImages()\n");
  cpdf_extractImages(n13, n13r, "testoutputs/13extracted%%%", false, true);
  prerr();
  cpdf_extractImages(n13, n13r, "testoutputs/13extractedmerged%%%", true,
                     false);
  prerr();
  printf("---cpdf_extractSingleImage()\n");
  cpdf_extractSingleImage(n13, 5, "testoutputs/13extractedsingle", false);
  prerr();
  printf("---cpdf_processImages()\n");
  cpdf_processImages(n13, n13r, 100.0, 50.0, 101.0, "None", 0.0, 101.0, 100.0,
                     0.0, false);
  prerr();
  cpdf_toFile(n13, "testoutputs/13processimages.pdf", false, false);
  cpdf_deletePdf(n13);
  int n13b = cpdf_fromFile("hello.pdf", "");
  const char* n13br = "all";
  printf("---cpdf_rasterize()\n");
  cpdf_rasterize(n13b, n13br, "png16m", 72.0);
  prerr();
  cpdf_toFile(n13b, "testoutputs/13rasterize.pdf", false, false);
  printf("---cpdf_outputImages()\n");
  int n13c = cpdf_fromFile("hello.pdf", "");
  cpdf_outputImages(n13c, n13br, "testoutputs/13outputimage%%%.png", "png16m",
                    72.0);
  prerr();
  cpdf_deletePdf(n13b);
  cpdf_deletePdf(n13c);

  /* CHAPTER 15. PDF and JSON */
  printf("---cpdf_pageContentJSON()\n");
  int n15 = cpdf_fromFile("hello.pdf", "");
  const char* n15r = "all";
  int pcjlen;
  void* pcjdata = cpdf_pageContentJSON(n15, n15r, &pcjlen);
  prerr();
  printf("page content JSON length > 0: %i\n", pcjlen > 0);
  free(pcjdata);
  cpdf_deletePdf(n15);

  /* CHAPTER 16. Optional Content Groups */
  int n16 = cpdf_fromFile("testinputs/has_ocgs.pdf", "");
  printf("---cpdf_OCGReplace()\n");
  cpdf_OCGReplace(n16, "testinputs/ocgs.json");
  prerr();
  int n16n;
  char** n16ocgs = cpdf_getOCGList(n16, &n16n);
  for (int x = 0; x < n16n; x++) printf("OCG: %s\n", n16ocgs[x]);
  cpdf_free(n16ocgs);
  cpdf_toFile(n16, "testoutputs/16ocgreplace.pdf", false, false);
  printf("---cpdf_OCGRemove()\n");
  cpdf_OCGRemove(n16);
  prerr();
  cpdf_free(cpdf_getOCGList(n16, &n16n));
  printf("OCGs after removal = %i\n", n16n);
  cpdf_toFile(n16, "testoutputs/16ocgremove.pdf", false, false);
  cpdf_deletePdf(n16);

  /* CHAPTER 17. Creating New PDFs */
  printf("---cpdf_blankDocumentPDFUA()\n");
  int ua1 = cpdf_blankDocumentPDFUA(cpdf_PDFUA1, "PDF/UA-1 Document",
                                    cpdf_a4portrait, 2);
  prerr();
  cpdf_toFile(ua1, "testoutputs/17pdfua1.pdf", false, false);
  int ua2 = cpdf_blankDocumentPDFUA(cpdf_PDFUA2, "PDF/UA-2 Document",
                                    cpdf_usletterportrait, 1);
  prerr();
  cpdf_toFile(ua2, "testoutputs/17pdfua2.pdf", false, false);
  printf("---cpdf_portfolio()\n");
  int n17 = cpdf_fromFile("logo.pdf", "");
  const char* pfiles[] = {"hello.pdf", "testinputs/png.png"};
  const char* prels[] = {"Source", ""};
  const char* pdescs[] = {"A hello world PDF", ""};
  cpdf_portfolio(n17, pfiles, prels, pdescs, 2);
  prerr();
  cpdf_toFile(n17, "testoutputs/17portfolio.pdf", false, false);
  cpdf_deletePdf(n17);

  /* CHAPTER 19. Miscellaneous */
  int n19 = cpdf_fromFile("cpdflibmanual.pdf", "");
  const char* n19r = "all";
  printf("---cpdf_containsJavaScript()\n");
  printf("contains JavaScript = %i\n", cpdf_containsJavaScript(n19));
  prerr();
  printf("---cpdf_removeJavaScript()\n");
  cpdf_removeJavaScript(n19);
  prerr();
  printf("---cpdf_removeArticleThreads()\n");
  cpdf_removeArticleThreads(n19);
  prerr();
  printf("---cpdf_removePagePiece()\n");
  cpdf_removePagePiece(n19);
  prerr();
  printf("---cpdf_removeSearchIndex()\n");
  cpdf_removeSearchIndex(n19);
  prerr();
  printf("---cpdf_removeOutputIntents()\n");
  cpdf_removeOutputIntents(n19);
  prerr();
  printf("---cpdf_removeWebCapture()\n");
  cpdf_removeWebCapture(n19);
  prerr();
  printf("---cpdf_removeProcsets()\n");
  cpdf_removeProcsets(n19);
  prerr();
  printf("---cpdf_removeAcroForm()\n");
  cpdf_removeAcroForm(n19);
  prerr();
  printf("---cpdf_removeThumbnails()\n");
  cpdf_removeThumbnails(n19);
  prerr();
  printf("---cpdf_removePageComments()\n");
  cpdf_removePageComments(n19);
  prerr();
  printf("---cpdf_removeMarkedContent()\n");
  cpdf_removeMarkedContent(n19, n19r);
  prerr();
  cpdf_toFile(n19, "testoutputs/19removals.pdf", false, false);
  printf("---cpdf_sanitize()\n");
  int n19b = cpdf_fromFile("testinputs/has_attachments.pdf", "");
  cpdf_sanitize(n19b);
  prerr();
  int n19bn;
  cpdf_free(cpdf_getAttachments(n19b, &n19bn));
  printf("attachments after sanitize = %i\n", n19bn);
  cpdf_toFile(n19b, "testoutputs/19sanitize.pdf", false, false);
  cpdf_deletePdf(n19b);
  printf("---cpdf_getObjJSON()\n");
  int objlen;
  void* objdata = cpdf_getObjJSON(n19, "/Root/PageMode", &objlen);
  prerr();
  printf("/Root/PageMode = %.*s\n", objlen, (char*)objdata);
  free(objdata);
  printf("---cpdf_replaceObj()\n");
  cpdf_replaceObj(n19, "/Root/PageMode", "{\"N\": \"/UseThumbs\"}");
  prerr();
  objdata = cpdf_getObjJSON(n19, "/Root/PageMode", &objlen);
  printf("/Root/PageMode = %.*s\n", objlen, (char*)objdata);
  free(objdata);
  printf("---cpdf_extractStream()\n");
  int n19s = cpdf_fromFile("cpdflibmanual.pdf", "");
  int streamlen;
  void* streamdata = cpdf_extractStream(n19s, "P1/Contents", true, &streamlen);
  prerr();
  printf("decompressed page 1 content length > 0: %i\n", streamlen > 0);
  FILE* sf = fopen("testoutputs/19stream.txt", "wb");
  fwrite(streamdata, 1, streamlen, sf);
  fclose(sf);
  free(streamdata);
  printf("---cpdf_replaceStream()\n");
  cpdf_replaceStream(n19s, "P1/Contents", "testoutputs/19stream.txt");
  prerr();
  cpdf_toFile(n19s, "testoutputs/19replacestream.pdf", false, false);
  cpdf_deletePdf(n19s);
  printf("---cpdf_removeObj()\n");
  int n19c = cpdf_fromFile("hello.pdf", "");
  cpdf_removeObj(n19c, "1");
  prerr();
  cpdf_deletePdf(n19c);
  cpdf_deletePdf(n19);

  /* CHAPTER 20. Accessibility (PDF/UA) */
  printf("***** CHAPTER 20. Accessibility (PDF/UA)\n");
  printf("---cpdf_verifyJSON()\n");
  int verlen;
  void* verdata = cpdf_verifyJSON(ua1, "", &verlen);
  prerr();
  printf("PDF/UA-1 verification of blank PDF/UA-1 document: %.*s\n", verlen,
         (char*)verdata);
  free(verdata);
  int n20 = cpdf_fromFile("cpdflibmanual.pdf", "");
  verdata = cpdf_verifyJSON(n20, "", &verlen);
  prerr();
  printf("PDF/UA-1 verification of manual has failures: %i\n", verlen > 5);
  free(verdata);
  printf("---cpdf_markAs()\n");
  cpdf_markAs(n20, cpdf_PDFUA1);
  prerr();
  cpdf_toFile(n20, "testoutputs/20markas.pdf", false, false);
  printf("---cpdf_removeMark()\n");
  cpdf_removeMark(n20);
  prerr();
  cpdf_toFile(n20, "testoutputs/20removemark.pdf", false, false);
  printf("---cpdf_extractStructTree()\n");
  int stlen;
  void* stdata = cpdf_extractStructTree(ua1, &stlen);
  prerr();
  printf("structure tree JSON length > 0: %i\n", stlen > 0);
  printf("---cpdf_replaceStructTree()\n");
  cpdf_replaceStructTree(ua1, stdata, stlen);
  prerr();
  free(stdata);
  cpdf_toFile(ua1, "testoutputs/20replacestructtree.pdf", false, false);
  printf("---cpdf_removeStructTree()\n");
  cpdf_removeStructTree(ua2);
  prerr();
  cpdf_toFile(ua2, "testoutputs/20removestructtree.pdf", false, false);
  printf("---cpdf_markAsArtifact()\n");
  cpdf_markAsArtifact(n20);
  prerr();
  cpdf_toFile(n20, "testoutputs/20markasartifact.pdf", false, false);
  cpdf_deletePdf(n20);
  cpdf_deletePdf(ua1);
  cpdf_deletePdf(ua2);

  /* CHAPTER 21. Redaction */
  printf("***** CHAPTER 21. Redaction\n");
  int n21 = cpdf_fromFile("cpdflibmanual.pdf", "");
  const char* n21one = "1";
  const char* n21two = "2";
  const char* n21all = "all";
  printf("---cpdf_redactReset()\n");
  cpdf_redactReset();
  prerr();
  printf("---cpdf_redactSetSpecs()\n");
  cpdf_redactSetSpecs("remove,touches", "remove", "remove", "chop", "remove");
  prerr();
  cpdf_redactSetSpecs("bad", "leave", "leave", "leave", "leave");
  printf("(expected error) ");
  prerr();
  printf("---cpdf_redactSetLinkSpecs()\n");
  cpdf_redactSetLinkSpecs("remove,touches", "remove,touches", "leave");
  prerr();
  printf("---cpdf_redactSetAppearance()\n");
  cpdf_redactSetAppearance(true, 1.0, 0.0, 0.0, false, 1.0, 1.0, false);
  prerr();
  printf("---cpdf_redactSetInvert()\n");
  cpdf_redactSetInvert(false);
  prerr();
  printf("---cpdf_redactShape()\n");
  cpdf_redactShape(n21, n21one, "50 400 500 200");
  prerr();
  cpdf_toFile(n21, "testoutputs/21redactshape.pdf", false, false);
  printf("---cpdf_redactPages()\n");
  cpdf_redactPages(n21, n21two);
  prerr();
  cpdf_toFile(n21, "testoutputs/21redactpages.pdf", false, false);
  printf("---cpdf_redactSetApplyAppearance()\n");
  cpdf_redactSetApplyAppearance(true);
  prerr();
  printf("---cpdf_redactApply()\n");
  int n21b = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_addRedactionAnnotation(n21b, n21one, 100.0, 100.0, 400.0, 300.0,
                              "REDACTED", "Helvetica", 14.0);
  cpdf_redactApply(n21b, n21one);
  prerr();
  printf("annotations on page 1 after apply = %i\n", cpdf_numAnnots(n21b, 1));
  cpdf_toFile(n21b, "testoutputs/21redactapply.pdf", false, false);
  printf("---cpdf_redactApplyType()\n");
  cpdf_redactApplyType(n21b, n21all, "Link");
  prerr();
  cpdf_toFile(n21b, "testoutputs/21redactapplytype.pdf", false, false);
  printf("---cpdf_redactSetSanitize()\n");
  cpdf_redactSetSanitize(true);
  prerr();
  int n21c = cpdf_fromFile("testinputs/has_attachments.pdf", "");
  cpdf_redactPages(n21c, n21one);
  prerr();
  cpdf_toFile(n21c, "testoutputs/21redactsanitize.pdf", false, false);
  cpdf_redactReset();
  printf("---cpdf_showBoundingBoxes()\n");
  int n21d = cpdf_fromFile("cpdflibmanual.pdf", "");
  cpdf_showBoundingBoxes(n21d, n21one);
  prerr();
  cpdf_toFile(n21d, "testoutputs/21showboundingboxes.pdf", false, false);
  cpdf_deletePdf(n21);
  cpdf_deletePdf(n21b);
  cpdf_deletePdf(n21c);
  cpdf_deletePdf(n21d);
  /*cpdf_onExit();*/
  return 0;
}
