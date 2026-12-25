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
#include <QInputDialog>
#include <QMenu>
#include <QToolButton>

#include "prefscontext.h"
#include "prefsfile.h"
#include "prefsmanager.h"
#include "scraction.h"
#include "scribus.h"
#include "ui/scmessagebox.h"
#include "ui/scrimblecontrolpanel.h"
#include "ui/scrimblepanelstrip.h"
#include "ui/scrimbletoolbox.h"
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
	connect(m_workspaceMenu, &QMenu::aboutToShow, this, &ScrimbleAppBar::fillWorkspaceMenu); // SCRIMBLE 2026-12-24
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
	// m_workspaceButton->setText(tr("Essentials") + QString::fromUtf8(" \xE2\x96\xBE"));   (2026-12-24: the workspace in use)
	showWorkspaceName();
	m_workspaceButton->setToolTip(tr("Workspace"));
	m_searchButton->setText(tr("Search"));
	m_searchButton->setToolTip(tr("Search for a command"));

	// Until 2026-12-24 the menu was filled here, with Essentials alone; fillWorkspaceMenu() does it now:
	// m_workspaceMenu->clear();
	// QAction* essentials = m_workspaceMenu->addAction(tr("Essentials"));
	// essentials->setCheckable(true);
	// essentials->setChecked(true);
	// essentials->setEnabled(false); // the only workspace so far
	// QAction* reset = m_workspaceMenu->addAction(tr("Reset Essentials"));
	// connect(reset, &QAction::triggered, this, &ScrimbleAppBar::resetRequested);
	fillWorkspaceMenu();
}

// SCRIMBLE 2026-12-24 (list item 57): workspaces ------------------------------------------------------------------------

namespace
{
	PrefsContext* workspacePrefs()
	{
		return PrefsManager::instance().prefsFile->getContext("scrimble");
	}

	QStringList workspaceNames()
	{
		return workspacePrefs()->get("workspaceNames", QString()).split('|', Qt::SkipEmptyParts);
	}
}

QString ScrimbleAppBar::currentWorkspace() const
{
	const QString name = workspacePrefs()->get("workspaceCurrent", QString());
	return workspaceNames().contains(name) ? name : QString();
}

void ScrimbleAppBar::showWorkspaceName()
{
	const QString name = currentWorkspace();
	m_workspaceButton->setText((name.isEmpty() ? tr("Essentials") : name) + QString::fromUtf8(" \xE2\x96\xBE"));
}

void ScrimbleAppBar::fillWorkspaceMenu()
{
	m_workspaceMenu->clear();
	const QString current = currentWorkspace();
	const QStringList names = workspaceNames();
	auto add = [this, current](const QString& label, const QString& name) {
		QAction* action = m_workspaceMenu->addAction(label);
		action->setCheckable(true);
		action->setChecked(name == current);
		connect(action, &QAction::triggered, this, [this, name]() { useWorkspace(name); });
	};
	add(tr("Essentials"), QString());
	for (const QString& name : names)
		add(name, name);
	m_workspaceMenu->addSeparator();
	const QString shown = current.isEmpty() ? tr("Essentials") : current;
	connect(m_workspaceMenu->addAction(tr("Reset %1").arg(shown)), &QAction::triggered, this, [this]() { useWorkspace(currentWorkspace()); });
	connect(m_workspaceMenu->addAction(tr("New Workspace...")), &QAction::triggered, this, [this]() { newWorkspace(); });
	if (names.isEmpty())
		return;
	QMenu* remove = m_workspaceMenu->addMenu(tr("Delete Workspace"));
	for (const QString& name : names)
		connect(remove->addAction(name), &QAction::triggered, this, [this, name]() { deleteWorkspace(name); });
}

// "toolbox,control,strip,taskbar,open panel"
QString ScrimbleAppBar::layoutNow() const
{
	const auto* control = m_ScMW->findChild<ScrimbleControlPanel*>();
	const ScrAction* taskBar = m_ScMW->scrActions.value("windowsScrimbleTaskBar").data();
	QStringList state;
	state << QString::number(m_ScMW->scrimbleToolbox && !m_ScMW->scrimbleToolbox->isHidden());
	state << QString::number(control && !control->isHidden());
	state << QString::number(m_ScMW->scrimblePanelStrip && !m_ScMW->scrimblePanelStrip->isHidden());
	state << QString::number(taskBar && taskBar->isChecked());
	state << (m_ScMW->scrimblePanelStrip ? m_ScMW->scrimblePanelStrip->openPanelName() : QString());
	return state.join(',');
}

void ScrimbleAppBar::useWorkspace(const QString& name)
{
	workspacePrefs()->set("workspaceCurrent", name);
	PrefsManager::instance().prefsFile->write();
	showWorkspaceName();

	ScrAction* taskBar = m_ScMW->scrActions.value("windowsScrimbleTaskBar").data();
	if (name.isEmpty())
	{
		if (taskBar)
			taskBar->setChecked(true);
		emit resetRequested();
		return;
	}
	const QStringList state = workspacePrefs()->get("workspace." + name, QString()).split(',');
	if (state.count() < 5)
		return;
	if (m_ScMW->scrimbleToolbox)
		m_ScMW->scrimbleToolbox->setVisible(state.at(0) == "1");
	if (auto* control = m_ScMW->findChild<ScrimbleControlPanel*>())
		control->setVisible(state.at(1) == "1");
	if (taskBar)
		taskBar->setChecked(state.at(3) == "1");
	if (ScrimblePanelStrip* strip = m_ScMW->scrimblePanelStrip)
	{
		strip->closeAll();
		strip->setVisible(state.at(2) == "1");
		if (!state.at(4).isEmpty())
			strip->showPanel(state.at(4));
	}
}

void ScrimbleAppBar::newWorkspace()
{
	QString name = QInputDialog::getText(m_ScMW, tr("New Workspace"), tr("Name:"));
	name = name.remove('|').simplified();
	if (name.isEmpty() || name == tr("Essentials"))
		return;
	QStringList names = workspaceNames();
	if (!names.contains(name))
		names << name;
	workspacePrefs()->set("workspaceNames", names.join('|'));
	workspacePrefs()->set("workspace." + name, layoutNow());
	workspacePrefs()->set("workspaceCurrent", name);
	PrefsManager::instance().prefsFile->write();
	showWorkspaceName();
}

void ScrimbleAppBar::deleteWorkspace(const QString& name)
{
	if (ScMessageBox::question(m_ScMW, tr("Delete Workspace"), tr("Delete the workspace \"%1\"?").arg(name),
			QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
		return;
	QStringList names = workspaceNames();
	names.removeAll(name);
	workspacePrefs()->set("workspaceNames", names.join('|'));
	workspacePrefs()->set("workspace." + name, QString());
	PrefsManager::instance().prefsFile->write();
	showWorkspaceName();
}
