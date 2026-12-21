# Push log

Dated record of every push for the Scribus Android port. Times are Mountain Time (El Paso).

## 2026-12-11

- 12:36 PM MST, master, 9f83620: deleted android/ (WebView editor), CHANGELOG.md and the README rewrite added Dec 9, 2026. Owner: "Whatever Chatty did is shit and should be deleted." Master's tree now matches official Scribus at bd7909c7f. Normal commit, no history rewrite.
- 12:37 PM MST: deleting branches android-layout-studio and publishing-workspace was refused from this session (git push --delete and the GitHub API both refused). Their commits are already in master's history. They need deleting on GitHub by the owner.
- android-port branch created from master 9f83620. This log and docs/DEVELOPER_HANDOFF.md live here.
- 12:40 PM MST, android-port: first Android build setup. Workflow .github/workflows/android-port.yml (Qt 6.10 Android, NDK 27.2, vcpkg arm64-android), android/vcpkg-packages.txt, Scripter/CUPS/translations skipped on Android, main program made with qt_add_executable on Android. Starts build run 1.
- 1:06 PM MST, android-port: run 1 built all vcpkg libraries but configure failed: plugins can't link to the main program, because on Android qt_add_executable makes a MODULE library. Fix: Scribus core is now a SHARED library (same name, plugins link to it) and main.cpp alone is the app library scribus_app. Also: Qt-Advanced-Docking-System skips its X11/xcb code on Android; printBacktrace off on Android (needs API 33). Also pushed the start-up code: data files unpacked from APK assets on first run, fontconfig pointed at /system/fonts, plugins loaded from the app's native library folder by a build-time name list, relocatable paths. Starts build run 2.
- 1:20 PM MST, android-port: run 2 configure failed only on Qt's handling of $<TARGET_FILE:...> in QT_ANDROID_EXTRA_LIBS. Set Qt policy QTP0002 to NEW so generator expressions are allowed there. Starts build run 3.
- 1:33 PM MST, android-port: run 3 stopped before building: GitHub runner's Microsoft package source refused (403) during apt-get update. Workflow now removes that source and retries apt-get update. Starts build run 4.
- 1:34 PM MST, android-port: run 4 configured and compiled 740 of 1057 build steps; one error: scfonts.cpp includes X11 headers on Linux, and Android counts as Linux. Fixed. The rest of the build (plugins, app) waited on that file.
- Same push: InDesign-style layout, first part. New Control bar under the menu bar (X, Y, W, H, angle; font, size and alignment for text frames). Default workspace with Properties and Content open on the right and the other panels collapsed to an icon strip on the right edge (all panels in the strip on Android). Android keeps the menu bar in the window and shows only the Tools bar by default. Starts build run 5.

## 2026-12-12

- Dec 11, 1:47 PM MST: owner put the port on hold. No pushes after b2cf379 until Dec 12.
- 5:12 AM MST, android-port: owner: "Complete it", then "When you get to the InDesign style layout, stop." Run 5 (Dec 11) compiled everything and failed only at linking libscribus.so: ScCore, ScQApp and emergencyActivated are defined in main_nix.cpp, which is now in the app library; three CFloatingDockContainer functions had no Android version. Fixes: on Android those globals are defined in scribuscore.cpp; Android versions of the three docking functions added. The InDesign-style work from Dec 11 is switched off (Control bar not compiled, Scribus's own panel layout and tool bars back), commented out, not deleted. On Android all panels start closed because the phone screen is too narrow for them beside the page. Starts build run 6.
- 5:14 AM MST, android-port (docs only, starts no build): owner paused the port again ("Find a stopping point. There are more important projects first."). Stopping point: 1c5c65b, tree clean. Build run 6 (48972802441) was started by the 5:12 AM push and is left to finish; its result is unread. Resume point: read run 6's log (artifact scribus-android-logs); if it links, check that the APK step works, then test on a phone. Stage 1 only (Scribus's own UI); the InDesign-style layout stays off until the owner says.

## 2026-12-21

- 1:00 PM MST, android-port (docs only, [skip ci], starts no build): docs/DEVELOPER_HANDOFF.md gets "Status as of 2026-12-21": build run 6 (48972802441) result read: 1,056 of 1,057 steps built and linked; only the APK step failed (build/android-package-source did not exist yet when the apk target ran). Fix described, not made. Links the Scribus vs InDesign gap analysis and the mockup location. No code changes.
