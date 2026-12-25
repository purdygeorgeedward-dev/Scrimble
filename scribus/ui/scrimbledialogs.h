/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbledialogs.h - InDesign's Text Frame Options and Margins and Columns (2026-12-24, list items 38 and 39)
 ***************************************************************************/

#ifndef SCRIMBLEDIALOGS_H
#define SCRIMBLEDIALOGS_H

#include "scribusapi.h"

class ScribusMainWindow;

namespace ScrimbleDialogs
{
	/// Object > Text Frame Options: columns, gutter, inset, vertical justification, first baseline.
	/// Works on the selected text frames; says so when there are none.
	SCRIBUS_API void textFrameOptions(ScribusMainWindow* mw);
	/// Layout > Margins and Columns, for the current page.
	SCRIBUS_API void marginsAndColumns(ScribusMainWindow* mw);
}

#endif // SCRIMBLEDIALOGS_H
