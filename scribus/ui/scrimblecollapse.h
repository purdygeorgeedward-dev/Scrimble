/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblecollapse.h - collapsing and hiding panels as in InDesign
    (SCRIMBLE 2026-12-25)

    Owner, Dec 25, 2026: "Scrimble has a very crowded interface." / "It needs
    collapsible UI elements."

    InDesign's behaviour, as Adobe's help and InDesign trainers describe it
    (sources in docs/DEVELOPER_LOG.md, Dec 25 "collapsible panels" entry):
    - Tab hides or shows all panels, the Tools panel and the Control panel
      included, unless the cursor is in text. Shift+Tab hides or shows all
      panels except the Tools panel and the Control panel.
    - Auto-Show Hidden Panels (Interface preferences, on by default): hidden
      panels come back for a moment at the side of the window. Here the
      sides show a thin grey strip to tap, since a finger cannot hover.
    - Auto-Collapse Icon Panels (Interface preferences): an expanded panel
      icon collapses when you click away from it (here: tap the page).
    - Window > Tools and Window > Control show or hide those two.
    The double arrows (Tools panel: single or double column; panel dock:
    Expand Panels / Collapse to Icons) are in scrimbletoolbox.cpp and
    scrimblepanelstrip.cpp; double-tapping a panel tab minimizes the panel
    group (scrimblepanelstrip.cpp).
 ***************************************************************************/

#ifndef SCRIMBLECOLLAPSE_H
#define SCRIMBLECOLLAPSE_H

#include <QIcon>
#include <QList>
#include <QObject>
#include <QPointer>

#include "scribusapi.h"

class QToolBar;
class QWidget;
class ScribusMainWindow;

namespace ScrimbleCollapse
{
	/// InDesign's double arrow (two chevrons) pointing left, right, up or down.
	SCRIBUS_API QIcon doubleArrowIcon(Qt::ArrowType direction);

	/// Interface preferences > Panels. Saved in prefs context "scrimble".
	SCRIBUS_API bool autoCollapseIconPanels();          ///< off unless set
	SCRIBUS_API void setAutoCollapseIconPanels(bool on);
	SCRIBUS_API bool autoShowHiddenPanels();            ///< on unless set, as in InDesign
	SCRIBUS_API void setAutoShowHiddenPanels(bool on);
}

class ScrimbleEdgeStrip;

/// Tab / Shift+Tab hiding, the side strips that bring hidden panels back, and Auto-Collapse Icon Panels.
class SCRIBUS_API ScrimblePanelVisibility : public QObject
{
	Q_OBJECT

public:
	explicit ScrimblePanelVisibility(ScribusMainWindow* mw);

	/// Tab: hide (or show again) every panel, the Tools panel and the Control panel too.
	void toggleAllPanels();
	/// Shift+Tab: hide (or show again) every panel but the Tools panel and the Control panel.
	void togglePanelsExceptToolsAndControl();
	bool panelsHidden() const { return m_hidden; }
	/// Brings back what Tab or Shift+Tab hid (Essentials > Reset Essentials).
	void showIfHidden() { if (m_hidden) showPanels(); }
	/// Interface preferences changed: the side strips follow Auto-Show Hidden Panels.
	void preferencesChanged() { updateStrips(); }

protected:
	bool eventFilter(QObject* watched, QEvent* event) override;

private:
	enum class Side { Left, Right, Top };
	void hidePanels(bool toolsAndControlToo);
	void showPanels();
	void showSideForAMoment(Side side);
	void hideSidesShownForAMoment();
	void placeStrips();
	void updateStrips();
	bool tabIsForText() const;
	bool isOnThePage(QObject* watched) const;

	ScribusMainWindow* m_ScMW {nullptr};
	bool m_hidden {false};
	bool m_toolsAndControlHidden {false};
	// What was visible before Tab, so that the second Tab brings back just that.
	bool m_hadToolbox {false};
	bool m_hadControl {false};
	bool m_hadStrip {false};
	// Shown for a moment from a side strip; hidden again by a tap on the page.
	QList<QPointer<QWidget>> m_shownForAMoment;
	bool m_panelsShownForAMoment {false};
	ScrimbleEdgeStrip* m_left {nullptr};
	ScrimbleEdgeStrip* m_right {nullptr};
	ScrimbleEdgeStrip* m_top {nullptr};
};

#endif
