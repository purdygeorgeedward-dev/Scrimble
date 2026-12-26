/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblepanelstrip.h - InDesign-style panel strip (ANDROID PORT 2026-12-21)

    The Scrimble workspace's column of panel icons on the right edge, from the
    approved mockup (Dec 21, 2026): Pages, Layers, Links, Stroke, Swatches,
    Paragraph Styles, Character (text) properties, Properties, Table of
    Contents and Preflight. A panel icon opens that panel and closes the one
    that was open, so one panel shows at a time: beside the page when the
    window is wide (landscape), as a sheet along the bottom when it is narrow
    (portrait). Icons for Scribus's dialogs (Links, Swatches, Paragraph
    Styles, TOC) and the Preflight window run their usual commands.
 ***************************************************************************/

#ifndef SCRIMBLEPANELSTRIP_H
#define SCRIMBLEPANELSTRIP_H

#include <QList>
#include <QPointer>
#include <QToolBar>

#include "scribusapi.h"

class QAction;
class QToolButton;
class ScribusMainWindow;
class DockManager;

namespace ads
{
	class CDockWidget;
	class CDockAreaWidget;
}

class SCRIBUS_API ScrimblePanelStrip : public QToolBar
{
	Q_OBJECT

public:
	explicit ScrimblePanelStrip(ScribusMainWindow* mw);

	/// Call after the panels exist (ScribusMainWindow::initPalettes()).
	void setupPanels(DockManager* dockManager);

public slots:
	void languageChange();

protected:
	bool eventFilter(QObject* watched, QEvent* event) override;
	void changeEvent(QEvent* e) override;

private:
	struct PanelEntry
	{
		QToolButton* button {nullptr};
		QPointer<ads::CDockWidget> dock;   ///< a Scribus panel, or
		QPointer<QAction> action;          ///< a Scribus command (dialog or window)
		QString tipSource;                 ///< untranslated tool tip
		bool named {false};                ///< SCRIMBLE 2026-12-24: shows its name under the icon
	};

	QToolButton* addButton(const QIcon& icon);
	/// SCRIMBLE 2026-12-24: closes every panel the strip opened (Essentials > Reset Essentials).
	public:
	void closeAll() { closePanels(nullptr); }
	/// SCRIMBLE 2026-12-24: opens a panel that has no icon of its own (Scribus's Layers window, from our Layers panel)
	/// where the strip's panels go.
	void showPanel(ads::CDockWidget* dock);
	/// ... and one of the strip's own panels, by its name (Edit > Find/Change).
	void showPanel(const QString& objectName);
	/// SCRIMBLE 2026-12-24 (list item 57): the name of the strip's panel that is open, or nothing.
	QString openPanelName() const;
	/// SCRIMBLE 2026-12-25 (owner: "It needs collapsible UI elements."), as InDesign's panel dock:
	/// the double arrow on top of the strip, "Expand Panels" (every panel of the strip open as tabs of one
	/// panel group) and "Collapse to Icons" (every panel closed, back to its icon).
	void expandPanels();
	void collapseToIcons();
	bool isExpanded() const { return m_expanded; }
	/// A panel is open from its icon, the strip not expanded (Auto-Collapse Icon Panels closes it).
	bool hasPanelOpenFromIcon() const;
	/// Tab / Shift+Tab (ScrimblePanelVisibility): close every open panel, the strip's and Scribus's, and remember
	/// which; showAfterTab() opens those again.
	void hideForTab();
	void showAfterTab();
	private:
	void addPanel(ads::CDockWidget* dock, const QIcon& icon, const char* tip, bool named = false); // named: 2026-12-24
	void addCommand(QAction* action, const QIcon& icon, const char* tip);
	void openPanel(ads::CDockWidget* dock);
	void closePanels(ads::CDockWidget* except = nullptr);
	void placePanel(ads::CDockWidget* dock);
	bool wantBottomSheet() const;
	// SCRIMBLE 2026-12-25
	void updateExpandButton();
	void addCollapseButtonToArea();
	void watchTab(ads::CDockWidget* dock);
	/// Double tap on a panel tab or the panel group's title bar: InDesign minimizes the panel group to its tabs.
	/// The sheet along the bottom shrinks to its tab row (again: back to its size); beside the page the panel
	/// goes back to its icon.
	void toggleMinimized();
	void setMinimized(bool minimized);

	ScribusMainWindow* m_ScMW {nullptr};
	DockManager* m_dockManager {nullptr};
	QList<PanelEntry> m_entries;
	QPointer<ads::CDockAreaWidget> m_panelArea;
	QPointer<ads::CDockWidget> m_extraDock; ///< SCRIMBLE 2026-12-24: shown by showPanel()
	bool m_panelAreaAtBottom {false};
	bool m_switching {false};
	// SCRIMBLE 2026-12-25
	QToolButton* m_expandButton {nullptr};
	QToolButton* m_hideButton {nullptr}; // SCRIMBLE 2026-12-26: hides the strip and its open panels (finger-sized)
	void updateMinimizeButton();         // SCRIMBLE 2026-12-26
	bool m_expanded {false};
	bool m_minimized {false};
	QList<QPointer<ads::CDockWidget>> m_hiddenByTab;
	bool m_expandedBeforeTab {false};
	QPointer<QObject> m_lastTapTarget;
	qint64 m_lastTapTime {0};
	qint64 m_lastMinimizeTime {0};
};

#endif
