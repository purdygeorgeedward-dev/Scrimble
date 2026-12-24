/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbledocumentpanel.cpp - InDesign's Properties panel with nothing
    selected (SCRIMBLE 2026-12-24)
 ***************************************************************************/

#include "scrimbledocumentpanel.h"

#include <QCheckBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>

#include "manager/pagepreset_manager.h"
#include "pagesize.h"
#include "scpage.h"
#include "scraction.h"
#include "scribus.h"
#include "scribusdoc.h"
#include "scribusview.h"
#include "ui/pagepalette.h"
#include "ui/scrspinbox.h"

namespace
{
	const double kMinPageSize = 1.0;     // points
	const double kMaxPageSize = 16000.0; // points
}

ScrimbleDocumentPanel::ScrimbleDocumentPanel(ScribusMainWindow* mw, QWidget* parent)
	: QWidget(parent),
	  m_ScMW(mw)
{
	setObjectName("ScrimbleDocumentPanel");
	// A switched-on button (orientation, rulers, guides) has to look switched on in the dark theme.
	setStyleSheet("QToolButton:checked { background: #323232; border: 2px solid #1473e6; border-radius: 3px; }");
	m_layout = new QVBoxLayout(this);
	m_layout->setContentsMargins(8, 6, 8, 8);
	m_layout->setSpacing(4);

	auto* noSelection = new QLabel(tr("No Selection"), this);
	m_layout->addWidget(noSelection);

	addHeading(tr("Document"));
	m_preset = new QLabel(this);
	m_layout->addWidget(m_preset);
	QGridLayout* grid = addGrid();
	m_width = addUnitSpin(grid, 0, 0, tr("W"));
	m_height = addUnitSpin(grid, 1, 0, tr("H"));
	m_portrait = addToggle(grid, 0, 2, tr("Portrait"));
	m_landscape = addToggle(grid, 1, 2, tr("Landscape"));
	m_pageCount = new QLabel(this);
	grid->addWidget(m_pageCount, 2, 0, 1, 2);
	m_facing = new QCheckBox(tr("Facing Pages"), this);
	grid->addWidget(m_facing, 2, 2);

	addHeading(tr("Margins"));
	grid = addGrid();
	m_top = addUnitSpin(grid, 0, 0, tr("Top"));
	m_bottom = addUnitSpin(grid, 1, 0, tr("Bottom"));
	m_left = addUnitSpin(grid, 0, 2, tr("Left"));
	m_right = addUnitSpin(grid, 1, 2, tr("Right"));
	m_linkMargins = addToggle(grid, 2, 1, tr("Make all the same"));
	addActionButton(grid, 2, 3, "fileDocSetup", tr("Document Setup..."));

	addHeading(tr("Page"));
	grid = addGrid();
	m_page = new QSpinBox(this);
	m_page->setKeyboardTracking(false);
	grid->addWidget(m_page, 0, 0);
	addActionButton(grid, 0, 1, "pageInsert", tr("New Page..."));
	addActionButton(grid, 0, 2, "pageDelete", tr("Delete Page..."));
	addActionButton(grid, 1, 0, "pageManageProperties", tr("Edit Page..."));

	addHeading(tr("Rulers & Grids"));
	grid = addGrid();
	addActionButton(grid, 0, 0, "viewShowRulers", tr("Rulers"));
	addActionButton(grid, 0, 1, "viewShowBaseline", tr("Baseline Grid"));
	addActionButton(grid, 0, 2, "viewShowGrid", tr("Document Grid"));

	addHeading(tr("Guides"));
	grid = addGrid();
	addActionButton(grid, 0, 0, "viewShowGuides", tr("Show Guides"));
	addActionButton(grid, 0, 1, "viewSnapToGuides", tr("Snap to Guides"));
	addActionButton(grid, 0, 2, "viewSnapToItems", tr("Smart Guides"));

	addHeading(tr("Quick Actions"));
	grid = addGrid();
	auto* place = new QToolButton(this);
	place->setText(tr("Place Image..."));
	place->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	grid->addWidget(place, 0, 0);
	connect(place, &QToolButton::clicked, this, [this]() { if (m_doc) m_ScMW->scrimblePlaceImages(); });

	connect(m_width, &QDoubleSpinBox::valueChanged, this, [this]() {
		if (m_updating || !m_doc)
			return;
		const double width = m_width->value() / m_doc->unitRatio();
		applyPageSize(width, m_doc->pageHeight(), width > m_doc->pageHeight() ? 1 : 0, PagePresetManager::instance().pageInfoCustom().id);
	});
	connect(m_height, &QDoubleSpinBox::valueChanged, this, [this]() {
		if (m_updating || !m_doc)
			return;
		const double height = m_height->value() / m_doc->unitRatio();
		applyPageSize(m_doc->pageWidth(), height, m_doc->pageWidth() > height ? 1 : 0, PagePresetManager::instance().pageInfoCustom().id);
	});
	auto orient = [this](int orientation) {
		if (m_updating || !m_doc)
			return;
		double shortSide = qMin(m_doc->pageWidth(), m_doc->pageHeight());
		double longSide = qMax(m_doc->pageWidth(), m_doc->pageHeight());
		if (orientation == 1)
			applyPageSize(longSide, shortSide, 1, m_doc->pageSize());
		else
			applyPageSize(shortSide, longSide, 0, m_doc->pageSize());
	};
	connect(m_portrait, &QToolButton::clicked, this, [orient]() { orient(0); });
	connect(m_landscape, &QToolButton::clicked, this, [orient]() { orient(1); });
	connect(m_facing, &QCheckBox::clicked, this, [this](bool checked) { applyFacingPages(checked); });
	for (ScrSpinBox* spin : { m_top, m_bottom, m_left, m_right })
		connect(spin, &QDoubleSpinBox::valueChanged, this, [this, spin]() { applyMargins(spin); });
	connect(m_page, &QSpinBox::valueChanged, this, [this](int number) {
		if (!m_updating && m_doc)
			m_ScMW->view->GotoPage(number - 1);
	});
}

void ScrimbleDocumentPanel::addHeading(const QString& text)
{
	auto* heading = new QLabel(text, this);
	QFont bold = heading->font();
	bold.setBold(true);
	heading->setFont(bold);
	heading->setContentsMargins(0, 6, 0, 0);
	m_layout->addWidget(heading);
}

QGridLayout* ScrimbleDocumentPanel::addGrid()
{
	auto* grid = new QGridLayout();
	grid->setContentsMargins(0, 0, 0, 0);
	grid->setSpacing(4);
	m_layout->addLayout(grid);
	return grid;
}

ScrSpinBox* ScrimbleDocumentPanel::addUnitSpin(QGridLayout* grid, int row, int column, const QString& label)
{
	auto* text = new QLabel(label, this);
	auto* spin = new ScrSpinBox(this);
	spin->setKeyboardTracking(false);
	grid->addWidget(text, row, column);
	grid->addWidget(spin, row, column + 1);
	return spin;
}

QToolButton* ScrimbleDocumentPanel::addToggle(QGridLayout* grid, int row, int column, const QString& text)
{
	auto* button = new QToolButton(this);
	button->setText(text);
	button->setCheckable(true);
	button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	grid->addWidget(button, row, column);
	return button;
}

// A button that runs one of the application's commands, and shows its checked state.
void ScrimbleDocumentPanel::addActionButton(QGridLayout* grid, int row, int column, const char* actionName, const QString& text)
{
	ScrAction* action = m_ScMW->scrActions.value(actionName);
	if (action == nullptr)
		return;
	auto* button = new QToolButton(this);
	button->setText(text);
	button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	button->setCheckable(action->isCheckable());
	button->setChecked(action->isChecked());
	button->setEnabled(action->isEnabled());
	grid->addWidget(button, row, column);
	connect(button, &QToolButton::clicked, this, [action, button]() {
		action->trigger();
		button->setChecked(action->isChecked());
	});
	connect(action, &QAction::toggled, button, &QToolButton::setChecked);
	connect(action, &QAction::changed, button, [action, button]() { button->setEnabled(action->isEnabled()); });
}

void ScrimbleDocumentPanel::refresh(ScribusDoc* doc)
{
	m_doc = doc;
	if (!m_doc || !m_doc->currentPage())
		return;
	m_updating = true;
	const int unit = m_doc->unitIndex();
	const double ratio = m_doc->unitRatio();
	auto show = [unit, ratio](ScrSpinBox* spin, double minimum, double points) {
		const QSignalBlocker blocker(spin);
		spin->setNewUnit(unit);
		spin->setMinimum(minimum * ratio);
		spin->setMaximum(kMaxPageSize * ratio);
		spin->setValue(points * ratio);
	};
	m_preset->setText(tr("Preset: %1").arg(PageSize(m_doc->pageSize()).nameTR()));
	show(m_width, kMinPageSize, m_doc->pageWidth());
	show(m_height, kMinPageSize, m_doc->pageHeight());
	const bool landscape = m_doc->pageOrientation() == 1;
	m_portrait->setChecked(!landscape);
	m_landscape->setChecked(landscape);
	// Changing the page size on a parent page is left to Document Setup.
	const bool canResize = !m_doc->masterPageMode();
	for (QWidget* widget : { static_cast<QWidget*>(m_width), static_cast<QWidget*>(m_height),
							 static_cast<QWidget*>(m_portrait), static_cast<QWidget*>(m_landscape),
							 static_cast<QWidget*>(m_facing), static_cast<QWidget*>(m_page) })
		widget->setEnabled(canResize);
	m_pageCount->setText(tr("Pages: %1").arg(m_doc->DocPages.count()));
	m_facing->setChecked(m_doc->pagePositioning() != 0);

	const ScPage* page = m_doc->currentPage();
	show(m_top, 0.0, page->initialMargins.top());
	show(m_bottom, 0.0, page->initialMargins.bottom());
	show(m_left, 0.0, page->initialMargins.left());
	show(m_right, 0.0, page->initialMargins.right());

	{
		const QSignalBlocker blocker(m_page);
		m_page->setRange(1, qMax(1, static_cast<int>(m_doc->DocPages.count())));
		m_page->setValue(m_doc->currentPageNumber() + 1);
	}
	m_updating = false;
}

// Every page and parent page takes the new size, as when Document Setup does it.
void ScrimbleDocumentPanel::applyPageSize(double width, double height, int orientation, const QString& sizeName)
{
	if (!m_doc || width < kMinPageSize || height < kMinPageSize)
		return;
	if (qFuzzyCompare(width, m_doc->pageWidth()) && qFuzzyCompare(height, m_doc->pageHeight()))
	{
		refresh(m_doc);
		return;
	}
	const ApplicationPrefs oldPrefs(m_doc->prefsData());
	ApplicationPrefs newPrefs(oldPrefs);
	newPrefs.docSetupPrefs.pageWidth = width;
	newPrefs.docSetupPrefs.pageHeight = height;
	newPrefs.docSetupPrefs.pageOrientation = orientation;
	newPrefs.docSetupPrefs.pageSize = sizeName;
	m_doc->setNewPrefs(newPrefs, oldPrefs, true, true, false, false);
	m_ScMW->view->reformPages();
	m_ScMW->view->GotoPage(m_doc->currentPageNumber());
	m_ScMW->view->DrawNew();
	m_ScMW->pagePalette->rebuild();
	m_doc->changed();
	refresh(m_doc);
}

// The current page's margins, with undo, as the page properties dialog does it.
void ScrimbleDocumentPanel::applyMargins(ScrSpinBox* changed)
{
	if (m_updating || !m_doc || !m_doc->currentPage())
		return;
	const double ratio = m_doc->unitRatio();
	ScPage* page = m_doc->currentPage();
	double top = m_top->value() / ratio;
	double bottom = m_bottom->value() / ratio;
	double left = m_left->value() / ratio;
	double right = m_right->value() / ratio;
	if (m_linkMargins->isChecked())
		top = bottom = left = right = changed->value() / ratio;
	m_doc->changePageProperties(top, bottom, left, right,
								page->height(), page->width(), page->height(), page->width(), page->orientation(),
								page->size(), 0, true, page->pageNr(), page->LeftPg);
	m_doc->updateEndnotesFrames();
	m_ScMW->view->DrawNew();
	refresh(m_doc);
}

// The same switch the Pages panel makes between single and facing pages.
void ScrimbleDocumentPanel::applyFacingPages(bool facing)
{
	if (m_updating || !m_doc)
		return;
	m_doc->setPagePositioning(facing ? 1 : 0);
	m_ScMW->view->reformPages();
	m_ScMW->view->DrawNew();
	m_ScMW->view->GotoPage(m_doc->currentPageNumber());
	m_ScMW->pagePalette->rebuild();
	m_doc->changed();
	refresh(m_doc);
}
