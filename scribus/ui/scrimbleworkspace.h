/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbleworkspace.h - Scrimble's InDesign-style workspace (ANDROID PORT 2026-12-21)

    One place for the workspace switch, its colours and the phone sizing.

    - Phone sizing (Android, always on): touch-sized menus, buttons, fields,
      drop-downs, checkboxes, tabs and scroll bars for the whole app, dialogs
      included, whether or not the InDesign-style workspace is on.
      Owner, Dec 21, 2026: "Resize everything for phones."
    - InDesign-style workspace (switch in the Window menu, on by default on
      Android, off on desktop): the layout from the approved mockup
      (Dec 21, 2026, "The layouts look great."): blue-grey chrome, orange
      accent, dark canvas, menu bar, control bar, toolbox, panel strip and
      status bar. The switch takes effect on the next start; with it off,
      Scrimble shows Scribus's own layout.
 ***************************************************************************/

#ifndef SCRIMBLEWORKSPACE_H
#define SCRIMBLEWORKSPACE_H

#include <QColor>
#include <QPalette>
#include <QString>

#include "scribusapi.h"

class QBoxLayout;
class QListView;
class QTabWidget;
class QWidget;
class ScribusProxyStyle;

namespace ScrimbleWorkspace
{
	/// True when this run uses the InDesign-style workspace. Read once per run:
	/// the SCRIMBLE_WORKSPACE environment variable (0 or 1) if set, else the
	/// saved switch, else on for Android and off elsewhere.
	SCRIBUS_API bool isEnabled();
	/// The saved switch, used from the next start.
	SCRIBUS_API bool enabledOnNextStart();
	SCRIBUS_API void setEnabledOnNextStart(bool enabled);

	/// True on phones and tablets (Android): touch sizing for the whole app.
	SCRIBUS_API bool isPhone();
	/// Smallest touch target, in logical pixels (about 7 mm on a phone).
	SCRIBUS_API int touchSize();
	/// Height of fields, drop-downs and buttons in logical pixels.
	SCRIBUS_API int fieldHeight();

	/// Colours from the approved mockup.
	SCRIBUS_API QColor chromeColor();      ///< menu bar, panels, status bar  #4f5378
	SCRIBUS_API QColor controlBarColor();  ///< control bar, toolbox          #45475c
	SCRIBUS_API QColor panelStripColor();  ///< right-edge panel strip        #3b3d55
	SCRIBUS_API QColor fieldColor();       ///< text fields, lists            #2e3045
	SCRIBUS_API QColor canvasColor();      ///< pasteboard around the pages   #404040
	SCRIBUS_API QColor accentColor();      ///< selected tool, active panel   #ff7600
	SCRIBUS_API QColor textColor();        ///< text on the chrome            #eceef8
	SCRIBUS_API QColor selectionColor();   ///< selected frame and handles    #29abe2
	SCRIBUS_API QColor marginColor();      ///< page margins                  #d633d6

	/// Palette for the whole app when the workspace is on.
	SCRIBUS_API QPalette palette();

	/// Called once from ScribusCore::initCoreServices(), after Scribus has set its own style
	/// and theme and before the icons and the main window are made.
	/// Phone sizing on Android; colours, Fusion style and dark scheme when the workspace is on.
	SCRIBUS_API void applyAppearance(ScribusProxyStyle* style);

	/// Application style sheet: phone sizing (Android) plus workspace colours (when on).
	SCRIBUS_API QString styleSheet();

	/// True when the screen is taller than it is wide.
	SCRIBUS_API bool isPortrait();
	/// Phones in portrait: a side-by-side window (a list or tree beside the settings) becomes one column.
	/// The row layout turns into a column; side, if given, gets at most maxSidePercent of the screen height.
	SCRIBUS_API void stackForPortrait(QBoxLayout* row, QWidget* side = nullptr, int maxSidePercent = 35);
	/// Phones in portrait: a list of sections down the side becomes a sideways strip along the top.
	SCRIBUS_API void listAsTabStrip(QListView* list);
	/// Phones: a tab bar scrolls sideways instead of squeezing its tabs.
	SCRIBUS_API void tabsForPhone(QTabWidget* tabs);
}

#endif
