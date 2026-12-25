/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblemorepanels.cpp - InDesign's panels, list items 42-47 and 50 (2026-12-24)
 ***************************************************************************/

#include "scrimblemorepanels.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QToolButton>
#include <QToolTip>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QtMath>
#include <algorithm>

#include "appmodes.h"
#include "commonstrings.h"
#include "fonts/scface.h"
#include "iconmanager.h"
#include "pageitem.h"
#include "pageitem_table.h"
#include "pageitem_textframe.h"
#include "sccolorengine.h"
#include "scraction.h"
#include "scribus.h"
#include "scribusview.h"
#include "selection.h"
#include "text/specialchars.h"
#include "styles/charstyle.h"
#include "styles/paragraphstyle.h"
#include "text/storytext.h"
#include "ui/layers.h"
#include "ui/scmessagebox.h"
#include "ui/scrimblepanelstrip.h"
#include "undomanager.h"
#include "undostate.h"
#include "undotransaction.h"
#include "updatemanager.h"
#include "vgradient.h"

namespace
{
	QToolButton* iconButton(QWidget* parent, const QString& iconName, const QString& text)
	{
		auto* button = new QToolButton(parent);
		button->setIcon(IconManager::instance().loadIcon(iconName));
		button->setIconSize(QSize(24, 24));
		button->setToolTip(text);
		button->setAccessibleName(text);
		return button;
	}

	QLabel* wrapped(const QString& text, QWidget* parent)
	{
		auto* label = new QLabel(text, parent);
		label->setWordWrap(true);
		return label;
	}

	// The items of a list, those inside groups too.
	void collectTextFrames(const QList<PageItem*>& items, QList<PageItem*>& found)
	{
		for (PageItem* item : items)
		{
			if (item->isGroup())
				collectTextFrames(item->getChildren(), found);
			else if (item->isTextFrame() && !item->isNoteFrame() && item->prevInChain() == nullptr)
				found.append(item);
		}
	}

	// InDesign's eye and padlock. Off is a plain outlined box, bright enough to see and to tap (the checkboxes first used
	// here could hardly be seen on the dark theme).
	QIcon layerMark(bool lock, bool on, const QColor& ink)
	{
		QPixmap picture(48, 48);
		picture.fill(Qt::transparent);
		QPainter p(&picture);
		p.setRenderHint(QPainter::Antialiasing);
		p.setPen(QPen(ink, 4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		p.setBrush(Qt::NoBrush);
		if (!on)
		{
			p.setPen(QPen(QColor(ink.red(), ink.green(), ink.blue(), 140), 3));
			p.drawRoundedRect(QRect(10, 10, 28, 28), 3, 3);
		}
		else if (lock)
		{
			p.drawArc(QRect(15, 6, 18, 24), 0, 180 * 16);
			p.drawLine(15, 18, 15, 23);
			p.drawLine(33, 18, 33, 23);
			p.setBrush(ink);
			p.drawRoundedRect(QRect(10, 23, 28, 19), 3, 3);
		}
		else
		{
			QPainterPath eye(QPointF(4, 24));
			eye.quadTo(24, 2, 44, 24);
			eye.quadTo(24, 46, 4, 24);
			p.drawPath(eye);
			p.setBrush(ink);
			p.drawEllipse(QPointF(24, 24), 6, 6);
		}
		return QIcon(picture);
	}

	// What InDesign writes beside an object in the Layers panel: the first words, the picture's name, or its own name.
	QString lineName(PageItem* item)
	{
		if (item->isTextFrame() && item->itemText.length() > 0)
		{
			QString words = item->itemText.text(0, qMin(item->itemText.length(), 40));
			words.replace(SpecialChars::PARSEP, ' ');
			words.replace(SpecialChars::LINEBREAK, ' ');
			words.replace(SpecialChars::TAB, ' ');
			words = words.simplified();
			if (!words.isEmpty())
				return words.length() > 22 ? words.left(22) + QChar(0x2026) : words;
		}
		if (item->isImageFrame() && !item->Pfile.isEmpty())
			return QFileInfo(item->Pfile).fileName();
		return item->itemName();
	}
}

// --- Layers (item 42) --------------------------------------------------------------------------------------------------

ScrimbleLayersPanel::ScrimbleLayersPanel(ScribusMainWindow* mw)
	: ScrimblePanel(mw)
{
	m_tree = new QTreeWidget(widget());
	m_tree->setColumnCount(3);
	m_tree->setHeaderLabels({ tr("Layer / object"), tr("Show"), tr("Lock") });
	m_tree->header()->setStretchLastSection(false);
	m_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
	m_tree->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
	m_tree->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
	m_tree->setMinimumHeight(200);
	m_tree->setIconSize(QSize(22, 22));
	m_layout->addWidget(m_tree, 1);

	auto* row = new QHBoxLayout();
	auto* add = new QPushButton(tr("New Layer"), widget());
	auto* more = new QPushButton(tr("Layer Options..."), widget());
	row->addWidget(add);
	row->addWidget(more);
	m_layout->addLayout(row);

	connect(m_tree, &QTreeWidget::itemClicked, this, &ScrimbleLayersPanel::lineTapped);
	connect(add, &QPushButton::clicked, this, [this]() {
		if (!ready())
			return;
		m_doc->addLayer(QString(), true);
		redrawLayers();
	});
	// Scribus's own Layers window: rename, delete, order, print, colour, opacity.
	connect(more, &QPushButton::clicked, this, [this]() {
		if (m_ScMW->scrimblePanelStrip)
			m_ScMW->scrimblePanelStrip->showPanel(m_ScMW->layerPalette);
	});
}

void ScrimbleLayersPanel::redrawLayers()
{
	m_ScMW->layerPalette->rebuildList();
	m_ScMW->changeLayer(m_doc->activeLayer());
	m_ScMW->layerPalette->markActiveLayer();
	m_ScMW->showLayer();
	scheduleRefresh();
}

void ScrimbleLayersPanel::refresh()
{
	// Layers the user folded away stay folded.
	QList<int> folded;
	for (int i = 0; i < m_tree->topLevelItemCount(); ++i)
	{
		if (!m_tree->topLevelItem(i)->isExpanded())
			folded.append(m_tree->topLevelItem(i)->data(0, Qt::UserRole).toInt());
	}
	m_tree->clear();
	m_items.clear();
	if (!m_doc)
		return;
	for (int level = m_doc->layerCount() - 1; level >= 0; --level)
	{
		const int id = m_doc->layerIDFromLevel(level);
		if (id < 0)
			continue;
		auto* layer = new QTreeWidgetItem(m_tree);
		layer->setText(0, m_doc->layerName(id));
		layer->setData(0, Qt::UserRole, id);
		layer->setData(0, Qt::UserRole + 1, -1);
		const QColor ink = palette().color(QPalette::Text);
		layer->setIcon(1, layerMark(false, m_doc->layerVisible(id), ink));
		layer->setIcon(2, layerMark(true, m_doc->layerLocked(id), ink));
		if (id == m_doc->activeLayer())
		{
			QFont bold = m_tree->font();
			bold.setBold(true);
			layer->setFont(0, bold);
		}
		// Top object first, as InDesign lists them.
		for (int i = m_doc->Items->count() - 1; i >= 0; --i)
		{
			PageItem* item = m_doc->Items->at(i);
			if (item->m_layerID != id)
				continue;
			auto* line = new QTreeWidgetItem(layer);
			line->setText(0, lineName(item));
			line->setToolTip(0, item->itemName());
			line->setData(0, Qt::UserRole, id);
			line->setData(0, Qt::UserRole + 1, m_items.count());
			line->setIcon(2, layerMark(true, item->locked(), ink));
			m_items.append(item);
			if (m_doc->m_Selection->containsItem(item))
				line->setSelected(true);
		}
		layer->setExpanded(!folded.contains(id));
	}
}

PageItem* ScrimbleLayersPanel::itemOfLine(const QTreeWidgetItem* line) const
{
	const int index = line->data(0, Qt::UserRole + 1).toInt();
	if (!m_doc || index < 0 || index >= m_items.count())
		return nullptr;
	return m_doc->Items->contains(m_items.at(index)) ? m_items.at(index) : nullptr;
}

void ScrimbleLayersPanel::lineTapped(QTreeWidgetItem* line, int column)
{
	if (!ready())
		return;
	if (column != 0)
	{
		toggle(line, column);
		return;
	}
	if (line->data(0, Qt::UserRole + 1).toInt() < 0)
	{
		m_doc->setActiveLayer(line->data(0, Qt::UserRole).toInt());
		redrawLayers();
		return;
	}
	PageItem* item = itemOfLine(line);
	if (!item)
		return;
	if (!m_doc->layerVisible(item->m_layerID) || m_doc->layerLocked(item->m_layerID))
	{
		QToolTip::showText(QCursor::pos(), tr("Its layer is hidden or locked"), this);
		return;
	}
	// SCRIMBLE 2026-12-24: leaving a drawing tool throws away a path that was never finished, and the line tapped can
	// be that path (the list shows it while it is being drawn). Selecting it after that crashed the app.
	const QPointer<PageItem> alive(item);
	if (m_doc->appMode != modeNormal)
		m_ScMW->view->requestMode(modeNormal);
	m_ScMW->view->deselectItems(true);
	if (!alive || !m_doc->Items->contains(item))
	{
		scheduleRefresh();
		return;
	}
	if (item->OwnPage >= 0 && !m_doc->masterPageMode())
		m_ScMW->view->GotoPage(item->OwnPage);
	m_doc->setActiveLayer(item->m_layerID);
	m_ScMW->changeLayer(m_doc->activeLayer());
	m_ScMW->view->selectItem(item);
}

// The eye and the padlock. One object cannot be hidden on its own: Scribus only hides whole layers.
void ScrimbleLayersPanel::toggle(QTreeWidgetItem* line, int column)
{
	if (line->data(0, Qt::UserRole + 1).toInt() < 0)
	{
		const int id = line->data(0, Qt::UserRole).toInt();
		if (column == 1)
		{
			const bool on = !m_doc->layerVisible(id);
			m_doc->setLayerVisible(id, on);
			if (!on)
				m_doc->m_Selection->removeItemsOfLayer(id);
		}
		else if (column == 2)
		{
			const bool on = !m_doc->layerLocked(id);
			m_doc->setLayerLocked(id, on);
			if (on)
				m_doc->m_Selection->removeItemsOfLayer(id);
		}
		redrawLayers();
		return;
	}
	PageItem* item = itemOfLine(line);
	if (item && column == 2)
	{
		item->setLocked(!item->locked());
		item->update();
		changed();
		scheduleRefresh();
	}
}

// --- Align (item 43) ---------------------------------------------------------------------------------------------------

ScrimbleAlignPanel::ScrimbleAlignPanel(ScribusMainWindow* mw)
	: ScrimblePanel(mw)
{
	auto* form = new QFormLayout();
	m_to = new QComboBox(widget());
	m_to->addItem(tr("Align to Selection"), int(ScribusDoc::alignSelection));
	m_to->addItem(tr("Align to Margins"), int(ScribusDoc::alignMargins));
	m_to->addItem(tr("Align to Page"), int(ScribusDoc::alignPage));
	form->addRow(m_to);
	m_layout->addLayout(form);

	using Align = void (ScribusDoc::*)(ScribusDoc::AlignTo, ScribusDoc::AlignMethod, double);
	using Distribute = void (ScribusDoc::*)();

	m_layout->addWidget(new QLabel(tr("Align Objects:"), widget()));
	auto* align = new QGridLayout();
	int column = 0;
	auto addAlign = [this, align, &column](int row, const char* icon, const QString& text, Align how) {
		QToolButton* button = iconButton(widget(), QString::fromLatin1(icon), text);
		align->addWidget(button, row, column++ % 3);
		connect(button, &QToolButton::clicked, this, [this, how]() {
			if (!ready() || !firstItem())
				return;
			(m_doc.data()->*how)(ScribusDoc::AlignTo(m_to->currentData().toInt()), ScribusDoc::alignByMoving, 0.0);
			changed();
		});
	};
	addAlign(0, "align-horizontal-left", tr("Align left edges"), &ScribusDoc::itemSelection_AlignLeftIn);
	addAlign(0, "align-horizontal-center", tr("Align horizontal centres"), &ScribusDoc::itemSelection_AlignCenterHor);
	addAlign(0, "align-horizontal-right", tr("Align right edges"), &ScribusDoc::itemSelection_AlignRightIn);
	addAlign(1, "align-vertical-top", tr("Align top edges"), &ScribusDoc::itemSelection_AlignTopIn);
	addAlign(1, "align-vertical-center", tr("Align vertical centres"), &ScribusDoc::itemSelection_AlignCenterVer);
	addAlign(1, "align-vertical-bottom", tr("Align bottom edges"), &ScribusDoc::itemSelection_AlignBottomIn);
	m_layout->addLayout(align);

	m_layout->addWidget(new QLabel(tr("Distribute Objects:"), widget()));
	auto* spread = new QGridLayout();
	column = 0;
	auto addSpread = [this, spread, &column](const char* icon, const QString& text, Distribute how) {
		QToolButton* button = iconButton(widget(), QString::fromLatin1(icon), text);
		spread->addWidget(button, 0, column++);
		connect(button, &QToolButton::clicked, this, [this, how]() {
			if (!ready() || !firstItem())
				return;
			(m_doc.data()->*how)();
			changed();
		});
	};
	addSpread("distribute-horizontal-center", tr("Distribute horizontal centres"), &ScribusDoc::itemSelection_DistributeCenterH);
	addSpread("distribute-vertical-center", tr("Distribute vertical centres"), &ScribusDoc::itemSelection_DistributeCenterV);
	{
		QToolButton* across = iconButton(widget(), "distribute-horizontal-equal", tr("Equal horizontal spacing"));
		QToolButton* down = iconButton(widget(), "distribute-vertical-equal", tr("Equal vertical spacing"));
		spread->addWidget(across, 0, column++);
		spread->addWidget(down, 0, column++);
		connect(across, &QToolButton::clicked, this, [this]() {
			if (!ready() || !firstItem())
				return;
			m_doc->itemSelection_DistributeDistH();
			changed();
		});
		connect(down, &QToolButton::clicked, this, [this]() {
			if (!ready() || !firstItem())
				return;
			m_doc->itemSelection_DistributeDistV();
			changed();
		});
	}
	m_layout->addLayout(spread);
	m_hint = wrapped(tr("To select several objects, drag a box round them or hold Shift and tap each."), widget());
	m_layout->addWidget(m_hint);
	m_layout->addStretch(1);
}

void ScrimbleAlignPanel::refresh()
{
	m_hint->setVisible(!m_doc || m_doc->m_Selection->count() < 2);
}

// --- Glyphs (item 44) --------------------------------------------------------------------------------------------------

namespace
{
	struct GlyphRange
	{
		const char* name;
		uint first;
		uint last;
	};
	const GlyphRange glyphRanges[] = {
		{ QT_TRANSLATE_NOOP("ScrimbleGlyphsPanel", "Basic Latin"), 0x0021, 0x007E },
		{ QT_TRANSLATE_NOOP("ScrimbleGlyphsPanel", "Accented letters"), 0x00C0, 0x024F },
		{ QT_TRANSLATE_NOOP("ScrimbleGlyphsPanel", "Symbols and punctuation"), 0x00A1, 0x00BF },
		{ QT_TRANSLATE_NOOP("ScrimbleGlyphsPanel", "Dashes, quotes, bullets"), 0x2010, 0x205E },
		{ QT_TRANSLATE_NOOP("ScrimbleGlyphsPanel", "Currency"), 0x20A0, 0x20C0 },
		{ QT_TRANSLATE_NOOP("ScrimbleGlyphsPanel", "Arrows and maths"), 0x2190, 0x22FF },
		{ QT_TRANSLATE_NOOP("ScrimbleGlyphsPanel", "Shapes and dingbats"), 0x25A0, 0x27BF },
		{ QT_TRANSLATE_NOOP("ScrimbleGlyphsPanel", "Greek"), 0x0370, 0x03FF },
		{ QT_TRANSLATE_NOOP("ScrimbleGlyphsPanel", "Cyrillic"), 0x0400, 0x04FF },
		{ QT_TRANSLATE_NOOP("ScrimbleGlyphsPanel", "Ligatures"), 0xFB00, 0xFB06 }
	};
}

ScrimbleGlyphsPanel::ScrimbleGlyphsPanel(ScribusMainWindow* mw)
	: ScrimblePanel(mw)
{
	m_hint = wrapped(QString(), widget());
	m_layout->addWidget(m_hint);
	m_range = new QComboBox(widget());
	for (const GlyphRange& range : glyphRanges)
		m_range->addItem(tr(range.name));
	m_layout->addWidget(m_range);
	m_list = new QListWidget(widget());
	m_list->setViewMode(QListView::IconMode);
	m_list->setResizeMode(QListView::Adjust);
	m_list->setMovement(QListView::Static);
	m_list->setIconSize(QSize(34, 34));
	m_list->setSpacing(2);
	m_list->setMinimumHeight(180);
	m_layout->addWidget(m_list, 1);
	connect(m_range, &QComboBox::activated, this, &ScrimblePanel::scheduleRefresh);
	connect(m_list, &QListWidget::itemClicked, this, [this](QListWidgetItem* entry) {
		insert(entry->data(Qt::UserRole).toUInt());
	});
}

void ScrimbleGlyphsPanel::refresh()
{
	if (!m_doc)
	{
		m_list->clear();
		m_shown.clear();
		m_hint->setText(tr("No document is open."));
		return;
	}
	PageItem* item = firstItem();
	const bool text = item && item->isTextFrame();
	const ScFace face = text ? item->currentCharStyle().font() : m_doc->paragraphStyles().get(CommonStrings::DefaultParagraphStyle).charStyle().font();
	m_hint->setText(text ? tr("%1. Tap a character to put it at the cursor.").arg(face.scName())
						 : tr("%1. Select a text frame to put characters in it.").arg(face.scName()));
	const QString wanted = face.scName() + QLatin1Char('|') + QString::number(m_range->currentIndex());
	if (wanted == m_shown)
		return;
	m_shown = wanted;
	m_list->clear();
	if (face.isNone())
		return;

	const GlyphRange& range = glyphRanges[qBound(0, m_range->currentIndex(), int(std::size(glyphRanges)) - 1)];
	const QColor ink = palette().color(QPalette::Text);
	for (uint code = range.first; code <= range.last; ++code)
	{
		if (!face.canRender(QChar(code)))
			continue;
		const ScFace::gid_type glyph = face.char2CMap(code);
		// At size 1 the outline is about ten units tall, from the top of the line (as Scribus's character table reads it).
		const FPointArray outline = face.glyphOutline(glyph, 1.0);
		if (outline.size() < 4)
			continue;
		const QPainterPath path = outline.toQPainterPath(false);
		QPixmap picture(68, 68);
		picture.fill(Qt::transparent);
		QPainter painter(&picture);
		painter.setRenderHint(QPainter::Antialiasing);
		const double scale = 4.8; // one height for all, so a full stop stays small and on the line
		const QRectF box = path.boundingRect();
		painter.translate(34.0 - box.center().x() * scale, 4.0);
		painter.scale(scale, scale);
		painter.fillPath(path, ink);
		painter.end();
		auto* entry = new QListWidgetItem(QIcon(picture), QString(), m_list);
		entry->setData(Qt::UserRole, code);
		entry->setToolTip(QStringLiteral("U+%1").arg(code, 4, 16, QLatin1Char('0')).toUpper());
	}
}

void ScrimbleGlyphsPanel::insert(uint code)
{
	PageItem* item = firstItem();
	if (!ready() || !item || !item->isTextFrame())
	{
		QToolTip::showText(QCursor::pos(), tr("Select a text frame first"), this);
		return;
	}
	if (m_doc->appMode != modeEdit)
	{
		m_ScMW->view->requestMode(modeEdit);
		if (m_doc->appMode != modeEdit)
			return;
	}
	m_ScMW->specialActionKeyEvent(int(code));
	item->update();
	changed();
}

// --- Colour (item 45) --------------------------------------------------------------------------------------------------

ScrimbleColorPanel::ScrimbleColorPanel(ScribusMainWindow* mw)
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
	}
	m_fill->setChecked(true);
	m_mode = new QComboBox(widget());
	m_mode->addItem("CMYK");
	m_mode->addItem("RGB");
	row->addWidget(m_mode, 1);
	m_layout->addLayout(row);

	auto* grid = new QGridLayout();
	for (int i = 0; i < 4; ++i)
	{
		auto* name = new QLabel(widget());
		auto* slider = new QSlider(Qt::Horizontal, widget());
		auto* value = new QSpinBox(widget());
		grid->addWidget(name, i, 0);
		grid->addWidget(slider, i, 1);
		grid->addWidget(value, i, 2);
		m_names.append(name);
		m_sliders.append(slider);
		m_values.append(value);
		connect(slider, &QSlider::valueChanged, value, &QSpinBox::setValue);
		connect(value, &QSpinBox::valueChanged, this, [this, slider](int v) {
			slider->setValue(v);
			showColor();
		});
	}
	m_layout->addLayout(grid);
	m_preview = new QLabel(widget());
	m_preview->setFixedHeight(36);
	m_layout->addWidget(m_preview);
	m_label = new QLabel(widget());
	m_layout->addWidget(m_label);
	auto* use = new QPushButton(tr("Add to Swatches and Apply"), widget());
	m_layout->addWidget(use);
	m_layout->addStretch(1);

	connect(m_mode, &QComboBox::activated, this, &ScrimbleColorPanel::modeChanged);
	connect(use, &QPushButton::clicked, this, &ScrimbleColorPanel::apply);
	modeChanged();
}

bool ScrimbleColorPanel::cmyk() const
{
	return m_mode->currentIndex() == 0;
}

void ScrimbleColorPanel::modeChanged()
{
	const QStringList names = cmyk() ? QStringList({ "C", "M", "Y", "K" }) : QStringList({ "R", "G", "B", "" });
	for (int i = 0; i < 4; ++i)
	{
		const bool used = !names.at(i).isEmpty();
		m_names.at(i)->setText(names.at(i));
		m_names.at(i)->setVisible(used);
		m_sliders.at(i)->setVisible(used);
		m_values.at(i)->setVisible(used);
		m_sliders.at(i)->setRange(0, cmyk() ? 100 : 255);
		m_values.at(i)->setRange(0, cmyk() ? 100 : 255);
		m_values.at(i)->setSuffix(cmyk() ? tr(" %") : QString());
		m_values.at(i)->setValue(cmyk() && i == 3 ? 100 : 0);
	}
	showColor();
}

QColor ScrimbleColorPanel::shown() const
{
	if (cmyk())
		return QColor::fromCmykF(m_values.at(0)->value() / 100.0, m_values.at(1)->value() / 100.0,
								 m_values.at(2)->value() / 100.0, m_values.at(3)->value() / 100.0);
	return QColor(m_values.at(0)->value(), m_values.at(1)->value(), m_values.at(2)->value());
}

// InDesign's own names for unnamed colours.
QString ScrimbleColorPanel::swatchName() const
{
	if (cmyk())
		return QString("C=%1 M=%2 Y=%3 K=%4").arg(m_values.at(0)->value()).arg(m_values.at(1)->value())
				.arg(m_values.at(2)->value()).arg(m_values.at(3)->value());
	return QString("R=%1 G=%2 B=%3").arg(m_values.at(0)->value()).arg(m_values.at(1)->value()).arg(m_values.at(2)->value());
}

void ScrimbleColorPanel::showColor()
{
	if (m_preview == nullptr)
		return;
	m_preview->setStyleSheet(QString("background: %1; border: 1px solid #808080;").arg(shown().name()));
	m_label->setText(swatchName());
}

void ScrimbleColorPanel::refresh()
{
	// The sliders keep what was last set: InDesign's users pick a colour, then give it to one object after another.
	showColor();
}

void ScrimbleColorPanel::apply()
{
	if (!ready())
		return;
	const QString name = swatchName();
	if (!m_doc->PageColors.contains(name))
	{
		ScColor color;
		if (cmyk())
			color.setCmykColorF(m_values.at(0)->value() / 100.0, m_values.at(1)->value() / 100.0,
								m_values.at(2)->value() / 100.0, m_values.at(3)->value() / 100.0);
		else
			color.setRgbColor(m_values.at(0)->value(), m_values.at(1)->value(), m_values.at(2)->value());
		m_doc->PageColors.insert(name, color);
		m_ScMW->requestUpdate(reqColorsUpdate);
	}
	PageItem* item = firstItem();
	if (!item)
	{
		m_doc->changed();
		QToolTip::showText(QCursor::pos(), tr("Added to Swatches. Select an object to give it the colour."), this);
		return;
	}
	const bool text = m_doc->appMode == modeEdit && item->isTextFrame();
	if (m_stroke->isChecked())
	{
		if (text)
			m_doc->itemSelection_SetStrokeColor(name);
		else
			m_doc->itemSelection_SetItemPen(name);
	}
	else
	{
		if (text)
			m_doc->itemSelection_SetFillColor(name);
		else
			m_doc->itemSelection_SetItemBrush(name);
	}
	changed();
}

// --- Gradient (item 46) ------------------------------------------------------------------------------------------------

ScrimbleGradientPanel::ScrimbleGradientPanel(ScribusMainWindow* mw)
	: ScrimblePanel(mw)
{
	m_hint = wrapped(tr("Select an object to give it a gradient fill."), widget());
	m_layout->addWidget(m_hint);
	auto* form = new QFormLayout();
	m_type = new QComboBox(widget());
	m_type->addItem(tr("None"), int(Gradient_None));
	m_type->addItem(tr("Linear"), int(Gradient_Linear));
	m_type->addItem(tr("Radial"), int(Gradient_Radial));
	m_from = new QComboBox(widget());
	m_to = new QComboBox(widget());
	m_angle = new QDoubleSpinBox(widget());
	m_angle->setRange(-180, 180);
	m_angle->setDecimals(0);
	m_angle->setSuffix(tr(" \u00B0"));
	m_angle->setKeyboardTracking(false);
	form->addRow(tr("Type:"), m_type);
	form->addRow(tr("Start:"), m_from);
	form->addRow(tr("End:"), m_to);
	form->addRow(tr("Angle:"), m_angle);
	m_layout->addLayout(form);
	auto* row = new QHBoxLayout();
	m_reverse = new QPushButton(tr("Reverse"), widget());
	m_edit = new QPushButton(tr("Drag on Page"), widget());
	row->addWidget(m_reverse);
	row->addWidget(m_edit);
	m_layout->addLayout(row);
	m_layout->addStretch(1);

	connect(m_type, &QComboBox::activated, this, &ScrimbleGradientPanel::apply);
	connect(m_from, &QComboBox::activated, this, &ScrimbleGradientPanel::apply);
	connect(m_to, &QComboBox::activated, this, &ScrimbleGradientPanel::apply);
	connect(m_reverse, &QPushButton::clicked, this, [this]() {
		if (!ready() || !firstItem())
			return;
		const int from = m_from->currentIndex();
		m_from->setCurrentIndex(m_to->currentIndex());
		m_to->setCurrentIndex(from);
		apply();
	});
	connect(m_angle, &QDoubleSpinBox::valueChanged, this, [this](double v) {
		if (ready())
			setAngle(v);
	});
	// The toolbox's Gradient Swatch tool: drag the ends on the page.
	connect(m_edit, &QPushButton::clicked, this, [this]() {
		if (ScrAction* tool = m_ScMW->scrActions.value("scrimbleGradient"))
			tool->trigger();
	});
}

void ScrimbleGradientPanel::refresh()
{
	m_from->clear();
	m_to->clear();
	PageItem* item = firstItem();
	const bool usable = m_doc && item && !item->locked();
	m_hint->setVisible(!usable);
	for (QWidget* control : { static_cast<QWidget*>(m_type), static_cast<QWidget*>(m_from), static_cast<QWidget*>(m_to),
							  static_cast<QWidget*>(m_angle), static_cast<QWidget*>(m_reverse), static_cast<QWidget*>(m_edit) })
		control->setEnabled(usable);
	if (!m_doc)
		return;
	for (auto it = m_doc->PageColors.begin(); it != m_doc->PageColors.end(); ++it)
	{
		QPixmap swatch(16, 16);
		swatch.fill(ScColorEngine::getDisplayColor(it.value(), m_doc.data()));
		m_from->addItem(QIcon(swatch), it.key());
		m_to->addItem(QIcon(swatch), it.key());
	}
	m_from->setCurrentIndex(m_from->findText("White"));
	m_to->setCurrentIndex(m_to->findText("Black"));
	if (!usable)
		return;
	const int type = item->gradientType();
	m_type->setCurrentIndex(m_type->findData(type)); // blank for the kinds this panel does not offer
	const auto& stops = item->fill_gradient.colorStops();
	if (type != Gradient_None && stops.count() >= 2)
	{
		m_from->setCurrentIndex(m_from->findText(stops.first()->name));
		m_to->setCurrentIndex(m_to->findText(stops.last()->name));
	}
	const double dx = item->gradientEndX() - item->gradientStartX();
	const double dy = item->gradientEndY() - item->gradientStartY();
	m_angle->setValue(type == Gradient_Linear ? std::round(qRadiansToDegrees(std::atan2(-dy, dx))) : 0.0);
	m_angle->setEnabled(type == Gradient_Linear);
	m_reverse->setEnabled(type != Gradient_None);
}

void ScrimbleGradientPanel::apply()
{
	PageItem* item = firstItem();
	if (!ready() || !item || item->locked() || m_type->currentIndex() < 0)
		return;
	const int type = m_type->currentData().toInt();
	UndoTransaction transaction;
	if (UndoManager::undoEnabled())
		transaction = UndoManager::instance()->beginTransaction(item->getUName(), item->getUPixmap(), Um::SetFill, "", Um::IFill);
	const bool wasNone = item->gradientType() == Gradient_None;
	if (type != Gradient_None)
	{
		VGradient blend(VGradient::linear);
		blend.clearStops();
		const QString ends[2] = { m_from->currentText(), m_to->currentText() };
		for (int i = 0; i < 2; ++i)
		{
			if (!m_doc->PageColors.contains(ends[i]))
				continue;
			const QColor color = ScColorEngine::getRGBColor(m_doc->PageColors[ends[i]], m_doc.data());
			blend.addStop(color, i, 0.5, 1.0, ends[i], 100);
		}
		m_doc->itemSelection_SetFillGradient(blend);
	}
	// Setting the type also resets the direction, so it is only set when it changes.
	if (wasNone || item->gradientType() != type)
		m_doc->itemSelection_SetItemGradFill(type);
	if (transaction)
		transaction.commit();
	changed();
	scheduleRefresh();
}

// Turns a straight gradient, with an undo step of the same kind Scribus records after a drag on the page.
void ScrimbleGradientPanel::setAngle(double degrees)
{
	PageItem* item = firstItem();
	if (!item || item->locked() || item->gradientType() != Gradient_Linear)
		return;
	const double radians = qDegreesToRadians(degrees);
	const double dx = std::cos(radians);
	const double dy = -std::sin(radians);
	const double half = (item->width() * std::fabs(dx) + item->height() * std::fabs(dy)) / 2.0;
	const double cx = item->width() / 2.0;
	const double cy = item->height() / 2.0;

	double startX, startY, endX, endY, focalX, focalY, scale, skew;
	item->gradientVector(startX, startY, endX, endY, focalX, focalY, scale, skew);
	const double newStartX = cx - dx * half;
	const double newStartY = cy - dy * half;
	const double newEndX = cx + dx * half;
	const double newEndY = cy + dy * half;

	if (UndoManager::undoEnabled())
	{
		auto* state = new ScItemState<QList<FPoint> >(Um::GradPos);
		state->set("GRAD_POS");
		auto pair = [state](const char* key, double before, double after) {
			state->set(QString("OLD%1").arg(QLatin1String(key)), before);
			state->set(QLatin1String(key), after);
		};
		pair("STARTX", startX, newStartX);
		pair("STARTY", startY, newStartY);
		pair("ENDX", endX, newEndX);
		pair("ENDY", endY, newEndY);
		pair("FOCALX", focalX, newStartX);
		pair("FOCALY", focalY, newStartY);
		pair("SCALE", scale, scale);
		pair("SKEW", skew, skew);
		QList<FPoint> corners;
		for (const FPoint& corner : { item->gradientControl1(), item->gradientControl2(), item->gradientControl3(),
									  item->gradientControl4(), item->gradientControl5() })
			corners << corner << corner;
		// The stroke and mask gradients are read back by the undo step too: they stay as they are.
		double sx, sy, ex, ey, fx, fy, sc, sk;
		item->strokeGradientVector(sx, sy, ex, ey, fx, fy, sc, sk);
		pair("STROKESTARTX", sx, sx);
		pair("STROKESTARTY", sy, sy);
		pair("STROKEENDX", ex, ex);
		pair("STROKEENDY", ey, ey);
		pair("STROKEFOCALX", fx, fx);
		pair("STROKEFOCALY", fy, fy);
		pair("STROKESCALE", sc, sc);
		pair("STROKESKEW", sk, sk);
		pair("MARKSTARTX", item->GrMaskStartX, item->GrMaskStartX);
		pair("MARKSTARTY", item->GrMaskStartY, item->GrMaskStartY);
		pair("MARKENDX", item->GrMaskEndX, item->GrMaskEndX);
		pair("MARKENDY", item->GrMaskEndY, item->GrMaskEndY);
		pair("MARKFOCALX", item->GrMaskFocalX, item->GrMaskFocalX);
		pair("MARKFOCALY", item->GrMaskFocalY, item->GrMaskFocalY);
		pair("MARKSCALE", item->GrMaskScale, item->GrMaskScale);
		pair("MARKSKEW", item->GrMaskSkew, item->GrMaskSkew);
		state->setItem(corners);
		UndoManager::instance()->action(item, state);
	}
	item->setGradientVector(newStartX, newStartY, newEndX, newEndY, newStartX, newStartY, scale, skew);
	item->update();
	changed();
}

// --- Find/Change (item 47) ---------------------------------------------------------------------------------------------

ScrimbleFindPanel::ScrimbleFindPanel(ScribusMainWindow* mw)
	: ScrimblePanel(mw)
{
	auto* form = new QFormLayout();
	m_find = new QLineEdit(widget());
	m_change = new QLineEdit(widget());
	m_case = new QCheckBox(tr("Case Sensitive"), widget());
	form->addRow(tr("Find what:"), m_find);
	form->addRow(tr("Change to:"), m_change);
	form->addRow(m_case);
	m_layout->addLayout(form);
	auto* row = new QHBoxLayout();
	auto add = [this, row](const QString& text, void (ScrimbleFindPanel::*slot)()) {
		auto* button = new QPushButton(text, widget());
		row->addWidget(button);
		connect(button, &QPushButton::clicked, this, slot);
	};
	add(tr("Find Next"), &ScrimbleFindPanel::findNext);
	add(tr("Change"), &ScrimbleFindPanel::changeOne);
	add(tr("Change All"), &ScrimbleFindPanel::changeAll);
	m_layout->addLayout(row);
	m_status = wrapped(tr("Searches the text frames on every page. Text inside tables is not searched."), widget());
	m_layout->addWidget(m_status);
	m_layout->addStretch(1);
	connect(m_find, &QLineEdit::returnPressed, this, &ScrimbleFindPanel::findNext);
}

void ScrimbleFindPanel::refresh()
{
}

Qt::CaseSensitivity ScrimbleFindPanel::sensitivity() const
{
	return m_case->isChecked() ? Qt::CaseSensitive : Qt::CaseInsensitive;
}

QList<PageItem*> ScrimbleFindPanel::stories() const
{
	QList<PageItem*> found;
	collectTextFrames(*m_doc->Items, found);
	std::stable_sort(found.begin(), found.end(), [](const PageItem* a, const PageItem* b) {
		if (a->OwnPage != b->OwnPage)
			return a->OwnPage < b->OwnPage;
		if (a->yPos() != b->yPos())
			return a->yPos() < b->yPos();
		return a->xPos() < b->xPos();
	});
	return found;
}

void ScrimbleFindPanel::findNext()
{
	if (!ready() || m_find->text().isEmpty())
		return;
	const QList<PageItem*> all = stories();
	if (all.isEmpty())
	{
		m_status->setText(tr("There are no text frames to search."));
		return;
	}
	// Carry on from the cursor while text is being edited, otherwise from the last match.
	int story = all.indexOf(m_lastStory);
	int from = story >= 0 ? m_lastPos : 0;
	PageItem* item = firstItem();
	if (m_doc->appMode == modeEdit && item && item->isTextFrame())
	{
		PageItem* head = item;
		while (head->prevInChain())
			head = head->prevInChain();
		if (all.contains(head))
		{
			story = all.indexOf(head);
			from = head->itemText.selectionLength() > 0 ? head->itemText.startOfSelection() + head->itemText.selectionLength()
														: head->itemText.cursorPosition();
		}
	}
	story = qMax(0, story);
	for (int i = 0; i <= all.count(); ++i)
	{
		PageItem* head = all.at((story + i) % all.count());
		int length = 0;
		const int at = head->itemText.indexOf(m_find->text(), i == 0 ? from : 0, sensitivity(), &length);
		if (at < 0)
			continue;
		if (length <= 0)
			length = m_find->text().length();
		// The frame of the chain that shows the match; text past the last frame stays with the last.
		PageItem* frame = head;
		frame->layout();
		while (frame->nextInChain() && at > frame->lastInFrame())
		{
			frame = frame->nextInChain();
			frame->layout();
		}
		if (!m_doc->layerVisible(frame->m_layerID) || m_doc->layerLocked(frame->m_layerID))
			continue;
		m_lastStory = head;
		m_lastPos = at + length;
		const bool overset = at > frame->lastInFrame();
		m_ScMW->view->requestMode(modeNormal);
		m_ScMW->view->deselectItems(true);
		if (frame->OwnPage >= 0)
			m_ScMW->view->GotoPage(frame->OwnPage);
		m_doc->setActiveLayer(frame->m_layerID);
		m_ScMW->changeLayer(m_doc->activeLayer());
		m_ScMW->view->selectItem(frame);
		m_ScMW->view->requestMode(modeEdit);
		head->itemText.deselectAll();
		head->itemText.setCursorPosition(at + length);
		head->itemText.select(at, length);
		frame->HasSel = true;
		frame->update();
		m_doc->regionsChanged()->update(QRectF());
		if (overset)
			m_status->setText(tr("Found in text that does not fit its frame."));
		else
			m_status->setText(frame->OwnPage >= 0 ? tr("Found on page %1.").arg(frame->OwnPage + 1) : tr("Found on the pasteboard."));
		return;
	}
	m_status->setText(tr("Not found."));
}

// Scribus's own undo steps for typed and deleted text (as its Search/Replace writes them).
void ScrimbleFindPanel::replace(PageItem* head, int pos, int length, const QString& with)
{
	head->itemText.deselectAll();
	head->itemText.setCursorPosition(pos);
	head->itemText.select(pos, length);
	if (UndoManager::undoEnabled())
	{
		auto* removed = new ScItemState<CharStyle>(Um::DeleteText, "", Um::IDelete);
		removed->set("DELETE_FRAMETEXT");
		removed->set("ETEA", QString("delete_frametext"));
		removed->set("TEXT_STR", head->itemText.selectedText());
		removed->set("START", pos);
		removed->setItem(head->itemText.charStyle(pos));
		UndoManager::instance()->action(head, removed);
		if (!with.isEmpty())
		{
			auto* added = new SimpleState(Um::InsertText, "", Um::ICreate);
			added->set("INSERT_FRAMETEXT");
			added->set("ETEA", QString("insert_frametext"));
			added->set("TEXT_STR", with);
			added->set("START", pos);
			UndoManager::instance()->action(head, added);
		}
	}
	head->itemText.replaceSelection(with);
	head->itemText.deselectAll();
	head->asTextFrame()->invalidateLayout(true);
	head->update();
}

void ScrimbleFindPanel::changeOne()
{
	if (!ready() || m_find->text().isEmpty())
		return;
	PageItem* item = firstItem();
	if (m_doc->appMode == modeEdit && item && item->isTextFrame())
	{
		PageItem* head = item;
		while (head->prevInChain())
			head = head->prevInChain();
		if (head->itemText.selectionLength() > 0
			&& head->itemText.selectedText().compare(m_find->text(), sensitivity()) == 0)
		{
			const int pos = head->itemText.startOfSelection();
			UndoTransaction transaction;
			if (UndoManager::undoEnabled())
				transaction = UndoManager::instance()->beginTransaction(head->getUName(), head->getUPixmap(), Um::ReplaceText, "", Um::IDelete);
			replace(head, pos, head->itemText.selectionLength(), m_change->text());
			if (transaction)
				transaction.commit();
			head->itemText.setCursorPosition(pos + m_change->text().length());
			item->HasSel = false;
			changed();
		}
	}
	findNext();
}

void ScrimbleFindPanel::changeAll()
{
	if (!ready() || m_find->text().isEmpty())
		return;
	if (m_doc->appMode != modeNormal)
		m_ScMW->view->requestMode(modeNormal);
	const QList<PageItem*> all = stories();
	int done = 0;
	int skipped = 0;
	UndoTransaction transaction;
	if (UndoManager::undoEnabled())
		transaction = UndoManager::instance()->beginTransaction(Um::Selection, Um::IGroup, Um::ReplaceText, QString(), Um::IDelete);
	for (PageItem* head : all)
	{
		int from = 0;
		int length = 0;
		int at = head->itemText.indexOf(m_find->text(), from, sensitivity(), &length);
		while (at >= 0)
		{
			if (length <= 0)
				length = m_find->text().length();
			if (head->locked() || !m_doc->layerVisible(head->m_layerID) || m_doc->layerLocked(head->m_layerID))
			{
				++skipped;
				from = at + length;
			}
			else
			{
				replace(head, at, length, m_change->text());
				++done;
				from = at + m_change->text().length();
			}
			if (from >= head->itemText.length())
				break;
			at = head->itemText.indexOf(m_find->text(), from, sensitivity(), &length);
		}
	}
	if (transaction)
	{
		if (done > 0)
			transaction.commit();
		else
			transaction.cancel();
	}
	if (done > 0)
		changed();
	m_lastStory = nullptr;
	QString report = tr("Changes made: %1.").arg(done);
	if (skipped > 0)
		report += QLatin1Char(' ') + tr("Left alone in locked or hidden frames: %1.").arg(skipped);
	m_status->setText(report);
}

// --- Table > Convert Text to Table (item 50) ---------------------------------------------------------------------------

void ScrimbleTables::convertTextToTable(ScribusMainWindow* mw)
{
	ScribusDoc* doc = mw->HaveDoc ? mw->doc : nullptr;
	PageItem* source = (doc && doc->m_Selection->count() == 1) ? doc->m_Selection->itemAt(0) : nullptr;
	const QString title = QObject::tr("Convert Text to Table");
	if (!source || !source->isTextFrame() || source->itemText.length() == 0)
	{
		ScMessageBox::information(mw, title, QObject::tr("Select one text frame that has text in it. Each paragraph becomes a row."));
		return;
	}
	if (source->prevInChain() || source->nextInChain() || source->locked() || source->isNoteFrame())
	{
		ScMessageBox::information(mw, title, QObject::tr("A linked or locked text frame cannot be converted. Unlink or unlock it first."));
		return;
	}
	const QStringList choices({ QObject::tr("Tab"), QObject::tr("Comma"), QObject::tr("Semicolon") });
	bool ok = false;
	const QString choice = QInputDialog::getItem(mw, title, QObject::tr("Column separator:"), choices, 0, false, &ok);
	if (!ok)
		return;
	// The window ran its own loop: look again.
	doc = mw->HaveDoc ? mw->doc : nullptr;
	if (!doc || doc->m_Selection->count() != 1 || doc->m_Selection->itemAt(0) != source)
		return;
	const int which = choices.indexOf(choice);
	const QChar separator = which == 1 ? QChar(',') : (which == 2 ? QChar(';') : SpecialChars::TAB);

	// Where each cell's text starts and how long it is, row by row.
	QList<QList<QPair<int, int> > > rows;
	QList<QPair<int, int> > row;
	const int length = source->itemText.length();
	int start = 0;
	for (int i = 0; i <= length; ++i)
	{
		const QChar ch = i < length ? source->itemText.text(i) : SpecialChars::PARSEP;
		if (ch == separator || ch == SpecialChars::PARSEP)
		{
			row.append(qMakePair(start, i - start));
			start = i + 1;
		}
		if (ch == SpecialChars::PARSEP)
		{
			rows.append(row);
			row.clear();
		}
	}
	while (!rows.isEmpty() && rows.last().count() == 1 && rows.last().first().second == 0)
		rows.removeLast();
	int columns = 1;
	for (const auto& line : std::as_const(rows))
		columns = qMax(columns, int(line.count()));
	if (rows.isEmpty())
		return;
	if (rows.count() * columns > 2000)
	{
		ScMessageBox::information(mw, title, QObject::tr("This text would make more than 2000 cells."));
		return;
	}

	mw->view->requestMode(modeNormal);
	UndoTransaction transaction;
	if (UndoManager::undoEnabled())
		transaction = UndoManager::instance()->beginTransaction(Um::Selection, Um::IGroup, title, QString(), Um::ICreate);
	doc->dontResize = true;
	const int z = doc->itemAdd(PageItem::Table, PageItem::Unspecified, source->xPos(), source->yPos(),
							   source->width(), source->height(), 0, CommonStrings::None, CommonStrings::None);
	PageItem_Table* table = doc->Items->at(z)->asTable();
	// The rows, columns and words are part of making the table: the one undo step is the table itself. (Recorded one by
	// one, a redo brought back empty cells.)
	const bool recording = UndoManager::undoEnabled();
	if (recording)
		UndoManager::instance()->setUndoEnabled(false);
	if (rows.count() > 1)
		table->insertRows(0, rows.count() - 1);
	if (columns > 1)
		table->insertColumns(0, columns - 1);
	table->adjustTableToFrame();
	table->adjustFrameToTable();
	for (int r = 0; r < rows.count(); ++r)
	{
		for (int c = 0; c < rows.at(r).count(); ++c)
		{
			const QPair<int, int>& span = rows.at(r).at(c);
			if (span.second <= 0)
				continue;
			PageItem_TextFrame* cell = table->cellAt(r, c).textFrame();
			source->itemText.deselectAll();
			source->itemText.select(span.first, span.second);
			cell->itemText.insert(0, source->itemText, true);
			cell->invalidateLayout(false);
		}
	}
	source->itemText.deselectAll();
	if (recording)
		UndoManager::instance()->setUndoEnabled(true);
	doc->dontResize = false;
	doc->setRedrawBounding(table);
	table->update();
	// InDesign replaces the text with the table.
	mw->view->deselectItems(true);
	doc->m_Selection->addItem(source);
	doc->itemSelection_DeleteItem();
	if (transaction)
		transaction.commit();
	mw->view->deselectItems(true);
	mw->view->selectItem(table);
	doc->changed();
	doc->changedPagePreview();
	doc->regionsChanged()->update(QRectF());
}
