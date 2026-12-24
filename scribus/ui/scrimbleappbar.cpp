/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbleappbar.cpp - InDesign-style application bar (SCRIMBLE 2026-12-24)
 ***************************************************************************/

#include "scrimbleappbar.h"

#include <QAction>
#include <QEvent>
#include <QMenu>
#include <QToolButton>

#include "scraction.h"
#include "scribus.h"
#include "ui/scrimbletoolicons.h"

ScrimbleAppBar::ScrimbleAppBar(ScribusMainWindow* mw)
	: QToolBar(tr("Application bar"), mw),
	  m_ScMW(mw)
{
	setObjectName("ScrimbleAppBar");
	setMovable(false);
	setAllowedAreas(Qt::TopToolBarArea);
	setIconSize(QSize(18, 18));
	setStyleSheet("QToolButton { min-height: 0px; padding: 2px 6px; margin: 0px; }"
				  "QToolButton::menu-indicator { image: none; width: 0px; }");

	m_homeButton = new QToolButton(this);
	m_homeButton->setAutoRaise(true);
	m_homeButton->setIcon(ScrimbleToolIcons::icon("home"));
	m_homeButton->setPopupMode(QToolButton::InstantPopup);
	m_homeMenu = new QMenu(m_homeButton);
	connect(m_homeMenu, &QMenu::aboutToShow, this, &ScrimbleAppBar::fillHomeMenu);
	m_homeButton->setMenu(m_homeMenu);
	addWidget(m_homeButton);

	auto* space = new QWidget(this);
	space->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	addWidget(space);

	m_workspaceButton = new QToolButton(this);
	m_workspaceButton->setAutoRaise(true);
	m_workspaceButton->setPopupMode(QToolButton::InstantPopup);
	m_workspaceMenu = new QMenu(m_workspaceButton);
	m_workspaceButton->setMenu(m_workspaceMenu);
	addWidget(m_workspaceButton);

	m_searchButton = new QToolButton(this);
	m_searchButton->setAutoRaise(true);
	m_searchButton->setIcon(ScrimbleToolIcons::icon("search"));
	m_searchButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	connect(m_searchButton, &QToolButton::clicked, this, [this]() {
		ScrAction* search = m_ScMW->scrActions.value("helpActionSearch").data();
		if (search)
			search->trigger();
	});
	addWidget(m_searchButton);

	languageChange();
}

void ScrimbleAppBar::fillHomeMenu()
{
	m_homeMenu->clear();
	for (const char* name : { "fileNew", "fileNewFromTemplate", "fileOpen" })
	{
		ScrAction* action = m_ScMW->scrActions.value(name).data();
		if (action)
			m_homeMenu->addAction(action);
	}
	QMenu* recent = m_ScMW->recentFilesMenu();
	if (recent)
		m_homeMenu->addMenu(recent);
}

void ScrimbleAppBar::changeEvent(QEvent* e)
{
	if (e->type() == QEvent::LanguageChange)
		languageChange();
	QToolBar::changeEvent(e);
}

void ScrimbleAppBar::languageChange()
{
	setWindowTitle(tr("Application bar"));
	m_homeButton->setToolTip(tr("Home: new, open and recent documents"));
	m_workspaceButton->setText(tr("Essentials") + QString::fromUtf8(" \xE2\x96\xBE"));
	m_workspaceButton->setToolTip(tr("Workspace"));
	m_searchButton->setText(tr("Search"));
	m_searchButton->setToolTip(tr("Search for a command"));

	m_workspaceMenu->clear();
	QAction* essentials = m_workspaceMenu->addAction(tr("Essentials"));
	essentials->setCheckable(true);
	essentials->setChecked(true);
	essentials->setEnabled(false); // the only workspace so far
	QAction* reset = m_workspaceMenu->addAction(tr("Reset Essentials"));
	connect(reset, &QAction::triggered, this, &ScrimbleAppBar::resetRequested);
}
