/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbledocdialogs.cpp - InDesign's document windows (2026-12-24, interface list items 51-54, 56, 58)
 ***************************************************************************/

#include "scrimbledocdialogs.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTabBar>
#include <QVBoxLayout>
#include <QtMath>
#include <cmath>
#include <functional>

#include "commonstrings.h"
#include "guidemanagercore.h"
#include "pageitem.h"
#include "pageitem_table.h"
#include "pageitem_textframe.h"
#include "scfonts.h"
#include "scpage.h"
#include "scribus.h"
#include "scribusdoc.h"
#include "scribusview.h"
#include "selection.h"
#include "styles/charstyle.h"
#include "styles/paragraphstyle.h"
#include "styles/styleset.h"
#include "text/storytext.h"
#include "ui/fontcombo.h"
#include "ui/propertiespalette.h"
#include "ui/propertiespalette_xyz.h"
#include "ui/scmessagebox.h"
#include "undomanager.h"
#include "undostate.h"
#include "undotransaction.h"
#include "units.h"
#include "updatemanager.h"
#include "util_math.h"

namespace
{
	QString text(const char* source)
	{
		return QCoreApplication::translate("ScrimbleDialogs", source);
	}

	QDoubleSpinBox* numberBox(QWidget* parent, double low, double high, int decimals, const QString& suffix, double value)
	{
		auto* spin = new QDoubleSpinBox(parent);
		spin->setRange(low, high);
		spin->setDecimals(decimals);
		spin->setSuffix(suffix);
		spin->setValue(value);
		return spin;
	}

	// A form in a scroller, so a long window still fits a phone lying on its side.
	QFormLayout* scrolledForm(QDialog* dialog, QVBoxLayout* layout)
	{
		auto* scroll = new QScrollArea(dialog);
		scroll->setWidgetResizable(true);
		scroll->setFrameShape(QFrame::NoFrame);
		scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
		auto* inner = new QWidget();
		auto* form = new QFormLayout(inner);
		form->setRowWrapPolicy(QFormLayout::WrapLongRows);
		scroll->setWidget(inner);
		layout->addWidget(scroll, 1);
		return form;
	}

	void fitToWindow(QDialog* dialog, QWidget* parent, int width, int height)
	{
		if (parent)
			dialog->resize(qMin(width, parent->width() - 16), qMin(height, parent->height() - 48));
	}

	// Every story's first frame: pages, parent pages, groups and table cells.
	void collectStories(const QList<PageItem*>& items, QList<PageItem*>& found)
	{
		for (PageItem* item : items)
		{
			if (item->isGroup())
				collectStories(item->getChildren(), found);
			else if (item->isTable())
			{
				PageItem_Table* table = item->asTable();
				for (int row = 0; row < table->rows(); ++row)
				{
					for (int column = 0; column < table->columns(); ++column)
					{
						const TableCell cell = table->cellAt(row, column);
						if (cell.row() == row && cell.column() == column && !found.contains(cell.textFrame()))
							found.append(cell.textFrame());
					}
				}
			}
			else if ((item->isTextFrame() || item->isPathText()) && item->prevInChain() == nullptr)
				found.append(item);
		}
	}

	QList<PageItem*> allStories(ScribusDoc* doc)
	{
		QList<PageItem*> found;
		collectStories(doc->DocItems, found);
		collectStories(doc->MasterItems, found);
		return found;
	}

	// How many characters of the document are set in each font.
	QMap<QString, int> fontsUsed(ScribusDoc* doc)
	{
		QMap<QString, int> used;
		const QList<PageItem*> stories = allStories(doc);
		for (PageItem* story : stories)
		{
			for (int i = 0; i < story->itemText.length(); ++i)
				++used[story->itemText.charStyle(i).font().scName()];
		}
		return used;
	}

	void countImages(const QList<PageItem*>& items, int& linked, int& missing)
	{
		for (PageItem* item : items)
		{
			if (item->isGroup())
				countImages(item->getChildren(), linked, missing);
			else if (item->isImageFrame() && !item->Pfile.isEmpty())
			{
				++linked;
				if (!item->imageIsAvailable)
					++missing;
			}
		}
	}

	ScribusDoc* current(ScribusMainWindow* mw)
	{
		return mw->HaveDoc ? mw->doc : nullptr;
	}

	void redraw(ScribusDoc* doc)
	{
		doc->changed();
		doc->changedPagePreview();
		doc->regionsChanged()->update(QRectF());
	}
}

namespace ScrimbleDocDialogs
{

// --- New Document (item 51) --------------------------------------------------------------------------------------------

namespace
{
	struct Preset
	{
		const char* name;
		double width;
		double height;
	};
	// Print sizes in points. For screens InDesign counts a pixel as a point, and so do these.
	const Preset printPresets[] = { { "Letter", 612, 792 }, { "Legal", 612, 1008 }, { "Tabloid", 792, 1224 },
									{ "Letter - Half", 396, 612 }, { "A3", 841.89, 1190.551 }, { "A4", 595.276, 841.89 },
									{ "A5", 419.528, 595.276 } };
	const Preset webPresets[] = { { "1920 x 1080", 1920, 1080 }, { "1366 x 768", 1366, 768 }, { "1280 x 800", 1280, 800 },
								  { "1024 x 768", 1024, 768 }, { "800 x 600", 800, 600 } };
	const Preset mobilePresets[] = { { "1080 x 1920", 1080, 1920 }, { "750 x 1334", 750, 1334 }, { "640 x 1136", 640, 1136 },
									 { "768 x 1024", 768, 1024 }, { "1536 x 2048", 1536, 2048 } };
}

bool newDocument(QWidget* parent, NewDocumentSettings& settings)
{
	QDialog dialog(parent);
	dialog.setWindowTitle(text("New Document"));
	auto* layout = new QVBoxLayout(&dialog);
	auto* intent = new QTabBar(&dialog);
	intent->addTab(text("Print"));
	intent->addTab(text("Web"));
	intent->addTab(text("Mobile"));
	intent->setExpanding(true);
	layout->addWidget(intent);
	auto* presets = new QListWidget(&dialog);
	presets->setMaximumHeight(150);
	layout->addWidget(presets);

	auto* form = scrolledForm(&dialog, layout);
	QWidget* holder = form->parentWidget();
	auto* unit = new QComboBox(holder);
	const QList<QPair<QString, int> > units({ { text("Inches"), SC_IN }, { text("Millimeters"), SC_MM }, { text("Points"), SC_PT },
											 { text("Picas"), SC_P }, { text("Centimeters"), SC_CM } });
	for (const auto& entry : units)
		unit->addItem(entry.first, entry.second);
	unit->setCurrentIndex(qMax(0, unit->findData(settings.unitIndex)));

	// The sizes are kept in points here; the boxes show them in the chosen unit.
	auto* width = new QDoubleSpinBox(holder);
	auto* height = new QDoubleSpinBox(holder);
	auto* gutter = new QDoubleSpinBox(holder);
	auto* top = new QDoubleSpinBox(holder);
	auto* bottom = new QDoubleSpinBox(holder);
	auto* inside = new QDoubleSpinBox(holder);
	auto* outside = new QDoubleSpinBox(holder);
	auto* bleed = new QDoubleSpinBox(holder);
	const QList<QDoubleSpinBox*> lengths({ width, height, gutter, top, bottom, inside, outside, bleed });
	QList<double> points({ settings.width, settings.height, settings.gutter, settings.top, settings.bottom,
						   settings.inside, settings.outside, settings.bleed });
	bool filling = false;
	auto showLengths = [&]() {
		filling = true;
		const int index = unit->currentData().toInt();
		const double ratio = unitGetRatioFromIndex(index);
		for (int i = 0; i < lengths.count(); ++i)
		{
			lengths.at(i)->setDecimals(unitGetPrecisionFromIndex(index));
			lengths.at(i)->setRange(i < 2 ? 1.0 * ratio : 0.0, 20000.0 * ratio);
			lengths.at(i)->setSuffix(unitGetSuffixFromIndex(index));
			lengths.at(i)->setValue(points.at(i) * ratio);
		}
		filling = false;
	};
	for (int i = 0; i < lengths.count(); ++i)
	{
		QObject::connect(lengths.at(i), &QDoubleSpinBox::valueChanged, &dialog, [&, i](double value) {
			if (!filling)
				points[i] = value / unitGetRatioFromIndex(unit->currentData().toInt());
		});
	}
	auto* linked = new QCheckBox(text("Same margins all round"), holder);
	linked->setChecked(settings.top == settings.bottom && settings.top == settings.inside && settings.top == settings.outside);
	for (QDoubleSpinBox* margin : { top, bottom, inside, outside })
	{
		QObject::connect(margin, &QDoubleSpinBox::valueChanged, &dialog, [&, margin](double value) {
			if (filling || !linked->isChecked())
				return;
			for (QDoubleSpinBox* other : { top, bottom, inside, outside })
			{
				if (other != margin)
					other->setValue(value);
			}
		});
	}

	auto* orientation = new QComboBox(holder);
	orientation->addItems({ text("Portrait"), text("Landscape") });
	orientation->setCurrentIndex(settings.width > settings.height ? 1 : 0);
	auto* pages = new QSpinBox(holder);
	pages->setRange(1, 10000);
	pages->setValue(settings.pages);
	auto* start = new QSpinBox(holder);
	start->setRange(1, 10000);
	start->setValue(settings.firstPageNumber);
	auto* facing = new QCheckBox(text("Facing Pages"), holder);
	facing->setChecked(settings.facingPages);
	auto* columns = new QSpinBox(holder);
	columns->setRange(1, 40);
	columns->setValue(settings.columns);

	form->addRow(text("Width:"), width);
	form->addRow(text("Height:"), height);
	form->addRow(text("Units:"), unit);
	form->addRow(text("Orientation:"), orientation);
	form->addRow(text("Pages:"), pages);
	form->addRow(text("Start Page #:"), start);
	form->addRow(facing);
	form->addRow(text("Columns:"), columns);
	form->addRow(text("Column Gutter:"), gutter);
	form->addRow(new QLabel(text("Margins"), holder));
	form->addRow(linked);
	form->addRow(text("Top:"), top);
	form->addRow(text("Bottom:"), bottom);
	auto* insideLabel = new QLabel(holder);
	auto* outsideLabel = new QLabel(holder);
	form->addRow(insideLabel, inside);
	form->addRow(outsideLabel, outside);
	form->addRow(text("Bleed:"), bleed);
	auto sideNames = [&]() {
		insideLabel->setText(facing->isChecked() ? text("Inside:") : text("Left:"));
		outsideLabel->setText(facing->isChecked() ? text("Outside:") : text("Right:"));
	};
	QObject::connect(facing, &QCheckBox::toggled, &dialog, sideNames);
	sideNames();
	showLengths();

	QObject::connect(unit, &QComboBox::activated, &dialog, showLengths);
	QObject::connect(orientation, &QComboBox::activated, &dialog, [&](int landscape) {
		if ((points[0] > points[1]) != (landscape == 1))
			points.swapItemsAt(0, 1);
		showLengths();
	});
	for (QDoubleSpinBox* side : { width, height })
	{
		QObject::connect(side, &QDoubleSpinBox::valueChanged, &dialog, [&]() {
			if (!filling)
				orientation->setCurrentIndex(points[0] > points[1] ? 1 : 0);
		});
	}

	auto listPresets = [&](int tab) {
		presets->clear();
		auto add = [&](const Preset* list, int count) {
			for (int i = 0; i < count; ++i)
			{
				auto* entry = new QListWidgetItem(QString::fromLatin1(list[i].name), presets);
				entry->setData(Qt::UserRole, QSizeF(list[i].width, list[i].height));
			}
		};
		if (tab == 0)
			add(printPresets, int(std::size(printPresets)));
		else if (tab == 1)
			add(webPresets, int(std::size(webPresets)));
		else
			add(mobilePresets, int(std::size(mobilePresets)));
	};
	QObject::connect(intent, &QTabBar::currentChanged, &dialog, [&](int tab) {
		listPresets(tab);
		// Screens are measured in points (pixels), paper in the unit that was in use.
		if (tab != 0)
			unit->setCurrentIndex(unit->findData(int(SC_PT)));
		else if (unit->currentData().toInt() == SC_PT)
			unit->setCurrentIndex(unit->findData(int(SC_IN)));
		showLengths();
	});
	QObject::connect(presets, &QListWidget::itemClicked, &dialog, [&](QListWidgetItem* entry) {
		const QSizeF size = entry->data(Qt::UserRole).toSizeF();
		points[0] = size.width();
		points[1] = size.height();
		orientation->setCurrentIndex(size.width() > size.height() ? 1 : 0);
		showLengths();
	});
	listPresets(0);

	auto* box = new QDialogButtonBox(QDialogButtonBox::Cancel, &dialog);
	box->addButton(text("Create"), QDialogButtonBox::AcceptRole)->setDefault(true);
	QObject::connect(box, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	QObject::connect(box, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	layout->addWidget(box);
	fitToWindow(&dialog, parent, 380, 680);

	if (dialog.exec() != QDialog::Accepted)
		return false;
	settings.width = points[0];
	settings.height = points[1];
	settings.gutter = points[2];
	settings.top = points[3];
	settings.bottom = points[4];
	settings.inside = points[5];
	settings.outside = points[6];
	settings.bleed = points[7];
	settings.unitIndex = unit->currentData().toInt();
	settings.columns = columns->value();
	settings.pages = pages->value();
	settings.firstPageNumber = start->value();
	settings.facingPages = facing->isChecked();
	return true;
}

void addColumnGuides(ScribusDoc* doc, int columns, double gutter)
{
	if (!doc || columns < 2)
		return;
	for (ScPage* page : std::as_const(doc->DocPages))
	{
		page->guides.clearVerticals(GuideManagerCore::Auto);
		page->guides.setVerticalAutoGap(gutter);
		page->guides.setVerticalAutoCount(columns - 1);
		page->guides.setVerticalAutoRefer(1); // inside the margins
		page->guides.addVerticals(page->guides.getAutoVerticals(page), GuideManagerCore::Auto);
	}
}

// --- Style Options (items 52 and 53) -----------------------------------------------------------------------------------

void styleOptions(ScribusMainWindow* mw, bool paragraph, const QString& name)
{
	ScribusDoc* doc = current(mw);
	if (!doc)
		return;
	const bool making = name.isEmpty();
	const QString title = paragraph ? (making ? text("New Paragraph Style") : text("Paragraph Style Options"))
									: (making ? text("New Character Style") : text("Character Style Options"));
	ParagraphStyle para;
	CharStyle chars;
	if (!making)
	{
		if (paragraph)
		{
			if (!doc->paragraphStyles().contains(name))
				return;
			para = doc->paragraphStyles().get(name);
		}
		else
		{
			if (!doc->charStyles().contains(name))
				return;
			chars = doc->charStyles().get(name);
		}
	}
	else if (paragraph)
		para.setParent(CommonStrings::DefaultParagraphStyle);
	else
		chars.setParent(CommonStrings::DefaultCharacterStyle);
	// Read through the style's parent, so the window shows what the text looks like.
	if (paragraph)
		para.setContext(&doc->paragraphStyles());
	else
		chars.setContext(&doc->charStyles());
	const CharStyle& shownChars = paragraph ? para.charStyle() : chars;

	QDialog dialog(mw);
	dialog.setWindowTitle(title);
	auto* layout = new QVBoxLayout(&dialog);
	auto* section = new QComboBox(&dialog);
	layout->addWidget(section);
	auto* stack = new QStackedWidget(&dialog);
	layout->addWidget(stack, 1);
	QObject::connect(section, &QComboBox::currentIndexChanged, stack, &QStackedWidget::setCurrentIndex);
	auto page = [&](const QString& sectionName) {
		auto* widget = new QWidget(stack);
		auto* form = new QFormLayout(widget);
		form->setRowWrapPolicy(QFormLayout::WrapLongRows);
		stack->addWidget(widget);
		section->addItem(sectionName);
		return form;
	};

	// Each box remembers what it showed, so only what was changed is written: the rest keeps coming from the parent.
	QList<std::function<void()> > writers;
	CharStyle& edited = paragraph ? para.charStyle() : chars;
	auto number = [&](QFormLayout* form, const QString& label, double value, double low, double high, const QString& suffix,
					  const std::function<void(double)>& set) {
		auto* spin = numberBox(form->parentWidget(), low, high, 1, suffix, value);
		const double before = spin->value();
		form->addRow(label, spin);
		writers.append([spin, before, set]() {
			if (!qFuzzyCompare(spin->value() + 1.0, before + 1.0))
				set(spin->value());
		});
	};
	auto choice = [&](QFormLayout* form, const QString& label, QComboBox* combo, const std::function<void()>& set) {
		const int before = combo->currentIndex();
		form->addRow(label, combo);
		writers.append([combo, before, set]() {
			if (combo->currentIndex() != before)
				set();
		});
	};

	QFormLayout* general = page(text("General"));
	auto* styleName = new QLineEdit(making ? (paragraph ? text("Paragraph Style 1") : text("Character Style 1")) : para.name(), general->parentWidget());
	if (!paragraph && !making)
		styleName->setText(chars.name());
	styleName->setReadOnly(!making);
	general->addRow(text("Style Name:"), styleName);
	auto* basedOn = new QComboBox(general->parentWidget());
	basedOn->addItem(text("[No Style]"), QString());
	const int styleCount = paragraph ? doc->paragraphStyles().count() : doc->charStyles().count();
	for (int i = 0; i < styleCount; ++i)
	{
		const BaseStyle& other = paragraph ? static_cast<const BaseStyle&>(doc->paragraphStyles()[i])
										   : static_cast<const BaseStyle&>(doc->charStyles()[i]);
		// A style based on this one cannot also be what this one is based on.
		bool loops = false;
		const BaseStyle* walk = &other;
		for (int depth = 0; walk && !making && depth < 100; ++depth)
		{
			if (walk->name() == name)
			{
				loops = true;
				break;
			}
			walk = walk->parentStyle();
		}
		if (!loops)
			basedOn->addItem(other.displayName(), other.name());
	}
	basedOn->setCurrentIndex(qMax(0, basedOn->findData(paragraph ? para.parent() : chars.parent())));
	const bool isDefault = paragraph ? (!making && para.isDefaultStyle()) : (!making && chars.isDefaultStyle());
	basedOn->setEnabled(!isDefault);
	choice(general, text("Based On:"), basedOn, [&, basedOn]() {
		if (paragraph)
			para.setParent(basedOn->currentData().toString());
		else
			chars.setParent(basedOn->currentData().toString());
	});

	QFormLayout* basic = page(text("Basic Character Formats"));
	auto* font = new FontCombo(basic->parentWidget());
	font->RebuildList(doc);
	font->setCurrentText(shownChars.font().scName());
	font->setMinimumContentsLength(12);
	font->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
	choice(basic, text("Font:"), font, [&, font]() { edited.setFont((*doc->AllFonts)[font->currentText()]); });
	number(basic, text("Size:"), shownChars.fontSize() / 10.0, 1, 1000, text(" pt"), [&](double v) { edited.setFontSize(v * 10.0); });
	if (paragraph)
	{
		auto* leadingMode = new QComboBox(basic->parentWidget());
		leadingMode->addItem(text("Fixed"), int(ParagraphStyle::FixedLineSpacing));
		leadingMode->addItem(text("Auto"), int(ParagraphStyle::AutomaticLineSpacing));
		leadingMode->addItem(text("Baseline Grid"), int(ParagraphStyle::BaselineGridLineSpacing));
		leadingMode->setCurrentIndex(leadingMode->findData(int(para.lineSpacingMode())));
		choice(basic, text("Leading:"), leadingMode, [&, leadingMode]() {
			para.setLineSpacingMode(ParagraphStyle::LineSpacingMode(leadingMode->currentData().toInt()));
		});
		number(basic, text("Fixed leading:"), para.lineSpacing(), 0, 1000, text(" pt"), [&](double v) { para.setLineSpacing(v); });
	}
	number(basic, text("Tracking:"), shownChars.tracking() / 10.0, -100, 500, text(" %"), [&](double v) { edited.setTracking(v * 10.0); });
	auto feature = [&](QFormLayout* form, const QString& label, const QString& key) {
		auto* box = new QCheckBox(label, form->parentWidget());
		const bool before = shownChars.features().contains(key);
		box->setChecked(before);
		form->addRow(box);
		writers.append([&, box, before, key]() {
			if (box->isChecked() == before)
				return;
			QStringList features = shownChars.features();
			features.removeAll(CharStyle::INHERIT);
			features.removeAll(key);
			if (box->isChecked())
				features.append(key);
			edited.setFeatures(features);
		});
	};
	feature(basic, text("Underline"), CharStyle::UNDERLINE);
	feature(basic, text("Strikethrough"), CharStyle::STRIKETHROUGH);
	feature(basic, text("All Caps"), CharStyle::ALLCAPS);
	feature(basic, text("Small Caps"), CharStyle::SMALLCAPS);

	QFormLayout* advanced = page(text("Advanced Character Formats"));
	number(advanced, text("Horizontal Scale:"), shownChars.scaleH() / 10.0, 10, 400, text(" %"), [&](double v) { edited.setScaleH(v * 10.0); });
	number(advanced, text("Vertical Scale:"), shownChars.scaleV() / 10.0, 10, 400, text(" %"), [&](double v) { edited.setScaleV(v * 10.0); });
	number(advanced, text("Baseline Shift:"), shownChars.baselineOffset() / 10.0, -500, 500, text(" %"), [&](double v) { edited.setBaselineOffset(v * 10.0); });

	if (paragraph)
	{
		QFormLayout* indents = page(text("Indents and Spacing"));
		auto* align = new QComboBox(indents->parentWidget());
		align->addItem(text("Left"), int(ParagraphStyle::LeftAligned));
		align->addItem(text("Center"), int(ParagraphStyle::Centered));
		align->addItem(text("Right"), int(ParagraphStyle::RightAligned));
		align->addItem(text("Justify"), int(ParagraphStyle::Justified));
		align->addItem(text("Justify All Lines"), int(ParagraphStyle::Extended));
		align->setCurrentIndex(align->findData(int(para.alignment())));
		choice(indents, text("Alignment:"), align, [&, align]() {
			para.setAlignment(ParagraphStyle::AlignmentType(align->currentData().toInt()));
		});
		number(indents, text("Left Indent:"), para.leftMargin(), 0, 2000, text(" pt"), [&](double v) { para.setLeftMargin(v); });
		number(indents, text("Right Indent:"), para.rightMargin(), 0, 2000, text(" pt"), [&](double v) { para.setRightMargin(v); });
		number(indents, text("First Line Indent:"), para.firstIndent(), -2000, 2000, text(" pt"), [&](double v) { para.setFirstIndent(v); });
		number(indents, text("Space Before:"), para.gapBefore(), 0, 2000, text(" pt"), [&](double v) { para.setGapBefore(v); });
		number(indents, text("Space After:"), para.gapAfter(), 0, 2000, text(" pt"), [&](double v) { para.setGapAfter(v); });

		QFormLayout* drops = page(text("Drop Caps"));
		auto* drop = new QCheckBox(text("Drop Cap"), drops->parentWidget());
		const bool dropBefore = para.hasDropCap();
		drop->setChecked(dropBefore);
		drops->addRow(drop);
		writers.append([&, drop, dropBefore]() {
			if (drop->isChecked() != dropBefore)
				para.setHasDropCap(drop->isChecked());
		});
		number(drops, text("Lines:"), para.dropCapLines(), 2, 25, QString(), [&](double v) { para.setDropCapLines(qRound(v)); });
	}

	QFormLayout* color = page(text("Character Color"));
	auto swatches = [&](const QString& currentName) {
		auto* combo = new QComboBox(color->parentWidget());
		combo->addItem(text("[None]"), CommonStrings::None);
		for (auto it = doc->PageColors.begin(); it != doc->PageColors.end(); ++it)
			combo->addItem(it.key(), it.key());
		combo->setCurrentIndex(qMax(0, combo->findData(currentName)));
		return combo;
	};
	QComboBox* fill = swatches(shownChars.fillColor());
	choice(color, text("Fill:"), fill, [&, fill]() { edited.setFillColor(fill->currentData().toString()); });
	QComboBox* stroke = swatches(shownChars.strokeColor());
	choice(color, text("Stroke:"), stroke, [&, stroke]() { edited.setStrokeColor(stroke->currentData().toString()); });

	auto* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
	QObject::connect(box, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	QObject::connect(box, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	layout->addWidget(box);
	fitToWindow(&dialog, mw, 380, 560);

	if (dialog.exec() != QDialog::Accepted || current(mw) != doc)
		return;
	for (const auto& write : std::as_const(writers))
		write();
	if (making)
	{
		QString wanted = styleName->text().simplified();
		if (wanted.isEmpty())
			wanted = paragraph ? text("Paragraph Style 1") : text("Character Style 1");
		const QString base = wanted;
		for (int n = 2; (paragraph ? doc->paragraphStyles().contains(wanted) : doc->charStyles().contains(wanted)); ++n)
			wanted = QString("%1 (%2)").arg(base).arg(n);
		if (paragraph)
			para.setName(wanted);
		else
			chars.setName(wanted);
	}
	if (paragraph)
	{
		StyleSet<ParagraphStyle> changedStyles;
		changedStyles.create(para);
		doc->redefineStyles(changedStyles, false);
	}
	else
	{
		StyleSet<CharStyle> changedStyles;
		changedStyles.create(chars);
		doc->redefineCharStyles(changedStyles, false);
	}
	// As the Style Manager does after Apply.
	mw->requestUpdate(reqTextStylesUpdate);
	redraw(doc);
}

// --- Package (item 54) -------------------------------------------------------------------------------------------------

void package(ScribusMainWindow* mw)
{
	ScribusDoc* doc = current(mw);
	if (!doc)
		return;
	const QMap<QString, int> fonts = fontsUsed(doc);
	int linked = 0;
	int missing = 0;
	countImages(doc->DocItems, linked, missing);
	countImages(doc->MasterItems, linked, missing);

	QDialog dialog(mw);
	dialog.setWindowTitle(text("Package"));
	auto* layout = new QVBoxLayout(&dialog);
	auto* form = scrolledForm(&dialog, layout);
	QWidget* holder = form->parentWidget();
	auto wrapped = [holder](const QString& words) {
		auto* label = new QLabel(words, holder);
		label->setWordWrap(true);
		return label;
	};
	form->addRow(wrapped(text("Summary")));
	form->addRow(text("Pages:"), wrapped(QString::number(doc->DocPages.count())));
	form->addRow(text("Fonts:"), wrapped(fonts.isEmpty() ? text("None in use") : QStringList(fonts.keys()).join(", ")));
	form->addRow(text("Links and Images:"), wrapped(missing ? QCoreApplication::translate("ScrimbleDialogs", "%1, %2 missing").arg(linked).arg(missing)
														  : QString::number(linked)));
	form->addRow(text("Colors and Inks:"), wrapped(QString::number(doc->PageColors.count())));
	auto* copyFonts = new QCheckBox(text("Copy Fonts"), holder);
	copyFonts->setChecked(true);
	auto* profiles = new QCheckBox(text("Copy Color Profiles"), holder);
	auto* compress = new QCheckBox(text("Compress the document file"), holder);
	form->addRow(copyFonts);
	form->addRow(profiles);
	form->addRow(compress);
	form->addRow(wrapped(text("Linked images are always copied. You choose the folder next.")));
	auto* box = new QDialogButtonBox(QDialogButtonBox::Cancel, &dialog);
	box->addButton(text("Package"), QDialogButtonBox::AcceptRole)->setDefault(true);
	QObject::connect(box, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	QObject::connect(box, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	layout->addWidget(box);
	fitToWindow(&dialog, mw, 380, 480);

	if (dialog.exec() != QDialog::Accepted || current(mw) != doc)
		return;
	mw->fileCollect(compress->isChecked(), copyFonts->isChecked(), profiles->isChecked());
}

// --- Find/Replace Font (item 56) ---------------------------------------------------------------------------------------

namespace
{
	// Every run set in one font takes another, with one undo step for them all.
	int replaceFont(ScribusDoc* doc, const QString& from, const QString& to)
	{
		CharStyle change;
		change.setFont((*doc->AllFonts)[to]);
		int runs = 0;
		UndoTransaction transaction;
		if (UndoManager::undoEnabled())
			transaction = UndoManager::instance()->beginTransaction(Um::Selection, Um::IGroup, text("Find/Replace Font"), QString(), Um::IFont);
		const QList<PageItem*> stories = allStories(doc);
		for (PageItem* story : stories)
		{
			StoryText& words = story->itemText;
			int start = 0;
			while (start < words.length())
			{
				if (words.charStyle(start).font().scName() != from)
				{
					++start;
					continue;
				}
				int stop = start + 1;
				while (stop < words.length() && words.charStyle(stop).equiv(words.charStyle(start)))
					++stop;
				if (UndoManager::undoEnabled())
				{
					auto* state = new ScOldNewState<CharStyle>(Um::ApplyTextStyle);
					state->set("APPLY_CHARSTYLE");
					state->set("START", start);
					state->set("LENGTH", stop - start);
					state->setStates(words.charStyle(start), change);
					UndoManager::instance()->action(story, state);
				}
				words.applyCharStyle(start, stop - start, change);
				++runs;
				start = stop;
			}
			story->invalidateLayout();
			story->update();
		}
		if (transaction)
		{
			if (runs > 0)
				transaction.commit();
			else
				transaction.cancel();
		}
		return runs;
	}

	// The styles that name the old font name the new one (InDesign's "Redefine Style When Changing All"). No undo.
	void replaceFontInStyles(ScribusDoc* doc, const QString& from, const QString& to)
	{
		StyleSet<ParagraphStyle> paragraphs;
		for (int i = 0; i < doc->paragraphStyles().count(); ++i)
		{
			ParagraphStyle style = doc->paragraphStyles()[i];
			if (style.charStyle().isInhFont() || style.charStyle().font().scName() != from)
				continue;
			style.charStyle().setFont((*doc->AllFonts)[to]);
			paragraphs.create(style);
		}
		if (paragraphs.count() > 0)
			doc->redefineStyles(paragraphs, false);
		StyleSet<CharStyle> characters;
		for (int i = 0; i < doc->charStyles().count(); ++i)
		{
			CharStyle style = doc->charStyles()[i];
			if (style.isInhFont() || style.font().scName() != from)
				continue;
			style.setFont((*doc->AllFonts)[to]);
			characters.create(style);
		}
		if (characters.count() > 0)
			doc->redefineCharStyles(characters, false);
	}
}

void findFont(ScribusMainWindow* mw)
{
	ScribusDoc* doc = current(mw);
	if (!doc)
		return;
	QDialog dialog(mw);
	dialog.setWindowTitle(text("Find/Replace Font"));
	auto* layout = new QVBoxLayout(&dialog);
	layout->addWidget(new QLabel(text("Fonts in this document:"), &dialog));
	auto* list = new QListWidget(&dialog);
	layout->addWidget(list, 1);
	layout->addWidget(new QLabel(text("Replace with:"), &dialog));
	auto* font = new FontCombo(&dialog);
	font->RebuildList(doc);
	font->setMinimumContentsLength(12);
	font->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
	layout->addWidget(font);
	auto* styles = new QCheckBox(text("Change the font in styles too"), &dialog);
	layout->addWidget(styles);
	auto* change = new QPushButton(text("Change All"), &dialog);
	layout->addWidget(change);
	auto* status = new QLabel(&dialog);
	status->setWordWrap(true);
	layout->addWidget(status);
	auto* box = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
	QObject::connect(box, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	layout->addWidget(box);

	auto fill = [&]() {
		list->clear();
		const QMap<QString, int> fonts = fontsUsed(doc);
		for (auto it = fonts.begin(); it != fonts.end(); ++it)
		{
			auto* entry = new QListWidgetItem(QCoreApplication::translate("ScrimbleDialogs", "%1 (%2 characters)").arg(it.key()).arg(it.value()), list);
			entry->setData(Qt::UserRole, it.key());
		}
		if (list->count() > 0)
			list->setCurrentRow(0);
		change->setEnabled(list->count() > 0);
		if (list->count() == 0)
			status->setText(text("There is no text in this document yet."));
	};
	fill();
	QObject::connect(change, &QPushButton::clicked, &dialog, [&]() {
		if (!list->currentItem())
			return;
		const QString from = list->currentItem()->data(Qt::UserRole).toString();
		const QString to = font->currentText();
		if (to.isEmpty() || to == from)
		{
			status->setText(text("Choose a different font to replace it with."));
			return;
		}
		const int runs = replaceFont(doc, from, to);
		if (styles->isChecked())
			replaceFontInStyles(doc, from, to);
		mw->requestUpdate(reqTextStylesUpdate);
		redraw(doc);
		fill();
		status->setText(runs == 1 ? text("Changed in 1 place.")
								  : QCoreApplication::translate("ScrimbleDialogs", "Changed in %1 places.").arg(runs));
	});
	fitToWindow(&dialog, mw, 380, 480);
	dialog.exec();
}

// --- Scale and Shear (item 58) -----------------------------------------------------------------------------------------

namespace
{
	// OK changes the object; Copy changes a copy of it, as InDesign's boxes do.
	int askWithCopy(QDialog& dialog, QVBoxLayout* layout)
	{
		auto* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
		QPushButton* copy = box->addButton(text("Copy"), QDialogButtonBox::ActionRole);
		QObject::connect(box, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
		QObject::connect(box, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
		QObject::connect(copy, &QPushButton::clicked, &dialog, [&dialog]() { dialog.done(2); });
		layout->addWidget(box);
		return dialog.exec();
	}

	bool haveSelection(ScribusMainWindow* mw, const QString& title)
	{
		ScribusDoc* doc = current(mw);
		if (doc && !doc->m_Selection->isEmpty())
			return true;
		ScMessageBox::information(mw, title, text("Select an object first."));
		return false;
	}

	void transform(ScribusMainWindow* mw, const QTransform& matrix, int result)
	{
		ScribusDoc* doc = current(mw);
		if (!doc || doc->m_Selection->isEmpty())
			return;
		UndoTransaction transaction;
		if (UndoManager::undoEnabled())
			transaction = UndoManager::instance()->beginTransaction(Um::Selection, Um::IPolygon, Um::Transform, QString(), Um::IMove);
		doc->itemSelection_Transform(result == 2 ? 1 : 0, matrix, mw->propertiesPalette->xyzPal->basePointWidget->selectedAnchor());
		if (transaction)
			transaction.commit();
		redraw(doc);
	}
}

void scale(ScribusMainWindow* mw)
{
	const QString title = text("Scale");
	if (!haveSelection(mw, title))
		return;
	QDialog dialog(mw);
	dialog.setWindowTitle(title);
	auto* layout = new QVBoxLayout(&dialog);
	auto* form = new QFormLayout();
	layout->addLayout(form);
	auto* x = numberBox(&dialog, 1, 1000, 1, text(" %"), 100);
	auto* y = numberBox(&dialog, 1, 1000, 1, text(" %"), 100);
	auto* together = new QCheckBox(text("Constrain proportions"), &dialog);
	together->setChecked(true);
	form->addRow(text("Scale X:"), x);
	form->addRow(text("Scale Y:"), y);
	form->addRow(together);
	QObject::connect(x, &QDoubleSpinBox::valueChanged, &dialog, [together, y](double v) {
		if (together->isChecked())
			y->setValue(v);
	});
	QObject::connect(y, &QDoubleSpinBox::valueChanged, &dialog, [together, x](double v) {
		if (together->isChecked())
			x->setValue(v);
	});
	const int result = askWithCopy(dialog, layout);
	if (result == QDialog::Rejected)
		return;
	QTransform matrix;
	matrix.scale(x->value() / 100.0, y->value() / 100.0);
	transform(mw, matrix, result);
}

void shear(ScribusMainWindow* mw)
{
	const QString title = text("Shear");
	if (!haveSelection(mw, title))
		return;
	QDialog dialog(mw);
	dialog.setWindowTitle(title);
	auto* layout = new QVBoxLayout(&dialog);
	auto* form = new QFormLayout();
	layout->addLayout(form);
	auto* angle = numberBox(&dialog, -75, 75, 1, QString::fromUtf8("\u00B0"), 0);
	auto* axis = new QComboBox(&dialog);
	axis->addItems({ text("Horizontal"), text("Vertical") });
	form->addRow(text("Shear Angle:"), angle);
	form->addRow(text("Axis:"), axis);
	const int result = askWithCopy(dialog, layout);
	if (result == QDialog::Rejected)
		return;
	const double slope = -std::tan(qDegreesToRadians(angle->value()));
	QTransform matrix;
	if (axis->currentIndex() == 0)
		matrix.shear(slope, 0.0);
	else
		matrix.shear(0.0, slope);
	transform(mw, matrix, result);
}

} // namespace ScrimbleDocDialogs
