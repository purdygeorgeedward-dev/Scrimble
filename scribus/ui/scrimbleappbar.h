/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbleappbar.h - InDesign-style application bar (SCRIMBLE 2026-12-24)

    The slim bar across the top of InDesign's screen: Home on the left, the
    workspace switcher ("Essentials") and Search on the right. Home opens a
    menu of New, Open and recent documents (there is no Home screen yet).
    Search is Scribus's own search for commands.
 ***************************************************************************/

#ifndef SCRIMBLEAPPBAR_H
#define SCRIMBLEAPPBAR_H

#include <QToolBar>

#include "scribusapi.h"

class QEvent;
class QMenu;
class QToolButton;
class ScribusMainWindow;

class SCRIBUS_API ScrimbleAppBar : public QToolBar
{
	Q_OBJECT

public:
	explicit ScrimbleAppBar(ScribusMainWindow* mw);

public slots:
	void languageChange();

signals:
	/// Essentials > Reset Essentials.
	void resetRequested();

protected:
	void changeEvent(QEvent* e) override;

private slots:
	void fillHomeMenu();
	void fillWorkspaceMenu();

private:
	// SCRIMBLE 2026-12-24 (list item 57): named workspaces, as in InDesign's workspace menu. A workspace is which of
	// the toolbox, Control panel, panel strip and Contextual Task Bar are shown, and which panel is open.
	QString currentWorkspace() const; ///< empty: Essentials
	QString layoutNow() const;
	void useWorkspace(const QString& name);
	void newWorkspace();
	void deleteWorkspace(const QString& name);
	void showWorkspaceName();

	ScribusMainWindow* m_ScMW {nullptr};
	QToolButton* m_homeButton {nullptr};
	QToolButton* m_workspaceButton {nullptr};
	QToolButton* m_searchButton {nullptr};
	QMenu* m_homeMenu {nullptr};
	QMenu* m_workspaceMenu {nullptr};
};

#endif
