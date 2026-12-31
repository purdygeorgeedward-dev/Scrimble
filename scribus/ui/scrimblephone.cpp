/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblephone.cpp - phone start-up defaults (RESTART 2026-12-26)
    Code taken from android-port's ui/scrimbleworkspace.cpp (e01c3ba, Dec 22, 2026).
 ***************************************************************************/

#include "scrimblephone.h"

#include <QByteArray>

#include "manager/pagepreset_manager.h"
#include "prefscontext.h"
#include "prefsfile.h"
#include "prefsmanager.h"
#include "prefsstructs.h"
#include "units.h"

namespace
{
	const char* const prefsContextName = "scrimble";
	// Raised when the phone defaults change, so they are put over an older build's saved values once more.
	const char* const prefsKeyPhoneDefaults = "phoneDefaultsVersion";
	const int phoneDefaultsVersion = 1;
	const char* const prefsKeyWorkspaceTheme = "indesignThemeVersion";

	// US English, light theme, inches, US Letter (owner, Dec 22: "Assume American English, light theme, inches, etc.").
	void setPhoneDocumentDefaults(ApplicationPrefs& prefs)
	{
		prefs.uiPrefs.userPreferredLocale = "en_US";
		prefs.uiPrefs.style = "Fusion";
		prefs.uiPrefs.stylePalette = "studio2020";
		prefs.docSetupPrefs.language = "en_US";
		prefs.docSetupPrefs.docUnitIndex = SC_INCHES;
		// US Letter, the size Scribus uses for English (LocaleManager, "en").
		prefs.docSetupPrefs.pageSize = PagePresetManager::defaultSizesList().at(4);
		PageSizeInfo psi = PagePresetManager::instance().pageInfoByName(prefs.docSetupPrefs.pageSize);
		if (psi.width > 0 && psi.height > 0)
		{
			prefs.docSetupPrefs.pageWidth = psi.width;
			prefs.docSetupPrefs.pageHeight = psi.height;
		}
		else
		{
			prefs.docSetupPrefs.pageWidth = 612.0;  // 8.5 in, in points
			prefs.docSetupPrefs.pageHeight = 792.0; // 11 in
		}
		prefs.docSetupPrefs.pageOrientation = 0;
		prefs.docSetupPrefs.margins = PrefsManager::defaultPageMarginsForUnit(SC_INCHES);
		prefs.docSetupPrefs.marginPreset = 0;
	}

	// Owner, Dec 22: "Skip all configuration/setup screens completely." and Dec 26: "remove all startup setup prompts".
	void setNoSetupScreens(ApplicationPrefs& prefs)
	{
		prefs.uiPrefs.showFirstStartWizard = false;
		prefs.uiPrefs.showStartupDialog = false;
	}
}

namespace ScrimblePhone
{

bool isPhone()
{
#if defined(Q_OS_ANDROID)
	return true;
#else
	// For checking the phone behaviour on a desktop: SCRIMBLE_PHONE=1
	static const bool forced = (qgetenv("SCRIMBLE_PHONE") == "1");
	return forced;
#endif
}

void applyPhoneDefaults(ApplicationPrefs& prefs)
{
	// if (!isPhone())   (switchable since 2026-12-26)
	if (!skipSetupScreens())
		return;
	setPhoneDocumentDefaults(prefs);
	setNoSetupScreens(prefs);
}

void applyPhoneStartupPrefs(ApplicationPrefs& prefs)
{
	// if (!isPhone())   (switchable since 2026-12-26)
	if (!skipSetupScreens())
		return;
	setNoSetupScreens(prefs);
	PrefsFile* prefsFile = PrefsManager::instance().prefsFile;
	PrefsContext* context = (prefsFile != nullptr) ? prefsFile->getContext(prefsContextName) : nullptr;
	if (context == nullptr)
		return;
	// Migrate only the workspace appearance, once; do not reset document defaults.
	if (context->getInt(prefsKeyWorkspaceTheme, 0) < 1)
	{
		prefs.uiPrefs.style = "Fusion";
		prefs.uiPrefs.stylePalette = "studio2020";
		context->set(prefsKeyWorkspaceTheme, 1);
	}
	if (context->getInt(prefsKeyPhoneDefaults, 0) >= phoneDefaultsVersion)
		return;
	// First start of these defaults: values saved by an older build (or chosen in a first start wizard) give way to
	// US English, light theme, inches, US Letter.
	setPhoneDocumentDefaults(prefs);
	context->set(prefsKeyPhoneDefaults, phoneDefaultsVersion);
}

} // namespace ScrimblePhone
