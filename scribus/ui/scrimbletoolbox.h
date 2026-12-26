/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbletoolbox.h - InDesign-style toolbox (ANDROID PORT 2026-12-21)

    2026-12-23 (owner: "Make the toolbox a configurable scrolling design with
    column counts and sizes set by the user."): as in Krimble, 1 to 4 columns
    and a choice of icon sizes, both saved. The settings button at the bottom,
    or press and hold on a tool without others behind it, opens the menu. The
    tools slide with a finger when they don't all fit. Icons are Scrimble's
    InDesign-style drawings (scrimbletoolicons.cpp).

    The Scrimble workspace's toolbox on the left edge, from the approved
    mockup (Dec 21, 2026): two columns of tools in InDesign's order, a small
    arrow on tools that have more tools behind them (press and hold to
    pick one, which then takes the button's place, as in InDesign), undo,
    and a fill/stroke swatch that shows the selection's colours and opens
    the Properties panel. Every button drives Scribus's own tool actions
    (the same ones as the Tools tool bar), so modes, shortcuts and plugins
    work as before. Touch sized on phones.
 ***************************************************************************/

#ifndef SCRIMBLETOOLBOX_H
#define SCRIMBLETOOLBOX_H

#include <QList>
#include <QPair>
#include <QPointer>
#include <QToolBar>
#include <QToolButton>
#include <QWidget>

#include "scribusapi.h"

class QAction;
class QGridLayout;
class QMenu;
class QScrollArea;
class ScrimbleExtraTools; // SCRIMBLE 2026-12-24
class ScrimbleToolboxTouch;
class ScribusDoc;
class ScribusMainWindow;

/// One toolbox slot: shows one tool of its group; press and hold for the others.
class SCRIBUS_API ScrimbleToolButton : public QToolButton
{
	Q_OBJECT

public:
	/// tools: action name (for the icon) and the action itself.
	ScrimbleToolButton(const QList<QPair<QString, QAction*>>& tools, QWidget* parent);
	QAction* currentTool() const { return m_current; }
	bool hasFlyout() const { return m_flyout != nullptr; }
	void showFlyout();
	/// SCRIMBLE 2026-12-24: re-reads the current tool's state (for actions changed with their signals blocked).
	void refresh() { syncFromCurrent(); }

protected:
	void paintEvent(QPaintEvent* event) override;

private slots:
	void handleClicked();
	void syncFromCurrent();
	void syncFlyout();

private:
	void setCurrentTool(QAction* tool);

	QList<QAction*> m_tools;
	QStringList m_names;     // action names, in the order of m_tools
	QList<QAction*> m_rows;  // the flyout's rows, with the toolbox icons
	QAction* m_current {nullptr};
	QMenu* m_flyout {nullptr};
};

/// Fill and stroke of the selection, or of new shapes when nothing is selected. As in InDesign, one of the two is
/// in front (the fill, to begin with): tapping the one behind brings it forward; tapping the front one asks to edit it.
class SCRIBUS_API ScrimbleFillStrokeSwatch : public QWidget
{
	Q_OBJECT

public:
	explicit ScrimbleFillStrokeSwatch(QWidget* parent);
	void setColors(const QColor& fill, bool hasFill, const QColor& stroke, bool hasStroke);
	QSize sizeHint() const override;
	/// SCRIMBLE 2026-12-24: true when the stroke square is in front.
	bool strokeActive() const { return m_strokeActive; }

signals:
	void clicked();
	void activeChanged(); // SCRIMBLE 2026-12-24

protected:
	void paintEvent(QPaintEvent* event) override;
	void mousePressEvent(QMouseEvent* event) override;
	void mouseReleaseEvent(QMouseEvent* event) override;

private:
	QColor m_fill {Qt::white};
	QColor m_stroke {Qt::black};
	bool m_hasFill {true};
	bool m_hasStroke {true};
	bool m_strokeActive {false}; // SCRIMBLE 2026-12-24
};

class SCRIBUS_API ScrimbleToolbox : public QToolBar
{
	Q_OBJECT

public:
	explicit ScrimbleToolbox(ScribusMainWindow* mw);

	void setDoc(ScribusDoc* doc);
	void unsetDoc();

	/// Phones: press and hold at a place in the toolbox (a tool's others, or the settings menu).
	void showOptions(const QPoint& globalPos);

public slots:
	void updateSwatch();
	void languageChange();

protected:
	void changeEvent(QEvent* e) override;

private:
	// ScrimbleToolButton* addTool(const QStringList& actionNames, int row, int column);   (fixed two columns, until 2026-12-23)
	ScrimbleToolButton* addTool(const QStringList& actionNames);
	void applyLayout();
	void loadSettings();
	void saveSettings() const;
	void updateUndoButton();
	// SCRIMBLE 2026-12-24: InDesign's buttons round the fill and stroke squares.
	QToolButton* addCommandButton(const QString& iconName);
	/// Gives the selection (or new shapes) a fill and/or stroke colour; a null pointer leaves that one alone.
	void applyColors(const QString* fill, const QString* stroke);
	void defaultColors();
	void swapColors();
	void applyToActive(bool none);

	ScribusMainWindow* m_ScMW {nullptr};
	QPointer<ScribusDoc> m_doc;
	ScrimbleExtraTools* m_extraTools {nullptr}; // SCRIMBLE 2026-12-24
	QWidget* m_box {nullptr};
	QGridLayout* m_grid {nullptr};
	QScrollArea* m_scroll {nullptr};
	ScrimbleToolboxTouch* m_touch {nullptr};
	QList<QToolButton*> m_buttons;   // tools and undo, in order
	QToolButton* m_optionsButton {nullptr};
	QToolButton* m_gripButton {nullptr}; // SCRIMBLE 2026-12-24: Krimble's three-line handle
	/// SCRIMBLE 2026-12-25: InDesign's double arrow on top of the Tools panel: single column / double column.
	QToolButton* m_columnsButton {nullptr};
	QToolButton* m_hideButton {nullptr}; ///< SCRIMBLE 2026-12-26: hides the Tools panel (finger-sized)
	void updateColumnsButton();
	int m_columns {1}; // SCRIMBLE 2026-12-24: one column, as InDesign's toolbox is by default (was 2)
	int m_iconSize {22};
	QToolButton* m_undoButton {nullptr};
	ScrimbleFillStrokeSwatch* m_swatch {nullptr};
	// SCRIMBLE 2026-12-24
	QToolButton* m_defaultButton {nullptr};
	QToolButton* m_swapButton {nullptr};
	QToolButton* m_colorButton {nullptr};
	QToolButton* m_noneButton {nullptr};
	ScrimbleToolButton* m_screenButton {nullptr};
	QString m_lastColor;  // last colour seen on a fill or stroke, for "apply colour"
};

#endif
