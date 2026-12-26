/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblephone.h - phone start-up defaults (RESTART 2026-12-26)

    Owner, Dec 26, 2026: "Next time remove all startup setup prompts and change
    all mentions of Scribus to Scrimble and make sure the splash is the Scrimble
    splash." The start-up parts of android-port's ScrimbleWorkspace (e01c3ba,
    Dec 22) on their own, without the workspace: no first start wizard, no New
    Document start-up dialog, US English, light theme, inches, US Letter.
 ***************************************************************************/

#ifndef SCRIMBLEPHONE_H
#define SCRIMBLEPHONE_H

#include "scribusapi.h"

struct ApplicationPrefs;

// RESTART 2026-12-26: switches for finding the touch crash (owner: "It's just a crash as soon as it's touched.").
// Batch 3 has three parts; each can be turned off on its own so a test build has only some of them.
// 1 = on (normal), 0 = off. Test branches restart-test-* change these lines only.
#ifndef SCRIMBLE_SKIP_SETUP_SCREENS
// #define SCRIMBLE_SKIP_SETUP_SCREENS 1   // no first start wizard, no New Document dialog, page made at start, phone defaults
// 2026-12-26 12:15 PM MST, owner: "Restore the startup screen." Set-up removal off on android-restart.
// #define SCRIMBLE_SKIP_SETUP_SCREENS 0
// 2026-12-26 3:41 PM MST, owner: "Remove startup screen again. No fix there." Set-up removal on again.
#define SCRIMBLE_SKIP_SETUP_SCREENS 1
#endif
#ifndef SCRIMBLE_NAME_TRANSLATOR
#define SCRIMBLE_NAME_TRANSLATOR 1      // Scribus -> Scrimble in the interface's text
#endif
#ifndef SCRIMBLE_PHONE_SPLASH
#define SCRIMBLE_PHONE_SPLASH 1         // the close-up banner splash, full screen
#endif

namespace ScrimblePhone
{
	/// Phones with SCRIMBLE_SKIP_SETUP_SCREENS on: skip the set-up screens and make a page at start.
	inline bool skipSetupScreens();
	/// Phones with SCRIMBLE_PHONE_SPLASH on: the close-up banner splash.
	inline bool phoneSplash();
	/// True on Android. On a desktop, SCRIMBLE_PHONE=1 makes it true for checking.
	SCRIBUS_API bool isPhone();
	/// Phones: US English, light theme, inches, US Letter, no first start wizard and no start-up dialog.
	/// Called at the end of PrefsManager::initDefaults(). Does nothing off phones.
	SCRIBUS_API void applyPhoneDefaults(ApplicationPrefs& prefs);
	/// Phones: called right after the saved preferences are read. The set-up screens stay off on every start;
	/// the rest of the phone defaults are put over values an older build saved, once per install.
	SCRIBUS_API void applyPhoneStartupPrefs(ApplicationPrefs& prefs);

	inline bool skipSetupScreens() { return SCRIMBLE_SKIP_SETUP_SCREENS && isPhone(); }
	inline bool phoneSplash() { return SCRIMBLE_PHONE_SPLASH && isPhone(); }
}

#endif
