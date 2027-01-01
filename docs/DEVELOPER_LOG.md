# Scrimble developer log (android-restart branch)

Detailed, dated notes for every step on the restart branch. Times are Mountain Time (El Paso, MST).
The full history before the restart is on branch android-port (docs/DEVELOPER_LOG.md, docs/PUSH_LOG.md, docs/DEVELOPER_HANDOFF.md).

## 2026-12-26

### 4:58 AM - 5:05 AM: restart from the plain Android port

Asked (owner, 4:54-4:57 AM MST, main chat):
"I should not have let you build so much at once. Now tracing the cause if the crash is impossible. We should scrap it and start overn"
"Yes. Somewhere along the way the crashes began. We can't find it now."
"I don't know. Probably pretty far back"
"Retrace your steps."

Plan: a new branch from the plain Scribus Android port; android-port kept untouched as the record; the later changes added
back in small batches in their original order, a build and a phone test after each, so the batch that brings the crashes
back is found.

Done:
- Branch android-restart made at 3810095 ("Android port: make the APK after the data files are in place; debug-sign it").
- Read fresh from the repo (git log of android-port, its docs/PUSH_LOG.md and docs/DEVELOPER_LOG.md, GitHub Actions runs).

Why 3810095:
- Builds 1-6 (Dec 11-12) failed. Build 7 (Actions run 50889704822, 3810095, Dec 21 1:42 PM MST) was the first APK.
- 3810095 is plain Scribus for Android: the Dec 11 InDesign-style layout was switched off and commented out at 1c5c65b.
- The next code commit, f79378e (AndroidDialogFitter, Dec 21 2:50 PM MST), is the first Scrimble change.
- Phone test of build 7 (Dec 21, 2:50 PM MST): started; New Document dialog bigger than the screen and modal, OK/Cancel off
  screen, nothing else responded. No crash reported. So build 7 can show whether the app starts, but little else.

What is known about where the crashes began (from android-port's notes):
- Build 8 (run 50913047145, f1a5b52, Dec 21): owner, Dec 22: "The test APK is still unusable." No crash named.
- Build 9 (run 51401771481, aafc50b, Dec 23) and build 10 (run 51596334772, ef028ab, Dec 24): never confirmed on a phone by
  build number. Dec 24, 2:55 PM MST: "It's still very crashy." with screenshots from build 10 or earlier (build not confirmed).
- Build 11 (run 51733575976, 8472e25, 0.1.0-alpha.4): "It crashes every time I touch it." / "If I touch File it crashes."
- Build 12 (run 51867798660, 1b57171, 0.1.0-alpha.5): "Crash on boot", after the main window shows.
- So the crashes are in build 10 or earlier, possibly build 9 or 8.

APKs still on GitHub (Actions artifacts, need a GitHub login to download):
- Build 7: artifact 17476579335 (scribus-android-apk), expires 2027-01-04.
- Build 8: artifact 17488838225 (scribus-android-apk), expires 2027-01-04.
- Build 9: artifact 17692937698 (scrimble-android-apk), expires 2027-01-06.
- Build 10: artifact 17772708599 (scrimble-android-apk), expires 2027-01-07.
- Build 11: artifact 17851440780, expires 2027-01-08. Build 12: artifact 17880794691, expires 2027-01-09.
- Signing: build 7 used a different debug key from builds 8 onward (8c3bdc3), and Android refuses older versions over
  newer ones, so the installed Scrimble has to be uninstalled before each older APK.

Not done: no build started on this branch. Waiting for the owner.

### 7:59 AM - 8:01 AM: build of the restart branch started

Asked (owner, 7:59 AM MST, main chat): "Clearing the data never did anything. Go back to the first revision and build it again."
- So the old build 8 APK test was skipped.
- 8:00 AM MST: build 13 started by hand (workflow_dispatch on android-restart, Actions run 51964905199, at 9a0d91e = 3810095 code plus docs).

### 8:33 AM - 8:40 AM: build 13 passed

- Actions run 51964905199 (build 13) SUCCESS at 8:33 AM MST from 9a0d91e (3810095 code). All steps passed.
- APK: scrimble-arm64-debug-run13.apk, artifact scribus-android-apk (id 17919169077, 113,662,683 bytes zipped), expires
  2027-01-09. Logs artifact 17919463040, apk.log artifact 17920086198.
- Release target branch release-restart.1 pushed at 9a0d91e. Release details: docs/releases/restart.1.md. Creating the release
  is the owner's (session gets 403); tag v0.0.1-restart.1.
- Not checked: the APK was not opened (artifact downloads are blocked from the session); not run on a phone.
- Launcher name and package are still Scribus's at this commit (scribus_app, org.qtproject.example.scribus_app). Uninstall
  the old Scrimble first.
- Next: owner's phone result. Then add changes back from f79378e in original order, small batches, a build each.

### 10:22 AM - 10:27 AM: build 13 shows a blank white screen; scaling prompt added (batch 1)

Asked (owner, main chat): 10:22 AM MST "This version just loads a blank white screen." 10:23 AM MST "Try adding the scaling prompt."

Build 13 compared with build 7 (job logs of Actions runs 50889704822 and 51964905199):
- Same code (3810095), same Qt (6.10.3 for Android), same NDK (27.2), same vcpkg commit (79db22a0), android-28.
- APK artifacts differ by 122 bytes (113,662,805 vs 113,662,683 zipped). So build 13 is in effect build 7 rebuilt.
- Differences: build 13 had no caches (GitHub caches are kept per branch; android-restart is new), so vcpkg libraries and
  ccache were rebuilt from scratch with the same pinned versions, and the debug signing key is new (cache
  scrimble-debug-keystore-v1 not found). The new key only matters for installing over older builds.
- Nothing in the logs explains a white screen.

Likely cause (from the code, not proven on the phone): at the first start after install, before any window is drawn,
scpaths.cpp androidDataRoot() copies every Scribus data file from the APK into the app's storage on the main thread, then
FcInit() and Scribus's font scan read all Android system fonts. Android shows Qt's empty white window until that ends.
This happens on every fresh install and after each rebuild (the copy is stamped with the build time). On Dec 21 build 7
showed the New Document dialog; how long the owner waited then is not recorded. Not checked: whether build 13 gets past it
if left for some minutes, or on a second start.

Batch 1 pushed (scaling prompt), from android-port, code unchanged except where noted:
- scribus/ui/scrimbleuiscale.h/.cpp copied whole from android-port (aafc50b, 9632f24, 814ff2a): 75 % interface scale on
  phones by default (QT_SCALE_FACTOR set before the application starts), "Interface scale" box at start-up (slider 50-150 %,
  - and + buttons, "Show this at start-up", OK), choice used at once and saved in the app's own files folder (814ff2a fix).
  addMenu() comes along but is not called (the toolbox that called it is not on this branch).
- scribus/main_nix.cpp: ScrimbleUiScale::apply() before ScribusQApp is made.
- scribus/scribuscore.cpp: ScrimbleUiScale::askAtStart() at the start of initSplash(), before any window.
- scribus/CMakeLists.txt: Qt6::GuiPrivate (needed for the private scale call); CMakeLists_Sources.txt: the new file.
- Not compiled here (no Qt in this session). The same file and the same two calls were compiled in builds 11 and 12; the
  814ff2a part (writableFolder) never was.
- Note: the box comes after the data copy and font scan above, so a first start still shows white until those finish.
- Not built. Build waits for the owner.

### 10:29 AM - 10:31 AM: owner's new icon as the launcher icon (batch 2), build started

Asked (owner, scrimble channel): 10:29 AM MST "Yes. Do you need other resolutions on the icon?" (yes to putting his new icon
in as the app icon on android-restart); 10:30 AM MST "Yea" to "Should it also build 6ec6474, with the scale prompt and the icon?"

Done:
- android/icon/scrimble-icon-512.png: his icon (512 x 512, red serif S on a half black, half white square), unchanged.
- android/icon/make_icons.py (based on android-port's Dec 22 script): makes android/package-source/res/mipmap-*:
  ic_launcher.png (whole square) and ic_launcher_round.png (circle) at 48 dp for mdpi-xxxhdpi; adaptive icon layers at
  108 dp: background (black left, white right, split at x 256, full bleed), foreground (the S in red 249,2,1, scaled to
  0.55 so every pixel of it is inside the 66 dp safe circle), monochrome (S shape, themed icons); mipmap-anydpi-v26 XML.
  Checked by a preview with a circle mask: nothing of the S is cut.
- .github/workflows/android-port.yml: copies android/package-source/ into build/android-package-source before configure.
- scribus/CMakeLists.txt: QT_ANDROID_APP_ICON @mipmap/ic_launcher. No manifest of our own: Qt's template is used as in
  build 7. No old icon reference existed on this branch (Qt's default icon), so nothing to comment out.
- Launcher name not changed (still scribus_app at this point in the history); not asked.
- Build 14 started by hand (workflow_dispatch on android-restart) with batch 1 (scale prompt) and batch 2 (icon).

### 10:35 AM - 10:43 AM: batch 3 pushed (no set-up screens, Scribus to Scrimble, Scrimble splash), not built

Asked (owner, 10:31 AM MST): "Keep excellent notes and put the docs in the doc folder, prep all the releases."
(10:35 AM MST): "Next time remove all startup setup prompts and change all mentions of Scribus to Scrimble and make sure the
splash is the Scrimble splash." The Interface scale box he asked for today stays.

Batch 3, taken from android-port where the work exists (code copied, Scrimble-workspace parts left out):
- New scribus/ui/scrimblephone.h/.cpp (namespace ScrimblePhone): isPhone(), applyPhoneDefaults(), applyPhoneStartupPrefs().
  These are the start-up parts of android-port's ScrimbleWorkspace (e01c3ba, Dec 22) on their own: US English, light theme
  (Fusion, light palette), inches, US Letter, no first start wizard, no New Document start-up dialog; older saved values
  replaced once per install (prefs context "scrimble", key phoneDefaultsVersion 1).
- prefsmanager.cpp: applyPhoneDefaults() at the end of initDefaults(). scribuscore.cpp: applyPhoneStartupPrefs() after
  readPrefs(); no first start wizard on phones; phones open straight to a new page (ScribusMainWindow::newDocFromDefaults(),
  new in scribus.cpp/.h) instead of the start-up dialog, also when there are files to recover and the recovery is declined.
  File > New still opens the New Document dialog.
- scribusapp.cpp (from e1aeb7c): ScrimbleNameTranslator turns the word Scribus into Scrimble in every tr() string;
  applicationDisplayName Scrimble. Kept as Scribus, as in the plan he approved on Dec 22: the About dialog (credits, licence),
  file type filters (Scribus Documents (*.sla ...)), Scribus version and format names (also "Scribus 1.7.0..." in the
  window title, because a version number follows), scribus.net and the Scribus website.
- scribus/CMakeLists.txt (from 4233044): launcher name Scrimble (was scribus_app).
- Splash (from ef028ab, Dec 24): his close-up banner, resources/iconsets/1_7_0/images/scrimble_splash_closeup.png (1672 x 941),
  whole on black, maximized (ScribusCore::initPhoneSplash, ScSplashScreen::setBanner/drawContents); phones always show it
  (scribusapp.cpp parseCommandLine), and the theme pixmap swap is skipped on phones (scribuscore.cpp initCoreServices).
  Order at start: data copy and fonts, Interface scale box, splash, rest of start-up.
- Not in this batch (still say Scribus): colour set names "Scribus Basic"/"Scribus Small" and PDF Creator/Producer metadata
  (android-port aafc50b also renamed those, with a migration of saved names); Android package name.
- Not compiled here (no Qt in this session); not built. Build waits for the owner.

### 10:55 AM - 10:56 AM: build 14 passed; release restart.2 prepared

- Actions run 51982979602 (build 14) SUCCESS at 10:55 AM MST from f2506dc (batches 1 and 2). Caches from build 13 were used.
- APK: scrimble-arm64-debug-run14.apk, artifact scribus-android-apk (id 17927131341, 113,838,368 bytes zipped), expires
  2027-01-09. Logs artifact 17926523883, apk.log artifact 17926966487.
- Release target branch release-restart.2 pushed at f2506dc. Release details: docs/releases/v0.0.1-restart.2.md.
- docs/releases/restart.1.md renamed to v0.0.1-restart.1.md (files are named by tag from now on).
- Batch 3 (1af0517) is not in build 14.
- Not checked: the APK was not opened (artifact downloads are blocked from the session); not run on a phone.
- Correction (same push window): the debug signing key was not kept between builds 13 and 14 ("Cache not found for input
  keys: scrimble-debug-keystore-v1" in both logs). At 3810095 the workflow's save step does not find Gradle's key; android-port
  fixed that later in 8c3bdc3 (workflow only: makes the key with keytool when the cache has none, sets ANDROID_USER_HOME).
  So each restart build so far needs the old one uninstalled. 8c3bdc3 is a candidate for the next batch.

### 11:05 AM: metal Interface scale box and glossy S (branch restart-metal-scale)

- Owner, Dec 26, 10:35-10:59 AM MST: "The scale prompt is the only thing that will make this app functional." / "I'd rather
  it had the little metal gadget from the other apps on the scaling and a nice metal UI." / "Aepro" / on the mockup: "No metal
  things at the ends. Just triangles." / "The s is the new icon." / "Ok" / "Push all of it and build it".
- Where the metal control comes from: Audio Everything Pro, branch dot/aepro-next-fixes (newest, Dec 26 01:18 MT). All its
  metal controls share one steel disc art, res/drawable-nodpi/steel_disc.png, drawn by ProTheme.drawSteel: the big volume knob
  (VolumeKnobView), compact dials (RotaryKnobView), the Balance slider thumb (BalanceSliderView) and the Volume Boost switch
  (SteelSwitchView). The scale box is a slider, so it follows BalanceSliderView: dark slot, orange glow fill to the steel thumb,
  ticks. Colours from ProTheme: accent #FF931F, text #EEE8E2, dim text #B9B0A8.
- Mockups (okayed as v2): /mnt/project-files/scrimble/mockups/2026-12-26_scale_box_metal_mockup.png and _v2.png (project files).
- Code, ui/scrimbleuiscale.cpp: new painted widgets in an unnamed namespace, no Q_OBJECT (no moc change): MetalDialog (brushed
  metal panel, bevel, four screws), MetalTitle ("INTERFACE SCALE" with side lines), TriangleButton (orange triangles, hold to
  repeat), SteelSlider (50-150 % in steps of 5, drag or tap anywhere on it), SteelSwitch ("Show this at start-up"), MetalButton
  (OK). askAtStart() builds the box from these; the old grey box is kept under #if 0. Same behaviour as before: saved size,
  75 % default, choice used at once, switch saves "show at start-up". Window flags unchanged (Qt's title strip may still show).
- ui/scrimblesteeldisc.h: his steel disc from AE Pro cut to 192 x 192 PNG (46,362 bytes) as a byte array, loaded with
  QImage::loadFromData, so no resource file or CMake change is needed. Qt has no blur, so glows are stacked soft strokes.
- Icon: android/icon/scrimble-icon-512.png is now his glossy, shaded S (sent Dec 26 10:56 AM MST); the flat S is kept as
  scrimble-icon-512-flat.png. make_icons.py keeps the icon's own shading in the adaptive foreground (old flat-red lines
  commented out); all mipmaps remade. The S stays inside the 66 dp safe zone, as before.
- Checked: scrimbleuiscale.cpp compiles with no warnings (g++ -Wall -Wextra, Qt 6.4.2 desktop headers, private headers
  included) and the box was drawn off-screen with SCRIMBLE_PHONE=1; it matches the mockup. Not compiled with the Android
  toolchain or Qt 6.10, not built, not run on a phone.

### 10:59 AM - 11:05 AM: metal scale box and glossy S merged; build 15 started

Asked (owner, 10:59 AM MST, in the mockup thread): "Push all of it and build it"
- Branch restart-metal-scale (mockup thread, 76c8496: metal Interface scale box with Audio Equalizer Pro's steel thumb and
  orange triangles, glossy red S launcher icon; its own notes are in the entry above) was made from android-restart at
  b2850a5, so android-restart was fast-forwarded to 76c8496. No conflicts, nothing else changed.
- 11:03 AM MST: build 15 started by hand (workflow_dispatch on android-restart, Actions run 51986870583) at 76c8496.
  It holds batches 1-3 plus the metal scale box and glossy S.

### 11:23 AM - 11:28 AM: build 15 passed; release restart.3 prepared

- Actions run 51986870583 (build 15) SUCCESS at 11:23 AM MST from 76c8496 (batches 1-3, metal scale box, glossy S).
- APK: scrimble-arm64-debug-run15.apk, artifact scribus-android-apk (id 17927664655, 116,100,267 bytes zipped), expires
  2027-01-09. Logs artifact 17927917279, apk.log artifact 17928700225.
- Release target branch release-restart.3 pushed at 76c8496. Release details: docs/releases/v0.0.1-restart.3.md.
- Signing key: still a new one each build (8c3bdc3 not on this branch), so uninstall first.
- Not checked: the APK was not opened (artifact downloads are blocked from the session); not run on a phone.
- Waiting for the owner's phone result of build 14 and/or 15.

### 11:52 AM - 11:54 PM: phone report on build 15; launcher name fixed in the manifest; build names on downloads

Reported (owner, 11:52-11:53 AM MST, in the scale box thread): "It still says Scribus_app." / "And the Scribus setup I asked
you to remove" / "And now white screen again"

Checked:
- Build 15 (Actions run 51986870583) was built from 76c8496 (the job log's checkout fetched exactly that commit), and
  76c8496 holds batch 3 (1af0517 is its ancestor): ui/scrimblephone.cpp and ui/scrimbleuiscale.cpp were compiled
  (build steps 651 and 653), QT_ANDROID_APP_NAME "Scrimble" was set in scribus/CMakeLists.txt.
- In the code of 76c8496 the first start wizard is skipped on Android and the New Document dialog is replaced by a new
  page, and the scale box comes before any window. So a first start wizard or New Document dialog on the phone does not
  match build 15's code. Not known: which APK was installed (every build's download was named scribus-android-apk,
  the files inside only differ by run number, and none set a version Android shows).
- Launcher name: the job log does not show the final manifest, and the APK can't be opened from this session. Qt's docs
  (cmake-target-property-qt-android-app-name, Qt 6.9+) say QT_ANDROID_APP_NAME sets the launcher name unless the manifest
  names it; the restart branch had no manifest of its own, and the result on the phone may still be scribus_app.

Pushed (not built):
- android/package-source/AndroidManifest.xml: android-port's manifest (4233044; built in android-port builds 9-12) with
  android:label="Scrimble" written on the application and the activity, so the name no longer depends on
  QT_ANDROID_APP_NAME. adjustResize (keyboard batch) left out for now.
- scribus/CMakeLists.txt: version name 0.0.1-restart.4 and version code = build number (QT_ANDROID_VERSION_NAME/CODE, as on
  android-port), shown in Android's Settings > Apps > Scrimble > App info.
- .github/workflows/android-port.yml: download named scrimble-restart-build<N>-apk and the APK inside
  scrimble-restart-build<N>-arm64-debug.apk (old names commented). -DSCRIMBLE_VERSION_CODE=<build number>.
- Asked the owner which file he installed and what he saw in order.

### 11:54 AM - 11:55 PM: the phone was running build 13; one signing key from the next build on

- Owner, 11:54 AM MST: "It says debug run 13." So the three reports above (Scribus_app, Scribus setup, white screen) were
  about build 13, not build 15. Build 15 is not tested yet. No code changed for those reports; the manifest label, version
  and download names pushed just before stay (they make each phone test name its build).
- Cause of the mix-up: every restart build had its own debug signing key, so a new build could not install over the old
  one, and every download had the same name.
- .github/workflows/android-port.yml (from android-port 8c3bdc3): the debug key is made with keytool when the cache has none
  and Gradle uses it through ANDROID_USER_HOME; the existing save step keeps it. The next build makes the key once (one more
  uninstall needed); builds after it install over each other. Not built; asked the owner before building.

### 11:56 AM - 11:57 PM: build 15 crashes on touch; lead: the scale box changes Qt's scale while the app runs

Reported (owner, 11:56 AM MST, scale box thread): "I have the new one now and it crashes on touch", with two screenshots
(docs/phone-reports/2026-12-26_build15_*.jpg):
- Main window reached: Scribus's own layout (File Edit Item Insert Page Table Extras, tool bar, Custom Shapes panel),
  a page with inch rulers, unit "in". So batch 3's phone defaults are in force and no New Document dialog showed.
- Warning at start: "There is a problem loading 12 of 59 plugins" (the 12 text importers). Same warning as android-port before
  24758b8 (Dec 24), which fixed it; not on this branch yet.

Lead (from the code, not proven on the phone):
- ScrimbleUiScale::askAtStart() calls QHighDpiScaling::setGlobalFactor() (Qt private API) while the application is running,
  but only when the chosen size differs from the saved one (scrimbleuiscale.cpp, "if (chosen != before)").
- History matches it: the box with this call came in android-port 9632f24 (Dec 24), first built in build 11, the first build
  reported as "It crashes every time I touch it." The size never saved on Android until 814ff2a (Dec 26, never built
  there), so on the phone every start began at 75 % and any other choice called setGlobalFactor every time. The emulator
  runs on Dec 25 likely pressed OK without moving the slider, which skips the call, and did not crash.
- The restart builds 13 (no box) did not get far enough to touch; 14 and 15 have the box.
- Free test with build 15, no build needed: start it, leave the box at 75 % and press OK, then touch. If that does not
  crash and a changed size does, the runtime scale change is the cause.
- Possible fix if confirmed: no scale change while running; the chosen size is saved (works since 814ff2a) and used from the
  next start through QT_SCALE_FACTOR, which Qt reads before the app starts. Discuss with the owner before changing code.
Asked the owner what he touched and whether he changed the size in the box.

### 11:57 AM - 11:58 PM: the touch that crashes build 15 is File

- Owner, 11:57 AM MST: "File" (tapping the File menu crashes build 15, as build 11 did on android-port on Dec 25).
- The File menu has no code that runs when it opens (scribus.cpp connects aboutToShow only for Extras and Windows);
  android-port's Dec 25 trace found the same. Opening it only makes a new pop-up window, which Qt sizes with its scale
  factor. That fits the lead above: a scale factor changed while the app runs (setGlobalFactor) could break the first new
  window made after the change. Still unproven; the 75 % test with build 15 tells.

### 12:07 PM - 12:08 PM: scale box ruled out; the plugin warning fixed (batch 4)

- Owner, 12:07 PM MST: "I tried both. Crash. It was crashing before we added the slider." So the File crash happens with the
  box left at 75 % too, and the runtime scale change is not the cause. Lead dropped. The crash is most likely in the base
  Scribus Android port itself (build 13 never got far enough on his phone to show it).
- Owner, 12:08 PM MST: "Please fix the dependency error at the top." (the "problem loading 12 of 59 plugins" warning)
- Batch 4, from android-port 24758b8 (Dec 24), code copied as is (comment tags renamed RESTART), docs not copied:
  - scribus/CMakeLists.txt: the 12 text importers under plugins/gettext (they are not Scribus plugins: no <name>_getPlugin)
    get their own build-time list SCRIBUS_ANDROID_GETTEXT_PLUGINS and are taken out of the plugin manager's list; they are
    still packed in the APK's library folder.
  - scribus/gtgettext.cpp: on Android the importers are loaded by name from that list and from the APK's library folder
    (no gettext/ folder there); an empty or unknown importer choice no longer reads m_importers[-1].
  - android-port checked this on a desktop copy that mimics the APK's single library folder; never built for Android
    before (android-port builds 11 and 12 had it, but their crashes hid any result).
- Not built. Next idea for the File crash, not started: a crash report on the phone (android-port 3c0378a + 814ff2a:
  where it crashed, the last messages, shown at the next start) so the phone itself says where it breaks.

### 12:09 PM - 12:10 PM: what every crashing build shares that builds 7 and 8 did not

Owner, 12:08 PM MST: "Make a list for yourself of every change that occurred before the crash. Could it be that one of
the items we removed was responsible?" (The scale box thread is writing the full list; this is my part of it.)
- android-port order (code commits): build 7 3810095; then f79378e dialog fitter, slices 1-9 (Dec 21), 8c3bdc3 key -> build 8;
  e01c3ba no set-up screens + phone defaults, e1aeb7c Scribus->Scrimble translator, 4233044 icon/manifest/adjustResize,
  abf8c53 keyboard, f7b24a6 workspace only on phones, 160cf6e phone sizing filter, aafc50b 75 % scale (QT_SCALE_FACTOR)
  and removals (splash off, manual, web links, update check, colour set names) -> build 9; ef028ab splash -> build 10;
  "very crashy" first reported Dec 24 2:55 PM on build 10 or earlier; then 48964f5 icons, InDesign items 1-60, theme,
  24758b8, 9632f24 slider -> build 11 (File crash).
- Shared by android-port builds 9-11 and restart build 15, missing from builds 7 and 8:
  1. QT_SCALE_FACTOR=0.75 set before the app starts (ScrimbleUiScale::apply, aafc50b). Present even when the box is left
     at 75 %, so "I tried both" does not rule it out. Qt then draws every window, menus included, at a fractional scale.
  2. No first start wizard and no New Document dialog at start; a document made by newDocFromDefaults (e01c3ba).
  3. ScrimbleNameTranslator (e1aeb7c).
  4. Phone defaults: Fusion style, light palette, en_US, inches, US Letter (e01c3ba).
- Free test for 1 with build 15: pick 100 % in the box, close Scrimble fully, open it again (it starts at 100 %, no
  fractional scale), press OK, tap File. Build 15 saves the size (814ff2a part is in it).

### 12:09 PM - 12:10 PM: "a crash as soon as it's touched"

- Owner, 12:09 PM MST: "It has nothing to do with File. It's just a crash as soon as it's touched." So any first touch on the
  main window crashes build 15; touches on the scale box and the plugin warning (both shown before the main window) work.
- The restart branch has no touch code of its own in the main window: no QTouchEvent, gesture or tablet handlers in
  scribus/ (only the scale box turns its own touch events off). Qt turns the touch into a mouse press.
- Lead 1 in the dev log above (QT_SCALE_FACTOR 0.75) fits this: the scale box and warning are touched before the main
  window, but they are also at 0.75, so it would have to be something about the main window at a fractional scale. The
  scale box thread asked him for the 100 % test.
- Fresh research (Dec 26): Qt forum thread "Qt 6.9.1 Android screen scale factor issues" (QT_SCALE_FACTOR used on Samsung
  phones: layout problems, no crash reported); QTBUG-109025 "High DPI scaling breaks Mouse/Stylus on Android" (menus and
  combo boxes stop taking input with high DPI scaling; no crash reported). No report found of a crash on touch with a
  fractional QT_SCALE_FACTOR. Not settled.
- Lead 2: the document made at start without the New Document dialog (newDocFromDefaults), first touched as the first
  event on its view. Not checked on a phone.
- Owner, 12:10 PM MST: "We had no scaling at all when it started crashing." So the 75 % scale lead is out too (on android-port
  the scale came in build 9; he places the first crashes before it, so build 8 or earlier). Build 8 had no set-up removal
  either (that came in build 9), so the set-up removal is not the first cause. What build 8 and build 15 share is the plain
  Android port itself (docking without X11, start-up code, plugin loading). Looked at the docking changes for Android
  (DockFocusController, DockManager): nothing found that would crash on a first touch. A crash report from the phone is the
  next step; asked him whether to add it and build.
- Owner, 12:11 PM MST: "I already tried 100%" / "And other sizes. Rule out those." Scale fully ruled out (100 % and other
  sizes crash on touch too).

### 12:12 PM - 12:13 PM: batch 3 split into three switches and four test branches (not built)

- The scale box thread's finding (from android-port's notes): no crash was reported for build 8; the first crash reports
  came after builds 9-10, which brought the Dec 22 work. Its three pieces are batch 3 here: set-up screens removed with a
  page made at start, the Scribus -> Scrimble name translator, the full-screen phone splash. It asked the owner to test
  build 14 (scale box, no batch 3).
- To add batch 3 back one part at a time without rewriting code, scribus/ui/scrimblephone.h has three switches
  (1 = on, the normal value on android-restart, so android-restart behaves as before):
  SCRIMBLE_SKIP_SETUP_SCREENS (wizard, New Document dialog, page at start, phone defaults: ScrimblePhone::skipSetupScreens()),
  SCRIMBLE_NAME_TRANSLATOR (scribusapp.cpp installs the translator only when on),
  SCRIMBLE_PHONE_SPLASH (ScrimblePhone::phoneSplash(): banner splash, forced splash, pixmap swap skip).
  The old isPhone() lines are kept as comments. Header checked with g++ (desktop); the rest not compiled here.
- Test branches, each one commit on top of android-restart that changes only those three lines:
  restart-test-none (all off), restart-test-setup (only set-up removal), restart-test-name (only the name translator),
  restart-test-splash (only the splash). Each also has today's other pushes (plugin fix, one signing key, version and
  download names, launcher label, metal scale box).
- Note: with the set-up removal off, Scribus's New Document dialog opens at start, as in build 7 (too big, no Back cancel:
  the dialog fitter f79378e is not on this branch). At 75 % it may fit; not known.
- Not built. Which branch to build waits for the owner's build 14 result.
- Pushed: android-restart 016ee71 (switches, all on); restart-test-none e40b301, restart-test-setup c1c805c,
  restart-test-name 45e796d, restart-test-splash c95b642. GitHub keeps build caches per branch, so a first build on a test
  branch rebuilds the libraries (about 35 minutes) and makes its own signing key (uninstall between test builds).

### 12:14 PM - 12:15 PM: start-up screens restored on android-restart (not built)

- Owner, 12:14 PM MST: "Restore the startup screen."
- scribus/ui/scrimblephone.h: SCRIMBLE_SKIP_SETUP_SCREENS set to 0 on android-restart (the line with 1 kept as a comment).
  So on the phone: Scribus's first start wizard on a fresh install and the New Document dialog at start are back, and
  ScrimblePhone's phone defaults (US English, light theme, inches, US Letter) are no longer applied (they belong to the
  same switch). newDocFromDefaults() stays in the code, unused.
- Kept on: name translator, close-up splash, scale box (metal), red S icon, plugin fix, one signing key, version and
  download names, launcher label.
- android-restart is now the same as restart-test-name plus the splash (setup off, name on, splash on).
- Note: the New Document dialog may be bigger than the screen, as on Dec 21 (no dialog fitter on this branch); at 75 % it
  may fit. Not built.
- Owner, 12:15 PM MST: "Build it." Build 16 started by hand at 12:15 PM MST (workflow_dispatch on android-restart, Actions
  run 51995569931, at 66283fc). First build with one kept signing key (it makes the key; uninstall once more), version
  0.0.1-restart.4 (code 16), download scrimble-restart-build16-apk.

### 12:47 PM - 12:50 PM: build 16 passed; release restart.4 prepared

- Actions run 51995569931 (build 16) SUCCESS at 12:47 PM MST from 66283fc.
- APK: scrimble-restart-build16-arm64-debug.apk, artifact scrimble-restart-build16-apk (id 17931468641, 116,099,805 bytes
  zipped), expires 2027-01-09. Logs artifact 17932246525, apk.log artifact 17932265518.
- Release target branch release-restart.4 pushed at 66283fc. Release details: docs/releases/v0.0.1-restart.4.md.
- Not checked: the APK was not opened (artifact downloads are blocked from the session); not run on a phone.

### 1:23 PM - 1:25 PM: build 16 shows a white screen

- Owner, 1:23 PM MST (main chat, relayed): "White screen." (build 16, start-up screens back).
- Pattern: builds with Scribus's start-up screens (13, 16) stop on a white screen; build 15 (screens removed) reaches the
  main window and crashes on the first touch. Build 7 (Dec 21, same base code as 13) did show the New Document dialog.
- On a fresh install the first thing shown after the data copy, fonts, scale box (16 only) and splash (16 only) is
  Scribus's first start wizard (FirstStartWizard, scribuscore.cpp startGUI), then the New Document dialog. Read the wizard's
  pages (ui/fsw/): no external programs or waits found that would hang. Cause not found from the code.
- Not known: whether the scale box and splash showed before the white screen in build 16 (tells how far start-up got).
- Proposal (not started, asked the owner): a start-up log on the phone: each start-up step and every Qt/Scribus message
  written straight to a file in the app's own folder (as android-port 814ff2a made possible), plus the crash report
  (android-port 3c0378a); at the next start the log of the last run is shown with Copy. That covers both the white screen
  (shows the last step reached) and the touch crash (shows where it crashed).

### 3:08 PM - 3:11 PM: start-up log and crash report (batch 5), build 17

Asked (owner, 3:08 PM MST, main chat): "Yes" to "Should it add the log and crash report, then build?"
- New scribus/ui/scrimblecrashlog.h/.cpp, based on android-port's (3c0378a, 814ff2a), phones only:
  - install() (main_nix.cpp, right after Scribus's crash handler): keeps the last run's scrimble_log.txt (renamed
    scrimble_log.previous.txt) and starts a new one in the app's own files folder (ScrimbleUiScale::writableFolder()).
    Every line is written at once with write(), no buffer, so the file shows how far a run got even if it hangs (white
    screen) or is killed. Up to 4000 lines.
  - What goes in: start-up steps (STEP lines: data copy, FcInit, app.init, scale box, first start wizard, core services,
    every splash status message Scribus sets, main window built/shown/set up, New Document dialog, start-up finished),
    every Qt/Scribus message (qDebug/qWarning..., minus "OpenType support missing"), and every touch/press/release with
    position and the window class that got it (application event filter, window objects only).
  - Crash: SIGSEGV/SIGBUS/SIGFPE/SIGILL/SIGABRT write "=== CRASH ..." with the failing address, the program counter and
    caller (arm64 registers) and an unwound call list (library + offset + function where known), then Scribus's own crash
    handler runs as before.
  - showLastRun() (main_nix.cpp, after FcInit, before anything else is shown): if a last-run log exists, a full-screen box
    with the log, Copy and Close, large high-contrast text. It shows at every start while this diagnostic build is in use.
- scribus/CMakeLists_Sources.txt: the new file. scribus/CMakeLists.txt: version name 0.0.1-restart.5.
- Compile check: scrimblecrashlog.cpp compiles with no errors or warnings against Ubuntu's Qt 6.4.2 headers (desktop,
  syntax only; qt6-base-dev installed in this session for the check). main_nix.cpp and scribuscore.cpp not compiled here.
- Start-up screens stay on (as in build 16), name translator, splash, scale box, icon, plugin fix kept.
- How to use: install build 17 over build 16, open it until it stops (white screen or crash), close it, open it again:
  the box shows the last run's log; Copy, paste it into the chat.

### 3:33 PM - 3:36 PM: build 17 passed; release restart.5 prepared

- Actions run 52016218760 (build 17) SUCCESS at 3:33 PM MST from 9c0ff1e. scrimblecrashlog.cpp compiled for Android
  (step 652). Signing key restored from build 16's cache, so it installs over build 16.
- APK: scrimble-restart-build17-arm64-debug.apk, artifact scrimble-restart-build17-apk (id 17939721329, 116,104,309 bytes
  zipped), expires 2027-01-09. Logs artifact 17938329312, apk.log artifact 17939133182.
- Release target branch release-restart.5 pushed at 9c0ff1e. Release details: docs/releases/v0.0.1-restart.5.md.
- Not checked: the APK was not opened (artifact downloads are blocked from the session); not run on a phone.

### 3:40 PM - 3:40 PM: build 17 "Sticks on splash. Tap then white."

- Owner, 3:40 PM MST (main chat, relayed): "Sticks on splash. Tap then white." No log pasted yet.
- Order at start in build 17 (main_nix.cpp, scribuscore.cpp): log starts -> data copy (first start after an install only)
  -> FcInit -> last run's log box (only when a previous scrimble_log.txt exists) -> app.init -> scale box (if "Show this at
  start-up" is still ticked) -> phone splash -> core services (fonts and the rest, splash stays up) -> first start
  wizard (fresh profile only) -> main window -> New Document dialog.
- The first run of build 17 has no previous log (build 16 never wrote one), so no box: it shows from the second start on.
- "Tap then white": Qt's QSplashScreen hides itself when it is clicked or tapped (standard Qt behaviour), so a tap on the
  splash removes it and shows the empty window under it. The white is the app still busy (or stuck) in start-up behind the
  splash. So the white screen in builds 13 and 16 is likely the same: start-up never reaching the next window.
- The log of that run is on the phone: it is written line by line, so it shows the last step reached. To see it,
  Scrimble has to be closed fully (swiped away in Android's recent apps), since reopening a stuck app only brings it back,
  then opened again; the box comes up after the font set-up, before the splash.
- No code changed, no build.
- Owner, 3:40 PM MST (main chat, relayed), asked whether reopening showed the log box: "No. White screen."
- Why the box may not show:
  1. Reopening without closing first: Android brings back the same running (stuck) app, still white, and the box only
     comes up in a new start. A full stop (swipe away in recent apps, or Settings > Apps > Scrimble > Force stop) starts it fresh.
  2. In a fresh start the box comes after the data check and FcInit. The data copy is skipped when its stamp matches; the
     stamp is written only after a complete copy, so a run stopped during the copy starts the whole copy again next time
     (white until it ends). Build 17's first run reached the splash, so its copy finished; the next start should skip it.
  3. The log file itself: opened in install(), right after the app object, before anything else; each line is written with
     write() at once. So the file should hold everything up to where the run stopped. It is in the app's private folder,
     which he can't open without the app.
- Ways to see where it stops without the box (not done, offered): show the current start-up step as large text on the
  splash and stop a tap from hiding the splash (ScSplashScreen: no hide on press; status text drawn on the banner), so the
  phone screen itself says where it is stuck; or also copy the log into the phone's shared Downloads folder.

### 3:41 PM - 3:41 PM: start-up screens removed again (not built)

- Owner, 3:41 PM MST: "Remove startup screen again. No fix there."
- scribus/ui/scrimblephone.h: SCRIMBLE_SKIP_SETUP_SCREENS back to 1 (the 0 line kept as a comment). On the phone: no first
  start wizard, no New Document dialog at start, a US Letter page in inches made at start, phone defaults applied.
- Kept: scale box, start-up log and crash report, name translator, splash, icon, plugin fix, one signing key.
- Not built; waits for the owner.

## 2026-12-26 3:50 PM MST: build 17, white screen after Force stop

Owner: "The other me says its still a fucking white screen and a total failure as a project. Force stop just kills the white screen."

Code check (main_nix.cpp, scrimblecrashlog.cpp). Before the last-run log box can show, start-up must get through, in order:
1. Qt starting up on Android (ScribusQApp built, Android window made).
2. The data-file copy from the APK (ScPaths::instance(); first start after an install; restarts from the beginning if the app is killed mid-copy, since the done-stamp is written only at the end).
3. fontconfig FcInit() over Android's fonts.
4. A Qt window able to draw (the box is a Qt dialog).
The splash in build 17's first run means steps 1-3 finished at least once. The box also needs a log file from a previous fresh start (files/scrimble_log.txt in the app's private folder), and only a fresh process shows it.
Weak point: everything that shows the log depends on Qt itself working. The log file is in the app's private folder, which the owner can't open on the phone.
Offer (not done, waiting on the owner): a small plain Android screen, written in Java, that opens before Qt loads, shows the last log with Copy and Continue, then starts Qt. It doesn't depend on Qt, fonts or the data copy. Copying the log to the shared Download folder was considered; Android 11+ storage rules make direct writes there unreliable, so the Java screen is the better route.

## 2026-12-26 4:14 PM - 5:15 PM MST: crash investigation (notes only, no code change, no build)

Asked (owner, 4:14 PM MST): find the cause of the crashes. Model: Claude Sonnet.
State at the end: no build has been usable on the owner's phone (his words: "Its a dead project", "None of them do").
No fix. The findings below are leads, not proven causes.

### Two separate failures
1. Crash on tap after the main window shows (builds 11 and 15; build 11: tapping File).
2. White screen / stuck splash at start (build 17, and possibly 13 and 16).

### Lead for 1: Qt's Android deadlock protector (not proven)
- Qt 6.10.3 (used by these builds), qandroidplatformopenglwindow.cpp, eglSurface(): a new window that needs its
  surface calls qFatal if the protector is already held. The keyboard (QAndroidInputContext::runOnQtThread) and the
  accessibility bridge (androidjniaccessibility.cpp) hold it while the Android thread waits on Qt.
- Qt bugs QTBUG-140490 and QTBUG-144207 are listed as fixed in Qt 6.12.1, and the 6.12.1 eglSurface() has no such abort.
  Scrimble has not been built with 6.12.1; it may need code changes.
- The owner's phone has an accessibility service on (KillApps). The emulator runs did not show the crash.
- Does not explain a crash from tapping the blank page.
- Not tested: with KillApps off, build 17 never reached the main window, so no File tap was possible.

### Finding for 2: build 17 stops at "Initializing Plugins"
- Both logs below end at STEP status: Initializing Plugins, before the first "Plugin: loading" line.
- Taps on the splash were still delivered afterwards, so the main thread was running an event loop.
- Inference: ScSplashScreen::setStatus -> QSplashScreen::showMessage -> repaint() -> processEvents() does not return.
  Build 15 has the same splash and got past this point, so this is not proven.
- Same stop with the first start wizard (3:36 PM) and without it (4:40 PM, KillApps off).
- 4:40 PM run also shows EGL warnings while the scale box was up (no EGLSurface, eglSwapBuffers failed 300d).
- Proposed, not done: on phones stop the splash repainting for each status message and log each step around it.

### Phone log, build 17 run started 3:36 PM (pasted by the owner; touch lines shortened)
    15:36:11.598 Scrimble log, version 0.0.1-restart.5
    15:36:15.822 STEP data files: copy from the APK starts (first start after an install)
    15:36:15.822 STEP data files: ready
    15:36:16.456 STEP fontconfig: FcInit done
    15:36:16.473 STEP scale box: about to show
    15:36:18.808 STEP scale box: closed
    15:36:20.072 STEP status: Creating Font Cache
    15:36:22.247 STEP status: Font System Initialized
    15:36:22.391 STEP status: Reading Preferences
    15:36:22.408 STEP first start wizard: about to show
    15:36:34.469 STEP first start wizard: closed
    15:36:35.572 STEP core services start
    15:36:35.592 warning: QFont::setPointSize: Point size <= 0 (-1)
    15:36:35.660 STEP status: Initializing Plugins
    15:39:00     touch and release on ScSplashScreenClassWindow (last lines)

### Phone log, build 17 run started 4:40 PM, KillApps off
    16:40:27.414 Scrimble log, version 0.0.1-restart.5
    16:40:27.442 STEP fontconfig: FcInit done
    16:40:34.197 STEP last run's log closed
    16:40:34.258 STEP scale box: about to show
    16:40:36.317 warning: makeCurrent(): no EGLSurface, likely Surface destroyed by Android.
    16:40:36.320 warning: QRhiGles2: Failed to make context current. Expect bad things to happen.
    16:40:43.337 warning: QEGLPlatformContext: eglSwapBuffers failed: 300d
    16:40:43.906 STEP scale box: closed
    16:40:45.595 STEP status: Reading Preferences
    16:40:45.684 STEP core services start
    16:40:45.761 STEP status: Initializing Plugins
    16:40:57     touch and release on ScSplashScreenClassWindow (last lines)

### Older APKs the owner asked about (Actions artifacts)
- Build 15 (Scribus's own layout): run 51986870583, artifact 17927664655, expires 2027-01-09.
- Build 11 (InDesign-style): run 51733575976, artifact 17851440780, expires 2027-01-08. 4:47 PM: "Still doesnt work."

## 2026-12-31 3:01 AM - 3:16 AM MST: why Scrimble doesn't work; restart 6

Asked (owner, 3:01 AM MST): "Figure out what Scrimble doesn't work." Then "Yes" (3:12 AM) to: skip the splash text step,
push and build, so the touch crash gets logged.

### Read fresh
- No build since 17. Code head was 5017fb0 (start-up screens off, never built).

### White screen (build 17)
- ScribusCore::setSplashStatus() writes the log line before ScSplashScreen::setStatus(). PluginManager::initPlugs() does
  nothing that waits before its first "Plugin: loading" status. So in both phone logs showMessage("Initializing Plugins")
  never returned (Qt 6.10.3: showMessage -> repaint() -> QWidget::repaint() + processEvents()). Taps were still logged.
- The phone banner splash never draws the status text (drawContents returns after the banner), so the call did nothing
  useful on the phone. Why it does not return is not known. Build 13 (no phone splash) also went white: not explained.

### Crash on touch (builds 11, 15)
- Never captured: the only build with the crash report (17) stopped before the main window.
- Unproven suspect: Qt 6.10.3 QAndroidPlatformOpenGLWindow::eglSurface() aborts when the deadlock protector is held
  (the abort is gone in the 6.12.1 source). It does not explain a tap on the blank page.

### Change
- scribus/ui/splash.cpp: ScSplashScreen::setStatus() returns at once when the phone banner is set.
- scribus/CMakeLists.txt: version 0.0.1-restart.6.
- Not compiled or run here. This gets past the call where build 17 stayed; it does not prove the screen paints after it.
- 3:36 AM MST: build 18 passed (run 52946219491, artifact 18322963746, expires 2027-01-14). release-restart.6 at 56f36b2.
  APK not opened (artifact downloads are blocked from the session). Waiting on the owner's phone test and crash log.


## 2026-12-31 — approved Scrimble paper artwork (branding only)

George supplied and approved the new red S icon (512 × 512) and the abstract red-paper splash (1672 × 941) with “Your Partner in Design”. Replaced the exact source PNGs at `android/icon/scrimble-icon-512.png` and `resources/iconsets/1_7_0/images/scrimble_splash_closeup.png`; original files preserved byte-for-byte. Updated only Android launcher resource derivatives and the icon sizing script. The adaptive/round artwork retains the original paper texture and shadow with safe-zone edge extension; no redraw or replacement art. Existing splash keeps aspect ratio, and the banner's startup-status skip remains intact. All PNG dimensions and blob hashes checked. No C++/Qt, setup, scale, crash logging, signing or build workflow changes. Build 18 release tag remains unchanged; next Android test build still required.

SHA-256 icon: `319004729b5d5f82a8a796a128d9c908b76b879db73511723a26395682cfcf97`
SHA-256 splash: `a84668b2e4f630f2d12050802e460701773d5034b7cfa225f10aac0bb1011aa7`


## 2026-12-31 — remove portrait outer window margin

George supplied landscape and portrait screenshots: landscape acceptable; portrait application begins about 10% in from each side. The actual editor width is about 845/1058 pixels (80%), matching `PrefsManager::initDefaults`'s centered four-fifths screen width. This is the editor window margin, not the red page boundary or magenta document margins.

Android-only change in `ScribusMainWindow::setupMainWindow`: choose the current screen's available work area instead of the saved 80% desktop rectangle when physical screen geometry is portrait. Leave the existing move/resize/maximized path for landscape and all desktop builds, preserve restored toolbar/dock state and page scale, and handle later physical screen rotations with a queued `QScreen::geometryChanged` connection. No fullscreen/system bar changes, startup/splash status changes, font scaling changes, manual event processing or window flag changes. Already maximized/fullscreen windows stay managed by Qt. Brand assets and build 18 crash fix retained.

Verification: Qt 6.8.2 offscreen regression compiled and passed for portrait with system insets, landscape and narrow landscape available area, equal dimensions, invalid geometry and actual QWidget geometry. The exact production lambda and queued signal signature compiled in the harness. Full Android Qt 6.10 build and real phone rotation/touch check remain pending. Qt reference: https://doc.qt.io/qt-6/qscreen.html and https://doc.qt.io/qt-6/qwidget.html .


## 2026-12-31 6:42 PM MST: build 18 plus the new icon and splash only

Owner: "I want you to do a rollback to your 18 restart. Just add the new icon and splash. Nothing else." and
"The one you had rebuilt and reverse engineered." (= build 18, v0.0.1-restart.6, source 56f36b2f).

- Started from android-restart 3a2d5086 (the restart.8 rollback, build 21). Its app code was compared with 56f36b2:
  the only differences are the version name in scribus/CMakeLists.txt (0.0.1-restart.8), the signing-certificate checks
  and the android-restart push trigger in .github/workflows/android-port.yml, and docs/BUILD18_ROLLBACK.md.
  Those are kept, so the next build is signed with the same key and installs over the current app.
- Added from a26ae1f2 (made outside this session, before any restart.7 code): android/icon/scrimble-icon-512.png,
  android/icon/make_icons.py, the launcher resources under android/package-source/res, and
  resources/iconsets/1_7_0/images/scrimble_splash_closeup.png. No later commit changed these files.
- No C++/Qt code changed. The splash loads from the same path; build 18's skip of the splash status text is unchanged.
- Not built, not tested on a phone. No tag or release.

## 2026-12-31 7:02 PM MST: touch crash cause found and fixed (not built)

Owner: "Yes" to making the fix.

Cause, from the owner's phone log (version 0.0.1-restart.8, 6:36 PM): a tap on the menu bar opens a QMenu, the new window
needs an EGL surface, and Qt 6.10.3 stops the app in QAndroidPlatformOpenGLWindow::eglSurface():
"Failed to acquire deadlock protector for 'QAndroidPlatformOpenGLWindow::eglSurface()' while already locked by
'QtAndroidAccessibility::runInObjectContext()'." -> qFatal -> SIGABRT.
The trigger was GitSync's Android accessibility service. With it turned off, menus open (owner, on the phone).
Build 18's code has the same fault, so the added features of restart.7 are not the cause of this crash.

Fix (scribus/main_nix.cpp, Android only): set QT_ANDROID_DISABLE_ACCESSIBILITY=1 as the app library is loaded. That is
Qt's own switch (QtAccessibilityDelegate.java). Java reads it when the activity starts, before main(), so setting it in
main() would be too late.

- Cost: screen readers such as TalkBack cannot read Scrimble while this is set.
- Not covered: Qt 6.10.3's keyboard code takes the same lock (qandroidinputcontext.cpp).
- Later: Qt 6.12.1's eglSurface() no longer takes the lock or stops the app. Remove this switch after moving to it.
- Version name unchanged (0.0.1-restart.8). Not compiled, not built, not tested on a phone. No tag or release.

## 2026-12-31 8:50 PM MST: build 20's changes put back, with the crash fix (restart.9)

Owner: "Put back in all the changes we had before, but now with the crash fix." then "After they're all in, build it."

Method: every file was taken from build 20's source (231ed80d9, tag v0.0.1-restart.7) on top of android-restart 37081ad,
except scribus/main_nix.cpp (crash fix) and the two logs.

Restored:
- Portrait fit: the editor uses the whole screen work area in portrait.
- Studio workspace: themes, scrolling toolbox, context bar, dock rail.
- Default Pan tool, pinch zoom, double-tap fit.
- Panel visibility.
- InDesign menu remap, command map and the workspace documents.
- Bundled fonts (16 families, 71 faces), their install step and APK check in the workflow.
- The four tests under tests/.
- docs/releases/v0.0.1-restart.6.md and the log entries the rollback had removed.

Differences from build 20:
- scribus/main_nix.cpp: Qt accessibility off on Android (the crash fix, 37081ad).
- scribus/CMakeLists.txt: version name 0.0.1-restart.9 (version code = workflow run number, above build 21).
- docs/BUILD18_ROLLBACK.md (kept, with a note) and these logs.
Icon, splash, signing certificate checks and the start-up scale box are the same as in build 20 and build 21.

The rollback was made for a touch crash that was later traced to Qt 6.10.3 with an accessibility service on (entry of
7:02 PM). Build 18's code had the same fault, so restart.7's features were not its cause.

Checks: tests/scrimble_menu_layout_test.py passed (9 top-level menus, 293 action registrations, 23 rail actions).
The three C++ tests were not run: no Qt on the build session's machine. Not phone tested.

Known, not chased: in the emulator (run 7, branch emulator-results) build 20 aborted once while closing,
"pthread_mutex_lock called on a destroyed mutex" after main() returned. Build 18 did not log it. Cause unknown.

## 2026-12-31 9:10 PM MST: build 22 passed (restart.9)

Actions run 53084124525 from 468d5c95. Passed: original signing certificate check (key and final APK), compile, APK,
bundled font check. Artifact scrimble-restart-build22-apk (18379889037, 126,524,044 bytes, expires 2027-01-15 UTC).
release-restart.9 pushed at 468d5c95. Release notes docs/releases/v0.0.1-restart.9.md. Release not posted.
APK not opened (artifact downloads are blocked from the session). Not phone tested.
Phone check: with the GitSync accessibility service on, open the menus; then touch the page, Pan, pinch, double-tap.
