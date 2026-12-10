# Scrimble

<img src="android/editor/assets/scrimble.svg" alt="Scrimble" width="72" height="72" align="right">

**Open-source desktop publishing for Android.**

Scrimble is a touch-first desktop publishing app for creating multi-page layouts on a phone or tablet. It works offline and keeps an editable copy of each document on the device.

[Build and install](android/README.md#build-an-apk) · [Release notes](CHANGELOG.md) · [Report an issue](https://github.com/purdygeorgeedward-dev/Scrimble/issues)

## Unofficial project

Scrimble is an independent, experimental project. It has no affiliation with or endorsement from any other software vendor or project.

Scrimble is provided as is, without warranty.

## What you can do

- Create and reorder pages, then arrange text, image, and rectangle frames by touch.
- View pages individually or in facing spreads. On wider screens, Pages and Properties can stay open on opposite sides of the canvas.
- Change frame geometry, typography, image fitting, and stacking order with the **Properties** and **Layers** panels.
- Work on the canvas with File, Edit, Layout, Type, Object, Table, View, Window, and Help menus. On narrow screens, swipe the menu bar to reach more menus.
- Use rulers, margin and column guides, a left toolbox, and movable panels on the right. The bottom status bar is optional.
- Add editable tables, insert or remove rows and columns, and convert tab-separated text to and from a table.
- Use **Export PDF** and choose **Save as PDF** in Android's print dialog.

## Install or build

Scrimble requires Android 8.0 or newer with an up-to-date Android System WebView. The Android guide covers building and installing a debug APK and running the editor in a browser. [Android guide](android/README.md)

The editor uses fixed portrait pages and opens layouts from Scrimble’s local document library. Linked text frames are unsupported. The Android print service controls paper size and margins.

## Source and credits

The Android editor lives under `android/`. The repository also retains the original desktop source and its license notices.

[License notices](COPYING) · [Upstream contributors](AUTHORS) · [Fieldnotes photo credit](android/README.md)
