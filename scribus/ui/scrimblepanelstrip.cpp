/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblepanelstrip.cpp - InDesign-style panel strip (ANDROID PORT 2026-12-21)
 ***************************************************************************/

#include "scrimblepanelstrip.h"

#include <QAction>
#include <QEvent>
#include <QFont>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QStyle>
#include <QCoreApplication>
#include <QTimer>
#include <QToolButton>

#include "manager/dock_manager.h"
#include "scraction.h"
#include "scribus.h"
#include "ui/scrimblepanels.h" // SCRIMBLE 2026-12-24
#include "ui/scrimblemorepanels.h" // SCRIMBLE 2026-12-24
#include "third_party/Qt-Advanced-Docking-System/src/DockAreaWidget.h"
#include "third_party/Qt-Advanced-Docking-System/src/DockWidget.h"
#include "ui/contentpalette.h"
#include "ui/layers.h"
#include "ui/pagepalette.h"
#include "ui/propertiespalette.h"
#include "ui/scrimbleworkspace.h"

namespace
{
	// Simple drawn icons in the mockup's style, for the strip entries that have no Scribus icon.
	enum class StripIcon { Links, Stroke, Swatches, Paragraph, Character, Toc, Preflight,
						   ParagraphStyles, CharacterStyles, Effects, TextWrap,
						   Align, Glyphs, Color, Gradient, FindChange }; // 2026-12-24: the last five

	QIcon stripIcon(StripIcon kind)
	{
		const int size = 48; // drawn large, scaled down by the button
		QPixmap pix(size, size);
		pix.fill(Qt::transparent);
		QPainter p(&pix);
		p.setRenderHint(QPainter::Antialiasing, true);
		const QColor ink = ScrimbleWorkspace::isEnabled() ? ScrimbleWorkspace::textColor() : QColor(0x30, 0x30, 0x30);
		p.setPen(QPen(ink, 3.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		p.setBrush(Qt::NoBrush);
		switch (kind)
		{
		case StripIcon::Links: // two chain links
			p.drawRoundedRect(QRectF(4, 17, 22, 14), 7, 7);
			p.drawRoundedRect(QRectF(22, 17, 22, 14), 7, 7);
			break;
		case StripIcon::Stroke: // lines of growing weight
			p.setPen(QPen(ink, 2, Qt::SolidLine, Qt::FlatCap));
			p.drawLine(8, 12, 40, 12);
			p.setPen(QPen(ink, 4, Qt::SolidLine, Qt::FlatCap));
			p.drawLine(8, 22, 40, 22);
			p.setPen(QPen(ink, 7, Qt::SolidLine, Qt::FlatCap));
			p.drawLine(8, 35, 40, 35);
			break;
		case StripIcon::Swatches: // four colour squares
			p.setPen(Qt::NoPen);
			p.fillRect(QRectF(8, 8, 15, 15), QColor(0xe0, 0x30, 0x30));
			p.fillRect(QRectF(25, 8, 15, 15), QColor(0x2a, 0x8c, 0xe0));
			p.fillRect(QRectF(8, 25, 15, 15), QColor(0xf5, 0xb8, 0x20));
			p.fillRect(QRectF(25, 25, 15, 15), QColor(0x30, 0xb0, 0x50));
			break;
		case StripIcon::Paragraph:
		case StripIcon::Character:
		{
			QFont f = p.font();
			f.setPixelSize(34);
			f.setBold(true);
			if (kind == StripIcon::Character)
				f.setFamily("serif");
			p.setFont(f);
			p.setPen(ink);
			p.drawText(QRect(0, 0, size, size), Qt::AlignCenter,
					   kind == StripIcon::Paragraph ? QString(QChar(0x00B6)) : QString("A"));
			break;
		}
		case StripIcon::Toc: // list lines with dots, like a table of contents
			p.setPen(QPen(ink, 3, Qt::SolidLine, Qt::RoundCap));
			for (int i = 0; i < 4; ++i)
			{
				const int y = 10 + i * 9;
				p.drawLine(8, y, 32, y);
				p.drawPoint(39, y);
			}
			break;
		case StripIcon::ParagraphStyles: // the sign with lines beside it
		case StripIcon::CharacterStyles:
		{
			QFont f = p.font();
			f.setPixelSize(30);
			f.setBold(true);
			if (kind == StripIcon::CharacterStyles)
				f.setFamily("serif");
			p.setFont(f);
			p.drawText(QRect(0, 0, 28, size), Qt::AlignCenter,
					   kind == StripIcon::ParagraphStyles ? QString(QChar(0x00B6)) : QString("A"));
			for (int i = 0; i < 4; ++i)
				p.drawLine(31, 13 + i * 7, 43, 13 + i * 7);
			break;
		}
		case StripIcon::Align: // two bars against a line
		{
			p.drawLine(9, 6, 9, 42);
			p.fillRect(QRect(12, 12, 28, 9), p.pen().color());
			p.fillRect(QRect(12, 27, 18, 9), p.pen().color());
			break;
		}
		case StripIcon::Glyphs:
		case StripIcon::Color:
		case StripIcon::Gradient:
		case StripIcon::FindChange:
		{
			const QColor ink = p.pen().color();
			if (kind == StripIcon::Glyphs)
			{
				QFont f = p.font();
				f.setPixelSize(30);
				f.setFamily("serif");
				p.setFont(f);
				p.drawText(QRect(0, 0, size, size), Qt::AlignCenter, QString("A&"));
			}
			else if (kind == StripIcon::Color)
			{
				p.setPen(Qt::NoPen);
				const QColor parts[3] = { QColor("#00aeef"), QColor("#ec008c"), QColor("#fff200") };
				for (int i = 0; i < 3; ++i)
				{
					p.setBrush(parts[i]);
					p.drawPie(QRect(7, 7, 34, 34), (90 + 120 * i) * 16, 120 * 16);
				}
			}
			else if (kind == StripIcon::Gradient)
			{
				QLinearGradient blend(8, 0, 40, 0);
				blend.setColorAt(0.0, Qt::white);
				blend.setColorAt(1.0, Qt::black);
				p.fillRect(QRect(8, 11, 32, 26), blend);
				p.drawRect(QRect(8, 11, 32, 26));
			}
			else
			{
				p.setPen(QPen(ink, 5, Qt::SolidLine, Qt::RoundCap));
				p.setBrush(Qt::NoBrush);
				p.drawEllipse(QRect(8, 8, 22, 22));
				p.drawLine(28, 28, 40, 40);
			}
			break;
		}
		case StripIcon::Effects: // fx
		{
			QFont f = p.font();
			f.setPixelSize(32);
			f.setItalic(true);
			f.setBold(true);
			f.setFamily("serif");
			p.setFont(f);
			p.drawText(QRect(0, 0, size, size), Qt::AlignCenter, QString("fx"));
			break;
		}
		case StripIcon::TextWrap: // lines of text going round a box
			p.drawRect(QRectF(17, 16, 15, 15));
			p.drawLine(6, 8, 42, 8);
			p.drawLine(6, 20, 12, 20);
			p.drawLine(37, 20, 42, 20);
			p.drawLine(6, 29, 12, 29);
			p.drawLine(37, 29, 42, 29);
			p.drawLine(6, 40, 42, 40);
			break;
		case StripIcon::Preflight: // the live preflight dot
			p.drawEllipse(QRectF(8, 8, 32, 32));
			p.setPen(Qt::NoPen);
			p.setBrush(QColor(0x30, 0xc0, 0x50));
			p.drawEllipse(QRectF(16, 16, 16, 16));
			break;
		}
		p.end();
		return QIcon(pix);
	}
}

ScrimblePanelStrip::ScrimblePanelStrip(ScribusMainWindow* mw)
	: QToolBar(tr("Panels"), mw),
	  m_ScMW(mw)
{
	setObjectName("ScrimblePanelStrip");
	setOrientation(Qt::Vertical);
	setMovable(false);
	setAllowedAreas(Qt::RightToolBarArea | Qt::LeftToolBarArea);
	setToolButtonStyle(Qt::ToolButtonIconOnly);
	const int iconSize = style()->pixelMetric(QStyle::PM_ToolBarIconSize, nullptr, this);
	setIconSize(QSize(iconSize, iconSize));
	mw->installEventFilter(this);
}

QToolButton* ScrimblePanelStrip::addButton(const QIcon& icon)
{
	auto* button = new QToolButton(this);
	button->setIcon(icon);
	button->setIconSize(iconSize());
	button->setAutoRaise(true);
	addWidget(button);
	return button;
}

void ScrimblePanelStrip::addPanel(ads::CDockWidget* dock, const QIcon& icon, const char* tip, bool named)
{
	if (dock == nullptr)
		return;
	PanelEntry entry;
	entry.button = addButton(icon.isNull() ? dock->icon() : icon);
	entry.button->setCheckable(true);
	entry.dock = dock;
	entry.tipSource = QString::fromLatin1(tip);
	entry.named = named; // SCRIMBLE 2026-12-24
	if (named)
	{
		// The name under the icon, small, so the strip stays narrow on a phone.
		QFont small = entry.button->font();
		small.setPixelSize(10);
		entry.button->setStyleSheet("QToolButton { min-width: 0px; padding: 2px 0px; font-size: 10px; }");
		entry.button->setFont(small);
		entry.button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
	}
	m_entries << entry;

	QToolButton* button = entry.button;
	connect(button, &QToolButton::clicked, this, [this, dock, button](bool checked) {
		if (checked)
			openPanel(dock);
		else
			dock->toggleView(false);
		button->setChecked(!dock->isClosed());
		// SCRIMBLE 2026-12-24: in landscape the strip is longer than the window and unfolds a second column, which would
		// stay on top of the panel just opened. Qt folds it again once the pointer has left, which a finger never does.
		QTimer::singleShot(0, this, [this]() {
			QEvent left(QEvent::Leave);
			QCoreApplication::sendEvent(this, &left);
		});
	});
	// Opened or closed some other way (Window menu, the panel's own close button): follow it.
	connect(dock, &ads::CDockWidget::viewToggled, this, [this, dock, button](bool open) {
		button->setChecked(open);
		if (open && !m_switching)
			closePanels(dock); // one panel at a time
	});
}

void ScrimblePanelStrip::addCommand(QAction* action, const QIcon& icon, const char* tip)
{
	if (action == nullptr)
		return;
	PanelEntry entry;
	entry.button = addButton(icon);
	entry.action = action;
	entry.tipSource = QString::fromLatin1(tip);
	m_entries << entry;

	QToolButton* button = entry.button;
	if (action->isCheckable()) // a window, such as Preflight Verifier: the icon shows whether it is open
	{
		button->setCheckable(true);
		button->setChecked(action->isChecked());
		connect(action, &QAction::toggled, button, &QToolButton::setChecked);
	}
	connect(button, &QToolButton::clicked, this, [action, button]() {
		action->trigger();
		if (action->isCheckable())
			button->setChecked(action->isChecked());
	});
	connect(action, &QAction::changed, button, [action, button]() { button->setEnabled(action->isEnabled()); });
	button->setEnabled(action->isEnabled());
}

void ScrimblePanelStrip::setupPanels(DockManager* dockManager)
{
	m_dockManager = dockManager;
	auto act = [this](const char* name) -> QAction* {
		return m_ScMW->scrActions.contains(name) ? static_cast<QAction*>(m_ScMW->scrActions[name].data()) : nullptr;
	};

	// SCRIMBLE 2026-12-24: InDesign's order, with its three named panels first (Adobe's picture of the default screen
	// shows Properties and Pages as named tabs, the rest as icons). Until then:
	// addPanel(dockManager->pagePalette, QIcon(), QT_TR_NOOP("Pages"));
	// addPanel(dockManager->layerPalette, QIcon(), QT_TR_NOOP("Layers"));
	// addCommand(act("extrasManageImages"), stripIcon(StripIcon::Links), QT_TR_NOOP("Links (images in the document)"));
	// addPanel(dockManager->propertiesPalette, stripIcon(StripIcon::Stroke), QT_TR_NOOP("Stroke (Properties, Line section)"));
	// addCommand(act("editColorsAndFills"), stripIcon(StripIcon::Swatches), QT_TR_NOOP("Swatches (colours and fills)"));
	// addCommand(act("editStyles"), stripIcon(StripIcon::Paragraph), QT_TR_NOOP("Paragraph and Character Styles"));
	// addPanel(dockManager->contentPalette, stripIcon(StripIcon::Character), QT_TR_NOOP("Character and Paragraph (text properties)"));
	// addSeparator();
	// addPanel(dockManager->propertiesPalette, QIcon(), QT_TR_NOOP("Properties"));
	// addCommand(act("extrasGenerateTableOfContents"), stripIcon(StripIcon::Toc), QT_TR_NOOP("Table of Contents (generate)"));
	// addCommand(act("toolsPreflightVerifier"), stripIcon(StripIcon::Preflight), QT_TR_NOOP("Preflight"));
	addPanel(dockManager->propertiesPalette, QIcon(), QT_TR_NOOP("Properties"), true);
	addPanel(dockManager->pagePalette, QIcon(), QT_TR_NOOP("Pages"), true);
	// SCRIMBLE 2026-12-24 (list item 42): Layers with the objects listed under each layer, as InDesign's. Until then
	// Scribus's own window, which "Layer Options..." in the new panel still opens:
	// addPanel(dockManager->layerPalette, QIcon(), QT_TR_NOOP("Layers"), true);
	{
		auto* dock = new ads::CDockWidget(dockManager, tr("Layers"));
		dock->setObjectName(QLatin1String("ScrimbleLayers"));
		dock->setWidget(new ScrimbleLayersPanel(m_ScMW), ads::CDockWidget::ForceNoScrollArea);
		dockManager->addDockFromPlugin(dock, true);
		addPanel(dock, dockManager->layerPalette->icon(), QT_TR_NOOP("Layers"), true);
	}
	addSeparator();
	// SCRIMBLE 2026-12-24 (InDesign list items 31-37): panels of their own. Until then these opened Scribus's windows
	// or a section of Properties:
	// addCommand(act("extrasManageImages"), stripIcon(StripIcon::Links), QT_TR_NOOP("Links"));
	// addPanel(dockManager->propertiesPalette, stripIcon(StripIcon::Stroke), QT_TR_NOOP("Stroke (Properties, Line section)"));
	// addCommand(act("editColorsAndFills"), stripIcon(StripIcon::Swatches), QT_TR_NOOP("Swatches"));
	// addCommand(act("editStyles"), stripIcon(StripIcon::Paragraph), QT_TR_NOOP("Paragraph and Character Styles"));
	// addPanel(dockManager->contentPalette, stripIcon(StripIcon::Character), QT_TR_NOOP("Character and Paragraph"));
	auto own = [this, dockManager](ScrimblePanel* panel, const QString& title, const char* name, StripIcon icon, const char* tip) {
		auto* dock = new ads::CDockWidget(dockManager, title);
		dock->setObjectName(QLatin1String(name));
		dock->setWidget(panel, ads::CDockWidget::ForceNoScrollArea);
		dockManager->addDockFromPlugin(dock, true); // known to the docking library, closed until asked for
		addPanel(dock, stripIcon(icon), tip);
	};
	own(new ScrimbleLinksPanel(m_ScMW), tr("Links"), "ScrimbleLinks", StripIcon::Links, QT_TR_NOOP("Links"));
	own(new ScrimbleStrokePanel(m_ScMW), tr("Stroke"), "ScrimbleStroke", StripIcon::Stroke, QT_TR_NOOP("Stroke"));
	own(new ScrimbleSwatchesPanel(m_ScMW), tr("Swatches"), "ScrimbleSwatches", StripIcon::Swatches, QT_TR_NOOP("Swatches"));
	own(new ScrimbleStylesPanel(m_ScMW, true), tr("Paragraph Styles"), "ScrimbleParagraphStyles", StripIcon::ParagraphStyles, QT_TR_NOOP("Paragraph Styles"));
	own(new ScrimbleStylesPanel(m_ScMW, false), tr("Character Styles"), "ScrimbleCharacterStyles", StripIcon::CharacterStyles, QT_TR_NOOP("Character Styles"));
	addPanel(dockManager->contentPalette, stripIcon(StripIcon::Character), QT_TR_NOOP("Character and Paragraph"));
	own(new ScrimbleEffectsPanel(m_ScMW), tr("Effects"), "ScrimbleEffects", StripIcon::Effects, QT_TR_NOOP("Effects"));
	own(new ScrimbleTextWrapPanel(m_ScMW), tr("Text Wrap"), "ScrimbleTextWrap", StripIcon::TextWrap, QT_TR_NOOP("Text Wrap"));
	// SCRIMBLE 2026-12-24 (list items 43-47):
	own(new ScrimbleColorPanel(m_ScMW), tr("Color"), "ScrimbleColor", StripIcon::Color, QT_TR_NOOP("Color"));
	own(new ScrimbleGradientPanel(m_ScMW), tr("Gradient"), "ScrimbleGradient", StripIcon::Gradient, QT_TR_NOOP("Gradient"));
	own(new ScrimbleAlignPanel(m_ScMW), tr("Align"), "ScrimbleAlign", StripIcon::Align, QT_TR_NOOP("Align"));
	own(new ScrimbleGlyphsPanel(m_ScMW), tr("Glyphs"), "ScrimbleGlyphs", StripIcon::Glyphs, QT_TR_NOOP("Glyphs"));
	own(new ScrimbleFindPanel(m_ScMW), tr("Find/Change"), "ScrimbleFindChange", StripIcon::FindChange, QT_TR_NOOP("Find/Change"));
	addCommand(act("extrasGenerateTableOfContents"), stripIcon(StripIcon::Toc), QT_TR_NOOP("Table of Contents and Index"));
	addCommand(act("toolsPreflightVerifier"), stripIcon(StripIcon::Preflight), QT_TR_NOOP("Preflight"));

	languageChange();
}

bool ScrimblePanelStrip::wantBottomSheet() const
{
	// Narrow (portrait): panels as a sheet along the bottom. Wide (landscape): beside the page.
	return m_ScMW->height() > m_ScMW->width();
}

void ScrimblePanelStrip::showPanel(ads::CDockWidget* dock)
{
	if (dock == nullptr)
		return;
	closePanels(nullptr);
	m_extraDock = dock;
	openPanel(dock);
}

void ScrimblePanelStrip::showPanel(const QString& objectName)
{
	for (const PanelEntry& entry : std::as_const(m_entries))
	{
		if (entry.dock && entry.dock->objectName() == objectName)
		{
			openPanel(entry.dock);
			entry.button->setChecked(!entry.dock->isClosed());
			return;
		}
	}
}

QString ScrimblePanelStrip::openPanelName() const
{
	for (const PanelEntry& entry : m_entries)
	{
		if (entry.dock && !entry.dock->isClosed())
			return entry.dock->objectName();
	}
	return QString();
}

void ScrimblePanelStrip::closePanels(ads::CDockWidget* except)
{
	m_switching = true;
	if (m_extraDock && m_extraDock != except && !m_extraDock->isClosed())
		m_extraDock->toggleView(false);
	for (const PanelEntry& entry : std::as_const(m_entries))
	{
		if (entry.dock && entry.dock != except && !entry.dock->isClosed())
			entry.dock->toggleView(false);
	}
	m_switching = false;
}

void ScrimblePanelStrip::placePanel(ads::CDockWidget* dock)
{
	if (m_dockManager == nullptr || dock == nullptr)
		return;
	const bool bottom = wantBottomSheet();
	if (m_panelArea && m_panelAreaAtBottom == bottom)
	{
		if (dock->dockAreaWidget() != m_panelArea)
			m_dockManager->addDockWidgetTabToArea(dock, m_panelArea);
		return;
	}
	// First panel, or the window turned: make the panel area on the right side or along the bottom.
	m_panelArea = m_dockManager->addDockWidget(bottom ? ads::BottomDockWidgetArea : ads::RightDockWidgetArea, dock);
	m_panelAreaAtBottom = bottom;
	if (m_panelArea)
	{
		// Panel width beside the page: 290 px (Scribus's default), at most 45% of the window.
		// Bottom sheet: 40% of the window height.
		const int total = bottom ? m_ScMW->height() : m_ScMW->width();
		const int panel = bottom ? total * 2 / 5 : qMin(290, total * 9 / 20);
		m_dockManager->setSplitterSizes(m_panelArea, bottom ? QList<int>{ total - panel, panel } : QList<int>{ total - panel, panel });
	}
}

void ScrimblePanelStrip::openPanel(ads::CDockWidget* dock)
{
	if (dock == nullptr)
		return;
	m_switching = true;
	closePanels(dock);
	placePanel(dock);
	dock->toggleView(true);
	dock->raise();
	m_switching = false;
	for (const PanelEntry& entry : std::as_const(m_entries))
	{
		if (entry.dock && entry.button)
			entry.button->setChecked(!entry.dock->isClosed());
	}
}

bool ScrimblePanelStrip::eventFilter(QObject* watched, QEvent* event)
{
	// The window turned: move the open panel between the side and the bottom.
	if (watched == m_ScMW && event->type() == QEvent::Resize && m_panelArea && m_panelAreaAtBottom != wantBottomSheet())
	{
		for (const PanelEntry& entry : std::as_const(m_entries))
		{
			if (entry.dock && !entry.dock->isClosed())
			{
				m_panelArea = nullptr;
				openPanel(entry.dock);
				break;
			}
		}
	}
	return QToolBar::eventFilter(watched, event);
}

void ScrimblePanelStrip::changeEvent(QEvent* e)
{
	if (e->type() == QEvent::LanguageChange)
		languageChange();
	QToolBar::changeEvent(e);
}

void ScrimblePanelStrip::languageChange()
{
	setWindowTitle(tr("Panels"));
	for (const PanelEntry& entry : std::as_const(m_entries))
	{
		if (entry.button)
			entry.button->setToolTip(tr(entry.tipSource.toLatin1().constData()));
		if (entry.button && entry.named) // SCRIMBLE 2026-12-24
			entry.button->setText(tr(entry.tipSource.toLatin1().constData()));
	}
}
