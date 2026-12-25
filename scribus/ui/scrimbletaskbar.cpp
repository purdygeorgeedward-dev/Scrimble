/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbletaskbar.cpp - InDesign's Contextual Task Bar (SCRIMBLE 2026-12-24)
 ***************************************************************************/

#include "scrimbletaskbar.h"

#include <QAction>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QMenu>
#include <QMouseEvent>
#include <QTimer>
#include <QToolButton>

#include "appmodes.h"
#include "commonstrings.h"
#include "pageitem.h"
#include "scraction.h"
#include "scribus.h"
#include "scribusdoc.h"
#include "selection.h"
#include "styles/charstyle.h"
#include "styles/paragraphstyle.h"

ScrimbleTaskBar::ScrimbleTaskBar(ScribusMainWindow* mw, QWidget* area)
	: QFrame(area),
	  m_ScMW(mw),
	  m_area(area)
{
	setObjectName("ScrimbleTaskBar");
	// Two fingers drag it too (ui/scrimblewindows.h); the handle keeps the one-finger drag.
	setProperty("scrimbleTwoFingerMove", true);
	setStyleSheet(
		"QFrame#ScrimbleTaskBar { background: #3d3d3d; border: 1px solid #7a7a7a; border-radius: 8px; }"
		"QFrame#ScrimbleTaskBar QToolButton { color: #f0f0f0; background: transparent; border: none; border-radius: 4px;"
		" min-width: 0px; padding: 3px 5px; font-size: 11px; }"
		"QFrame#ScrimbleTaskBar QToolButton:pressed { background: #1473e6; }"
		"QFrame#ScrimbleTaskBar QToolButton:disabled { color: #8a8a8a; }"
		"QFrame#ScrimbleTaskBar QToolButton::menu-indicator { image: none; }");

	auto* layout = new QHBoxLayout(this);
	layout->setContentsMargins(3, 3, 3, 3);
	layout->setSpacing(1);

	// The handle: drag to move the bar out of the way.
	m_grip = new QToolButton(this);
	m_grip->setText(QString::fromUtf8("\u22EE"));
	m_grip->setToolTip(tr("Drag to move this bar"));
	m_grip->installEventFilter(this);
	layout->addWidget(m_grip);

	for (int c = 0; c < ContextCount; ++c)
	{
		m_rows[c] = new QWidget(this);
		// A grid, so that a bar too wide for the page area can stand on two lines (fitRows()).
		m_rowLayouts[c] = new QGridLayout(m_rows[c]);
		m_rowLayouts[c]->setContentsMargins(0, 0, 0, 0);
		m_rowLayouts[c]->setSpacing(1);
		layout->addWidget(m_rows[c]);
	}

	// Nothing selected: the choices on Adobe's help page.
	addCommand(Nothing, "toolsInsertImageFrame", tr("Add Frame"), tr("Drag on the page to draw a frame"));
	connect(addButton(Nothing, tr("Image"), tr("Place a picture")), &QToolButton::clicked, this,
			[this]() { m_ScMW->scrimblePlaceImages(); });
	addCommand(Nothing, "toolsInsertTextFrame", tr("Type"), tr("Drag on the page to draw a text frame"));
	addCommand(Nothing, "pageManageProperties", tr("Margins"), tr("Margins of this page"));
	addCommand(Nothing, "pageInsert", tr("Add Page"), tr("Add a page"));

	// A text frame: size, alignment, colour and styles.
	connect(addButton(Text, QString("A-"), tr("Smaller text")), &QToolButton::clicked, this, [this]() { changeFontSize(-1); });
	connect(addButton(Text, QString("A+"), tr("Bigger text")), &QToolButton::clicked, this, [this]() { changeFontSize(1); });

	QToolButton* align = addButton(Text, tr("Align"), tr("Paragraph alignment"));
	auto* alignMenu = new QMenu(align);
	const QString alignNames[4] = { tr("Align Left"), tr("Align Center"), tr("Align Right"), tr("Justify") };
	for (int i = 0; i < 4; ++i)
		connect(alignMenu->addAction(alignNames[i]), &QAction::triggered, this, [this, i]() {
			if (m_doc && !m_doc->m_Selection->isEmpty())
				m_doc->itemSelection_SetAlignment(i);
		});
	align->setMenu(alignMenu);
	align->setPopupMode(QToolButton::InstantPopup);

	QToolButton* color = addButton(Text, tr("Color"), tr("Text color"));
	auto* colorMenu = new QMenu(color);
	connect(colorMenu, &QMenu::aboutToShow, this, [this, colorMenu]() {
		colorMenu->clear();
		if (!m_doc)
			return;
		const QStringList names = m_doc->PageColors.keys();
		for (const QString& name : names)
			connect(colorMenu->addAction(name), &QAction::triggered, this, [this, name]() {
				if (m_doc && !m_doc->m_Selection->isEmpty())
					m_doc->itemSelection_SetFillColor(name);
			});
	});
	color->setMenu(colorMenu);
	color->setPopupMode(QToolButton::InstantPopup);

	QToolButton* styles = addButton(Text, tr("Styles"), tr("Paragraph styles"));
	auto* styleMenu = new QMenu(styles);
	connect(styleMenu, &QMenu::aboutToShow, this, [this, styleMenu]() {
		styleMenu->clear();
		if (!m_doc)
			return;
		const StyleSet<ParagraphStyle>& all = m_doc->paragraphStyles();
		for (int i = 0; i < all.count(); ++i)
		{
			const QString name = all[i].name();
			connect(styleMenu->addAction(name), &QAction::triggered, this, [this, name]() { m_ScMW->setNewParStyle(name); });
		}
	});
	styles->setMenu(styleMenu);
	styles->setPopupMode(QToolButton::InstantPopup);

	// An image frame.
	connect(addButton(Image, tr("Place Image"), tr("Put a picture in this frame")), &QToolButton::clicked, this, [this]() {
		ScrAction* action = m_ScMW->scrActions.value("fileImportImage");
		if (action)
			action->trigger();
		scheduleUpdate();
	});
	addCommand(Image, "itemAdjustImageToFrame", tr("Fit Picture"), tr("Fit content to frame"));
	addCommand(Image, "itemAdjustFrameToImage", tr("Fit Frame"), tr("Fit frame to content"));

	// Any other object. Adobe's page does not list these; they are Scrimble's choice.
	addCommand(Object, "itemDuplicate", tr("Duplicate"), tr("Duplicate"));
	addCommand(Object, "itemLock", tr("Lock"), tr("Lock or unlock"));
	// The Delete command is kept switched off by the application outside its menu, so the bar deletes itself.
	connect(addButton(Object, tr("Delete"), tr("Delete")), &QToolButton::clicked, this, [this]() {
		if (m_doc && !m_doc->m_Selection->isEmpty() && m_doc->appMode == modeNormal)
			m_doc->itemSelection_DeleteItem();
		scheduleUpdate();
	});

	QToolButton* more = new QToolButton(this);
	more->setText(QString::fromUtf8("\u2022\u2022\u2022"));
	more->setToolTip(tr("More"));
	auto* moreMenu = new QMenu(more);
	connect(moreMenu->addAction(tr("Show Properties Panel")), &QAction::triggered, this, [this]() {
		ScrAction* properties = m_ScMW->scrActions.value("toolsProperties");
		if (properties && !properties->isChecked())
			properties->trigger();
	});
	connect(moreMenu->addAction(tr("Hide Context Bar")), &QAction::triggered, this, [this]() {
		ScrAction* toggle = m_ScMW->scrActions.value("windowsScrimbleTaskBar");
		if (toggle)
			toggle->setChecked(false);
	});
	connect(moreMenu->addAction(tr("Reset Bar Position")), &QAction::triggered, this, [this]() {
		m_moved = QPoint();
		place();
	});
	more->setMenu(moreMenu);
	more->setPopupMode(QToolButton::InstantPopup);
	layout->addWidget(more);

	m_area->installEventFilter(this);
	if (ScrAction* toggle = m_ScMW->scrActions.value("windowsScrimbleTaskBar"))
		connect(toggle, &QAction::toggled, this, &ScrimbleTaskBar::scheduleUpdate);
	hide();
}

QToolButton* ScrimbleTaskBar::addButton(Context context, const QString& text, const QString& tip)
{
	auto* button = new QToolButton(m_rows[context]);
	button->setText(text);
	button->setToolTip(tip);
	m_rowLayouts[context]->addWidget(button, 0, m_rowLayouts[context]->count());
	return button;
}

// A button for one of the application's commands. Tool commands are switched on, never off, by it.
void ScrimbleTaskBar::addCommand(Context context, const char* actionName, const QString& text, const QString& tip)
{
	ScrAction* action = m_ScMW->scrActions.value(actionName);
	if (action == nullptr)
		return;
	QToolButton* button = addButton(context, text, tip);
	button->setEnabled(action->isEnabled());
	connect(button, &QToolButton::clicked, this, [this, action]() {
		const bool isTool = QString(action->objectName()).startsWith("tools") || action->isCheckable();
		if (!(isTool && action->isChecked()))
			action->trigger();
		scheduleUpdate();
	});
	connect(action, &QAction::changed, button, [action, button]() { button->setEnabled(action->isEnabled()); });
	// Scribus drops every connection of many commands when a document is opened, so the state is also read again
	// each time the selection changes.
	m_commands.append({ button, action });
}

void ScrimbleTaskBar::changeFontSize(int step)
{
	if (!m_doc || m_doc->m_Selection->isEmpty())
		return;
	const double size = m_doc->m_Selection->itemAt(0)->currentCharStyle().fontSize() / 10.0;
	m_doc->itemSelection_SetFontSize(qBound(1, qRound(size) + step, 2048) * 10);
}

void ScrimbleTaskBar::setDoc(ScribusDoc* doc)
{
	if (m_doc == doc)
		return;
	unsetDoc();
	m_doc = doc;
	if (m_doc)
	{
		connect(m_doc->m_Selection, &Selection::selectionChanged, this, &ScrimbleTaskBar::scheduleUpdate);
		connect(m_doc, &ScribusDoc::docChanged, this, &ScrimbleTaskBar::scheduleUpdate);
	}
	scheduleUpdate();
}

void ScrimbleTaskBar::unsetDoc()
{
	if (m_doc)
	{
		disconnect(m_doc->m_Selection, nullptr, this, nullptr);
		disconnect(m_doc, nullptr, this, nullptr);
	}
	m_doc = nullptr;
	hide();
}

void ScrimbleTaskBar::scheduleUpdate()
{
	if (m_pending)
		return;
	m_pending = true;
	QTimer::singleShot(0, this, &ScrimbleTaskBar::updateFromSelection);
}

void ScrimbleTaskBar::updateFromSelection()
{
	m_pending = false;
	const ScrAction* toggle = m_ScMW->scrActions.value("windowsScrimbleTaskBar");
	if (!m_doc || (toggle && !toggle->isChecked()))
	{
		hide();
		return;
	}
	Context context = Nothing;
	if (!m_doc->m_Selection->isEmpty())
	{
		const PageItem* item = m_doc->m_Selection->itemAt(0);
		if (m_doc->m_Selection->count() > 1)
			context = Object;
		else if (item->isTextFrame())
			context = Text;
		else if (item->isImageFrame())
			context = Image;
		else
			context = Object;
	}
	for (int c = 0; c < ContextCount; ++c)
		m_rows[c]->setVisible(c == context);
	for (const auto& command : std::as_const(m_commands))
	{
		if (command.second)
			command.first->setEnabled(command.second->isEnabled());
	}
	show();
	place();
	raise();
}

void ScrimbleTaskBar::dragBy(const QPoint& delta)
{
	const QPoint home((m_area->width() - width()) / 2, m_area->height() - height() - 28);
	m_moved = pos() + delta - home;
	place();
}

// At a large interface scale the buttons do not fit on one line; they then stand on two.
void ScrimbleTaskBar::fitRows()
{
	for (int c = 0; c < ContextCount; ++c)
	{
		const auto buttons = m_rows[c]->findChildren<QToolButton*>(Qt::FindDirectChildrenOnly);
		int width = 0;
		for (QToolButton* b : buttons)
			width += b->sizeHint().width() + 1;
		// 60: the handle, the "..." button and the bar's edges.
		const int perLine = (width + 60 > m_area->width()) ? (buttons.size() + 1) / 2 : buttons.size();
		for (int i = 0; i < buttons.size(); ++i)
		{
			m_rowLayouts[c]->removeWidget(buttons.at(i));
			m_rowLayouts[c]->addWidget(buttons.at(i), i / qMax(1, perLine), i % qMax(1, perLine));
		}
	}
}

// Bottom centre of the document area, plus however far it has been dragged.
void ScrimbleTaskBar::place()
{
	fitRows();
	// The new arrangement has to be measured before the bar takes its size.
	for (int c = 0; c < ContextCount; ++c)
		m_rowLayouts[c]->activate();
	layout()->invalidate();
	layout()->activate();
	resize(layout()->sizeHint());
	const int x = (m_area->width() - width()) / 2 + m_moved.x();
	const int y = m_area->height() - height() - 28 + m_moved.y();
	move(qBound(0, x, qMax(0, m_area->width() - width())), qBound(0, y, qMax(0, m_area->height() - height())));
}

bool ScrimbleTaskBar::eventFilter(QObject* watched, QEvent* event)
{
	if (watched == m_area && event->type() == QEvent::Resize && isVisible())
		place();
	if (watched == m_grip)
	{
		if (event->type() == QEvent::MouseButtonPress)
		{
			m_dragStart = static_cast<QMouseEvent*>(event)->globalPosition().toPoint();
			m_barStart = pos();
			return true;
		}
		if (event->type() == QEvent::MouseMove && (static_cast<QMouseEvent*>(event)->buttons() & Qt::LeftButton))
		{
			const QPoint home((m_area->width() - width()) / 2, m_area->height() - height() - 28);
			m_moved = m_barStart + static_cast<QMouseEvent*>(event)->globalPosition().toPoint() - m_dragStart - home;
			place();
			return true;
		}
	}
	return QFrame::eventFilter(watched, event);
}
