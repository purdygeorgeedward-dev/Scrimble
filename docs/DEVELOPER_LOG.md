# Developer log: Scrimble (branch android-port)

Detailed, dated record of the work: what was asked, what was found, what was decided and why, what changed, what was
checked and not checked, and what is open. Add to it with every piece of work (owner, Dec 24, 2026: "Keep detailed
thorough notes in the dev log."). Newest day at the bottom.

- DEVELOPER_HANDOFF.md: where the project stands and how it is put together.
- PUSH_LOG.md: one entry per push.
- Before Dec 24, 2026, the record is in those two files.

## 2026-12-24

Times are Mountain Time (El Paso). Owner's words are in quotes.

### 6:34 AM - 7:00 AM: banner splash, version 0.1.0-alpha.3, build 10

Asked: two banners sent, then "Splash" and "Closeup". At 6:35 AM: "Can you build and update the release?"

Found before changing anything:
- The start-up splash had been switched off on phones on Dec 23 (scribusapp.cpp, parseCommandLine), because Scribus's
  splash area (490 x 454) was wider than the screen.
- Only v0.1.0-alpha.1 was released. v0.1.0-alpha.2 (build 9) was never posted.

Decisions:
- The close-up banner (1672 x 941) is the splash. The full-spiral banner is not used.
- His art is used byte for byte (SHA-256 48e2cc98dff960a0e5bc85a6d918041cfcef700bf52c9b4c7d85b19bc2ddfbaa).
- The banner is landscape and the phone is normally upright, so it is shown whole on black (bars above and below),
  with no status or version text over it. Not cropped, not rotated.
- Version raised to 0.1.0-alpha.3 so two different APKs are not both called alpha.2.

Changes (commit ef028ab, 6:37 AM):
- resources/iconsets/1_7_0/images/scrimble_splash_closeup.png (new).
- scribus/scribuscore.cpp/.h: initPhoneSplash(). Black maximized splash window; waits up to 2 s for Android to expose
  it so it is painted before start-up work holds the thread. The theme-change pixmap swap is skipped on phones.
- scribus/ui/splash.cpp/.h: setBanner(); drawContents draws the whole picture fitted.
- scribus/scribusapp.cpp: phones show the splash again and ignore a leftover .neversplash file. Old lines commented out.
- scribus/CMakeLists.txt, .github/workflows/android-port.yml (APK file name), README.md, handoff, push log.

Build 10:
- Actions run 51596334772, started 6:37 AM, SUCCESS at 6:59 AM. Not compiled before the push; it compiled first time.
- APK scrimble-0.1.0-alpha.3-arm64-debug.apk, 137,793,857 bytes. Artifact scrimble-android-apk (id 17772708599),
  65 MB zip, kept until Jan 7, 2027.
- The cached debug key was restored, so it should install over build 9. Not checked on a phone.
- Release target branch release-0.1.0-alpha.3 pushed at ef028ab.

Release: NOT posted. Creating a release from Claude's session returned HTTP 403 ("Creating, editing, or deleting
releases is not permitted for this session type."). The owner was given the tag (v0.1.0-alpha.3), target, title and
notes to post.

Not checked: the APK was not opened (artifact downloads are blocked from Claude's session); nothing run on a phone.

### 12:40 PM: APK did not download

Owner: "APK did not download." (He also asked for other names for Scrimble; that is being answered outside this work.)

Checked: the artifact is still there and not expired. The cause on the phone is not known.
- GitHub gives workflow artifacts only to a signed-in browser, and as a zip:
  https://docs.github.com/en/actions/managing-workflow-runs/downloading-workflow-artifacts
- Suggested: open the run page in Chrome, signed in, and tap scrimble-android-apk under Artifacts:
  https://github.com/purdygeorgeedward-dev/Scrimble/actions/runs/51596334772
- Offered, needs his OK and a new build: actions/upload-artifact@v7 with "archive: false" gives a plain .apk with no
  zip (https://blog.github.com/changelog/2026-02-26-github-actions-now-supports-uploading-and-downloading-non-zipped-artifacts/).
  A sign-in would still be needed. The workflow has not been changed.

State: waiting for him to say what the download shows.

### 12:48 PM - 2:38 PM: icons, InDesign list, Adobe theme (separate work, summarized from the handoff and push log)

- 12:48 PM, 48964f5: Krimble's silhouette icons and his UNDO lettering. "I like the icons, but I prefer my UNDO icon." /
  "Put in all the icons." Handoff "Dec 24: Krimble icons".
- InDesign interface study written: https://claude.ai/artifact/VdF2iegiUsnc99nC8GCg6q. "I want an InDesign user to open
  this app and recognize it right away."
- 2:01 PM, 600cc20: list items 1-10 (first screen). "Go down your list and implement ten items at a time and report
  after each ten." Handoff "batch 1".
- 2:38 PM, e5eead2: items 11-20 (Control panel, Properties view) and the Adobe-style theme. "Change theme to match
  Adobe." Also fixed a crash when placing one picture with nothing selected. Handoff "batch 2", which also lists what
  was tried, what was not, and problems seen but not fixed.
- None of these three commits is in build 10, built for Android, or seen on a phone.

### 2:41 PM and 2:51 PM: standing asks

- "When it's done you will have to write a help file and a manual with tutorials." Due once Scrimble is done; not started.
- "Keep detailed thorough notes in the dev log." This file was started for that.

### 2:39 PM - 3:03 PM: InDesign list items 21-30, and Krimble's way to the icon sizes

Asked:
- "Go down your list and implement ten items at a time and report after each ten." After the second report: "Proceed."
  (2:40 PM)
- 2:42 PM: "Can we do icon sizing like in Krimble?"
- 2:57 PM: "Fix dependencies first." Another piece of work has the plugin dependency failures. This work was brought to a
  stopping point, pushed, and held until that fix is pushed.

Held, not started (waiting for the dependency fix):
- 2:56 PM, passed on from the main chat: "Want corner sixing gadgets and two finger move anything as in Krimble."
  (read as corner sizing handles). Krimble's code for these has not been read yet.
- The next ten list items (after 30).

Read before changing anything:
- The study's list ("Scrimble and the InDesign interface"), and Adobe's help page "Use the Contextual Task Bar"
  (https://helpx.adobe.com/indesign/desktop/get-started/toolbox/use-contextual-task-bar.html, updated Jun 2, 2026). It
  lists, for a new document: Add a frame, Start with Image, Type, Margins and Columns, Add a Page; for text: font, style,
  size, fill, align, paragraph and character styles; an ellipsis with Show Properties Panel, Hide and Unpin.
- Krimble (purdygeorgeedward-dev/krimble, 6faa4ea, only read): press and hold the toolbox's handle (the bar with three
  lines); the menu has "Icon Size": "Default layout", 12, 14, 16, 22, 32, 48, 64. It changes the toolbox only
  (libs/ui/toolbox/KoToolBox.cpp setupIconSizeMenu, KoToolBoxDocker.cpp contextMenuEvent; Android default 16). Krimble
  also has View > Interface Scale... for all controls; Scrimble's counterpart is "Interface size".
- Scrimble already had the same seven sizes (since Dec 23), as a submenu behind the settings button at the bottom of
  the toolbox.

Done:
- Icon sizing: Krimble's three-line handle on top of the toolbox (tap, or press and hold). Its menu lists "Icon Size",
  "Default layout" and the seven sizes directly, then Columns and Interface size. The default stays 22, so the first
  screen looks as before. Sizes apply to the tool column only, as in Krimble. Old submenu code commented out.
- (21) Contextual Task Bar, new ui/scrimbletaskbar.*: floats at the bottom of the page area; changes with the selection
  (nothing: Add Frame, Image, Type, Margins, Add Page; text: A-, A+, Align, Color, Styles; image: Place Image, Fit
  Picture, Fit Frame; other: Duplicate, Lock, Delete - these three are my choice, Adobe's page does not list them). Drag
  by its handle. Hide from its "..." menu or Window > Contextual Task Bar; remembered. "Margins" opens page properties
  (no columns there). Font name stays in the Control panel.
- (22, 23) Scale X/Y and Shear fields in the Control panel. They change the frame's outline and apply at once; text
  inside is not stretched.
- (24) Corner radius for rectangles. (25) Left, first line and right indents for text.
- (26) Type on a Path, (27) Add and Delete Anchor Point, (28) Ellipse and Polygon Frame, (29) Scissors, (30) Gradient
  Swatch tools, new ui/scrimbleextratools.*, in InDesign's places in the toolbox. Convert Direction Point is not done:
  Scribus has no command for it.

Found by trying it, and fixed before the push:
- Path text cannot be typed on the page in Scribus, so Type on a Path now opens the story editor, and keeps the line
  visible.
- The Delete command is switched off by the application outside its menu, so the bar's Delete deletes by itself.
- A polygon frame came out as a diamond (Scribus's default is four corners); it now has six sides unless set higher.
- The "Icon Size" heading did not show in this menu style; it is now a greyed line.

Tried (desktop phone-sized copy, portrait): handle menu, 32 pixel icons, Default layout, ellipse and polygon frames
(polygon before the six-side change), gradient, cutting a rectangle's edge with Scissors, Type on a Path, corner, scale,
shear, left indent, A+, Delete, the bar changing with the selection.

Not tried: Android build, any phone, landscape for these ten; the two anchor point tools themselves (same route as
Scissors); the six-sided polygon; the bar's Align, Color, Styles, drag, hide and menu; first line and right indents.

Seen, not fixed:
- Scissors and the anchor tools open Scribus's "Nodes" window over the middle of the page. It can be dragged aside; OK
  closes it.
- After picking an icon size, the tool rows are spaced wider than at first start until the app is restarted.
- The first letter of path text is slightly clipped at the start of the line.

### 2:57 PM - 3:40 PM: 12 of 59 plugins fail to load

Asked: "Fix dependencies first." The phone screenshots from build 10 or earlier (which build is not confirmed) show
"problem loading 12 of 59 plugins": libcsvim, libdocim, libdocximplugin, libhtmlim, libmarkdownimplugin, libodtimplugin,
libpdbim, librtfimplugin, libsxwimplugin, libtextfilterplugin, libtxtim, libxtgimplugin (.so). Also "It's still very
crashy."

Cause (not a missing library, although Scribus's warning suggests one):
- Those 12 are exactly the text importers under scribus/plugins/gettext. They are not Scribus plugins: they export
  GetText/GetText2, FileFormatName and FileExtensions, and are loaded by gtgettext.cpp when text is imported.
- The Android code in scribus/CMakeLists.txt collected every MODULE library under plugins/ into one list
  (SCRIBUS_ANDROID_PLUGINS), which pluginmanager.cpp opens as Scribus plugins. No importer has <name>_getPlugin, so all
  12 "failed". Build 10's log (Actions run 51596334772) shows all 12 in "Android plugins:".
- On desktop they sit in plugins/gettext/, which the plugin manager does not scan.

Second fault, same root: gtgettext.cpp looked for the importers in <pluginDir>gettext/, a folder an APK does not have. So
no importer was ever available on the phone. From the code, choosing a text file then showed an empty "Choose the importer
to use" box, and OK read m_importers[-1] (a likely crash; not reproduced on a phone).

Fix:
- scribus/CMakeLists.txt: a second list, SCRIBUS_ANDROID_GETTEXT_PLUGINS; importers are still packed in the APK but are
  out of the plugin manager's list (47 plugins + 12 importers on Android).
- scribus/gtgettext.cpp: on Android the importers are loaded by name from that list, from the one library folder; no
  importer is read unless a real list position was chosen. Desktop behaviour unchanged.

Checked (desktop only, Ubuntu Qt 6.4.2 with local-only shims, Android loader path forced with "#if 1", all plugins moved
into one folder as in an APK, phone layout at 822 x 1780):
- Old list: reproduced the phone's warning with the same 12 files (12 of 60; the desktop also has the Scripter). Each one
  opened and then failed only with "undefined symbol: <name>_getPluginAPIVersion".
- Fixed: no warning; .txt, .html, .md and .rtf files imported into text frames through a script.
- All sources compiled.

Not checked: no Android build, not run on a phone; .docx, .odt, .doc, .sxw, .pdb, .csv, XTG and text filter imports were
not tried; the file dialog and "Choose the importer" box were not tried.

Still open: the other causes of "very crashy" (none found yet beyond the one above; no crash log from the phone); long
message boxes can be cut off and off-centre on the phone (AndroidDialogFitter leaves QMessageBox alone); the interface
scale setting at start-up that he asked for.

### 3:35 PM - 4:42 PM: sizing handles, two-finger move, interface scale at start-up, a crash

Asked (the first two and the third reached this work as quotes from the owner's main chat):
- "Want corner sixing gadgets and two finger move anything as in Krimble." (2:56 PM; read as corner sizing handles)
- "Needs interface scale % setting on load." / "It's still very crashy." (2:55 PM)
- The hold from "Fix dependencies first." ended with the dependency fix (24758b8).

Read before changing anything (Krimble 6faa4ea, only read):
- libs/ui/krimble/KrimbleDialogs.inc: KrimbleResizeGrip (26 px, three lines, lower right of every dialog) and
  KrimbleDialogKeeper (two fingers drag any dialog or floating panel; it stays where let go).
- KisAndroidScaling / ScalingDialog.java: a box at start-up with a percent slider and a "show on startup" tick.

Done:
- New ui/scrimblewindows.*: a sizing handle on every dialog, palette and floating panel; two fingers drag them, and the
  Contextual Task Bar. One finger works as before. Dialogs that Scribus locks to one size are unlocked. Message and
  progress boxes can be moved, not sized. A window keeps at least 120 px on screen.
- "Anything" was read as anything that floats. Two fingers on the page still pan and zoom; docked panels do not move.
- ui/scrimbleuiscale.*: "Interface scale" box at start-up (large text, 50 to 150 %, - and + buttons, "Show this at
  start-up"). The size takes effect at once, without restarting. The toolbox menu "Interface size" is now "Interface
  scale" and has "Show at start-up" to turn the box back on. Uses Qt's private QHighDpiScaling::setGlobalFactor, so
  CMakeLists.txt links Qt6::GuiPrivate. The default is still 75 %.
- Task bar: stands on two lines when it is too wide (at 100 % it was cut off).

Crash hunt (desktop copy, under the debugger; local test code, not committed):
- Every one of 357 menu commands that was enabled, with nothing, a text frame, image frame, shape, line, two items, a
  group, and text editing selected; once cancelling each dialog and once pressing OK: no crash.
- Random taps and drags: CRASH (segmentation fault) twice, in PropertiesPalette_XYZ::handleBasePoint, when selecting an
  item. Cause: it still held the item selected before, which may have been deleted. Fixed in
  ui/propertiespalette_xyz.cpp. After the fix the same two runs, and more, ran without a crash. This code is Scribus's
  own, so build 10 has the same fault.
- Not proven: that this is what crashed on the phone. No crash log from the phone. Android-only paths (file picking,
  printing, keyboard) cannot be tried here.

Tried (desktop phone-sized copy, portrait): the start-up box, 100 % taking effect at once, two-finger drag of the task
bar and of Manage Page Properties (touches injected by test code), the sizing handle dragged with the mouse, the task
bar at 100 %.

Not tried: Android build, any phone, real fingers, landscape, floating dock panels, the handle on other dialogs.

Seen, not fixed:
- Long message boxes can still be cut off (they can now be dragged).
- Help > Check for Updates froze the test copy when the server could not be reached.

### 4:44 PM - 5:16 PM: InDesign list items 31-40

Asked: "Go down your list and implement ten items at a time and report after each ten." These ten follow the study's
order: everyday panels, then everyday dialogs, then habits.

Done:
- (31-37) Links, Stroke, Swatches, Paragraph Styles, Character Styles, Effects and Text Wrap panels, new
  ui/scrimblepanels.*, opened from the panel strip with their own icons. Until now those strip icons opened Scribus's
  windows or a part of Properties (old lines commented out in ui/scrimblepanelstrip.cpp). Each follows the selection.
  - Links: every placed picture with page and OK/MISSING; Go To, Relink, Update, Picture Manager.
  - Stroke: weight, type, cap, join, start and end arrowheads.
  - Swatches: Fill or Stroke, tap a colour; New or Edit opens Swatches. While typing, colours the text.
  - Styles: tap to apply to the selected text frame; New or Edit Styles opens the style manager.
  - Effects: opacity, blending, drop shadow. Scribus has no inner shadow, glows, bevel or feather.
  - Text Wrap: none, bounding box, object shape, contour line, clipping path. No offsets, no "jump object": Scribus has
    neither.
- (38) Object > Text Frame Options and (39) Layout > Margins and Columns, new ui/scrimbledialogs.*. Columns are
  Scribus's automatic column guides inside the margins, on the current page; margins can be undone, columns cannot.
- (40) View > Screen Mode: Normal, Preview, Bleed. Edit > "Edit in Story Editor".
- Fixed: the Contextual Task Bar's command buttons (Fit Picture, Fit Frame and others) stayed grey, because Scribus
  drops a command's connections when a document is opened. The bar now reads the state on each selection change.

Tried (desktop phone-sized copy, portrait): red fill from Swatches, 8 pt stroke, drop shadow, a text wrap choice, the
paragraph style list, a placed picture in Links and Go To, two columns in a text frame, three page columns with a 1 in
top margin, Preview and Normal screen modes, Fit buttons after placing a picture. The menu command sweep (8 selection
states) and two more rounds of random tapping ran without a crash.

Not tried: Android build, any phone, landscape; applying a named style (a new document has only the default); the
Character Styles panel by hand; Relink, Update; Bleed mode; whether wrapped text actually moves; the Story Editor
menu name by eye.

Seen, not fixed: the column guides run the whole page height (Scribus's way).

Left on the study's list for later: Layers with objects listed, Glyphs/Story Editor/History/Preflight layout, Find/Change,
style option windows, New Document, Export PDF, Print, Package, InDesign keyboard shortcuts, workspaces, Free
Transform/Scale/Shear, Page and Gap tools, Object Styles and missing effects, long-document features.


### 5:21 PM - 7:38 PM: InDesign list items 41-50

Asked: "Continue" (5:21 PM, after items 31-40). Picked in the study's order:

- (41) Type tool types at once: a new text frame opens with the cursor in it, and a tap with the Type tool on a text
  frame puts the cursor where you tapped (canvasmode_create.cpp). A tap on empty page still opens Scribus's size box.
- (42) Layers panel with the objects listed under each layer (new ui/scrimblemorepanels.*): eye and padlock per layer,
  padlock per object, tap an object to select it, New Layer, Layer Options (Scribus's Layers window). Scribus cannot
  hide one object on its own, so the eye is per layer only.
- (43) Align panel: align to selection, margins or page; six align buttons and four distribute buttons.
- (44) Glyphs panel: the current font's characters by group, tap to put one at the cursor.
- (45) Color panel: CMYK or RGB sliders; adds a swatch named InDesign's way ("C=0 M=100 Y=100 K=0") and applies it.
- (46) Gradient panel: none, linear, radial; start and end swatches; angle (undoable); reverse; drag on page.
- (47) Find/Change across every page's text frames (Ctrl+F): Find Next, Change, Change All, case sensitive, one undo
  for Change All. Scribus's own dialog stays as "Find/Change in This Story". Text inside tables is not searched.
- (48) Page tool (Shift+P) in the toolbox. It opens the page's size and margins box; you cannot drag page edges.
- (49) InDesign's keys: V A T Shift+T P N F M L \ R C G I K H Z W Shift+P = -, Ctrl+D (Place), Ctrl+Alt+Shift+D
  (Duplicate), Ctrl+F, Ctrl+Y (Story Editor), Ctrl+B (Text Frame Options), Ctrl+R (rulers), Ctrl+; (guides),
  Ctrl+[ ] (arrange), Ctrl+Alt+Shift+T (Insert Table). Sources: Adobe's tool names page and a published InDesign
  shortcut sheet (training.utdailybeacon.com); Adobe's own shortcut table could not be read from here. An installed
  copy is moved over once; keys the user changed are left alone. New Rectangle and Ellipse commands so M and L always
  give that shape.
- (50) Table > Convert Text to Table: rows at paragraph ends, columns at tab, comma or semicolon; keeps the text's
  formatting; replaces the frame; one undo. Linked or locked frames are refused.

Changed because of testing:
- Redo after Convert Text to Table brought back empty cells: rows, columns and words are no longer separate undo steps.
- The Layers checkboxes could hardly be seen on the dark theme: replaced by eye and padlock drawings.
- Glyphs were drawn outside their squares: drawn at the font's own unit size now.
- L then M gave no rectangle: Rectangle and Ellipse are commands of their own.
- Landscape: the panel icons run past the window and unfold a second column, which stayed on top of the panel just
  opened. The strip now folds up again after a tap.

Tried (desktop phone-sized copy): typing straight into a new frame, including letters that are tool keys; text to
table, undo and redo; align left; Find Next, Change, Change All, undo and redo; Layers select, lock, hide, New Layer,
Layer Options; a CMYK swatch applied from Color; linear gradient, angle 90 and its undo; a glyph inserted; Shift+P,
W, A, G, M, L; old saved keys moved over with a user-changed key kept; landscape panels. The menu command sweep (8
selection states, dialogs rejected and accepted: 16 runs) and three rounds of random tapping ran without a crash. A cut
in the session stopped the sweep part way at about 6:49 PM MT; the rest was run afterwards.

Not tried: Android build, any phone, touch on the new panels; the on-screen keyboard after (41); Glyphs groups other
than Basic Latin; RGB mode in Color; radial gradient, Reverse, Drag on Page from the panel; distribute buttons and
Align to Margins/Page; Find/Change on linked frames or several pages; Convert Text to Table with comma or semicolon.

Seen, not fixed:
- A tap on the page does not select an object on a layer other than the active one (Scribus's rule). The Layers list
  does. InDesign selects across layers.
- While typing, the toolbox highlights Direct Selection, not Type.
- A (Direct Selection) does nothing with nothing selected, or on a plain shape; InDesign shows the anchor points.

Left on the study's list: Story Editor/History/Preflight layout, style option windows, New Document, Export PDF, Print,
Package, workspaces, Free Transform/Scale/Shear, Gap tool, Object Styles and missing effects, long-document features.

### 8:19 PM - 10:12 PM: InDesign list items 51-60

Asked: "Go" (8:19 PM, after items 41-50 were reported). Picked in the study's order: dialogs first, then habits.
How InDesign lays out these windows was checked again first: Adobe's pages on new documents, PDF export categories,
paragraph and character style options; a university page on the Package window; two published descriptions of the Gap
tool. No details of Find/Replace Font were found, so that window is kept generic.

- (51) New Document (new ui/scrimbledocdialogs.*): Print, Web and Mobile presets, width, height, units,
  orientation, pages, start page number, Facing Pages, columns and gutter (column guides on every page), margins with
  "Same margins all round", bleed. First values come from Preferences > Document Setup; afterwards the last values used
  in this run. ScribusMainWindow::scrimbleFileNew(). Scribus's own window still shows outside the Scrimble workspace.
- (52) Paragraph Style Options and New, (53) Character Style Options and New: buttons in the two style panels.
  Sections named as InDesign's. Only what you change is written; the rest still comes from the parent style. A style
  cannot be renamed here. "Style Manager..." still opens Scribus's.
- (54) File > Package: a summary (pages, fonts, images and missing ones, colours), Copy Fonts, Copy Color Profiles,
  Compress, then Scribus's Collect for Output asks the folder.
- (55) Export PDF tabs: General, Compression (new tab), Marks and Bleeds (was Pre-Press), Output (was Color),
  Advanced (was Fonts), Security, Interactive (was Extras), Viewer. The boxes themselves are Scribus's.
- (56) Type > Find/Replace Font: fonts in use with character counts, Change All (one undo), optionally in styles too
  (that part has no undo). Covers parent pages, groups, table cells and text on a path.
- (57) Workspaces, on the Essentials button: New Workspace, switch, Reset, Delete. A workspace is which of the toolbox,
  Control panel, panel strip and task bar are shown, and which strip panel is open. Not the Scribus windows' places.
- (58) Scale (S) and Shear (O): boxes with OK, Copy, Cancel; in the toolbox under Rotate and in Object >
  Duplicate/Transform. They work about the reference point chosen in Properties.
- (59) Gap tool (U), toolbox after Page (new ui/scrimblegaptool.*): drag the space between two objects; the objects
  on both sides are resized; with Shift only the two nearest. One undo. Groups, lines, rotated and locked objects and
  other pages are left alone. InDesign's Ctrl-drag (change the gap's width) is not done.
- (60) Direct Selection (A), its own command in the toolbox: a shape, line or empty frame shows its points; a frame
  with a picture opens the picture; with nothing selected it waits for a tap. A straight line becomes a path first
  (undoable). Text frames show points (the Type tool is for typing). Also: a tap on the page now selects objects on
  any shown, unlocked layer (ScribusDoc::canSelectItemOnLayer).
- Keys: A S O U added; an installed copy is moved over once (inDesignKeys 2); E stays nowhere, A leaves Edit Contents.

Changed because of testing:
- New Document columns were missing on page 1: Scribus's guide palette wrote its old numbers back. It is re-read
  after the guides are set, here and in Margins and Columns (which had the same fault since items 31-40).
- Direct Selection waiting for a tap was switched off by the tap itself (Scribus presses Selection after it).
- Find/Replace Font and Scale/Shear had first gone to menus the Scrimble menu bar does not show there.
- Crash found by random tapping, present since the Layers panel of items 41-50: tapping the line of a path that was
  still being drawn. Leaving the drawing tool deletes the path, and the panel then selected it. Fixed.

Tried (desktop phone-sized copy): a new 3-page document with columns, portrait and the window in landscape; New
Paragraph Style, apply, change its size; New Character Style, apply; Find/Replace Font and undo; Package to a folder
(document, font and images folder written); Export PDF tabs and an export; a workspace saved, left and chosen again;
Scale with Copy and undo; Shear; Gap drag and undo; Direct Selection waiting, tap, points, OK; selecting an object on a
lower layer; old keys carried over with a changed key kept. Menu command sweep: 16 runs, no crash (run before the
Layers fix). Random tapping: ten rounds and replays after the fix.

Seen, not fixed:
- One crash in random tapping (seed 902, about step 265), deleting with the Delete key: Scribus's undo crashed while
  storing the delete (TransactionState::pushBack). Nine replays, some with undo tracing, did not repeat it. Cause not
  known; it is not known whether these changes matter to it.
- In the test copy, tapping the zoom box after File > New went back to the first document. Not looked into.
- Scribus's Nodes window covers the middle of a phone screen while points are edited.
- Text frames squeezed by the Gap tool can end up too small for their text; that is not warned about.

Not tried: Android build, any phone, touch on the new windows and tools, the on-screen keyboard in the new windows;
PDF/X and security options after the tab move; Package with pictures; Character Style Options on an existing style;
Gap with Shift and in a column (top and bottom); Delete Workspace; Web and Mobile presets; bleed.

Left on the study's list: Story Editor/History/Preflight layout, Print (not on Android), Object Styles and missing
effects, Free Transform, long-document features, pieces of the items above that are noted as not done.

### 10:39 PM: version 0.1.0-alpha.4, build

Asked: "Build and increment. put the release on GitHub." (10:39 PM) and "Put the details into a docs folder."
- Version 0.1.0-alpha.3 -> 0.1.0-alpha.4: scribus/CMakeLists.txt, the APK file name in the workflow, README.
- Release details: docs/releases/v0.1.0-alpha.4.md.
- First Android build of everything since build 10 (InDesign items 1-60, icons, importer fix, sizing handles).
- Publishing the GitHub release is not possible from Claude's session (HTTP 403 on Dec 24 for alpha.3: releases are
  not permitted for this session type). Not retried; the owner posts it.

### 10:41 PM: InDesign's own terminology and menu names

Asked: "Make sure to use the correct terminology and menu item names used in Adobe InDesign."

- He was told: menu items and terms get checked against InDesign's own names, including what is already in the app.
- The work belongs to the InDesign list work, and the ask was passed to it.
- State when this was written (Dec 25, 6:00 AM): no check of the existing names is recorded in the repo yet.

## 2026-12-25

### 6:00 AM - 6:30 AM: build 11 (version 0.1.0-alpha.4)

- Build 11, first attempt (commit 8472e25): every C++ file compiled. "Make the APK" failed: Gradle got HTTP 429 Too
  Many Requests from repo.maven.apache.org.
- Re-ran the failed job, no code change. Passed at 6:25 AM. APK 138,367,297 bytes, versionCode 11, saved debug key
  restored from cache (the same key build 10 restored).
- Release branch release-0.1.0-alpha.4 pushed at 8472e25. Build details added to docs/releases/v0.1.0-alpha.4.md.
- Not done: the APK has not been installed on a phone. The release itself is the owner's to post. The InDesign name
  check (10:41 PM entry) is not part of this build.

### 6:30 AM - 6:50 AM: InDesign's menu, command and tool names

Asked (Dec 24, 10:41 PM): "Make sure to use the correct terminology and menu item names used in Adobe InDesign."
All changes are in the Scrimble workspace only, except the "parent page" wording, which is in the windows themselves.
Where: actionmanager.cpp languageChange (names), scribus.cpp scrimbleInDesignMenus() and scrimblePluginNames()
(menu titles and places), pluginmanager.cpp (spelling into Edit), the parent page windows.

Sources. Adobe's help pages came back without their article text, so most names were checked against published command
lists instead:
- https://redokun.com/blog/indesign-shortcuts and https://redokun.com/blog/indesign-parent-pages
- https://training-nyc.com/legacy/indesign_cs6_all_keyboard_shortcuts_sheet.pdf (CS6)
- https://creativepro.com/parent-pages-indesign/
- https://openlab.citytech.cuny.edu/arch1112fa21/files/2020/08/InDesign-reference-guide.pdf and SMU's beginner handout
Not found word for word in any of them, so less certain: Left Justify, Justify All Lines, Select All Frames in Thread,
Last Page Number, Clear Character/Paragraph Overrides, Update Link, Join, Interactive, Revert, Move Pages.

Changed (old -> new):
- File: New -> New Document; Revert to Saved -> Revert; Create PDF -> Export PDF.
- Edit: Paste Plain Text -> Paste without Formatting; Delete -> Clear; Duplicate and Multiple Duplicate (now Step and
  Repeat) moved here from Object; Check Spelling moved here from Layout > Utilities; Preferences moved here from File.
- Layout: Insert/Import/Delete/Move -> Insert/Import/Delete/Move Pages; Copy -> Duplicate Pages; Apply Master Page ->
  Apply Parent to Pages; Convert to Master Page -> Save As Parent; Manage Guides -> Create Guides; Manage Page
  Properties -> Page Properties; Generate Table of Contents -> Update Table of Contents and Index. Snap commands moved
  to View > Grids & Guides.
- Type: Text Transformation -> Change Case (Capitalize -> Title Case); Text Frame Links -> Text Threads (Thread /
  Unthread Text Frames); Text Features -> Text Formatting (Align Left/Center/Right, Left Justify, Justify All Lines,
  Strikethrough, Clear ... Overrides); Glyph -> Glyphs; Character -> Insert Special Character; Quote -> Quotation Marks;
  Spaces & Breaks -> Insert White Space & Breaks; InDesign's names for the characters; Sample Text -> Fill with
  Placeholder Text; Create Outlines added.
- Object: order now Transform, Arrange, Group, Lock, Text Frame Options, Fitting, then the rest. Duplicate/Transform ->
  Transform (Scale..., Shear...); Level -> Arrange (Bring to Front, Bring Forward, Send Backward, Send to Back);
  Grouping and Locking submenus removed (commands are direct); Adjust -> Fitting; Shape & Paths -> Paths (Make /
  Release Compound Path, Pathfinder, Join); Preview Settings -> Display Performance; PDF Options -> Interactive;
  Update Image -> Update Link.
- View: Fit to Height -> Fit Page in Window; 100% -> Actual Size; Show Text Chain -> Show Text Threads; Show Control
  Characters -> Show Hidden Characters; Show Frames -> Show Frame Edges; Show Grid -> Show Document Grid.
- Window: Toggle Palettes -> Show/Hide All Panels; Measurements -> Measure Tool.
- Tools: Select Item -> Selection Tool, and InDesign's names for Type, Line, Pen, Pencil, Rectangle Frame, Rectangle,
  Polygon, Rotate, Eyedropper, Zoom.
- Windows: "master page" -> "parent page" (Apply Parent, Save As Parent, Insert Pages, Pages panel, preflight, export).

Still unlike InDesign (these are missing or differently built commands, not names):
- File has Place Text and Place Image; InDesign has one Place. Export PDF sits beside an Export submenu; InDesign has
  one File > Export.
- No Object > Transform Again, Select, Hide / Show All, Unlock All on Spread, Effects, Corner Options; no Edit > Paste
  Into / Paste in Place; no Layout > Pages, Table > Insert / Delete or Window panel submenus.
- Scribus-only commands keep Scribus's names (Welding, Send to, Script menu, Short Words and so on).
- Labels inside Scribus's own windows (Preferences, Document Setup, Print) were not gone through.
- Check Spelling has no spelling dictionary in the app (only hyphenation ones), so it has nothing to check with.

Tried in the desktop phone-sized copy: all menus listed from the running app; Object > Transform > Scale, Edit >
Duplicate then undo, Layout > Apply Parent to Pages and Save As Parent opened. Not built for Android, not on a phone.

### 9:50 AM - 11:05 AM: "It crashes every time I touch it." Not found; crash report added

Asked (9:50 AM, Android phone, build not yet confirmed, taken as build 11 / 0.1.0-alpha.4): "It crashes every time I
touch it." Then, asked whether the start-up scale box crashes: "Not the scale box." So the crash comes on touches in the
main window, after the box.

Read first: every touch path changed since build 10 (ef028ab..8472e25): ui/scrimblewindows.cpp (two-finger move filter on
every window, sizing handles), ui/scrimbleuiscale.cpp (box before any window, QHighDpiScaling::setGlobalFactor),
ui/scrimbletoolbox.cpp (own touch filter), ui/scrimbletaskbar.cpp, the Control panel, scribusview.cpp, the old
ui/scrimbletouch.cpp, PhoneWidgetFilter (QScroller on every scroll area) and AndroidDialogFitter. Nothing in them is
wrong on its face for a one-finger touch: the window filter returns at once for one finger.

Tried, on a desktop copy (Ubuntu Qt 6.4.2 with the usual local-only shims, SCRIMBLE_PHONE=1, Xvfb 822x1780, scale 2):
- Local test code (not committed) that sends real touch events through Qt's platform input path, the way Android's
  input code does (QWindowSystemInterface::handleTouchEvent with a touchscreen device), not mouse clicks: taps, drags
  and two-finger drags at random places, the scale box first. 6 runs, about 1,500 touches, landing on the page (the
  canvas got them), toolbox, panel strip, Control panel, task bar, menus and many dialogs. No crash.
- The Android-only code turned on in the copy as well: AndroidDialogFitter, the Android dock layout (panels closed,
  compact), Krimble icons through IconManager. No crash.
- The window shrunk and grown again six times (as the on-screen keyboard does on a phone). No crash.
- Android's own keyboard code (Qt 6.10, qandroidinputcontext.cpp, read on GitHub) runs on every finger press and
  reads qGuiApp->focusWindow() without a null check. In the copy, the object it would look at after start-up is the
  page (ScribusView, which tells Qt it takes text) and there is always a focus window, so it would not crash there.
  Not proven either way on the phone.
- Not possible here: Qt 6.10 (download.qt.io is blocked from this session; Ubuntu has 6.4), an Android emulator (no
  KVM, and the APK is arm64), the APK itself (artifact downloads are blocked).

What still differs between the copy and the phone: Qt 6.10 against 6.4, Android's platform code (touch, keyboard,
windows, colour scheme: setColorScheme(Dark) only runs on Qt 6.8 and later), the Release build flags.

So the next build has to say where it crashes. Added (ui/scrimblecrashlog.*, phones only):
- On SIGSEGV, SIGBUS, SIGFPE, SIGILL or SIGABRT, Scrimble writes scrimble_crash.txt in its home folder: the signal and
  address, the failing instruction and its caller from the processor registers (arm64 pc and lr), the call stack
  (_Unwind_Backtrace, each frame as library + offset and the nearest exported function name, from dladdr), the last 40
  touches and notes, and the last 40 Qt/Scribus messages ("OpenType support missing" lines are skipped: hundreds of
  them come at start-up). Its own alternate signal stack, so a stack overflow is caught too. Then Scribus's own crash
  handler runs as before (its message and emergency save).
- Each finger press is noted: where, on which widget (class and object name), how many fingers
  (ScrimbleWindowKeeper, which already sees every window's touches).
- At the next start, once the main window is up and no other window is open, a full-screen window shows the report
  with Copy and Close (large light text on grey, like the scale box). The file is kept as scrimble_crash.txt.previous.
- Installed in main_nix.cpp right after Scribus's initCrashHandler().

Checked (desktop copy): a SIGSEGV sent to the running copy wrote the report (registers, 13 frames with names, touches,
messages); the next start showed it with Copy and Close. A real fault inside Scribus code was not tried. Not built for
Android: whether NDK's unwinder gets through the signal frame on arm64 is only known from its documentation; the pc and
lr lines are there in case it does not.

Next: the owner builds and installs; after the next crash, opening Scrimble again shows the report; its text (Copy, then
paste) or a screenshot says where the crash is. Also worth asking: whether a "Scrimble crashes due to Signal #N" message
appears (Scribus's own handler shows one), and where the touch was.

No change to what the app does otherwise. Nothing commented out.

### 12:51 PM - 1:10 PM: "If I touch File it crashes."

Lead, relayed from the main chat: "If I touch File it crashes."

Read: what opening File does. The menu is a plain QMenu from Scribus's menu manager; no Scrimble code runs when it opens
(the only aboutToShow handlers are Extras, Windows, the application bar's Home and Essentials menus, the task bar's
colour and style menus and the toolbox flyouts). Since build 10 the File menu only got items moved into it (Place Text,
Place Image, Package) and new key texts. The window filters see the menu's window as a popup and leave it alone
(ScrimbleWindowKeeper::isMovable and AndroidDialogFitter skip Qt::Popup). Its icons are Scribus's own (the Krimble
icons replace only undo and ten tools). Qt 6.10's QMenu uses no Android-native menu unless one is set, and none is.

Tried (desktop copy, test code that finds the menu bar's File item and taps it with a real touch event): the menu opens
and draws (New Document ... Quit, with Open Recent, Import, Export). Again after the start-up scale box was changed from
75 to 80 % by touch (so QHighDpiScaling::setGlobalFactor ran). No crash either time.

So the File crash is in what only the phone has (Qt 6.10's Android code, the phone's window and keyboard handling).
The crash report pushed at 11:05 AM (3c0378a) is what will show where. No code change in this entry.

### 1:00 PM: emulator test on GitHub Actions

Asked (12:58 PM): "Use Android emulation if you have to." This session has no KVM and the APK is arm64, so the emulator
runs on GitHub Actions instead: new .github/workflows/emulator-test.yml, started only by a push to the branch
emulator-test (it builds nothing and makes no release). It takes the APK artifact of the run named in emulator/run_id
(51733575976 = build 11), starts an API 34 x86_64 Google APIs emulator (arm64 apps run there through Android's ARM
translation), installs the APK, switches off the start-up scale box (its file in Scrimble's home folder), and follows
emulator/steps.txt (wait, screenshot, tap at screen pixels, thread stacks of the running app via debuggerd -b, which also
shows a crash that Scribus's own handler is holding open). Screenshots, logcat, tombstones and the stacks are pushed to
the branch emulator-results, because artifact downloads are blocked from Claude's session. emulator/run.sh does the work.
First run: a tap on the page, then the File menu at three heights (where the menu bar sits on that screen is not known
before the first screenshot).

### 1:05 PM - 2:35 PM: emulator runs 1 to 4 (build 11 does not crash there)

All on GitHub Actions (Scrimble emulator test), x86_64 Google APIs emulator, Pixel 6 screen (1080 x 2400, 420 dpi), the
arm64 APK running through Android's ARM translation. Results are on the branch emulator-results (only the last run is
kept there). Run ids: 51840358189, 51841339313, 51842395738, 51843552804.

- Run 1 (Android 14, build 11 fresh): the start-up scale box was still showing: writing scrimble_ui_scale_ask into
  files/ does not reach it, so Scrimble's home folder is somewhere else on Android. No taps reached the app.
- Run 2 (Android 14, build 11 fresh): OK on the scale box, the main window opened (menu bar, Control panel, toolbox,
  panel strip, Contextual Task Bar, Document-1 @ 100%). A tap on the page: no crash. A tap on File (40, 150): the File
  menu opened (New..., New from Template..., Open..., Open Recent, Close, Save, Save As..., Save as Template..., Revert
  to Saved, Place Text..., Place Image..., Package..., Import, Export, Document Setup..., Preferences..., Create PDF...,
  Print..., Quit). Two more taps closed it. No crash, no tombstone.
- Run 3 (Android 14, build 10 first, then build 11 installed over it with its data kept, as an update on the phone):
  build 10 stopped at its "problem loading 12 of 59 plugins" box (the fault fixed in 24758b8), so it saved little.
  Build 11 over it: scale box, page, File menu open. No crash.
- Run 4 (Android 16, API 36, the phone's Android version, build 11 fresh): scale box, page, File menu open, then a tap
  on Open... opened the Open window. No crash.
- emulator/run.sh now also takes the steps install RUNID, start, stop, files NAME, noinstall; emulator/run_id may list
  several build runs; emulator/api_level sets the Android version.

What the phone still has that the emulator does not: a real arm64 processor (the emulator translates arm64 to x86_64),
Samsung's Android 16 and keyboard, the saved settings and files of every earlier build installed on it, its own fonts.
Not confirmed yet which build is on the phone.

Debuggerd stacks from the emulator show only the translator (x86_64 frames), so a crash there would not be readable;
the crash report in 3c0378a runs inside the app and would be. Next, on the owner's word: build with 3c0378a, then the
phone's report (and the emulator can run that build too).

### December 25, 2026, 5:00 PM MST: alpha.5 build

George requested builds of AEPro, ITM and Krimble, followed by Scrimble. Those three builds completed. Scrimble alpha.5 is now building from `1b57171e8795b5ac0bc2a67a3a6deeaa7e304734`, CI run 12 ([51867798660](https://github.com/purdygeorgeedward-dev/Scrimble/actions/runs/51867798660)). This includes Claude's on-device crash log and the current cumulative Android port. Version name and output filename incremented; the existing cached debug key and all app artwork retained. No public release yet.

### December 25, 2026, 5:22 PM MST: alpha.5 build passed

CI run [51867798660](https://github.com/purdygeorgeedward-dev/Scrimble/actions/runs/51867798660) (#12), source `1b57171e8795b5ac0bc2a67a3a6deeaa7e304734`, completed successfully at 5:22 PM MST December 25. The pipeline restored `scrimble-debug-keystore-v1`; Gradle processed the debug manifest, validated debug signing, and packaged `scrimble-0.1.0-alpha.5-arm64-debug.apk` (138,400,065 bytes). [APK ZIP](https://github.com/purdygeorgeedward-dev/Scrimble/actions/runs/51867798660/artifacts/17880794691) (65,512,266 bytes; artifact ZIP SHA-256 `88ceac5d6b78c0eef8957489cbe56c9e46ee43be011f3aec0054ace7879a256b`). The final APK's manifest and certificate have not been independently extracted; device testing on the Galaxy A26 is still needed to reproduce the reported touch crash and obtain the new diagnostic report. No production release published.

### December 25, 2026, 7:58 PM - 8:15 PM MST: collapsible panels and tool bars, as in InDesign (pushed, not built)

Asked (owner, 7:58 PM, in the main chat): "Scrimble has a very crowded interface." / "It needs collapsible UI elements."
Before that: "Can the various toolbars in the app be collapsed?" The main chat had checked 9ee153c: toolbox, Control
panel and panel strip are setMovable(false) and have no collapse control; only workspaces, Window > Toggle Palettes and
the Contextual Task Bar switch hide anything.

Found in the code first (9ee153c):
- ScrimbleToolbox (left), ScrimbleControlPanel (top, under the application bar) and ScrimblePanelStrip (right) are
  QToolBars made in ScribusMainWindow::initToolBars() in the Scrimble workspace; none can be moved.
- The strip is already InDesign's "collapsed to icons" state: an icon opens one panel (side in landscape, sheet along
  the bottom in portrait). No way to have several panels open together, nothing to hide the strip.
- Window > Show/Hide All Panels was Scribus's ToggleAllPalettes (docking library perspective, panels only; F12).
- Tab is used by Scribus only in text editing, table editing and placing several pictures (canvasmode_*.cpp).
- The docking library floats a panel off on a double click on its tab (DoubleClickUndocksWidget is on).

InDesign's behaviour (fresh research, Dec 25):
- Tab hides or shows all panels, the Tools panel and the Control panel too, when the cursor is not in a text frame;
  Shift+Tab hides or shows all panels except the Tools panel and the Control panel (CreativePro "Peek-a-Boo Panels",
  https://creativepro.com/tip-week-peek-a-boo-panels ; Adobe community experts,
  https://community.adobe.com/t5/indesign-discussions/possible-to-hide-or-resize-the-indesign-control-panel/m-p/9402154 ).
  Hidden panels slide back while the pointer is at the side of the screen (same CreativePro tip).
- Interface preferences: "Auto-Collapse Icon Panels: Automatically closes open panels when you click the document
  window"; "Auto-Show Hidden Panels: Temporarily reveals hidden panels (hidden with Tab) when you hold the pointer over
  the side of the document window. When deselected, you must press Tab again to display panels."
  (Adobe, https://helpx.adobe.com/in/indesign/using/workspace-basics.html ).
- Panel dock: "To collapse or expand all panel icons in a column, click the double arrow at the top of the dock."
  "To expand a single panel icon, click it." "To collapse an expanded panel back to its icon, click its tab, its icon,
  or the double arrow in the panel's title bar." "To minimize or maximize a panel, panel group, or stack of panels,
  double-click a tab." (Adobe InDesign CS5 manual pages 27-28, https://www.manualsdir.com/manuals/753853/adobe-indesign-cs5.html?page=28 ;
  the current Adobe "Customize panels" page, updated Jun 2, 2026, could not be read: its text loads by script and the
  site refused this session.) AGI Training: the double arrow at the top of collapsed docked panels expands them all,
  again returns them (https://agitraining.com/adobe/indesign/tutorials/working-with-indesign-panels ).
- Tools panel: double arrow in its upper-left corner switches single column / double column (and single row when it
  floats) (AGI Training; Adobe "Explore InDesign basics", https://www.adobe.com/learn/indesign/web/indesign-working-with-tools ).
- Window > Control shows or hides the Control panel, Ctrl+Alt+6 (Win) / Cmd+Opt+6 (Mac) (Adobe community experts,
  link above; IU training, https://ittrainingcontent.iu.edu/training/indba/files/pc/introducing-indesign.html ).
  Window > Tools brings the Tools panel back (accepted answer, https://community.adobe.com/questions-671/indesign-tool-bar-missing-832289 ).
- InDesign's own tooltips on the double arrows were not found in a source; "Expand Panels" and "Collapse to Icons"
  are the names Adobe's manual uses for the two states.

What changed (Scrimble workspace only; Scribus's own layout untouched):
1. New ui/scrimblecollapse.h/.cpp:
   - ScrimbleCollapse::doubleArrowIcon() (two chevrons, our drawing), and the two preferences, saved in prefs context
     "scrimble": autoCollapseIconPanels (default off), autoShowHiddenPanels (default on, as Adobe's text implies).
   - ScrimblePanelVisibility (made in initToolBars after the strip, member scrimblePanelVisibility):
     Tab = hide or show all panels, the Tools panel and the Control panel too; Shift+Tab = the same except the Tools
     panel and the Control panel. Tab is left alone when the focus is in a field, list, editable drop-down or another
     window, and in text editing, table editing and multi-picture placing (Scribus uses Tab there).
     The second Tab brings back exactly what the first hid (toolbox, Control panel, strip and every open panel,
     Scribus's own panels too, and the expanded state).
     Auto-Show Hidden Panels on a phone: a finger cannot hover, so while panels are hidden a thin grey strip (12 px on
     phones, 8 px desktop, with a short grip line) sits at the left edge (Tools panel), right edge (panels) and top
     (Control panel). A tap shows that side for a moment; a tap on the page puts it away again. Strips hide while a
     side is out.
     Auto-Collapse Icon Panels: a tap on the page closes a panel opened from its icon (not an expanded group).
2. Panel strip (ui/scrimblepanelstrip.*):
   - Double arrow at the top: "Expand Panels" opens every panel of the strip as tabs of one panel group (beside the
     page in landscape, the sheet along the bottom in portrait), first tab Properties; "Collapse to Icons" closes them
     all. While expanded an icon brings its panel to the front instead of closing the others. Closing the last tab by
     hand counts as collapsed. A window turn moves the expanded group whole.
   - "Collapse to Icons" double arrow added to the panel group's title bar (before the tab list button).
   - Double tap on a panel tab or the group's title bar: InDesign's minimize. Along the bottom the sheet shrinks to its
     tab row (maximum height = title bar height), double tap again for 40% of the height. Beside the page (nothing to
     shrink to) the panel goes back to its icon, as tapping its tab does in InDesign. The docking library's own double
     click (float the panel off) is kept from it. Two finger taps within the double-click time on the same tab count
     too, and both forms of one double tap act once.
   - hideForTab()/showAfterTab()/hasPanelOpenFromIcon() for item 1.
3. Toolbox (ui/scrimbletoolbox.*): InDesign's double arrow on a thin row at the top, above Krimble's handle: one column
   <-> two columns (from 3 or 4 columns it goes to one). Saved with the other toolbox settings. The tools start on
   row 2 now (rows were 1-based under the handle).
4. Control panel (ui/scrimblecontrolpanel.*): a double arrow at its left end folds it to a thin bar with only the
   arrow, and back; saved (controlPanelCollapsed). InDesign has no such button (it only shows or hides the Control
   panel); added for fingers, since the Control panel is two rows high on a phone.
5. Window menu (Scrimble workspace): "Show/Hide Panels except Tools and Control" (Shift+Tab, for fingers; not an
   InDesign menu item), "Control" (checkable, Ctrl+Alt+6 as InDesign's), "Tools" (checkable). Window > Show/Hide All
   Panels now does what Tab does (ScribusMainWindow::ToggleAllPalettes; Scribus's code kept below for its own layout).
   Essentials > Reset Essentials also brings back what Tab hid.
6. Edit > Preferences > User Interface: new "Panels" tab (Scrimble workspace) with Auto-Collapse Icon Panels and
   Auto-Show Hidden Panels, and a line on Tab / Shift+Tab (ui/preferences/prefs_userinterface.*).
7. New Ctrl+Alt+6 key added to ActionManager::scrimbleKeys(); it reaches existing installs through defKeys (no saved
   key for the new action), not through applyInDesignKeys' rounds.

Checked: read through the changes against the docking library's headers (CDockAreaTitleBar::insertWidget/indexOf/
button, CDockWidget::tabWidget, CDockManager::dockWidgetsMap/centralWidget/splitterSizes). NOT compiled: this session
has no Qt; I asked the owner at 8:00 PM whether to install Qt and Scribus's build libraries for a desktop copy (no
answer before the push). Not built for Android, not tried on a desktop copy or a phone.

Not tried / open:
- Whether a finger's double tap on a panel tab reaches the strip's filter as a double click on Android.
- How 17 panels open together look in the portrait sheet (tab row scrolls; the tab list button lists them).
- Minimized sheet: the docking library's splitter may keep a minimum height from the panel's contents; the maximum
  height limit is meant to win.
- InDesign's floating Tools panel's third layout (single row) is not done: Scrimble's toolbox cannot float.
- Contextual Task Bar is not hidden by Tab (not known whether InDesign hides it).

Correction (Dec 25, 8:25 PM): the entry above and its push log line first said 8:30 PM; the push (b324a16) was at
about 8:15 PM MST.

### December 25, 2026, 8:18 PM - 8:30 PM MST: collapse made touch first (pushed, not compiled, not built)

Asked (owner, relayed from the main chat, replying to the b324a16 report): 8:18 PM "This is supposed to be mobile.",
8:19 PM "Or a menu." The main chat's note with it: every panel, the Tools panel and the Control panel need a visible,
finger-sized tap target to collapse and to restore; don't rely on double tap; keys only as extras; install nothing (the
Qt question stays unanswered); push with [skip ci], no build.

Why the first version fell short on a phone: Tab and Shift+Tab need a keyboard; the 2026-12-25 side strips were 12 px
and only showed things "for a moment"; the toolbox double arrow and the Control panel fold were 14-16 px; panel groups
could only be minimized by a double tap.

What changed (Scrimble workspace only):
1. ScrimblePanelVisibility (ui/scrimblecollapse.*): public hideSide()/showSide()/sideHidden() for the three sides
   (Left = Tools panel, Top = Control panel, Right = panel strip with its open panels). While a side is hidden, however
   it was hidden (its Hide button, Tab, Show/Hide All Panels, the Window menu), a finger-sized tab sits at that edge of
   the window (touchSize() wide, twice that long, chrome colour with a border and a double arrow pointing inward; left
   and right near the top, top tab in the middle). A tap brings that side back and it stays (no "for a moment").
   The tabs follow each bar's visibilityChanged. When all three are shown again, the next Tab hides again.
   The thin strips and the "for a moment" code of 2026-12-25 are under #if 0 (ScrimbleEdgeStrip, showSideForAMoment,
   hideSidesShownForAMoment, updateStrips, placeStrips, old constructor, hidePanels, showPanels, eventFilter).
   Auto-Collapse Icon Panels (tap on the page closes a panel opened from its icon) stays.
2. Hide buttons, finger-sized (ScrimbleWorkspace::touchSize(), 34 px on phones), icon |<< pointing at the edge
   (ScrimbleCollapse::hideToEdgeIcon):
   - Tools panel: "Hide Tools Panel" on top; the single/double column double arrow under it (side by side with two
     columns or more), both finger-sized now; then Krimble's handle and the tools.
   - Control panel: the left button now hides it ("Hide Control Panel"); the 2026-12-25 thin fold (setCollapsed, prefs
     key controlPanelCollapsed) is no longer used or read.
   - Panel strip: "Hide Panels" above the Expand Panels / Collapse to Icons double arrow; both finger-sized. Hiding the
     strip closes its open panels too and brings the same ones back with it.
3. Each panel group (the docking area the strip's panels open in): its "Collapse to Icons" button is finger-sized, and
   a finger-sized Minimize / Restore button sits beside it on the sheet along the bottom (portrait): Minimize shrinks
   the sheet to its tab row, Restore gives it 40% of the height. Beside the page (landscape) only Collapse to Icons
   shows, since there is no smaller size to go to. A panel collapsed to its icon is restored by tapping its icon, as
   in InDesign. Double tap on a tab still minimizes, as an extra.
4. Menu: Window > Panels (new, checkable) beside Window > Tools and Window > Control; all three go through
   ScrimblePanelVisibility, so the restore tabs follow the menu too. Window > Show/Hide All Panels and
   Show/Hide Panels except Tools and Control stay.
5. Preferences > User Interface > Panels: Auto-Show Hidden Panels taken out (commented): a hidden panel always leaves
   its tab, so InDesign's "show for a moment at the side" has no job. The note there now describes the buttons, tabs and
   menu first, keys last.

InDesign's terms used: Tools panel, Control panel, Window > Tools, Window > Control, Collapse to Icons, Expand Panels,
Auto-Collapse Icon Panels. Not InDesign's (none exists for these): the Hide buttons, the restore tabs, Window > Panels,
Minimize / Restore button on a panel group (InDesign does that by double click).

Checked: read through against the docking library headers and the earlier code. NOT compiled (no Qt in this session;
installing it was not allowed: the question to the owner is open), not built, not tried anywhere.

Open:
- Toolbox in one column is now 2 x 34 px taller at the top (Hide and double arrow) than before 2026-12-25.
- Whether the app style sheet's touch sizes for QToolButton change the fixed sizes set here.
- Restore tabs sit over the page's edge; they may cover a little of the pasteboard.
- Hidden states are not saved for the next start.

## 2026-12-26 (Dec 25 evening, Mountain Time)

### 8:48 PM - 9:10 PM: build 12 "Crash on boot"; why no crash report could appear; report fixed

Reported (relayed from the main chat, Dec 25): on 0.1.0-alpha.5 (build 12, Actions run 51867798660) "Crash on boot";
asked whether a crash report shows on a second start: "No."; the order: "Load, logo, UI, crash." (no touch needed).

- Build 12 was made from 1b57171: it has the crash report (3c0378a) and the InDesign names (38653a4). It does not have
  the collapsible panels (b324a16, 5eb2474), which came after it.
- Emulator run 5 (Android 16, build 12 fresh): scale box, splash, main window; still running 30 s later; a second start
  the same. No crash. Run 6: where the app can write.
- Found: nothing Scrimble saves under QDir::homePath() is kept on Android. In run 6 the app's files folder
  (/data/user/0/<package>/files) holds Scribus's own folders (settings, palettes, scrapbook, pagepresets: those use
  QStandardPaths), but the app never wrote scrimble_ui_scale or scrimble_ui_scale_ask anywhere on the device (searched
  all of /data and /). HOME is not set for an Android app, so QDir::homePath() is a folder it cannot write to. So:
  - the crash report could never be written on a phone; that is why "No" report showed, whatever crashed;
  - the interface scale chosen in the start-up box, and unticking "Show this at start-up", were never kept: the box
    shows at every start and the scale is always 75 % at the next start.
- Fixed: ScrimbleUiScale::writableFolder() (ui/scrimbleuiscale.*): on Android the app's own files folder, worked out
  from the process name (the package) and the Android user (/data/user/<user>/<package>/files/, else
  /data/data/<package>/files/), so it works before the application object exists (the scale is read before it).
  Elsewhere the home folder, as before. The scale setting and the crash report both use it (old lines commented out).
- Crash report shown at once at start-up (before the scale box and the main window), not after the main window: build
  12 crashes right after its main window appears, so a report waiting for the main window would never be seen.
- The message handler no longer stores a message written while it is storing one (no chance of it calling itself
  without end).
- Checked: desktop copy compiles and a waiting report shows full screen as the very first window; the Android branch
  of writableFolder() compiled in a small test program. Not built for Android.

Cause of the boot crash: not found. It does not happen in the emulator with a fresh install (Android 16 or 14), and
the desktop copy with the same code does not crash. What the phone has that the emulator does not: the settings and
files saved by builds 7 to 11 (including whatever Scribus's own crash handler saved during the build 11 crashes), a
real arm64 processor, Samsung's system. A quick way to tell whether saved settings are the cause, without a build:
clearing Scrimble's storage on the phone (Settings > Apps > Scrimble > Storage > Clear data; it removes Scrimble's
saved settings and anything saved inside the app). Otherwise the next build's report will show where it crashes.

Seen in the emulator's log, not fixed (harmless): at start Qt warns "QString::arg: 2 argument(s) missing" for the
workspace style sheet (ScrimbleWorkspace::styleSheet()).
