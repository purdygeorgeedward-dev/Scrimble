# Scrimble

Scrimble is a page-layout app for Android phones, built from [Scribus](https://www.scribus.net), the open-source
desktop publishing program. The goal is a professional layout app in the spirit of Adobe InDesign that runs on a phone:
linked text frames, styles, master pages and print-ready PDF, with a touch-friendly InDesign-style workspace.

By George Edward Purdy. Built on the work of the Scribus Team (see [Credits and license](#credits-and-license)).

## Status: alpha

- **Version:** 0.1.0-alpha.5 (December 25, 2026), arm64, debug-signed. [Release notes](docs/releases/v0.1.0-alpha.5.md).
- **0.1.0-alpha.4:** sixty items toward InDesign: toolbox, panels, Control panel, shortcuts, New Document, style
  options, Gap and Direct Selection tools and more. Release notes: [docs/releases](docs/releases/v0.1.0-alpha.4.md).
- **December 24, 2026:** a splash screen with Scrimble's banner, shown whole on black while the app loads.
- **What's inside:** Scribus 1.7.5 trunk (official Scribus at bd7909c7f, December 8, 2026) with every plugin except the
  Python Scripter.
- **December 23, 2026:**
  - **Scaled down:** the whole interface is drawn at 75 % on phones; Interface size (60 to 100 %) is in the toolbox's
    settings button and takes effect the next time the app opens.
  - **Fits the screen:** no start-up splash; the main window, status bar, dialogs and other windows stay inside the screen.
  - **Toolbox:** InDesign-style icons drawn for Scrimble, 1 to 4 columns, a choice of icon sizes, slides with a finger.
  - **Scribus leftovers:** the Scribus manual, web links and update checker are out of the phone app; colour sets and
    PDF metadata say Scrimble. Credits and the licence stay in Help > About Scrimble.
- **December 22, 2026:**
  - **No setup screens:** opens straight to a new US Letter page; US English, inches, light theme.
  - **Name:** Scrimble everywhere in the interface (credits, licence and the .sla format names still say Scribus);
    launcher name Scrimble, new splash screen.
  - **Icon:** red serif S on a black and white vertical split (launcher, round and adaptive icons).
  - **Keyboard and touch:** the on-screen keyboard opens when a text frame is edited and the window shrinks to keep the
    text above it; number fields get the number keyboard; double tap starts typing in a frame; Back ends editing.
  - **InDesign-style workspace:** the only layout on phones: menu bar File, Edit, Layout, Type, Object, Table, View,
    Window, Help; Control bar; toolbox; panel strip; status bar with live preflight; tap a text frame's
    out port to thread it into another frame.
  - **Phone sizing:** touch-sized controls, list rows and tabs everywhere; lists and scroll areas scroll with a finger;
    big dialogs open full screen.
- **App package:** still Qt's default (`org.qtproject.example.scribus_app`).
- **Releases:** on the repository's Releases page; every build also leaves its APK on the workflow run (see below).

### First phone test covers

1. The app opens. The first start copies about 83 MB of Scribus data files into the app's storage, so it can take a while.
2. The font list shows the phone's fonts (`/system/fonts`).
3. File > New makes a page.
4. A document saves as `.sla` and opens again.
5. PDF export.

### Dropped on Android, for now

| Feature | Why |
|:--|:--|
| Scripter (Python) | No Python on Android |
| CUPS printing | Not on Android |
| Translations | English only until Qt's translation tools are in the build |
| 3D (OpenSceneGraph), PoDoFo, GraphicsMagick | Switched off in the build |

### What Scribus already brings

Linked text frames, paragraph, character, table and cell styles, master pages, sections, footnotes and endnotes,
cross-references, style-based table of contents and index, hyphenation, OpenType features, colour management,
PDF/X-1a, X-3 and X-4 export, a preflight checker, Collect for Output, and IDML import.

## Plan

1. Build and test the December 22 changes on a phone and fix what it shows.
2. Finish the InDesign-style touch workspace screen by screen.
3. Touch editing of text on the page.
4. Features InDesign has and Scribus lacks: GREP and nested styles, object styles, book files, conditional text,
   footnotes across columns, variable fonts, and later liquid layout and EPUB export.

## Getting the APK

1. On GitHub, open **Actions** > **Scrimble Android port**.
2. Open the newest successful run.
3. Download the artifact **scrimble-android-apk** (a zip holding the APK).
4. Unzip it and install the APK on an arm64 Android phone (Android 9 or newer).

Builds are signed with a debug key that the workflow keeps in its cache. If GitHub drops that cache (after 7 days
unused), the next build has a new key, and the old app has to be uninstalled before the new one installs.

## Building

All Android work is on the **android-port** branch. **master** is official Scribus trunk.

The build runs on GitHub Actions: [`.github/workflows/android-port.yml`](.github/workflows/android-port.yml).
It starts on every push to android-port (pushes that change only `docs/`, or carry `[skip ci]`, don't build), or by hand
from the Actions tab. A full build takes about 26 minutes with warm caches.

- Qt 6.10 for Android, Android NDK 27.2.12479018, minimum API 28
- Libraries from vcpkg (pinned), triplet arm64-android, static: [`android/vcpkg-packages.txt`](android/vcpkg-packages.txt)
- Every Android change in the Scribus code is marked `ANDROID PORT 2026-12-11` and keeps the desktop build unchanged

How the port fits together (shared libscribus, plugin loading, first-run data unpacking, fonts) is written up in
[`docs/DEVELOPER_HANDOFF.md`](docs/DEVELOPER_HANDOFF.md). Every push is logged in [`docs/PUSH_LOG.md`](docs/PUSH_LOG.md).

To build desktop Scribus from this tree, see Scribus's own [`BUILDING`](BUILDING) and
[`docs/README_UPSTREAM.md`](docs/README_UPSTREAM.md).

## Credits and license

Scrimble is a modified version of **Scribus**, Copyright 2001–2026 Franz Schmid and the members of the Scribus Team.
Scribus: https://www.scribus.net

This program is Free Software; you can redistribute it and/or modify it under the terms of the GNU General Public
License (GPL) as published by the Free Software Foundation; either version 2 of the License, or (at your option) any
later version. It is distributed WITHOUT ANY WARRANTY. See [`COPYING`](COPYING) for the full notice, including parts
of the code under other licenses, and [`AUTHORS`](AUTHORS) for Scribus's contributors.

Scrimble is not made or endorsed by the Scribus Team. Scribus's original README is kept at
[`docs/README_UPSTREAM.md`](docs/README_UPSTREAM.md).
