/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblecontrolpanel.cpp - InDesign-style Control panel (SCRIMBLE 2026-12-24)
 ***************************************************************************/

#include "scrimblecontrolpanel.h"

#include <QAction>
#include <QButtonGroup>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QToolButton>
#include <QTransform>
#include <cmath>
#include <QWidgetAction>

#include "commonstrings.h"
#include "iconmanager.h"
#include "scraction.h"
#include "pageitem.h"
#include "pageitem_textframe.h"
#include "scribusview.h"
#include "undomanager.h"
#include "units.h"
#include "scribus.h"
#include "scribusdoc.h"
#include "selection.h"
#include "styles/charstyle.h"
#include "styles/paragraphstyle.h"
#include "ui/basepointwidget.h"
#include "ui/colorcombo.h"
#include "ui/fontcombo.h"
#include "ui/propertiespalette.h"
#include "ui/propertiespalette_xyz.h"
#include "ui/scrimbletoolicons.h"
#include "ui/scrimbleworkspace.h"
#include "ui/scrimblecollapse.h" // SCRIMBLE 2026-12-25
#include "prefscontext.h" // SCRIMBLE 2026-12-25
#include "prefsfile.h" // SCRIMBLE 2026-12-25
#include "prefsmanager.h" // SCRIMBLE 2026-12-25
#include "ui/stylecombos.h"

ScrimbleControlPanel::ScrimbleControlPanel(ScribusMainWindow* mw)
	: QToolBar(tr("Control"), mw),
	  m_ScMW(mw)
{
	setObjectName("ScrimbleControlPanel");
	setMovable(false);
	setAllowedAreas(Qt::TopToolBarArea | Qt::BottomToolBarArea);

	m_scroll = new QScrollArea(this);
	m_scroll->setFrameShape(QFrame::NoFrame);
	m_scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	m_scroll->setWidgetResizable(false); // the content keeps its own width and slides
	m_scroll->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	m_scroll->setMinimumWidth(100);
	m_scroll->horizontalScrollBar()->setStyleSheet(
		"QScrollBar:horizontal { height: 5px; background: transparent; margin: 0px; }"
		"QScrollBar::handle:horizontal { background: #7a7a7a; min-width: 30px; }"
		"QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0px; }");

	m_content = new QWidget();
	m_content->setStyleSheet("QToolButton { min-width: 0px; min-height: 0px; padding: 1px 3px; margin: 0px; }"
							 "QDoubleSpinBox, QComboBox { min-height: 0px; padding-top: 0px; padding-bottom: 0px; }");
	m_row = new QHBoxLayout(m_content);
	m_row->setContentsMargins(4, 2, 4, 2);
	m_row->setSpacing(10);
	m_row->setSizeConstraint(QLayout::SetFixedSize);
	m_scroll->setWidget(m_content);
	m_scroll->viewport()->setAutoFillBackground(false);
	m_content->setAutoFillBackground(false);
	// SCRIMBLE 2026-12-25: a double arrow at the left end folds the panel away to a thin bar, and back.
	// SCRIMBLE 2026-12-26 (owner: "This is supposed to be mobile."): the button is finger-sized and hides the Control
	// panel (as Window > Control does in InDesign); a tab at the top of the window brings it back
	// (ScrimblePanelVisibility). The thin folded bar of 2026-12-25 (setCollapsed) is no longer used. Until then:
	// m_collapseButton->setIconSize(QSize(14, 14));
	// m_collapseButton->setStyleSheet("QToolButton { min-width: 0px; min-height: 0px; padding: 1px; margin: 0px; }");
	// connect(m_collapseButton, &QToolButton::clicked, this, [this]() { setCollapsed(!m_collapsed); });
	m_collapseButton = new QToolButton(this);
	m_collapseButton->setAutoRaise(true);
	const int touch = ScrimbleWorkspace::touchSize();
	m_collapseButton->setIconSize(QSize(touch * 3 / 5, touch * 3 / 5));
	m_collapseButton->setFixedSize(touch, touch);
	m_collapseButton->setStyleSheet("QToolButton { min-width: 0px; min-height: 0px; padding: 0px; margin: 0px; }");
	connect(m_collapseButton, &QToolButton::clicked, this, [this]() {
		if (m_ScMW->scrimblePanelVisibility)
			m_ScMW->scrimblePanelVisibility->hideSide(ScrimblePanelVisibility::Side::Top);
		else
			hide();
	});
	addWidget(m_collapseButton);
	addWidget(m_scroll);
	// bool collapsed = false;
	// if (PrefsFile* prefsFile = PrefsManager::instance().prefsFile)
	// 	collapsed = prefsFile->getContext("scrimble")->getBool("controlPanelCollapsed", false);
	// m_collapseButton->setIcon(ScrimbleCollapse::doubleArrowIcon(Qt::UpArrow));
	// m_collapseButton->setToolTip(tr("Collapse Control Panel"));
	// if (collapsed)
	// 	setCollapsed(true);
	m_collapseButton->setIcon(ScrimbleCollapse::hideToEdgeIcon(Qt::UpArrow));
	m_collapseButton->setToolTip(tr("Hide Control Panel"));
}

void ScrimbleControlPanel::setCollapsed(bool collapsed)
{
	if (collapsed == m_collapsed)
		return;
	m_collapsed = collapsed;
	m_scroll->setVisible(!collapsed);
	m_collapseButton->setIcon(ScrimbleCollapse::doubleArrowIcon(collapsed ? Qt::DownArrow : Qt::UpArrow));
	m_collapseButton->setToolTip(collapsed ? tr("Expand Control Panel") : tr("Collapse Control Panel"));
	// Thin while folded: the button only; full height when open (the scroll area sets it).
	if (collapsed)
		m_collapseButton->setFixedHeight(16);
	else
	{
		m_collapseButton->setMinimumHeight(0);
		m_collapseButton->setMaximumHeight(QWIDGETSIZE_MAX);
	}
	if (PrefsFile* prefsFile = PrefsManager::instance().prefsFile)
	{
		prefsFile->getContext("scrimble")->set("controlPanelCollapsed", collapsed);
		prefsFile->write();
	}
}

PageItem* ScrimbleControlPanel::firstItem() const
{
	if (m_doc && !m_doc->m_Selection->isEmpty())
		return m_doc->m_Selection->itemAt(0);
	return nullptr;
}

// A group of controls, two rows high, with a thin line before it (as InDesign separates them).
QWidget* ScrimbleControlPanel::addGroup(QGridLayout** grid)
{
	auto* group = new QFrame(m_content);
	auto* layout = new QGridLayout(group);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setHorizontalSpacing(3);
	layout->setVerticalSpacing(2);
	m_row->addWidget(group);
	*grid = layout;
	return group;
}

QDoubleSpinBox* ScrimbleControlPanel::addSpin(QGridLayout* grid, int row, int column, const QString& label, const QString& tip,
											  double min, double max, int decimals, const QString& suffix)
{
	QWidget* parent = grid->parentWidget();
	auto* text = new QLabel(label, parent);
	text->setToolTip(tip);
	grid->addWidget(text, row, column);
	auto* spin = new QDoubleSpinBox(parent);
	spin->setKeyboardTracking(false);
	spin->setRange(min, max);
	spin->setDecimals(decimals);
	spin->setSuffix(suffix);
	spin->setToolTip(tip);
	spin->setFixedWidth(76);
	if (ScrimbleWorkspace::isPhone())
		spin->setButtonSymbols(QAbstractSpinBox::NoButtons);
	grid->addWidget(spin, row, column + 1);
	return spin;
}

// A field that shows and drives one of the Properties panel's fields.
QDoubleSpinBox* ScrimbleControlPanel::addMirror(QGridLayout* grid, int row, const QString& label, const QString& tip, QDoubleSpinBox* source)
{
	QDoubleSpinBox* mirror = addSpin(grid, row, 0, label, tip, source->minimum(), source->maximum(), source->decimals(), source->suffix());
	m_mirrors << Mirror { mirror, source };
	connect(source, &QDoubleSpinBox::valueChanged, this, &ScrimbleControlPanel::scheduleUpdate);
	connect(mirror, &QDoubleSpinBox::valueChanged, this, [this, source](double value) {
		if (m_updating || !firstItem())
			return;
		if (!qFuzzyCompare(source->value(), value))
			source->setValue(value); // the Properties panel moves or resizes, with undo
	});
	return mirror;
}

QToolButton* ScrimbleControlPanel::addButton(QGridLayout* grid, int row, int column, const QString& icon, const QString& text, const QString& tip)
{
	auto* button = new QToolButton(grid->parentWidget());
	button->setAutoRaise(true);
	const QIcon drawn = icon.isEmpty() ? QIcon() : ScrimbleToolIcons::icon(icon);
	if (drawn.isNull())
		button->setText(text);
	else
	{
		button->setIcon(drawn);
		button->setIconSize(QSize(18, 18));
	}
	button->setToolTip(tip);
	button->setFixedSize(drawn.isNull() ? 34 : 30, 26);
	grid->addWidget(button, row, column);
	return button;
}

// A button for one of Scribus's commands: enabled when the command is.
void ScrimbleControlPanel::addActionButton(QGridLayout* grid, int row, int column, const QString& actionName,
										   const QString& icon, const QString& text, const QString& tip)
{
	QToolButton* button = addButton(grid, row, column, icon, text, tip);
	button->setProperty("scrimbleAction", actionName);
	m_actionButtons << button;
	connect(button, &QToolButton::clicked, this, [this, actionName]() {
		QAction* action = m_ScMW->scrActions.value(actionName).data();
		if (action && action->isEnabled())
			action->trigger();
		scheduleUpdate();
	});
}

void ScrimbleControlPanel::connectToPalettes()
{
	PropertiesPalette_XYZ* xyz = m_ScMW->propertiesPalette->xyzPal;
	QGridLayout* grid = nullptr;
	QWidget* group = nullptr;

	// ---- Text settings, first when a text frame is selected (InDesign's character and paragraph controls) ----
	group = addGroup(&grid);
	m_textGroups << group;
	m_fontCombo = new FontComboH(group);
	if (auto* fontGrid = qobject_cast<QGridLayout*>(m_fontCombo->layout()))
		fontGrid->setContentsMargins(0, 0, 0, 0);
	m_fontCombo->setFixedWidth(170);
	m_fontCombo->setToolTip(tr("Font"));
	grid->addWidget(m_fontCombo, 0, 0, 2, 1);
	connect(m_fontCombo, &FontComboH::fontSelected, this, [this](const QString& font) {
		if (!m_updating && firstItem())
			m_doc->itemSelection_SetFont(font);
	});

	group = addGroup(&grid);
	m_textGroups << group;
	m_sizeSpin = addSpin(grid, 0, 0, tr("Size"), tr("Font Size"), 0.5, 2048, 1, tr(" pt"));
	connect(m_sizeSpin, &QDoubleSpinBox::valueChanged, this, [this](double v) {
		if (!m_updating && firstItem())
			m_doc->itemSelection_SetFontSize(qRound(v * 10.0));
	});
	m_leadingSpin = addSpin(grid, 1, 0, tr("Lead"), tr("Leading (0 is automatic)"), 0, 2048, 1, tr(" pt"));
	m_leadingSpin->setSpecialValueText(tr("Auto"));
	connect(m_leadingSpin, &QDoubleSpinBox::valueChanged, this, [this](double v) {
		if (m_updating || !firstItem())
			return;
		if (v <= 0)
			m_doc->itemSelection_SetLineSpacingMode(ParagraphStyle::AutomaticLineSpacing);
		else
		{
			m_doc->itemSelection_SetLineSpacingMode(ParagraphStyle::FixedLineSpacing);
			m_doc->itemSelection_SetLineSpacing(v);
		}
	});
	m_trackingSpin = addSpin(grid, 0, 2, tr("Track"), tr("Tracking"), -100, 300, 1, tr(" %"));
	connect(m_trackingSpin, &QDoubleSpinBox::valueChanged, this, [this](double v) {
		if (!m_updating && firstItem())
			m_doc->itemSelection_SetTracking(qRound(v * 10.0));
	});
	m_columnsSpin = addSpin(grid, 1, 2, tr("Cols"), tr("Columns"), 1, 40, 0, QString());
	connect(m_columnsSpin, &QDoubleSpinBox::valueChanged, this, [this](double v) {
		if (m_updating || !firstItem())
			return;
		for (int i = 0; i < m_doc->m_Selection->count(); ++i)
		{
			PageItem* item = m_doc->m_Selection->itemAt(i);
			if (!item->isTextFrame())
				continue;
			item->setColumns(static_cast<int>(v));
			item->update();
		}
		m_doc->regionsChanged()->update(QRectF());
		m_doc->changed();
		m_doc->changedPagePreview();
	});

	group = addGroup(&grid);
	m_textGroups << group;
	addActionButton(grid, 0, 0, "typeEffectAllCaps", QString(), QString("TT"), tr("All Caps"));
	addActionButton(grid, 1, 0, "typeEffectSmallCaps", QString(), QString("Tt"), tr("Small Caps"));
	IconManager& im = IconManager::instance();
	const char* alignIcons[4] = { "format-justify-left", "format-justify-center", "format-justify-right", "format-justify-fill-block" };
	const QString alignTips[4] = { tr("Align Left"), tr("Align Center"), tr("Align Right"), tr("Justify") };
	auto* alignGroup = new QButtonGroup(this);
	for (int i = 0; i < 4; ++i)
	{
		m_alignButtons[i] = addButton(grid, i / 2, 1 + i % 2, QString(), QString(), alignTips[i]);
		m_alignButtons[i]->setIcon(im.loadIcon(alignIcons[i]));
		m_alignButtons[i]->setCheckable(true);
		alignGroup->addButton(m_alignButtons[i], i);
	}
	connect(alignGroup, &QButtonGroup::idClicked, this, [this](int alignment) {
		if (!m_updating && firstItem())
			m_doc->itemSelection_SetAlignment(alignment);
	});

	// SCRIMBLE 2026-12-24: InDesign's indents, in the document's unit.
	group = addGroup(&grid);
	m_textGroups << group;
	m_indentSpins[0] = addSpin(grid, 0, 0, tr("Left"), tr("Left indent"), 0, 10000, 3, QString());
	m_indentSpins[1] = addSpin(grid, 1, 0, tr("First"), tr("First line indent"), -10000, 10000, 3, QString());
	m_indentSpins[2] = addSpin(grid, 0, 2, tr("Right"), tr("Right indent"), 0, 10000, 3, QString());
	for (int i = 0; i < 3; ++i)
		connect(m_indentSpins[i], &QDoubleSpinBox::valueChanged, this, [this, i](double v) { applyIndent(i, v); });

	group = addGroup(&grid);
	m_textGroups << group;
	auto* paraLabel = new QLabel(QString::fromUtf8("\u00B6"), group);
	grid->addWidget(paraLabel, 0, 0);
	m_paraStyleCombo = new ParaStyleComboBox(group);
	m_paraStyleCombo->setFixedWidth(130);
	m_paraStyleCombo->setToolTip(tr("Paragraph Style"));
	grid->addWidget(m_paraStyleCombo, 0, 1);
	connect(m_paraStyleCombo, &ParaStyleComboBox::newStyle, this, [this](const QString& name) {
		if (!m_updating && firstItem())
			m_ScMW->setNewParStyle(name);
	});
	auto* charLabel = new QLabel(QString("A"), group);
	grid->addWidget(charLabel, 1, 0);
	m_charStyleCombo = new CharStyleComboBox(group);
	m_charStyleCombo->setFixedWidth(130);
	m_charStyleCombo->setToolTip(tr("Character Style"));
	grid->addWidget(m_charStyleCombo, 1, 1);
	connect(m_charStyleCombo, &CharStyleComboBox::newStyle, this, [this](const QString& name) {
		if (!m_updating && firstItem())
			m_ScMW->setNewCharStyle(name);
	});

	// ---- Object settings, InDesign's order: reference point, X Y, W H, angle and flips, fill and stroke ----
	group = addGroup(&grid);
	m_objectGroups << group;
	m_refPointButton = new QToolButton(group);
	m_refPointButton->setIcon(ScrimbleToolIcons::icon("referencePoint"));
	m_refPointButton->setIconSize(QSize(20, 20));
	m_refPointButton->setAutoRaise(true);
	m_refPointButton->setFixedSize(32, 32);
	m_refPointButton->setPopupMode(QToolButton::InstantPopup);
	m_refPointButton->setToolTip(tr("Reference Point"));
	auto* refPointMenu = new QMenu(m_refPointButton);
	m_refPointWidget = new BasePointWidget(refPointMenu);
	m_refPointWidget->setFixedSize(96, 96);
	auto* refPointAction = new QWidgetAction(refPointMenu);
	refPointAction->setDefaultWidget(m_refPointWidget);
	refPointMenu->addAction(refPointAction);
	m_refPointButton->setMenu(refPointMenu);
	grid->addWidget(m_refPointButton, 0, 0, 2, 1);
	connect(m_refPointWidget, &BasePointWidget::buttonClicked, this, [this, xyz, refPointMenu](AnchorPoint anchor) {
		if (m_updating || !m_doc)
			return;
		xyz->basePointWidget->setSelectedAnchor(anchor);
		refPointMenu->close();
		scheduleUpdate();
	});

	group = addGroup(&grid);
	m_objectGroups << group;
	addMirror(grid, 0, tr("X"), tr("Horizontal position"), xyz->xposSpin);
	addMirror(grid, 1, tr("Y"), tr("Vertical position"), xyz->yposSpin);
	group = addGroup(&grid);
	m_objectGroups << group;
	addMirror(grid, 0, tr("W"), tr("Width"), xyz->widthSpin);
	addMirror(grid, 1, tr("H"), tr("Height"), xyz->heightSpin);

	group = addGroup(&grid);
	m_objectGroups << group;
	addMirror(grid, 0, QString::fromUtf8("\u2220"), tr("Rotation angle"), xyz->rotationSpin);
	m_rotateCw = addButton(grid, 0, 2, "rotateCw", QString("R+"), tr("Rotate 90\xc2\xb0 clockwise"));
	m_rotateCcw = addButton(grid, 0, 3, "rotateCcw", QString("R-"), tr("Rotate 90\xc2\xb0 counterclockwise"));
	connect(m_rotateCw, &QToolButton::clicked, this, [this, xyz]() {
		QMetaObject::invokeMethod(xyz, "handleRotateCW");
		scheduleUpdate();
	});
	connect(m_rotateCcw, &QToolButton::clicked, this, [this, xyz]() {
		QMetaObject::invokeMethod(xyz, "handleRotateCCW");
		scheduleUpdate();
	});
	addActionButton(grid, 1, 2, "itemFlipH", "flipH", QString("FH"), tr("Flip Horizontal"));
	addActionButton(grid, 1, 3, "itemFlipV", "flipV", QString("FV"), tr("Flip Vertical"));

	// SCRIMBLE 2026-12-24: InDesign's scale and shear fields. Each entry is applied at once and the field goes
	// back to 100 % or 0, as InDesign's do for a frame.
	group = addGroup(&grid);
	m_objectGroups << group;
	m_scaleX = addSpin(grid, 0, 0, tr("Scale X"), tr("Scale the frame's width"), 1, 1000, 1, tr(" %"));
	m_scaleY = addSpin(grid, 1, 0, tr("Scale Y"), tr("Scale the frame's height"), 1, 1000, 1, tr(" %"));
	m_shearSpin = addSpin(grid, 0, 2, tr("Shear"), tr("Slant the frame"), -75, 75, 1, QString::fromUtf8("\u00B0"));
	for (QDoubleSpinBox* spin : { m_scaleX, m_scaleY, m_shearSpin })
		connect(spin, &QDoubleSpinBox::valueChanged, this, [this]() { applyScaleShear(); });
	m_cornerSpin = addSpin(grid, 1, 2, tr("Corner"), tr("Corner radius of a rectangle"), 0, 10000, 3, QString());
	connect(m_cornerSpin, &QDoubleSpinBox::valueChanged, this, [this](double v) { applyCorner(v); });

	group = addGroup(&grid);
	m_objectGroups << group;
	grid->addWidget(new QLabel(tr("Fill"), group), 0, 0);
	m_fillCombo = new ColorCombo(false, group);
	m_fillCombo->setFixedWidth(110);
	m_fillCombo->setToolTip(tr("Fill"));
	grid->addWidget(m_fillCombo, 0, 1);
	grid->addWidget(new QLabel(tr("Stroke"), group), 1, 0);
	m_strokeCombo = new ColorCombo(false, group);
	m_strokeCombo->setFixedWidth(110);
	m_strokeCombo->setToolTip(tr("Stroke"));
	grid->addWidget(m_strokeCombo, 1, 1);
	connect(m_fillCombo, &QComboBox::activated, this, [this]() {
		if (!m_updating && firstItem())
			m_doc->itemSelection_SetItemBrush(m_fillCombo->currentColor());
		scheduleUpdate();
	});
	connect(m_strokeCombo, &QComboBox::activated, this, [this]() {
		if (!m_updating && firstItem())
			m_doc->itemSelection_SetItemPen(m_strokeCombo->currentColor());
		scheduleUpdate();
	});

	group = addGroup(&grid);
	m_objectGroups << group;
	m_weightSpin = addSpin(grid, 0, 0, tr("Weight"), tr("Stroke weight"), 0, 300, 2, tr(" pt"));
	connect(m_weightSpin, &QDoubleSpinBox::valueChanged, this, [this](double v) {
		if (!m_updating && firstItem())
			m_doc->itemSelection_SetLineWidth(v);
	});
	grid->addWidget(new QLabel(tr("Type"), group), 1, 0);
	m_lineCombo = new QComboBox(group);
	m_lineCombo->addItem(tr("Solid"), static_cast<int>(Qt::SolidLine));
	m_lineCombo->addItem(tr("Dashed"), static_cast<int>(Qt::DashLine));
	m_lineCombo->addItem(tr("Dotted"), static_cast<int>(Qt::DotLine));
	m_lineCombo->addItem(tr("Dash Dot"), static_cast<int>(Qt::DashDotLine));
	m_lineCombo->addItem(tr("Dash Dot Dot"), static_cast<int>(Qt::DashDotDotLine));
	m_lineCombo->setFixedWidth(76);
	m_lineCombo->setToolTip(tr("Stroke type"));
	grid->addWidget(m_lineCombo, 1, 1);
	connect(m_lineCombo, &QComboBox::activated, this, [this](int index) {
		if (!m_updating && firstItem())
			m_doc->itemSelection_SetLineArt(static_cast<Qt::PenStyle>(m_lineCombo->itemData(index).toInt()));
	});

	group = addGroup(&grid);
	m_objectGroups << group;
	m_opacitySpin = addSpin(grid, 0, 0, tr("Opacity"), tr("Opacity"), 0, 100, 0, tr(" %"));
	connect(m_opacitySpin, &QDoubleSpinBox::valueChanged, this, [this](double v) {
		if (m_updating || !firstItem())
			return;
		const double transparency = 1.0 - v / 100.0;
		m_doc->itemSelection_SetItemFillTransparency(transparency);
		m_doc->itemSelection_SetItemLineTransparency(transparency);
	});

	// Text wrap: InDesign's first three choices.
	group = addGroup(&grid);
	m_objectGroups << group;
	grid->addWidget(new QLabel(tr("Wrap"), group), 0, 0, 1, 3);
	m_wrapButtons[0] = addButton(grid, 1, 0, "wrapNone", QString("No"), tr("No text wrap"));
	m_wrapButtons[1] = addButton(grid, 1, 1, "wrapBox", QString("Box"), tr("Wrap around bounding box"));
	m_wrapButtons[2] = addButton(grid, 1, 2, "wrapShape", QString("Shape"), tr("Wrap around object shape"));
	for (int i = 0; i < 3; ++i)
	{
		m_wrapButtons[i]->setCheckable(true);
		connect(m_wrapButtons[i], &QToolButton::clicked, this, [this, i]() { setWrap(i); });
	}

	// Fitting
	m_fitGroup = addGroup(&grid);
	grid->addWidget(new QLabel(tr("Fitting"), m_fitGroup), 0, 0, 1, 3);
	addActionButton(grid, 1, 0, "itemAdjustFrameToImage", "fitFrame", QString("F>C"), tr("Fit frame to content"));
	addActionButton(grid, 1, 1, "itemAdjustImageToFrame", "fitContent", QString("C>F"), tr("Fit content to frame"));
	addActionButton(grid, 1, 2, "itemAdjustFrameHeightToText", "fitText", QString("H>T"), tr("Fit frame height to text"));

	m_row->addStretch(1);

	connect(m_ScMW, &ScribusMainWindow::UpdateRequest, this, &ScrimbleControlPanel::handleUpdateRequest);
	updateFromSelection();
}

void ScrimbleControlPanel::applyIndent(int which, double value)
{
	if (m_updating || !firstItem())
		return;
	const double points = value / m_doc->unitRatio();
	ParagraphStyle style;
	if (which == 0)
		style.setLeftMargin(points);
	else if (which == 1)
		style.setFirstIndent(points);
	else
		style.setRightMargin(points);
	m_doc->itemSelection_ApplyParagraphStyle(style);
}

// Rectangles (with or without rounded corners) only: other shapes have their own outlines.
bool ScrimbleControlPanel::hasCorners(const PageItem* item)
{
	return item && (item->isImageFrame() || item->isTextFrame() || item->isPolygon())
		&& (item->FrameType == 0 || item->FrameType == 2) && !item->ClipEdited;
}

void ScrimbleControlPanel::applyCorner(double value)
{
	if (m_updating || !firstItem())
		return;
	const double radius = value / m_doc->unitRatio();
	for (int i = 0; i < m_doc->m_Selection->count(); ++i)
	{
		PageItem* item = m_doc->m_Selection->itemAt(i);
		if (!hasCorners(item) || item->locked())
			continue;
		item->setCornerRadius(radius);
		if (item->cornerRadius() > 0)
			item->SetFrameRound();
		else
		{
			item->SetRectFrame();
			item->FrameType = 0;
		}
		m_doc->setRedrawBounding(item);
		item->update();
	}
	m_doc->regionsChanged()->update(QRectF());
	m_doc->changed();
	m_doc->changedPagePreview();
	scheduleUpdate();
}

void ScrimbleControlPanel::applyScaleShear()
{
	if (m_updating || !firstItem())
		return;
	const double sx = m_scaleX->value() / 100.0;
	const double sy = m_scaleY->value() / 100.0;
	const double degrees = m_shearSpin->value();
	if (qFuzzyCompare(sx, 1.0) && qFuzzyCompare(sy, 1.0) && qFuzzyIsNull(degrees))
		return;
	QTransform matrix;
	matrix.shear(-std::tan(degrees * 3.14159265358979323846 / 180.0), 0.0);
	matrix.scale(sx, sy);
	m_doc->itemSelection_Transform(0, matrix, m_ScMW->propertiesPalette->xyzPal->basePointWidget->selectedAnchor());
	m_doc->regionsChanged()->update(QRectF());
	m_doc->changed();
	m_doc->changedPagePreview();
	// Ready for the next entry.
	m_updating = true;
	m_scaleX->setValue(100.0);
	m_scaleY->setValue(100.0);
	m_shearSpin->setValue(0.0);
	m_updating = false;
	scheduleUpdate();
}

void ScrimbleControlPanel::setWrap(int mode)
{
	if (m_updating || !firstItem())
		return;
	const PageItem::TextFlowMode flow = (mode == 0) ? PageItem::TextFlowDisabled
		: (mode == 1) ? PageItem::TextFlowUsesBoundingBox : PageItem::TextFlowUsesFrameShape;
	for (int i = 0; i < m_doc->m_Selection->count(); ++i)
		m_doc->m_Selection->itemAt(i)->setTextFlowMode(flow);
	m_doc->changed();
	m_doc->changedPagePreview();
	m_doc->invalidateAll();
	m_doc->regionsChanged()->update(QRectF());
	scheduleUpdate();
}

void ScrimbleControlPanel::setDoc(ScribusDoc* doc)
{
	if (m_doc == doc)
		return;
	unsetDoc();
	m_doc = doc;
	if (!m_doc || !m_row)
		return;
	if (m_fontCombo)
		m_fontCombo->rebuildList(m_doc);
	if (m_paraStyleCombo)
		m_paraStyleCombo->setDoc(m_doc);
	if (m_charStyleCombo)
		m_charStyleCombo->setDoc(m_doc);
	if (m_fillCombo)
	{
		m_fillCombo->setColors(m_doc->PageColors, true);
		m_strokeCombo->setColors(m_doc->PageColors, true);
	}
	connect(m_doc->m_Selection, &Selection::selectionChanged, this, &ScrimbleControlPanel::scheduleUpdate);
	connect(m_doc, &ScribusDoc::docChanged, this, &ScrimbleControlPanel::scheduleUpdate);
	scheduleUpdate();
}

void ScrimbleControlPanel::unsetDoc()
{
	if (m_doc)
	{
		disconnect(m_doc->m_Selection, nullptr, this, nullptr);
		disconnect(m_doc, nullptr, this, nullptr);
	}
	m_doc = nullptr;
	if (m_paraStyleCombo)
		m_paraStyleCombo->setDoc(nullptr);
	if (m_charStyleCombo)
		m_charStyleCombo->setDoc(nullptr);
	updateFromSelection();
}

void ScrimbleControlPanel::scheduleUpdate()
{
	if (m_pending)
		return;
	m_pending = true;
	QTimer::singleShot(0, this, &ScrimbleControlPanel::updateFromSelection);
}

// Blank when nothing is selected (not the fields' leftover numbers), as InDesign's panel is.
void ScrimbleControlPanel::syncMirrors(bool haveItem)
{
	for (const Mirror& m : std::as_const(m_mirrors))
	{
		if (m.mirror->hasFocus())
			continue; // being typed into
		m.mirror->setDecimals(m.source->decimals());
		m.mirror->setRange(m.source->minimum(), m.source->maximum());
		m.mirror->setSuffix(haveItem ? m.source->suffix() : QString());
		m.mirror->setSingleStep(m.source->singleStep());
		m.mirror->setSpecialValueText(haveItem ? QString() : QString(" "));
		m.mirror->setValue(haveItem ? m.source->value() : m.source->minimum());
		m.mirror->setEnabled(haveItem && m.source->isEnabled());
	}
}

void ScrimbleControlPanel::updateText(PageItem* item)
{
	const CharStyle& cs = item->currentCharStyle();
	const ParagraphStyle& ps = item->currentStyle();
	m_fontCombo->blockSignals(true);
	m_fontCombo->setCurrentFont(cs.font().scName());
	m_fontCombo->blockSignals(false);
	m_sizeSpin->setValue(cs.fontSize() / 10.0);
	m_leadingSpin->setValue(ps.lineSpacingMode() == ParagraphStyle::FixedLineSpacing ? ps.lineSpacing() : 0.0);
	m_trackingSpin->setValue(cs.tracking() / 10.0);
	if (const PageItem_TextFrame* frame = item->asTextFrame())
		m_columnsSpin->setValue(frame->columns());
	const double indents[3] = { ps.leftMargin(), ps.firstIndent(), ps.rightMargin() };
	for (int i = 0; i < 3; ++i)
	{
		m_indentSpins[i]->setSuffix(unitGetSuffixFromIndex(m_doc->unitIndex()));
		if (!m_indentSpins[i]->hasFocus())
			m_indentSpins[i]->setValue(indents[i] * m_doc->unitRatio());
	}
	const int alignment = static_cast<int>(ps.alignment());
	if (alignment >= 0 && alignment < 4)
		m_alignButtons[alignment]->setChecked(true);
	QString parStyle = item->itemText.defaultStyle().parent();
	if (parStyle.isEmpty())
		parStyle = CommonStrings::DefaultParagraphStyle;
	m_paraStyleCombo->blockSignals(true);
	m_paraStyleCombo->setDefaultStyle(parStyle);
	m_paraStyleCombo->setStyle(ps.parent());
	m_paraStyleCombo->blockSignals(false);
	m_charStyleCombo->blockSignals(true);
	m_charStyleCombo->setStyle(cs.parent());
	m_charStyleCombo->blockSignals(false);
}

void ScrimbleControlPanel::updateFromSelection()
{
	m_pending = false;
	if (!m_fitGroup)
		return; // not built yet
	PageItem* item = firstItem();
	const bool have = (item != nullptr);
	const bool isText = have && item->isTextFrame();

	m_updating = true;
	// Blank, not zero, when there is nothing to show.
	for (QDoubleSpinBox* spin : { m_weightSpin, m_opacitySpin })
	{
		spin->setSpecialValueText(have ? QString() : QString(" "));
		if (!have)
			spin->setValue(spin->minimum());
	}
	if (!have)
	{
		m_fillCombo->setCurrentIndex(-1);
		m_strokeCombo->setCurrentIndex(-1);
		m_lineCombo->setCurrentIndex(-1);
	}
	for (QWidget* group : std::as_const(m_textGroups))
		group->setVisible(isText);
	for (QWidget* group : std::as_const(m_objectGroups))
		group->setEnabled(have);
	m_fitGroup->setVisible(have && (item->isImageFrame() || item->isTextFrame()));
	syncMirrors(have);
	// SCRIMBLE 2026-12-24
	for (QDoubleSpinBox* spin : { m_scaleX, m_scaleY, m_shearSpin, m_cornerSpin })
		spin->setSpecialValueText(QString());
	if (have)
	{
		m_scaleX->setValue(100.0);
		m_scaleY->setValue(100.0);
		m_shearSpin->setValue(0.0);
		m_cornerSpin->setSuffix(unitGetSuffixFromIndex(m_doc->unitIndex()));
		if (!m_cornerSpin->hasFocus())
			m_cornerSpin->setValue(hasCorners(item) ? item->cornerRadius() * m_doc->unitRatio() : 0.0);
		m_cornerSpin->setEnabled(hasCorners(item));
	}
	else
	{
		for (QDoubleSpinBox* spin : { m_scaleX, m_scaleY, m_shearSpin, m_cornerSpin })
		{
			spin->setSpecialValueText(QString(" "));
			spin->setValue(spin->minimum());
		}
	}

	for (QToolButton* button : std::as_const(m_actionButtons))
	{
		const QAction* action = m_ScMW->scrActions.value(button->property("scrimbleAction").toString()).data();
		button->setEnabled(action && action->isEnabled());
		// Flip is a press, not a setting that stays lit (the commands are checkable for other reasons).
		const bool stays = action && action->isCheckable() && button->property("scrimbleAction").toString().startsWith("typeEffect");
		button->setCheckable(stays);
		button->setChecked(stays && action->isChecked());
	}

	if (have)
	{
		m_refPointWidget->setSelectedAnchor(m_ScMW->propertiesPalette->xyzPal->basePointWidget->selectedAnchor());
		m_fillCombo->setCurrentColor(item->fillColor());
		m_strokeCombo->setCurrentColor(item->lineColor());
		if (!m_weightSpin->hasFocus())
			m_weightSpin->setValue(item->lineWidth());
		m_lineCombo->setCurrentIndex(m_lineCombo->findData(static_cast<int>(item->lineStyle())));
		if (!m_opacitySpin->hasFocus())
			m_opacitySpin->setValue(qRound((1.0 - item->fillTransparency()) * 100.0));
		const PageItem::TextFlowMode flow = item->textFlowMode();
		m_wrapButtons[0]->setChecked(flow == PageItem::TextFlowDisabled);
		m_wrapButtons[1]->setChecked(flow == PageItem::TextFlowUsesBoundingBox);
		m_wrapButtons[2]->setChecked(flow == PageItem::TextFlowUsesFrameShape);
		if (isText)
			updateText(item);
	}
	else
	{
		for (QToolButton* button : m_wrapButtons)
			button->setChecked(false);
	}
	m_updating = false;

	// Two rows high, plus the thin slide bar.
	m_scroll->setFixedHeight(m_content->sizeHint().height() + 6);
}

void ScrimbleControlPanel::handleUpdateRequest(int updateFlags)
{
	if (!m_doc)
		return;
	if ((updateFlags & reqParaStylesUpdate) && m_paraStyleCombo)
		m_paraStyleCombo->updateStyleList();
	if ((updateFlags & reqCharStylesUpdate) && m_charStyleCombo)
		m_charStyleCombo->updateStyleList();
	if ((updateFlags & (reqDefFontListUpdate | reqDocFontListUpdate)) && m_fontCombo)
		m_fontCombo->rebuildList(m_doc);
	if ((updateFlags & reqColorsUpdate) && m_fillCombo)
	{
		m_fillCombo->setColors(m_doc->PageColors, true);
		m_strokeCombo->setColors(m_doc->PageColors, true);
	}
}
