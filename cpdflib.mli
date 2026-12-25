(* CHAPTER 0. Preliminaries *)
val getLastError : unit -> int
val getLastErrorString : unit -> string
val clearError : unit -> unit

(* CHAPTER 1. Basics *)
type pdf

val fast : bool ref
val setFast : unit -> unit
val setProcessStructTrees : bool -> unit
val setSlow : unit -> unit
val embedStd14 : bool -> unit
val embedStd14Dir : string -> unit
val setKern : bool -> unit
val version : string
val startEnumeratePDFs : unit -> int
val enumeratePDFsKey : int -> int
val enumeratePDFsInfo : int -> string
val endEnumeratePDFs : unit -> unit
val deletePdf : int -> unit
val replacePdf : int -> int -> unit
val onexit : unit -> unit
type range = string
val parsePagespec : pdf -> range -> int array
val validatePagespec : range -> bool
val ptOfCm : float -> float
val ptOfMm : float -> float
val ptOfIn : float -> float
val cmOfPt : float -> float
val mmOfPt : float -> float
val inOfPt : float -> float
val fromFile : string -> string -> pdf
val fromFileLazy : string -> string -> pdf
val fromMemory : Pdfio.rawbytes -> string -> int
val fromMemoryLazy : Pdfio.rawbytes -> string -> int
val toFile : pdf -> string -> bool -> bool -> unit
val toFileExt : pdf -> string -> bool -> bool -> bool -> bool -> bool -> unit
val toFileMemory : pdf -> bool -> bool -> Pdfio.rawbytes
val toFileMemoryExt : pdf -> bool -> bool -> bool -> bool -> bool -> Pdfio.rawbytes
val pages : pdf -> int
val pagesFast : string -> string -> int
val pagesFastMemory : string -> Pdfio.rawbytes -> int
val isEncrypted : pdf -> bool
val decryptPdf : pdf -> string -> unit
val decryptPdfOwner : pdf -> string -> unit
val toFileEncrypted : pdf -> int -> int array -> string -> string -> bool -> bool -> string -> unit
val toFileEncryptedExt : pdf -> int -> int array -> string -> string -> bool -> bool -> bool -> bool -> bool -> string -> unit
val toFileMemoryEncrypted : pdf -> int -> int array -> string -> string -> bool -> bool -> Pdfio.rawbytes
val toFileMemoryEncryptedExt : pdf -> int -> int array -> string -> string -> bool -> bool -> bool -> bool -> bool -> Pdfio.rawbytes
val hasPermission : pdf -> int -> bool
val encryptionKind : pdf -> int
val numberRevisions : string -> int
val fromFileRevision : string -> string -> int -> pdf
val setToolPath : string -> string -> unit

(* CHAPTER 2. Merging and Splitting *)
val mergeSimple : pdf array -> pdf
val merge : pdf array -> bool -> bool -> pdf
val mergeSame : pdf array -> bool -> bool -> range array -> pdf
val selectPages : pdf -> range -> pdf
val splitOnBookmarks : pdf -> int -> pdf array

(* CHAPTER 3. Pages *)
val scalePages : pdf -> range -> float -> float -> unit
val scaleToFit : pdf -> range -> float -> float -> float -> int -> unit
val scaleToFitPaper : pdf -> range -> int -> float -> int -> unit
val scaleContents : pdf -> range -> int -> float -> float -> float -> unit
val shiftContents : pdf -> range -> float -> float -> unit
val shiftBoxes : pdf -> range -> float -> float -> unit
val rotate : pdf -> range -> int -> unit
val rotateBy : pdf -> range -> int -> unit
val rotateContents : pdf -> range -> float -> unit
val upright : pdf -> range -> unit
val hFlip : pdf -> range -> unit
val vFlip : pdf -> range -> unit
val crop : pdf -> range -> float -> float -> float -> float -> unit
val setMediabox : pdf -> range -> float -> float -> float -> float -> unit
val setCropBox : pdf -> range -> float -> float -> float -> float -> unit
val setTrimBox : pdf -> range -> float -> float -> float -> float -> unit
val setBleedBox : pdf -> range -> float -> float -> float -> float -> unit
val pageInfoJSON : pdf -> Pdfio.rawbytes
val setArtBox : pdf -> range -> float -> float -> float -> float -> unit
val getMediaBox : pdf -> int -> float * float * float * float
val getCropBox : pdf -> int -> float * float * float * float
val getArtBox : pdf -> int -> float * float * float * float
val getBleedBox : pdf -> int -> float * float * float * float
val getTrimBox : pdf -> int -> float * float * float * float
val removeCrop : pdf -> range -> unit
val removeArt : pdf -> range -> unit
val removeTrim : pdf -> range -> unit
val removeBleed : pdf -> range -> unit
val hardBox : pdf -> range -> string -> unit
val copyBox : pdf -> range -> string -> string -> bool -> unit
val centerToFit : pdf -> range -> float -> float -> unit
val centerToFitPaper : pdf -> range -> int -> unit
val stretch : pdf -> range -> float -> float -> unit
val trimMarks : pdf -> range -> unit
val showBoxes : pdf -> range -> unit

(* CHAPTER 4. Encryption and Decryption *)

(* CHAPTER 5. Compression *)
val compress : pdf -> unit
val decompress : pdf -> unit
val squeezeInMemory : pdf -> unit

(* CHAPTER 6. Bookmarks *)
val startGetBookmarkInfo : pdf -> unit
val endGetBookmarkInfo : unit -> unit
val numberBookmarks : unit -> int
val getBookmarkPage : pdf -> int -> int
val getBookmarkLevel : int -> int
val getBookmarkText : int -> string
val getBookmarkOpenStatus : int -> bool
val startSetBookmarkInfo : int -> unit
val endSetBookmarkInfo : pdf -> unit
val setBookmarkPage : pdf -> int -> int -> unit
val setBookmarkLevel : int -> int -> unit
val setBookmarkText : int -> string -> unit
val setBookmarkOpenStatus : int -> bool -> unit
val getBookmarksJSON : pdf -> bool -> Pdfio.rawbytes
val setBookmarksJSON : pdf -> Pdfio.rawbytes -> unit
val bookmarksOpenToLevel : pdf -> int -> unit
val tableOfContents : pdf -> string -> float -> string -> bool -> bool -> unit

(* CHAPTER 7. Presentations *)
val presentation : pdf -> range -> string -> float -> bool -> bool -> int -> float -> unit

(* CHAPTER 8. Logos, Watermarks and Stamps *)
val stampOn : pdf -> pdf -> range -> unit
val stampUnder : pdf -> pdf -> range -> unit
val stampExtended : pdf -> pdf -> range -> bool -> bool -> float -> float -> int -> string -> unit
val combinePages : pdf -> pdf -> bool -> bool -> pdf
val addText : bool -> pdf -> range -> string -> int -> float -> float -> float -> int -> int -> string -> float -> float -> float -> float -> bool -> string -> bool -> float -> Cpdfutil.justification -> bool -> bool -> int -> bool -> string -> float -> unit
val addRectangle : pdf -> range -> float -> float -> int -> float -> float -> float -> float -> float -> bool -> float -> float -> string -> bool -> unit
val textWidth : string -> string -> int
val removeText : pdf -> range -> unit
val addContent : string -> bool -> pdf -> range -> unit
val stampAsXObject : pdf -> range -> pdf -> string
 
(* CHAPTER 9. Multipage facilities *)
val twoUp : pdf -> range -> unit
val twoUpStack : pdf -> range -> unit
val impose : pdf -> range -> float -> float -> bool -> bool -> bool -> bool -> bool -> float -> float -> float -> unit
val chop : pdf -> range -> int -> int -> bool -> bool -> bool -> unit
val chopH : pdf -> range -> bool -> float -> unit
val chopV : pdf -> range -> bool -> float -> unit
val padBefore : pdf -> range -> unit
val padAfter : pdf -> range -> unit
val padEvery : pdf -> int -> unit
val padMultiple : pdf -> int -> unit
val padMultipleBefore : pdf -> int -> unit

(* CHAPTER 10. Annotations *)
val annotationsJSON : pdf -> range -> string -> string -> Pdfio.rawbytes
val removeAnnotations : pdf -> range -> string -> string -> unit
val setAnnotationsJSON : pdf -> Pdfio.rawbytes -> unit
val flattenAnnotations : pdf -> range -> string -> string -> unit
val copyAnnotations : pdf -> pdf -> range -> unit
val addRedactionAnnotation : pdf -> range -> float -> float -> float -> float -> string -> string -> float -> unit

(* CHAPTER 11. Document Information and Metadata *)
val getVersion : pdf -> int
val getMajorVersion : pdf -> int
val isLinearized : string -> bool
val hasObjectStreams : pdf -> bool
val id1 : pdf -> string
val id2 : pdf -> string
val hasAcroForm : pdf -> bool
val startGetSubformats : pdf -> int
val getSubformat : int -> string
val endGetSubformats : unit -> unit
val getTitle : pdf -> string
val getAuthor : pdf -> string
val getSubject : pdf -> string
val getKeywords : pdf -> string
val getCreator : pdf -> string
val getProducer : pdf -> string
val getCreationDate : pdf -> string
val getModificationDate : pdf -> string
val getTitleXMP : pdf -> string
val getAuthorXMP : pdf -> string
val getSubjectXMP : pdf -> string
val getKeywordsXMP : pdf -> string
val getCreatorXMP : pdf -> string
val getProducerXMP : pdf -> string
val getCreationDateXMP : pdf -> string
val getModificationDateXMP : pdf -> string
val getDateComponents : string -> Pdfdate.t
val dateStringOfComponents : int -> int -> int -> int -> int -> int -> int -> int -> string
val setTitle : pdf -> string -> unit
val setAuthor : pdf -> string -> unit
val setSubject : pdf -> string -> unit
val setKeywords : pdf -> string -> unit
val setCreator : pdf -> string -> unit
val setProducer : pdf -> string -> unit
val setCreationDate : pdf -> string -> unit
val setModificationDate : pdf -> string -> unit
val markTrapped : pdf -> unit
val markUntrapped : pdf -> unit
val markTrappedXMP : pdf -> unit
val markUntrappedXMP : pdf -> unit
val setTitleXMP : pdf -> string -> unit
val setAuthorXMP : pdf -> string -> unit
val setSubjectXMP : pdf -> string -> unit
val setKeywordsXMP : pdf -> string -> unit
val setCreatorXMP : pdf -> string -> unit
val setProducerXMP : pdf -> string -> unit
val setCreationDateXMP : pdf -> string -> unit
val setModificationDateXMP : pdf -> string -> unit
val hasBox : pdf -> int -> string -> bool
val numAnnots : pdf -> int -> int
val getPageRotation : pdf -> int -> int
val getPageLayout : pdf -> int
val setPageLayout : pdf -> int -> unit
val getPageMode : pdf -> int 
val setPageMode : pdf -> int -> unit
val hideToolbar : pdf -> bool -> unit
val getHideToolbar : pdf -> bool
val hideMenubar : pdf -> bool -> unit
val getHideMenubar : pdf -> bool
val hideWindowUi : pdf -> bool -> unit
val getHideWindowUi : pdf -> bool
val fitWindow : pdf -> bool -> unit
val getFitWindow : pdf -> bool
val centerWindow : pdf -> bool -> unit
val getCenterWindow : pdf -> bool
val displayDocTitle : pdf -> bool -> unit
val getDisplayDocTitle : pdf -> bool
val getNonFullScreenPageMode : pdf -> int
val nonFullScreenPageMode : pdf -> int -> unit
val openAtPage : pdf -> bool -> int -> unit
val openAtPageCustom : pdf -> string -> unit
val setMetadataFromFile : pdf -> string -> unit
val setMetadataFromByteArray : pdf -> Pdfio.rawbytes -> unit
val getMetadata : pdf -> Pdfio.rawbytes
val removeMetadata : pdf -> unit
val createMetadata : pdf -> unit
val setMetadataDate : pdf -> string -> unit
val addPageLabels : pdf -> int -> string -> int -> range -> bool -> unit
val removePageLabels : pdf -> unit
val startGetPageLabels : pdf -> int
val getPageLabelStyle : int -> int
val getPageLabelPrefix : int -> string
val getPageLabelOffset : int -> int
val getPageLabelRange : int -> int
val endGetPageLabels : unit -> unit
val getPageLabelStringForPage : pdf -> int -> string
val compositionJSON : int -> pdf -> Pdfio.rawbytes
val setLanguage : pdf -> string -> unit
val getLanguage : pdf -> string
val removeAllMetadata : pdf -> unit
val addPageLabelsJSON : pdf -> Pdfio.rawbytes -> unit
val signatureInfoJSON : pdf -> Pdfio.rawbytes

(* CHAPTER 12. File Attachments *)
val attachFile : string -> pdf -> unit
val attachFileToPage : string -> pdf -> int -> unit
val attachFileFromMemory : Pdfio.rawbytes -> string -> int -> unit
val attachFileToPageFromMemory : Pdfio.rawbytes -> string -> int -> int -> unit
val removeAttachedFiles : pdf -> unit
val startGetAttachments : pdf -> unit
val endGetAttachments : unit -> unit
val numberGetAttachments : unit -> int
val getAttachmentName : int -> string
val getAttachmentPage : int -> int
val getAttachmentData : int -> Pdfio.rawbytes 
val attachFileExtended : string -> pdf -> int -> string -> string -> unit
val getAttachmentDescription : int -> string
val getAttachmentRelationship : int -> string
val attachmentsJSON : pdf -> bool -> Pdfio.rawbytes
val addAttachmentsJSON : pdf -> Pdfio.rawbytes -> unit

(* CHAPTER 13. Images *)
val startGetImages : int -> bool -> int
val getImageObjNum : int -> int
val getImagePages : int -> string
val getImageName : int -> string
val getImageHeight : int -> int
val getImageWidth : int -> int
val getImageSize : int -> int
val getImageBPC : int -> int
val getImageColSpace : int -> string
val getImageFilter : int -> string
val endGetImages : unit -> unit
val startGetImageResolution : int -> float -> bool -> int
val getImageResolutionPageNumber : int -> int
val getImageResolutionImageName : int -> string
val getImageResolutionXPixels : int -> int
val getImageResolutionYPixels : int -> int
val getImageResolutionXRes : int -> float
val getImageResolutionYRes : int -> float
val getImageResolutionObjNum : int -> int
val endGetImageResolution : unit -> unit
val imageResolutionJSON : int -> float -> bool -> Pdfio.rawbytes
val imagesJSON : int -> bool -> Pdfio.rawbytes
val extractImages : pdf -> range -> string -> bool -> bool -> unit
val extractSingleImage : pdf -> int -> string -> bool -> unit
val processImages : pdf -> range -> float -> float -> float -> string -> float -> float -> float -> float -> bool -> unit
val rasterize : pdf -> range -> string -> float -> unit
val outputImages : pdf -> range -> string -> string -> float -> unit

(* CHAPTER 14. Fonts *)
val numberFonts : unit -> int
val getFontPage : int -> int
val getFontName : int -> string
val getFontType : int -> string
val getFontEncoding : int -> string
val startGetFontInfo : int -> unit
val endGetFontInfo : unit -> unit
val fontsJSON : pdf -> Pdfio.rawbytes
val copyFont : pdf -> pdf -> range -> int -> string -> unit
val removeFonts : int -> unit
val startGetMissingFonts : pdf -> range -> int
val getMissingFontPage : int -> int
val getMissingFontName : int -> string
val getMissingFontType : int -> string
val getMissingFontBaseFont : int -> string
val getMissingFontEncoding : int -> string
val endGetMissingFonts : unit -> unit
val embedMissingFonts : string -> string -> unit
val extractFontFile : pdf -> int -> string -> Pdfio.rawbytes
val startGetFontTable : pdf -> int -> string -> int
val getFontTableCode : int -> int
val getFontTableUnicode : int -> string
val getFontTableUTF8 : int -> string
val getFontTableUnicodeName : int -> string
val getFontTableGlyphName : int -> string
val endGetFontTable : unit -> unit

(* CHAPTER 15. PDF and JSON *)
val jsonUTF8 : bool -> unit
val outputJSON : string -> bool -> bool -> bool -> int -> unit
val outputJSONMemory : bool -> bool -> bool -> int -> Pdfio.rawbytes 
val fromJSON : string -> pdf
val fromJSONMemory : Pdfio.rawbytes -> pdf
val pageContentJSON : pdf -> range -> Pdfio.rawbytes

(* CHAPTER 16. Optional Content Groups *)
val startGetOCGList : int -> int
val ocgListEntry : int -> string
val endGetOCGList : unit -> unit
val ocgCoalesce : int -> unit
val ocgRename : int -> string -> string -> unit
val ocgOrderAll : int -> unit
val ocgRemove : pdf -> unit
val ocgReplace : pdf -> string -> unit

(* CHAPTER 17. Creating New PDFs *)
val blankDocument : float -> float -> int -> pdf
val blankDocumentPaper : int -> int -> pdf
val textToPDF : float -> float -> string -> float -> float -> float -> float -> float -> string -> pdf
val textToPDFPaper : int -> string -> float -> float -> float -> float -> float -> string -> pdf
val textToPDFMemory : float -> float -> string -> float -> float -> float -> float -> float -> Pdfio.rawbytes -> pdf
val textToPDFPaperMemory : int -> string -> float -> float -> float -> float -> float -> Pdfio.rawbytes -> pdf
val fromPNG : string -> pdf
val fromJPEG : string -> pdf
val fromPNGMemory : Pdfio.rawbytes -> pdf
val fromJPEGMemory : Pdfio.rawbytes -> pdf
val blankDocumentPDFUA : int -> string -> int -> int -> pdf
val portfolio : pdf -> string array -> string array -> string array -> unit

(* CHAPTER 18. Drawing on PDFs *)
val drawBegin : unit -> unit
val drawEnd : pdf -> range -> unit
val drawEndExtended : pdf -> range -> bool -> int -> string -> unit
val drawTo : float -> float -> unit
val drawLine : float -> float -> unit
val drawStroke : unit -> unit
val drawRect : float -> float -> float -> float -> unit
val drawBez : float -> float -> float -> float -> float -> float -> unit
val drawBez23 : float -> float -> float -> float -> unit
val drawBez13 : float -> float -> float -> float -> unit
val drawCircle : float -> float -> float -> unit
val drawStrokeColGrey : float -> unit
val drawStrokeColRGB : float -> float -> float -> unit
val drawStrokeColCYMK : float -> float -> float -> float -> unit
val drawFillColGrey : float -> unit
val drawFillColRGB : float -> float -> float -> unit
val drawFillColCYMK : float -> float -> float -> float -> unit
val drawFill : unit -> unit
val drawFillEo : unit -> unit
val drawStrokeFill : unit -> unit
val drawStrokeFillEo : unit -> unit
val drawClose : unit -> unit
val drawClip : unit -> unit
val drawClipEo : unit -> unit
val drawThick : float -> unit
val drawCap : int -> unit
val drawJoin : int -> unit
val drawMiter : float -> unit
val drawDash : string -> unit
val drawPush : unit -> unit
val drawPop : unit -> unit
val drawMatrix : float -> float -> float -> float -> float -> float -> unit
val drawMTrans : float -> float -> unit
val drawMRot : float -> float -> float -> unit
val drawMScale : float -> float -> float -> float -> unit
val drawMShearX : float -> float -> float -> unit
val drawMShearY : float -> float -> float -> unit
val drawXObjBBox : float -> float -> float -> float -> unit
val drawXObj : string -> unit
val drawEndXObj : unit -> unit
val drawUse : string -> unit
val drawJPEG : string -> string -> unit
val drawPNG : string -> string -> unit
val drawJPEGMemory : string -> Pdfio.rawbytes -> unit
val drawPNGMemory : string -> Pdfio.rawbytes -> unit
val drawImage : string -> unit
val drawFillOpacity : float -> unit
val drawStrokeOpacity : float -> unit
val drawBT : unit -> unit
val drawET : unit -> unit
val loadFont : string -> string -> unit
val drawFont : string -> unit
val drawFontSize : float -> unit
val drawText : string -> unit
val drawSText : string -> unit
val drawLeading : float -> unit
val drawCharSpace : float -> unit
val drawWordSpace : float -> unit
val drawTextScale : float -> unit
val drawRenderMode : int -> unit
val drawRise : float -> unit
val drawNL : unit -> unit
val drawNewPage : unit -> unit

(* CHAPTER 19. Miscellaneous *)
val draft : pdf -> range -> bool -> unit
val removeAllText : pdf -> range -> unit
val blackText : pdf -> range -> unit
val blackLines : pdf -> range -> unit
val blackFills : pdf -> range -> unit
val revealText : pdf -> range -> unit
val startGetSpotColours : pdf -> int
val getSpotColour : int -> string
val endGetSpotColours : unit -> unit
val thinLines : pdf -> range -> float -> unit
val copyId : pdf -> int -> unit
val removeId : pdf -> unit
val setVersion : pdf -> int -> unit
val setFullVersion : pdf -> int -> int -> unit
val removeDictEntry : pdf -> string -> unit
val removeDictEntrySearch : pdf -> string -> string -> unit
val replaceDictEntry : pdf -> string -> string -> unit
val replaceDictEntrySearch : pdf -> string -> string -> string -> unit
val getDictEntries : pdf -> string -> Pdfio.rawbytes
val removeClipping : pdf -> range -> unit
val removeJavaScript : pdf -> unit
val containsJavaScript : pdf -> bool
val removeArticleThreads : pdf -> unit
val removePagePiece : pdf -> unit
val removeOutputIntents : pdf -> unit
val removeProcsets : pdf -> unit
val removeThumbnails : pdf -> unit
val removeSearchIndex : pdf -> unit
val removeWebCapture : pdf -> unit
val removeAcroForm : pdf -> unit
val removePageComments : pdf -> unit
val sanitize : pdf -> unit
val removeMarkedContent : pdf -> range -> unit
val getObjJSON : pdf -> string -> Pdfio.rawbytes
val replaceObj : pdf -> string -> string -> unit
val removeObj : pdf -> string -> unit
val extractStream : pdf -> string -> bool -> Pdfio.rawbytes
val replaceStream : pdf -> string -> string -> unit

(* CHAPTER 20. Accessibility (PDF/UA) *)
val verifyJSON : pdf -> string -> Pdfio.rawbytes
val markAs : pdf -> int -> unit
val removeMark : pdf -> unit
val extractStructTree : pdf -> Pdfio.rawbytes
val replaceStructTree : pdf -> Pdfio.rawbytes -> unit
val removeStructTree : pdf -> unit
val markAsArtifact : pdf -> unit

(* CHAPTER 21. Redaction *)
val redactReset : unit -> unit
val redactSetSpecs : string -> string -> string -> string -> string -> unit
val redactSetLinkSpecs : string -> string -> string -> unit
val redactSetAppearance : bool -> float -> float -> float -> bool -> float -> float -> bool -> unit
val redactSetInvert : bool -> unit
val redactSetApplyAppearance : bool -> unit
val redactSetSanitize : bool -> unit
val redactPages : pdf -> range -> unit
val redactShape : pdf -> range -> string -> unit
val redactApply : pdf -> range -> unit
val redactApplyType : pdf -> range -> string -> unit
val showBoundingBoxes : pdf -> range -> unit
