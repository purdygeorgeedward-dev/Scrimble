/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblecrashlog.h - start-up log and crash report on the phone (RESTART 2026-12-26)

    Based on android-port's ui/scrimblecrashlog.* (3c0378a, Dec 25, and 814ff2a, Dec 26).
    Owner, Dec 26, 2026: "Yes" to adding a start-up log and the crash report, after build 16 showed a white
    screen and build 15 crashed on the first touch, neither seen in the emulator.
    On phones:
    - every start-up step, every message Qt and Scribus write, and every touch or press are written straight to
      scrimble_log.txt in Scrimble's own folder as they happen, so the file shows how far the last run got even
      when it hung (white screen) or was killed;
    - when Scrimble crashes, where it crashed (library, offset, function where known) is added to that file
      (crash report), before Scribus's own crash handling runs as before;
    - at the next start the last run's log is shown in a window with Copy, so it can be pasted into the chat.
 ***************************************************************************/

#ifndef SCRIMBLECRASHLOG_H
#define SCRIMBLECRASHLOG_H

#include <QString>

#include "scribusapi.h"

namespace ScrimbleCrashLog
{
	/// Phones only. Call once the application object exists and after Scribus's own crash handler is set:
	/// that handler still runs after the report is written. Keeps the last run's log for showLastRun() and starts
	/// this run's log.
	SCRIBUS_API void install();

	/// Phones only: shows the last run's log with Copy and Close (once fonts are set up). Does nothing if there is none.
	SCRIBUS_API void showLastRun();

	/// One line for the log (a start-up step or a note). Written to the file at once.
	SCRIBUS_API void note(const QString& line);
}

#endif
