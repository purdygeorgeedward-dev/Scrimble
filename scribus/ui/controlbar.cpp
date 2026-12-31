/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    controlbar.cpp - InDesign-style Control bar (ANDROID PORT 2026-12-11)
 ***************************************************************************/

#include "controlbar.h"

#include <QAction>
#include <QButtonGroup>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QLabel>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QScroller>
#include <utility>
#include <QSizePolicy>
#include <QFrame>
#include <QToolButton>

#include "iconmanager.h"
#include "pageitem.h"
#include "scribus.h"
#include "scraction.h"
#include "scribusdoc.h"
#include "selection.h"
#include "styles/charstyle.h"
#include "styles/paragraphstyle.h"
#include "ui/fontcombo.h"
#include "ui/propertiespalette.h"
#include "ui/propertiespalette_xyz.h"

ControlBar::ControlBar(ScribusMainWindow* mw)
	: QToolBar(tr("Control"), mw),
	  m_ScMW(mw)
{
	setObjectName("ControlBar");
	setMovable(false);
	setAllowedAreas(Qt::TopToolBarArea | Qt::BottomToolBarArea);
	setToolButtonStyle(Qt::ToolButtonIconOnly);
#if defined(Q_OS_ANDROID)
	// Keep the restore control visible even while the document panels are hidden.
	auto* panels = new QToolButton(this);
	panels->setDefaultAction(m_ScMW->scrActions["specialToggleAllPalettes"]);
	panels->setToolButtonStyle(Qt::ToolButtonTextOnly);
	panels->setText(tr("Panels"));
	panels->setToolTip(tr("Hide or restore document panels"));
	panels->setAccessibleName(tr("Hide or restore document panels"));
	addWidget(panels);
#endif
	// On a narrow phone the context controls remain real widgets in a horizontal
	// scroller, rather than inaccessible QWidgetActions in an overflow menu.
	auto* scroll = new QScrollArea(this);
	scroll->setFrameShape(QFrame::NoFrame);
	scroll->setWidgetResizable(true);
	scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	scroll->setMinimumHeight(42);
	scroll->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	auto* content = new QWidget(scroll);
	m_row = new QHBoxLayout(content);
	m_row->setContentsMargins(4, 2, 4, 2);
	m_row->setSpacing(4);
	m_row->setSizeConstraint(QLayout::SetMinimumSize);
	m_emptyLabel = new QLabel(tr("Control"), content);
	m_row->addWidget(m_emptyLabel);
	scroll->setWidget(content);
	QScroller::grabGesture(scroll->viewport(), QScroller::TouchGesture);
	addWidget(scroll);
}

QDoubleSpinBox* ControlBar::addMirror(QDoubleSpinBox* source, QLabel** labelWidget)
{
	auto* label = new QLabel(this);
	label->setContentsMargins(6, 0, 2, 0);
	*labelWidget = label;
	m_row->addWidget(label);
	auto* mirror = new QDoubleSpinBox(this);
	mirror->setKeyboardTracking(false);
	mirror->setMinimumWidth(76);
	m_row->addWidget(mirror);
	m_frameWidgets << label << mirror;
	m_labels << label;

	syncMirror(mirror, source);
	// Properties panel -> Control bar
	connect(source, &QDoubleSpinBox::valueChanged, this, [this, mirror, source]() { syncMirror(mirror, source); });
	// Control bar -> Properties panel, whose own handler does the move/resize with undo.
	connect(mirror, &QDoubleSpinBox::valueChanged, this, [this, mirror, source](double value) {
		if (m_updating || !m_doc)
			return;
		if (!qFuzzyCompare(source->value(), value))
			source->setValue(value);
		else
			syncMirror(mirror, source);
	});
	return mirror;
}

void ControlBar::syncMirror(QDoubleSpinBox* mirror, QDoubleSpinBox* source)
{
	m_updating = true;
	mirror->setDecimals(source->decimals());
	mirror->setRange(source->minimum(), source->maximum());
	mirror->setSuffix(source->suffix());
	mirror->setSingleStep(source->singleStep());
	mirror->setValue(source->value());
	mirror->setEnabled(source->isEnabled());
	m_updating = false;
}

void ControlBar::connectToPalettes()
{
	PropertiesPalette_XYZ* xyz = m_ScMW->propertiesPalette ? m_ScMW->propertiesPalette->xyzPal : nullptr;
	if (!xyz || m_xSpin)
		return;

	QLabel* label = nullptr;
	m_xSpin = addMirror(xyz->xposSpin, &label);
	m_ySpin = addMirror(xyz->yposSpin, &label);
	m_wSpin = addMirror(xyz->widthSpin, &label);
	m_hSpin = addMirror(xyz->heightSpin, &label);
	m_rotSpin = addMirror(xyz->rotationSpin, &label);

	auto* separator = new QFrame(this);
	separator->setFrameShape(QFrame::VLine);
	m_row->addWidget(separator);
	m_textWidgets << separator;

	m_fontCombo = new FontCombo(this);
	m_fontCombo->setMinimumWidth(180);
	m_row->addWidget(m_fontCombo);
	m_textWidgets << m_fontCombo;
	connect(m_fontCombo, &QComboBox::textActivated, this, &ControlBar::handleFont);

	m_sizeSpin = new QDoubleSpinBox(this);
	m_sizeSpin->setKeyboardTracking(false);
	m_sizeSpin->setRange(0.5, 2048.0);
	m_sizeSpin->setDecimals(1);
	m_sizeSpin->setSuffix(tr(" pt"));
	m_row->addWidget(m_sizeSpin);
	m_textWidgets << m_sizeSpin;
	connect(m_sizeSpin, &QDoubleSpinBox::valueChanged, this, &ControlBar::handleFontSize);

	IconManager& im = IconManager::instance();
	const char* alignIcons[4] = { "format-justify-left", "format-justify-center", "format-justify-right", "format-justify-fill-block" };
	auto* group = new QButtonGroup(this);
	group->setExclusive(true);
	for (int i = 0; i < 4; ++i)
	{
		auto* button = new QToolButton(this);
		button->setCheckable(true);
		button->setAutoRaise(true);
		button->setIcon(im.loadIcon(alignIcons[i]));
		group->addButton(button, i);
		m_alignButtons[i] = button;
		m_row->addWidget(button);
		m_textWidgets << button;
	}
	connect(group, &QButtonGroup::idClicked, this, &ControlBar::handleAlignment);
	m_row->addStretch(1);

	languageChange();
	updateFromSelection();
}

void ControlBar::setDoc(ScribusDoc* doc)
{
	if (m_doc == doc)
		return;
	unsetDoc();
	m_doc = doc;
	if (!m_doc)
		return;
	if (m_fontCombo)
		m_fontCombo->RebuildList(m_doc);
	connect(m_doc->m_Selection, &Selection::selectionChanged, this, &ControlBar::updateFromSelection);
	connect(m_doc, &ScribusDoc::docChanged, this, &ControlBar::updateFromSelection);
	updateFromSelection();
}

void ControlBar::unsetDoc()
{
	if (m_doc)
	{
		disconnect(m_doc->m_Selection, nullptr, this, nullptr);
		disconnect(m_doc, nullptr, this, nullptr);
	}
	m_doc = nullptr;
	updateFromSelection();
}

void ControlBar::updateFromSelection()
{
	PageItem* item = nullptr;
	if (m_doc && m_doc->m_Selection->count() > 0)
		item = m_doc->m_Selection->itemAt(0);

	for (QWidget* widget : std::as_const(m_frameWidgets))
		widget->setVisible(item != nullptr);
	m_emptyLabel->setVisible(item == nullptr);
	const bool isText = (item != nullptr) && item->isTextFrame();
	for (QWidget* widget : std::as_const(m_textWidgets))
		widget->setVisible(isText);
	if (!isText || !m_fontCombo)
		return;

	m_updating = true;
	const CharStyle& cs = item->currentCharStyle();
	m_fontCombo->blockSignals(true);
	m_fontCombo->setCurrentText(cs.font().scName());
	m_fontCombo->blockSignals(false);
	m_sizeSpin->blockSignals(true);
	m_sizeSpin->setValue(cs.fontSize() / 10.0);
	m_sizeSpin->blockSignals(false);
	int alignment = static_cast<int>(item->currentStyle().alignment());
	if (alignment >= 0 && alignment < 4 && m_alignButtons[alignment])
		m_alignButtons[alignment]->setChecked(true);
	m_updating = false;
}

void ControlBar::handleFont(const QString& font)
{
	if (m_updating || !m_doc || m_doc->m_Selection->count() == 0)
		return;
	m_doc->itemSelection_SetFont(font);
}

void ControlBar::handleFontSize()
{
	if (m_updating || !m_doc || m_doc->m_Selection->count() == 0)
		return;
	m_doc->itemSelection_SetFontSize(qRound(m_sizeSpin->value() * 10.0));
}

void ControlBar::handleAlignment(int alignment)
{
	if (m_updating || !m_doc || m_doc->m_Selection->count() == 0)
		return;
	m_doc->itemSelection_SetAlignment(alignment);
}

void ControlBar::languageChange()
{
	setWindowTitle(tr("Control"));
	const QStringList labels = { tr("X"), tr("Y"), tr("W"), tr("H"), tr("Angle") };
	for (int i = 0; i < m_labels.count() && i < labels.count(); ++i)
		m_labels[i]->setText(labels[i]);
	if (m_alignButtons[0])
	{
		m_alignButtons[0]->setToolTip(tr("Align Left"));
		m_alignButtons[1]->setToolTip(tr("Align Center"));
		m_alignButtons[2]->setToolTip(tr("Align Right"));
		m_alignButtons[3]->setToolTip(tr("Justify"));
	}
	if (m_fontCombo)
		m_fontCombo->setToolTip(tr("Font"));
	if (m_sizeSpin)
		m_sizeSpin->setToolTip(tr("Font Size"));
}
