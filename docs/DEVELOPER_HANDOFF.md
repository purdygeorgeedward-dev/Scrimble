# Developer handoff: Scribus Android port (branch android-port)

Last updated: 2026-12-25, 8:30 PM MST (collapse made touch first: Hide buttons and restore tabs, not compiled, not built). Previous: 2026-12-25, 8:15 PM MST (collapsible panels and tool bars as in InDesign, not compiled, not built). Previous: 2026-12-25, 11:05 AM MST (crash on every touch: not found; crash report on phones added, not built). Previous: 2026-12-25, 6:50 AM MST (InDesign menu and tool names, not built). Previous: 2026-12-25, 6:30 AM MST (build 11, version 0.1.0-alpha.4, passed; release branch release-0.1.0-alpha.4 pushed; release is the owner's to post; see docs/releases/v0.1.0-alpha.4.md). Previous: 2026-12-24, 10:40 PM MST (version 0.1.0-alpha.4, build asked for). Previous: 2026-12-24, 10:12 PM MST (InDesign list items 51-60, not built). Previous: 2026-12-24, 7:38 PM MST (InDesign list items 41-50, not built). Previous: 2026-12-24, 5:16 PM MST (InDesign list items 31-40, not built). Previous: 2026-12-24, 4:42 PM MST (sizing handles, two-finger move, interface scale at start-up, crash fix, not built). Previous: 2026-12-24, 3:40 PM MST (text importer load failures fixed, not built). Previous: 2026-12-24, 3:03 PM MST (InDesign interface list, items 21-30, and Krimble icon sizing, not built). Previous: 2026-12-24, 2:38 PM MST (items 11-20 and Adobe theme). Previous: 2026-12-24, 2:02 PM MST (items 1-10). Previous: 2026-12-24, 12:50 PM MST (Krimble icons, not built). Previous: 2026-12-24, 6:45 AM MST (banner splash, version 0.1.0-alpha.3, build asked for). Previous: 2026-12-23, 11:05 AM MST. Previous update: 2026-12-21, 3:54 PM MST.

## Dev log
docs/DEVELOPER_LOG.md, started 2026-12-24. Owner: "Keep detailed thorough notes in the dev log." Add a dated entry there
with every piece of work, as well as the push log line.

## InDesign names
Owner, Dec 24, 10:41 PM: "Make sure to use the correct terminology and menu item names used in Adobe InDesign." Applies to
what is already in the app as well as new work. Check names against Adobe's current InDesign documentation, not memory.

Dec 25: menus, commands, tool names and "parent page" wording were matched (not built; table, sources and what is still
unlike InDesign in DEVELOPER_LOG.md, "6:30 AM - 6:50 AM" entry). New names go in actionmanager.cpp's Scrimble block.

## Dec 26: build 12 crash on boot; crash report and scale setting now saved where Android allows (pushed, not built)
- QDir::homePath() is not writable for an Android app: nothing saved there was kept (crash report, interface scale,
  "Show this at start-up"). Use ScrimbleUiScale::writableFolder() (app's files folder on Android) for any Scrimble file.
- Crash report now shown first at start-up (ScrimbleCrashLog::install, before the scale box). Boot crash cause not found;
  not in the emulator. Detail: DEVELOPER_LOG.md, 2026-12-26 "8:48 PM" entry.

## Dec 25: crash on every touch (build 11), crash report (pushed, not built)
- Owner: "It crashes every time I touch it." / "Not the scale box." Not reproduced on the desktop copy with real touch
  events (about 1,500), the Android-only code switched on, and window resizes. Detail: DEVELOPER_LOG.md, "9:50 AM" entry.
- New ui/scrimblecrashlog.* (phones only, installed in main_nix.cpp after initCrashHandler): a crash writes
  $HOME/scrimble_crash.txt (signal, pc/lr, call stack as library + offset + nearest exported name, last 40 touches and
  notes, last 40 messages), then Scribus's handler runs as before. Next start shows it full screen with Copy; the file
  becomes scrimble_crash.txt.previous. ScrimbleCrashLog::note() adds a line; every finger press is noted by
  ScrimbleWindowKeeper.
- Next: owner's report after the next build, then the real fix.

## Dec 25, 8:30 PM: collapse made touch first (pushed, not compiled, not built)
- Owner: "This is supposed to be mobile." / "Or a menu." Detail: DEVELOPER_LOG.md, "8:18 PM - 8:30 PM" entry.
- Finger-sized Hide buttons on the Tools panel, Control panel and panel strip; a hidden one leaves a finger-sized tab at
  that edge of the window that brings it back (ScrimblePanelVisibility::hideSide/showSide). Panel groups: finger-sized
  Collapse to Icons and (bottom sheet) Minimize / Restore. Window > Tools, Control, Panels. Thin side strips, "for a
  moment", Auto-Show Hidden Panels and the Control panel's thin fold are commented out / unused.

## Dec 25: collapsible panels and tool bars (pushed, not compiled, not built)
- Owner: "Scrimble has a very crowded interface." / "It needs collapsible UI elements." Detail, sources and what was
  not tried: DEVELOPER_LOG.md, "7:58 PM - 8:15 PM" entry.
- ui/scrimblecollapse.*: Tab / Shift+Tab (ScrimblePanelVisibility, member scrimblePanelVisibility), thin side strips
  that bring hidden panels back for a moment (Auto-Show Hidden Panels), Auto-Collapse Icon Panels, double-arrow icon.
- Panel strip: top double arrow Expand Panels / Collapse to Icons; same arrow in the panel group's title bar; double tap
  on a tab or title bar minimizes the bottom sheet (beside the page: back to icons). Toolbox: top double arrow, one
  column <-> two. Control panel: left double arrow folds it to a thin bar (not in InDesign, for fingers).
- Window menu: Tools, Control (Ctrl+Alt+6), Show/Hide Panels except Tools and Control; Show/Hide All Panels = Tab.
  Preferences > User Interface > Panels tab. Prefs context "scrimble": autoCollapseIconPanels, autoShowHiddenPanels,
  controlPanelCollapsed.
- Not compiled (no Qt in that session). The next build is the first compile: check these files first if it fails.

## Goal
Real Scribus running on Android phones, then an InDesign-style layout: menu bar, toolbox, docked/floating panels,
modeled on InDesign and on the Krimble app's UI. Owner's words (Dec 11, 2026): "Try to convert Scribus so that it uses
the same kind of UI as InDesign." "Scrap whatever needs to go and do that."

## Dec 24: InDesign list batch 6 (items 51-60, pushed, not built)
- Details, what was and was not tried, problems seen and what is left: docs/DEVELOPER_LOG.md, "8:19 PM" entry.
- New: ui/scrimbledocdialogs.* (New Document, Style Options, Package, Find/Replace Font, Scale, Shear),
  ui/scrimblegaptool.*. Workspaces in ui/scrimbleappbar.cpp; Direct Selection and Gap wiring in
  ui/scrimbleextratools.cpp; PDF tabs in TabPDFOptions::useInDesignCategories().
- Open: one unexplained crash in Scribus's undo seen once in random tapping (see the log entry).

## Dec 24: InDesign list batch 5 (items 41-50, pushed, not built)
- Details, what was and was not tried, problems seen and what is left: docs/DEVELOPER_LOG.md, "5:21 PM" entry.
- New: ui/scrimblemorepanels.* (Layers with objects, Align, Glyphs, Color, Gradient, Find/Change, Convert Text to
  Table). InDesign keys: ActionManager::scrimbleKeys(), moved over once by ScrimbleWorkspace::applyInDesignKeys().
  Type tool types at once (canvasmode_create.cpp). Toolbox tools are ScrActions now (actionmanager.cpp).

## Dec 24: InDesign list batch 4 (items 31-40, pushed, not built)
- Details, what was and was not tried, and what is left: docs/DEVELOPER_LOG.md, "4:44 PM" entry.
- New: ui/scrimblepanels.* (Links, Stroke, Swatches, Paragraph Styles, Character Styles, Effects, Text Wrap),
  ui/scrimbledialogs.* (Text Frame Options, Margins and Columns), View > Screen Mode. Task bar button states fixed.

## Dec 24: sizing handles, two-finger move, interface scale box, crash fix (pushed, not built)
- Details and what was not tried: docs/DEVELOPER_LOG.md, "3:35 PM" entry.
- ui/scrimblewindows.* (as Krimble's dialog handle and two-finger drag), ui/scrimbleuiscale.* (start-up box),
  ui/propertiespalette_xyz.cpp (use-after-delete crash on selecting).
- CMakeLists.txt now links Qt6::GuiPrivate; the first Android build after this is the first time that runs in CI.

## Dec 24: InDesign list batch 3 (items 21-30) and Krimble icon sizing (pushed, not built)
- Details, what was and was not tried, and problems seen: docs/DEVELOPER_LOG.md, "2:39 PM" entry.
- New: ui/scrimbletaskbar.* (Contextual Task Bar), ui/scrimbleextratools.* (Type on a Path, anchor points, ellipse and
  polygon frames, scissors, gradient), scale/shear/corner/indent fields in ui/scrimblecontrolpanel.*, a three-line
  handle and Krimble-style "Icon Size" menu in ui/scrimbletoolbox.*.
- ON HOLD until the plugin dependency fix is pushed (owner: "Fix dependencies first."): corner sizing handles and
  two-finger move as in Krimble, and the next ten list items.

## Dec 24: 12 plugins failing to load (pushed, not built)
- Cause: the 12 text importers (plugins/gettext) were in the Android plugin list. They are not ScPlugins; gtgettext.cpp
  loads them, and it looked in a gettext/ folder an APK does not have. Not a dependency problem.
- Rule: a new library under scribus/plugins is a plugin-manager plugin unless it is under plugins/gettext, which goes in
  SCRIBUS_ANDROID_GETTEXT_PLUGINS (scribus/CMakeLists.txt) and is loaded by gtgettext.cpp.
- Next build: check there is no plugin warning at start, and that Place Text takes a .txt and a .docx. Detail and what was
  not tried: DEVELOPER_LOG.md.

## Dec 24: InDesign interface list, batch 2 (items 11-20) and Adobe theme (pushed, not built)
- Owner: "Go down your list and implement ten items at a time and report after each ten." / "Change theme to match
  Adobe." The theme request replaces the earlier light-theme ask; small icons and gadgets stay.
- Theme: medium dark grey taken from Adobe's help pages ("Interface preferences", updated Jun 2, 2026, lists Dark,
  Medium Dark, Medium Light, Light; colours sampled from the default-screen picture on "Create and manage
  workspaces"): chrome #535353, app bar #4a4a4a, tab strip #424242, fields #454545, selected tool #323232, blue
  #1473e6, light text (ui/scrimbleworkspace.cpp, old light colours commented out). Installs that already stored
  phone defaults (version 1) get only the theme changed (phoneDefaultsVersion 2). Direct Selection arrow is now hollow.
- (11) One Control panel in place of the two Control bars (new ui/scrimblecontrolpanel.*; ui/controlbar.* kept, no
  longer created). It follows the selection and is blank with none (fixes the leftover -3236.3455). It slides
  sideways when it does not fit. (12) rotate 90 and flip. (13) fill and stroke. (14) stroke weight and type.
  (15) opacity. (16) text wrap: none, box, shape. (17) frame fitting. (18) leading (0 = Auto) and tracking.
  (19) character style, paragraph style, caps, columns. (20) Properties panel with nothing selected: document size
  and orientation, facing pages, margins, page, rulers and grids, guides, Place Image (new
  ui/scrimbledocumentpanel.*).
- Size and orientation changes from that panel apply to every page and have no undo (as in Document Setup). Margins
  apply to the current page and can be undone.
- Crash fixed (canvasmode_imageimport.cpp): importing one picture with nothing selected crashed on the empty
  selection. Found through the new Place Image button.
- Tried (desktop phone-sized copy only, portrait and landscape): values follow the selection, rotate, wrap, fit frame
  to content, text size, auto leading, tracking, caps, columns, centre alignment, weight, dashed line, opacity, fill,
  stroke, orientation, linked margins, facing pages, placing a picture, File menu and file dialog in the dark theme.
- Not tried: Android build, any phone, finger sliding of the Control panel (only its thin slide bar with a mouse),
  flip, style lists, New/Delete/Edit Page and Document Setup buttons from the new panel, the other dialogs.
- Seen, not fixed: in landscape the bottom of the tool column and of the right panel strip is off screen (the tool
  column scrolls; the strip shows an arrow). The file dialog has two rows of OK/Cancel buttons and its preview box
  covers part of the list.
- Not done from step 2 of the study, for later batches: Contextual Task Bar, scale/shear, corners, kerning (Scribus
  has no separate setting), indents. Also still left from the first screen: Type on a Path, anchor point tools,
  ellipse/polygon frames, scissors, gradient swatch tool.

## Dec 24: InDesign interface list, batch 1 (items 1-10, pushed, not built)
- Owner: "I want an InDesign user to open this app and recognize it right away." / "Go down your list and implement ten
  items at a time and report after each ten." The list is the study "Scrimble and the InDesign interface",
  https://claude.ai/artifact/VdF2iegiUsnc99nC8GCg6q (suggested order: first screen, two bars, panels, dialogs, habits,
  missing features, long documents). Carry on with the next ten unless the owner says otherwise.
- Done: (1) toolbox one column by default; (2) toolbox in InDesign's order, extras behind press and hold; (3) Hand tool,
  key H (new action toolsPan); (4) screen mode button (preview); (5) default, swap, apply colour, apply none, and
  either fill or stroke in front; (6) InDesign command names (Place Text/Image in File, Package, Find/Change, Swatches,
  Parent Pages, Pages, Links, History, Align, Preflight); (7) panel strip: Properties, Pages, Layers with names, then the
  rest; (8) status bar "[profile] N errors / No errors"; (9) tab title "*name @ NN%" (plain caption kept in the window
  property scrimbleCaption); (10) application bar: Home menu, Essentials menu, Search (ui/scrimbleappbar.*).
- Not changed: light theme and small icons (owner's asks; the study says both differ from InDesign). His Krimble icons
  and close-up splash are as before.
- Seen, not fixed: with nothing or a new shape selected, the Control bar shows disabled leftover numbers
  (X -3236.3455) - next batch (Control panel).
- Next ten (suggested order, step 2): Control bar fields that follow the selection (fix the above), then scale/shear,
  rotate and flip, fill/stroke/weight/type, corners, opacity, text wrap, fitting; text: character style, leading,
  kerning, tracking, indents, columns; Properties panel's nothing-selected view; Contextual Task Bar. Also left from the
  first screen: Type on a Path, anchor point tools, ellipse/polygon frames, scissors, gradient swatch tool.
- Desktop test copy (2026-12-24): builds and runs with Ubuntu's Qt 6.4.2 with local-only shims (QT_MIN_VERSION, a
  Qt::ColorScheme stand-in, QDomDocument::ParseResult rewrite, gettext docxim/odt2im off). Run with SCRIMBLE_PHONE=1
  under Xvfb + matchbox-window-manager, QT_SCREEN_SCALE_FACTORS=2, screen 822x1780. Not an Android test.

## Dec 24: Krimble icons (pushed, not built)
- Owner: "I like the icons, but I prefer my UNDO icon." / "Yes. The one from Krimble." / "Put in all the icons."
  Read as: use Krimble's icon wherever Scrimble has the same action.
- Source: Krimble's silhouette toolbox SVGs (purdygeorgeedward-dev/krimble, master 6faa4ea, krita/pics). Krimble was only read.
- Replaced: undo (his UNDO lettering), Selection, Type, Line, Pen, Rectangle, Polygon, Rotate, Eyedropper, Measure, Zoom.
  Old drawings are commented out in ui/scrimbletoolicons.cpp.
- Kept, no matching tool in Krimble's toolbox: Direct Select, Story Editor, Pencil, Calligraphic, Image Frame,
  Render Frame, Arc, Spiral, Table, Thread, Unthread, Copy Style, toolbox Settings, the right-hand panel strip.
  Redo is unchanged. (Krimble has pencil and calligraphy SVG files that are not on its toolbox.)
- Phones also get the same art in menus, the history panel, the story editor and the layer list:
  IconManager::loadPixmap asks ScrimbleToolIcons::iconsetPixmap first (Android only; desktop keeps the iconset files).
- Credit: the Selection arrow is Timothee Giet's Krita icon (CC BY-SA 4.0).
- Checked: scrimbletoolicons.cpp compiled and every icon drawn with desktop Qt 6.4.2; the iconmanager.cpp Android
  lines show no errors of their own (only the known Qt 6.5 lines). Not built for Android, not seen on a phone.

## Dec 24: banner splash screen
- Owner sent two banners, then "Splash" and "Closeup": the close-up one is the splash (1672 x 941, his art, byte for byte):
  resources/iconsets/1_7_0/images/scrimble_splash_closeup.png. The full-spiral one is not used.
- Phones only: ScribusCore::initPhoneSplash (scribuscore.cpp) + ScSplashScreen::setBanner (ui/splash.*). Black window, whole
  picture fitted (bars above and below in portrait), no status or version text over it. .neversplash is ignored on phones.
- It covers the app's loading after Qt starts. Android's own icon screen and the first start's data unpacking come before it.
- Desktop keeps the earlier splash images and code path.
- Version 0.1.0-alpha.3 (scribus/CMakeLists.txt and the APK file name in the workflow).
- Owner then asked: "Can you build and update the release?"
- Build run 10 (Actions run 51596334772, commit ef028ab): SUCCESS. APK scrimble-0.1.0-alpha.3-arm64-debug.apk in artifact
  scrimble-android-apk (id 17772708599), kept to Jan 7, 2027. Cached debug key restored, so it installs over build 9.
- Release target branch release-0.1.0-alpha.3 pushed at ef028ab. Release creation returned 403; tag v0.1.0-alpha.3, title and
  notes given to the owner. Not tested on a phone.

## Dec 23: scale everything down, InDesign toolbox, remove Scribus leftovers
- Owner, Dec 23: "Reduce all gadgets and icons to smaller sizes and enable touchscreen support. Remove startup
  configuration screens and change every reference from Scribus to Scrimble." / "Convert toolbox icons as we did in
  Krimble to resemble the InDesign toolbar icons. Make the toolbox a configurable scrolling design with column counts
  and sizes set by the user." / "Focus on this extensively. I installed the early build and it had a lot of crap load at
  start which was bigger than my screen. I need everything scaled down and all the Scribus crap removed." Then asked for
  a build and a release with notes, APK, target and tag.
- Whole interface: ui/scrimbleuiscale.* sets QT_SCALE_FACTOR (default 75 %) in main_nix.cpp before the app is made;
  saved in $HOME/scrimble_ui_scale; menu in the toolbox settings button. Smaller per-widget sizes too (touch 34, field
  30, tool bar icon 22). grabRadius 16 and thread-port reach 24 keep finger hit areas.
- Too-wide things found at start: splash (490 x 454, now off on phones), status bar (most of it hidden, minimum width 1),
  saved desktop window size applied after show (skipped on phones, showMaximized). AndroidDialogFitter now also fits
  non-dialog windows. Panels left open are closed at start.
- Toolbox: ui/scrimbletoolbox.* (scroll area, own touch handling: tap, slide, press and hold), ui/scrimbletoolicons.*
  (24 SVG drawings, ours, no Adobe artwork), settings in prefs context "scrimble" (toolboxColumns, toolboxIconSize).
- Scribus leftovers on phones: Help manual, chat, web links, update check removed; About's Online and Updates tabs
  hidden; manual not packed; colour sets renamed Scrimble Basic / Scrimble Small (old names migrate); PDF Creator and
  Producer say Scrimble. Kept: credits, licence, .sla and .sce format names, Scribus version names, internal names,
  Android package org.qtproject.example.scribus_app.
- Version 0.1.0-alpha.2, versionCode = workflow run number (SCRIMBLE_VERSION_CODE). Artifact scrimble-android-apk.
- Build run 9 (Actions run 51401771481, commit aafc50b): SUCCESS on the first try. APK
  scrimble-0.1.0-alpha.2-arm64-debug.apk (136 MB), artifact scrimble-android-apk (id 17692937698), kept to Jan 6, 2027.
  No cached debug key existed, so it made and cached a new one: uninstall the old app first. Not tested on a phone.
- Release v0.1.0-alpha.2 NOT posted: release creation and tag push both returned 403 from Claude's session. The tag,
  title and notes were given to the owner to post.

## Phone goals (2026-12-22, all pushed to android-port with [skip ci], none built)
- Owner, Dec 22, after run 8: "The test APK is still unusable." Goals: 1 skip all setup screens (US English, light
  theme, inches); 2 Scribus -> Scrimble everywhere; 3 phone touch targets; 4 red S vertical split icon; 5 whole UI like
  InDesign in miniature; 6 on-screen keyboard and touch. Approved plan keeps credits/licence and .sla format names as Scribus.
- e01c3ba goal 1: phones skip FirstStartWizard and the start-up New Document dialog; ScribusMainWindow::newDocFromDefaults()
  opens a one-page document from docSetupPrefs. ScrimbleWorkspace::applyPhoneDefaults (end of PrefsManager::initDefaults):
  en_US locale and document language, SC_INCHES, US Letter (defaultSizesList().at(4)), Fusion, stylePalette light, setup
  screens off. applyPhoneStartupPrefs (after readPrefs): setup screens off every start; defaults put over older saved prefs
  once (prefs context "scrimble", key phoneDefaultsVersion = 1; raise it to re-apply). Workspace palette is now light
  (#f0f0f0 chrome, #c8c8c8 pasteboard, orange accent); the dark mockup colours are commented out. File > New still has its dialog.
- e1aeb7c goal 2: scribusapp.cpp ScrimbleNameTranslator (installed first, so queried last; real translations win) turns the
  word Scribus into Scrimble in every tr()/translate() string. Kept: context "About", strings with "*." (file filters),
  "Scribus <digit or <=...>" (versions/formats), Scribus website, scribus.net. applicationDisplayName = Scrimble.
  Not renamed: swatch set names "Scribus Small"/"Scribus Basic" (also internal keys); PDF/PS Creator/Producer metadata.
- 4233044 goal 4: android/icon/scrimble-icon-1024.png (his mockup) -> android/icon/make_icons.py -> android/package-source/res
  (mipmap icons, round, adaptive background/foreground/monochrome). android/package-source/AndroidManifest.xml = Qt 6.10
  template + roundIcon + windowSoftInputMode adjustResize. scribus/CMakeLists.txt QT_ANDROID_APP_NAME Scrimble,
  QT_ANDROID_APP_ICON @mipmap/ic_launcher. Workflow copies android/package-source/. into build/android-package-source before
  configure. Splash: resources/iconsets/1_7_0/images/scrimble_splash_{light,dark}.png (android/icon/make_splash.py), 1_7_0.xml.
- abf8c53 goal 6: ScrimbleTouchController::updateSoftKeyboard (after taps and ScribusView::requestMode): keyboard shown when
  a text frame/path text/table is in modeEdit, hidden otherwise. Double tap = MouseButtonDblClick. ScribusView::inputMethodQuery
  says ImEnabled, ImhNoPredictiveText|ImhMultiLine, empty surrounding text; inputMethodEvent maps deleteSurroundingText to
  Backspace and "\n" to Return. Back = Escape in non-normal modes. Spin boxes get ImhFormattedNumbersOnly.
- f7b24a6 goal 5: isEnabled() always true on phones; Window > InDesign-Style Workspace hidden there. Tap on the selected text
  frame's out port (finger-sized hit area) -> modeLinkFrames (canvasmode_normal.cpp).
- 160cf6e goal 3: PhoneWidgetFilter (scrimbleworkspace.cpp): QScroller touch scrolling on scroll areas (not ScribusView or
  text editors), tabsForPhone on every QTabWidget, QFormLayout WrapLongRows, dialogs over 60% of the screen open full screen
  (QMessageBox and property scrimbleSmallDialog excluded). Item view rows >= 40 px.
- Compile check (desktop Qt 6.4.2, shim for Qt::ColorScheme, QT_MIN_VERSION patched locally only): all changed files
  compile; prefsmanager.cpp/scribus.cpp only show their known Qt 6.5+ lines. Nothing linked; nothing run on a device.
- Next: build (owner says when; next build also changes the debug signing key once, so uninstall the old APK), phone test:
  opens straight to a Letter page, launcher icon/name, keyboard in a text frame, Backspace, Back, out-port threading,
  finger scrolling in dialogs and panels.

## Status as of 2026-12-21 (read fresh from the repo and the Actions log)
- Branches: master = official Scribus trunk bd7909c7f (Dec 8, 2026) plus the Dec 11 deletion commit 9f83620; android-port = master + the port (head 6c99a4e, port code at 1c5c65b). android-layout-studio and publishing-workspace hold the old ChatGPT WebView editor (deleted from master Dec 11) and are still on GitHub.
- Build run 6 (Actions run 48972802441, Dec 12, 2026, commit 1c5c65b) RESULT: configure passed; 1,056 of 1,057 build steps compiled and linked, including libscribus.so, scribus_app and every plugin. The C++ port builds.
- The one failure, step 1,057 "Creating APK for scribus_app": androiddeployqt said "Cannot find android sources in build/android-package-source". Cause: `cmake --build build` also builds the apk target, but the workflow only creates build/android-package-source in the later step "Put the data files in the APK assets". Fix (not made, needs the owner's OK): create that folder before the build step, or build without the apk target first (for example `cmake --build build --target scribus_app` plus the plugin targets), then run the apk target after the assets step as the workflow already does.
- Not yet done: no APK has ever been produced, so nothing has run on a phone. First-run code (assets unpacking, fontconfig, plugin loading from the native library folder) is written but untested.
- InDesign-style layout code: owner approved the mockup and said to build it (Dec 21); see "InDesign-style layout, phone sizing" below.
- Gap analysis (Scribus vs InDesign, ranked for a phone, with sizes and the files each gap touches): Claude Doc "Scrimble: Scribus to InDesign gap analysis", https://claude.ai/artifact/GcmCnBBdgXikwskqkcSas1 (copy in the Claude Duet project files: scrimble/SCRIBUS_INDESIGN_GAP_2026-12-21.md).
  - Scribus trunk already has: linked frames, paragraph/character/table/cell styles, master pages, sections, footnotes/endnotes, cross-references and text variables (marks), style-based TOC and index, optical margins, OpenType features, colour management, PDF/X-1a/X-3/X-4, preflight checker, Collect for Output, IDML import (spreads, master spreads, stories, styles, tables).
  - Missing for InDesign parity (no code found): GREP styles, nested styles, object styles, book files, conditional text, footnotes spanning columns, balanced columns, variable fonts, liquid/Flex layout, EPUB/HTML export.
  - Biggest job: the touch workspace (Scribus is a mouse-and-keyboard Qt Widgets app).
  - Recommended order: APK fix and first phone test; first-run fixes; InDesign-style touch workspace; on-page text editing by touch; live preflight and Package; GREP/nested styles, object styles; IDML testing; books, footnote span, conditional text, variable fonts; later liquid/Flex, EPUB, scripting.
- UI mockup for discussion (no code): Claude Duet project files, scrimble/mockups/.

## Build run 8 (2026-12-21)
- Owner's "Yes and yes" (3:14 PM) to the compile check and build run 8. Started by hand (workflow_dispatch) at 3:20 PM from f1a5b52:
  dialog fit fix f79378e plus the nine InDesign-style layout slices (Window > InDesign-Style Workspace).
- Actions run 50913047145: SUCCESS, 33 minutes. APK scrimble-arm64-debug-run8.apk, 188 MB, artifact scribus-android-apk
  (id 17488838225), kept until Jan 4, 2027.
- Signing: runs 7 and 8 each had a new debug key (the cache step found no ~/.android/debug.keystore to save), so run 8 does
  not install over run 7: uninstall run 7 first. Fixed at 3:54 PM MST (workflow makes the key itself and points ANDROID_USER_HOME at it,
  pushed [skip ci], not built); from the build after that, new builds install over each other while the cache lives.

## First phone test (2026-12-21, run 7 APK on the owner's Galaxy A26)
- Owner: "Scrimble showed me a Scribus document that didn't fit on my screen and then did nothing."
- Cause (from the code, no screenshot): after the main window, ScribusCore::startGUI opens the New Document start-up
  dialog (NewDocDialog, modal, exec()). It is laid out for a desktop screen and is bigger than the phone; its OK/Cancel
  row is off screen, and as a modal dialog it blocks taps on everything else. Android's Back did not close it.
- Fix (not built yet): scribus/scribusapp.cpp, AndroidDialogFitter, installed on the application in the ScribusQApp
  constructor (Android only). Any dialog bigger than the screen when shown gets its contents put in a scroll area, its
  OK/Cancel row (a QDialogButtonBox directly in the dialog's layout) kept below the scroll area, and is sized to the
  screen. Back cancels the open dialog. This covers every Scribus dialog (Preferences, Document Setup, ...), not only
  the start-up one. Layout move checked on desktop Qt 6 (PySide6, offscreen): widgets move, buttons stay visible.
- Next phone test: the start-up dialog fits, scrolls, OK makes a page; Back closes dialogs.

## First APK (2026-12-21, build run 7)
- Owner (Dec 21, 1:14 PM): "Fix everything. Make it work."
- Fix pushed 3810095 (workflow only): apk target left out of the main build (-DQT_NO_GLOBAL_APK_TARGET_PART_OF_ALL=ON);
  build/android-package-source made before configure; APK made only in "Make the APK", after the data files are copied in
  (old APK removed first so it is always rebuilt). -DQT_ANDROID_DEPLOYMENT_TYPE=Debug so Gradle debug-signs it and it installs.
  Gradle's debug key (~/.android/debug.keystore) is cached under scrimble-debug-keystore-v1, so later builds should install
  over it while that cache lives (GitHub drops caches unused for 7 days; a new key means uninstall first).
- Build run 7 (Actions run 50889704822, commit 3810095): SUCCESS in 26 minutes. vcpkg and ccache caches were still there.
  APK: scrimble-arm64-debug-run7.apk, 187 MB (assets/scribus 83 MB). Artifact scribus-android-apk (id 17476579335),
  kept until Jan 4, 2027. Android package name is Qt's default org.qtproject.example.scribus_app; launcher label scribus_app.
- No tags or releases exist in this repo yet.
- Not yet run on a phone. First things to check: the app opens (first start copies about 83 MB of data files, may take a
  while), fonts list shows Android fonts, File > New makes a page, save a .sla, PDF export.

## README (2026-12-21)
- Owner (Dec 21, 2:15 PM): "Write a readme for me." README.md on android-port now describes Scrimble: what it is, alpha status,
  first phone test list, what was dropped on Android, plan, how to get the APK from Actions, build pointers, Scribus credit and GPL notice.
  Author George Edward Purdy (Purdy Design is his DBA, not credited as the app's maker).
- Scribus's own README.md moved to docs/README_UPSTREAM.md (git mv, not deleted). The plain README file is Scribus's and untouched.
- Keep README.md in step with status changes (new builds, layout switched on, app name/package changed, releases).

## InDesign-style layout, phone sizing (started 2026-12-21)
- Owner, Dec 21: "The layouts look great." (mockups in the Claude Duet project files, scrimble/mockups/2026-12-21_scrimble-indesign-layout_*.png),
  then "Start grinding your way through it." and "Resize everything for phones."
- Work goes in 9 slices, each pushed to android-port with [skip ci]; no build until the owner asks:
  1. Switch, colours, phone sizing (done 2:57 PM, see below)
  2. Menu bar: File Edit Layout Type Object Table View Window Help (regrouping Scribus's menus, nothing removed)
  3. Control bar (ui/controlbar.*, written Dec 11) back on, plus style, paragraph style, justify, grid button
  4. Two-column toolbox in InDesign order, long-press flyouts, fill/stroke swatch, undo
  5. Right-edge panel strip: Pages, Layers, Links, Stroke, Swatches, Styles, Properties, TOC, Preflight; beside the page in landscape, bottom sheet in portrait
  6. Status bar: spread, zoom, live preflight dot, layer, parent page
  7. Page view: large handles, magenta margins, thread ports
  8. Touch: pinch zoom, two-finger pan, long-press menus
  9. Phone layouts (single column) for New Document, Document Setup, Preferences, Style Manager, PDF Export
     (on top of AndroidDialogFitter in scribusapp.cpp, which already fits any oversized dialog)
- Slice 1 code: scribus/ui/scrimbleworkspace.h/.cpp (namespace ScrimbleWorkspace).
  - isEnabled(): read once per run. Env SCRIMBLE_WORKSPACE=0/1, else prefs context "scrimble" key "indesignWorkspace",
    else on for Android, off elsewhere. Window > InDesign-Style Workspace (action windowsScrimbleWorkspace) saves the switch
    for the next start. With it off, Scribus's own layout and colours are used (phone sizing stays on Android).
  - isPhone(): Android (or SCRIMBLE_PHONE=1 on desktop for testing). touchSize() 40 px, fieldHeight() 36 px (logical px).
  - applyAppearance(), called in ScribusCore::initCoreServices before icons and the main window: Fusion, dark scheme,
    mockup palette and scratch (canvas) colour when on; app style sheet; panel font size = app font size on phones.
  - ScribusProxyStyle::pixelMetric: phone sizes for scroll bars, indicators, icons, sliders, splitters.
  - Documents always tabbed on phones and in the workspace (initMdiArea and the prefs-change path in scribus.cpp).
  - dock_manager.cpp configureDock: on phones a panel's minimum width is capped at 90% of the screen.
- Slice 2 (menu bar), only with the workspace on: scribus.cpp end of initMenuBar() regroups the menu strings, createMenuBar()
  builds File, Edit, Page (titled Layout), ScrimbleType (Type), Item (Object), ItemTable, View, Windows (Window), Help.
  Insert is Object's first submenu; Extras is Layout > Utilities (not in Window: windowsMenuAboutToShow re-reads the Window
  list into the menu and would duplicate a submenu). Menu keys are unchanged because plugins add items by key.
  extrasManageImages (Links) moved to Window; its enabled state is set by extrasMenuAboutToShow on Window's aboutToShow.
  Portrait: QMenuBar puts menus that don't fit behind its extension button on the right.
- Slice 3 (Control bar), workspace only: ui/controlbar.* compiled again; scribus.cpp makes it in initToolBars (controlBar is
  nullptr when the workspace is off, every use is guarded). Two bars: ControlBar (reference point, X, Y, W, H, angle) and
  textBar() (font family + style, size, 4 alignments, paragraph style). setNarrow() puts textBar on its own row when both
  don't fit the window width. File/Edit/PDF/View tool bars hidden at start in the workspace (not saved).
- Slice 4 (toolbox), workspace only: ui/scrimbletoolbox.* (member scribus.h scrimbleToolbox, nullptr when off). Grid of
  ScrimbleToolButton, each showing one of a list of Scribus tool actions (DelayedPopup menu for the rest; the action that
  turns on takes the slot). ModeToolBar still exists but hidden: canvas code reads its SubMode/ShapeVals and it puts the
  shape picker menu on toolsInsertShape. Swatch reads fillColor()/lineColor() of the first selected item, else
  itemToolPrefs().shapeFillColor/shapeLineColor; tap triggers toolsProperties.
- Slice 5 (panel strip), workspace only: ui/scrimblepanelstrip.* (member scrimblePanelStrip; setupPanels() after
  dockManager->initWorkspaces()). Panel entries are ADS dock widgets moved into one panel area made on first open with
  addDockWidget(Right or Bottom); other panels join it as tabs. Orientation = window height > width. Command entries
  trigger extrasManageImages, editColorsAndFills, editStyles, extrasGenerateTableOfContents, toolsPreflightVerifier.
  Scribus has no Swatches/Styles/TOC/Links docks: those are dialogs for now (dock versions would be new work).
- Slice 6 (status bar), workspace only: ui/scrimblestatus.* (member scrimbleStatus) inserted at permanent index 6 in
  initStatusBar(). Live preflight = DocumentChecker::checkPages/Layers/Items/Styles (not checkDocument(), which updates
  marks), debounced 3 s on ScribusDoc::docChanged. Parent page label polled every 700 ms from doc->currentPage().
- Slice 7 (page view): handles 14 px on phones (util_gui.cpp), grabRadius raised to 12 on phones (applyAppearance for app
  prefs; scribus.cpp where each document becomes active, which is saved into that document). Workspace: selection colour
  and margin colour overridden at draw time only; thread ports drawn by drawScrimbleThreadPorts() in canvasmode.cpp
  (drawing only; tapping a port to thread is not wired yet).
- Slice 8 (touch): ui/scrimbletouch.* made in ScribusView's constructor on phones. The canvas accepts touch events, so Qt no
  longer makes mouse events from touches there: the controller sends them itself (QCoreApplication::sendEvent of
  QMouseEvent to the canvas). Pinch uses ScribusView::zoom(x, y, scale, true), scroll uses ScribusView::scrollBy.
- Slice 9 (dialogs, phones): preferencesdialog.cpp, stylemanager.cpp, pdfexportdialog.cpp call the ScrimbleWorkspace
  helpers right after setupUi / the tab widget is made. Orientation is read when the dialog is built.
  Not done: New Document (owned by the startup fix work); the individual settings pages are still desktop grids
  (they fit and scroll through AndroidDialogFitter).
- All 9 slices pushed 2026-12-21. Compile check the same day (desktop Linux, Qt 6.4.2 with a local Qt::ColorScheme shim):
  all 20 changed .cpp files compile with no errors or warnings. Not checked there: linking, Android-only lines, Qt 6.10.
  Workspace off (Window > InDesign-Style Workspace, next start) gives Scribus's own layout.

## Where things are
- master = official Scribus at bd7909c7f (Dec 8, 2026), same files. The ChatGPT WebView editor was deleted (9f83620).
- android-port = master + the port. All port work and builds happen here.
- Build: .github/workflows/android-port.yml, runs on each push to android-port (commits with [skip ci] do not run).
  - Qt 6.10 for Android (install-qt-action, official binaries), NDK 27.2.12479018, API 28 minimum.
  - Libraries from vcpkg (microsoft/vcpkg pinned at 79db22a0), triplet arm64-android, static. List: android/vcpkg-packages.txt.
  - Static libraries are all offered to the linker in one --start-group/--end-group at the end of link lines.
  - Logs: run annotations show the first errors; full logs in the artifact scribus-android-logs.
  - APK: artifact scribus-android-apk (debug-signed for now).

## What was dropped for Android, and why
- Scripter (Python plugin): no Python on Android. scribus/plugins/CMakeLists.txt, CMakeLists_Dependencies.cmake.
- CUPS printing: not on Android.
- Translations (.qm): need Qt's translation tools; English only for now.
- Off by configure options: OpenSceneGraph 3D (WANT_NOOSG), PoDoFo, Boost tools, system libhyphen (bundled hyphen used), libzip, GraphicsMagick.
- Every change is marked "ANDROID PORT 2026-12-11" and keeps the desktop path unchanged.

## Kept as priority
Linked text frames, paragraph/character styles, master pages, hyphenation, TOC, PDF export (all in Scribus core).

## How the Android app is put together
- scribus (SHARED library, libscribus.so): all of Scribus. Plugins link to it, as they link to the program on desktop.
- scribus_app (made by qt_add_executable, a MODULE library on Android): main.cpp only. Gets the apk target.
  QT_ANDROID_EXTRA_LIBS on it lists libscribus.so and every plugin; QT_ANDROID_PACKAGE_SOURCE_DIR is build/android-package-source.
- Plugins: scribus/CMakeLists.txt collects all MODULE targets under plugins/ and writes scandroidplugins.h (file names);
  pluginmanager.cpp loads that list from the app's native library folder (found with dladdr in scpaths.cpp).
- Data files: the workflow runs cmake --install into a staging folder and copies everything except .so/.a into
  android-package-source/assets/scribus. On first run (and after each new build) scpaths.cpp copies assets:/scribus
  into the app's data folder (.../install/) and all Scribus paths point there (WANT_RELOCATABLE=ON).
- Fonts: scpaths.cpp writes a fonts.conf listing /system/fonts, /product/fonts and the app's fonts folder,
  and sets FONTCONFIG_FILE before FcInit (main_nix.cpp calls ScPaths::instance() first).
- Qt-Advanced-Docking-System: its X11/xcb code is skipped on Android (Q_OS_ANDROID added to its Unix checks, CMake skips
  the linux title bar and the xcb link).

## State
- Run 1: vcpkg libraries all built for arm64-android. Configure failed (plugins linking to a MODULE library). Fixed in the 1:06 PM push.
- Run 2: configure failed on generator expressions in QT_ANDROID_EXTRA_LIBS (needs Qt policy QTP0002 NEW). Fixed 1:20 PM.
- Run 3: stopped at apt-get update (runner's Microsoft package source returned 403). Workflow fixed 1:33 PM.
- Run 4: configure passed; 740 of 1057 build steps compiled; only error was X11 headers in scfonts.cpp. Fixed.
- Run 5: everything compiled; linking libscribus.so failed (globals in main_nix.cpp, missing Android docking functions). Dec 11 1:47 PM: port put on hold by owner.
- Dec 12: owner: "Complete it" and "When you get to the InDesign style layout, stop." Stage 1 only: ported and working with Scribus's own UI. Link fixes pushed; run 6 started.
- Dec 12, 5:14 AM: paused again by owner. Resume from 1c5c65b: read run 6's result, fix what it shows, get the APK, test on a phone.

## InDesign-style layout (written Dec 11, switched off Dec 12 by owner's word; not compiled)
- Control bar: ui/controlbar.h/.cpp, a tool bar on its own row under the menu bar (scribus.cpp initToolBars).
  X, Y, W, H and angle fields mirror the Properties panel's fields (PropertiesPalette_XYZ), so changes go through
  the panel's own code (units, anchor point, undo, groups). Text frames add font, size and alignment
  (ScribusDoc::itemSelection_SetFont/SetFontSize/SetAlignment).
- Panels: DockManager::createDefaultWorkspace (manager/dock_manager.cpp). Properties and Content open on the right;
  the other panels in the right edge's icon strip (ADS auto-hide), opening over the page. On Android all panels
  are in the icon strip. The original Scribus layout is kept in the same function under #if 0.
- Tools: the existing Tools bar on the left. On Android the File, Edit and PDF bars are off by default
  (ScToolBar::initVisibility(bool visibleByDefault)); their commands are in the menus.
- Menu bar: kept inside the window on Android (Qt::AA_DontUseNativeMenuBar, main_nix.cpp).

## Next
0. (Dec 21) Only the APK packaging step is left to fix; see "Status as of 2026-12-21" above. (Done 3810095, run 7 built the APK.)
1. Fix build errors until an APK builds. (Done Dec 21, run 7.)
1a. Phone test of the run 7 APK; fix first-run problems it shows.
2. Package resources (icons, profiles, dicts, swatches, templates) and plugins in the APK; make it start and open a document.
3. InDesign-style layout.

## Not doable from this session
- Deleting branches on GitHub (refused). android-layout-studio and publishing-workspace still exist.
