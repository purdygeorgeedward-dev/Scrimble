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

namespace ScrimblePhone
{
	/// True on Android. On a desktop, SCRIMBLE_PHONE=1 makes it true for checking.
	SCRIBUS_API bool isPhone();
	/// Phones: US English, light theme, inches, US Letter, no first start wizard and no start-up dialog.
	/// Called at the end of PrefsManager::initDefaults(). Does nothing off phones.
	SCRIBUS_API void applyPhoneDefaults(ApplicationPrefs& prefs);
	/// Phones: called right after the saved preferences are read. The set-up screens stay off on every start;
	/// the rest of the phone defaults are put over values an older build saved, once per install.
	SCRIBUS_API void applyPhoneStartupPrefs(ApplicationPrefs& prefs);
}

#endif
