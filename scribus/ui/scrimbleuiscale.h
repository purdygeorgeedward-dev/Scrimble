/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbleuiscale.h - the size of the whole interface on phones (ANDROID PORT 2026-12-23)

    Owner, Dec 23, 2026: "I installed the early build and it had a lot of crap
    load at start which was bigger than my screen. I need everything scaled
    down". Qt's scale factor shrinks every window, dialog, panel, font and icon
    together. 75 % unless the user picks another size; the choice is read at
    start, before the application exists, so it lives in its own small file in
    the home folder.
 ***************************************************************************/

#ifndef SCRIMBLEUISCALE_H
#define SCRIMBLEUISCALE_H

#include <QString>

#include "scribusapi.h"

class QMenu;
class QWidget;

namespace ScrimbleUiScale
{
	/// Phones: sets QT_SCALE_FACTOR from the saved size. Call before the QApplication is made.
	SCRIBUS_API void apply();
	/// The saved size in percent (75 when none is saved).
	SCRIBUS_API int percent();
	/// Saves the size; it is used from the next start.
	SCRIBUS_API void setPercent(int percent);
	/// Phones: the "Interface scale" box at start-up (owner, 2026-12-24: "Needs interface scale % setting on load."),
	/// as in Krimble. The chosen size is used at once. Call before any window is shown.
	SCRIBUS_API void askAtStart();
	/// Whether the box is shown at start-up (yes until unticked).
	SCRIBUS_API bool asksAtStart();
	SCRIBUS_API void setAsksAtStart(bool ask);
	/// 2026-12-26: a folder Scrimble can write to, ending in "/". On Android this is the app's own files folder
	/// (/data/user/<user>/<package>/files/): QDir::homePath() there is not writable, so nothing saved under it was
	/// ever kept. Elsewhere the home folder. Safe to call before the application object exists.
	SCRIBUS_API QString writableFolder();
	/// Adds "Interface size" with its choices to a menu. parent is used for the "next start" message.
	SCRIBUS_API void addMenu(QMenu* menu, QWidget* parent);
}

#endif
