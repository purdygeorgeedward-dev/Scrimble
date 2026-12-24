/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblewindows.h - corner sizing handles and two-finger move, on phones (2026-12-24)

    Owner: "Want corner sixing gadgets and two finger move anything as in Krimble."
    The behaviour follows Krimble's KrimbleResizeGrip and KrimbleDialogKeeper (libs/ui/krimble/KrimbleDialogs.inc):
    - every dialog, palette and floating panel gets a sizing handle in its lower right corner;
    - two fingers anywhere on such a window drag it; one finger works as before; it stays where it is let go,
      as long as enough of it remains on the screen to be taken hold of again.
    A widget inside the main window can ask for the two-finger move too, with the property
    "scrimbleTwoFingerMove" (the Contextual Task Bar does).
 ***************************************************************************/

#ifndef SCRIMBLEWINDOWS_H
#define SCRIMBLEWINDOWS_H

#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QWidget>

#include "scribusapi.h"

class QMouseEvent;
class QTouchEvent;
class QWindow;

/// The handle in a window's lower right corner.
class SCRIBUS_API ScrimbleResizeGrip : public QWidget
{
	Q_OBJECT

public:
	explicit ScrimbleResizeGrip(QWidget* window);

	/// Puts the handle back in the corner.
	void place();

protected:
	void paintEvent(QPaintEvent* e) override;
	void mousePressEvent(QMouseEvent* e) override;
	void mouseMoveEvent(QMouseEvent* e) override;
	void mouseReleaseEvent(QMouseEvent* e) override;

private:
	QPointF m_start;
	QSize m_startSize;
};

/// One filter on the application that looks after all windows.
class SCRIBUS_API ScrimbleWindowKeeper : public QObject
{
	Q_OBJECT

public:
	explicit ScrimbleWindowKeeper(QObject* parent);

protected:
	bool eventFilter(QObject* watched, QEvent* event) override;

private:
	bool handleTouch(QWindow* window, QTouchEvent* touch);
	QWidget* targetFor(QWindow* window, const QList<QPointF>& points) const;
	void cancelPress();
	void addGrip(QWidget* window);
	static bool isMovable(const QWidget* window);
	static void keepReachable(QWidget* target);

	QPointer<QWidget> m_target;
	QPointer<QWidget> m_pressed;
	QPointF m_last;
	bool m_swallow {false};
};

#endif // SCRIMBLEWINDOWS_H
