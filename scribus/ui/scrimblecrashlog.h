/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblecrashlog.h - a crash report on the phone (2026-12-25)

    Owner, Dec 25, 2026: "It crashes every time I touch it." (build 11, 0.1.0-alpha.4)
    The crash could not be made to happen on the desktop copy, and a phone keeps no report Scrimble can read.
    So, on phones:
    - when Scrimble crashes, the place it crashed (library, offset, function where known), the last touches
      and the last messages Qt and Scribus wrote are put in a file in Scrimble's own folder
      (scrimble_crash.txt), before Scribus's own crash handling runs as before;
    - at the next start that report is shown in a window with Copy, so it can be pasted into the chat.
 ***************************************************************************/

#ifndef SCRIMBLECRASHLOG_H
#define SCRIMBLECRASHLOG_H

#include <QString>

#include "scribusapi.h"

namespace ScrimbleCrashLog
{
	/// Phones only. Call once the application object exists and after Scribus's own crash handler is set:
	/// that handler still runs after the report is written. Also keeps the last messages for the report,
	/// and, if the last run left a report, shows it a little after start-up.
	SCRIBUS_API void install();

	/// One line for the report's list of recent events (the last 60 are kept). Cheap; GUI thread.
	SCRIBUS_API void note(const QString& line);
}

#endif
