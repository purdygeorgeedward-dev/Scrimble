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
	/// The one selected object, or a null pointer after saying what to select.
	PageItem* selectedItem(const QString& hint);
	void drawFrame(QAction* tool, int shape);
	void drawShape(int subMode); ///< 0 rectangle, 1 ellipse
	void editPoints(int what);
	void gradient();
	void typeOnPath();

	ScribusMainWindow* m_ScMW {nullptr};
	QPointer<ScribusDoc> m_doc;
	QHash<QString, QAction*> m_tools;
};

#endif
