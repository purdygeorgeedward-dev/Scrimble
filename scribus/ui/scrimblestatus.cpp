/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblestatus.cpp - InDesign-style status bar items (ANDROID PORT 2026-12-21)
 ***************************************************************************/

#include "scrimblestatus.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QTimer>
#include <QToolButton>

#include "documentchecker.h"
#include "scpage.h"
#include "scraction.h"
#include "scribus.h"
#include "scribusdoc.h"
#include "ui/scrimbleworkspace.h"

namespace
{
	QIcon dotIcon(const QColor& colour)
	{
		const int size = 32;
		QPixmap pix(size, size);
		pix.fill(Qt::transparent);
		QPainter p(&pix);
		p.setRenderHint(QPainter::Antialiasing, true);
		p.setPen(Qt::NoPen);
		p.setBrush(colour);
		p.drawEllipse(QRectF(6, 6, 20, 20));
		p.end();
		return QIcon(pix);
	}
}

ScrimbleStatusItems::ScrimbleStatusItems(ScribusMainWindow* mw, QWidget* parent)
	: QWidget(parent),
	  m_ScMW(mw)
{
	auto* layout = new QHBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(8);

	// SCRIMBLE 2026-12-24: InDesign's status bar names the preflight profile, then a red or green dot with the count.
	m_profileLabel = new QLabel(this);
	layout->addWidget(m_profileLabel);

	m_preflightButton = new QToolButton(this);
	m_preflightButton->setAutoRaise(true);
	m_preflightButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	m_preflightButton->setFocusPolicy(Qt::NoFocus);
	layout->addWidget(m_preflightButton);
	// SCRIMBLE 2026-12-24: the status bar may be narrower than its contents; "10 errors" must not be cut to "...".
	setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
	connect(m_preflightButton, &QToolButton::clicked, this, [this]() {
		ScrAction* verifier = m_ScMW->scrActions["toolsPreflightVerifier"].data();
		if (verifier && !verifier->isChecked())
			verifier->trigger();
	});

	m_parentPageLabel = new QLabel(this);
	layout->addWidget(m_parentPageLabel);

	m_checkTimer = new QTimer(this);
	m_checkTimer->setSingleShot(true);
	m_checkTimer->setInterval(3000); // after the last change, so editing is not slowed down
	connect(m_checkTimer, &QTimer::timeout, this, &ScrimbleStatusItems::runCheck);

	// The current page changes in many places (scrolling, page selector, Pages panel); a light poll keeps it simple.
	m_pageTimer = new QTimer(this);
	m_pageTimer->setInterval(700);
	connect(m_pageTimer, &QTimer::timeout, this, &ScrimbleStatusItems::updateParentPage);

	showResult(-1);
	languageChange();
}

void ScrimbleStatusItems::setDoc(ScribusDoc* doc)
{
	if (m_doc == doc)
		return;
	unsetDoc();
	m_doc = doc;
	if (!m_doc)
		return;
	connect(m_doc, &ScribusDoc::docChanged, this, &ScrimbleStatusItems::scheduleCheck);
	m_pageTimer->start();
	updateParentPage();
	updateProfile(); // SCRIMBLE 2026-12-24
	scheduleCheck();
}

void ScrimbleStatusItems::unsetDoc()
{
	if (m_doc)
		disconnect(m_doc, nullptr, this, nullptr);
	m_doc = nullptr;
	m_checkTimer->stop();
	m_pageTimer->stop();
	showResult(-1);
	updateParentPage();
	updateProfile(); // SCRIMBLE 2026-12-24
}

void ScrimbleStatusItems::scheduleCheck()
{
	m_checkTimer->start();
}

void ScrimbleStatusItems::runCheck()
{
	if (!m_doc || m_ScMW->scriptIsRunning())
		return;
	const auto& profiles = m_doc->checkerProfiles();
	const QString profile = m_doc->curCheckProfile();
	updateProfile(); // SCRIMBLE 2026-12-24
	if (!profiles.contains(profile))
	{
		showResult(-1);
		return;
	}
	// DocumentChecker::checkDocument() without its marks update, which would change the document.
	const CheckerPrefs settings = profiles[profile];
	m_doc->pageErrors.clear();
	m_doc->docItemErrors.clear();
	m_doc->masterItemErrors.clear();
	m_doc->docLayerErrors.clear();
	m_doc->docStyleErrors.clear();
	DocumentChecker::checkPages(m_doc, settings);
	DocumentChecker::checkLayers(m_doc, settings);
	DocumentChecker::checkItems(m_doc, settings);
	DocumentChecker::checkStyles(m_doc, settings);
	const int problems = static_cast<int>(m_doc->pageErrors.count() + m_doc->docItemErrors.count()
		+ m_doc->masterItemErrors.count() + m_doc->docLayerErrors.count() + m_doc->docStyleErrors.count());
	showResult(problems);
}

void ScrimbleStatusItems::showResult(int problems)
{
	m_problems = problems;
	if (problems < 0)
	{
		m_preflightButton->setIcon(dotIcon(QColor(0x90, 0x90, 0x90)));
		m_preflightButton->setText(tr("Preflight"));
	}
	else if (problems == 0)
	{
		m_preflightButton->setIcon(dotIcon(QColor(0x30, 0xc0, 0x50)));
		m_preflightButton->setText(tr("No errors"));
	}
	else
	{
		m_preflightButton->setIcon(dotIcon(QColor(0xe0, 0x30, 0x30)));
		// m_preflightButton->setText(tr("%n problem(s)", "", problems));   (until 2026-12-24)
		m_preflightButton->setText(problems == 1 ? tr("1 error") : tr("%1 errors").arg(problems)); // InDesign's words
	}
}

// SCRIMBLE 2026-12-24
void ScrimbleStatusItems::updateProfile()
{
	const QString text = m_doc ? QString("[%1]").arg(m_doc->curCheckProfile()) : QString();
	if (m_profileLabel->text() != text)
		m_profileLabel->setText(text);
	m_profileLabel->setVisible(!text.isEmpty());
}

void ScrimbleStatusItems::updateParentPage()
{
	QString text;
	if (m_doc && m_doc->currentPage() != nullptr)
	{
		const ScPage* page = m_doc->currentPage();
		text = page->masterPageNameEmpty() ? tr("No parent page") : page->masterPageName();
	}
	if (m_parentPageLabel->text() != text)
		m_parentPageLabel->setText(text);
	// m_parentPageLabel->setVisible(!text.isEmpty());   (until 2026-12-24)
	// SCRIMBLE 2026-12-24: on a phone held upright there is no room for it beside the preflight words (InDesign's
	// status bar has no parent page either).
	m_parentPageLabel->setVisible(!text.isEmpty() && !(ScrimbleWorkspace::isPhone() && ScrimbleWorkspace::isPortrait()));
}

void ScrimbleStatusItems::changeEvent(QEvent* e)
{
	if (e->type() == QEvent::LanguageChange)
		languageChange();
	QWidget::changeEvent(e);
}

void ScrimbleStatusItems::languageChange()
{
	m_preflightButton->setToolTip(tr("Live preflight with the document's current profile. Tap to open the Preflight Verifier."));
	// m_parentPageLabel->setToolTip(tr("Parent (master) page of the current page"));  // SCRIMBLE 2026-12-25: InDesign says parent page
	m_parentPageLabel->setToolTip(tr("Parent page of the current page"));
	m_profileLabel->setToolTip(tr("Preflight profile")); // SCRIMBLE 2026-12-24
	updateProfile();
	showResult(m_problems);
	updateParentPage();
}
