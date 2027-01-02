<div align="center">

  <img src="https://github.com/purdygeorgeedward-dev/Scrimble/blob/master/docs/branding/splash.png" alt="Scrimble, Your Partner in Design" width="100%"></div>

# Scrimble

**Open-source desktop publishing, reimagined for Android.**

Scrimble is an Android page-layout application from Purdy Design. It brings a professional publishing engine to phones and tablets, with a workspace designed around touch, typography, document structure, and the printed page.

Scrimble's goal is to make serious layout work possible on a mobile device: books, magazines, newsletters, brochures, portfolios, game manuals, and other multi-page publications. Rather than replacing desktop-publishing tools with a simplified template editor, the project adapts a fully featured open-source publishing engine to a smaller screen.

## Publishing capabilities

Scrimble is built on the Scribus layout engine. Its inherited foundation includes:

- **Page layout:** multi-page documents, master pages, margins, guides, and precise placement of text and images.
- **Typography:** linked text frames, paragraph and character styles, OpenType features, hyphenation, and bidirectional text.
- **Editorial tools:** sections, tables, footnotes and endnotes, cross-references, tables of contents, and indexes.
- **Production tools:** color management, preflight, document packaging, PDF export including PDF/X workflows, and IDML import.

These capabilities exist in the upstream engine. Their complete operation on Android, particularly file access, font handling, and PDF export, is still being validated.

## A workspace built for touch

The Android port is being redesigned around a compact, InDesign-inspired workspace:

- File, Edit, Layout, Type, Object, Table, View, Window, and Help menus.
- Context-sensitive controls for position, dimensions, rotation, font and text formatting.
- A two-column toolbox for selection, text and image frames, shapes, drawing, linking, and zoom.
- Page, layer, link, swatch, style, properties, and preflight panels that adapt to screen orientation.
- Page rulers, margin guides, text-frame threading indicators, pinch zoom, long-press context menus, and phone-sized controls.

The first implementation of this workspace has built successfully in CI, but it is not yet a usable or fully tested mobile publishing environment. The next startup changes are designed to open directly to a US Letter document with US English, inches, and a light interface, without requiring a setup wizard.

## Current status

**Early alpha. Not production-ready.**

- [Scrimble 0.1.0-alpha.1](https://github.com/purdygeorgeedward-dev/Scrimble/releases/tag/v0.1.0-alpha.1) is the first published testing release. It contains the native publishing engine with the original desktop-style interface.
- [Android build run 8](https://github.com/purdygeorgeedward-dev/Scrimble/actions/runs/50913047145) successfully compiled and packaged the newer touch-workspace implementation. Phone testing exposed usability issues; this build is a development milestone rather than a stable release.
- Current development prioritizes a usable first launch, responsive dialogs, appropriate touch targets, consistent branding, and a practical editing workflow.

The Android builds currently target ARM64 devices running Android 9 (API 28) or newer. Debug builds are for testing only. The first published APK may still show the temporary launcher name `scribus_app`. Save/reopen, font handling, and print-quality PDF output need full device verification before Scrimble can be recommended for production work.

[Download releases](https://github.com/purdygeorgeedward-dev/Scrimble/releases)

## Development

The active Android implementation lives on the [`android-port` branch](https://github.com/purdygeorgeedward-dev/Scrimble/tree/android-port). The default branch retains the upstream engine baseline; it is not the Android build branch.

The native port uses Qt for Android, C++, Android NDK r27, and a pinned vcpkg dependency set. Development builds are available through GitHub Actions.

- [Android build workflow](https://github.com/purdygeorgeedward-dev/Scrimble/blob/android-port/.github/workflows/android-port.yml)
- [Developer handoff](https://github.com/purdygeorgeedward-dev/Scrimble/blob/android-port/docs/DEVELOPER_HANDOFF.md)
- [Development log](https://github.com/purdygeorgeedward-dev/Scrimble/blob/android-port/docs/PUSH_LOG.md)
- [Report an issue](https://github.com/purdygeorgeedward-dev/Scrimble/issues)

## Credits and license

Scrimble is developed by **George Edward Purdy / Purdy Design**, based on the open-source [Scribus](https://www.scribus.net/) desktop-publishing project. The Scribus engine is copyright 2001–2026 Franz Schmid and the members of the Scribus Team. The original contributors and copyright notices are retained.

Scrimble is an independent modified version of Scribus, not an official Scribus release or an Adobe product. The project carries forward the GNU General Public License, version 2 or (at your option) any later version. Individual components may use other compatible licenses; see [COPYING](COPYING) and [AUTHORS](AUTHORS) for details. The original upstream README is [preserved on the Android branch](https://github.com/purdygeorgeedward-dev/Scrimble/blob/android-port/docs/README_UPSTREAM.md).
