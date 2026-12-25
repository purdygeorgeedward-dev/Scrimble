/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblewindows.cpp - corner sizing handles and two-finger move, on phones (2026-12-24)
 ***************************************************************************/

#include "scrimblewindows.h"

#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLayout>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QProgressDialog>
#include <QScreen>
#include <QTimer>
#include <QTouchEvent>
#include <QWindow>

#include "ui/scrimblecrashlog.h" // 2026-12-25

namespace
{
	const int gripSize = 26;          // Krimble's size
	const int reachable = 120;        // this much of a window stays on the screen
	const char* const gripName = "scrimbleResizeGrip";
}

// --- the handle -------------------------------------------------------------------------------------------------------

ScrimbleResizeGrip::ScrimbleResizeGrip(QWidget* window)
	: QWidget(window)
{
	setObjectName(QLatin1String(gripName));
	setFixedSize(gripSize, gripSize);
	setCursor(Qt::SizeFDiagCursor);
	setAttribute(Qt::WA_NoSystemBackground);
}

void ScrimbleResizeGrip::place()
{
	QWidget* w = parentWidget();
	if (!w)
		return;
	move(w->width() - width(), w->height() - height());
	raise();
}

void ScrimbleResizeGrip::paintEvent(QPaintEvent*)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing, true);
	QColor c = palette().color(QPalette::WindowText);
	c.setAlpha(190);
	QPen pen(c);
	pen.setWidthF(2.0);
	pen.setCapStyle(Qt::RoundCap);
	p.setPen(pen);
	const qreal w = width();
	const qreal h = height();
	for (int i = 0; i < 3; ++i)
	{
		const qreal off = 6 + i * 5;
		p.drawLine(QPointF(w - 4, h - off), QPointF(w - off, h - 4));
	}
}

void ScrimbleResizeGrip::mousePressEvent(QMouseEvent* e)
{
	m_start = e->globalPosition();
	m_startSize = window()->size();
	e->accept();
}

void ScrimbleResizeGrip::mouseMoveEvent(QMouseEvent* e)
{
	if (!(e->buttons() & Qt::LeftButton))
		return;
	QWidget* w = window();
	const QPoint d = (e->globalPosition() - m_start).toPoint();
	QSize size(m_startSize.width() + d.x(), m_startSize.height() + d.y());
	size = size.expandedTo(w->minimumSize().expandedTo(QSize(200, 120))).boundedTo(w->maximumSize());
	w->resize(size);
	e->accept();
}

void ScrimbleResizeGrip::mouseReleaseEvent(QMouseEvent* e)
{
	e->accept();
}

// --- the keeper -------------------------------------------------------------------------------------------------------

ScrimbleWindowKeeper::ScrimbleWindowKeeper(QObject* parent)
	: QObject(parent)
{
}

// Dialogs, palettes, floating panels and other secondary windows. Not the main window, menus, drop-downs, tool tips,
// the splash, or the frameless helpers the docking library draws while a panel is dragged.
bool ScrimbleWindowKeeper::isMovable(const QWidget* window)
{
	if (!window || !window->isWindow() || window->inherits("ScribusMainWindow") || window->inherits("ScSplashScreen"))
		return false;
	const Qt::WindowType type = window->windowType();
	if (type != Qt::Window && type != Qt::Dialog && type != Qt::Tool)
		return false;
	if (window->inherits("ads::CFloatingDockContainer"))
		return true;
	return !(window->windowFlags() & Qt::FramelessWindowHint);
}

void ScrimbleWindowKeeper::addGrip(QWidget* window)
{
	// Message boxes and progress boxes set their own size; they are moved with two fingers but not sized.
	if (qobject_cast<QMessageBox*>(window) || qobject_cast<QProgressDialog*>(window) || window->property("scrimbleNoGrip").toBool())
		return;
	// Many Scribus dialogs are locked to one size; they are unlocked so that the handle can size them.
	if (window->minimumSize() == window->maximumSize() && window->minimumSize().width() > 0)
	{
		const QSize size = window->size();
		if (window->layout())
			window->layout()->setSizeConstraint(QLayout::SetDefaultConstraint);
		window->setMinimumSize(1, 1);
		window->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
		window->resize(size);
	}
	auto* grip = window->findChild<ScrimbleResizeGrip*>(QLatin1String(gripName), Qt::FindDirectChildrenOnly);
	if (!grip)
	{
		grip = new ScrimbleResizeGrip(window);
		// Keep the handle off the OK/Cancel row: give that row room on its right, or the window room below.
		if (QLayout* layout = window->layout())
		{
			QDialogButtonBox* row = nullptr;
			layout->activate();
			const auto boxes = window->findChildren<QDialogButtonBox*>();
			for (QDialogButtonBox* box : boxes)
			{
				if (box->isHidden() || box->window() != window)
					continue;
				if (window->height() - box->mapTo(window, QPoint(0, box->height())).y() <= 40)
				{
					row = box;
					break;
				}
			}
			// The window grows by the room given to the handle, so that nothing in it is squeezed.
			const QScreen* screen = window->screen() ? window->screen() : QGuiApplication::primaryScreen();
			const int room = screen ? screen->availableGeometry().height() : window->height() + gripSize;
			if (!row && window->maximumHeight() >= window->height() + gripSize)
				window->resize(window->width(), qMin(window->height() + gripSize, room));
			if (row)
			{
				QMargins m = row->contentsMargins();
				m.setRight(m.right() + gripSize);
				row->setContentsMargins(m);
			}
			else
			{
				QMargins m = layout->contentsMargins();
				m.setBottom(m.bottom() + gripSize);
				layout->setContentsMargins(m);
			}
		}
	}
	grip->place();
	grip->show();
}

void ScrimbleWindowKeeper::keepReachable(QWidget* target)
{
	if (!target || !target->isWindow() || !target->isVisible())
		return;
	QScreen* screen = target->screen() ? target->screen() : QGuiApplication::primaryScreen();
	if (!screen)
		return;
	const QRect avail = screen->availableGeometry();
	const QRect g = target->geometry();
	const int x = qBound(avail.left() - qMax(0, g.width() - reachable), g.x(), avail.right() + 1 - qMin(reachable, g.width()));
	const int y = qBound(avail.top(), g.y(), avail.bottom() + 1 - qMin(reachable, g.height()));
	if (x != g.x() || y != g.y())
		target->move(target->pos() + QPoint(x - g.x(), y - g.y()));
}

// What two fingers would drag: the window they are on, or a widget inside it that asks for it.
QWidget* ScrimbleWindowKeeper::targetFor(QWindow* window, const QList<QPointF>& points) const
{
	QWidget* top = nullptr;
	const auto widgets = QApplication::topLevelWidgets();
	for (QWidget* w : widgets)
	{
		if (w->windowHandle() == window)
		{
			top = w;
			break;
		}
	}
	if (!top)
		return nullptr;
	if (isMovable(top))
		return top;
	// Both fingers on the same widget that asks for it.
	QWidget* found = nullptr;
	for (const QPointF& point : points)
	{
		QWidget* child = top->childAt(top->mapFromGlobal(point.toPoint()));
		while (child && !child->property("scrimbleTwoFingerMove").toBool())
			child = child->parentWidget();
		if (!child || (found && found != child))
			return nullptr;
		found = child;
	}
	return found;
}

// The first finger of the two has already pressed what was under it: let go far away, so that nothing is clicked.
void ScrimbleWindowKeeper::cancelPress()
{
	QWidget* pressed = m_pressed.data();
	m_pressed.clear();
	if (!pressed)
		return;
	const QPointF away(-10000.0, -10000.0);
	QMouseEvent release(QEvent::MouseButtonRelease, away, away, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
	QCoreApplication::sendEvent(pressed, &release);
}

bool ScrimbleWindowKeeper::handleTouch(QWindow* window, QTouchEvent* touch)
{
	const bool ending = touch->type() == QEvent::TouchEnd || touch->type() == QEvent::TouchCancel;
	QList<QPointF> down;
	for (const QEventPoint& p : touch->points())
	{
		if (p.state() != QEventPoint::Released)
			down.append(p.globalPosition());
	}
	if (!ending && down.size() >= 2)
	{
		const QPointF centre = (down.at(0) + down.at(1)) * 0.5;
		if (!m_swallow)
		{
			QWidget* target = targetFor(window, down);
			if (!target)
				return false;
			m_target = target;
			m_last = centre;
			m_swallow = true;
			cancelPress();
		}
		else if (m_target)
		{
			const QPoint delta = (centre - m_last).toPoint();
			if (!delta.isNull())
			{
				m_last += delta;
				// A widget that keeps its own place (the task bar) is told how far; anything else is moved.
				if (m_target->isWindow() || !QMetaObject::invokeMethod(m_target, "dragBy", Q_ARG(QPoint, delta)))
					m_target->move(m_target->pos() + delta);
			}
		}
		touch->accept();
		return true;
	}
	if (!m_swallow)
		return false;
	// One finger left, or none: the gesture is over once all are up, and nothing under them reacts meanwhile.
	if (ending)
	{
		m_swallow = false;
		if (m_target)
		{
			if (m_target->isWindow())
				keepReachable(m_target);
			m_target.clear();
		}
	}
	touch->accept();
	return true;
}

bool ScrimbleWindowKeeper::eventFilter(QObject* watched, QEvent* event)
{
	switch (event->type())
	{
		case QEvent::TouchBegin:
		case QEvent::TouchUpdate:
		case QEvent::TouchEnd:
		case QEvent::TouchCancel:
			if (watched->isWindowType())
			{
				if (event->type() == QEvent::TouchBegin)
				{
					m_swallow = false;
					// 2026-12-25: for the crash report, what each finger press landed on.
					const auto* touch = static_cast<QTouchEvent*>(event);
					if (!touch->points().isEmpty())
					{
						const QPointF at = touch->points().first().globalPosition();
						const QWidget* under = QApplication::widgetAt(at.toPoint());
						ScrimbleCrashLog::note(QString("touch at %1,%2 on %3 %4 (%5 fingers)")
							.arg(qRound(at.x())).arg(qRound(at.y()))
							.arg(under ? QString::fromLatin1(under->metaObject()->className()) : QString("nothing"),
								 under ? under->objectName() : QString())
							.arg(touch->points().size()));
					}
				}
				return handleTouch(static_cast<QWindow*>(watched), static_cast<QTouchEvent*>(event));
			}
			break;
		case QEvent::MouseButtonPress:
			if (watched->isWidgetType() && static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton)
				m_pressed = static_cast<QWidget*>(watched);
			break;
		case QEvent::MouseButtonRelease:
			if (watched == m_pressed)
				m_pressed.clear();
			break;
		case QEvent::Show:
		case QEvent::Resize:
			if (watched->isWidgetType())
			{
				QWidget* window = static_cast<QWidget*>(watched);
				if (!isMovable(window))
					break;
				if (auto* grip = window->findChild<ScrimbleResizeGrip*>(QLatin1String(gripName), Qt::FindDirectChildrenOnly))
					grip->place();
				if (event->type() == QEvent::Show)
				{
					// After the window has been fitted to the screen and laid out.
					QPointer<QWidget> guard(window);
					QTimer::singleShot(0, window, [this, guard]() {
						if (guard && guard->isVisible())
							addGrip(guard);
					});
				}
			}
			break;
		default:
			break;
	}
	return QObject::eventFilter(watched, event);
}
