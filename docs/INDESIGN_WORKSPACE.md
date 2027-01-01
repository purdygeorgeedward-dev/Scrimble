# Scrimble studio workspace — design and implementation pass 1

**George's reference:** four supplied 2020/2021/classic InDesign screenshots. Use their arrangement and sampled neutral grays, not proprietary artwork or screenshots as app assets. The editor must remain Scrimble, with its approved red S and splash, built on the functioning restart.6 implementation plus portrait geometry and branding fixes. Android first. This branch is intentionally not the working release branch until device verification.

## Appearance

Themes in Preferences → User Interface → theme palette. Studio Gray is the Android default; existing Light, Dark and Auto remain. Select any theme without changing a document's ink, fill, paper, margins, measurement units or font. Theme changes use the existing Qt palette mechanism and its refresh path; old custom pasteboard colors are respected.

| Theme | Chrome & tool rail | Fields | Rulers | Default pasteboard |
|---|---|---|---|---|
| Studio Gray (default, 2020 reference) | #545454 | #454545 | #212121 | #5D5D5D |
| Studio Muted (2021 reference pair) | #4B474B | #3D3C3E | #201C20 | #B4B0B4 |
| Classic Gray (older reference) | #494949 | #393939 | #1F1F1F | #606060 |

Values are dominant flat pixel samples taken from the supplied images at their original sizes. Classic field takes a dark sampled field value instead of the brighter fill so white controls remain readable. Text and accents retain legible native Qt foregrounds. The documents remain white by default.

## Workspace

Menu bar first, context-sensitive control bar directly below, central document canvas with rulers, tools on the left, collapsible native panels on the right, status/zoom/page/navigation along bottom. The same existing Scribus commands remain in menus and toolbars. First-run migration backs up previous dock state and command bar preferences, preserves page defaults, and keeps later user layout changes.

The control bar uses the existing Properties panel's X/Y/W/H/rotation controls and the existing font/size/alignment commands. The strip scrolls horizontally on a narrow phone rather than collapsing spinboxes into an inaccessible overflow menu. Expand later with anchor reference grid, stroke/fill, opacity and paragraph metrics backed by actual document actions. Do not fake unavailable fields.

## Toolbox

Left-side ordered grid, modeled after the two-column screenshot. Long-press any ordinary tool or tap the Toolbox settings button to access **1–4 columns** and Compact / Standard / Large tool-button sizes. The selected settings persist. Scroll vertically by touch or scrollbar to reach tools offscreen, especially in single-column mode. Short taps retain the original action and checked/enabled state. Shape, polygon and calligraphy retain their original native long-press option menus and short-tap selection. No new or substituted icon artwork.

| Reference group (top to bottom) | Scrimble's existing tools |
|---|---|
| Selection | select item, edit existing frame contents |
| Type / line | insert text frame, line |
| Pen / pencil | Bézier, freehand |
| Frame / shape | image frame, shape |
| Shapes / transform | polygon, rotate; arc, spiral |
| Color / precision / navigation | measurements, eyedropper, copy properties, zoom |
| Additional native tools | table, render frame, link/unlink text frames, story editor, calligraphy |

All 22 existing mode actions retained in the rail, plus the new Pan Document action using the native hand icon and panning mode. InDesign's distinct direct-selection/page/gap/content collector/scissors tools require separate real functional mapping or implementation; do not mislabel or duplicate unrelated actions. Existing node edit remains in its original menu. Group related existing tools into dedicated flyouts incrementally, once the current phone build is proven.

## Right-hand panel rail

Start collapsed: Pages, Layers, Properties, Content, Align/Distribute, Outline, Bookmarks, Scrapbook, Symbols, Inline, Undo. Tap to reveal real ADS dock panels over the document, not consume permanent canvas width; pin/close behavior remains native. Later add directly accessible Links, Stroke, Color, Swatches, Paragraph, Character, Text Wrap, Styles and Pathfinder equivalents where there is a working Scribus component; missing object styles/interactive animation remain functional gaps, not mock buttons.

## Verification and release gate

An offscreen desktop Qt 6.8.2 harness compiled the palette helper, sampled dark palette function and the actual toolbox/control scroller widget construction with mock document actions. Checked all 22 actions, preserved native shape menu and short tap, vertical overflow in single column, widths and persistence from 1 to 4 columns, and horizontal control overflow. This does not establish real Android scrolling, long-press, or complete Scribus compilation. Before promoting the branch, compile with Android Qt 6.10.3 and test clean launch, rotation, repeated taps, file/open/save, creating and selecting frames, long presses, touch scroll and no tool trigger on scroll, all columns and sizes, theme changes and persistence, opening/pinning/closing right panels, document control edits/undo, proof that page colors and crash-report/startup fixes remain intact. No build or release was started automatically.

The older working build and its release tag remain untouched.

## Document touch navigation

Android opens new and loaded documents with the native **Pan Document** mode active; the tool is first in the rail with the original hand icon. Drag with one finger to pan without changing the document. Two-finger pinch changes real document zoom around the moving finger midpoint, respecting existing magnification limits and updating rulers/zoom display. Pinch works in editing modes before an editing drag begins; once an explicit editing drag has begun, it retains ownership until release to avoid committing half an edit. Lifting one finger after a pinch does not generate a click or resume object editing. One-finger editing taps/drags still use the original canvas mode event path. Desktop mouse/trackpad behavior remains unchanged.

Host verification: Qt 6.8.2 test with actual QTouchEvents covers one-finger pan, pinch in/out, midpoint changes, gesture arbitration, touch cancellation, editing taps/double taps and drag ownership. The full Android app needs a new build and device verification, including text editing, frame creation/drag, zoom at min/max and both orientations. No graphics were generated or replaced. No release was started.

### Tap shortcuts and command migration

A quick double tap in Pan fits the entire current page (both width and height) using the native zoom routine. A drag, pinch, long hold or editing double tap cannot trigger this navigation action. The fixed Panels button on the top bar reuses Toggle Palettes/ADS workspace restoration. A dedicated command map and CSVs enumerate the reference toolbox and source menu actions in [INDESIGN_COMMAND_MAP.md](INDESIGN_COMMAND_MAP.md). No menu reordering was performed yet. Qt touch test passed; Android full compilation and actual device touch and panel restore tests remain.
