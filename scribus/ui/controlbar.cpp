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
#include <QGridLayout>  // ANDROID PORT 2026-12-21
#include <QLabel>
#include <QMenu>        // ANDROID PORT 2026-12-21
#include <QPainter>     // ANDROID PORT 2026-12-21
#include <QPixmap>      // ANDROID PORT 2026-12-21
#include <QToolButton>
#include <QWidgetAction> // ANDROID PORT 2026-12-21

#include "iconmanager.h"
#include "pageitem.h"
#include "scribus.h"
#include "scribusdoc.h"
#include "selection.h"
#include "styles/charstyle.h"
#include "styles/paragraphstyle.h"
#include "commonstrings.h" // ANDROID PORT 2026-12-21
#include "ui/basepointwidget.h"   // ANDROID PORT 2026-12-21
#include "ui/fontcombo.h"
#include "ui/propertiespalette.h"
#include "ui/propertiespalette_xyz.h"
#include "ui/scrimbleworkspace.h" // ANDROID PORT 2026-12-21
#include "ui/stylecombos.h"       // ANDROID PORT 2026-12-21

namespace
{
	// ANDROID PORT 2026-12-21: the reference point icon of the mockup, a 3 x 3 grid of squares.
	QIcon referencePointIcon()
	{
		const int size = 24;
		QPixmap pix(size, size);
		pix.fill(Qt::transparent);
		QPainter p(&pix);
		p.setRenderHint(QPainter::Antialiasing, false);
		const QColor colour = ScrimbleWorkspace::isEnabled() ? ScrimbleWorkspace::textColor() : QColor(Qt::darkGray);
		for (int row = 0; row < 3; ++row)
			for (int col = 0; col < 3; ++col)
				p.fillRect(2 + col * 7, 2 + row * 7, 6, 6, colour);
		p.end();
		return QIcon(pix);
	}
}

ControlBar::ControlBar(ScribusMainWindow* mw)
	: QToolBar(tr("Control"), mw),
	  m_ScMW(mw)
{
	setObjectName("ControlBar");
	setMovable(false);
	setAllowedAreas(Qt::TopToolBarArea | Qt::BottomToolBarArea);
	setToolButtonStyle(Qt::ToolButtonIconOnly);

	// ANDROID PORT 2026-12-21: text controls on their own bar, so they can wrap to a second row in portrait.
	m_textBar = new QToolBar(tr("Control: Text"), mw);
	m_textBar->setObjectName("ControlBarText");
	m_textBar->setMovable(false);
	m_textBar->setAllowedAreas(Qt::TopToolBarArea | Qt::BottomToolBarArea);
	m_textBar->setToolButtonStyle(Qt::ToolButtonIconOnly);
	mw->installEventFilter(this);
}

QDoubleSpinBox* ControlBar::addMirror(QDoubleSpinBox* source, QAction** labelAction)
{
	auto* label = new QLabel(this);
	label->setContentsMargins(6, 0, 2, 0);
	*labelAction = addWidget(label);
	auto* mirror = new QDoubleSpinBox(this);
	mirror->setKeyboardTracking(false);
	mirror->setMinimumWidth(ScrimbleWorkspace::isPhone() ? 72 : 90); // 90 everywhere until 2026-12-23
	// ANDROID PORT 2026-12-21: no up/down arrows on phones (as in the mockup); the number is typed or picked.
	if (ScrimbleWorkspace::isPhone())
		mirror->setButtonSymbols(QAbstractSpinBox::NoButtons);
	QAction* spinAction = addWidget(mirror);
	m_frameActions << *labelAction << spinAction;
	m_labelActions << *labelAction;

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
	PropertiesPalette_XYZ* xyz = m_ScMW->propertiesPalette->xyzPal;

	// ANDROID PORT 2026-12-21: reference point, as InDesign's: a 3 x 3 grid that opens the Properties panel's
	// anchor point picker. Picking a point sets the Properties panel's own picker, whose handler does the work.
	m_refPointButton = new QToolButton(this);
	m_refPointButton->setIcon(referencePointIcon());
	m_refPointButton->setPopupMode(QToolButton::InstantPopup);
	auto* refPointMenu = new QMenu(m_refPointButton);
	m_refPointWidget = new BasePointWidget(refPointMenu);
	const int refPointSize = ScrimbleWorkspace::isPhone() ? 96 : 88; // phones: 132 until 2026-12-23
	m_refPointWidget->setFixedSize(refPointSize, refPointSize);
	auto* refPointAction = new QWidgetAction(refPointMenu);
	refPointAction->setDefaultWidget(m_refPointWidget);
	refPointMenu->addAction(refPointAction);
	m_refPointButton->setMenu(refPointMenu);
	connect(m_refPointWidget, &BasePointWidget::buttonClicked, this, [this, xyz, refPointMenu](AnchorPoint anchor) {
		if (m_updating || !m_doc)
			return;
		xyz->basePointWidget->setSelectedAnchor(anchor); // emits buttonClicked -> PropertiesPalette_XYZ::handleBasePoint
		refPointMenu->close();
	});
	m_frameActions << addWidget(m_refPointButton);

	QAction* label = nullptr;
	m_xSpin = addMirror(xyz->xposSpin, &label);
	m_ySpin = addMirror(xyz->yposSpin, &label);
	m_wSpin = addMirror(xyz->widthSpin, &label);
	m_hSpin = addMirror(xyz->heightSpin, &label);
	m_rotSpin = addMirror(xyz->rotationSpin, &label);

	// ANDROID PORT 2026-12-21: the text controls are on m_textBar (see the constructor).
	// m_textActions << addSeparator();
	//
	// m_fontCombo = new FontCombo(this);
	// m_fontCombo->setMinimumWidth(180);
	// m_textActions << addWidget(m_fontCombo);
	// connect(m_fontCombo, &QComboBox::textActivated, this, &ControlBar::handleFont);

	// Font family and style side by side (FontComboH puts the style under the family; move it up to the same row).
	m_fontCombo = new FontComboH(m_textBar);
	if (auto* grid = qobject_cast<QGridLayout*>(m_fontCombo->layout()))
	{
		QLayoutItem* styleItem = grid->itemAtPosition(1, 0);
		QWidget* styleWidget = styleItem ? styleItem->widget() : nullptr;
		if (styleWidget)
		{
			grid->removeWidget(styleWidget);
			grid->addWidget(styleWidget, 0, 4);
		}
	}
	m_fontCombo->setMinimumWidth(ScrimbleWorkspace::isPhone() ? 180 : 300); // phones: 260 until 2026-12-23
	m_textActions << m_textBar->addWidget(m_fontCombo);
	connect(m_fontCombo, &FontComboH::fontSelected, this, &ControlBar::handleFont);

	// m_sizeSpin = new QDoubleSpinBox(this);
	m_sizeSpin = new QDoubleSpinBox(m_textBar);
	m_sizeSpin->setKeyboardTracking(false);
	m_sizeSpin->setRange(0.5, 2048.0);
	m_sizeSpin->setDecimals(1);
	m_sizeSpin->setSuffix(tr(" pt"));
	if (ScrimbleWorkspace::isPhone())
		m_sizeSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
	// m_textActions << addWidget(m_sizeSpin);
	m_textActions << m_textBar->addWidget(m_sizeSpin);
	connect(m_sizeSpin, &QDoubleSpinBox::valueChanged, this, &ControlBar::handleFontSize);

	IconManager& im = IconManager::instance();
	const char* alignIcons[4] = { "format-justify-left", "format-justify-center", "format-justify-right", "format-justify-fill-block" };
	auto* group = new QButtonGroup(this);
	group->setExclusive(true);
	for (int i = 0; i < 4; ++i)
	{
		// auto* button = new QToolButton(this);
		auto* button = new QToolButton(m_textBar); // ANDROID PORT 2026-12-21
		button->setCheckable(true);
		button->setAutoRaise(true);
		button->setIcon(im.loadIcon(alignIcons[i]));
		group->addButton(button, i);
		m_alignButtons[i] = button;
		// m_textActions << addWidget(button);
		m_textActions << m_textBar->addWidget(button); // ANDROID PORT 2026-12-21
	}
	connect(group, &QButtonGroup::idClicked, this, &ControlBar::handleAlignment);

	// ANDROID PORT 2026-12-21: paragraph style, as in the mockup ("¶ Body text").
	m_textActions << m_textBar->addSeparator();
	auto* paraLabel = new QLabel(QString::fromUtf8("\u00B6"), m_textBar);
	paraLabel->setContentsMargins(6, 0, 2, 0);
	m_textActions << m_textBar->addWidget(paraLabel);
	m_paraStyleCombo = new ParaStyleComboBox(m_textBar);
	m_paraStyleCombo->setMinimumWidth(ScrimbleWorkspace::isPhone() ? 120 : 160); // phones: 150 until 2026-12-23
	m_textActions << m_textBar->addWidget(m_paraStyleCombo);
	connect(m_paraStyleCombo, &ParaStyleComboBox::newStyle, this, &ControlBar::handleParagraphStyle);

	// Style and font lists change with the document.
	connect(m_ScMW, &ScribusMainWindow::UpdateRequest, this, &ControlBar::handleUpdateRequest);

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
	// if (m_fontCombo)
	// 	m_fontCombo->RebuildList(m_doc);
	if (m_fontCombo) // ANDROID PORT 2026-12-21: FontComboH
		m_fontCombo->rebuildList(m_doc);
	if (m_paraStyleCombo) // ANDROID PORT 2026-12-21
		m_paraStyleCombo->setDoc(m_doc);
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
	if (m_paraStyleCombo) // ANDROID PORT 2026-12-21
		m_paraStyleCombo->setDoc(nullptr);
	updateFromSelection();
}

void ControlBar::updateFromSelection()
{
	PageItem* item = nullptr;
	if (m_doc && m_doc->m_Selection->count() > 0)
		item = m_doc->m_Selection->itemAt(0);

	// ANDROID PORT 2026-12-21: the controls stay in place and are only enabled or disabled, so the bars
	// don't jump around under the finger when the selection changes (InDesign does the same).
	// for (QAction* a : std::as_const(m_frameActions))
	// 	a->setVisible(item != nullptr);
	const bool isText = (item != nullptr) && item->isTextFrame();
	// for (QAction* a : std::as_const(m_textActions))
	// 	a->setVisible(isText);
	if (m_refPointButton)
		m_refPointButton->setEnabled(item != nullptr);
	if (m_textBar)
		m_textBar->setEnabled(isText);
	if (item != nullptr && m_refPointWidget)
	{
		m_updating = true;
		m_refPointWidget->setSelectedAnchor(m_ScMW->propertiesPalette->xyzPal->basePointWidget->selectedAnchor());
		m_updating = false;
	}
	if (!isText || !m_fontCombo)
		return;

	m_updating = true;
	const CharStyle& cs = item->currentCharStyle();
	m_fontCombo->blockSignals(true);
	// m_fontCombo->setCurrentText(cs.font().scName());
	m_fontCombo->setCurrentFont(cs.font().scName()); // ANDROID PORT 2026-12-21: FontComboH
	m_fontCombo->blockSignals(false);
	m_sizeSpin->blockSignals(true);
	m_sizeSpin->setValue(cs.fontSize() / 10.0);
	m_sizeSpin->blockSignals(false);
	int alignment = static_cast<int>(item->currentStyle().alignment());
	if (alignment >= 0 && alignment < 4 && m_alignButtons[alignment])
		m_alignButtons[alignment]->setChecked(true);
	// ANDROID PORT 2026-12-21: paragraph style of the text at the cursor
	if (m_paraStyleCombo)
	{
		QString defaultParStyle = item->itemText.defaultStyle().parent();
		if (defaultParStyle.isEmpty())
			defaultParStyle = CommonStrings::DefaultParagraphStyle;
		const bool blocked = m_paraStyleCombo->blockSignals(true);
		m_paraStyleCombo->setDefaultStyle(defaultParStyle);
		m_paraStyleCombo->setStyle(item->currentStyle().parent());
		m_paraStyleCombo->blockSignals(blocked);
	}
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

// ANDROID PORT 2026-12-21
void ControlBar::handleParagraphStyle(const QString& name)
{
	if (m_updating || !m_doc || m_doc->m_Selection->count() == 0)
		return;
	m_ScMW->setNewParStyle(name);
}

// ANDROID PORT 2026-12-21
void ControlBar::handleUpdateRequest(int updateFlags)
{
	if ((updateFlags & reqParaStylesUpdate) && m_paraStyleCombo)
		m_paraStyleCombo->updateStyleList();
	if ((updateFlags & (reqDefFontListUpdate | reqDocFontListUpdate)) && m_fontCombo)
		m_fontCombo->rebuildList(m_doc);
}

// ANDROID PORT 2026-12-21: the text bar shares the row when both bars fit the window, else it gets its own row.
void ControlBar::setNarrow(bool narrow)
{
	if (!m_textBar || narrow == m_narrow)
		return;
	m_narrow = narrow;
	m_ScMW->removeToolBarBreak(m_textBar);
	if (m_narrow)
		m_ScMW->insertToolBarBreak(m_textBar);
}

// ANDROID PORT 2026-12-21
bool ControlBar::eventFilter(QObject* watched, QEvent* event)
{
	if (watched == m_ScMW && event->type() == QEvent::Resize && m_textBar)
	{
		const int needed = sizeHint().width() + m_textBar->sizeHint().width() + 16;
		setNarrow(needed > m_ScMW->width());
	}
	return QToolBar::eventFilter(watched, event);
}

void ControlBar::languageChange()
{
	setWindowTitle(tr("Control"));
	// const QStringList labels = { tr("X"), tr("Y"), tr("W"), tr("H"), tr("Angle") };
	const QStringList labels = { tr("X"), tr("Y"), tr("W"), tr("H"), QString::fromUtf8("\u2220") }; // ANDROID PORT 2026-12-21: angle sign, as in the mockup
	for (int i = 0; i < m_labelActions.count() && i < labels.count(); ++i)
	{
		auto* label = qobject_cast<QLabel*>(widgetForAction(m_labelActions[i]));
		if (label)
			label->setText(labels[i]);
	}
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
	if (m_rotSpin) // ANDROID PORT 2026-12-21
		m_rotSpin->setToolTip(tr("Angle"));
	if (m_refPointButton)
		m_refPointButton->setToolTip(tr("Reference Point"));
	if (m_paraStyleCombo)
		m_paraStyleCombo->setToolTip(tr("Paragraph Style"));
	if (m_textBar)
		m_textBar->setWindowTitle(tr("Control: Text"));
}
