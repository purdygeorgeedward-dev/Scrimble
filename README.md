# Scrimble

<img src="android/editor/assets/scrimble.svg" alt="Scrimble" width="72" height="72" align="right">

**An independent attempt to bring an InDesign-style page layout workflow to Android.**

Scrimble is a touch-first desktop publishing app for creating multi-page layouts on a phone or tablet. It works offline and keeps an editable copy of each document on the device.

[Build and install](android/README.md#build-an-apk) · [Release notes](CHANGELOG.md) · [Report an issue](https://github.com/purdygeorgeedward-dev/Scrimble/issues)

## Unofficial project

Scrimble is experimental and is not affiliated with, endorsed by, or supported by Adobe or the Scribus project. Adobe and InDesign are trademarks of Adobe.

Scrimble is provided as is, without warranty.

## What you can do

- Create and reorder pages, then arrange text, image, and rectangle frames by touch.
- Change frame geometry, typography, image fitting, and stacking order with the **Properties** and **Layers** panels.
- Work on the canvas with a top menu bar, a left toolbox, movable panels on the right, and an optional bottom status bar.
- Use **Export PDF** and choose **Save as PDF** in Android's print dialog.

## Install or build

Scrimble requires Android 8.0 or newer with an up-to-date Android System WebView. The Android guide covers building and installing a debug APK and running the editor in a browser. [Android guide](android/README.md)

The current editor uses a fixed portrait page and Scrimble's own local document format. InDesign documents (`.indd` and `.idml`), Scribus documents (`.sla`), and linked text frames are unsupported. The Android print service controls paper size and margins.

## Scribus source and credits

This repository began as a fork of Scribus and retains the upstream desktop source. The Android app has its own editor under `android/`. The original Scribus README contains the upstream project links and contribution guidance. [Original Scribus README](https://github.com/purdygeorgeedward-dev/Scrimble/blob/bd7909c7f8685780da77487607352851d710c4b4/README.md)

See [COPYING](COPYING) for the Scribus license and notices and [AUTHORS](AUTHORS) for upstream credits. Photo attribution for the Fieldnotes sample is in the [Android guide](android/README.md).
