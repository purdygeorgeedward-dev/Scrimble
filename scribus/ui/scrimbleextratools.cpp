/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbleextratools.cpp - InDesign tools built from Scribus commands
    (SCRIMBLE 2026-12-24)
 ***************************************************************************/

#include "scrimbleextratools.h"

#include <QAction>
#include <QCursor>
#include <QGuiApplication>
#include <QTimer>
#include <QToolButton>
#include <QToolTip>

#include "appmodes.h"
#include "canvasmode.h"
#include "commonstrings.h"
#include "pageitem.h"
#include "sccolorengine.h"
#include "scraction.h"
#include "scribus.h"
#include "scribusdoc.h"
#include "scribusview.h"
#include "selection.h"
#include "ui/nodeeditpalette.h"
#include "ui/scrimbledocdialogs.h"
#include "ui/scrimblegaptool.h"
#include "undogui.h"
#include "undomanager.h"
#include "undotransaction.h"
#include "vgradient.h"
#include "ui/modetoolbar.h"

namespace
{
	enum FrameShape { OvalFrame = 1, PolygonFrame = 2 };
	enum PointWork { AddPoint, DeletePoint, CutPath };
}

ScrimbleExtraTools::ScrimbleExtraTools(ScribusMainWindow* mw, QObject* parent)
	: QObject(parent),
	  m_ScMW(mw)
{
	// 2026-12-24: the names and keys are set in actionmanager.cpp now.
	QAction* oval = addTool("scrimbleOvalFrame");
	QAction* polygon = addTool("scrimblePolygonFrame");
	oval->setCheckable(true);
	polygon->setCheckable(true);
	connect(oval, &QAction::triggered, this, [this, oval]() { drawFrame(oval, OvalFrame); });
	connect(polygon, &QAction::triggered, this, [this, polygon]() { drawFrame(polygon, PolygonFrame); });
	// Leaving the frame tool, or asking for the plain Rectangle Frame, ends the shape.
	if (ScrAction* frame = m_ScMW->scrActions.value("toolsInsertImageFrame"))
	{
		connect(frame, &QAction::toggled, this, [this, oval, polygon](bool on) {
			if (on)
				return;
			oval->setChecked(false);
			polygon->setChecked(false);
			if (m_doc)
				m_doc->scrimbleFrameShape = 0;
		});
		connect(frame, &QAction::triggered, this, [this]() {
			if (m_doc)
				m_doc->scrimbleFrameShape = 0;
		});
	}

	connect(addTool("scrimbleTypeOnPath"), &QAction::triggered, this, [this]() { typeOnPath(); });
	connect(addTool("scrimbleAnchorAdd"), &QAction::triggered, this, [this]() { editPoints(AddPoint); });
	connect(addTool("scrimbleAnchorDelete"), &QAction::triggered, this, [this]() { editPoints(DeletePoint); });
	connect(addTool("scrimbleScissors"), &QAction::triggered, this, [this]() { editPoints(CutPath); });
	// SCRIMBLE 2026-12-24 (list item 48): InDesign's Page tool. Here it opens the page's size and margins.
	connect(addTool("scrimblePageTool"), &QAction::triggered, this, [this]() {
		if (!m_doc)
			return;
		if (ScrAction* properties = m_ScMW->scrActions.value("pageManageProperties"))
			properties->trigger();
	});
	// InDesign's Rectangle and Ellipse tools: Scribus's shape tool set to one shape. Two commands of their own, so the
	// M and L keys always give that shape (the Scribus tool's key switched the tool off when pressed a second time).
	QAction* rectangle = addTool("scrimbleRectangle");
	QAction* ellipse = addTool("scrimbleEllipse");
	ellipse->setCheckable(true);
	connect(rectangle, &QAction::triggered, this, [this, ellipse]() {
		ellipse->setChecked(false);
		drawShape(0);
	});
	connect(ellipse, &QAction::triggered, this, [this, ellipse]() {
		drawShape(1);
		ellipse->setChecked(m_doc != nullptr);
	});
	if (ScrAction* shapes = m_ScMW->scrActions.value("toolsInsertShape"))
	{
		connect(shapes, &QAction::toggled, this, [ellipse](bool on) {
			if (!on)
				ellipse->setChecked(false);
		});
	}
	connect(addTool("scrimbleGradient"), &QAction::triggered, this, [this]() { gradient(); });

	// SCRIMBLE 2026-12-24 (list items 58-60): Scale, Shear, Gap and Direct Selection.
	connect(addTool("scrimbleScaleTool"), &QAction::triggered, this, [this]() { ScrimbleDocDialogs::scale(m_ScMW); });
	connect(addTool("scrimbleShearTool"), &QAction::triggered, this, [this]() { ScrimbleDocDialogs::shear(m_ScMW); });
	m_gap = new ScrimbleGapTool(m_ScMW, this);
	QAction* gap = addTool("scrimbleGapTool");
	QAction* direct = addTool("scrimbleDirectSelect");
	gap->setCheckable(true);
	direct->setCheckable(true);
	connect(gap, &QAction::triggered, this, [this](bool on) { useGap(on); });
	connect(direct, &QAction::triggered, this, [this](bool on) { useDirectSelection(on); });
	// Picking any other tool puts these two down.
	auto putDown = [this, gap, direct](const QAction* keep) {
		if (keep != gap && gap->isChecked())
		{
			gap->setChecked(false);
			m_gap->setActive(false);
		}
		if (keep != direct)
			direct->setChecked(false);
	};
	for (const char* name : { "toolsInsertTextFrame", "toolsInsertImageFrame", "toolsInsertTable", "toolsInsertShape", "toolsInsertPolygon",
							  "toolsInsertArc", "toolsInsertSpiral", "toolsInsertLine", "toolsInsertBezier", "toolsInsertFreehandLine",
							  "toolsInsertCalligraphicLine", "toolsInsertRenderFrame", "toolsRotate", "toolsZoom", "toolsPan", "toolsEyeDropper",
							  "toolsMeasurements", "toolsCopyProperties", "toolsLinkTextFrame", "toolsUnlinkTextFrame" })
	{
		if (ScrAction* other = m_ScMW->scrActions.value(name))
			connect(other, &QAction::triggered, this, [putDown]() { putDown(nullptr); });
	}
	for (QAction* other : std::as_const(m_tools))
	{
		connect(other, &QAction::triggered, this, [putDown, other]() { putDown(other); });
	}
	// Picking Selection puts them down. Scribus also presses it by itself after a tap on the page, so that alone
	// ends Direct Selection only once it has opened an object and Scribus has left that again.
	if (ScrAction* select = m_ScMW->scrActions.value("toolsSelect"))
	{
		connect(select, &QAction::triggered, this, [putDown]() { putDown(nullptr); });
		connect(select, &QAction::toggled, this, [this, gap, direct](bool on) {
			if (!on)
				return;
			if (gap->isChecked())
			{
				gap->setChecked(false);
				m_gap->setActive(false);
			}
			if (!direct->isChecked())
				return;
			if (m_directEditing)
			{
				m_directEditing = false;
				direct->setChecked(false);
				return;
			}
			QTimer::singleShot(0, this, [this, direct]() {
				if (direct->isChecked() && m_doc && m_doc->appMode == modeNormal)
					showSelectionTool(false);
			});
		});
	}
	setDoc(nullptr);
}

void ScrimbleExtraTools::selectionChanged()
{
	QAction* direct = m_tools.value("scrimbleDirectSelect");
	if (!direct || !direct->isChecked())
		return;
	QTimer::singleShot(100, this, [this]() {
		if (QGuiApplication::mouseButtons() != Qt::NoButton)
			selectionChanged();
		else
			directSelect();
	});
}

QAction* ScrimbleExtraTools::addTool(const QString& name)
{
	// Made by the ActionManager, so it has a key like any command. Given to the window so the key works.
	QAction* action = m_ScMW->scrActions.value(name);
	if (action == nullptr)
	{
		action = new QAction(name, this);
	}
	action->setObjectName(name);
	m_ScMW->addAction(action);
	m_tools.insert(name, action);
	return action;
}

void ScrimbleExtraTools::showSelectionTool(bool on)
{
	ScrAction* select = m_ScMW->scrActions.value("toolsSelect");
	if (!select || select->isChecked() == on)
		return;
	QObject::disconnect(select, SIGNAL(toggledData(bool,int)), m_ScMW, SLOT(setAppModeByToggle(bool,int)));
	select->setChecked(on);
	QObject::connect(select, SIGNAL(toggledData(bool,int)), m_ScMW, SLOT(setAppModeByToggle(bool,int)));
}

void ScrimbleExtraTools::useGap(bool on)
{
	QAction* gap = m_tools.value("scrimbleGapTool");
	if (on && m_doc)
	{
		if (m_doc->appMode != modeNormal)
			m_ScMW->view->requestMode(modeNormal);
		m_ScMW->view->deselectItems(true);
		gap->setChecked(true);
		showSelectionTool(false);
		m_gap->setActive(true);
		QToolTip::showText(QCursor::pos(), tr("Drag the space between two objects"));
	}
	else
	{
		gap->setChecked(false);
		m_gap->setActive(false);
		showSelectionTool(m_doc && m_doc->appMode == modeNormal);
	}
}

void ScrimbleExtraTools::useDirectSelection(bool on)
{
	QAction* direct = m_tools.value("scrimbleDirectSelect");
	m_directEditing = false;
	if (!on || !m_doc)
	{
		direct->setChecked(false);
		if (m_doc && (m_doc->appMode == modeEdit || m_doc->appMode == modeEditClip))
			m_ScMW->view->requestMode(m_doc->appMode == modeEditClip ? int(submodeEndNodeEdit) : int(modeNormal));
		showSelectionTool(m_doc && m_doc->appMode == modeNormal);
		return;
	}
	if (m_doc->appMode != modeNormal && m_doc->appMode != modeEditClip)
		m_ScMW->view->requestMode(modeNormal);
	direct->setChecked(true);
	if (m_doc->m_Selection->count() == 1)
		directSelect();
	else
	{
		showSelectionTool(false);
		QToolTip::showText(QCursor::pos(), tr("Tap an object to edit its points or its picture"));
	}
}

void ScrimbleExtraTools::directSelect()
{
	QAction* direct = m_tools.value("scrimbleDirectSelect");
	if (!m_doc || !direct->isChecked() || m_doc->appMode != modeNormal || m_doc->m_Selection->count() != 1)
		return;
	PageItem* item = m_doc->m_Selection->itemAt(0);
	if (item->locked() || item->isGroup() || item->isTable() || item->isSymbol())
	{
		QToolTip::showText(QCursor::pos(), tr("This object has no points to edit"));
		return;
	}
	m_directEditing = false;
	if (item->isImageFrame() && !item->Pfile.isEmpty() && item->imageIsAvailable)
		m_ScMW->view->requestMode(modeEdit); // the picture inside the frame
	else
	{
		if (item->isLine())
		{
			// A straight line has no points to drag until it is a path.
			if (ScrAction* convert = m_ScMW->scrActions.value("itemConvertToBezierCurve"))
				convert->trigger();
		}
		m_ScMW->view->requestMode(modeEditClip);
	}
	direct->setChecked(true);
	m_directEditing = m_doc->appMode != modeNormal;
}

void ScrimbleExtraTools::setDoc(ScribusDoc* doc)
{
	if (m_gap && m_doc != doc)
	{
		m_gap->setActive(false);
		for (const char* name : { "scrimbleGapTool", "scrimbleDirectSelect" })
		{
			if (QAction* action = m_tools.value(name))
				action->setChecked(false);
		}
	}
	if (doc && m_doc != doc)
	{
		// Direct Selection waits for something to be selected. Not at once: the finger may still be down.
		connect(doc->m_Selection, &Selection::selectionChanged, this, &ScrimbleExtraTools::selectionChanged, Qt::UniqueConnection);
	}
	m_doc = doc;
	for (QAction* action : std::as_const(m_tools))
		action->setEnabled(doc != nullptr);
}

PageItem* ScrimbleExtraTools::selectedItem(const QString& hint)
{
	if (!m_doc)
		return nullptr;
	if (m_doc->appMode != modeNormal && m_doc->appMode != modeEditClip)
		m_ScMW->view->requestMode(modeNormal);
	if (m_doc->m_Selection->count() == 1)
		return m_doc->m_Selection->itemAt(0);
	QToolTip::showText(QCursor::pos(), hint);
	return nullptr;
}

void ScrimbleExtraTools::drawShape(int subMode)
{
	if (!m_doc)
		return;
	m_ScMW->view->deselectItems(true);
	m_ScMW->view->requestMode(modeNormal);
	// The shape tool takes its shape from Scribus's mode toolbar; it is put back so that the shape picker's choice stays.
	const int picked = m_ScMW->modeToolBar->SubMode;
	m_ScMW->modeToolBar->SubMode = subMode;
	m_ScMW->view->requestMode(modeDrawShapes);
	m_ScMW->modeToolBar->SubMode = picked;
}

// Draws an image frame; the canvas then gives it the shape (canvasmode_create.cpp).
void ScrimbleExtraTools::drawFrame(QAction* tool, int shape)
{
	if (!m_doc)
		return;
	m_ScMW->view->deselectItems(true);
	if (m_doc->appMode != modeDrawImage)
		m_ScMW->view->requestMode(modeDrawImage);
	m_doc->scrimbleFrameShape = shape;
	for (const char* name : { "scrimbleOvalFrame", "scrimblePolygonFrame" })
		m_tools.value(name)->setChecked(m_tools.value(name) == tool);
}

// Scribus's shape editing, started in the wanted way (the Edit Shape window stays on screen to finish).
void ScrimbleExtraTools::editPoints(int what)
{
	PageItem* item = selectedItem(tr("Select one shape or path first"));
	if (!item)
		return;
	if (item->isLine())
	{
		// A straight line has no editable points until it is a path.
		if (ScrAction* convert = m_ScMW->scrActions.value("itemConvertToBezierCurve"))
			convert->trigger();
		item = m_doc->m_Selection->count() == 1 ? m_doc->m_Selection->itemAt(0) : nullptr;
	}
	if (!item || item->locked() || !(item->isPolygon() || item->isPolyLine() || item->isImageFrame() || item->isTextFrame()))
	{
		QToolTip::showText(QCursor::pos(), tr("This object's points cannot be edited"));
		return;
	}
	if (m_doc->appMode != modeEditClip)
		m_ScMW->view->requestMode(modeEditClip);
	NodePalette* points = m_ScMW->nodePalette;
	QAbstractButton* button = points->AddNode;
	if (what == DeletePoint)
		button = points->DeleteNode;
	else if (what == CutPath)
		button = points->PolySplit;
	if (button->isEnabled())
		button->click();
	else
		QToolTip::showText(QCursor::pos(), tr("This path is too short to cut"));
}

void ScrimbleExtraTools::gradient()
{
	PageItem* item = selectedItem(tr("Select an object first"));
	if (!item || item->locked())
		return;
	if (item->gradientType() == Gradient_None)
	{
		// InDesign's first gradient: white to black, left to right.
		UndoTransaction transaction;
		if (UndoManager::undoEnabled())
			transaction = UndoManager::instance()->beginTransaction(item->getUName(), item->getUPixmap(), Um::SetFill, "", Um::IFill);
		VGradient blend(VGradient::linear);
		blend.clearStops();
		const char* const ends[2] = { "White", "Black" };
		for (int i = 0; i < 2; ++i)
		{
			if (!m_doc->PageColors.contains(ends[i]))
				continue;
			const QColor shown = ScColorEngine::getRGBColor(m_doc->PageColors[ends[i]], m_doc);
			blend.addStop(shown, i, 0.5, 1.0, ends[i], 100);
		}
		m_doc->itemSelection_SetFillGradient(blend);
		m_doc->itemSelection_SetItemGradFill(Gradient_Linear);
		if (transaction)
			transaction.commit();
	}
	m_ScMW->view->editStrokeGradient = GradientEdit::Gradient;
	m_ScMW->view->requestMode(modeEditGradientVectors);
	m_ScMW->view->RefreshGradient(item);
}

// Turns the selected path into a path that carries text, and starts typing on it.
void ScrimbleExtraTools::typeOnPath()
{
	PageItem* path = selectedItem(tr("Select one line, curve or shape first"));
	if (!path || path->locked())
		return;
	if (path->isLine())
	{
		if (ScrAction* convert = m_ScMW->scrActions.value("itemConvertToBezierCurve"))
			convert->trigger();
		path = m_doc->m_Selection->count() == 1 ? m_doc->m_Selection->itemAt(0) : nullptr;
	}
	if (!path || !(path->isPolyLine() || path->isPolygon() || path->isSpiral() || path->isArc() || path->isRegularPolygon()))
	{
		QToolTip::showText(QCursor::pos(), tr("Text can only follow a line, curve or shape"));
		return;
	}
	UndoTransaction transaction;
	if (UndoManager::undoEnabled())
		transaction = UndoManager::instance()->beginTransaction(path->getUName(), path->getUPixmap(), Um::Create, "", Um::ICreate);
	const int index = m_doc->itemAdd(PageItem::TextFrame, PageItem::Unspecified, path->xPos(), path->yPos(),
									 path->width(), qMax(path->height(), 20.0), 0, CommonStrings::None, CommonStrings::None);
	if (index >= 0)
	{
		PageItem* frame = m_doc->Items->at(index);
		m_ScMW->view->deselectItems(true);
		m_doc->m_Selection->addItem(frame);
		m_doc->m_Selection->addItem(path);
		m_ScMW->view->ToPathText();
	}
	if (transaction)
		transaction.commit();
	if (m_doc->m_Selection->count() == 1 && m_doc->m_Selection->itemAt(0)->isPathText())
	{
		// The path stays visible, as InDesign's does. Path text is typed in the story editor, not on the page.
		PageItem* text = m_doc->m_Selection->itemAt(0);
		text->PoShow = true;
		text->update();
		if (ScrAction* editor = m_ScMW->scrActions.value("toolsEditWithStoryEditor"))
			editor->trigger();
	}
}
