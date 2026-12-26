/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblecontrolpanel.h - InDesign-style Control panel (SCRIMBLE 2026-12-24)

    One bar, two rows high, as InDesign's Control panel: it slides sideways
    with a finger when it does not fit, and shows what fits the selection
    (text settings come first when a text frame is selected). It takes the
    place of the two bars of ui/controlbar.* (kept, no longer created).
    Position, size and angle drive the Properties panel's own fields, so
    units, reference point, undo and multiple selections work as they do there.
 ***************************************************************************/

#ifndef SCRIMBLECONTROLPANEL_H
#define SCRIMBLECONTROLPANEL_H

#include <QList>
#include <QPointer>
#include <QToolBar>

#include "scribusapi.h"

class BasePointWidget;
class CharStyleComboBox;
class ColorCombo;
class FontComboH;
class PageItem;
class ParaStyleComboBox;
class QAction;
class QComboBox;
class QDoubleSpinBox;
class QGridLayout;
class QHBoxLayout;
class QScrollArea;
class QToolButton;
class ScribusDoc;
class ScribusMainWindow;

class SCRIBUS_API ScrimbleControlPanel : public QToolBar
{
	Q_OBJECT

public:
	explicit ScrimbleControlPanel(ScribusMainWindow* mw);

	/// Build the controls. Call after the palettes exist.
	void connectToPalettes();
	void setDoc(ScribusDoc* doc);
	void unsetDoc();

	/// SCRIMBLE 2026-12-25 (owner: "It needs collapsible UI elements."): folds the Control panel to a thin bar with
	/// only its double arrow, and back. Saved for the next start. (InDesign itself only shows or hides it, with
	/// Window > Control; that is here too.) 2026-12-26: not used any more; the button hides the Control panel and a
	/// tab at the top of the window brings it back (owner: "This is supposed to be mobile.").
	void setCollapsed(bool collapsed);
	bool isCollapsed() const { return m_collapsed; }

public slots:
	/// Re-reads the selection a moment later, after the Properties panel has read it.
	void scheduleUpdate();
	void updateFromSelection();

private slots:
	void handleUpdateRequest(int updateFlags);

private:
	QWidget* addGroup(QGridLayout** grid);
	QDoubleSpinBox* addMirror(QGridLayout* grid, int row, const QString& label, const QString& tip, QDoubleSpinBox* source);
	QDoubleSpinBox* addSpin(QGridLayout* grid, int row, int column, const QString& label, const QString& tip,
							double min, double max, int decimals, const QString& suffix);
	QToolButton* addButton(QGridLayout* grid, int row, int column, const QString& icon, const QString& text, const QString& tip);
	void addActionButton(QGridLayout* grid, int row, int column, const QString& actionName, const QString& icon,
						 const QString& text, const QString& tip);
	void syncMirrors(bool haveItem);
	void updateText(PageItem* item);
	void applyIndent(int which, double value);
	void applyCorner(double value);
	void applyScaleShear();
	static bool hasCorners(const PageItem* item);
	void setWrap(int mode);
	PageItem* firstItem() const;

	ScribusMainWindow* m_ScMW {nullptr};
	QPointer<ScribusDoc> m_doc;
	QToolButton* m_collapseButton {nullptr}; // SCRIMBLE 2026-12-25
	bool m_collapsed {false};                // SCRIMBLE 2026-12-25
	bool m_updating {false};
	bool m_pending {false};

	QScrollArea* m_scroll {nullptr};
	QWidget* m_content {nullptr};
	QHBoxLayout* m_row {nullptr};

	QList<QWidget*> m_textGroups;    // shown when a text frame is selected
	QList<QWidget*> m_objectGroups;  // always shown, enabled when something is selected
	QWidget* m_fitGroup {nullptr};   // frames with contents

	struct Mirror { QDoubleSpinBox* mirror; QDoubleSpinBox* source; };
	QList<Mirror> m_mirrors;
	QList<QToolButton*> m_actionButtons;

	QToolButton* m_refPointButton {nullptr};
	BasePointWidget* m_refPointWidget {nullptr};
	QToolButton* m_rotateCw {nullptr};
	QToolButton* m_rotateCcw {nullptr};
	ColorCombo* m_fillCombo {nullptr};
	ColorCombo* m_strokeCombo {nullptr};
	QDoubleSpinBox* m_weightSpin {nullptr};
	QComboBox* m_lineCombo {nullptr};
	QDoubleSpinBox* m_opacitySpin {nullptr};
	QToolButton* m_wrapButtons[3] {nullptr, nullptr, nullptr};

	FontComboH* m_fontCombo {nullptr};
	QDoubleSpinBox* m_sizeSpin {nullptr};
	QDoubleSpinBox* m_leadingSpin {nullptr};
	QDoubleSpinBox* m_trackingSpin {nullptr};
	QDoubleSpinBox* m_columnsSpin {nullptr};
	QDoubleSpinBox* m_indentSpins[3] {nullptr, nullptr, nullptr}; // left, first line, right
	QDoubleSpinBox* m_cornerSpin {nullptr};
	QDoubleSpinBox* m_scaleX {nullptr};
	QDoubleSpinBox* m_scaleY {nullptr};
	QDoubleSpinBox* m_shearSpin {nullptr};
	QToolButton* m_alignButtons[4] {nullptr, nullptr, nullptr, nullptr};
	ParaStyleComboBox* m_paraStyleCombo {nullptr};
	CharStyleComboBox* m_charStyleCombo {nullptr};
};

#endif
