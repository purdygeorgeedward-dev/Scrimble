# Developer log: Scrimble (branch android-port)

Detailed, dated record of the work: what was asked, what was found, what was decided and why, what changed, what was
checked and not checked, and what is open. Add to it with every piece of work (owner, Dec 24, 2026: "Keep detailed
thorough notes in the dev log."). Newest day at the bottom.

- DEVELOPER_HANDOFF.md: where the project stands and how it is put together.
- PUSH_LOG.md: one entry per push.
- Before Dec 24, 2026, the record is in those two files.

## 2026-12-24

Times are Mountain Time (El Paso). Owner's words are in quotes.

### 6:34 AM - 7:00 AM: banner splash, version 0.1.0-alpha.3, build 10

Asked: two banners sent, then "Splash" and "Closeup". At 6:35 AM: "Can you build and update the release?"

Found before changing anything:
- The start-up splash had been switched off on phones on Dec 23 (scribusapp.cpp, parseCommandLine), because Scribus's
  splash area (490 x 454) was wider than the screen.
- Only v0.1.0-alpha.1 was released. v0.1.0-alpha.2 (build 9) was never posted.

Decisions:
- The close-up banner (1672 x 941) is the splash. The full-spiral banner is not used.
- His art is used byte for byte (SHA-256 48e2cc98dff960a0e5bc85a6d918041cfcef700bf52c9b4c7d85b19bc2ddfbaa).
- The banner is landscape and the phone is normally upright, so it is shown whole on black (bars above and below),
  with no status or version text over it. Not cropped, not rotated.
- Version raised to 0.1.0-alpha.3 so two different APKs are not both called alpha.2.

Changes (commit ef028ab, 6:37 AM):
- resources/iconsets/1_7_0/images/scrimble_splash_closeup.png (new).
- scribus/scribuscore.cpp/.h: initPhoneSplash(). Black maximized splash window; waits up to 2 s for Android to expose
  it so it is painted before start-up work holds the thread. The theme-change pixmap swap is skipped on phones.
- scribus/ui/splash.cpp/.h: setBanner(); drawContents draws the whole picture fitted.
- scribus/scribusapp.cpp: phones show the splash again and ignore a leftover .neversplash file. Old lines commented out.
- scribus/CMakeLists.txt, .github/workflows/android-port.yml (APK file name), README.md, handoff, push log.

Build 10:
- Actions run 51596334772, started 6:37 AM, SUCCESS at 6:59 AM. Not compiled before the push; it compiled first time.
- APK scrimble-0.1.0-alpha.3-arm64-debug.apk, 137,793,857 bytes. Artifact scrimble-android-apk (id 17772708599),
  65 MB zip, kept until Jan 7, 2027.
- The cached debug key was restored, so it should install over build 9. Not checked on a phone.
- Release target branch release-0.1.0-alpha.3 pushed at ef028ab.

Release: NOT posted. Creating a release from Claude's session returned HTTP 403 ("Creating, editing, or deleting
releases is not permitted for this session type."). The owner was given the tag (v0.1.0-alpha.3), target, title and
notes to post.

Not checked: the APK was not opened (artifact downloads are blocked from Claude's session); nothing run on a phone.

### 12:40 PM: APK did not download

Owner: "APK did not download." (He also asked for other names for Scrimble; that is being answered outside this work.)

Checked: the artifact is still there and not expired. The cause on the phone is not known.
- GitHub gives workflow artifacts only to a signed-in browser, and as a zip:
  https://docs.github.com/en/actions/managing-workflow-runs/downloading-workflow-artifacts
- Suggested: open the run page in Chrome, signed in, and tap scrimble-android-apk under Artifacts:
  https://github.com/purdygeorgeedward-dev/Scrimble/actions/runs/51596334772
- Offered, needs his OK and a new build: actions/upload-artifact@v7 with "archive: false" gives a plain .apk with no
  zip (https://blog.github.com/changelog/2026-02-26-github-actions-now-supports-uploading-and-downloading-non-zipped-artifacts/).
  A sign-in would still be needed. The workflow has not been changed.

State: waiting for him to say what the download shows.

### 12:48 PM - 2:38 PM: icons, InDesign list, Adobe theme (separate work, summarized from the handoff and push log)

- 12:48 PM, 48964f5: Krimble's silhouette icons and his UNDO lettering. "I like the icons, but I prefer my UNDO icon." /
  "Put in all the icons." Handoff "Dec 24: Krimble icons".
- InDesign interface study written: https://claude.ai/artifact/VdF2iegiUsnc99nC8GCg6q. "I want an InDesign user to open
  this app and recognize it right away."
- 2:01 PM, 600cc20: list items 1-10 (first screen). "Go down your list and implement ten items at a time and report
  after each ten." Handoff "batch 1".
- 2:38 PM, e5eead2: items 11-20 (Control panel, Properties view) and the Adobe-style theme. "Change theme to match
  Adobe." Also fixed a crash when placing one picture with nothing selected. Handoff "batch 2", which also lists what
  was tried, what was not, and problems seen but not fixed.
- None of these three commits is in build 10, built for Android, or seen on a phone.

### 2:41 PM and 2:51 PM: standing asks

- "When it's done you will have to write a help file and a manual with tutorials." Due once Scrimble is done; not started.
- "Keep detailed thorough notes in the dev log." This file was started for that.
