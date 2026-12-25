/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblepanels.cpp - InDesign's everyday panels (2026-12-24, interface list items 31-37)
 ***************************************************************************/

#include "scrimblepanels.h"
#include "scrimbledocdialogs.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QImageReader>
#include <QLabel>
#include <QListWidget>
#include <QPixmap>
#include <QPushButton>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include "commonstrings.h"
#include "pageitem.h"
#include "sccolorengine.h"
#include "scraction.h"
#include "scribus.h"
#include "scribusview.h"
#include "selection.h"
#include "styles/charstyle.h"
#include "styles/paragraphstyle.h"
#include "ui/widgets/combo_blendmode.h"

namespace
{
	QPushButton* commandButton(ScribusMainWindow* mw, const char* actionName, const QString& text, QWidget* parent)
	{
		auto* button = new QPushButton(text, parent);
		QObject::connect(button, &QPushButton::clicked, mw, [mw, actionName]() {
			if (ScrAction* action = mw->scrActions.value(actionName))
				action->trigger();
		});
		return button;
	}

	QDoubleSpinBox* numberBox(QWidget* parent, double low, double high, int decimals, const QString& suffix)
	{
		auto* spin = new QDoubleSpinBox(parent);
		spin->setRange(low, high);
		spin->setDecimals(decimals);
		spin->setSuffix(suffix);
		spin->setKeyboardTracking(false);
		return spin;
	}

	// All items on the pages, those inside groups too.
	void collectImages(const QList<PageItem*>& items, QList<PageItem*>& found)
	{
		for (PageItem* item : items)
		{
			if (item->isGroup())
				collectImages(item->getChildren(), found);
			else if (item->isImageFrame() && !item->Pfile.isEmpty())
				found.append(item);
		}
	}
}

// --- the base ---------------------------------------------------------------------------------------------------------

ScrimblePanel::ScrimblePanel(ScribusMainWindow* mw)
	: m_ScMW(mw)
{
	auto* inner = new QWidget();
	// The pressed-in choice has to be plain to see on the dark theme.
	inner->setStyleSheet("QToolButton:checked { background: #1473e6; color: #ffffff; }");
	m_layout = new QVBoxLayout(inner);
	m_layout->setContentsMargins(6, 6, 6, 6);
	m_layout->setSpacing(6);
	setWidget(inner);
	setWidgetResizable(true);
	setFrameShape(QFrame::NoFrame);
	// Documents are opened, closed and switched without a signal the panel could use, so it looks.
	auto* watch = new QTimer(this);
	connect(watch, &QTimer::timeout, this, [this]() {
		if (isVisible() && m_doc.data() != (m_ScMW->HaveDoc ? m_ScMW->doc : nullptr))
			scheduleRefresh();
	});
	watch->start(700);
}

void ScrimblePanel::showEvent(QShowEvent* e)
{
	QScrollArea::showEvent(e);
	scheduleRefresh();
}

void ScrimblePanel::scheduleRefresh()
{
	if (m_pending)
		return;
	m_pending = true;
	QTimer::singleShot(0, this, [this]() {
		m_pending = false;
		follow();
		if (!isVisible())
			return;
		m_updating = true;
		refresh();
		m_updating = false;
	});
}

void ScrimblePanel::follow()
{
	ScribusDoc* doc = m_ScMW->HaveDoc ? m_ScMW->doc : nullptr;
	if (doc == m_doc.data())
		return;
	if (m_doc)
	{
		disconnect(m_doc->m_Selection, nullptr, this, nullptr);
		disconnect(m_doc.data(), nullptr, this, nullptr);
	}
	m_doc = doc;
	if (m_doc)
	{
		connect(m_doc->m_Selection, &Selection::selectionChanged, this, &ScrimblePanel::scheduleRefresh);
		connect(m_doc.data(), &ScribusDoc::docChanged, this, &ScrimblePanel::scheduleRefresh);
	}
}

bool ScrimblePanel::ready() const
{
	return !m_updating && m_doc && m_ScMW->HaveDoc && m_doc.data() == m_ScMW->doc;
}

PageItem* ScrimblePanel::firstItem() const
{
	if (!m_doc || m_doc->m_Selection->isEmpty())
		return nullptr;
	return m_doc->m_Selection->itemAt(0);
}

void ScrimblePanel::changed()
{
	m_doc->changed();
	m_doc->changedPagePreview();
	m_doc->regionsChanged()->update(QRectF());
}

// --- Swatches ---------------------------------------------------------------------------------------------------------

ScrimbleSwatchesPanel::ScrimbleSwatchesPanel(ScribusMainWindow* mw)
	: ScrimblePanel(mw)
{
	auto* row = new QHBoxLayout();
	m_fill = new QToolButton(widget());
	m_fill->setText(tr("Fill"));
	m_stroke = new QToolButton(widget());
	m_stroke->setText(tr("Stroke"));
	for (QToolButton* b : { m_fill, m_stroke })
	{
		b->setCheckable(true);
		b->setAutoExclusive(true);
		row->addWidget(b);
		connect(b, &QToolButton::clicked, this, &ScrimblePanel::scheduleRefresh);
	}
	m_fill->setChecked(true);
	row->addStretch(1);
	row->addWidget(commandButton(mw, "editColorsAndFills", tr("New or Edit..."), widget()));
	m_layout->addLayout(row);
	m_list = new QListWidget(widget());
	m_list->setMinimumHeight(160);
	m_layout->addWidget(m_list, 1);
	connect(m_list, &QListWidget::itemClicked, this, [this](QListWidgetItem* entry) {
		apply(entry->data(Qt::UserRole).toString());
	});
}

void ScrimbleSwatchesPanel::refresh()
{
	m_list->clear();
	if (!m_doc)
		return;
	PageItem* item = firstItem();
	const bool stroke = m_stroke->isChecked();
	const QString current = item ? (stroke ? item->lineColor() : item->fillColor()) : QString();

	auto add = [this, &current](const QString& name, const QString& label, const QColor& color) {
		QPixmap swatch(18, 18);
		swatch.fill(color.isValid() ? color : Qt::white);
		auto* entry = new QListWidgetItem(QIcon(swatch), label, m_list);
		entry->setData(Qt::UserRole, name);
		if (name == current)
			m_list->setCurrentItem(entry);
	};
	add(CommonStrings::None, tr("[None]"), QColor());
	for (auto it = m_doc->PageColors.begin(); it != m_doc->PageColors.end(); ++it)
		add(it.key(), it.key(), ScColorEngine::getDisplayColor(it.value(), m_doc.data()));
}

void ScrimbleSwatchesPanel::apply(const QString& colorName)
{
	if (!ready() || !firstItem())
		return;
	// While text is being edited the colour goes to the letters, otherwise to the frame.
	const bool text = m_doc->appMode == modeEdit && firstItem()->isTextFrame();
	if (m_stroke->isChecked())
	{
		if (text)
			m_doc->itemSelection_SetStrokeColor(colorName);
		else
			m_doc->itemSelection_SetItemPen(colorName);
	}
	else
	{
		if (text)
			m_doc->itemSelection_SetFillColor(colorName);
		else
			m_doc->itemSelection_SetItemBrush(colorName);
	}
	changed();
}

// --- Stroke -----------------------------------------------------------------------------------------------------------

ScrimbleStrokePanel::ScrimbleStrokePanel(ScribusMainWindow* mw)
	: ScrimblePanel(mw)
{
	auto* form = new QFormLayout();
	m_weight = numberBox(widget(), 0.0, 300.0, 2, tr(" pt"));
	m_type = new QComboBox(widget());
	m_type->addItem(tr("Solid"), int(Qt::SolidLine));
	m_type->addItem(tr("Dashed"), int(Qt::DashLine));
	m_type->addItem(tr("Dotted"), int(Qt::DotLine));
	m_type->addItem(tr("Dash Dot"), int(Qt::DashDotLine));
	m_type->addItem(tr("Dash Dot Dot"), int(Qt::DashDotDotLine));
	m_cap = new QComboBox(widget());
	m_cap->addItem(tr("Butt Cap"), int(Qt::FlatCap));
	m_cap->addItem(tr("Round Cap"), int(Qt::RoundCap));
	m_cap->addItem(tr("Projecting Cap"), int(Qt::SquareCap));
	m_join = new QComboBox(widget());
	m_join->addItem(tr("Miter Join"), int(Qt::MiterJoin));
	m_join->addItem(tr("Round Join"), int(Qt::RoundJoin));
	m_join->addItem(tr("Bevel Join"), int(Qt::BevelJoin));
	m_start = new QComboBox(widget());
	m_end = new QComboBox(widget());
	form->addRow(tr("Weight:"), m_weight);
	form->addRow(tr("Type:"), m_type);
	form->addRow(tr("Cap:"), m_cap);
	form->addRow(tr("Join:"), m_join);
	form->addRow(tr("Start:"), m_start);
	form->addRow(tr("End:"), m_end);
	m_layout->addLayout(form);
	m_layout->addStretch(1);

	connect(m_weight, &QDoubleSpinBox::valueChanged, this, [this](double v) {
		if (!ready() || !firstItem())
			return;
		m_doc->itemSelection_SetLineWidth(v);
		changed();
	});
	connect(m_type, &QComboBox::activated, this, [this]() {
		if (!ready() || !firstItem())
			return;
		m_doc->itemSelection_SetLineArt(Qt::PenStyle(m_type->currentData().toInt()));
		changed();
	});
	connect(m_cap, &QComboBox::activated, this, [this]() {
		if (!ready() || !firstItem())
			return;
		m_doc->itemSelection_SetLineEnd(Qt::PenCapStyle(m_cap->currentData().toInt()));
		changed();
	});
	connect(m_join, &QComboBox::activated, this, [this]() {
		if (!ready() || !firstItem())
			return;
		m_doc->itemSelection_SetLineJoin(Qt::PenJoinStyle(m_join->currentData().toInt()));
		changed();
	});
	connect(m_start, &QComboBox::activated, this, [this](int index) {
		if (!ready() || !firstItem())
			return;
		m_doc->itemSelection_ApplyArrowHead(index, -1);
		changed();
	});
	connect(m_end, &QComboBox::activated, this, [this](int index) {
		if (!ready() || !firstItem())
			return;
		m_doc->itemSelection_ApplyArrowHead(-1, index);
		changed();
	});
}

void ScrimbleStrokePanel::refresh()
{
	// The arrowheads are the document's: "None" first, then its list, as in Scribus's Properties.
	m_start->clear();
	m_end->clear();
	QStringList arrows(tr("None"));
	if (m_doc)
	{
		for (const ArrowDesc& arrow : m_doc->arrowStyles())
			arrows.append(arrow.name);
	}
	m_start->addItems(arrows);
	m_end->addItems(arrows);

	PageItem* item = firstItem();
	widget()->setEnabled(item != nullptr);
	if (!item)
		return;
	m_weight->setValue(item->lineWidth());
	m_type->setCurrentIndex(m_type->findData(int(item->lineStyle())));
	m_cap->setCurrentIndex(m_cap->findData(int(item->lineEnd())));
	m_join->setCurrentIndex(m_join->findData(int(item->lineJoin())));
	m_start->setCurrentIndex(item->startArrowIndex());
	m_end->setCurrentIndex(item->endArrowIndex());
}

// --- Paragraph and Character Styles -----------------------------------------------------------------------------------

ScrimbleStylesPanel::ScrimbleStylesPanel(ScribusMainWindow* mw, bool paragraph)
	: ScrimblePanel(mw),
	  m_paragraph(paragraph)
{
	m_hint = new QLabel(tr("Select a text frame, then tap a style."), widget());
	m_hint->setWordWrap(true);
	m_layout->addWidget(m_hint);
	m_list = new QListWidget(widget());
	m_list->setMinimumHeight(160);
	m_layout->addWidget(m_list, 1);
	// SCRIMBLE 2026-12-24: InDesign's Style Options windows; Scribus's Style Manager stays behind them.
	// m_layout->addWidget(commandButton(mw, "editStyles", tr("New or Edit Styles..."), widget()));
	auto* row = new QHBoxLayout();
	auto* make = new QPushButton(tr("New..."), widget());
	auto* options = new QPushButton(tr("Style Options..."), widget());
	row->addWidget(make);
	row->addWidget(options);
	m_layout->addLayout(row);
	connect(make, &QPushButton::clicked, this, [this]() {
		ScrimbleDocDialogs::styleOptions(m_ScMW, m_paragraph, QString());
		refresh();
	});
	connect(options, &QPushButton::clicked, this, [this]() {
		QListWidgetItem* entry = m_list->currentItem();
		if (!entry)
		{
			m_hint->setText(tr("Tap a style in the list first."));
			m_hint->setVisible(true);
			return;
		}
		ScrimbleDocDialogs::styleOptions(m_ScMW, m_paragraph, entry->data(Qt::UserRole).toString());
		refresh();
	});
	m_layout->addWidget(commandButton(mw, "editStyles", tr("Style Manager..."), widget()));
	connect(m_list, &QListWidget::itemClicked, this, [this](QListWidgetItem* entry) {
		if (!ready() || !firstItem() || !firstItem()->isTextFrame())
			return;
		const QString name = entry->data(Qt::UserRole).toString();
		if (m_paragraph)
			m_doc->itemSelection_SetNamedParagraphStyle(name);
		else
			m_doc->itemSelection_SetNamedCharStyle(name);
		changed();
	});
}

void ScrimbleStylesPanel::refresh()
{
	m_list->clear();
	if (!m_doc)
		return;
	PageItem* item = firstItem();
	const bool text = item && item->isTextFrame();
	m_hint->setVisible(!text);
	QString current;
	if (text)
		current = m_paragraph ? item->currentStyle().parent() : item->currentCharStyle().parent();

	const int count = m_paragraph ? m_doc->paragraphStyles().count() : m_doc->charStyles().count();
	for (int i = 0; i < count; ++i)
	{
		const BaseStyle& style = m_paragraph ? static_cast<const BaseStyle&>(m_doc->paragraphStyles()[i])
											 : static_cast<const BaseStyle&>(m_doc->charStyles()[i]);
		auto* entry = new QListWidgetItem(style.displayName(), m_list);
		entry->setData(Qt::UserRole, style.name());
		if (style.name() == current)
			m_list->setCurrentItem(entry);
	}
}

// --- Links ------------------------------------------------------------------------------------------------------------

ScrimbleLinksPanel::ScrimbleLinksPanel(ScribusMainWindow* mw)
	: ScrimblePanel(mw)
{
	m_hint = new QLabel(tr("No pictures are placed in this document."), widget());
	m_hint->setWordWrap(true);
	m_layout->addWidget(m_hint);
	m_list = new QListWidget(widget());
	m_list->setMinimumHeight(140);
	m_layout->addWidget(m_list, 1);
	auto* row = new QHBoxLayout();
	auto add = [this, row](const QString& text, void (ScrimbleLinksPanel::*slot)()) {
		auto* button = new QPushButton(text, widget());
		row->addWidget(button);
		connect(button, &QPushButton::clicked, this, slot);
	};
	add(tr("Go To"), &ScrimbleLinksPanel::goTo);
	add(tr("Relink..."), &ScrimbleLinksPanel::relink);
	add(tr("Update"), &ScrimbleLinksPanel::updateLink);
	m_layout->addLayout(row);
	m_layout->addWidget(commandButton(mw, "extrasManageImages", tr("Picture Manager..."), widget()));
}

void ScrimbleLinksPanel::refresh()
{
	const int chosen = m_list->currentRow();
	m_list->clear();
	m_items.clear();
	if (m_doc)
		collectImages(m_doc->DocItems, m_items);
	m_hint->setVisible(m_items.isEmpty());
	for (PageItem* item : std::as_const(m_items))
	{
		const QString page = item->OwnPage >= 0 ? tr("page %1").arg(item->OwnPage + 1) : tr("pasteboard");
		const QString status = item->imageIsAvailable ? tr("OK") : tr("MISSING");
		m_list->addItem(QString("%1\n%2, %3").arg(QFileInfo(item->Pfile).fileName(), page, status));
	}
	m_list->setCurrentRow(qBound(-1, chosen, m_list->count() - 1));
}

// Looked up again each time: the list may be older than the document.
PageItem* ScrimbleLinksPanel::listed() const
{
	if (!m_doc || !m_ScMW->HaveDoc || m_doc.data() != m_ScMW->doc)
		return nullptr;
	const int row = m_list->currentRow();
	if (row < 0 || row >= m_items.count())
		return nullptr;
	QList<PageItem*> now;
	collectImages(m_doc->DocItems, now);
	return now.contains(m_items.at(row)) ? m_items.at(row) : nullptr;
}

void ScrimbleLinksPanel::goTo()
{
	PageItem* item = listed();
	if (!item)
		return;
	if (item->OwnPage >= 0)
		m_ScMW->view->GotoPage(item->OwnPage);
	while (item->parentGroup())
		item = item->parentGroup();
	m_ScMW->view->deselectItems(true);
	m_ScMW->view->selectItem(item);
}

void ScrimbleLinksPanel::relink()
{
	PageItem* item = listed();
	if (!item)
		return;
	QStringList formats;
	const auto supported = QImageReader::supportedImageFormats();
	for (const QByteArray& format : supported)
		formats.append(QString("*.%1").arg(QString::fromLatin1(format)));
	formats << "*.eps" << "*.pdf" << "*.psd" << "*.tif" << "*.tiff";
	const QString file = QFileDialog::getOpenFileName(this, tr("Relink"), QFileInfo(item->Pfile).absolutePath(),
													  tr("Pictures (%1);;All Files (*)").arg(formats.join(' ')));
	// The dialog ran its own loop: look the frame up again.
	item = listed();
	if (file.isEmpty() || !item)
		return;
	m_doc->loadPict(file, item, false, true);
	item->update();
	changed();
	scheduleRefresh();
}

void ScrimbleLinksPanel::updateLink()
{
	PageItem* item = listed();
	if (!item)
		return;
	m_doc->loadPict(item->Pfile, item, true, true);
	item->update();
	changed();
	scheduleRefresh();
}

// --- Effects ----------------------------------------------------------------------------------------------------------

ScrimbleEffectsPanel::ScrimbleEffectsPanel(ScribusMainWindow* mw)
	: ScrimblePanel(mw)
{
	auto* form = new QFormLayout();
	m_opacity = numberBox(widget(), 0, 100, 0, tr(" %"));
	m_blend = new ComboBlendMode(widget());
	m_shadow = new QCheckBox(tr("Drop Shadow"), widget());
	m_x = numberBox(widget(), -500, 500, 1, tr(" pt"));
	m_y = numberBox(widget(), -500, 500, 1, tr(" pt"));
	m_blur = numberBox(widget(), 0, 100, 1, tr(" pt"));
	m_shadowOpacity = numberBox(widget(), 0, 100, 0, tr(" %"));
	m_color = new QComboBox(widget());
	form->addRow(tr("Opacity:"), m_opacity);
	form->addRow(tr("Blending:"), m_blend);
	form->addRow(m_shadow);
	form->addRow(tr("X offset:"), m_x);
	form->addRow(tr("Y offset:"), m_y);
	form->addRow(tr("Blur:"), m_blur);
	form->addRow(tr("Shadow opacity:"), m_shadowOpacity);
	form->addRow(tr("Shadow colour:"), m_color);
	m_layout->addLayout(form);
	m_layout->addStretch(1);

	connect(m_opacity, &QDoubleSpinBox::valueChanged, this, [this](double v) {
		if (!ready() || !firstItem())
			return;
		m_doc->itemSelection_SetItemFillTransparency(1.0 - v / 100.0);
		m_doc->itemSelection_SetItemLineTransparency(1.0 - v / 100.0);
		changed();
	});
	connect(m_blend, &QComboBox::activated, this, [this](int index) {
		if (!ready() || !firstItem())
			return;
		m_doc->itemSelection_SetItemFillBlend(index);
		m_doc->itemSelection_SetItemLineBlend(index);
		changed();
	});
	connect(m_shadow, &QCheckBox::clicked, this, &ScrimbleEffectsPanel::applyShadow);
	for (QDoubleSpinBox* spin : { m_x, m_y, m_blur, m_shadowOpacity })
		connect(spin, &QDoubleSpinBox::valueChanged, this, &ScrimbleEffectsPanel::applyShadow);
	connect(m_color, &QComboBox::activated, this, &ScrimbleEffectsPanel::applyShadow);
}

void ScrimbleEffectsPanel::applyShadow()
{
	PageItem* item = firstItem();
	if (!ready() || !item)
		return;
	m_doc->itemSelection_SetSoftShadow(m_shadow->isChecked(), m_color->currentText(), m_x->value(), m_y->value(),
									   m_blur->value(), item->softShadowShade(), 1.0 - m_shadowOpacity->value() / 100.0,
									   item->softShadowBlendMode(), item->softShadowErasedByObject(),
									   item->softShadowHasObjectTransparency());
	changed();
}

void ScrimbleEffectsPanel::refresh()
{
	m_color->clear();
	if (m_doc)
	{
		for (auto it = m_doc->PageColors.begin(); it != m_doc->PageColors.end(); ++it)
			m_color->addItem(it.key());
	}
	PageItem* item = firstItem();
	widget()->setEnabled(item != nullptr);
	if (!item)
		return;
	m_opacity->setValue(qRound((1.0 - item->fillTransparency()) * 100.0));
	m_blend->setCurrentIndex(item->fillBlendmode());
	m_shadow->setChecked(item->hasSoftShadow());
	m_x->setValue(item->softShadowXOffset());
	m_y->setValue(item->softShadowYOffset());
	m_blur->setValue(item->softShadowBlurRadius());
	m_shadowOpacity->setValue(qRound((1.0 - item->softShadowOpacity()) * 100.0));
	m_color->setCurrentIndex(m_color->findText(item->softShadowColor()));
}

// --- Text Wrap --------------------------------------------------------------------------------------------------------

ScrimbleTextWrapPanel::ScrimbleTextWrapPanel(ScribusMainWindow* mw)
	: ScrimblePanel(mw)
{
	const QList<QPair<QString, PageItem::TextFlowMode>> modes = {
		{ tr("No text wrap"), PageItem::TextFlowDisabled },
		{ tr("Wrap around bounding box"), PageItem::TextFlowUsesBoundingBox },
		{ tr("Wrap around object shape"), PageItem::TextFlowUsesFrameShape },
		{ tr("Wrap around contour line"), PageItem::TextFlowUsesContourLine },
		{ tr("Wrap around picture clipping path"), PageItem::TextFlowUsesImageClipping },
	};
	for (const auto& mode : modes)
	{
		auto* button = new QToolButton(widget());
		button->setText(mode.first);
		button->setCheckable(true);
		button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
		button->setProperty("flow", int(mode.second));
		m_layout->addWidget(button);
		m_buttons.append(button);
		const PageItem::TextFlowMode flow = mode.second;
		connect(button, &QToolButton::clicked, this, [this, flow]() {
			if (ready() && firstItem())
			{
				for (int i = 0; i < m_doc->m_Selection->count(); ++i)
					m_doc->m_Selection->itemAt(i)->setTextFlowMode(flow);
				changed();
				m_doc->invalidateAll();
			}
			scheduleRefresh();
		});
	}
	m_layout->addStretch(1);
}

void ScrimbleTextWrapPanel::refresh()
{
	PageItem* item = firstItem();
	widget()->setEnabled(item != nullptr);
	for (QToolButton* button : std::as_const(m_buttons))
		button->setChecked(item && button->property("flow").toInt() == int(item->textFlowMode()));
}
