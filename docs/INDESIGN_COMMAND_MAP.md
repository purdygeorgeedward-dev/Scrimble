# Scrimble ↔ InDesign: complete command cross-reference

Purpose: move the existing functions to familiar locations for InDesign users. This is a source audit and migration map, not a claim of feature or file-format parity. Reference baseline: the supplied classic/2020–2021 InDesign workspace and Adobe's official documentation. The cumulative Scrimble candidate preserves native Scribus actions.

**Legend:** D = closely matching operation; P = partial or different workflow; S = Scrimble-specific; C = submenu container. A source action is not evidence of Android runtime behavior. Where an exact Adobe menu path is uncertain the table lists the functional family rather than claiming a literal command.

Current Android implementation: [Familiar mobile menus — implementation pass](INDESIGN_MENU_LAYOUT.md). The original source inventory below is preserved for migration traceability.

## Proposed menu order

| InDesign menu | Current Scrimble location | Proposed grouping |
|---|---|---|
| File | File | New/Open/Save, Place, Export, Package, Print |
| Edit | Edit and Item > Duplicate | Undo, clipboard, selection, Find/Change, preferences |
| Layout | Page, Extras | Pages, parent pages, guides, margins, TOC/index |
| Type | Insert / Item text commands / Edit Styles | Character/paragraph controls, glyphs, case, notes, path text, outlines |
| Object | Item / Insert frames/shapes | Transform, arrange, fitting, paths, group, lock, interactive and extra tools |
| Table | Table / Insert Table | Create, select, insert/delete, resize, merge |
| View | View, Page snapping, Windows panels toggle | Zoom, guides, snapping, preview and panel visibility |
| Window | Windows / dock rail | Native panels grouped by purpose, no duplicate widgets |
| Help | Help | Help, tips, community, About Scrimble |

## Toolbox cross-reference

| InDesign tool/control | Scrimble equivalent | Status | Implementation direction |
|---|---|---|---|
| Selection | Select Item (toolsSelect) | D | Keep selection as a separate editing mode. |
| Direct Selection | Edit Contents + Edit Shape/Node palette | P | Expose native node and content selection, not a second regular arrow. |
| Page | Page > Manage Page Properties; Pages panel | P | Interactive page resizing/moving needs a dedicated mode. |
| Gap | Align and Distribute + measurement | P | Interactive shared-gap adjustment missing. |
| Content Collector | Scrapbook / Inline Items / Symbols | P | Content collection queue differs. |
| Content Placer | Scrapbook and Inline Items insertion | P | Dedicated content-placement conveyor missing. |
| Type | Insert Text Frame + Edit Contents | D | Group text frame creation and text editing. |
| Type on a Path | Item > Shape Paths > Attach Text to Path | P | Native path attach exists; direct drawing tool missing. |
| Line | Insert Line | D | Native line mode. |
| Pen | Insert Bézier Curve | D | Native Bézier mode. |
| Add Anchor Point | Edit Shape / Node palette | P | Expose add-node action in Pen flyout. |
| Delete Anchor Point | Edit Shape / Node palette | P | Expose delete-node action in Pen flyout. |
| Convert Direction Point | Node palette / Bézier handles | P | Verify corner/smooth behavior. |
| Pencil | Insert Freehand Line | P | Native freehand equivalent. |
| Smooth | Node palette and handles | P | No separate smoothing-brush action verified. |
| Erase | Node removal / path editing | P | No matching path eraser gesture. |
| Rectangle Frame | Insert Image Frame | D | Native rectangular image frame. |
| Ellipse Frame | Ellipse shape → Convert to Image Frame | P | Provide direct frame flyout later. |
| Polygon Frame | Polygon → Convert to Image Frame | P | Provide direct frame flyout later. |
| Rectangle | Insert Shape (rectangle) | D | Existing auto-shape selector. |
| Ellipse | Insert Shape (ellipse) | D | Existing auto-shape selector. |
| Polygon | Insert Polygon | D | Native polygon parameters and flyout. |
| Scissors | Split Polygons / Edit Shape | P | Interactive split at clicked point requires audit. |
| Free Transform | Selection handles + Properties XYZ | P | No unified interactive mode yet. |
| Rotate | Rotate Item | D | Native rotation mode. |
| Scale | Selection resize / Properties XYZ / Transform | P | Separate tool not yet mapped. |
| Shear | Duplicate/Transform | P | Verify actual shear options before exposing. |
| Gradient Swatch | Properties fill gradient / gradient vector mode | P | Expose existing editing mode after verification. |
| Gradient Feather | Properties transparency gradient | P | Interactive opacity-gradient drag needs testing. |
| Note | Marks / Foot-Endnote / PDF annotations | P | Editorial note differs from document footnotes. |
| Color Theme | Colors and Fills / Eyedropper | P | Automatic palette extraction is not verified. |
| Eyedropper | Eye Dropper; Copy Item Properties | D | Separate color sampling and property copying. |
| Measure | Measurements (toolsMeasurements) | D | Native measure mode. |
| Hand | Pan Document (toolsPan) | D | Default Android tool; drag, pinch, double-tap fit page. |
| Zoom | Zoom in or out (toolsZoom) | D | Native magnifier, supplemented by pinch. |
| Fill/Stroke target | Properties > Colors and Fills / Line | P | Expose target selector and swatches. |
| Swap Fill/Stroke | Properties fill/stroke fields | P | One-tap swap needs native action. |
| Default Fill/Stroke | Properties and document defaults | P | Explicit reset action needs audit. |
| Container/Text formatting target | Properties and Content Properties | P | Expose object/text scope in top control bar. |
| Apply color, gradient, none | Properties fill controls / Colors and Fills | D | Expose convenient real control. |
| Screen Mode | View > Preview; Panels button | P | Normal/Preview available; Bleed, Slug, Presentation not all equivalent. |

## Current 23 native rail actions

| Action ID | InDesign workflow |
|---|---|
| toolsPan | Hand |
| toolsSelect | Selection |
| toolsEditContents | Direct Selection / Type editing |
| toolsInsertTextFrame | Type |
| toolsInsertLine | Line |
| toolsInsertBezier | Pen |
| toolsInsertFreehandLine | Pencil |
| toolsInsertImageFrame | Rectangle Frame |
| toolsInsertShape | Rectangle/Ellipse |
| toolsInsertPolygon | Polygon |
| toolsRotate | Rotate |
| toolsInsertArc | No separate Adobe arc tool |
| toolsInsertSpiral | No separate Adobe spiral tool |
| toolsMeasurements | Measure |
| toolsEyeDropper | Eyedropper |
| toolsCopyProperties | Eyedropper property sampling |
| toolsZoom | Zoom |
| toolsInsertTable | Table > Create Table |
| toolsInsertRenderFrame | Scrimble-specific render-frame tool |
| toolsLinkTextFrame | Text frame ports |
| toolsUnlinkTextFrame | Disconnect frame ports |
| toolsEditWithStoryEditor | Edit in Story Editor |
| toolsInsertCalligraphicLine | Scrimble-specific calligraphy tool |

Keep all existing tools. Group related actions in flyouts, not duplicate implementations. Pan is the Android default; on desktop retain existing behavior. No new icon art without approval.

## Source menu inventory

334 rows include nested submenu containers and dynamic entries. Inventory extracted from active literal menu registrations in the current main-window source, with conditional/plugin and runtime-generated items noted. Commented debug actions and separators excluded. Dynamic plugin commands and context menus vary and are not claimed to be exhaustively enumerable from static registration. All listed paths are current Scrimble locations unless the Adobe target column says otherwise.

### File

| Scrimble path | Menu item | Source action/menu ID | InDesign equivalent or target | Status |
|---|---|---|---|---|
| File | New... | fileNew | File > New > Document | D |
| File | New from Template... | fileNewFromTemplate | File > New / Open template | P |
| File | Open... | fileOpen | File — Open... | D |
| File | Open Recent | FileOpenRecent | File — Open Recent | D |
| File | Close | fileClose | File — Close | D |
| File | Save | fileSave | File — Save | D |
| File | Save As... | fileSaveAs | File — Save As... | D |
| File | Revert to Saved | fileRevert | File — Revert to Saved | D |
| File | Collect for Output... | fileCollect | File > Package | D |
| File | Import | FileImport | File > Place | C |
| File > Import | Get Text... | fileImportText | File > Place | D |
| File > Import | Append Text... | fileImportAppendText | File > Place into existing text flow | P |
| File > Import | Get Image... | fileImportImage | File > Place | D |
| File > Import | Get Vector File... | fileImportVector | File > Place | D |
| File | Export | FileExport | File > Export | C |
| File > Export | Save Text... | fileExportText | File > Export (format options differ) | P |
| File > Export | Save as EPS... | fileExportAsEPS | File > Export (format options differ) | P |
| File | Document Setup... | fileDocSetup | File — Document Setup... | D |
| File | Preferences... | filePreferences | Edit > Preferences (Windows) | D |
| File | Create PDF... | fileExportAsPDF | File > Export (format options differ) | P |
| File | Print... | filePrint | File — Print... | D |
| File | Print Preview... | PrintPreview | Print dialog preview / View > Screen Mode | P |
| File | Output Preview | FileOutputPreview | Window > Output > Separations Preview | C |
| File > Output Preview | PDF... | OutputPreviewPDF | Window > Output > Separations Preview — PDF... | P |
| File > Output Preview | PostScript... | OutputPreviewPS | Window > Output > Separations Preview — PostScript... | P |
| File | Quit | fileQuit | File — Quit | D |
| File > Open Recent | Recent documents | runtime | File > Open Recent | D |

### Edit

| Scrimble path | Menu item | Source action/menu ID | InDesign equivalent or target | Status |
|---|---|---|---|---|
| Edit | Undo | editUndoAction | Edit — Undo | D |
| Edit | Redo | editRedoAction | Edit — Redo | D |
| Edit | Item Action Mode | editActionMode | Scrimble-specific item-scoped undo | S |
| Edit | Cut | editCut | Edit — Cut | D |
| Edit | Copy | editCopy | Edit — Copy | D |
| Edit | Paste | editPaste | Edit — Paste | D |
| Edit | Paste Plain Text | editPastePlainText | Edit > Paste Without Formatting | D |
| Edit | Delete | itemDelete | Edit > Clear | D |
| Edit | Contents | EditContents | Edit / Direct Selection content clipboard | C |
| Edit > Contents | Copy | editCopyContents | Edit / Direct Selection content clipboard — Copy | P |
| Edit > Contents | Paste | editPasteContents | Edit / Direct Selection content clipboard — Paste | P |
| Edit > Contents | Paste (Absolute) | editPasteContentsAbs | Edit / Direct Selection content clipboard — Paste (Absolute) | P |
| Edit > Contents | Clear | editClearContents | Edit / Direct Selection content clipboard — Clear | P |
| Edit > Contents | Truncate | editTruncateContents | Edit / Direct Selection content clipboard — Truncate | P |
| Edit | Select All | editSelectAll | Edit — Select All | D |
| Edit | Advanced Select All... | editSelectAllOnLayer | Layers panel / advanced selection filtering | P |
| Edit | Deselect All | editDeselectAll | Edit — Deselect All | D |
| Edit | Search/Replace... | editSearchReplace | Edit > Find/Change | D |
| Edit | Edit Text with Story Editor... | toolsEditWithStoryEditor | Edit > Edit in Story Editor | D |
| Edit | Edit Image... | editEditWithImageEditor | Links panel > Edit Original | P |
| Edit | Edit Source... | editEditRenderSource | Render frame source editor | S |
| Edit | Colors and Fills... | editColorsAndFills | Window > Color > Swatches / Gradient | D |
| Edit | Replace Colors... | editReplaceColors | Swatches / Find-Change Color | P |
| Edit | Styles... | editStyles | Window > Styles > Paragraph/Character Styles | D |
| Edit | Marks... | editMarks | Type > Notes / Text Variables / Cross References | P |
| Edit | Notes Styles... | editNotesStyles | Type > Notes / Text Variables / Cross References | P |
| Edit | Master Pages... | editMasterPages | Pages panel > Parent Pages | D |
| Edit | JavaScripts... | editJavascripts | Window > Utilities > Scripts; PDF scripting differs | P |
| Edit | Paste Recent | EditPasteRecent | Edit > Paste / clipboard history | P |

### Item

| Scrimble path | Menu item | Source action/menu ID | InDesign equivalent or target | Status |
|---|---|---|---|---|
| Item | Duplicate/Transform | DuplicateTransform | Object > Transform | C |
| Item > Duplicate/Transform | Duplicate | itemDuplicate | Edit > Duplicate | D |
| Item > Duplicate/Transform | Multiple Duplicate... | itemMulDuplicate | Edit > Step and Repeat | D |
| Item > Duplicate/Transform | Transform... | itemTransform | Object > Transform / Transform Again | P |
| Item | Grouping | Grouping | Object > Group/Ungroup | C |
| Item > Grouping | Group | itemGroup | Object > Group/Ungroup — Group | D |
| Item > Grouping | Ungroup | itemUngroup | Object > Group/Ungroup — Ungroup | D |
| Item > Grouping | Adjust Group | itemGroupAdjust | Object > Fitting / group bounds | P |
| Item | Locking | Locking | Object > Lock | C |
| Item > Locking | Is Locked | itemLock | Object > Lock / Unlock | D |
| Item > Locking | Size is Locked | itemLockSize | Transform panel > Constrain Proportions; size lock differs | P |
| Item > Locking | Aspect ratio is Locked | itemLockAspectRatio | Transform panel > Constrain Proportions; size lock differs | P |
| Item | Level | ItemLevel | Object > Arrange | C |
| Item > Level | Raise | itemRaise | Object > Arrange > Bring Forward | D |
| Item > Level | Lower | itemLower | Object > Arrange > Send Backward | D |
| Item > Level | Raise to Top | itemRaiseToTop | Object > Arrange > Bring to Front | D |
| Item > Level | Lower to Bottom | itemLowerToBottom | Object > Arrange > Send to Back | D |
| Item | Send to Layer | ItemLayer | Layers panel > move selected item to layer | D |
| Item | Send to | SendTo | Window > Libraries / reusable assets | C |
| Item > Send to | Scrapbook | ItemSendToScrapbook | Libraries / snippets | P |
| Item > Send to | Patterns | itemSendToPattern | Scrimble fill pattern resources | S |
| Item > Send to | Inline Items | itemSendToInline | Libraries / snippets | P |
| Item | Convert to | ItemConvertTo | Object > Content / Convert Shape | C |
| Item > Convert to | Text Frame | itemConvertToTextFrame | Object > Content / Convert Shape — Text Frame | P |
| Item > Convert to | Image Frame | itemConvertToImageFrame | Object > Content / Convert Shape — Image Frame | P |
| Item > Convert to | Polygon | itemConvertToPolygon | Object > Content / Convert Shape — Polygon | P |
| Item > Convert to | Bezier Curve | itemConvertToBezierCurve | Object > Content / Convert Shape — Bezier Curve | P |
| Item > Convert to | Outlines | itemConvertToOutlines | Type > Create Outlines | D |
| Item > Convert to | Symbol | itemConvertToSymbolFrame | Libraries / snippets | P |
| Item | Adjust | Adjust | Object > Fitting | C |
| Item > Adjust | Adjust Frame Height to Text | itemAdjustFrameHeightToText | Object > Fitting > Fit Frame to Content | D |
| Item > Adjust | Adjust Frame to Image | itemAdjustFrameToImage | Object > Fitting > Fit Frame to Content | D |
| Item > Adjust | Adjust Image to Frame | itemAdjustImageToFrame | Object > Fitting > Fit Content to Frame (check aspect behavior) | P |
| Item | Shape Paths | ItemPathOps | Object > Paths / Pathfinder / Pen | C |
| Item > Shape Paths | Edit Shape... | itemShapeEdit | Direct Selection / Pen anchor edit | P |
| Item > Shape Paths | Combine Polygons | itemCombinePolygons | Object > Paths > Make/Release Compound Path / Pathfinder | P |
| Item > Shape Paths | Split Polygons | itemSplitPolygons | Object > Paths > Make/Release Compound Path / Pathfinder | P |
| Item > Shape Paths | Attach Text to Path | itemAttachTextToPath | Type > Type on a Path / Type on a Path tool | P |
| Item > Shape Paths | Detach Text from Path | itemDetachTextFromPath | Type > Type on a Path / Type on a Path tool | P |
| Item | Image | Image | Window > Links / Object > Fitting | C |
| Item > Image | Update Image | itemUpdateImage | Links panel > Update Link | D |
| Item > Image | Image Effects... | styleImageEffects | Object > Effects; raster processing differs | P |
| Item > Image | Extended Image Properties... | itemExtendedImageProperties | Object > Clipping Path / Links properties | P |
| Item > Image | Embed Image | itemToggleInlineImage | Links panel > Embed Link | D |
| Item > Image | Preview Settings | ItemPreviewSettings | View > Display Performance | C |
| Item > Image > Preview Settings | Image Visible | itemImageIsVisible | View > Display Performance — Image Visible | P |
| Item > Image > Preview Settings | Full Resolution | itemPreviewFull | View > Display Performance — Full Resolution | P |
| Item > Image > Preview Settings | Normal Resolution | itemPreviewNormal | View > Display Performance — Normal Resolution | P |
| Item > Image > Preview Settings | Low Resolution | itemPreviewLow | View > Display Performance — Low Resolution | P |
| Item | Text Features | TextFeatures | Window > Type & Tables > Character/Paragraph; Control | C |
| Item > Text Features | Style Search | itemStyleSearch | Quick Apply / Styles panels | P |
| Item > Text Features | Left | alignLeft | Window > Type & Tables > Character/Paragraph; Control — Left | D |
| Item > Text Features | Center | alignCenter | Window > Type & Tables > Character/Paragraph; Control — Center | D |
| Item > Text Features | Right | alignRight | Window > Type & Tables > Character/Paragraph; Control — Right | D |
| Item > Text Features | Block | alignBlock | Window > Type & Tables > Character/Paragraph; Control — Block | D |
| Item > Text Features | Forced | alignForced | Window > Type & Tables > Character/Paragraph; Control — Forced | D |
| Item > Text Features | Normal | typeEffectNormal | Window > Type & Tables > Character/Paragraph; Control — Normal | D |
| Item > Text Features | Underline | typeEffectUnderline | Window > Type & Tables > Character/Paragraph; Control — Underline | D |
| Item > Text Features | Underline Words | typeEffectUnderlineWords | Character panel underline options; word-only behavior differs | P |
| Item > Text Features | Strike Through | typeEffectStrikeThrough | Window > Type & Tables > Character/Paragraph; Control — Strike Through | D |
| Item > Text Features | All Caps | typeEffectAllCaps | Window > Type & Tables > Character/Paragraph; Control — All Caps | D |
| Item > Text Features | Small Caps | typeEffectSmallCaps | Window > Type & Tables > Character/Paragraph; Control — Small Caps | D |
| Item > Text Features | Superscript | typeEffectSuperscript | Window > Type & Tables > Character/Paragraph; Control — Superscript | D |
| Item > Text Features | Subscript | typeEffectSubscript | Window > Type & Tables > Character/Paragraph; Control — Subscript | D |
| Item > Text Features | Outline | typeEffectOutline | Character stroke / object effects, not Create Outlines | P |
| Item > Text Features | Shadow | typeEffectShadow | Character stroke / object effects, not Create Outlines | P |
| Item > Text Features | Clear Direct Character Formatting | styleClearDirectCharFormatting | Styles panels > Clear Overrides | D |
| Item > Text Features | Clear Direct Paragraph Formatting | styleClearDirectParagraphFormatting | Styles panels > Clear Overrides | D |
| Item | Text Frame Links | TextLinking | Selection tool > frame input/output ports | C |
| Item > Text Frame Links | Link Text Frames | toolsLinkTextFrame | Selection tool > frame input/output ports — Link Text Frames | P |
| Item > Text Frame Links | Unlink Text Frames | toolsUnlinkTextFrame | Selection tool > frame input/output ports — Unlink Text Frames | P |
| Item > Text Frame Links | Unlink Text Frames and Cut Text | toolsUnlinkTextFrameAndCutText | Selection tool > frame input/output ports — Unlink Text Frames and Cut Text | P |
| Item > Text Frame Links | Select All in Text Chain | itemSelectChain | Selection tool > frame input/output ports — Select All in Text Chain | P |
| Item | Text Transformation | TextTransformation | Type > Change Case | C |
| Item > Text Transformation | lowercase | itemTextTransformLowercase | Type > Change Case — lowercase | D |
| Item > Text Transformation | UPPERCASE | itemTextTransformUppercase | Type > Change Case — UPPERCASE | D |
| Item > Text Transformation | Sentence case | itemTextTransformSentencecase | Type > Change Case — Sentence case | D |
| Item > Text Transformation | Capitalize | itemTextTransformCapitalize | Type > Change Case — Capitalize | D |
| Item > Text Transformation | tOGGLE cASE | itemTextTransformToggleCase | Scrimble toggle case extension | S |
| Item | PDF Options | ItemPDFOptions | Window > Interactive > Buttons and Forms / Bookmarks | C |
| Item > PDF Options | Is PDF Annotation | itemPDFIsAnnotation | Window > Interactive > Buttons and Forms / Bookmarks — Is PDF Annotation | P |
| Item > PDF Options | Is PDF Bookmark | itemPDFIsBookmark | Window > Interactive > Buttons and Forms / Bookmarks — Is PDF Bookmark | P |
| Item > PDF Options | Annotation Properties... | itemPDFAnnotationProps | Window > Interactive > Buttons and Forms / Bookmarks — Annotation Properties... | P |
| Item > PDF Options | Field Properties... | itemPDFFieldProps | Window > Interactive > Buttons and Forms / Bookmarks — Field Properties... | P |
| Item | Welding | Weld | Scrimble-specific welding | C |
| Item > Welding | Weld Items | itemWeld | Scrimble-specific welding — Weld Items | S |
| Item > Welding | Unweld Items | itemsUnWeld | Scrimble-specific welding — Unweld Items | S |
| Item > Welding | Edit Weld | itemEditWeld | Scrimble-specific welding — Edit Weld | S |
| Item | Marks | Marks | Type > Cross-References / Text Variables / Notes | C |
| Item > Marks | Edit Mark | editMark | Type > Cross-References / Text Variables / Notes — Edit Mark | P |
| Item | Attributes... | itemAttributes | Object > Object Export Options / metadata | P |
| Item > Send to > Scrapbook | Saved entries | runtime | Libraries / snippets | P |
| Item > Send to Layer | Layer entries | runtime | Layers panel | D |

### Insert

| Scrimble path | Menu item | Source action/menu ID | InDesign equivalent or target | Status |
|---|---|---|---|---|
| Insert | Frames... | insertFrame | Toolbox / Type — Frames... | P |
| Insert | Text Frame | toolsInsertTextFrame | Type tool | D |
| Insert | Image Frame | toolsInsertImageFrame | Rectangle Frame tool | D |
| Insert | Render Frame | toolsInsertRenderFrame | Scrimble render frame | S |
| Insert | Table | toolsInsertTable | Table > Create/Insert Table | D |
| Insert | Shape | toolsInsertShape | Rectangle/Ellipse/Polygon tools | D |
| Insert | Polygon | toolsInsertPolygon | Rectangle/Ellipse/Polygon tools | D |
| Insert | Arc | toolsInsertArc | Native arc/spiral/calligraphy tools; no exact Adobe counterpart | S |
| Insert | Spiral | toolsInsertSpiral | Native arc/spiral/calligraphy tools; no exact Adobe counterpart | S |
| Insert | Line | toolsInsertLine | Line tool | D |
| Insert | Bezier Curve | toolsInsertBezier | Pen tool | D |
| Insert | Freehand Line | toolsInsertFreehandLine | Pencil tool | P |
| Insert | Calligraphic Line | toolsInsertCalligraphicLine | Native arc/spiral/calligraphy tools; no exact Adobe counterpart | S |
| Insert | Sticky Tools | stickyTools | Toolbox / Type — Sticky Tools | P |
| Insert | Glyph... | insertGlyph | Type > Glyphs | D |
| Insert | Character | InsertChar | Type > Insert Special Character / Glyphs | C |
| Insert > Character | Page Number | unicodePageNumber | Type > Insert Special Character > Markers > Current Page Number | D |
| Insert > Character | Number of Pages | unicodePageCount | Type > Text Variables > Last Page Number; may not be page count | P |
| Insert > Character | Soft Hyphen | unicodeSoftHyphen | Type > Insert Special Character > Hyphens and Dashes | D |
| Insert > Character | Non Breaking Hyphen | unicodeNonBreakingHyphen | Type > Insert Special Character > Hyphens and Dashes | D |
| Insert > Character | Zero Width Joiner | unicodeZWJ | Type > Glyphs / Insert Special Character | P |
| Insert > Character | Zero Width Non-Joiner | unicodeZWNJ | Type > Glyphs / Insert Special Character | P |
| Insert > Character | Copyright | unicodeCopyRight | Type > Insert Special Character > Symbols | D |
| Insert > Character | Registered Trademark | unicodeRegdTM | Type > Insert Special Character > Symbols | D |
| Insert > Character | Trademark | unicodeTM | Type > Insert Special Character > Symbols | D |
| Insert > Character | Solidus | unicodeSolidus | Type > Glyphs / Insert Special Character | P |
| Insert > Character | Bullet | unicodeBullet | Type > Insert Special Character > Symbols | D |
| Insert > Character | Middle Dot | unicodeMidpoint | Type > Glyphs / Insert Special Character | P |
| Insert > Character | Ellipsis | unicodeEllipsis | Type > Insert Special Character > Symbols | D |
| Insert > Character | Em Dash | unicodeDashEm | Type > Insert Special Character > Hyphens and Dashes | D |
| Insert > Character | En Dash | unicodeDashEn | Type > Insert Special Character > Hyphens and Dashes | D |
| Insert > Character | Figure Dash | unicodeDashFigure | Type > Glyphs / Insert Special Character | P |
| Insert > Character | Quotation Dash | unicodeDashQuotation | Type > Glyphs / Insert Special Character | P |
| Insert | Quote | InsertQuote | Type > Insert Special Character > Quotation Marks / Glyphs | C |
| Insert > Quote | Apostrophe | unicodeQuoteApostrophe | Type > Insert Special Character > Quotation Marks / Glyphs — Apostrophe | P |
| Insert > Quote | Straight Double | unicodeQuoteStraight | Type > Insert Special Character > Quotation Marks / Glyphs — Straight Double | P |
| Insert > Quote | Single Left | unicodeQuoteSingleLeft | Type > Insert Special Character > Quotation Marks / Glyphs — Single Left | P |
| Insert > Quote | Single Right | unicodeQuoteSingleRight | Type > Insert Special Character > Quotation Marks / Glyphs — Single Right | P |
| Insert > Quote | Double Left | unicodeQuoteDoubleLeft | Type > Insert Special Character > Quotation Marks / Glyphs — Double Left | P |
| Insert > Quote | Double Right | unicodeQuoteDoubleRight | Type > Insert Special Character > Quotation Marks / Glyphs — Double Right | P |
| Insert > Quote | Single Reversed | unicodeQuoteSingleReversed | Type > Insert Special Character > Quotation Marks / Glyphs — Single Reversed | P |
| Insert > Quote | Double Reversed | unicodeQuoteDoubleReversed | Type > Insert Special Character > Quotation Marks / Glyphs — Double Reversed | P |
| Insert > Quote | Low Single Comma | unicodeQuoteLowSingleComma | Type > Insert Special Character > Quotation Marks / Glyphs — Low Single Comma | P |
| Insert > Quote | Low Double Comma | unicodeQuoteLowDoubleComma | Type > Insert Special Character > Quotation Marks / Glyphs — Low Double Comma | P |
| Insert > Quote | Single Left Guillemet | unicodeQuoteSingleLeftGuillemet | Type > Insert Special Character > Quotation Marks / Glyphs — Single Left Guillemet | P |
| Insert > Quote | Single Right Guillemet | unicodeQuoteSingleRightGuillemet | Type > Insert Special Character > Quotation Marks / Glyphs — Single Right Guillemet | P |
| Insert > Quote | Double Left Guillemet | unicodeQuoteDoubleLeftGuillemet | Type > Insert Special Character > Quotation Marks / Glyphs — Double Left Guillemet | P |
| Insert > Quote | Double Right Guillemet | unicodeQuoteDoubleRightGuillemet | Type > Insert Special Character > Quotation Marks / Glyphs — Double Right Guillemet | P |
| Insert > Quote | CJK Single Left | unicodeQuoteCJKSingleLeft | Type > Insert Special Character > Quotation Marks / Glyphs — CJK Single Left | P |
| Insert > Quote | CJK Single Right | unicodeQuoteCJKSingleRight | Type > Insert Special Character > Quotation Marks / Glyphs — CJK Single Right | P |
| Insert > Quote | CJK Double Left | unicodeQuoteCJKDoubleLeft | Type > Insert Special Character > Quotation Marks / Glyphs — CJK Double Left | P |
| Insert > Quote | CJK Double Right | unicodeQuoteCJKDoubleRight | Type > Insert Special Character > Quotation Marks / Glyphs — CJK Double Right | P |
| Insert | Spaces Breaks | InsertSpace | Type > Insert White Space / Insert Break Character | C |
| Insert > Spaces Breaks | Non Breaking Space | unicodeNonBreakingSpace | Type > Insert White Space / Insert Break Character — Non Breaking Space | D |
| Insert > Spaces Breaks | Narrow No-Break Space | unicodeNarrowNoBreakSpace | Type > Glyphs / equivalent white space differs | P |
| Insert > Spaces Breaks | En Space | unicodeSpaceEN | Type > Insert White Space / Insert Break Character — En Space | D |
| Insert > Spaces Breaks | Em Space | unicodeSpaceEM | Type > Insert White Space / Insert Break Character — Em Space | D |
| Insert > Spaces Breaks | Thin Space | unicodeSpaceThin | Type > Insert White Space / Insert Break Character — Thin Space | D |
| Insert > Spaces Breaks | Thick Space | unicodeSpaceThick | Type > Glyphs / equivalent white space differs | P |
| Insert > Spaces Breaks | Mid Space | unicodeSpaceMid | Type > Glyphs / equivalent white space differs | P |
| Insert > Spaces Breaks | Hair Space | unicodeSpaceHair | Type > Insert White Space / Insert Break Character — Hair Space | D |
| Insert > Spaces Breaks | Zero Width Space | unicodeZerowidthSpace | Type > Glyphs / equivalent white space differs | P |
| Insert > Spaces Breaks | New Line | unicodeNewLine | Type > Insert Break Character | D |
| Insert > Spaces Breaks | Column Break | unicodeColumnBreak | Type > Insert Break Character | D |
| Insert > Spaces Breaks | Frame Break | unicodeFrameBreak | Type > Insert Break Character | D |
| Insert | Ligature | InsertLigature | Type > Glyphs / OpenType ligatures | C |
| Insert > Ligature | ff | unicodeLigature_ff | Type > Glyphs / OpenType ligatures — ff | P |
| Insert > Ligature | fi | unicodeLigature_fi | Type > Glyphs / OpenType ligatures — fi | P |
| Insert > Ligature | fl | unicodeLigature_fl | Type > Glyphs / OpenType ligatures — fl | P |
| Insert > Ligature | ffi | unicodeLigature_ffi | Type > Glyphs / OpenType ligatures — ffi | P |
| Insert > Ligature | ffl | unicodeLigature_ffl | Type > Glyphs / OpenType ligatures — ffl | P |
| Insert > Ligature | ft | unicodeLigature_ft | Type > Glyphs / OpenType ligatures — ft | P |
| Insert > Ligature | st | unicodeLigature_st | Type > Glyphs / OpenType ligatures — st | P |
| Insert | Sample Text... | insertSampleText | Type > Fill with Placeholder Text | D |
| Insert | Marks | InsertMark | Type > Notes / Text Variables / Cross-References | C |
| Insert > Marks | Anchor Mark | insertMarkAnchor | Type > Notes / Text Variables / Cross-References — Anchor Mark | P |
| Insert > Marks | Foot/Endnote | insertMarkNote | Type > Insert Footnote / Endnote | D |
| Insert > Marks | Reference to Item | insertMarkItem | Type > Notes / Text Variables / Cross-References — Reference to Item | P |
| Insert > Marks | Reference to Mark | insertMark2Mark | Type > Notes / Text Variables / Cross-References — Reference to Mark | P |
| Insert > Marks | Variable Text | insertMarkVariableText | Type > Notes / Text Variables / Cross-References — Variable Text | P |
| Insert > Marks | Index Entry | insertMarkIndex | Window > Type & Tables > Index | D |

### Page

| Scrimble path | Menu item | Source action/menu ID | InDesign equivalent or target | Status |
|---|---|---|---|---|
| Page | Insert... | pageInsert | Layout > Pages > Insert Pages | D |
| Page | Import... | pageImport | Pages panel > Move Pages between documents | P |
| Page | Delete... | pageDelete | Layout > Pages > Delete Pages | D |
| Page | Copy... | pageCopy | Pages panel > Duplicate Page/Spread | D |
| Page | Move... | pageMove | Layout > Pages > Move Pages | D |
| Page | Apply Master Page... | pageApplyMasterPage | Pages panel > Apply Parent to Pages | D |
| Page | Convert to Master Page... | pageCopyToMasterPage | Pages panel > Save as Parent | P |
| Page | Manage Guides... | pageManageGuides | Layout > Create Guides | D |
| Page | Manage Page Properties... | pageManageProperties | Layout > Margins and Columns / Page tool | P |
| Page | Snap to Grid | viewSnapToGrid | View > Grids & Guides > Snap to Document Grid | D |
| Page | Snap to Guides | viewSnapToGuides | View > Grids & Guides > Snap to Guides | D |
| Page | Snap to Items | viewSnapToItems | View > Grids & Guides > Smart Guides; not identical snapping | P |

### Table

| Scrimble path | Menu item | Source action/menu ID | InDesign equivalent or target | Status |
|---|---|---|---|---|
| Table | Select | TableSelect | Table > Select | C |
| Table > Select | Cell | tableSelectCell | Table > Select — Cell | D |
| Table > Select | All Cells | tableSelectAllCells | Table > Select — All Cells | D |
| Table > Select | Row | tableSelectRow | Table > Select — Row | D |
| Table > Select | Column | tableSelectColumn | Table > Select — Column | D |
| Table > Select | Table | tableSelectTable | Table > Select — Table | D |
| Table | Insert Rows... | tableInsertRows | Table — Insert Rows... | D |
| Table | Insert Columns... | tableInsertColumns | Table — Insert Columns... | D |
| Table | Delete Rows | tableDeleteRows | Table — Delete Rows | D |
| Table | Delete Columns | tableDeleteColumns | Table — Delete Columns | D |
| Table | Merge Cells | tableMergeCells | Table — Merge Cells | D |
| Table | Unmerge Cells... | tableSplitCells | Table — Unmerge Cells... | D |
| Table | Set Row Heights... | tableSetRowHeights | Table — Set Row Heights... | D |
| Table | Set Column Widths... | tableSetColumnWidths | Table — Set Column Widths... | D |
| Table | Distribute Rows Evenly | tableDistributeRowsEvenly | Table — Distribute Rows Evenly | D |
| Table | Distribute Columns Evenly | tableDistributeColumnsEvenly | Table — Distribute Columns Evenly | D |
| Table | Adjust Frame to Table | tableAdjustFrameToTable | Object > Fitting / Table panel sizing | P |
| Table | Adjust Table to Frame | tableAdjustTableToFrame | Object > Fitting / Table panel sizing | P |
| Table | Adjust Row Height to Text | tableAdjustRowHeights | Table > Cell Options > Rows and Columns > At Least | P |

### Extras

| Scrimble path | Menu item | Source action/menu ID | InDesign equivalent or target | Status |
|---|---|---|---|---|
| Extras | Hyphenate Text | extrasHyphenateText | Paragraph panel > Hyphenation | P |
| Extras | Dehyphenate Text | extrasDeHyphenateText | Paragraph panel > Hyphenation | P |
| Extras | Generate Table Of Contents and Indexes | extrasGenerateTableOfContents | Layout > Table of Contents / Index panel | D |
| Extras | Update Marks | itemUpdateMarks | Type > Cross-References > Update | P |
| Extras | Manage Images... | extrasManageImages | Window > Links | D |
| Extras | Update Document | extrasUpdateDocument | Layout > Update TOC / link and cross-reference updates | P |

### View

| Scrimble path | Menu item | Source action/menu ID | InDesign equivalent or target | Status |
|---|---|---|---|---|
| View | Zoom | ViewZoom | View > Zoom / zoom percentage | C |
| View > Zoom | Fit to Height | viewFitInWindow | View > Fit Page in Window (existing command fits height only) | P |
| View > Zoom | Fit to Width | viewFitWidth | Zoom percentage / fit width | P |
| View > Zoom | 50% | viewFit50 | Zoom percentage control | D |
| View > Zoom | 75% | viewFit75 | Zoom percentage control | D |
| View > Zoom | 100% | viewFit100 | View > Actual Size | D |
| View > Zoom | 200% | viewFit200 | Zoom percentage control | D |
| View > Zoom | 400% | viewFit400 | Zoom percentage control | D |
| View | Preview | ViewPreview | View > Screen Mode | C |
| View > Preview | Preview Mode | viewPreviewMode | View > Screen Mode > Preview | D |
| View > Preview | Toggle White Space Review Mode | viewToggleWhiteSpaceMode | Preview / white-space review differs | P |
| View | Measurement | ViewMeasuring | View > Rulers / Preferences > Units & Increments | C |
| View > Measurement | Show Rulers | viewShowRulers | View > Show/Hide Rulers | D |
| View > Measurement | Rulers Relative to Page | viewRulerMode | Preferences > Units & Increments > Ruler Origin | P |
| View > Measurement | Rulers Relative to Each Page | viewRulerPerPage | Preferences > Units & Increments > Ruler Origin | P |
| View > Measurement | Move/Resize Value Indicator | showMouseCoordinates | Transform panel coordinates | P |
| View | Text Frames | ViewTextFrames | View > Extras / Grids & Guides / Type | C |
| View > Text Frames | Show Baseline Grid | viewShowBaseline | View > Grids & Guides > Show Baseline Grid | D |
| View > Text Frames | Show Text Frame Columns | viewShowColumnBorders | View > Grids & Guides > Show Guides / Margins | P |
| View > Text Frames | Show Text Chain | viewShowTextChain | View > Extras > Show Text Threads | D |
| View > Text Frames | Show Control Characters | viewShowTextControls | Type > Show Hidden Characters | D |
| View | Image Frames | ViewImageFrames | View > Display Performance | C |
| View > Image Frames | Show Images | viewShowImages | View > Display Performance > Fast Display | P |
| View | Document | ViewDocument | View > Extras / Grids & Guides / Screen Mode | C |
| View > Document | Show Margins | viewShowMargins | View > Grids & Guides > Show Guides / Margins | P |
| View > Document | Show Bleeds | viewShowBleeds | View > Screen Mode > Bleed | P |
| View > Document | Show Frames | viewShowFrames | View > Extras > Show Frame Edges | D |
| View > Document | Show Table Cell Outlines | viewShowTableCellFrames | View > Extras / Grids & Guides / Screen Mode — Show Table Cell Outlines | P |
| View > Document | Show Layer Indicators | viewShowLayerMarkers | Layers panel selection indicators | P |
| View | Grids and Guides | ViewGrids | View > Grids & Guides | C |
| View > Grids and Guides | Show Grid | viewShowGrid | View > Grids & Guides — Show Grid | D |
| View > Grids and Guides | Show Guides | viewShowGuides | View > Grids & Guides — Show Guides | D |

### Windows

| Scrimble path | Menu item | Source action/menu ID | InDesign equivalent or target | Status |
|---|---|---|---|---|
| Windows | Cascade | windowsCascade | Window > Arrange > Cascade | D |
| Windows | Tile | windowsTile | Window > Arrange > Tile | D |
| Windows | Toggle Palettes | specialToggleAllPalettes | Tab hides panels; fixed Panels control toggles native dock visibility | P |
| Windows | Properties | toolsProperties | Window > Properties | D |
| Windows | Content Properties | toolsContent | Window > Type & Tables / Properties | P |
| Windows | Action History | toolsActionHistory | Window > History | D |
| Windows | Align and Distribute | toolsAlignDistribute | Window > Object & Layout > Align | D |
| Windows | Outline | toolsOutline | Window > Articles / Structure; not same outline tree | P |
| Windows | Arrange Pages | toolsPages | Window > Pages | D |
| Windows | Layers | toolsLayers | Window > Layers | D |
| Windows | Bookmarks | toolsBookmarks | Window > Interactive > Bookmarks | D |
| Windows | Resources | toolsResources | Libraries / font and asset management | P |
| Windows | Scrapbook | toolsScrapbook | Libraries / font and asset management | P |
| Windows | Symbols | toolsSymbols | Libraries / font and asset management | P |
| Windows | Inline Items | toolsInline | Libraries / font and asset management | P |
| Windows | Measurements | toolsMeasurements | Measure tool / Window > Info | D |
| Windows | Preflight Verifier | toolsPreflightVerifier | Window > Output > Preflight | D |
| Windows | Document Log | toolsDocumentLog | Scrimble diagnostics | S |
| Windows | Tools | toolsToolbarTools | Window > Tools | D |
| Windows | PDF Tools | toolsToolbarPDF | Window > Interactive > Buttons and Forms | P |
| Windows | View Tools | toolsToolbarView | Window > Control / zoom and status controls | P |
| Windows | Open document entries | runtime | Window > document list | D |

### Help

| Scrimble path | Menu item | Source action/menu ID | InDesign equivalent or target | Status |
|---|---|---|---|---|
| Help | Scribus Help... | helpManual | Help > product help | D |
| Help | Chat with the Community | helpChat | Help — Chat with the Community | P |
| Help | Action Search | helpActionSearch | Help — Action Search | P |
| Help | Tooltips | helpTooltips | Preferences > Interface > Tool Tips | D |
| Help | Scribus Homepage | helpOnlineWWW | Help — Scribus Homepage | P |
| Help | Scribus Online Documentation | helpOnlineDocs | Help > product help | D |
| Help | Scribus Wiki | helpOnlineWiki | Help — Scribus Wiki | P |
| Help | Online Tutorials | HelpOnlineTutorials | Help — Online Tutorials | P |
| Help | Getting Started with Scribus | helpOnlineTutorial1 | Help — Getting Started with Scribus | P |
| Help | Check for Updates | helpCheckUpdates | Scrimble version/update or component information | S |
| Help | About Scribus | helpAboutScribus | Scrimble version/update or component information | S |
| Help | About Plugins | helpAboutPlugins | Scrimble version/update or component information | S |
| Help | About Qt | helpAboutQt | Scrimble version/update or component information | S |

## Feature gaps and next mapping work

| InDesign area | Scrimble direction |
|---|---|
| Book projects, INDD / IDML save compatibility, Publish Online, Review | Verify import/export and multi-document publication; do not advertise parity. |
| Document presets / alternate or liquid layouts | Document Setup and page properties exist; audit alternate layouts. |
| Text Wrap, Stroke, Color, Swatches, Gradient, Effects, Pathfinder, Transform | Expose actual property/transform/path components on right rail. |
| Character / paragraph / object / table / cell styles | Existing character/paragraph style manager; audit the other style classes. |
| Parent pages, sections and numbering | Reuse native master pages, Pages panel and sections; validate overriding behavior. |
| Font management, Find/Replace Font, advanced typography | Audit font and content properties, leading, tracking and OpenType support. |
| Links and preflight, package, print/export | Expose Manage Images, Preflight and Collect; verify file-provider and PDF on Android. |
| Interactive forms, animation, timing, media, ePub, data merge | Audit native PDF actions separately; no invented controls or format claims. |
| Page thumbnails | Reuse native Arrange Pages panel; verify accurate live thumbnails. |
| Touch navigation and clean view | Pan selected on open; pinch zoom; double-tap fit page in Pan; Panels hides/restores existing dock panels. |
| Contextual top bar | Current frame position/size/rotation and text font, size and alignment. Next map fill/stroke, text leading, tracking, fitting, line and wrapping. |

## Development rules

1. Relocate existing action objects, preserving IDs, text, checked and enabled state, connections, shortcuts, undo, document semantics and existing native functionality. Menu reorganization requires owner review before implementing.
2. Keep user-approved art, dark gray palette, scrollable toolbox, selectable themes, and stable working branch. Do not introduce fake buttons or graphics.
3. Test each moved action with no document, selected objects, text editing and multiple pages. Check portrait/landscape, scroll and rotation, save/reopen, print/PDF, Undo and Redo. Compile and test on Android before release.
4. Scrimble-specific commands remain discoverable under a logical advanced submenu. No unsupported format claims.

## Sources

- Adobe reference toolbox overview: https://helpx.adobe.com/content/dam/help/en/pdf/indesign_reference.pdf#page=76
- Adobe tool selection: https://helpx.adobe.com/indesign/desktop/get-started/toolbox/view-select-tools.html
- Adobe command/shortcut reference: https://helpx.adobe.com/indesign/desktop/get-started/settings-and-preferences/keyboard-shortcuts.html
- Adobe zoom: https://helpx.adobe.com/indesign/desktop/get-started/settings-and-preferences/zoom-and-view-options.html
- Adobe interface preferences: https://helpx.adobe.com/indesign/desktop/get-started/settings-and-preferences/indesign-interface-preferences.html
- Scrimble: scribus/scribus.cpp (menu registration), scribus/actionmanager.cpp (actions and labels), scribus/ui/modetoolbar.cpp, scribus/appmodehelper.cpp, scribus/ui/controlbar.cpp, scribus/manager/dock_manager.cpp. Source branch: dot/indesign-workspace, Pan commit 86cbc6f388d4ceb7736aeab971d95523d12bbdd0.
