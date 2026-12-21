/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbletoolbox.cpp - InDesign-style toolbox (ANDROID PORT 2026-12-21)
 ***************************************************************************/

#include "scrimbletoolbox.h"

#include <QAction>
#include <QEvent>
#include <QGridLayout>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QStyle>

#include "commonstrings.h"
#include "pageitem.h"
#include "sccolorengine.h"
#include "scraction.h"
#include "scribus.h"
#include "scribusdoc.h"
#include "selection.h"
#include "ui/scrimbleworkspace.h"

// ---------------------------------------------------------------------------
// ScrimbleToolButton

ScrimbleToolButton::ScrimbleToolButton(const QList<QAction*>& tools, QWidget* parent)
	: QToolButton(parent)
{
	for (QAction* tool : tools)
	{
		if (tool != nullptr)
			m_tools << tool;
	}
	setAutoRaise(true);
	setCheckable(true);
	setToolButtonStyle(Qt::ToolButtonIconOnly);
	const int iconSize = style()->pixelMetric(QStyle::PM_ToolBarIconSize, nullptr, this);
	setIconSize(QSize(iconSize, iconSize));

	// More than one tool, or a tool with its own menu (the shape picker): press and hold opens them.
	const bool hasFlyout = (m_tools.count() > 1) || (!m_tools.isEmpty() && m_tools.first()->menu() != nullptr);
	if (hasFlyout)
	{
		m_flyout = new QMenu(this);
		for (QAction* tool : std::as_const(m_tools))
			m_flyout->addAction(tool); // a tool with its own menu shows as a submenu
		setMenu(m_flyout);
		setPopupMode(QToolButton::DelayedPopup);
	}

	for (QAction* tool : std::as_const(m_tools))
	{
		connect(tool, &QAction::toggled, this, [this, tool](bool on) {
			if (on)
				setCurrentTool(tool); // the picked tool takes the button's place, as in InDesign
			else if (tool == m_current)
				setChecked(false);
		});
		connect(tool, &QAction::changed, this, &ScrimbleToolButton::syncFromCurrent);
	}
	connect(this, &QToolButton::clicked, this, &ScrimbleToolButton::handleClicked);

	if (!m_tools.isEmpty())
		setCurrentTool(m_tools.first());
}

void ScrimbleToolButton::setCurrentTool(QAction* tool)
{
	m_current = tool;
	syncFromCurrent();
}

void ScrimbleToolButton::syncFromCurrent()
{
	if (m_current == nullptr)
		return;
	setIcon(m_current->icon());
	QString tip = m_current->toolTip();
	if (tip.isEmpty())
		tip = m_current->text();
	tip.remove('&');
	if (m_flyout)
		tip += QChar('\n') + tr("Press and hold for more tools");
	setToolTip(tip);
	setEnabled(m_current->isEnabled());
	const bool blocked = blockSignals(true);
	setChecked(m_current->isCheckable() && m_current->isChecked());
	blockSignals(blocked);
}

void ScrimbleToolButton::handleClicked()
{
	if (m_current == nullptr)
		return;
	m_current->trigger();
	syncFromCurrent(); // the button's own checked state follows the tool's, not the tap
}

// ---------------------------------------------------------------------------
// ScrimbleFillStrokeSwatch

ScrimbleFillStrokeSwatch::ScrimbleFillStrokeSwatch(QWidget* parent)
	: QWidget(parent)
{
	setCursor(Qt::PointingHandCursor);
}

QSize ScrimbleFillStrokeSwatch::sizeHint() const
{
	const int side = ScrimbleWorkspace::isPhone() ? 64 : 44;
	return QSize(side, side);
}

void ScrimbleFillStrokeSwatch::setColors(const QColor& fill, bool hasFill, const QColor& stroke, bool hasStroke)
{
	m_fill = fill;
	m_hasFill = hasFill;
	m_stroke = stroke;
	m_hasStroke = hasStroke;
	update();
}

void ScrimbleFillStrokeSwatch::paintEvent(QPaintEvent* /*event*/)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing, true);
	const int side = qMin(width(), height());
	const int box = side * 5 / 8;
	const QRect strokeRect(side - box - 2, side - box - 2, box, box);
	const QRect fillRect(2, 2, box, box);
	const QColor frame = palette().color(QPalette::WindowText);

	auto drawNone = [&p](const QRect& r) {
		p.setPen(QPen(QColor(0xe0, 0x20, 0x20), 2));
		p.drawLine(r.bottomLeft(), r.topRight());
	};

	// Stroke: a hollow square with a thick border, behind the fill square.
	const int strokeWidth = qMax(4, box / 5);
	p.setBrush(Qt::NoBrush);
	p.setPen(QPen(frame, 1));
	p.drawRect(strokeRect);
	if (m_hasStroke)
	{
		p.setPen(QPen(m_stroke, strokeWidth, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
		p.drawRect(strokeRect.adjusted(strokeWidth / 2 + 1, strokeWidth / 2 + 1, -strokeWidth / 2 - 1, -strokeWidth / 2 - 1));
	}
	else
		drawNone(strokeRect);

	// Fill: a solid square in front.
	p.setPen(QPen(frame, 1));
	p.setBrush(m_hasFill ? QBrush(m_fill) : QBrush(Qt::white));
	p.drawRect(fillRect);
	if (!m_hasFill)
		drawNone(fillRect);
}

void ScrimbleFillStrokeSwatch::mouseReleaseEvent(QMouseEvent* event)
{
	if (rect().contains(event->position().toPoint()))
		emit clicked();
	QWidget::mouseReleaseEvent(event);
}

// ---------------------------------------------------------------------------
// ScrimbleToolbox

ScrimbleToolbox::ScrimbleToolbox(ScribusMainWindow* mw)
	: QToolBar(tr("Toolbox"), mw),
	  m_ScMW(mw)
{
	setObjectName("ScrimbleToolbox");
	setOrientation(Qt::Vertical);
	setMovable(false);
	setAllowedAreas(Qt::LeftToolBarArea | Qt::RightToolBarArea);

	m_box = new QWidget(this);
	m_grid = new QGridLayout(m_box);
	m_grid->setContentsMargins(2, 4, 2, 4);
	m_grid->setHorizontalSpacing(2);
	m_grid->setVerticalSpacing(ScrimbleWorkspace::isPhone() ? 4 : 2);

	// InDesign's tool order, with Scribus's tools in the places of their InDesign counterparts.
	// Each slot lists its tools; the first one shows, the others are behind press and hold.
	int row = 0;
	addTool({ "toolsSelect" }, row, 0);                                              // Selection
	addTool({ "toolsEditContents" }, row, 1);                                        // Direct selection (edit contents / points)
	++row;
	addTool({ "toolsInsertTextFrame", "toolsEditWithStoryEditor" }, row, 0);         // Type
	addTool({ "toolsInsertLine" }, row, 1);                                          // Line
	++row;
	addTool({ "toolsInsertBezier", "toolsInsertFreehandLine", "toolsInsertCalligraphicLine" }, row, 0); // Pen, Pencil
	addTool({ "toolsInsertImageFrame", "toolsInsertRenderFrame" }, row, 1);          // Rectangle frame
	++row;
	addTool({ "toolsInsertShape", "toolsInsertArc", "toolsInsertPolygon", "toolsInsertSpiral" }, row, 0); // Rectangle, ellipse, polygon
	addTool({ "toolsInsertTable" }, row, 1);                                         // Table
	++row;
	addTool({ "toolsLinkTextFrame", "toolsUnlinkTextFrame" }, row, 0);               // Text threading
	addTool({ "toolsRotate" }, row, 1);                                              // Free transform / rotate
	++row;
	addTool({ "toolsEyeDropper", "toolsCopyProperties" }, row, 0);                   // Eyedropper
	addTool({ "toolsMeasurements" }, row, 1);                                        // Measure
	++row;
	addTool({ "toolsZoom" }, row, 0);                                                // Zoom

	m_undoButton = new QToolButton(m_box);
	m_undoButton->setAutoRaise(true);
	const int iconSize = style()->pixelMetric(QStyle::PM_ToolBarIconSize, nullptr, this);
	m_undoButton->setIconSize(QSize(iconSize, iconSize));
	if (m_ScMW->scrActions.contains("editUndoAction") && m_ScMW->scrActions["editUndoAction"])
		m_undoButton->setDefaultAction(m_ScMW->scrActions["editUndoAction"].data());
	m_grid->addWidget(m_undoButton, row, 1);
	++row;

	m_swatch = new ScrimbleFillStrokeSwatch(m_box);
	m_grid->addWidget(m_swatch, row, 0, 1, 2, Qt::AlignHCenter);
	connect(m_swatch, &ScrimbleFillStrokeSwatch::clicked, this, [this]() {
		// Colours are set in the Properties panel's Fill and Line sections.
		ScrAction* props = m_ScMW->scrActions["toolsProperties"].data();
		if (props && !props->isChecked())
			props->trigger();
	});
	++row;
	m_grid->setRowStretch(row, 1);

	addWidget(m_box);
	languageChange();
	updateSwatch();
}

ScrimbleToolButton* ScrimbleToolbox::addTool(const QStringList& actionNames, int row, int column)
{
	QList<QAction*> tools;
	for (const QString& name : actionNames)
	{
		if (m_ScMW->scrActions.contains(name) && m_ScMW->scrActions[name])
			tools << static_cast<QAction*>(m_ScMW->scrActions[name].data());
	}
	if (tools.isEmpty())
		return nullptr;
	auto* button = new ScrimbleToolButton(tools, m_box);
	m_grid->addWidget(button, row, column);
	return button;
}

void ScrimbleToolbox::setDoc(ScribusDoc* doc)
{
	if (m_doc == doc)
		return;
	unsetDoc();
	m_doc = doc;
	if (m_doc)
	{
		connect(m_doc->m_Selection, &Selection::selectionChanged, this, &ScrimbleToolbox::updateSwatch);
		connect(m_doc, &ScribusDoc::docChanged, this, &ScrimbleToolbox::updateSwatch);
	}
	updateSwatch();
}

void ScrimbleToolbox::unsetDoc()
{
	if (m_doc)
	{
		disconnect(m_doc->m_Selection, nullptr, this, nullptr);
		disconnect(m_doc, nullptr, this, nullptr);
	}
	m_doc = nullptr;
	updateSwatch();
}

void ScrimbleToolbox::updateSwatch()
{
	if (m_swatch == nullptr)
		return;
	if (!m_doc)
	{
		m_swatch->setColors(Qt::white, true, Qt::black, true);
		return;
	}
	QString fillName = m_doc->itemToolPrefs().shapeFillColor;
	QString strokeName = m_doc->itemToolPrefs().shapeLineColor;
	if (m_doc->m_Selection->count() > 0)
	{
		const PageItem* item = m_doc->m_Selection->itemAt(0);
		fillName = item->fillColor();
		strokeName = item->lineColor();
	}
	auto toColor = [this](const QString& name, bool* has) {
		*has = !name.isEmpty() && (name != CommonStrings::None) && m_doc->PageColors.contains(name);
		if (!*has)
			return QColor(Qt::white);
		return ScColorEngine::getDisplayColor(m_doc->PageColors[name], m_doc);
	};
	bool hasFill = false;
	bool hasStroke = false;
	const QColor fill = toColor(fillName, &hasFill);
	const QColor stroke = toColor(strokeName, &hasStroke);
	m_swatch->setColors(fill, hasFill, stroke, hasStroke);
}

void ScrimbleToolbox::changeEvent(QEvent* e)
{
	if (e->type() == QEvent::LanguageChange)
		languageChange();
	QToolBar::changeEvent(e);
}

void ScrimbleToolbox::languageChange()
{
	setWindowTitle(tr("Toolbox"));
	if (m_swatch)
		m_swatch->setToolTip(tr("Fill and stroke of the selection. Tap to set them in the Properties panel."));
}
