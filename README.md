# Scrimble

Scrimble is a page-layout app for Android phones, built from [Scribus](https://www.scribus.net), the open-source
desktop publishing program. The goal is a professional layout app in the spirit of Adobe InDesign that runs on a phone:
linked text frames, styles, master pages and print-ready PDF, with a touch-friendly InDesign-style workspace.

By George Edward Purdy. Built on the work of the Scribus Team (see [Credits and license](#credits-and-license)).

## Status: alpha

- **First APK:** build run 7, December 21, 2026 (`scrimble-arm64-debug-run7.apk`, about 187 MB, arm64, debug-signed).
- **What's inside:** Scribus 1.7.5 trunk (official Scribus at bd7909c7f, December 8, 2026) with every plugin except the
  Python Scripter, running Scribus's own interface.
- **InDesign-style workspace:** on by default on Android (Window > InDesign-Style Workspace switches it, from the next start): menu bar File, Edit, Layout, Type, Object, Table, View, Window, Help; Control bar; two-column toolbox; panel strip on the right edge; status bar with live preflight; touch gestures and phone-sized controls everywhere. Not yet built or tested on a phone.
- **App name and package:** still Qt's defaults (`scribus_app`, `org.qtproject.example.scribus_app`).
- **Releases:** none yet. APKs come from the build workflow (see below).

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

1. Test the first APK on a phone and fix what it shows.
2. Turn on the InDesign-style touch workspace.
3. Touch editing of text on the page.
4. Features InDesign has and Scribus lacks: GREP and nested styles, object styles, book files, conditional text,
   footnotes across columns, variable fonts, and later liquid layout and EPUB export.

## Getting the APK

1. On GitHub, open **Actions** > **Scribus Android port**.
2. Open the newest successful run.
3. Download the artifact **scribus-android-apk** (a zip holding `scrimble-arm64-debug-run<N>.apk`).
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
