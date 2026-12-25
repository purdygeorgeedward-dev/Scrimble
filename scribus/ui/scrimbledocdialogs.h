/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbledocdialogs.h - InDesign's document windows (2026-12-24, interface list items 51-54, 56, 58)

    New Document, Paragraph and Character Style Options, Package, Find/Replace Font, Scale and Shear.
 ***************************************************************************/

#ifndef SCRIMBLEDOCDIALOGS_H
#define SCRIMBLEDOCDIALOGS_H

#include <QSizeF>
#include <QString>

#include "scribusapi.h"

class QWidget;
class ScribusDoc;
class ScribusMainWindow;

namespace ScrimbleDocDialogs
{
	/// What the New Document window was left at; lengths in points.
	struct NewDocumentSettings
	{
		double width {612.0};
		double height {792.0};
		double top {36.0};
		double bottom {36.0};
		double inside {36.0};
		double outside {36.0};
		double gutter {12.0};
		double bleed {0.0};
		int columns {1};
		int pages {1};
		int firstPageNumber {1};
		int unitIndex {0};
		bool facingPages {false};
	};

	/// File > New, laid out as InDesign's: Print, Web and Mobile presets, then size, pages, columns, margins, bleed.
	/// False when cancelled.
	SCRIBUS_API bool newDocument(QWidget* parent, NewDocumentSettings& settings);
	/// InDesign's columns are guides inside the margins: the same ones on every page.
	SCRIBUS_API void addColumnGuides(ScribusDoc* doc, int columns, double gutter);

	/// Paragraph (or Character) Style Options for the style with this name; an empty name makes a new style.
	SCRIBUS_API void styleOptions(ScribusMainWindow* mw, bool paragraph, const QString& name);
	/// File > Package: what goes in, then Scribus's Collect for Output.
	SCRIBUS_API void package(ScribusMainWindow* mw);
	/// Type > Find/Replace Font.
	SCRIBUS_API void findFont(ScribusMainWindow* mw);
	/// The boxes InDesign shows for the Scale and Shear tools.
	SCRIBUS_API void scale(ScribusMainWindow* mw);
	SCRIBUS_API void shear(ScribusMainWindow* mw);
}

#endif // SCRIMBLEDOCDIALOGS_H
