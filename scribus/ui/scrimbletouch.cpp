/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbletouch.cpp - touch gestures on the page (ANDROID PORT 2026-12-21)
 ***************************************************************************/

#include "scrimbletouch.h"

#include <QCoreApplication>
#include <QEvent>
#include <QApplication>
#include <QGuiApplication>
#include <QInputMethod>
#include <QStyleHints>
#include <QLineF>
#include <QMouseEvent>
#include <QTimer>
#include <QTouchEvent>
#include <QWidget>
#include <QtMath>

#include "canvas.h"
#include "appmodes.h"
#include "fpoint.h"
#include "pageitem.h"
#include "scribusdoc.h"
#include "selection.h"
#include "ui/scrimbleworkspace.h"
#include "scribusview.h"

namespace
{
	const int longPressMs = 550;      // press and hold for the context menu
	const double touchSlop = 12.0;    // logical px a finger may wander and still count as holding still
	const double zoomStep = 0.03;     // zoom again only after the pinch changed the scale by 3%
}

ScrimbleTouchController::ScrimbleTouchController(ScribusView* view)
	: QObject(view),
	  m_view(view),
	  m_canvas(view->widget())
{
	m_longPressTimer = new QTimer(this);
	m_longPressTimer->setSingleShot(true);
	m_longPressTimer->setInterval(longPressMs);
	connect(m_longPressTimer, &QTimer::timeout, this, &ScrimbleTouchController::longPressed);
	if (m_canvas)
	{
		m_canvas->setAttribute(Qt::WA_AcceptTouchEvents, true);
		m_canvas->installEventFilter(this);
	}
}

bool ScrimbleTouchController::eventFilter(QObject* watched, QEvent* event)
{
	if (watched == m_canvas)
	{
		switch (event->type())
		{
		case QEvent::TouchBegin:
		case QEvent::TouchUpdate:
		case QEvent::TouchEnd:
		case QEvent::TouchCancel:
			return handleTouch(static_cast<QTouchEvent*>(event));
		default:
			break;
		}
	}
	return QObject::eventFilter(watched, event);
}

void ScrimbleTouchController::sendMouse(int type, const QPointF& pos, int button)
{
	if (!m_canvas)
		return;
	const auto mouseButton = static_cast<Qt::MouseButton>(button);
	const Qt::MouseButtons buttons = (type == QEvent::MouseButtonRelease) ? Qt::NoButton : Qt::MouseButtons(mouseButton);
	QMouseEvent mouseEvent(static_cast<QEvent::Type>(type), pos, m_canvas->mapToGlobal(pos),
						   (type == QEvent::MouseMove) ? Qt::NoButton : mouseButton, buttons, Qt::NoModifier);
	QCoreApplication::sendEvent(m_canvas, &mouseEvent);
}

bool ScrimbleTouchController::handleTouch(QTouchEvent* event)
{
	event->accept();
	QList<QPointF> down;
	for (const QEventPoint& point : event->points())
	{
		if (point.state() != QEventPoint::State::Released)
			down << point.position();
	}

	if (event->type() == QEvent::TouchEnd || event->type() == QEvent::TouchCancel)
	{
		m_longPressTimer->stop();
		const bool wasTap = (m_state == State::OneFinger && m_pressSent);
		if (wasTap)
			sendMouse(QEvent::MouseButtonRelease, m_lastPos, Qt::LeftButton);
		// 2026-12-22: remember a short tap that stayed in place, for a double tap.
		if (wasTap && QLineF(m_startPos, m_lastPos).length() <= touchSlop)
		{
			m_lastTapPos = m_lastPos;
			m_lastTapTimer.start();
			m_lastTapValid = true;
		}
		else
			m_lastTapValid = false;
		m_pressSent = false;
		m_state = State::Idle;
		// 2026-12-22: open or close the on-screen keyboard for what the tap did.
		updateSoftKeyboard(m_view);
		return true;
	}

	if (down.count() >= 2)
	{
		if (m_state != State::TwoFingers)
		{
			// A drag that turns into a pinch is ended where it was, so the pinch never moves a frame.
			m_longPressTimer->stop();
			if (m_pressSent)
				sendMouse(QEvent::MouseButtonRelease, m_lastPos, Qt::LeftButton);
			m_pressSent = false;
			startTwoFingers(down.at(0), down.at(1));
		}
		else
			updateTwoFingers(down.at(0), down.at(1));
		return true;
	}

	if (down.count() == 1)
	{
		const QPointF pos = down.first();
		if (m_state == State::Idle)
		{
			m_state = State::OneFinger;
			m_startPos = pos;
			m_lastPos = pos;
			// 2026-12-22: a second tap soon after the first and in about the same place is a double click
			// (Qt's order: press, release, double click, release).
			const bool doubleTap = m_lastTapValid
				&& m_lastTapTimer.elapsed() <= QGuiApplication::styleHints()->mouseDoubleClickInterval()
				&& QLineF(m_lastTapPos, pos).length() <= touchSlop * 2.0;
			m_lastTapValid = false;
			// sendMouse(QEvent::MouseButtonPress, pos, Qt::LeftButton);
			sendMouse(doubleTap ? QEvent::MouseButtonDblClick : QEvent::MouseButtonPress, pos, Qt::LeftButton);
			m_pressSent = true;
			m_longPressTimer->start();
		}
		else if (m_state == State::OneFinger)
		{
			if (QLineF(m_startPos, pos).length() > touchSlop)
				m_longPressTimer->stop();
			if (pos != m_lastPos)
			{
				m_lastPos = pos;
				sendMouse(QEvent::MouseMove, pos, Qt::LeftButton);
			}
		}
		// LongPressed: the context menu is open; TwoFingers with one finger lifted: wait for the other.
	}
	return true;
}

void ScrimbleTouchController::longPressed()
{
	if (m_state != State::OneFinger || !m_pressSent)
		return;
	// End the tap, then a right click where the finger is: Scribus's context menu for that spot.
	sendMouse(QEvent::MouseButtonRelease, m_lastPos, Qt::LeftButton);
	m_pressSent = false;
	m_state = State::LongPressed;
	sendMouse(QEvent::MouseButtonPress, m_lastPos, Qt::RightButton);
	sendMouse(QEvent::MouseButtonRelease, m_lastPos, Qt::RightButton);
}

void ScrimbleTouchController::startTwoFingers(const QPointF& p1, const QPointF& p2)
{
	m_state = State::TwoFingers;
	m_startDistance = qMax(1.0, QLineF(p1, p2).length());
	auto* canvas = qobject_cast<Canvas*>(m_canvas.data());
	m_startScale = canvas ? canvas->scale() : 1.0;
	m_lastCenter = (p1 + p2) / 2.0;
}

void ScrimbleTouchController::updateTwoFingers(const QPointF& p1, const QPointF& p2)
{
	auto* canvas = qobject_cast<Canvas*>(m_canvas.data());
	if (canvas == nullptr || m_view == nullptr)
		return;
	const QPointF center = (p1 + p2) / 2.0;

	// Move: scroll by how far the middle of the two fingers moved.
	const QPointF delta = center - m_lastCenter;
	if (qAbs(delta.x()) >= 1.0 || qAbs(delta.y()) >= 1.0)
	{
		m_view->scrollBy(-qRound(delta.x()), -qRound(delta.y()));
		m_lastCenter = center;
	}

	// Pinch: zoom around the middle of the fingers.
	const double distance = qMax(1.0, QLineF(p1, p2).length());
	const double wanted = m_startScale * distance / m_startDistance;
	if (qAbs(wanted / canvas->scale() - 1.0) > zoomStep)
	{
		const FPoint canvasPoint = canvas->localToCanvas(center);
		m_view->zoom(canvasPoint.x(), canvasPoint.y(), wanted, true);
	}
}

// 2026-12-22: owner, Dec 22: "Assume onscreen virtual keyboard and touchscreen."
void ScrimbleTouchController::updateSoftKeyboard(ScribusView* view)
{
	if (view == nullptr || !ScrimbleWorkspace::isPhone())
		return;
	QInputMethod* im = QGuiApplication::inputMethod();
	if (im == nullptr)
		return;
	bool editingText = false;
	ScribusDoc* doc = view->m_doc;
	if (doc != nullptr && doc->appMode == modeEdit && doc->m_Selection->count() > 0)
	{
		PageItem* item = doc->m_Selection->itemAt(0);
		editingText = (item != nullptr) && (item->isTextFrame() || item->isTable() || item->isPathText());
	}
	if (editingText)
	{
		// The view takes the typing (ScribusView::inputMethodEvent / keyPressEvent).
		if (!view->hasFocus())
			view->setFocus(Qt::OtherFocusReason);
		im->update(Qt::ImQueryAll);
		im->show();
	}
	else if (im->isVisible() && (view->hasFocus() || view->isAncestorOf(QApplication::focusWidget())))
		im->hide();
}
