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
#include <QActionGroup>
#include <QApplication>
#include <QContextMenuEvent>
#include <QEvent>
#include <QGridLayout>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>
#include <QScrollBar>
#include <QStyle>
#include <QTimer>

#include "commonstrings.h"
#include "pageitem.h"
#include "prefscontext.h"
#include "prefsfile.h"
#include "prefsmanager.h"
#include "sccolorengine.h"
#include "scraction.h"
#include "scribus.h"
#include "scribusdoc.h"
#include "selection.h"
#include "ui/scrimbletoolicons.h"
#include "ui/scrimbleuiscale.h"
#include "ui/scrimbleworkspace.h"

namespace
{
	// Saved with Scribus's other window settings (2026-12-23).
	const char* const toolboxPrefsContext = "scrimble";
	const char* const toolboxPrefsColumns = "toolboxColumns";
	const char* const toolboxPrefsIconSize = "toolboxIconSize";
	const int defaultColumns = 2;
	const int defaultIconSize = 22;
	const int maxColumns = 4;
	// Krimble's icon size list, so the two apps offer the same choices.
	const int iconSizes[] = { 12, 14, 16, 22, 32, 48, 64 };

	// The toolbox's scroll area: as tall as its tools when there is room, shorter (and sliding) when not.
	class ScrimbleToolboxScroll : public QScrollArea
	{
	public:
		explicit ScrimbleToolboxScroll(QWidget* parent) : QScrollArea(parent) {}
		QSize sizeHint() const override
		{
			const int height = widget() ? widget()->sizeHint().height() : 0;
			return QSize(maximumWidth(), height);
		}
		QSize minimumSizeHint() const override
		{
			return QSize(minimumWidth(), 48);
		}
	};
}

// ---------------------------------------------------------------------------
// ScrimbleToolboxTouch

// One finger on the toolbox: a tap picks the tool, a drag up or down slides the tools (no scroll bar),
// press and hold opens the tool's others or the settings menu.
class ScrimbleToolboxTouch : public QObject
{
public:
	ScrimbleToolboxTouch(ScrimbleToolbox* toolbox, QScrollArea* scroll)
		: QObject(toolbox), m_toolbox(toolbox), m_scroll(scroll)
	{
		m_hold.setSingleShot(true);
		m_hold.setInterval(500);
		connect(&m_hold, &QTimer::timeout, this, [this]() { hold(); });
	}

protected:
	bool eventFilter(QObject* watched, QEvent* event) override
	{
		QWidget* widget = qobject_cast<QWidget*>(watched);
		if (widget == nullptr)
			return false;
		switch (event->type())
		{
		case QEvent::MouseButtonPress:
		case QEvent::MouseButtonDblClick: // a quick second tap arrives as a double click
		{
			auto* mouse = static_cast<QMouseEvent*>(event);
			if (mouse->button() != Qt::LeftButton)
				return false;
			m_pressed = widget;
			m_startPos = mouse->globalPosition().toPoint();
			m_startValue = m_scroll->verticalScrollBar()->value();
			m_dragging = false;
			m_held = false;
			m_hold.start();
			return false;
		}
		case QEvent::MouseMove:
		{
			if (widget != m_pressed)
				return false;
			const QPoint pos = static_cast<QMouseEvent*>(event)->globalPosition().toPoint();
			const int dy = pos.y() - m_startPos.y();
			if (!m_dragging && !m_held && (pos - m_startPos).manhattanLength() >= QApplication::startDragDistance())
			{
				m_dragging = true;
				m_hold.stop();
				release(widget);
			}
			if (m_dragging)
				m_scroll->verticalScrollBar()->setValue(m_startValue - dy);
			return m_dragging || m_held;
		}
		case QEvent::MouseButtonRelease:
		{
			if (widget != m_pressed)
				return false;
			m_hold.stop();
			m_pressed = nullptr;
			const bool used = m_dragging || m_held;
			if (used)
				release(widget); // no click: the finger was sliding or holding
			return used;
		}
		case QEvent::ContextMenu:
		{
			// A right click (desktop) is the same as press and hold; never Qt's own tool bar menu.
			if (!m_held)
			{
				m_pressed = widget;
				m_startPos = static_cast<QContextMenuEvent*>(event)->globalPos();
				hold();
			}
			return true;
		}
		default:
			return false;
		}
	}

private:
	static void release(QWidget* widget)
	{
		if (auto* button = qobject_cast<QAbstractButton*>(widget))
			button->setDown(false);
	}

	void hold()
	{
		m_hold.stop();
		if (m_pressed == nullptr)
			return;
		m_held = true;
		release(m_pressed);
		auto* tool = qobject_cast<ScrimbleToolButton*>(m_pressed.data());
		if (tool != nullptr && tool->hasFlyout())
			tool->showFlyout();
		else
			m_toolbox->showOptions(m_startPos);
	}

	ScrimbleToolbox* m_toolbox {nullptr};
	QScrollArea* m_scroll {nullptr};
	QPointer<QWidget> m_pressed;
	QTimer m_hold;
	QPoint m_startPos;
	int m_startValue {0};
	bool m_dragging {false};
	bool m_held {false};
};

// ---------------------------------------------------------------------------
// ScrimbleToolButton

ScrimbleToolButton::ScrimbleToolButton(const QList<QPair<QString, QAction*>>& tools, QWidget* parent)
	: QToolButton(parent)
{
	for (const auto& tool : tools)
	{
		if (tool.second != nullptr)
		{
			m_names << tool.first;
			m_tools << tool.second;
		}
	}
	setAutoRaise(true);
	setCheckable(true);
	setToolButtonStyle(Qt::ToolButtonIconOnly);
	const int iconSize = style()->pixelMetric(QStyle::PM_ToolBarIconSize, nullptr, this);
	setIconSize(QSize(iconSize, iconSize));

	// More than one tool, or a tool with its own menu (the shape picker): press and hold opens them.
	const bool flyout = (m_tools.count() > 1) || (!m_tools.isEmpty() && m_tools.first()->menu() != nullptr);
	if (flyout)
	{
		// 2026-12-23: the flyout's rows carry the toolbox icons; ScrimbleToolboxTouch opens it
		// (old: QToolButton's own delayed popup, which a finger sliding the toolbox would also open).
		// for (QAction* tool : std::as_const(m_tools))
		// 	m_flyout->addAction(tool);
		// setMenu(m_flyout);
		// setPopupMode(QToolButton::DelayedPopup);
		m_flyout = new QMenu(this);
		for (int i = 0; i < m_tools.count(); ++i)
		{
			QAction* tool = m_tools.at(i);
			QAction* row = m_flyout->addAction(ScrimbleToolIcons::icon(m_names.at(i)), tool->text());
			connect(row, &QAction::triggered, this, [tool]() { tool->trigger(); });
			m_rows << row;
		}
		connect(m_flyout, &QMenu::aboutToShow, this, &ScrimbleToolButton::syncFlyout);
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

void ScrimbleToolButton::syncFlyout()
{
	for (int i = 0; i < m_rows.count(); ++i)
	{
		QAction* tool = m_tools.at(i);
		QAction* row = m_rows.at(i);
		row->setText(tool->text());
		row->setEnabled(tool->isEnabled());
		// A tool with its own menu (the shape picker) shows it as a submenu.
		row->setMenu(tool->menu());
		row->setCheckable(tool->menu() == nullptr && tool->isCheckable());
		row->setChecked(tool->menu() == nullptr && tool->isChecked());
	}
}

void ScrimbleToolButton::showFlyout()
{
	if (m_flyout != nullptr)
		m_flyout->popup(mapToGlobal(QPoint(width(), 0)));
}

void ScrimbleToolButton::paintEvent(QPaintEvent* event)
{
	QToolButton::paintEvent(event);
	if (m_flyout == nullptr)
		return;
	// InDesign's mark for "more tools behind this one": a small corner triangle.
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing, true);
	p.setPen(Qt::NoPen);
	p.setBrush(palette().color(isEnabled() ? QPalette::Active : QPalette::Disabled, QPalette::WindowText));
	const qreal side = qMax(5.0, width() / 6.0);
	const QPointF corner(width() - 1.5, height() - 1.5);
	const QPointF triangle[3] = { corner, corner - QPointF(side, 0), corner - QPointF(0, side) };
	p.drawPolygon(triangle, 3);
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
	// setIcon(m_current->icon());   (Scribus's icons until 2026-12-23)
	const int index = m_tools.indexOf(m_current);
	const QIcon drawn = (index >= 0) ? ScrimbleToolIcons::icon(m_names.at(index)) : QIcon();
	setIcon(drawn.isNull() ? m_current->icon() : drawn);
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
	const int side = ScrimbleWorkspace::isPhone() ? 48 : 44; // 64 until 2026-12-23; the toolbox sets it to fit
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

void ScrimbleFillStrokeSwatch::mousePressEvent(QMouseEvent* event)
{
	event->accept(); // the press stays here, so the release (a tap) comes back here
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

	// 2026-12-23: the tools sit in a scroll area; columns and icon size are the user's (old: a fixed two-column grid).
	auto* scroll = new ScrimbleToolboxScroll(this);
	scroll->setObjectName("ScrimbleToolboxScroll"); // PhoneWidgetFilter leaves this one to ScrimbleToolboxTouch
	scroll->setFrameShape(QFrame::NoFrame);
	scroll->setFocusPolicy(Qt::NoFocus);
	scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	scroll->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
	scroll->setWidgetResizable(true);
	m_scroll = scroll;

	m_box = new QWidget();
	// The app's touch sizes (style sheet) must not set the tool cells' size: the user's icon size does.
	m_box->setStyleSheet("QToolButton { min-width: 0px; min-height: 0px; padding: 0px; margin: 0px; }");
	m_grid = new QGridLayout(m_box);
	m_grid->setContentsMargins(2, 4, 2, 4);
	m_grid->setHorizontalSpacing(2);
	m_grid->setVerticalSpacing(2);
	m_scroll->setWidget(m_box);
	m_scroll->viewport()->setAutoFillBackground(false);
	m_box->setAutoFillBackground(false);

	// InDesign's tool order, with Scribus's tools in the places of their InDesign counterparts.
	// Each slot lists its tools; the first one shows, the others are behind press and hold.
	addTool({ "toolsSelect" });                                              // Selection
	addTool({ "toolsEditContents" });                                        // Direct selection (edit contents / points)
	addTool({ "toolsInsertTextFrame", "toolsEditWithStoryEditor" });         // Type
	addTool({ "toolsInsertLine" });                                          // Line
	addTool({ "toolsInsertBezier", "toolsInsertFreehandLine", "toolsInsertCalligraphicLine" }); // Pen, Pencil
	addTool({ "toolsInsertImageFrame", "toolsInsertRenderFrame" });          // Rectangle frame
	addTool({ "toolsInsertShape", "toolsInsertArc", "toolsInsertPolygon", "toolsInsertSpiral" }); // Rectangle, ellipse, polygon
	addTool({ "toolsInsertTable" });                                         // Table
	addTool({ "toolsLinkTextFrame", "toolsUnlinkTextFrame" });               // Text threading
	addTool({ "toolsRotate" });                                              // Free transform / rotate
	addTool({ "toolsEyeDropper", "toolsCopyProperties" });                   // Eyedropper
	addTool({ "toolsMeasurements" });                                        // Measure
	addTool({ "toolsZoom" });                                                // Zoom

	m_undoButton = new QToolButton(m_box);
	m_undoButton->setAutoRaise(true);
	// m_undoButton->setDefaultAction(...)   (would bring Scribus's icon; 2026-12-23)
	m_undoButton->setIcon(ScrimbleToolIcons::icon("undo"));
	QPointer<ScrAction> undo = m_ScMW->scrActions.value("editUndoAction");
	if (undo)
	{
		connect(m_undoButton, &QToolButton::clicked, this, [undo]() {
			if (undo)
				undo->trigger();
		});
		connect(undo.data(), &QAction::changed, this, &ScrimbleToolbox::updateUndoButton);
	}
	m_buttons << m_undoButton;

	m_swatch = new ScrimbleFillStrokeSwatch(m_box);
	connect(m_swatch, &ScrimbleFillStrokeSwatch::clicked, this, [this]() {
		// Colours are set in the Properties panel's Fill and Line sections.
		ScrAction* props = m_ScMW->scrActions["toolsProperties"].data();
		if (props && !props->isChecked())
			props->trigger();
	});

	m_optionsButton = new QToolButton(m_box);
	m_optionsButton->setAutoRaise(true);
	m_optionsButton->setIcon(ScrimbleToolIcons::icon("options"));
	connect(m_optionsButton, &QToolButton::clicked, this, [this]() {
		showOptions(m_optionsButton->mapToGlobal(QPoint(m_optionsButton->width(), 0)));
	});

	m_touch = new ScrimbleToolboxTouch(this, m_scroll);
	m_box->installEventFilter(m_touch);
	m_swatch->installEventFilter(m_touch);
	m_optionsButton->installEventFilter(m_touch);
	for (QToolButton* button : std::as_const(m_buttons))
		button->installEventFilter(m_touch);

	loadSettings();
	applyLayout();
	addWidget(m_scroll);
	languageChange();
	updateUndoButton();
	updateSwatch();
}

ScrimbleToolButton* ScrimbleToolbox::addTool(const QStringList& actionNames)
{
	QList<QPair<QString, QAction*>> tools;
	for (const QString& name : actionNames)
	{
		if (m_ScMW->scrActions.contains(name) && m_ScMW->scrActions[name])
			tools << qMakePair(name, static_cast<QAction*>(m_ScMW->scrActions[name].data()));
	}
	if (tools.isEmpty())
		return nullptr;
	auto* button = new ScrimbleToolButton(tools, m_box);
	m_buttons << button;
	return button;
}

void ScrimbleToolbox::applyLayout()
{
	// The tool cell follows the icon size; on phones it is never too small for a finger.
	const int cell = qMax(ScrimbleWorkspace::isPhone() ? 32 : 24, m_iconSize + 10);
	const int columns = qBound(1, m_columns, maxColumns);

	while (QLayoutItem* item = m_grid->takeAt(0))
		delete item; // the layout's entry only; the buttons stay
	for (int row = 0; row < m_grid->rowCount(); ++row)
		m_grid->setRowStretch(row, 0);

	int index = 0;
	for (QToolButton* button : std::as_const(m_buttons))
	{
		button->setIconSize(QSize(m_iconSize, m_iconSize));
		button->setFixedSize(cell, cell);
		m_grid->addWidget(button, index / columns, index % columns);
		++index;
	}
	int row = (index + columns - 1) / columns;

	const int width = columns * cell + (columns - 1) * m_grid->horizontalSpacing();
	const int swatchSide = qBound(30, width, 48);
	m_swatch->setFixedSize(swatchSide, swatchSide);
	m_grid->addWidget(m_swatch, row, 0, 1, columns, Qt::AlignHCenter);
	++row;
	m_optionsButton->setIconSize(QSize(m_iconSize, m_iconSize));
	m_optionsButton->setFixedSize(cell, cell);
	m_grid->addWidget(m_optionsButton, row, 0, 1, columns, Qt::AlignHCenter);
	++row;
	m_grid->setRowStretch(row, 1);

	const QMargins margins = m_grid->contentsMargins();
	m_scroll->setFixedWidth(width + margins.left() + margins.right());
	m_box->updateGeometry();
	m_scroll->updateGeometry();
}

void ScrimbleToolbox::loadSettings()
{
	m_columns = defaultColumns;
	m_iconSize = defaultIconSize;
	PrefsFile* prefsFile = PrefsManager::instance().prefsFile;
	PrefsContext* context = prefsFile ? prefsFile->getContext(toolboxPrefsContext) : nullptr;
	if (context == nullptr)
		return;
	m_columns = qBound(1, context->getInt(toolboxPrefsColumns, defaultColumns), maxColumns);
	m_iconSize = qBound(12, context->getInt(toolboxPrefsIconSize, defaultIconSize), 64);
}

void ScrimbleToolbox::saveSettings() const
{
	PrefsFile* prefsFile = PrefsManager::instance().prefsFile;
	PrefsContext* context = prefsFile ? prefsFile->getContext(toolboxPrefsContext) : nullptr;
	if (context == nullptr)
		return;
	context->set(toolboxPrefsColumns, m_columns);
	context->set(toolboxPrefsIconSize, m_iconSize);
	prefsFile->write(); // at once: Android can end the app without Scribus's shutdown
}

void ScrimbleToolbox::showOptions(const QPoint& globalPos)
{
	auto* menu = new QMenu(this);
	menu->setAttribute(Qt::WA_DeleteOnClose);

	QMenu* columnsMenu = menu->addMenu(tr("Toolbox columns"));
	auto* columnsGroup = new QActionGroup(columnsMenu);
	for (int i = 1; i <= maxColumns; ++i)
	{
		QAction* action = columnsMenu->addAction(QString::number(i));
		action->setCheckable(true);
		action->setChecked(i == m_columns);
		columnsGroup->addAction(action);
		connect(action, &QAction::triggered, this, [this, i]() {
			m_columns = i;
			saveSettings();
			applyLayout();
		});
	}

	QMenu* sizeMenu = menu->addMenu(tr("Toolbox icon size"));
	auto* sizeGroup = new QActionGroup(sizeMenu);
	for (int size : iconSizes)
	{
		QAction* action = sizeMenu->addAction(QString("%1 x %1").arg(size));
		action->setCheckable(true);
		action->setChecked(size == m_iconSize);
		sizeGroup->addAction(action);
		connect(action, &QAction::triggered, this, [this, size]() {
			m_iconSize = size;
			saveSettings();
			applyLayout();
		});
	}

	ScrimbleUiScale::addMenu(menu, this);

	menu->popup(globalPos);
}

void ScrimbleToolbox::updateUndoButton()
{
	QPointer<ScrAction> undo = m_ScMW->scrActions.value("editUndoAction");
	m_undoButton->setEnabled(undo && undo->isEnabled());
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
	if (m_undoButton)
		m_undoButton->setToolTip(tr("Undo"));
	if (m_optionsButton)
		m_optionsButton->setToolTip(tr("Toolbox and interface size"));
	if (m_swatch)
		m_swatch->setToolTip(tr("Fill and stroke of the selection. Tap to set them in the Properties panel."));
}
