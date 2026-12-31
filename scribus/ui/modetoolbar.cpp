/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
                          texttoolb.cpp  -  description
                             -------------------
    begin                : Sun Mar 10 2002
    copyright            : (C) 2002 by Franz Schmid
    email                : Franz.Schmid@altmuehlnet.de
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include <QToolTip>
#include <QEvent>
#include <QMenu>
#include <QPixmap>
#include <QToolButton>
#if defined(Q_OS_ANDROID)
#include <QScrollArea>
#include <QSizePolicy>
#include <QScroller>
#include <QActionGroup>
#include <QScrollBar>
#include "prefsmanager.h"
#include "prefsfile.h"
#include "prefscontext.h"
#endif

#include "modetoolbar.h"

#include "autoformbuttongroup.h"
#include "polyprops.h"
#include "scraction.h"
#include "scribus.h"
#include "scribusapp.h"
#include "scribusdoc.h"
#include "scrspinbox.h"

ModeToolBar::ModeToolBar(ScribusMainWindow* parent) : ScToolBar( tr("Tools"), "Tools", parent, Qt::Vertical)
{
	ValCount = 32;
	static double AutoShapes0[] = {0.0, 0.0, 0.0, 0.0, 100.0, 0.0, 100.0, 0.0, 100.0, 0.0, 100.0, 0.0,
									100.0, 100.0, 100.0, 100.0, 100.0, 100.0, 100.0, 100.0, 0.0, 100.0, 0.0, 100.0,
									0.0, 100.0, 0.0, 100.0, 0.0, 0.0, 0.0, 0.0};
	ShapeVals = AutoShapes0;
	m_ScMW = parent;
#if defined(Q_OS_ANDROID)
	this->addAction(m_ScMW->scrActions["toolsPan"]);
#endif
	this->addAction(m_ScMW->scrActions["toolsSelect"]);
	this->addAction(m_ScMW->scrActions["toolsInsertTextFrame"]);
	this->addAction(m_ScMW->scrActions["toolsInsertImageFrame"]);
	this->addAction(m_ScMW->scrActions["toolsInsertRenderFrame"]);
	this->addAction(m_ScMW->scrActions["toolsInsertTable"]);
	
	this->addAction(m_ScMW->scrActions["toolsInsertShape"]);
	autoFormButtonGroup = new AutoformButtonGroup( nullptr );
	m_ScMW->scrActions["toolsInsertShape"]->setMenu(autoFormButtonGroup);
	QToolButton* tb = dynamic_cast<QToolButton*>(this->widgetForAction(m_ScMW->scrActions["toolsInsertShape"]));
	tb->setPopupMode(QToolButton::DelayedPopup);
	m_ScMW->scrActions["toolsInsertShape"]->setIcon(QIcon(autoFormButtonGroup->getIconPixmap(0,16)));

	this->addAction(m_ScMW->scrActions["toolsInsertPolygon"]);
	insertPolygonButtonMenu = new QMenu();
	idInsertPolygonButtonMenu = insertPolygonButtonMenu->addAction( "Properties...", this, SLOT(GetPolyProps()));
	m_ScMW->scrActions["toolsInsertPolygon"]->setMenu(insertPolygonButtonMenu);
	QToolButton* tb2 = dynamic_cast<QToolButton*>(this->widgetForAction(m_ScMW->scrActions["toolsInsertPolygon"]));
	tb2->setPopupMode(QToolButton::DelayedPopup);

	this->addAction(m_ScMW->scrActions["toolsInsertArc"]);
	this->addAction(m_ScMW->scrActions["toolsInsertSpiral"]);
	this->addAction(m_ScMW->scrActions["toolsInsertLine"]);
	this->addAction(m_ScMW->scrActions["toolsInsertBezier"]);
	this->addAction(m_ScMW->scrActions["toolsInsertFreehandLine"]);

	propWidget = new QWidget();
	group1Layout = new QGridLayout( propWidget );
	group1Layout->setSpacing(3);
	group1Layout->setContentsMargins(3, 3, 3, 3);
	group1Layout->setAlignment( Qt::AlignTop );
	Angle = new ScrSpinBox( -180, 180, propWidget, 6 );
	Angle->setValue( 0 );
	AngleTxt = new QLabel( tr("Angle:"), propWidget );
	group1Layout->addWidget( Angle, 0, 1 );
	group1Layout->addWidget( AngleTxt, 0 , 0 );
	PWidth = new ScrSpinBox( 0, 100, propWidget, 0 );
	PWidth->setValue( 10 );
	PWidthTxt = new QLabel( tr("Width:"), propWidget );
	group1Layout->addWidget( PWidth, 1, 1 );
	group1Layout->addWidget( PWidthTxt, 1 , 0 );
	calPop = new QMenu();
	calValAct = new QWidgetAction(this);
	calValAct->setDefaultWidget(propWidget);
	calPop->addAction(calValAct);
	this->addAction(m_ScMW->scrActions["toolsInsertCalligraphicLine"]);
	m_ScMW->scrActions["toolsInsertCalligraphicLine"]->setMenu(calPop);
	QToolButton* tb3 = dynamic_cast<QToolButton*>(this->widgetForAction(m_ScMW->scrActions["toolsInsertCalligraphicLine"]));
	tb3->setPopupMode(QToolButton::DelayedPopup);

	this->addAction(m_ScMW->scrActions["toolsRotate"]);
	this->addAction(m_ScMW->scrActions["toolsZoom"]);
	this->addAction(m_ScMW->scrActions["toolsEditContents"]);
	this->addAction(m_ScMW->scrActions["toolsEditWithStoryEditor"]);
	this->addAction(m_ScMW->scrActions["toolsLinkTextFrame"]);
	this->addAction(m_ScMW->scrActions["toolsUnlinkTextFrame"]);
	this->addAction(m_ScMW->scrActions["toolsMeasurements"]);
	this->addAction(m_ScMW->scrActions["toolsCopyProperties"]);
	this->addAction(m_ScMW->scrActions["toolsEyeDropper"]);

#if defined(Q_OS_ANDROID)
	// Match the supplied two-column design references with existing Scribus
	// actions/icons. Pair common tools first; retain every extended Scribus tool.
	// The rail scrolls rather than imposing a tall minimum editor window.
	const char* toolOrder[] = {
		"toolsPan", "toolsSelect", "toolsEditContents",
		"toolsInsertTextFrame", "toolsInsertLine",
		"toolsInsertBezier", "toolsInsertFreehandLine",
		"toolsInsertImageFrame", "toolsInsertShape",
		"toolsInsertPolygon", "toolsRotate",
		"toolsInsertArc", "toolsInsertSpiral",
		"toolsMeasurements", "toolsEyeDropper",
		"toolsCopyProperties", "toolsZoom",
		"toolsInsertTable", "toolsInsertRenderFrame",
		"toolsLinkTextFrame", "toolsUnlinkTextFrame",
		"toolsEditWithStoryEditor", "toolsInsertCalligraphicLine"
	};
	// The mode actions are owned by the main window. Reuse their enabled,
	// checked, keyboard shortcut and signal state; no new editor commands.
	const auto originalActions = actions();
	for (QAction* action : originalActions)
		removeAction(action);
	auto* gridWidget = new QWidget(this);
	auto* toolGrid = new QGridLayout(gridWidget);
	toolGrid->setContentsMargins(2, 2, 2, 2);
	toolGrid->setHorizontalSpacing(2);
	toolGrid->setVerticalSpacing(2);
	toolGrid->setAlignment(Qt::AlignTop);
	toolGrid->setSizeConstraint(QLayout::SetMinimumSize);
	QList<QToolButton*> buttons;
	auto* toolboxMenu = new QMenu(gridWidget);
	auto* columnMenu = new QMenu(tr("Columns"), toolboxMenu);
	toolboxMenu->addMenu(columnMenu);
	auto* columnGroup = new QActionGroup(columnMenu);
	columnGroup->setExclusive(true);
	auto* prefsFile = PrefsManager::instance().prefsFile;
	auto* toolboxPrefs = prefsFile ? prefsFile->getContext("scrimble") : nullptr;
	const int initialColumns = qBound(1, toolboxPrefs ? toolboxPrefs->getInt("toolboxColumns", 2) : 2, 4);
	for (int columns = 1; columns <= 4; ++columns)
	{
		auto* action = columnMenu->addAction(columns == 1 ? tr("1 column") : tr("%1 columns").arg(columns));
		action->setCheckable(true);
		action->setData(columns);
		action->setChecked(columns == initialColumns);
		columnGroup->addAction(action);
	}
	auto* sizeMenu = new QMenu(tr("Tool size"), toolboxMenu);
	toolboxMenu->addMenu(sizeMenu);
	auto* sizeGroup = new QActionGroup(sizeMenu);
	sizeGroup->setExclusive(true);
	const int initialSize = qBound(30, toolboxPrefs ? toolboxPrefs->getInt("toolboxButtonSize", 34) : 34, 42);
	const int toolSizes[] = {30, 34, 42};
	const QString sizeLabels[] = {tr("Compact"), tr("Standard"), tr("Large")};
	for (int i = 0; i < 3; ++i)
	{
		auto* action = sizeMenu->addAction(sizeLabels[i]);
		action->setCheckable(true);
		action->setData(toolSizes[i]);
		action->setChecked(toolSizes[i] == initialSize);
		sizeGroup->addAction(action);
	}
	auto* settingsButton = new QToolButton(gridWidget);
	settingsButton->setText(QStringLiteral("⋮"));
	settingsButton->setToolTip(tr("Toolbox settings"));
	settingsButton->setAccessibleName(tr("Toolbox settings"));
	settingsButton->setMenu(toolboxMenu);
	settingsButton->setPopupMode(QToolButton::InstantPopup);
	settingsButton->setAutoRaise(true);
	for (const char* name : toolOrder)
	{
		QAction* action = m_ScMW->scrActions[QString::fromLatin1(name)];
		if (!action || !originalActions.contains(action))
			continue;
		auto* button = new QToolButton(gridWidget);
		button->setIconSize(iconSize());
		button->setAutoRaise(true);
		button->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
		// Keep native shape, polygon and calligraphy menus; on other tools,
		// a long press opens the toolbox settings, a tap executes the action.
		button->setObjectName(QString::fromLatin1(name));
		if (QMenu* nativeMenu = action->menu())
		{
			// QAction-associated menus can take over QToolButton's default
			// action. For these three, explicitly mirror the same native
			// action so a tap still selects the tool and a hold opens its menu.
			const auto sync = [button, action]() {
				button->setText(action->text());
				button->setIcon(action->icon());
				button->setToolTip(action->toolTip());
				button->setCheckable(action->isCheckable());
				button->setChecked(action->isChecked());
				button->setEnabled(action->isEnabled());
			};
			sync();
			connect(action, &QAction::changed, button, sync);
			connect(button, &QToolButton::clicked, action, &QAction::trigger);
			button->setMenu(nativeMenu);
		}
		else
		{
			button->setMenu(toolboxMenu);
			button->setDefaultAction(action);
		}
		button->setPopupMode(QToolButton::DelayedPopup);
		buttons << button;
	}
	auto* strip = new QScrollArea(this);
	strip->setFrameShape(QFrame::NoFrame);
	strip->setWidgetResizable(true);
	strip->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	strip->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	strip->setWidget(gridWidget);
	strip->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
	QScroller::grabGesture(strip->viewport(), QScroller::TouchGesture);
	// Relayout the existing buttons rather than destroying them, so current
	// mode, shortcuts and popup settings remain intact.
	auto applyLayout = [buttons, toolGrid, gridWidget, strip, settingsButton](int columns, int size) {
		toolGrid->removeWidget(settingsButton);
		toolGrid->addWidget(settingsButton, 0, 0, 1, columns);
		for (int i = 0; i < buttons.size(); ++i)
		{
			QToolButton* button = buttons.at(i);
			toolGrid->removeWidget(button);
			button->setFixedSize(size, size);
			button->setIconSize(QSize(size - 10, size - 10));
			toolGrid->addWidget(button, 1 + i / columns, i % columns);
		}
		toolGrid->invalidate();
		toolGrid->activate();
		const int barWidth = columns * size + 2 * (columns - 1) + 4 + strip->verticalScrollBar()->sizeHint().width();
		strip->setFixedWidth(barWidth);
	};
	applyLayout(initialColumns, initialSize);
	connect(columnGroup, &QActionGroup::triggered, this, [applyLayout, sizeGroup, initialSize, toolboxPrefs](QAction* action) {
		const int columns = action->data().toInt();
		const int size = sizeGroup->checkedAction() ? sizeGroup->checkedAction()->data().toInt() : initialSize;
		if (toolboxPrefs) toolboxPrefs->set("toolboxColumns", columns);
		applyLayout(columns, size);
	});
	connect(sizeGroup, &QActionGroup::triggered, this, [applyLayout, columnGroup, initialColumns, toolboxPrefs](QAction* action) {
		const int size = action->data().toInt();
		const int columns = columnGroup->checkedAction() ? columnGroup->checkedAction()->data().toInt() : initialColumns;
		if (toolboxPrefs) toolboxPrefs->set("toolboxButtonSize", size);
		applyLayout(columns, size);
	});
	setAllowedAreas(Qt::LeftToolBarArea);
	setMovable(false);
	addWidget(strip);
#endif

	languageChange();

	connect(autoFormButtonGroup, SIGNAL(FormSel(int,int,qreal*)), this, SLOT(SelShape(int,int,qreal*)));
	connect(Angle, SIGNAL(valueChanged(double)), this, SLOT(newCalValues()));
	connect(PWidth, SIGNAL(valueChanged(double)), this, SLOT(newCalValues()));
	connect(ScQApp, SIGNAL(iconSetChanged()), this, SLOT(iconSetChange()));
}

ModeToolBar::~ModeToolBar()
{
	delete calValAct;
	delete calPop;
}

void ModeToolBar::newCalValues()
{
	m_ScMW->doc->itemToolPrefs().calligraphicPenAngle = Angle->value();
	m_ScMW->doc->itemToolPrefs().calligraphicPenWidth = PWidth->value();
}

void ModeToolBar::GetPolyProps()
{
	PolygonProps* dia = new PolygonProps(m_ScMW, m_ScMW->doc->itemToolPrefs().polyCorners, m_ScMW->doc->itemToolPrefs().polyFactor, m_ScMW->doc->itemToolPrefs().polyUseFactor, m_ScMW->doc->itemToolPrefs().polyRotation, m_ScMW->doc->itemToolPrefs().polyCurvature, m_ScMW->doc->itemToolPrefs().polyInnerRot, m_ScMW->doc->itemToolPrefs().polyOuterCurvature);
	if (dia->exec())
	{
		dia->getValues(&m_ScMW->doc->itemToolPrefs().polyCorners, &m_ScMW->doc->itemToolPrefs().polyFactor, &m_ScMW->doc->itemToolPrefs().polyUseFactor, &m_ScMW->doc->itemToolPrefs().polyRotation, &m_ScMW->doc->itemToolPrefs().polyCurvature, &m_ScMW->doc->itemToolPrefs().polyInnerRot, &m_ScMW->doc->itemToolPrefs().polyOuterCurvature);
		m_ScMW->scrActions["toolsInsertPolygon"]->trigger();
	}
	delete dia;
}

void ModeToolBar::SelShape(int s, int c, qreal *vals)
{
	m_ScMW->scrActions["toolsInsertShape"]->setIcon(QIcon(autoFormButtonGroup->getIconPixmap(s, 16)));
	SubMode = s;
	ValCount = c;
	ShapeVals = vals;
	m_ScMW->scrActions["toolsInsertShape"]->setChecked(false);
	m_ScMW->scrActions["toolsInsertShape"]->setChecked(true);
}

void ModeToolBar::changeEvent(QEvent *e)
{
	if (e->type() == QEvent::LanguageChange)
	{
		languageChange();
	}
	else
		QWidget::changeEvent(e);
}

void ModeToolBar::setDoc(ScribusDoc* doc)
{
	Angle->setValue(doc->itemToolPrefs().calligraphicPenAngle);
	PWidth->setValue(doc->itemToolPrefs().calligraphicPenWidth);
}

void ModeToolBar::iconSetChange()
{
	m_ScMW->scrActions["toolsInsertShape"]->setIcon(QIcon(autoFormButtonGroup->getIconPixmap(0, 16)));
}

void ModeToolBar::languageChange()
{
	AngleTxt->setText(tr("Angle:"));
	PWidthTxt->setText(tr("Width:"));
	idInsertPolygonButtonMenu->setText( tr("Properties..."));
	ScToolBar::languageChange();
}
