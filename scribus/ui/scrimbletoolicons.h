/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbletoolicons.h - toolbox icons in InDesign's style (ANDROID PORT 2026-12-23)

    Owner, Dec 23, 2026: "Convert toolbox icons as we did in Krimble to resemble
    the InDesign toolbar icons." As in Krimble: flat one-colour symbols, thin
    lines, sharp corners. These drawings are Scrimble's own (no Adobe artwork).
    Each one is keyed by the Scribus tool action it stands for.

    Owner, Dec 24, 2026: "I prefer my UNDO icon." / "Put in all the icons."
    Where Krimble's toolbox has the same tool, the art is now Krimble's
    silhouette icon; the old drawing is kept in a comment beside it.
 ***************************************************************************/

#ifndef SCRIMBLETOOLICONS_H
#define SCRIMBLETOOLICONS_H

#include <QIcon>
#include <QPixmap>
#include <QSize>
#include <QString>

#include "scribusapi.h"

namespace ScrimbleToolIcons
{
	/// The icon for a tool action name ("toolsSelect", ...), plus "undo" and "options".
	/// A null icon for a name with no drawing.
	SCRIBUS_API QIcon icon(const QString& name);

	/// The same drawing for one of Scribus's iconset names ("edit-undo", "tool-zoom", ...).
	/// A null pixmap for a name Scrimble keeps as Scribus has it. 2026-12-24.
	SCRIBUS_API QPixmap iconsetPixmap(const QString& iconId, const QSize& size, qreal devicePixelRatio);
}

#endif
