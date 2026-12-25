/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblegaptool.h - InDesign's Gap tool (2026-12-24, interface list item 59)

    Drag the space between two objects: it moves, and the objects on both sides of it are resized. With Shift only
    the two nearest ones.
 ***************************************************************************/

#ifndef SCRIMBLEGAPTOOL_H
#define SCRIMBLEGAPTOOL_H

#include <QList>
#include <QObject>
#include <QPointer>
#include <QRectF>

#include "scribusapi.h"

class PageItem;
class ScribusDoc;
class ScribusMainWindow;

class SCRIBUS_API ScrimbleGapTool : public QObject
{
	Q_OBJECT

public:
	ScrimbleGapTool(ScribusMainWindow* mw, QObject* parent);

	void setActive(bool active);
	bool isActive() const { return m_active; }

protected:
	bool eventFilter(QObject* watched, QEvent* event) override;

private:
	struct Part
	{
		PageItem* item {nullptr};
		QRectF was;
	};

	bool pick(const QPointF& at, bool nearestOnly);
	/// Puts the gap this far from where the drag began.
	void shift(double distance);
	bool stillThere() const;

	ScribusMainWindow* m_ScMW {nullptr};
	QPointer<ScribusDoc> m_doc;
	QList<Part> m_before; ///< left of (or above) the gap
	QList<Part> m_after;  ///< right of (or below) it
	QPointF m_start;
	double m_distance {0.0};
	bool m_sideways {true}; ///< the gap stands upright and moves left and right
	bool m_active {false};
};

#endif // SCRIMBLEGAPTOOL_H
