# Scrimble restart 1 (build 13)

- Tag (owner posts it): v0.0.1-restart.1
- Target: branch release-restart.1 at 9a0d91e (code identical to 3810095, the plain Scribus Android port of build 7)
- Title: Scrimble restart 1: plain Scribus Android port
- Build: Actions run 51964905199 (build 13), started 8:00 AM MST, passed 8:33 AM MST, Dec 26, 2026
- APK: scrimble-arm64-debug-run13.apk in artifact scribus-android-apk (id 17919169077), about 114 MB zipped, debug-signed, arm64, expires 2027-01-09

Notes:
Restart of Scrimble from the first revision that made an APK. This is plain Scribus on Android with no Scrimble interface
changes. It is a baseline to check whether the app starts and runs on the phone without crashing. Known from build 7
(same code): Scribus's New Document dialog is bigger than the screen and blocks the rest. Uninstall Scrimble before
installing it. Later changes come back in small batches, one build and one phone test each.
