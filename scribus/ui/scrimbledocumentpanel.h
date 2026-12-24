/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbledocumentpanel.h - InDesign's Properties panel with nothing
    selected (SCRIMBLE 2026-12-24)

    Document (size, orientation, pages, facing pages), Margins, Page,
    Rulers & Grids, Guides and Quick Actions. It sits at the top of the
    Properties panel; the object sections are hidden while it shows.
 ***************************************************************************/

#ifndef SCRIMBLEDOCUMENTPANEL_H
#define SCRIMBLEDOCUMENTPANEL_H

#include <QPointer>
#include <QWidget>

#include "scribusapi.h"

class QCheckBox;
class QGridLayout;
class QLabel;
class QSpinBox;
class QToolButton;
class QVBoxLayout;
class ScrSpinBox;
class ScribusDoc;
class ScribusMainWindow;

class SCRIBUS_API ScrimbleDocumentPanel : public QWidget
{
	Q_OBJECT

public:
	ScrimbleDocumentPanel(ScribusMainWindow* mw, QWidget* parent);

	/// Shows the values of this document and its current page.
	void refresh(ScribusDoc* doc);

private:
	void addHeading(const QString& text);
	QGridLayout* addGrid();
	ScrSpinBox* addUnitSpin(QGridLayout* grid, int row, int column, const QString& label);
	QToolButton* addToggle(QGridLayout* grid, int row, int column, const QString& text);
	void addActionButton(QGridLayout* grid, int row, int column, const char* actionName, const QString& text);
	void applyPageSize(double width, double height, int orientation, const QString& sizeName);
	void applyMargins(ScrSpinBox* changed);
	void applyFacingPages(bool facing);

	ScribusMainWindow* m_ScMW {nullptr};
	QPointer<ScribusDoc> m_doc;
	QVBoxLayout* m_layout {nullptr};
	bool m_updating {false};

	QLabel* m_preset {nullptr};
	ScrSpinBox* m_width {nullptr};
	ScrSpinBox* m_height {nullptr};
	QToolButton* m_portrait {nullptr};
	QToolButton* m_landscape {nullptr};
	QLabel* m_pageCount {nullptr};
	QCheckBox* m_facing {nullptr};
	ScrSpinBox* m_top {nullptr};
	ScrSpinBox* m_bottom {nullptr};
	ScrSpinBox* m_left {nullptr};
	ScrSpinBox* m_right {nullptr};
	QToolButton* m_linkMargins {nullptr};
	QSpinBox* m_page {nullptr};
};

#endif
