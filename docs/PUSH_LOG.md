# Push log

Dated record of every push for the Scribus Android port. Times are Mountain Time (El Paso).

## 2026-12-11

- 12:36 PM MST, master, 9f83620: deleted android/ (WebView editor), CHANGELOG.md and the README rewrite added Dec 9, 2026. Owner: "Whatever Chatty did is shit and should be deleted." Master's tree now matches official Scribus at bd7909c7f. Normal commit, no history rewrite.
- 12:37 PM MST: deleting branches android-layout-studio and publishing-workspace was refused from this session (git push --delete and the GitHub API both refused). Their commits are already in master's history. They need deleting on GitHub by the owner.
- android-port branch created from master 9f83620. This log and docs/DEVELOPER_HANDOFF.md live here.
- 12:40 PM MST, android-port: first Android build setup. Workflow .github/workflows/android-port.yml (Qt 6.10 Android, NDK 27.2, vcpkg arm64-android), android/vcpkg-packages.txt, Scripter/CUPS/translations skipped on Android, main program made with qt_add_executable on Android. Starts build run 1.
