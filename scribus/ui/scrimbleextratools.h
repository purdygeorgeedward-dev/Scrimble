/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbleextratools.h - InDesign tools built from Scribus commands
    (SCRIMBLE 2026-12-24)

    Ellipse Frame, Polygon Frame, Type on a Path, Add and Delete Anchor Point,
    Scissors and Gradient Swatch, for the toolbox. Scribus has the work behind
    each of them; none of them is a tool there.
 ***************************************************************************/

#ifndef SCRIMBLEEXTRATOOLS_H
#define SCRIMBLEEXTRATOOLS_H

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QString>

#include "scribusapi.h"

class QAction;
class PageItem;
class ScribusDoc;
class ScribusMainWindow;
class ScrimbleGapTool;

class SCRIBUS_API ScrimbleExtraTools : public QObject
{
	Q_OBJECT

public:
	ScrimbleExtraTools(ScribusMainWindow* mw, QObject* parent);

	/// The tool with this name, or a null pointer.
	QAction* tool(const QString& name) const { return m_tools.value(name); }

	void setDoc(ScribusDoc* doc);

private:
	QAction* addTool(const QString& name);
	void selectionChanged();
	/// The one selected object, or a null pointer after saying what to select.
	PageItem* selectedItem(const QString& hint);
	void drawFrame(QAction* tool, int shape);
	void drawShape(int subMode); ///< 0 rectangle, 1 ellipse
	void editPoints(int what);
	void gradient();
	void typeOnPath();
	// SCRIMBLE 2026-12-24 (list items 59 and 60): the two tools that stay in the hand until another is picked.
	void useGap(bool on);
	void useDirectSelection(bool on);
	/// Puts the selected object into Scribus's way of editing its inside or its points.
	void directSelect();
	/// The Selection button lets go of its pressed look without changing the mode.
	void showSelectionTool(bool on);

	ScribusMainWindow* m_ScMW {nullptr};
	QPointer<ScribusDoc> m_doc;
	QHash<QString, QAction*> m_tools;
	ScrimbleGapTool* m_gap {nullptr};
	bool m_directEditing {false}; ///< Direct Selection has opened an object, not only waiting for one
};

#endif
