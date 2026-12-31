#ifndef SCRIMBLECANVASTOUCH_H
#define SCRIMBLECANVASTOUCH_H

#include <QElapsedTimer>
#include <QEventPoint>
#include <QLineF>
#include <QTouchEvent>
#include <cmath>

// Each touch sequence has one owner. A pending editing tap can become a pinch,
// but a drag already delivered to an editing tool cannot be reinterpreted.
class ScrimbleCanvasTouch
{
public:
	enum class Kind { Press, Move, Release, DoubleClick, Pan, Pinch, FitPage };
	struct Step
	{
		Kind kind;
		QPointF from;
		QPointF to;
		double ratio {1.0};
	};

	void invalidateTap() { m_tap.invalidate(); m_panTap.invalidate(); }

	template<typename Deliver>
	void handle(const QTouchEvent& event, bool panTool, int slop, int doubleClickMs, Deliver deliver)
	{
		QList<QEventPoint> active;
		for (const auto& point : event.points())
			if (point.state() != QEventPoint::State::Released)
				active.append(point);
		auto findPoint = [&](int id) -> const QEventPoint* {
			for (const auto& point : event.points())
				if (point.id() == id)
					return &point;
			return nullptr;
		};
		auto emitStep = [&](Kind kind, const QPointF& from, const QPointF& to, double ratio = 1.0) {
			deliver(Step{kind, from, to, ratio});
		};
		if (event.type() == QEvent::TouchCancel)
		{
			if (m_owner == Owner::Editing)
				emitStep(Kind::Release, m_last, m_last);
			reset();
			invalidateTap();
			return;
		}
		if (event.type() == QEvent::TouchBegin)
		{
			reset();
			if (active.isEmpty())
				return;
			m_first = active.first().id();
			m_start = m_last = active.first().globalPosition();
			m_owner = panTool ? Owner::Panning : Owner::Pending;
			m_touchTime.start();
			if (panTool) m_tap.invalidate();
			else m_panTap.invalidate();
		}
		if (m_owner == Owner::Idle)
			return;
		if ((m_owner == Owner::Pending || m_owner == Owner::Panning) && active.size() >= 2)
		{
			m_first = active.at(0).id();
			m_second = active.at(1).id();
			m_last = (active.at(0).globalPosition() + active.at(1).globalPosition()) / 2;
			m_distance = QLineF(active.at(0).globalPosition(), active.at(1).globalPosition()).length();
			m_owner = Owner::Pinching;
			invalidateTap();
			return;
		}
		if (m_owner == Owner::Pinching)
		{
			const auto* first = findPoint(m_first);
			const auto* second = findPoint(m_second);
			if (!first || !second || first->state() == QEventPoint::State::Released || second->state() == QEventPoint::State::Released)
			{
				m_owner = Owner::Blocked; // Lift both fingers before a new edit or pan.
			}
			else
			{
				const QPointF center = (first->globalPosition() + second->globalPosition()) / 2;
				const double distance = QLineF(first->globalPosition(), second->globalPosition()).length();
				if (m_distance >= 1.0 && distance >= 1.0)
					emitStep(Kind::Pinch, m_last, center, distance / m_distance);
				m_last = center;
				m_distance = distance;
			}
		}
		else if (m_owner != Owner::Blocked)
		{
			const auto* first = findPoint(m_first);
			const QPointF position = first ? first->globalPosition() : m_last;
			const bool released = !first || first->state() == QEventPoint::State::Released || event.type() == QEvent::TouchEnd;
			if (m_owner == Owner::Panning)
			{
				// Ignore tap-sized finger jitter, then pan continuously after slop.
				if (!m_panMoved && (position - m_start).manhattanLength() >= slop)
				{
					m_panMoved = true;
					m_panTap.invalidate();
				}
				if (m_panMoved && position != m_last)
				{
					emitStep(Kind::Pan, m_last, position);
					m_last = position;
				}
				if (released)
				{
					if (!m_panMoved && m_touchTime.elapsed() <= doubleClickMs)
					{
						if (m_panTap.isValid() && m_panTap.elapsed() <= doubleClickMs &&
							(position - m_previousPanTap).manhattanLength() < slop)
						{
							emitStep(Kind::FitPage, position, position);
							m_panTap.invalidate();
						}
						else
						{
							m_previousPanTap = position;
							m_panTap.start();
						}
					}
					else
						m_panTap.invalidate();
					m_owner = Owner::Blocked;
				}
			}
			else if (m_owner == Owner::Pending)
			{
				if (!released && (position - m_start).manhattanLength() >= slop)
				{
					m_tap.invalidate();
					m_owner = Owner::Editing;
					emitStep(Kind::Press, m_start, m_start);
					emitStep(Kind::Move, m_last, position);
					m_last = position;
				}
				else if (released)
				{
					const bool doubleTap = m_tap.isValid() && m_tap.elapsed() <= doubleClickMs &&
						(position - m_previousTap).manhattanLength() < slop;
					emitStep(doubleTap ? Kind::DoubleClick : Kind::Press, m_start, m_start);
					emitStep(Kind::Release, position, position);
					if (doubleTap)
						m_tap.invalidate();
					else
					{
						m_previousTap = position;
						m_tap.start();
					}
					m_owner = Owner::Blocked;
				}
			}
			else if (m_owner == Owner::Editing)
			{
				if (released)
				{
					emitStep(Kind::Release, position, position);
					m_owner = Owner::Blocked;
				}
				else
					emitStep(Kind::Move, m_last, position);
				m_last = position;
			}
		}
		if (event.type() == QEvent::TouchEnd || active.isEmpty())
			reset();
	}

private:
	enum class Owner { Idle, Pending, Panning, Editing, Pinching, Blocked };
	void reset() { m_owner = Owner::Idle; m_first = m_second = -1; m_distance = 0; m_panMoved = false; }
	Owner m_owner {Owner::Idle};
	int m_first {-1};
	int m_second {-1};
	QPointF m_start, m_last, m_previousTap, m_previousPanTap;
	double m_distance {0};
	QElapsedTimer m_tap, m_panTap, m_touchTime;
	bool m_panMoved {false};
};

#endif
