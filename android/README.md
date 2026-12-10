# Scrimble for Android

Scrimble is a touch-first page-layout editor. It runs offline in an Android activity with a bundled WebView editor. The browser build uses the same editor.

- Open the document library or create a blank document from File. Changes save on the device. Use **Save As** to work in a new copy, or **Save a Copy** to keep editing the current document.
- Use the Selection Tool to move a frame or drag its corner handle to resize. Use the Type Tool to edit a Text Frame.
- Select a frame to edit its position and size in the controls above the document. On wider screens, text frames also have font family, size, and alignment controls there. The rulers measure from the top-left corner of the active page. Use **View → Hide Rulers** to tuck them away.
- Use the left Toolbox to add a Text Frame, Place Image, or add a rectangle. Android opens the system image picker for Place Image.
- On wider screens, the Pages navigator opens on the left and Properties docks on the right. Use **Window** or the right rail to switch panels. On phones, panels start closed and open over the canvas.
- Use **Layout → Facing Pages** to see two pages together. Tap the other page to edit it. **View** can fit the active page or the whole spread.
- Use **View → Hide Status Bar** to give the canvas more room. Use View for zoom and Layout for page navigation while the status bar is hidden.
- Use **Type → Story Editor** to edit a text frame, **Edit → Find/Change** to search the document, and **Table → Edit Cells** to enter or update a table. Table conversion uses tabs for columns and line breaks for rows.
- Swipe the menu bar on narrow screens to reach the remaining menus. See **Help → Keyboard Shortcuts** for keyboard commands.
- Export PDF opens Android's print flow. Choose **Save as PDF** in the printer list.

See the [project README](../README.md) for project status and document compatibility. The [release notes](../CHANGELOG.md) cover each Android build.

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
