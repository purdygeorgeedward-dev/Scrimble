# Scrimble for Android

Scrimble is a touch-first page-layout editor. It runs offline in an Android activity with a bundled WebView editor. The browser build uses the same editor.

- Tap the Scrimble mark to open the document library or create a blank document. Changes save on the device.
- Use the Selection Tool to move a frame or drag its corner handle to resize. Use the Type Tool to edit a Text Frame.
- Use the Toolbox to add a Text Frame, Place Image, or draw a rectangle. On phones it docks at the bottom. Android opens the system image picker for Place Image.
- Use Pages to add, reorder, and delete pages. Use Layers to select overlapping frames and change their stacking order. Use Properties for typography, fills, image fitting, and exact geometry.
- Export PDF opens Android's print flow. Choose **Save as PDF** in the printer list.

This first Android version uses Scrimble's local document format and a fixed portrait page. It does not import InDesign or Scribus documents, or support linked text frames. The Android print service controls paper size and margins.

## Build an APK

Install a JDK (17 or newer), Android SDK Platform 35, Android Build Tools 35.0.0, and the `zip` utility. Point `ANDROID_SDK_ROOT` at the SDK.

```sh
./build-apk.sh
adb install build/scrimble-debug.apk
```

The build creates a debug signing key in the ignored `build/` directory. Reuse that key to update an installed debug build. The app targets Android 15 and requires Android 8.0 or newer with an up-to-date Android System WebView.

For a browser preview, serve the `editor/` directory over HTTP.

```sh
python3 -m http.server 3000 --directory editor
```

The Fieldnotes sample uses [a photograph from Unsplash](https://images.unsplash.com/photo-1519681393784-d120267933ba) under the [Unsplash License](https://unsplash.com/license).
