/***************************************************************************
 *   Copyright (C) 2023 by Martin Reininger                                *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.         *
 ***************************************************************************/

/*
For general Scribus copyright and licensing information please refer
to the COPYING file provided with the program.
*/


#include "dock_manager.h"

#include <QGuiApplication> // ANDROID PORT 2026-12-21
#include <QMenu>
#include <QScreen> // ANDROID PORT 2026-12-21
#include "third_party/Qt-Advanced-Docking-System/src/DockAreaWidget.h"
#include "ui/docks/dock_centralwidget.h"

#include "iconmanager.h"
#include "prefsmanager.h"
#include "scribusapp.h"
#include "ui/aligndistribute.h"
#include "ui/bookmarkpalette.h"
#include "ui/contentpalette.h"
#include "ui/inlinepalette.h"
#include "ui/layers.h"
#include "ui/outlinepalette.h"
#include "ui/pagepalette.h"
#include "ui/propertiespalette.h"
#include "ui/scrimbleworkspace.h" // ANDROID PORT 2026-12-21
#include "ui/scrapbookpalette.h"
#include "ui/symbolpalette.h"
#include "undogui.h"


/* ********************************************************************************* *
 *
 * Constructor + Setup
 *
 * ********************************************************************************* */

DockManager::DockManager(QWidget *parent)
	: CDockManager(parent)
{
	dockCenter = new DockCentralWidget();
	auto *areaCenter = CDockManager::setCentralWidget(dockCenter);
	areaCenter->setAllowedAreas(LeftDockWidgetArea | RightDockWidgetArea);

	setStyleSheet(""); // reset style sheet to use custom icons

	connect( ScQApp, SIGNAL(iconSetChanged()), this, SLOT(iconSetChange()) );
}

void DockManager::setupDocks()
{
	alignDistributePalette = new AlignDistributePalette();
	bookPalette = new BookPalette(this);
	contentPalette = new ContentPalette(this);
	inlinePalette = new InlinePalette(this);
	layerPalette = new LayerPalette(this);
	outlinePalette = new OutlinePalette(this);
	pagePalette = new PagePalette((QWidget *) this->parent());
	propertiesPalette = new PropertiesPalette(this);
	scrapbookPalette = new Biblio(this);
	symbolPalette = new SymbolPalette(this);
	undoPalette = new UndoPalette(this);

	// Apply common configuration for each palette
	configureDock(alignDistributePalette);
	configureDock(bookPalette);
	configureDock(contentPalette);
	configureDock(inlinePalette);
	configureDock(layerPalette);
	configureDock(outlinePalette);
	configureDock(pagePalette);
	configureDock(propertiesPalette);
	configureDock(scrapbookPalette);
	configureDock(symbolPalette);
	configureDock(undoPalette);

	// Panel ToolProperties
	//    PanelToolProperties * panelTest = new PanelToolProperties();
	//    dockToolProperties->setWidget(panelTest);
	//    dockToolProperties->setFeature(ads::CDockWidget::NoTab, true);

}

void DockManager::setCentralWidget(QWidget *widget)
{
	dockCenter->setWidget(widget);
}

/* ********************************************************************************* *
 *
 * Public Methods
 *
 * ********************************************************************************* */

void DockManager::initWorkspaces()
{
	createDefaultWorkspace();
//	restoreWorkspaceFromPrefs();
}

void DockManager::removeAllDockWidgets()
{
	QMap<QString, CDockWidget *> map = dockWidgetsMap();
	foreach (QString key, map.keys())
		removeDockWidget(map.value(key));
}

void DockManager::hideAllDocks()
{
	foreach (CDockWidget *dock, this->dockWidgets())
	{
		if(dock->isCentralWidget())
			continue;
		dock->closeDockWidget();
	}

	foreach (CFloatingDockContainer *dockContainer, this->floatingWidgets())
	{
		dockContainer->close();
	}
}

void DockManager::toggleDocksVisibility()
{
	QString perspective = "_allpaletteshidden";

	if(perspectiveNames().contains(perspective))
	{
		openPerspective(perspective);
		removePerspective(perspective);
		m_dockTemporaryHidden = false;
	}
	else
	{
		addPerspective(perspective);
		hideAllDocks();
		m_dockTemporaryHidden = true;

//		qDebug() << Q_FUNC_INFO << this->dockWidgets();
//		qDebug() << Q_FUNC_INFO << this->floatingWidgets();
	}

}

bool DockManager::hasTemporaryHiddenDocks()
{
	return m_dockTemporaryHidden;
}

CDockAreaWidget *DockManager::addDockFromPlugin(CDockWidget *dock, bool closed)
{
	CDockAreaWidget *a = addDockWidget(RightDockWidgetArea, dock, dockCenter->dockAreaWidget());
	dock->toggleView(!closed);	
	updateIcon(dock);
	configureDock(dock);
	return a;
}

void DockManager::restoreWorkspaceFromPrefs()
{
	QByteArray ba = PrefsManager::instance().appPrefs.uiPrefs.adsDockState;

	if(ba.isEmpty())
		return;

	this->restoreState(ba);
}

void DockManager::saveWorkspaceToPrefs()
{
	PrefsManager::instance().appPrefs.uiPrefs.adsDockState = this->saveState();
}

void DockManager::iconSetChange()
{
	// Update all icons of each docked CDockContainer
	updateIcons(this->dockWidgets());

	// Update all icons of each floating CFloatingDockContainer
	foreach (CFloatingDockContainer *dockContainer, this->floatingWidgets())
		updateIcons(dockContainer->dockWidgets());
}

void DockManager::restoreHiddenWorkspace()
{
	if (m_dockTemporaryHidden)
		toggleDocksVisibility();
}

void DockManager::updateIcons(QList<CDockWidget *> dockWidgets)
{
	foreach (CDockWidget *dock, dockWidgets)
		updateIcon(dock);
}

void DockManager::updateIcon(CDockWidget *dockWidget)
{
	IconManager &iconManager = IconManager::instance();

	dockWidget->dockAreaWidget()->titleBarButton(ads::TitleBarButtonClose)->setIcon(iconManager.loadIcon("close", 12));
	dockWidget->dockAreaWidget()->titleBarButton(ads::TitleBarButtonUndock)->setIcon(iconManager.loadIcon("dock-float", 16));
	dockWidget->dockAreaWidget()->titleBarButton(ads::TitleBarButtonTabsMenu)->setIcon(iconManager.loadIcon("menu-down", 16));
	dockWidget->dockAreaWidget()->titleBarButton(ads::TitleBarButtonAutoHide)->setIcon(iconManager.loadIcon("dock-auto-hide", 16));
	dockWidget->dockAreaWidget()->titleBarButton(ads::TitleBarButtonMinimize)->setIcon(iconManager.loadIcon("dock-minimize", 16));

	for (auto tabCloseButton : dockWidget->dockAreaWidget()->findChildren<QAbstractButton*>("tabCloseButton"))
		tabCloseButton->setIcon(iconManager.loadIcon("close", 12));
}

void DockManager::configureDock(CDockWidget *dock)
{
	/*
	* MinimumSizeHintFromContent
	* MinimumSizeHintFromDockWidgetMinimumSize
	* MinimumSizeHintFromContentMinimumSize
	*/

	dock->setMinimumSizeHintMode(CDockWidget::MinimumSizeHintFromDockWidgetMinimumSize);
	// ANDROID PORT 2026-12-21: on a phone a panel may not be wider than the screen ("Resize everything for phones.").
	// Its contents scroll instead.
	// dock->setMinimumWidth(dock->widget()->minimumSizeHint().width());
	int dockMinWidth = dock->widget()->minimumSizeHint().width();
	if (ScrimbleWorkspace::isPhone())
	{
		const QScreen* screen = QGuiApplication::primaryScreen();
		if (screen != nullptr)
			dockMinWidth = qMin(dockMinWidth, screen->availableGeometry().width() * 9 / 10);
	}
	dock->setMinimumWidth(dockMinWidth);
	connect( dock, &CDockWidget::viewToggled, this, &DockManager::restoreHiddenWorkspace);
}

void DockManager::createDefaultWorkspace()
{
	// ANDROID PORT 2026-12-21: Scrimble workspace (approved mockup, Dec 21, 2026). Every panel goes into one area on the
	// right and starts closed; the panel strip on the right edge (ui/scrimblepanelstrip.cpp) opens one at a time,
	// beside the page in landscape or as a sheet along the bottom in portrait. The Window menu still opens any panel.
	if (ScrimbleWorkspace::isEnabled())
	{
		auto *areaCenter = dockCenter->dockAreaWidget();
		auto *areaPanels = addDockWidget(RightDockWidgetArea, propertiesPalette, areaCenter);
		const QList<CDockWidget*> others = { contentPalette, pagePalette, layerPalette, alignDistributePalette, outlinePalette,
											 scrapbookPalette, symbolPalette, inlinePalette, bookPalette, undoPalette };
		for (CDockWidget* dock : others)
			addDockWidgetTabToArea(dock, areaPanels);
		propertiesPalette->closeDockWidget();
		for (CDockWidget* dock : others)
			dock->closeDockWidget();
		this->addPerspective("Default");
		return;
	}

// ANDROID PORT 2026-12-12: original Scribus default layout, back in use (InDesign-style layout put off by the owner).
// #if 0 // ANDROID PORT 2026-12-11: original Scribus default layout, kept for reference. Replaced by the InDesign-style layout below.
	/************************************************************
	 *
	 *
	 *      LAYOUT SCHEME
	 *
	 *        290px     290px           *             290px
	 *     |---------|---------|-------------------|---------|
	 *     |  Left   |  Center |      Center       |  Right  |
	 * 3/4 |         |  Left   |                   |         |
	 *     |         |         |                   |         |
	 *     |         |         |                   |         |
	 *     |---------|         |                   |         |
	 * 1/4 | Bottom  |         |                   |         |
	 *     | Left    |         |                   |         |
	 *     |---------|---------|-------------------|---------|
	 *
	 *
	 *************************************************************/

	auto *areaCenter = dockCenter->dockAreaWidget();

	// Left
	auto *areaLeft = addDockWidget(LeftDockWidgetArea, pagePalette, areaCenter);
	addDockWidgetTabToArea(outlinePalette, areaLeft);

	// Left	Center
	auto *areaCenterLeft = addDockWidget(LeftDockWidgetArea, inlinePalette, areaCenter);
	addDockWidgetTabToArea(scrapbookPalette, areaCenterLeft);
	addDockWidgetTabToArea(bookPalette, areaCenterLeft);
	addDockWidgetTabToArea(symbolPalette, areaCenterLeft);

	// Left Bottom
	auto *areaLeftBottom = addDockWidget(BottomDockWidgetArea, layerPalette, areaLeft);
	addDockWidgetTabToArea(alignDistributePalette, areaLeftBottom);
	addDockWidgetTabToArea(undoPalette, areaLeftBottom);

	// Right Panel
	auto *areaRight = addDockWidget(RightDockWidgetArea, propertiesPalette, areaCenter);
	addDockWidget(CenterDockWidgetArea, contentPalette, areaRight);

	// Top Panel
	//    auto * areaTop = addDockWidget(TopDockWidgetArea, dockToolProperties);
	//    areaTop->setAllowedAreas(NoDockWidgetArea);
	//    areaTop->setDockAreaFlag(CDockAreaWidget::HideSingleWidgetTitleBar, true);

	// Resizing area height of left and bottom-left
	int heightL = areaLeft->height();
	setSplitterSizes(areaLeft, {heightL * 3 / 4, heightL * 1 / 4});

	// Resizing area width of left, center-left, center and right
	int widthCL = areaCenter->width();
	int panelWidth = 290;
	setSplitterSizes(areaCenter, {panelWidth, panelWidth, widthCL - 3 * panelWidth, panelWidth});


	// hide panels that are not visible in default workspace
	inlinePalette->closeDockWidget();
	scrapbookPalette->closeDockWidget();
	bookPalette->closeDockWidget();
	symbolPalette->closeDockWidget();
	layerPalette->closeDockWidget();
	undoPalette->closeDockWidget();
	outlinePalette->closeDockWidget();

	// active palettes
	areaLeft->setCurrentDockWidget(pagePalette);
	areaRight->setCurrentDockWidget(propertiesPalette);
	areaLeftBottom->setCurrentDockWidget(alignDistributePalette);

	// add perspective for a later usage, like reset workspace to default.
// #endif

#if defined(Q_OS_ANDROID)
	// ANDROID PORT 2026-12-12: a phone screen is too narrow for the panels beside the page,
	// so on Android every panel starts closed. They open from the Windows menu as usual.
	pagePalette->closeDockWidget();
	propertiesPalette->closeDockWidget();
	contentPalette->closeDockWidget();
	alignDistributePalette->closeDockWidget();
#endif

#if 0 // ANDROID PORT 2026-12-12: InDesign-style layout, put off by the owner ("When you get to the InDesign style layout, stop."). Not compiled.
	/************************************************************
	 *
	 *      INDESIGN-STYLE LAYOUT (ANDROID PORT 2026-12-11)
	 *
	 *   Tools  |            Document             | Panels | icon
	 *   (left  |                                 | (open) | strip
	 *   bar)   |                                 |        |
	 *
	 * Tools: the Tools tool bar on the left (scribus.cpp).
	 * Panels: Properties and Content open, tabbed, on the right.
	 * The other panels are collapsed to an icon strip on the right edge
	 * and open over the document when their icon is pressed, like
	 * InDesign's collapsed panels. On phones (Android) every panel,
	 * Properties and Content too, is in the icon strip so the page gets
	 * the whole screen.
	 *
	 *************************************************************/

	auto *areaCenter = dockCenter->dockAreaWidget();
#if defined(Q_OS_ANDROID)
	const bool compact = true;
#else
	const bool compact = false;
#endif

	CDockAreaWidget *areaRight = nullptr;
	if (!compact)
	{
		areaRight = addDockWidget(RightDockWidgetArea, propertiesPalette, areaCenter);
		addDockWidgetTabToArea(contentPalette, areaRight);
		int widthC = areaCenter->width();
		int panelWidth = 290;
		setSplitterSizes(areaCenter, {widthC - panelWidth, panelWidth});
	}

	QList<CDockWidget *> collapsed;
	if (compact)
		collapsed << propertiesPalette << contentPalette;
	collapsed << pagePalette << layerPalette << alignDistributePalette << outlinePalette
			  << scrapbookPalette << symbolPalette << inlinePalette << bookPalette << undoPalette;
	for (CDockWidget *dock : collapsed)
		addAutoHideDockWidget(SideBarRight, dock);

	if (areaRight)
		areaRight->setCurrentDockWidget(propertiesPalette);
#endif // InDesign-style layout

	this->addPerspective("Default");
}
