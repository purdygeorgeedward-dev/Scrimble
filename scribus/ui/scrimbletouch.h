/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbletouch.h - touch gestures on the page (ANDROID PORT 2026-12-21)

    Phones only. Scribus's page view is driven by the mouse. This filter on
    the page canvas takes the touch screen's events and turns them into:
    - one finger: the left mouse button (tap, drag), so every Scribus tool
      works as before;
    - press and hold without moving: the right mouse button, which opens
      Scribus's context menu for what is under the finger;
    - two fingers: pinch to zoom around the fingers, and move to scroll.
      A one-finger drag that becomes a two-finger gesture is ended first,
      so a pinch never moves a frame.
    - two quick taps in the same place: a double click (2026-12-22), so a
      double tap on a text frame starts typing in it, as in InDesign.
    - the on-screen keyboard (2026-12-22, owner: "Assume onscreen virtual
      keyboard and touchscreen."): it opens when a text frame or table is
      being edited and closes when editing ends.
 ***************************************************************************/

#ifndef SCRIMBLETOUCH_H
#define SCRIMBLETOUCH_H

#include <QElapsedTimer>
#include <QObject>
#include <QPointF>
#include <QPointer>

#include "scribusapi.h"

class QEvent;
class QTimer;
class QTouchEvent;
class QWidget;
class ScribusView;

class SCRIBUS_API ScrimbleTouchController : public QObject
{
	Q_OBJECT

public:
	/// Installs itself on the view's canvas (view->widget()).
	explicit ScrimbleTouchController(ScribusView* view);

	/// Phones: opens the on-screen keyboard when the view is editing text (a text frame or table in edit
	/// mode) and closes it when it is not. Called after each tap and each change of tool/mode.
	static void updateSoftKeyboard(ScribusView* view);

protected:
	bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
	void longPressed();

private:
	enum class State { Idle, OneFinger, LongPressed, TwoFingers };

	bool handleTouch(QTouchEvent* event);
	void sendMouse(int type, const QPointF& pos, int button);
	void startTwoFingers(const QPointF& p1, const QPointF& p2);
	void updateTwoFingers(const QPointF& p1, const QPointF& p2);

	ScribusView* m_view {nullptr};
	QPointer<QWidget> m_canvas;
	QTimer* m_longPressTimer {nullptr};
	State m_state {State::Idle};
	bool m_pressSent {false};
	QPointF m_startPos;
	QPointF m_lastPos;
	double m_startDistance {0.0};
	double m_startScale {1.0};
	QPointF m_lastCenter;
	// Double tap (2026-12-22)
	QElapsedTimer m_lastTapTimer;
	QPointF m_lastTapPos;
	bool m_lastTapValid {false};
};

#endif
