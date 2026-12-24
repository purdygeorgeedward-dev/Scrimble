/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblestatus.h - InDesign-style status bar items (ANDROID PORT 2026-12-21)

    Status bar items of the Scrimble workspace, from the approved mockup
    (Dec 21, 2026): a live preflight dot (green "No errors", red with the
    number of problems; tap opens the Preflight Verifier) and the parent
    (master) page of the current page. The page, zoom and layer items are
    Scribus's own status bar widgets.

    The live check runs Scribus's own preflight checks (DocumentChecker) on
    the document's current profile, a few seconds after the last change, so
    typing is not slowed down. Unlike the Preflight Verifier it does not
    update marks, so it never changes the document itself.
 ***************************************************************************/

#ifndef SCRIMBLESTATUS_H
#define SCRIMBLESTATUS_H

#include <QPointer>
#include <QWidget>

#include "scribusapi.h"

class QLabel;
class QTimer;
class QToolButton;
class ScribusDoc;
class ScribusMainWindow;

class SCRIBUS_API ScrimbleStatusItems : public QWidget
{
	Q_OBJECT

public:
	explicit ScrimbleStatusItems(ScribusMainWindow* mw, QWidget* parent);

	void setDoc(ScribusDoc* doc);
	void unsetDoc();

public slots:
	void languageChange();

private slots:
	void scheduleCheck();
	void runCheck();
	void updateParentPage();
	void updateProfile(); // SCRIMBLE 2026-12-24

protected:
	void changeEvent(QEvent* e) override;

private:
	void showResult(int problems);

	ScribusMainWindow* m_ScMW {nullptr};
	QPointer<ScribusDoc> m_doc;
	QToolButton* m_preflightButton {nullptr};
	QLabel* m_parentPageLabel {nullptr};
	QLabel* m_profileLabel {nullptr}; // SCRIMBLE 2026-12-24
	QTimer* m_checkTimer {nullptr};
	QTimer* m_pageTimer {nullptr};
	int m_problems {-1};
};

#endif
