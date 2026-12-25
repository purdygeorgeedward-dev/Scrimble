/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbledialogs.cpp - InDesign's Text Frame Options and Margins and Columns (2026-12-24)
 ***************************************************************************/

#include "scrimbledialogs.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QMessageBox>
#include <QSpinBox>
#include <QVBoxLayout>

#include "guidemanagercore.h"
#include "pageitem.h"
#include "scpage.h"
#include "scribus.h"
#include "scribusdoc.h"
#include "scribusview.h"
#include "ui/guidemanager.h"
#include "selection.h"
#include "undomanager.h"
#include "units.h"

namespace
{
	QString text(const char* source)
	{
		return QCoreApplication::translate("ScrimbleDialogs", source);
	}

	// A length in the document's unit.
	QDoubleSpinBox* lengthBox(QWidget* parent, const ScribusDoc* doc, double points, double low = 0.0)
	{
		auto* spin = new QDoubleSpinBox(parent);
		const double ratio = doc->unitRatio();
		spin->setDecimals(unitGetPrecisionFromIndex(doc->unitIndex()));
		spin->setRange(low * ratio, 10000.0 * ratio);
		spin->setSuffix(unitGetSuffixFromIndex(doc->unitIndex()));
		spin->setValue(points * ratio);
		return spin;
	}

	QDialogButtonBox* okCancel(QDialog* dialog, QVBoxLayout* layout)
	{
		auto* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, dialog);
		QObject::connect(box, &QDialogButtonBox::accepted, dialog, &QDialog::accept);
		QObject::connect(box, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
		layout->addWidget(box);
		return box;
	}
}

namespace ScrimbleDialogs
{

void textFrameOptions(ScribusMainWindow* mw)
{
	if (!mw->HaveDoc || !mw->doc)
		return;
	ScribusDoc* doc = mw->doc;
	QList<PageItem*> frames;
	for (int i = 0; i < doc->m_Selection->count(); ++i)
	{
		PageItem* item = doc->m_Selection->itemAt(i);
		if (item->isTextFrame())
			frames.append(item);
	}
	if (frames.isEmpty())
	{
		QMessageBox::information(mw, text("Text Frame Options"), text("Select a text frame first."));
		return;
	}
	const PageItem* first = frames.first();

	QDialog dialog(mw);
	dialog.setWindowTitle(text("Text Frame Options"));
	auto* layout = new QVBoxLayout(&dialog);
	auto* form = new QFormLayout();
	layout->addLayout(form);
	auto* columns = new QSpinBox(&dialog);
	columns->setRange(1, 40);
	columns->setValue(first->columns());
	auto* gutter = lengthBox(&dialog, doc, first->columnGap());
	auto* top = lengthBox(&dialog, doc, first->textToFrameDistTop());
	auto* bottom = lengthBox(&dialog, doc, first->textToFrameDistBottom());
	auto* left = lengthBox(&dialog, doc, first->textToFrameDistLeft());
	auto* right = lengthBox(&dialog, doc, first->textToFrameDistRight());
	auto* justify = new QComboBox(&dialog);
	justify->addItems({ text("Top"), text("Center"), text("Bottom") });
	justify->setCurrentIndex(qBound(0, first->verticalAlignment(), 2));
	auto* baseline = new QComboBox(&dialog);
	baseline->addItem(text("Maximum Glyph"), int(FLOPRealGlyphHeight));
	baseline->addItem(text("Ascent"), int(FLOPFontAscent));
	baseline->addItem(text("Leading"), int(FLOPLineSpacing));
	baseline->addItem(text("Baseline Grid"), int(FLOPBaselineGrid));
	baseline->setCurrentIndex(baseline->findData(int(first->firstLineOffset())));
	form->addRow(text("Columns:"), columns);
	form->addRow(text("Gutter:"), gutter);
	form->addRow(new QLabel(text("Inset Spacing"), &dialog));
	form->addRow(text("Top:"), top);
	form->addRow(text("Bottom:"), bottom);
	form->addRow(text("Left:"), left);
	form->addRow(text("Right:"), right);
	form->addRow(text("Vertical Justification:"), justify);
	form->addRow(text("First Baseline:"), baseline);
	okCancel(&dialog, layout);

	if (dialog.exec() != QDialog::Accepted)
		return;

	const double ratio = doc->unitRatio();
	UndoTransaction transaction;
	if (UndoManager::undoEnabled())
		transaction = UndoManager::instance()->beginTransaction(Um::Selection, Um::IGroup, text("Text Frame Options"));
	for (PageItem* item : std::as_const(frames))
	{
		item->setColumns(columns->value());
		item->setColumnGap(gutter->value() / ratio);
		item->setTextToFrameDist(left->value() / ratio, right->value() / ratio, top->value() / ratio, bottom->value() / ratio);
		item->setVerticalAlignment(justify->currentIndex());
		if (baseline->currentIndex() >= 0)
			item->setFirstLineOffset(FirstLineOffsetPolicy(baseline->currentData().toInt()));
		item->invalidateLayout();
		item->update();
	}
	if (transaction)
		transaction.commit();
	doc->changed();
	doc->changedPagePreview();
	doc->regionsChanged()->update(QRectF());
}

void marginsAndColumns(ScribusMainWindow* mw)
{
	if (!mw->HaveDoc || !mw->doc || !mw->doc->currentPage())
		return;
	ScribusDoc* doc = mw->doc;
	ScPage* page = doc->currentPage();

	QDialog dialog(mw);
	dialog.setWindowTitle(text("Margins and Columns"));
	auto* layout = new QVBoxLayout(&dialog);
	auto* form = new QFormLayout();
	layout->addLayout(form);
	auto* top = lengthBox(&dialog, doc, page->initialMargins.top());
	auto* bottom = lengthBox(&dialog, doc, page->initialMargins.bottom());
	auto* left = lengthBox(&dialog, doc, page->initialMargins.left());
	auto* right = lengthBox(&dialog, doc, page->initialMargins.right());
	auto* columns = new QSpinBox(&dialog);
	columns->setRange(1, 40);
	columns->setValue(page->guides.verticalAutoCount() + 1); // Scribus counts the guides between columns
	const double oldGap = page->guides.verticalAutoGap();
	auto* gutter = lengthBox(&dialog, doc, page->guides.verticalAutoCount() > 0 ? oldGap : 12.0);
	const bool facing = doc->pagePositioning() != 0;
	form->addRow(new QLabel(text("Margins"), &dialog));
	form->addRow(text("Top:"), top);
	form->addRow(text("Bottom:"), bottom);
	form->addRow(facing ? text("Inside:") : text("Left:"), left);
	form->addRow(facing ? text("Outside:") : text("Right:"), right);
	form->addRow(new QLabel(text("Columns"), &dialog));
	form->addRow(text("Number:"), columns);
	form->addRow(text("Gutter:"), gutter);
	okCancel(&dialog, layout);

	if (dialog.exec() != QDialog::Accepted || !mw->HaveDoc || mw->doc != doc || doc->currentPage() != page)
		return;

	const double ratio = doc->unitRatio();
	doc->changePageProperties(top->value() / ratio, bottom->value() / ratio, left->value() / ratio, right->value() / ratio,
							  page->height(), page->width(), page->height(), page->width(), page->orientation(),
							  page->size(), 0, true, page->pageNr(), page->LeftPg);
	// Columns are Scribus's automatic column guides, inside the margins.
	page->guides.clearVerticals(GuideManagerCore::Auto);
	page->guides.setVerticalAutoGap(columns->value() > 1 ? gutter->value() / ratio : 0.0);
	page->guides.setVerticalAutoCount(columns->value() - 1);
	page->guides.setVerticalAutoRefer(1);
	if (columns->value() > 1)
		page->guides.addVerticals(page->guides.getAutoVerticals(page), GuideManagerCore::Auto);
	doc->updateEndnotesFrames();
	doc->changed();
	doc->changedPagePreview();
	// SCRIMBLE 2026-12-24: the guide palette kept the old numbers and wrote them back when the page was left.
	mw->guidePalette->setupPage(false);
	mw->view->DrawNew();
}

} // namespace ScrimbleDialogs
