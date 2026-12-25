/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbletaskbar.h - InDesign's Contextual Task Bar (SCRIMBLE 2026-12-24)

    A small bar floating over the pages with the next steps for what is
    selected. With nothing selected it offers what Adobe's help page lists for
    a new document (frame, image, type, margins, page). It can be dragged by
    its handle, and hidden (Window > Contextual Task Bar).
 ***************************************************************************/

#ifndef SCRIMBLETASKBAR_H
#define SCRIMBLETASKBAR_H

#include <QFrame>
#include <QList>
#include <QPair>
#include <QPoint>
#include <QPointer>

#include "scraction.h"
#include "scribusapi.h"

class QAction;
class QGridLayout;
class QMenu;
class QToolButton;
class ScribusDoc;
class ScrAction;
class ScribusMainWindow;

class SCRIBUS_API ScrimbleTaskBar : public QFrame
{
	Q_OBJECT

public:
	/// area is the widget the bar floats over (the document area).
	ScrimbleTaskBar(ScribusMainWindow* mw, QWidget* area);

	void setDoc(ScribusDoc* doc);
	void unsetDoc();

public slots:
	void scheduleUpdate();
	/// Two fingers drag the bar (ui/scrimblewindows.h).
	void dragBy(const QPoint& delta);

protected:
	bool eventFilter(QObject* watched, QEvent* event) override;

private:
	enum Context { Nothing, Text, Image, Object, ContextCount };

	QToolButton* addButton(Context context, const QString& text, const QString& tip);
	void addCommand(Context context, const char* actionName, const QString& text, const QString& tip);
	void changeFontSize(int step);
	void updateFromSelection();
	void place();
	void fitRows();

	ScribusMainWindow* m_ScMW {nullptr};
	QWidget* m_area {nullptr};
	QPointer<ScribusDoc> m_doc;
	QWidget* m_rows[ContextCount] {};
	QGridLayout* m_rowLayouts[ContextCount] {};
	QToolButton* m_grip {nullptr};
	QPoint m_dragStart;
	QPoint m_barStart;
	QPoint m_moved;          // how far the bar has been dragged from its own place
	QList<QPair<QToolButton*, QPointer<ScrAction>>> m_commands;
	bool m_pending {false};
};

#endif
