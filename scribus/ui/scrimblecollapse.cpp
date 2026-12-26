/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblecollapse.cpp - collapsing and hiding panels as in InDesign
    (SCRIMBLE 2026-12-25)
 ***************************************************************************/

#include "scrimblecollapse.h"

#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QEvent>
#include <functional>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QTextEdit>
#include <QTimer>
#include <QToolBar> // SCRIMBLE 2026-12-26
#include <QToolButton> // SCRIMBLE 2026-12-26

#include "appmodes.h"
#include "prefscontext.h"
#include "prefsfile.h"
#include "prefsmanager.h"
#include "scribus.h"
#include "scribusdoc.h"
#include "scribusview.h"
#include "ui/scrimblecontrolpanel.h"
#include "ui/scrimblepanelstrip.h"
#include "ui/scrimbletoolbox.h"
#include "ui/scrimbleworkspace.h"

namespace
{
	const char* prefsContextName = "scrimble";
	const char* prefsAutoCollapse = "autoCollapseIconPanels";
	const char* prefsAutoShow = "autoShowHiddenPanels";

	PrefsContext* scrimbleContext()
	{
		PrefsFile* prefsFile = PrefsManager::instance().prefsFile;
		return prefsFile ? prefsFile->getContext(prefsContextName) : nullptr;
	}

	void writePrefs()
	{
		if (PrefsFile* prefsFile = PrefsManager::instance().prefsFile)
			prefsFile->write(); // at once: Android can end the app without Scribus's shutdown
	}
}

QIcon ScrimbleCollapse::doubleArrowIcon(Qt::ArrowType direction)
{
	const int size = 32; // drawn large, scaled down by the button
	QPixmap pix(size, size);
	pix.fill(Qt::transparent);
	QPainter p(&pix);
	p.setRenderHint(QPainter::Antialiasing, true);
	const QColor ink = ScrimbleWorkspace::isEnabled() ? ScrimbleWorkspace::textColor() : QColor(0x30, 0x30, 0x30);
	p.setPen(QPen(ink, 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
	p.setBrush(Qt::NoBrush);
	// Two chevrons pointing right, turned for the other directions.
	p.translate(size / 2.0, size / 2.0);
	switch (direction)
	{
	case Qt::LeftArrow: p.rotate(180); break;
	case Qt::UpArrow: p.rotate(-90); break;
	case Qt::DownArrow: p.rotate(90); break;
	default: break;
	}
	for (double x : { -8.0, 2.0 })
	{
		QPainterPath chevron;
		chevron.moveTo(x, -7);
		chevron.lineTo(x + 6, 0);
		chevron.lineTo(x, 7);
		p.drawPath(chevron);
	}
	p.end();
	return QIcon(pix);
}

QIcon ScrimbleCollapse::hideToEdgeIcon(Qt::ArrowType direction)
{
	// SCRIMBLE 2026-12-26: |<< (pointing at the edge the thing goes to).
	const int size = 32;
	QPixmap pix(size, size);
	pix.fill(Qt::transparent);
	QPainter p(&pix);
	p.setRenderHint(QPainter::Antialiasing, true);
	const QColor ink = ScrimbleWorkspace::isEnabled() ? ScrimbleWorkspace::textColor() : QColor(0x30, 0x30, 0x30);
	p.setPen(QPen(ink, 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
	p.translate(size / 2.0, size / 2.0);
	switch (direction) // drawn pointing left
	{
	case Qt::RightArrow: p.rotate(180); break;
	case Qt::UpArrow: p.rotate(90); break;
	case Qt::DownArrow: p.rotate(-90); break;
	default: break;
	}
	p.drawLine(QPointF(-11, -9), QPointF(-11, 9));
	for (double x : { -3.0, 6.0 })
	{
		QPainterPath chevron;
		chevron.moveTo(x, -7);
		chevron.lineTo(x - 6, 0);
		chevron.lineTo(x, 7);
		p.drawPath(chevron);
	}
	p.end();
	return QIcon(pix);
}

QIcon ScrimbleCollapse::minimizeIcon(bool minimized)
{
	// SCRIMBLE 2026-12-26: a bar along the bottom (Minimize), or a box (Restore), as window buttons draw them.
	const int size = 32;
	QPixmap pix(size, size);
	pix.fill(Qt::transparent);
	QPainter p(&pix);
	p.setRenderHint(QPainter::Antialiasing, true);
	const QColor ink = ScrimbleWorkspace::isEnabled() ? ScrimbleWorkspace::textColor() : QColor(0x30, 0x30, 0x30);
	p.setPen(QPen(ink, 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
	if (minimized)
		p.drawRect(QRectF(8, 9, 16, 14));
	else
		p.drawLine(QPointF(8, 23), QPointF(24, 23));
	p.end();
	return QIcon(pix);
}


bool ScrimbleCollapse::autoCollapseIconPanels()
{
	PrefsContext* context = scrimbleContext();
	return context ? context->getBool(prefsAutoCollapse, false) : false;
}

void ScrimbleCollapse::setAutoCollapseIconPanels(bool on)
{
	if (PrefsContext* context = scrimbleContext())
	{
		context->set(prefsAutoCollapse, on);
		writePrefs();
	}
}

bool ScrimbleCollapse::autoShowHiddenPanels()
{
	PrefsContext* context = scrimbleContext();
	return context ? context->getBool(prefsAutoShow, true) : true;
}

void ScrimbleCollapse::setAutoShowHiddenPanels(bool on)
{
	if (PrefsContext* context = scrimbleContext())
	{
		context->set(prefsAutoShow, on);
		writePrefs();
	}
}

// SCRIMBLE 2026-12-26: replaced by the touch-first version below (owner: "This is supposed to be mobile.").
#if 0
// ---------------------------------------------------------------------------

/// The thin grey strip at a side of the window while panels are hidden: a tap shows that side's panels for a moment.
class ScrimbleEdgeStrip : public QWidget
{
public:
	ScrimbleEdgeStrip(QWidget* parent, Qt::Orientation orientation, std::function<void()> tapped)
		: QWidget(parent),
		  m_orientation(orientation),
		  m_tapped(std::move(tapped))
	{
		setAttribute(Qt::WA_NoSystemBackground, true);
		setCursor(Qt::PointingHandCursor);
		hide();
	}

	static int thickness() { return ScrimbleWorkspace::isPhone() ? 12 : 8; }

protected:
	void paintEvent(QPaintEvent*) override
	{
		QPainter p(this);
		QColor band = ScrimbleWorkspace::isEnabled() ? ScrimbleWorkspace::chromeColor() : QColor(0x80, 0x80, 0x80);
		band.setAlpha(210);
		p.fillRect(rect(), band);
		// A short grip line in the middle, so the strip reads as something to tap.
		QColor line = ScrimbleWorkspace::isEnabled() ? ScrimbleWorkspace::textColor() : QColor(0x30, 0x30, 0x30);
		line.setAlpha(170);
		p.setPen(QPen(line, 2, Qt::SolidLine, Qt::RoundCap));
		if (m_orientation == Qt::Vertical)
			p.drawLine(width() / 2, height() / 2 - 20, width() / 2, height() / 2 + 20);
		else
			p.drawLine(width() / 2 - 20, height() / 2, width() / 2 + 20, height() / 2);
	}

	void mousePressEvent(QMouseEvent* event) override { event->accept(); }

	void mouseReleaseEvent(QMouseEvent* event) override
	{
		event->accept();
		if (rect().contains(event->position().toPoint()) && m_tapped)
			m_tapped();
	}

private:
	Qt::Orientation m_orientation;
	std::function<void()> m_tapped;
};
#endif
// SCRIMBLE 2026-12-26: replaced by the touch-first version below (owner: "This is supposed to be mobile.").
#if 0
// ---------------------------------------------------------------------------

ScrimblePanelVisibility::ScrimblePanelVisibility(ScribusMainWindow* mw)
	: QObject(mw),
	  m_ScMW(mw)
{
	m_left = new ScrimbleEdgeStrip(mw, Qt::Vertical, [this]() {
		if (m_shownForAMoment.isEmpty() && !m_panelsShownForAMoment)
			showSideForAMoment(Side::Left);
		else
			hideSidesShownForAMoment();
	});
	m_right = new ScrimbleEdgeStrip(mw, Qt::Vertical, [this]() {
		if (m_shownForAMoment.isEmpty() && !m_panelsShownForAMoment)
			showSideForAMoment(Side::Right);
		else
			hideSidesShownForAMoment();
	});
	m_top = new ScrimbleEdgeStrip(mw, Qt::Horizontal, [this]() {
		if (m_shownForAMoment.isEmpty() && !m_panelsShownForAMoment)
			showSideForAMoment(Side::Top);
		else
			hideSidesShownForAMoment();
	});
	m_left->setToolTip(tr("Show the Tools panel"));
	m_right->setToolTip(tr("Show the panels"));
	m_top->setToolTip(tr("Show the Control panel"));
	mw->installEventFilter(this);
	qApp->installEventFilter(this);
}
#endif

// SCRIMBLE 2026-12-26 -------------------------------------------------------
// Touch first: a finger-sized tab at the edge of the window for each hidden side.

namespace
{
	QToolButton* makeRestoreTab(QWidget* parent, Qt::ArrowType direction)
	{
		auto* tab = new QToolButton(parent);
		tab->setObjectName(QStringLiteral("ScrimbleRestoreTab"));
		tab->setIcon(ScrimbleCollapse::doubleArrowIcon(direction));
		const int touch = ScrimbleWorkspace::touchSize();
		tab->setIconSize(QSize(touch / 2, touch / 2));
		const QColor back = ScrimbleWorkspace::isEnabled() ? ScrimbleWorkspace::chromeColor() : QColor(0xd6, 0xd6, 0xd6);
		const QColor edge = ScrimbleWorkspace::isEnabled() ? ScrimbleWorkspace::textColor() : QColor(0x30, 0x30, 0x30);
		tab->setStyleSheet(QString("QToolButton#ScrimbleRestoreTab { background: %1; border: 1px solid %2; border-radius: 6px;"
								   " min-width: 0px; min-height: 0px; padding: 0px; }")
						   .arg(back.name(), edge.name()));
		tab->hide();
		return tab;
	}
}

ScrimblePanelVisibility::ScrimblePanelVisibility(ScribusMainWindow* mw)
	: QObject(mw),
	  m_ScMW(mw)
{
	m_leftTab = makeRestoreTab(mw, Qt::RightArrow);
	m_rightTab = makeRestoreTab(mw, Qt::LeftArrow);
	m_topTab = makeRestoreTab(mw, Qt::DownArrow);
	connect(m_leftTab, &QToolButton::clicked, this, [this]() { showSide(Side::Left); });
	connect(m_rightTab, &QToolButton::clicked, this, [this]() { showSide(Side::Right); });
	connect(m_topTab, &QToolButton::clicked, this, [this]() { showSide(Side::Top); });
	m_leftTab->setToolTip(tr("Show Tools Panel"));
	m_rightTab->setToolTip(tr("Show Panels"));
	m_topTab->setToolTip(tr("Show Control Panel"));
	// However a side was hidden or shown (its button, Tab, the Window menu, a workspace), its tab follows.
	for (QToolBar* bar : { static_cast<QToolBar*>(mw->scrimbleToolbox), static_cast<QToolBar*>(mw->controlPanel),
						   static_cast<QToolBar*>(mw->scrimblePanelStrip) })
	{
		if (bar)
			connect(bar, &QToolBar::visibilityChanged, this, [this]() { QTimer::singleShot(0, this, [this]() { updateTabs(); }); });
	}
	mw->installEventFilter(this);
	qApp->installEventFilter(this);
}

bool ScrimblePanelVisibility::sideHidden(Side side) const
{
	QWidget* bar = nullptr;
	switch (side)
	{
	case Side::Left: bar = m_ScMW->scrimbleToolbox; break;
	case Side::Right: bar = m_ScMW->scrimblePanelStrip; break;
	case Side::Top: bar = m_ScMW->controlPanel; break;
	}
	return bar != nullptr && bar->isHidden();
}

void ScrimblePanelVisibility::hideSide(Side side)
{
	switch (side)
	{
	case Side::Left:
		if (m_ScMW->scrimbleToolbox)
			m_ScMW->scrimbleToolbox->hide();
		break;
	case Side::Top:
		if (m_ScMW->controlPanel)
			m_ScMW->controlPanel->hide();
		break;
	case Side::Right:
		if (m_ScMW->scrimblePanelStrip && !m_ScMW->scrimblePanelStrip->isHidden())
		{
			m_ScMW->scrimblePanelStrip->hideForTab(); // its open panels go too, and come back with it
			m_ScMW->scrimblePanelStrip->hide();
		}
		break;
	}
	updateTabs();
}

void ScrimblePanelVisibility::showSide(Side side)
{
	switch (side)
	{
	case Side::Left:
		if (m_ScMW->scrimbleToolbox)
			m_ScMW->scrimbleToolbox->show();
		break;
	case Side::Top:
		if (m_ScMW->controlPanel)
			m_ScMW->controlPanel->show();
		break;
	case Side::Right:
		if (m_ScMW->scrimblePanelStrip && m_ScMW->scrimblePanelStrip->isHidden())
		{
			m_ScMW->scrimblePanelStrip->show();
			m_ScMW->scrimblePanelStrip->showAfterTab();
		}
		break;
	}
	updateTabs();
}

void ScrimblePanelVisibility::updateTabs()
{
	const bool left = sideHidden(Side::Left);
	const bool right = sideHidden(Side::Right);
	const bool top = sideHidden(Side::Top);
	m_leftTab->setVisible(left);
	m_rightTab->setVisible(right);
	m_topTab->setVisible(top);
	// Everything shown again one side at a time: the next Tab hides again.
	if (!left && !right && !top)
		m_hidden = false;
	// The tool bars change size once the main window has laid them out again.
	QTimer::singleShot(0, this, [this]() { placeTabs(); });
}

void ScrimblePanelVisibility::placeTabs()
{
	QWidget* central = m_ScMW->centralWidget();
	if (central == nullptr)
		return;
	const QRect area = central->geometry(); // in the main window, between the tool bars
	const int touch = ScrimbleWorkspace::touchSize();
	const int longSide = touch * 2;
	// Near the top of each side, where the hidden thing was; the top one sits left of centre, clear of the
	// side tabs.
	m_leftTab->setGeometry(area.left(), area.top() + touch / 2, touch, longSide);
	m_rightTab->setGeometry(area.right() + 1 - touch, area.top() + touch / 2, touch, longSide);
	m_topTab->setGeometry(area.left() + area.width() / 2 - longSide / 2, area.top(), longSide, touch);
	for (QToolButton* tab : { m_leftTab, m_rightTab, m_topTab })
	{
		if (tab->isVisible())
			tab->raise();
	}
}


void ScrimblePanelVisibility::toggleAllPanels()
{
	if (m_hidden)
		showPanels();
	else
		hidePanels(true);
}

void ScrimblePanelVisibility::togglePanelsExceptToolsAndControl()
{
	if (m_hidden)
		showPanels();
	else
		hidePanels(false);
}

// SCRIMBLE 2026-12-26: replaced by the touch-first version below (owner: "This is supposed to be mobile.").
#if 0
void ScrimblePanelVisibility::hidePanels(bool toolsAndControlToo)
{
	ScrimblePanelStrip* strip = m_ScMW->scrimblePanelStrip;
	m_hadStrip = strip && strip->isVisible();
	if (strip)
	{
		strip->hideForTab(); // closes every open panel and remembers which
		strip->hide();
	}
	m_hadToolbox = false;
	m_hadControl = false;
	if (toolsAndControlToo)
	{
		if (m_ScMW->scrimbleToolbox && m_ScMW->scrimbleToolbox->isVisible())
		{
			m_hadToolbox = true;
			m_ScMW->scrimbleToolbox->hide();
		}
		if (m_ScMW->controlPanel && m_ScMW->controlPanel->isVisible())
		{
			m_hadControl = true;
			m_ScMW->controlPanel->hide();
		}
	}
	m_toolsAndControlHidden = toolsAndControlToo;
	m_hidden = true;
	updateStrips();
}

void ScrimblePanelVisibility::showPanels()
{
	// Whatever a side strip showed for a moment stays; the rest comes back.
	m_shownForAMoment.clear();
	ScrimblePanelStrip* strip = m_ScMW->scrimblePanelStrip;
	if (strip && (m_hadStrip || m_panelsShownForAMoment))
	{
		strip->show();
		if (!m_panelsShownForAMoment)
			strip->showAfterTab();
	}
	m_panelsShownForAMoment = false;
	if (m_hadToolbox && m_ScMW->scrimbleToolbox)
		m_ScMW->scrimbleToolbox->show();
	if (m_hadControl && m_ScMW->controlPanel)
		m_ScMW->controlPanel->show();
	m_hidden = false;
	m_toolsAndControlHidden = false;
	updateStrips();
}

void ScrimblePanelVisibility::showSideForAMoment(Side side)
{
	switch (side)
	{
	case Side::Left:
		if (m_hadToolbox && m_ScMW->scrimbleToolbox)
		{
			m_ScMW->scrimbleToolbox->show();
			m_shownForAMoment << QPointer<QWidget>(m_ScMW->scrimbleToolbox);
		}
		break;
	case Side::Top:
		if (m_hadControl && m_ScMW->controlPanel)
		{
			m_ScMW->controlPanel->show();
			m_shownForAMoment << QPointer<QWidget>(m_ScMW->controlPanel);
		}
		break;
	case Side::Right:
		if (m_hadStrip && m_ScMW->scrimblePanelStrip)
		{
			m_ScMW->scrimblePanelStrip->show();
			m_ScMW->scrimblePanelStrip->showAfterTab();
			m_panelsShownForAMoment = true;
		}
		break;
	}
	// The strips step aside while something is out for a moment (they would sit on its edge); a tap on the page
	// puts it away and brings them back.
	if (!m_shownForAMoment.isEmpty() || m_panelsShownForAMoment)
	{
		for (ScrimbleEdgeStrip* strip : { m_left, m_right, m_top })
			strip->hide();
	}
}

void ScrimblePanelVisibility::hideSidesShownForAMoment()
{
	for (const QPointer<QWidget>& widget : std::as_const(m_shownForAMoment))
	{
		if (widget)
			widget->hide();
	}
	m_shownForAMoment.clear();
	if (m_panelsShownForAMoment && m_ScMW->scrimblePanelStrip)
	{
		m_ScMW->scrimblePanelStrip->hideForTab(); // remembers what is open now, for the next time
		m_ScMW->scrimblePanelStrip->hide();
	}
	m_panelsShownForAMoment = false;
	if (m_hidden)
		updateStrips();
}

void ScrimblePanelVisibility::updateStrips()
{
	const bool autoShow = m_hidden && ScrimbleCollapse::autoShowHiddenPanels();
	m_left->setVisible(autoShow && m_toolsAndControlHidden && m_hadToolbox);
	m_right->setVisible(autoShow && m_hadStrip);
	m_top->setVisible(autoShow && m_toolsAndControlHidden && m_hadControl);
	// The tool bars change size once the main window has laid them out again.
	QTimer::singleShot(0, this, [this]() { placeStrips(); });
}

void ScrimblePanelVisibility::placeStrips()
{
	QWidget* central = m_ScMW->centralWidget();
	if (central == nullptr)
		return;
	const QRect area = central->geometry(); // in the main window, between the tool bars
	const int t = ScrimbleEdgeStrip::thickness();
	m_left->setGeometry(area.left(), area.top(), t, area.height());
	m_right->setGeometry(area.right() + 1 - t, area.top(), t, area.height());
	m_top->setGeometry(area.left() + t, area.top(), qMax(0, area.width() - 2 * t), t);
	for (ScrimbleEdgeStrip* strip : { m_left, m_right, m_top })
	{
		if (strip->isVisible())
			strip->raise();
	}
}
#endif

void ScrimblePanelVisibility::hidePanels(bool toolsAndControlToo)
{
	// SCRIMBLE 2026-12-26: as before, but the restore tabs replace the thin strips.
	ScrimblePanelStrip* strip = m_ScMW->scrimblePanelStrip;
	m_hadStrip = strip && !strip->isHidden();
	if (m_hadStrip)
		hideSide(Side::Right);
	m_hadToolbox = false;
	m_hadControl = false;
	if (toolsAndControlToo)
	{
		m_hadToolbox = m_ScMW->scrimbleToolbox && !m_ScMW->scrimbleToolbox->isHidden();
		m_hadControl = m_ScMW->controlPanel && !m_ScMW->controlPanel->isHidden();
		if (m_hadToolbox)
			hideSide(Side::Left);
		if (m_hadControl)
			hideSide(Side::Top);
	}
	m_toolsAndControlHidden = toolsAndControlToo;
	m_hidden = m_hadStrip || m_hadToolbox || m_hadControl;
	updateTabs();
}

void ScrimblePanelVisibility::showPanels()
{
	if (m_hadStrip)
		showSide(Side::Right);
	if (m_hadToolbox)
		showSide(Side::Left);
	if (m_hadControl)
		showSide(Side::Top);
	m_hidden = false;
	m_toolsAndControlHidden = false;
	updateTabs();
}


bool ScrimblePanelVisibility::tabIsForText() const
{
	if (QApplication::activeModalWidget() || QApplication::activePopupWidget())
		return true;
	if (QWidget* focus = QApplication::focusWidget())
	{
		if (focus->window() != m_ScMW) // a window of its own (dialog, floating panel) keeps Tab
			return true;
		if (qobject_cast<QLineEdit*>(focus) || qobject_cast<QAbstractSpinBox*>(focus) || qobject_cast<QTextEdit*>(focus)
			|| qobject_cast<QPlainTextEdit*>(focus) || qobject_cast<QAbstractItemView*>(focus))
			return true;
		if (auto* combo = qobject_cast<QComboBox*>(focus); combo && combo->isEditable())
			return true;
	}
	// Typing in a text frame or a table, or placing several pictures (Tab picks the next one): Tab is Scribus's.
	if (m_ScMW->HaveDoc && m_ScMW->doc)
	{
		const int mode = m_ScMW->doc->appMode;
		if (mode == modeEdit || mode == modeEditTable || mode == modeImportImage)
			return true;
	}
	return false;
}

bool ScrimblePanelVisibility::isOnThePage(QObject* watched) const
{
	if (!m_ScMW->HaveDoc || m_ScMW->view == nullptr)
		return false;
	auto* widget = qobject_cast<QWidget*>(watched);
	if (widget == nullptr)
		return false;
	return widget == m_ScMW->view || m_ScMW->view->isAncestorOf(widget);
}

// SCRIMBLE 2026-12-26: replaced by the touch-first version below (owner: "This is supposed to be mobile.").
#if 0
bool ScrimblePanelVisibility::eventFilter(QObject* watched, QEvent* event)
{
	switch (event->type())
	{
	case QEvent::KeyPress:
	{
		auto* key = static_cast<QKeyEvent*>(event);
		if ((key->key() != Qt::Key_Tab && key->key() != Qt::Key_Backtab) || key->isAutoRepeat())
			break;
		auto* widget = qobject_cast<QWidget*>(watched);
		if (widget == nullptr || widget->window() != m_ScMW || tabIsForText())
			break;
		const Qt::KeyboardModifiers mods = key->modifiers() & ~Qt::KeypadModifier;
		if (key->key() == Qt::Key_Tab && mods == Qt::NoModifier)
			toggleAllPanels();
		else if (key->key() == Qt::Key_Backtab || (key->key() == Qt::Key_Tab && mods == Qt::ShiftModifier))
			togglePanelsExceptToolsAndControl();
		else
			break;
		return true;
	}
	case QEvent::MouseButtonPress:
	case QEvent::TouchBegin:
		if (!isOnThePage(watched))
			break;
		// A tap on the page puts away what a side strip showed for a moment ...
		if (!m_shownForAMoment.isEmpty() || m_panelsShownForAMoment)
			QTimer::singleShot(0, this, [this]() { hideSidesShownForAMoment(); });
		// ... and, with Auto-Collapse Icon Panels, a panel opened from its icon.
		else if (!m_hidden && ScrimbleCollapse::autoCollapseIconPanels() && m_ScMW->scrimblePanelStrip
				 && m_ScMW->scrimblePanelStrip->hasPanelOpenFromIcon())
			QTimer::singleShot(0, this, [this]() {
				if (m_ScMW->scrimblePanelStrip)
					m_ScMW->scrimblePanelStrip->collapseToIcons();
			});
		break;
	case QEvent::Resize:
	case QEvent::LayoutRequest:
		if (watched == m_ScMW && m_hidden)
			QTimer::singleShot(0, this, [this]() { placeStrips(); });
		break;
	default:
		break;
	}
	return QObject::eventFilter(watched, event);
}
#endif

bool ScrimblePanelVisibility::eventFilter(QObject* watched, QEvent* event)
{
	// SCRIMBLE 2026-12-26: keys are extras; the restore tabs and hide buttons are the way in by touch.
	switch (event->type())
	{
	case QEvent::KeyPress:
	{
		auto* key = static_cast<QKeyEvent*>(event);
		if ((key->key() != Qt::Key_Tab && key->key() != Qt::Key_Backtab) || key->isAutoRepeat())
			break;
		auto* widget = qobject_cast<QWidget*>(watched);
		if (widget == nullptr || widget->window() != m_ScMW || tabIsForText())
			break;
		const Qt::KeyboardModifiers mods = key->modifiers() & ~Qt::KeypadModifier;
		if (key->key() == Qt::Key_Tab && mods == Qt::NoModifier)
			toggleAllPanels();
		else if (key->key() == Qt::Key_Backtab || (key->key() == Qt::Key_Tab && mods == Qt::ShiftModifier))
			togglePanelsExceptToolsAndControl();
		else
			break;
		return true;
	}
	case QEvent::MouseButtonPress:
	case QEvent::TouchBegin:
		// Auto-Collapse Icon Panels: a tap on the page closes a panel opened from its icon.
		if (isOnThePage(watched) && ScrimbleCollapse::autoCollapseIconPanels() && m_ScMW->scrimblePanelStrip
			&& m_ScMW->scrimblePanelStrip->hasPanelOpenFromIcon())
			QTimer::singleShot(0, this, [this]() {
				if (m_ScMW->scrimblePanelStrip)
					m_ScMW->scrimblePanelStrip->collapseToIcons();
			});
		break;
	case QEvent::Resize:
	case QEvent::LayoutRequest:
		if (watched == m_ScMW && (m_leftTab->isVisible() || m_rightTab->isVisible() || m_topTab->isVisible()))
			QTimer::singleShot(0, this, [this]() { placeTabs(); });
		break;
	default:
		break;
	}
	return QObject::eventFilter(watched, event);
}

