/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblegaptool.cpp - InDesign's Gap tool (2026-12-24, interface list item 59)
 ***************************************************************************/

#include "scrimblegaptool.h"

#include <QCursor>
#include <QMouseEvent>
#include <QToolTip>
#include <QtGlobal>

#include "appmodes.h"
#include "canvas.h"
#include "pageitem.h"
#include "scribus.h"
#include "scribusdoc.h"
#include "scribusview.h"
#include "selection.h"
#include "undomanager.h"
#include "undotransaction.h"

namespace
{
	const double smallest = 4.0; // points: no object is squeezed below this
	const double near = 1.5;     // points: edges this close share the gap

	QRectF placeOf(const PageItem* item)
	{
		return QRectF(item->xPos(), item->yPos(), item->width(), item->height());
	}
}

ScrimbleGapTool::ScrimbleGapTool(ScribusMainWindow* mw, QObject* parent)
	: QObject(parent),
	  m_ScMW(mw)
{
}

void ScrimbleGapTool::setActive(bool active)
{
	if (m_active == active)
		return;
	if (!active)
	{
		shift(0.0);
		m_before.clear();
		m_after.clear();
	}
	m_active = active;
	if (!m_ScMW->HaveDoc || !m_ScMW->view)
		return;
	if (active)
	{
		m_ScMW->view->m_canvas->installEventFilter(this);
		m_ScMW->view->m_canvas->setCursor(Qt::SizeAllCursor);
	}
	else
	{
		m_ScMW->view->m_canvas->removeEventFilter(this);
		m_ScMW->view->m_canvas->unsetCursor();
	}
}

bool ScrimbleGapTool::stillThere() const
{
	if (!m_doc || !m_ScMW->HaveDoc || m_ScMW->doc != m_doc.data())
		return false;
	for (const QList<Part>* side : { &m_before, &m_after })
	{
		for (const Part& part : *side)
		{
			if (!m_doc->Items->contains(part.item))
				return false;
		}
	}
	return true;
}

// Finds the space under the finger and what borders on it.
bool ScrimbleGapTool::pick(const QPointF& at, bool nearestOnly)
{
	m_before.clear();
	m_after.clear();
	QList<PageItem*> usable;
	for (PageItem* item : std::as_const(*m_doc->Items))
	{
		// Groups, lines and turned objects are left alone: resizing them does not keep their edges.
		if (item->isGroup() || item->isLine() || item->locked() || item->rotation() != 0.0 || item->OwnPage != m_doc->currentPageNumber())
			continue;
		if (!m_doc->layerVisible(item->m_layerID) || m_doc->layerLocked(item->m_layerID))
			continue;
		usable.append(item);
	}

	double best = -1.0;
	for (const bool sideways : { true, false })
	{
		auto low = [sideways](const QRectF& r) { return sideways ? r.left() : r.top(); };
		auto high = [sideways](const QRectF& r) { return sideways ? r.right() : r.bottom(); };
		auto covers = [sideways, at](const QRectF& r) {
			return sideways ? (at.y() >= r.top() && at.y() <= r.bottom()) : (at.x() >= r.left() && at.x() <= r.right());
		};
		const double here = sideways ? at.x() : at.y();
		PageItem* before = nullptr;
		PageItem* after = nullptr;
		for (PageItem* item : std::as_const(usable))
		{
			const QRectF r = placeOf(item);
			if (!covers(r))
				continue;
			if (high(r) <= here + near && (!before || high(r) > high(placeOf(before))))
				before = item;
			else if (low(r) >= here - near && (!after || low(r) < low(placeOf(after))))
				after = item;
		}
		if (!before || !after)
			continue;
		const double gap = low(placeOf(after)) - high(placeOf(before));
		if (gap < 0.0 || (best >= 0.0 && gap >= best))
			continue;
		best = gap;
		m_sideways = sideways;
		m_before = { Part { before, placeOf(before) } };
		m_after = { Part { after, placeOf(after) } };
	}
	if (best < 0.0)
		return false;
	if (nearestOnly)
		return true;

	// The others that line up with the same two edges, in the same row or column.
	const QRectF span = m_before.first().was.united(m_after.first().was);
	const double firstEdge = m_sideways ? m_before.first().was.right() : m_before.first().was.bottom();
	const double secondEdge = m_sideways ? m_after.first().was.left() : m_after.first().was.top();
	for (PageItem* item : std::as_const(usable))
	{
		const QRectF r = placeOf(item);
		const bool alongside = m_sideways ? (r.bottom() > span.top() && r.top() < span.bottom())
										  : (r.right() > span.left() && r.left() < span.right());
		if (!alongside || item == m_before.first().item || item == m_after.first().item)
			continue;
		if (qAbs((m_sideways ? r.right() : r.bottom()) - firstEdge) <= near)
			m_before.append(Part { item, r });
		else if (qAbs((m_sideways ? r.left() : r.top()) - secondEdge) <= near)
			m_after.append(Part { item, r });
	}
	return true;
}

void ScrimbleGapTool::shift(double distance)
{
	if ((m_before.isEmpty() && m_after.isEmpty()) || !stillThere())
		return;
	for (const Part& part : std::as_const(m_before))
	{
		const double w = part.was.width() + (m_sideways ? distance : 0.0);
		const double h = part.was.height() + (m_sideways ? 0.0 : distance);
		m_doc->sizeItem(w, h, part.item, false, true, false);
		part.item->update();
	}
	for (const Part& part : std::as_const(m_after))
	{
		const double x = part.was.x() + (m_sideways ? distance : 0.0);
		const double y = part.was.y() + (m_sideways ? 0.0 : distance);
		m_doc->moveItem(x - part.item->xPos(), y - part.item->yPos(), part.item);
		const double w = part.was.width() - (m_sideways ? distance : 0.0);
		const double h = part.was.height() - (m_sideways ? 0.0 : distance);
		m_doc->sizeItem(w, h, part.item, false, true, false);
		part.item->update();
	}
	m_distance = distance;
	m_doc->regionsChanged()->update(QRectF());
}

bool ScrimbleGapTool::eventFilter(QObject* watched, QEvent* event)
{
	if (!m_active || !m_ScMW->HaveDoc || !m_ScMW->view || watched != m_ScMW->view->m_canvas)
		return QObject::eventFilter(watched, event);

	if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonDblClick)
	{
		auto* mouse = static_cast<QMouseEvent*>(event);
		if (mouse->button() != Qt::LeftButton)
			return false;
		m_doc = m_ScMW->doc;
		if (m_doc->appMode != modeNormal)
			return false;
		const FPoint at = m_ScMW->view->m_canvas->globalToCanvas(mouse->globalPosition());
		m_start = QPointF(at.x(), at.y());
		m_distance = 0.0;
		if (!pick(m_start, mouse->modifiers() & Qt::ShiftModifier))
			QToolTip::showText(QCursor::pos(), tr("Drag the space between two objects"));
		else
			m_ScMW->view->deselectItems(true);
		return true;
	}
	if (event->type() == QEvent::MouseMove)
	{
		auto* mouse = static_cast<QMouseEvent*>(event);
		if (!(mouse->buttons() & Qt::LeftButton) || m_before.isEmpty() || !stillThere())
			return false;
		const FPoint at = m_ScMW->view->m_canvas->globalToCanvas(mouse->globalPosition());
		double distance = m_sideways ? at.x() - m_start.x() : at.y() - m_start.y();
		for (const Part& part : std::as_const(m_before))
			distance = qMax(distance, smallest - (m_sideways ? part.was.width() : part.was.height()));
		for (const Part& part : std::as_const(m_after))
			distance = qMin(distance, (m_sideways ? part.was.width() : part.was.height()) - smallest);
		// Undo records the whole drag when it ends, not every step of it.
		const bool recording = UndoManager::undoEnabled();
		if (recording)
			UndoManager::instance()->setUndoEnabled(false);
		shift(distance);
		if (recording)
			UndoManager::instance()->setUndoEnabled(true);
		return true;
	}
	if (event->type() == QEvent::MouseButtonRelease)
	{
		if (static_cast<QMouseEvent*>(event)->button() != Qt::LeftButton)
			return false;
		if (!m_before.isEmpty() && stillThere() && !qFuzzyIsNull(m_distance))
		{
			const double distance = m_distance;
			const bool recording = UndoManager::undoEnabled();
			if (recording)
				UndoManager::instance()->setUndoEnabled(false);
			shift(0.0);
			if (recording)
				UndoManager::instance()->setUndoEnabled(true);
			// Done once more, recorded: sizeItem() keeps each object's old and new place and size.
			UndoTransaction transaction;
			if (recording)
				transaction = UndoManager::instance()->beginTransaction(Um::Selection, Um::IGroup, tr("Move Gap"), QString(), Um::IMove);
			shift(distance);
			for (const QList<Part>* side : { &m_before, &m_after })
			{
				for (const Part& part : *side)
					m_doc->setRedrawBounding(part.item);
			}
			if (transaction)
				transaction.commit();
			m_doc->changed();
			m_doc->changedPagePreview();
		}
		m_before.clear();
		m_after.clear();
		return true;
	}
	return QObject::eventFilter(watched, event);
}
