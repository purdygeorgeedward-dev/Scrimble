/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbleworkspace.cpp - Scrimble's InDesign-style workspace (ANDROID PORT 2026-12-21)
 ***************************************************************************/

#include "scrimbleworkspace.h"

#include <QAbstractScrollArea>
#include <QAbstractSpinBox>
#include <QDialog>
#include <QFormLayout>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QScroller>
#include <QTextEdit>
#include <QApplication>
#include <QEvent>
#include <QBoxLayout>
#include <QGuiApplication>
#include <QListView>
#include <QScreen>
#include <QStyleHints>
#include <QTabBar>
#include <QTabWidget>
#include <QtGlobal>

#include "actionmanager.h" // SCRIMBLE 2026-12-24: InDesign's keys
#include "prefscontext.h"
#include "prefsfile.h"
#include "manager/pagepreset_manager.h"
#include "prefsmanager.h"
#include "prefsstructs.h"
#include "units.h"
#include "ui/factories/scribusproxystyle.h"

namespace
{
	const char* const prefsContextName = "scrimble";
	const char* const prefsKeyWorkspace = "indesignWorkspace";
	// Raised when the phone defaults change, so they are put over an older build's saved values once more.
	const char* const prefsKeyPhoneDefaults = "phoneDefaultsVersion";
	// const int phoneDefaultsVersion = 1;
	const int phoneDefaultsVersion = 2; // 2 (2026-12-24): the theme only

	// US English, light theme, inches, US Letter (2026-12-22).
	void setPhoneDocumentDefaults(ApplicationPrefs& prefs)
	{
		prefs.uiPrefs.userPreferredLocale = "en_US";
		prefs.uiPrefs.style = "Fusion";
		// prefs.uiPrefs.stylePalette = "light";   (until 2026-12-24)
		prefs.uiPrefs.stylePalette = "dark"; // SCRIMBLE 2026-12-24: "Change theme to match Adobe."
		prefs.docSetupPrefs.language = "en_US";
		prefs.docSetupPrefs.docUnitIndex = SC_INCHES;
		// US Letter, the size Scribus uses for English (LocaleManager, "en").
		prefs.docSetupPrefs.pageSize = PagePresetManager::defaultSizesList().at(4);
		PageSizeInfo psi = PagePresetManager::instance().pageInfoByName(prefs.docSetupPrefs.pageSize);
		if (psi.width > 0 && psi.height > 0)
		{
			prefs.docSetupPrefs.pageWidth = psi.width;
			prefs.docSetupPrefs.pageHeight = psi.height;
		}
		else
		{
			prefs.docSetupPrefs.pageWidth = 612.0;  // 8.5 in, in points
			prefs.docSetupPrefs.pageHeight = 792.0; // 11 in
		}
		prefs.docSetupPrefs.pageOrientation = 0;
		prefs.docSetupPrefs.margins = PrefsManager::defaultPageMarginsForUnit(SC_INCHES);
		prefs.docSetupPrefs.marginPreset = 0;
	}

	void setNoSetupScreens(ApplicationPrefs& prefs)
	{
		prefs.uiPrefs.showFirstStartWizard = false;
		prefs.uiPrefs.showStartupDialog = false;
	}

	bool defaultEnabled()
	{
#if defined(Q_OS_ANDROID)
		return true;
#else
		return false;
#endif
	}

	// 2026-12-22, phones (owner: "Assume onscreen virtual keyboard and touchscreen." and "Redesign everything for
	// phone sized touchscreen targets."). One filter on the application, acting on each widget when Qt polishes it
	// (the first time it is shown):
	// - number fields bring up the on-screen keyboard's number layout;
	// - lists, trees, tables and scroll areas scroll with a finger drag (flick), as phone apps do; the page canvas
	//   (ScribusView, which has its own touch handling) and text editors (a drag there selects text) are left alone;
	// - tab bars scroll sideways instead of squeezing their tabs;
	// - label/field forms put the field under its label when the row is too wide for the phone;
	// - dialogs (other than small message boxes) open full screen, like a phone app's screens.
	class PhoneWidgetFilter : public QObject
	{
	public:
		explicit PhoneWidgetFilter(QObject* parent) : QObject(parent) {}
	protected:
		bool eventFilter(QObject* watched, QEvent* event) override
		{
			if (event->type() == QEvent::Polish && watched->isWidgetType())
			{
				QWidget* w = static_cast<QWidget*>(watched);
				if (auto* spin = qobject_cast<QAbstractSpinBox*>(w))
					spin->setInputMethodHints(spin->inputMethodHints() | Qt::ImhFormattedNumbersOnly | Qt::ImhNoPredictiveText);
				if (auto* area = qobject_cast<QAbstractScrollArea*>(w))
				{
					const bool isCanvas = w->inherits("ScribusView");
					const bool isTextEditor = qobject_cast<QTextEdit*>(w) || qobject_cast<QPlainTextEdit*>(w);
					// 2026-12-23: the toolbox slides by its own touch handling (ScrimbleToolboxTouch).
					const bool isToolbox = (w->objectName() == QLatin1String("ScrimbleToolboxScroll"));
					if (!isCanvas && !isTextEditor && !isToolbox && area->viewport() != nullptr)
						QScroller::grabGesture(area->viewport(), QScroller::TouchGesture);
				}
				if (auto* tabs = qobject_cast<QTabWidget*>(w))
					ScrimbleWorkspace::tabsForPhone(tabs);
				if (auto* form = qobject_cast<QFormLayout*>(w->layout()))
					form->setRowWrapPolicy(QFormLayout::WrapLongRows);
			}
			else if (event->type() == QEvent::Show && watched->isWidgetType())
			{
				QWidget* w = static_cast<QWidget*>(watched);
				if (w->isWindow() && qobject_cast<QDialog*>(w) && !qobject_cast<QMessageBox*>(w)
					&& !w->property("scrimbleSmallDialog").toBool())
				{
					const QScreen* screen = w->screen();
					if (screen != nullptr)
					{
						const QRect avail = screen->availableGeometry();
						// Smaller dialogs (a name, a number) stay their own size; bigger ones take the whole screen.
						const QSize hint = w->sizeHint();
						if (hint.width() > avail.width() * 6 / 10 || hint.height() > avail.height() * 6 / 10)
							w->setGeometry(avail);
					}
				}
			}
			return QObject::eventFilter(watched, event);
		}
	};

	QString cssColor(const QColor& c)
	{
		return c.name(QColor::HexRgb);
	}
}

namespace ScrimbleWorkspace
{

bool enabledOnNextStart()
{
	PrefsFile* prefsFile = PrefsManager::instance().prefsFile;
	if (prefsFile == nullptr)
		return defaultEnabled();
	PrefsContext* context = prefsFile->getContext(prefsContextName);
	if (context == nullptr)
		return defaultEnabled();
	return context->getBool(prefsKeyWorkspace, defaultEnabled());
}

void setEnabledOnNextStart(bool enabled)
{
	PrefsFile* prefsFile = PrefsManager::instance().prefsFile;
	if (prefsFile == nullptr)
		return;
	PrefsContext* context = prefsFile->getContext(prefsContextName);
	if (context != nullptr)
		context->set(prefsKeyWorkspace, enabled);
}

bool isEnabled()
{
	// Read once, so the whole run uses one layout even if the switch changes.
	static int state = -1;
	// 2026-12-22: on phones it is the only layout (owner: "Make the entire UI work like Adobe InDesign in
	// miniature (phone screen)"); the saved switch and SCRIMBLE_WORKSPACE apply to desktop only.
	if (state < 0 && isPhone())
		state = 1;
	if (state < 0)
	{
		const QByteArray env = qgetenv("SCRIMBLE_WORKSPACE");
		if (env == "0" || env == "1")
			state = (env == "1") ? 1 : 0;
		else
			state = enabledOnNextStart() ? 1 : 0;
	}
	return state == 1;
}

bool isPhone()
{
#if defined(Q_OS_ANDROID)
	return true;
#else
	// For checking the phone sizing on a desktop: SCRIMBLE_PHONE=1
	static const bool forced = (qgetenv("SCRIMBLE_PHONE") == "1");
	return forced;
#endif
}

int touchSize()
{
	return isPhone() ? 34 : 28; // phones: 40 until 2026-12-23 ("Reduce all gadgets and icons to smaller sizes")
}

int fieldHeight()
{
	return isPhone() ? 30 : 24; // phones: 36 until 2026-12-23
}

// 2026-12-22: light theme (owner: "Assume American English, light theme, inches, etc.").
// The approved mockup's dark colours are kept here, commented out.
// QColor chromeColor()     { return QColor(0x4f, 0x53, 0x78); }
// QColor controlBarColor() { return QColor(0x45, 0x47, 0x5c); }
// QColor panelStripColor() { return QColor(0x3b, 0x3d, 0x55); }
// QColor fieldColor()      { return QColor(0x2e, 0x30, 0x45); }
// QColor canvasColor()     { return QColor(0x40, 0x40, 0x40); }
// QColor textColor()       { return QColor(0xec, 0xee, 0xf8); }
void applyPhoneDefaults(ApplicationPrefs& prefs)
{
	if (!isPhone())
		return;
	setPhoneDocumentDefaults(prefs);
	setNoSetupScreens(prefs);
}

// SCRIMBLE 2026-12-24 (InDesign list item 49): a copy installed before InDesign's keys has Scribus's keys saved in its
// preferences. Once, each saved key that is still Scribus's own gives way to InDesign's.
void applyInDesignKeys(ApplicationPrefs& prefs)
{
	if (!isEnabled())
		return;
	PrefsFile* prefsFile = PrefsManager::instance().prefsFile;
	PrefsContext* context = (prefsFile != nullptr) ? prefsFile->getContext(prefsContextName) : nullptr;
	// if (context == nullptr || context->getInt("inDesignKeys", 0) >= 1)   (2026-12-24: second round, list items 58-60)
	const int done = (context != nullptr) ? context->getInt("inDesignKeys", 0) : 0;
	if (context == nullptr || done >= 2)
		return;
	// A was Edit Contents' InDesign key until Direct Selection came: it moves to the new command.
	if (done == 1)
	{
		Keys& edit = prefs.keyShortcutPrefs.KeyActions["toolsEditContents"];
		if (edit.keySequence == QKeySequence("A"))
		{
			edit.actionName = "toolsEditContents";
			edit.keySequence = QKeySequence();
		}
	}
	const QStringList second { "scrimbleDirectSelect", "scrimbleScaleTool", "scrimbleShearTool", "scrimbleGapTool" };
	for (const ActionManager::ScrimbleKey& key : ActionManager::scrimbleKeys())
	{
		// The first round was done once already: a key changed back since then stays.
		if (done == 1 && !second.contains(key.action))
			continue;
		Keys& saved = prefs.keyShortcutPrefs.KeyActions[key.action];
		if (saved.actionName.isEmpty() || saved.keySequence == key.scribus)
		{
			saved.actionName = key.action;
			saved.keySequence = key.inDesign;
		}
	}
	context->set("inDesignKeys", 2);
}

void applyPhoneStartupPrefs(ApplicationPrefs& prefs)
{
	if (!isPhone())
		return;
	setNoSetupScreens(prefs);
	PrefsFile* prefsFile = PrefsManager::instance().prefsFile;
	PrefsContext* context = (prefsFile != nullptr) ? prefsFile->getContext(prefsContextName) : nullptr;
	if (context == nullptr)
		return;
	const int applied = context->getInt(prefsKeyPhoneDefaults, 0);
	if (applied >= phoneDefaultsVersion)
		return;
	if (applied == 1)
	{
		// SCRIMBLE 2026-12-24: an installed copy keeps its other settings; only the theme changes.
		prefs.uiPrefs.stylePalette = "dark";
		context->set(prefsKeyPhoneDefaults, phoneDefaultsVersion);
		return;
	}
	// First start of this build's defaults: values saved by an older build (or chosen in the
	// first start wizard of runs 7 and 8) give way to US English, light theme, inches, US Letter.
	setPhoneDocumentDefaults(prefs);
	context->set(prefsKeyPhoneDefaults, phoneDefaultsVersion);
}

// Until 2026-12-24 (the light theme of 2026-12-22):
// QColor chromeColor()     { return QColor(0xf0, 0xf0, 0xf0); }
// QColor controlBarColor() { return QColor(0xe4, 0xe4, 0xe4); }
// QColor panelStripColor() { return QColor(0xd6, 0xd6, 0xd6); }
// QColor fieldColor()      { return QColor(0xff, 0xff, 0xff); }
// QColor canvasColor()     { return QColor(0xc8, 0xc8, 0xc8); }
// QColor accentColor()     { return QColor(0xff, 0x76, 0x00); }
// QColor textColor()       { return QColor(0x1e, 0x1e, 0x1e); }
// QColor selectionColor()  { return QColor(0x29, 0xab, 0xe2); }
// QColor marginColor()     { return QColor(0xd6, 0x33, 0xd6); }
// SCRIMBLE 2026-12-24 (owner: "Change theme to match Adobe."): InDesign's gray theme, the colours sampled from
// Adobe's picture of the default screen (help page "Create and manage workspaces").
QColor chromeColor()     { return QColor(0x53, 0x53, 0x53); }
QColor controlBarColor() { return QColor(0x53, 0x53, 0x53); }
QColor panelStripColor() { return QColor(0x4a, 0x4a, 0x4a); }
QColor fieldColor()      { return QColor(0x45, 0x45, 0x45); }
QColor canvasColor()     { return QColor(0x53, 0x53, 0x53); } // pasteboard matched to the theme
QColor accentColor()     { return QColor(0x14, 0x73, 0xe6); } // Adobe blue
QColor textColor()       { return QColor(0xe6, 0xe6, 0xe6); }
QColor selectionColor()  { return QColor(0x29, 0xab, 0xe2); }
QColor marginColor()     { return QColor(0xd6, 0x33, 0xd6); }

QPalette palette()
{
	const QColor text = textColor();
	// const QColor disabledText(0x85, 0x88, 0xa6); // dark theme (until 2026-12-22)
	const QColor disabledText(0x8c, 0x8c, 0x8c); // light theme: 0x9a9a9a

	QPalette p;
	p.setColor(QPalette::Window, chromeColor());
	p.setColor(QPalette::WindowText, text);
	p.setColor(QPalette::Base, fieldColor());
	p.setColor(QPalette::AlternateBase, QColor(0x4a, 0x4a, 0x4a));
	p.setColor(QPalette::Button, controlBarColor());
	p.setColor(QPalette::ButtonText, text);
	p.setColor(QPalette::Text, text);
	p.setColor(QPalette::BrightText, Qt::white);
	// Dark theme shades (until 2026-12-22): Light #6c709a, Midlight #5d6189, Mid = panel strip, Dark #2a2c3e, Shadow #15161f,
	// LinkVisited #d9661a, ToolTipBase #2a2c3e, PlaceholderText #9a9db8, disabled Highlight #6b6e8c.
	p.setColor(QPalette::Light, QColor(0x74, 0x74, 0x74));
	p.setColor(QPalette::Midlight, QColor(0x60, 0x60, 0x60));
	p.setColor(QPalette::Mid, QColor(0x6a, 0x6a, 0x6a));
	p.setColor(QPalette::Dark, QColor(0x3a, 0x3a, 0x3a));
	p.setColor(QPalette::Shadow, QColor(0x1f, 0x1f, 0x1f));
	p.setColor(QPalette::Highlight, accentColor());
	p.setColor(QPalette::HighlightedText, Qt::white);
	p.setColor(QPalette::Link, QColor(0x6c, 0xb0, 0xff));
	p.setColor(QPalette::LinkVisited, QColor(0xb0, 0x9c, 0xff));
	p.setColor(QPalette::ToolTipBase, QColor(0x2e, 0x2e, 0x2e));
	p.setColor(QPalette::ToolTipText, text);
	p.setColor(QPalette::PlaceholderText, QColor(0x9a, 0x9a, 0x9a));
#if (QT_VERSION >= QT_VERSION_CHECK(6, 6, 0))
	p.setColor(QPalette::Accent, accentColor());
#endif
	p.setColor(QPalette::Disabled, QPalette::Text, disabledText);
	p.setColor(QPalette::Disabled, QPalette::WindowText, disabledText);
	p.setColor(QPalette::Disabled, QPalette::ButtonText, disabledText);
	p.setColor(QPalette::Disabled, QPalette::Highlight, QColor(0x6a, 0x6a, 0x6a));
	p.setColor(QPalette::Disabled, QPalette::Base, chromeColor());
	return p;
}

QString styleSheet()
{
	QString css;
	const QString touch = QString::number(touchSize());
	const QString field = QString::number(fieldHeight());

	if (isPhone())
	{
		// Phone sizing for every window, dialog, panel, menu and tool bar.
		// Sizes are logical pixels; Qt scales them by the screen density.
		// Scroll bars, check boxes, radio buttons, icons and sliders are sized in
		// ScribusProxyStyle::pixelMetric() so their native drawing is kept.
		css += QString(
			"QMenuBar::item { padding: 6px 8px; background: transparent; }\n"
			"QMenuBar::item:selected, QMenuBar::item:pressed { background: palette(highlight); color: palette(highlighted-text); }\n"
			"QMenu { background: palette(window); border: 1px solid palette(dark); }\n"
			"QMenu::item { padding: 7px 24px 7px 24px; }\n"
			"QMenu::item:selected { background: palette(highlight); color: palette(highlighted-text); }\n"
			"QMenu::item:disabled { color: palette(mid); }\n"
			"QMenu::separator { height: 1px; background: palette(mid); margin: 4px 8px; }\n"
			"QToolButton { min-width: %1px; min-height: %1px; }\n"
			"QPushButton { min-height: %2px; min-width: 56px; }\n"
			"QComboBox, QFontComboBox, QSpinBox, QDoubleSpinBox, QLineEdit, QDateEdit, QTimeEdit, QDateTimeEdit { min-height: %2px; }\n"
			"QComboBox QAbstractItemView { min-width: 140px; }\n"
			// 2026-12-22: list, tree and drop-down rows a finger can hit
			"QAbstractItemView::item { min-height: %1px; }\n"
			"QComboBox QAbstractItemView::item { min-height: %1px; }\n"
			"QHeaderView::section { min-height: 22px; padding: 3px 6px; }\n"
			"QSlider { min-height: %1px; }\n"
			"QCheckBox, QRadioButton { min-height: 28px; spacing: 8px; }\n"
			"QTabBar::tab { min-height: 30px; min-width: 40px; padding: 0px 10px; border: none; background: palette(button); color: palette(button-text); }\n"
			"QTabBar::tab:selected { background: palette(window); border-bottom: 3px solid palette(highlight); }\n"
			"QToolTip { padding: 6px; }\n"
		).arg(touch, field);
	}

	if (isEnabled())
	{
		// Colours of the approved mockup on the main window's bars.
		css += QString(
			"QMenuBar { background: %1; color: %2; }\n"
			"QToolBar { background: %3; border: none; spacing: 4px; padding: 2px; }\n"
			"QToolBar QToolButton { background: transparent; border: none; border-radius: 6px; }\n"
			"QToolBar QToolButton:hover { background: %4; }\n"
			// "QToolBar QToolButton:checked, QToolBar QToolButton:pressed { background: %5; }\n"   (light theme)
			"QToolBar QToolButton:checked, QToolBar QToolButton:pressed { background: #323232; }\n"
			// SCRIMBLE 2026-12-24: InDesign's darker application bar.
			"QToolBar#ScrimbleAppBar { background: %4; }\n"
			"QStatusBar { background: %1; color: %2; }\n"
			"QStatusBar::item { border: none; }\n"
			// "QMdiArea QTabBar::tab { background: %3; }\n"
			// "QMdiArea QTabBar::tab:selected { background: %1; border-bottom: 3px solid %6; }\n"   (light theme)
			"QMdiArea QTabBar { background: #424242; }\n"
			"QMdiArea QTabBar::tab { background: #424242; color: #b4b4b4; }\n"
			"QMdiArea QTabBar::tab:selected { background: %1; color: %2; border: none; }\n"
		).arg(cssColor(chromeColor()), cssColor(textColor()), cssColor(controlBarColor()),
			  cssColor(panelStripColor()), cssColor(fieldColor()), cssColor(accentColor()));
	}
	return css;
}

void applyAppearance(ScribusProxyStyle* style)
{
	PrefsManager& prefsManager = PrefsManager::instance();
	if (isPhone())
	{
		// Scribus draws its panels in a smaller font than the rest of the app (10 pt by default);
		// on a phone that is too small to read, so panels use the app's font size.
		auto& uiPrefs = prefsManager.appPrefs.uiPrefs;
		if (uiPrefs.paletteFontSize < uiPrefs.applicationFontSize)
			uiPrefs.paletteFontSize = uiPrefs.applicationFontSize;
		// Frames and handles are picked within 12 px of a finger (Scribus default 4 px); new documents copy this.
		if (prefsManager.appPrefs.guidesPrefs.grabRadius < 16) // 16 since 2026-12-23: the interface is scaled to 75 %
			prefsManager.appPrefs.guidesPrefs.grabRadius = 16;
	}

	if (isEnabled())
	{
		// Fusion draws the same on every system and takes the mockup's palette fully.
		if (style != nullptr)
			style->setBaseStyleName("Fusion");
#if (QT_VERSION >= QT_VERSION_CHECK(6, 8, 0))
		// Light scheme from 2026-12-22 to 2026-12-24; dark since the owner asked for Adobe's theme, so Scribus
		// picks its light-on-dark icons.
		// QApplication::styleHints()->setColorScheme(Qt::ColorScheme::Light);
		QApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);
#endif
		qApp->setPalette(palette());
		prefsManager.appPrefs.displayPrefs.scratchColor = canvasColor();
	}

	if (isPhone())
	{
		static bool hintsInstalled = false;
		if (!hintsInstalled)
		{
			qApp->installEventFilter(new PhoneWidgetFilter(qApp));
			hintsInstalled = true;
		}
	}

	const QString css = styleSheet();
	if (!css.isEmpty())
		qApp->setStyleSheet(css);
}

bool isPortrait()
{
	const QScreen* screen = QGuiApplication::primaryScreen();
	if (screen == nullptr)
		return false;
	const QRect avail = screen->availableGeometry();
	return avail.height() > avail.width();
}

void stackForPortrait(QBoxLayout* row, QWidget* side, int maxSidePercent)
{
	if (row == nullptr || !isPhone() || !isPortrait())
		return;
	row->setDirection(QBoxLayout::TopToBottom);
	if (side != nullptr)
	{
		side->setMinimumWidth(0);
		const QScreen* screen = QGuiApplication::primaryScreen();
		if (screen != nullptr)
			side->setMaximumHeight(screen->availableGeometry().height() * maxSidePercent / 100);
	}
}

void listAsTabStrip(QListView* list)
{
	if (list == nullptr || !isPhone() || !isPortrait())
		return;
	list->setFlow(QListView::LeftToRight);
	list->setWrapping(false);
	list->setWordWrap(false);
	list->setSpacing(4);
	list->setMinimumWidth(0);
	list->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	list->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	list->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	list->setFixedHeight(touchSize() + 24); // one row of touch-sized sections plus the scroll bar
}

void tabsForPhone(QTabWidget* tabs)
{
	if (tabs == nullptr || !isPhone())
		return;
	tabs->setUsesScrollButtons(true);
	tabs->setElideMode(Qt::ElideNone);
	tabs->tabBar()->setExpanding(false);
}

} // namespace ScrimbleWorkspace
