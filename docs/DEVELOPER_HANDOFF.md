# Developer handoff: Scribus Android port (branch android-port)

Last updated: 2026-12-11, 12:55 PM MST.

## Goal
Real Scribus running on Android phones, then an InDesign-style layout: menu bar, toolbox, docked/floating panels,
modeled on InDesign and on the Krimble app's UI. Owner's words (Dec 11, 2026): "Try to convert Scribus so that it uses
the same kind of UI as InDesign." "Scrap whatever needs to go and do that."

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

## State
- 2026-12-11: first build workflow pushed. Not yet known whether it configures or compiles.

## Next
1. Fix build errors until an APK builds.
2. Package resources (icons, profiles, dicts, swatches, templates) and plugins in the APK; make it start and open a document.
3. InDesign-style layout.

## Not doable from this session
- Deleting branches on GitHub (refused). android-layout-studio and publishing-workspace still exist.
