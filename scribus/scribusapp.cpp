/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
	begin                : May 2005
	copyright            : (C) 2005 by Craig Bradney
	email                : cbradney@scribus.info
	copyright            : (C) 2001 by Franz Schmid
	email                : Franz.Schmid@altmuehlnet.de
***************************************************************************/

/***************************************************************************
*                                                                         *
*   Scribus program is free software; you can redistribute it and/or modify  *
*   it under the terms of the GNU General Public License as published by  *
*   the Free Software Foundation; either version 2 of the License, or     *
*   (at your option) any later version.                                   *
*                                                                         *
***************************************************************************/

#include <iostream>
#include <cstdlib>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QLibraryInfo>
#include <QLocale>
#include <QString>
#include <QStringList>
#include <QTextStream>
#include <QTranslator>
#include <QRegularExpression> // SCRIMBLE 2026-12-22

#include "scribusapp.h"

#ifdef Q_OS_ANDROID
// ANDROID PORT 2026-12-21
#include <QDialog>
#include <QDialogButtonBox>
#include <QKeyEvent>
#include <QLayout>
#include <QScreen>
#include <QScrollArea>
#include <QVBoxLayout>
#endif

#include "downloadmanager/scdlmgr.h"
#include "iconmanager.h"
#include "langmgr.h"
#include "localemgr.h"
#include "prefsfile.h"
#include "prefsmanager.h"
#include "scpaths.h"
#include "scribuscore.h"
#include "upgradechecker.h"
#include "ui/scrimblewindows.h" // SCRIMBLE 2026-12-24
#include "ui/scrimbleworkspace.h" // SCRIMBLE 2026-12-23
#include "util.h"

#ifdef WITH_TESTS
#include "tests/runtests.h"
#endif

#if defined(_WIN32)
#include <Windows.h>
#endif

#define ARG_VERSION "--version"
#define ARG_HELP "--help"
#define ARG_LANG "--lang"
#define ARG_AVAILLANG "--langs-available"
#define ARG_NOSPLASH "--no-splash"
#define ARG_NEVERSPLASH "--never-splash"
#define ARG_NOGUI "--no-gui"
#define ARG_DISPLAY "--display"
#define ARG_FONTINFO "--font-info"
#define ARG_PROFILEINFO "--profile-info"
#define ARG_PREFS "--prefs"
#define ARG_UPGRADECHECK "--upgradecheck"
#define ARG_TESTS "--tests"
#define ARG_PYTHONSCRIPT "--python-script"
#define CMD_OPTIONS_END "--"

#define ARG_VERSION_SHORT "-v"
#define ARG_HELP_SHORT "-h"
#define ARG_LANG_SHORT "-l"
#define ARG_AVAILLANG_SHORT "-la"
#define ARG_NOSPLASH_SHORT "-ns"
#define ARG_NEVERSPLASH_SHORT "-nns"
#define ARG_NOGUI_SHORT "-g"
#define ARG_DISPLAY_SHORT "-d"
#define ARG_FONTINFO_SHORT "-fi"
#define ARG_PROFILEINFO_SHORT "-pi"
#define ARG_PREFS_SHORT "-pr"
#define ARG_UPGRADECHECK_SHORT "-u"
#define ARG_TESTS_SHORT "-T"
#define ARG_PYTHONSCRIPT_SHORT "-py"

// Qt wants -display not --display or -d
#define ARG_DISPLAY_QT "-display"

// Windows specific options, allows to display a console windows
extern const char ARG_CONSOLE[] =  "--console";
extern const char ARG_CONSOLE_SHORT[] = "-cl";

bool ScribusQApp::useGUI = false;

// SCRIMBLE 2026-12-22: owner, Dec 22: "Replace every instance of the word "Scribus" with "Scrimble" throughout."
// Every string the user sees goes through tr() / QCoreApplication::translate (menus, dialogs, .ui files, messages,
// the window title). This translator turns the word Scribus into Scrimble in all of them, so no upstream string is edited.
// It is installed before Scribus's own translators, so Qt asks it last: a real translation (desktop, other languages)
// still wins, and on Android, which ships no translations, every English string passes through it.
// Kept as Scribus, as the plan he approved says (credits, licence, file formats):
//  - the About dialog (credits, licence, build information): context "About";
//  - file type filters ("*." in the text), e.g. "Scribus Documents (*.sla *.sla.gz)";
//  - Scribus version and format names ("Scribus 1.5.1+ ...", "Scribus <=1.3.2");
//  - the Scribus website and scribus.net, which are Scribus's own.
class ScrimbleNameTranslator : public QTranslator
{
	public:
		explicit ScrimbleNameTranslator(QObject* parent) : QTranslator(parent) {}

		bool isEmpty() const override { return false; }

		QString translate(const char* context, const char* sourceText, const char* disambiguation = nullptr, int n = -1) const override
		{
			Q_UNUSED(disambiguation);
			Q_UNUSED(n);
			if (sourceText == nullptr)
				return QString();
			const QString text = QString::fromUtf8(sourceText);
			if (!text.contains(QLatin1String("Scribus")))
				return QString(); // nothing to change: Qt uses the next translator or the source text
			// 2026-12-23: the window's title is the app's name; the credits and build lines inside stay.
			if (context != nullptr && qstrcmp(context, "About") == 0 && !text.startsWith(QLatin1String("About Scribus")))
				return QString();
			if (text.contains(QLatin1String("*.")) || text.contains(QLatin1String("scribus.net"))
				|| text.contains(QLatin1String("Scribus website")))
				return QString();
			static const QRegularExpression word(QStringLiteral("\\bScribus\\b(?!\\s*(?:[0-9]|<=|>=|<|>))"));
			QString result = text;
			result.replace(word, QStringLiteral("Scrimble"));
			if (result == text)
				return QString();
			return result;
		}
};

#ifdef Q_OS_ANDROID
// ANDROID PORT 2026-12-21: first phone test (build run 7) showed the New Document start-up dialog bigger than the
// phone screen; its OK and Cancel buttons were off screen and, because the dialog is modal, nothing else took a tap.
// Scribus's dialogs are laid out for desktop screens. This filter, for every dialog that is bigger than the screen
// when it is shown: puts its contents in a scroll area, keeps its OK/Cancel button row visible under the scroll area,
// and sizes the dialog to the screen. It also lets Android's Back button close (cancel) the dialog that is open.
class AndroidDialogFitter : public QObject
{
	public:
		explicit AndroidDialogFitter(QObject* parent) : QObject(parent) {}

	protected:
		bool eventFilter(QObject* watched, QEvent* event) override
		{
			if (event->type() == QEvent::Show && watched->isWidgetType())
			{
				QWidget* window = static_cast<QWidget*>(watched);
				QDialog* dialog = qobject_cast<QDialog*>(watched);
				if (dialog && dialog->isWindow())
					fitToScreen(dialog);
				// 2026-12-23: every other window too (story editor, help, floating panels), not only dialogs.
				else if (window->isWindow())
					fitWindowToScreen(window);
			}
			else if ((event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease)
					 && static_cast<QKeyEvent*>(event)->key() == Qt::Key_Back)
			{
				QDialog* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
				if (dialog == nullptr)
					dialog = qobject_cast<QDialog*>(QApplication::activeWindow());
				if (dialog && dialog->isVisible())
				{
					if (event->type() == QEvent::KeyRelease)
						dialog->reject();
					event->accept();
					return true;
				}
			}
			return QObject::eventFilter(watched, event);
		}

	private:
		// 2026-12-23: a window that is not a dialog and is bigger than the screen, or hangs off it, is brought inside.
		// Menus, drop-downs, tool tips and the splash are left alone; so is the main window, which Android maximizes.
		static void fitWindowToScreen(QWidget* window)
		{
			const Qt::WindowType type = window->windowType();
			if (type != Qt::Window && type != Qt::Tool && type != Qt::Dialog)
				return;
			if (window->inherits("ScribusMainWindow"))
				return;
			QScreen* screen = window->screen() ? window->screen() : QGuiApplication::primaryScreen();
			if (screen == nullptr)
				return;
			const QRect avail = screen->availableGeometry();
			const QSize wanted = window->size().expandedTo(window->minimumSizeHint());
			if (wanted.width() > avail.width() || wanted.height() > avail.height())
			{
				window->setMinimumSize(1, 1); // (1,1), not (0,0): the layout's own minimum must not come back
				window->setMaximumSize(avail.size());
				window->setGeometry(avail);
			}
			else
				moveInside(window, avail);
		}

		static void moveInside(QWidget* window, const QRect& avail)
		{
			const QRect frame = window->geometry();
			if (avail.contains(frame))
				return;
			const int x = qBound(avail.left(), frame.x(), qMax(avail.left(), avail.right() + 1 - frame.width()));
			const int y = qBound(avail.top(), frame.y(), qMax(avail.top(), avail.bottom() + 1 - frame.height()));
			window->move(x, y);
		}

		static void fitToScreen(QDialog* dialog)
		{
			QScreen* screen = dialog->screen() ? dialog->screen() : QGuiApplication::primaryScreen();
			if (screen == nullptr)
				return;
			const QRect avail = screen->availableGeometry();
			const QSize wanted = dialog->size().expandedTo(dialog->minimumSizeHint());
			if (wanted.width() <= avail.width() && wanted.height() <= avail.height())
			{
				moveInside(dialog, avail); // a saved position from a turned or larger screen
				return;
			}
			if (!dialog->property("scAndroidFitted").toBool() && dialog->layout() != nullptr)
			{
				dialog->setProperty("scAndroidFitted", true);
				QLayout* oldLayout = dialog->layout();
				// The OK/Cancel row stays outside the scroll area when it sits directly in the dialog's layout.
				QDialogButtonBox* buttons = dialog->findChild<QDialogButtonBox*>(QString(), Qt::FindDirectChildrenOnly);
				if (buttons && oldLayout->indexOf(buttons) >= 0)
					oldLayout->removeWidget(buttons);
				else
					buttons = nullptr;
				QWidget* inner = new QWidget();
				inner->setLayout(oldLayout); // Qt takes the layout from the dialog and moves its widgets to inner
				QScrollArea* scroll = new QScrollArea(dialog);
				scroll->setWidgetResizable(true);
				scroll->setFrameShape(QFrame::NoFrame);
				scroll->setWidget(inner);
				QVBoxLayout* fitLayout = new QVBoxLayout(dialog);
				fitLayout->setContentsMargins(0, 0, 0, 0);
				fitLayout->addWidget(scroll, 1);
				if (buttons)
				{
					buttons->setParent(dialog);
					buttons->setContentsMargins(9, 6, 9, 9);
					fitLayout->addWidget(buttons);
					buttons->show();
				}
			}
			// dialog->setMinimumSize(0, 0);   (2026-12-23: (0,0) lets the layout's minimum come back)
			dialog->setMinimumSize(1, 1);
			dialog->setMaximumSize(avail.size());
			dialog->setGeometry(avail);
		}
};
#endif

ScribusQApp::ScribusQApp( int & argc, char ** argv ) : QApplication(argc, argv)
{
	ScQApp = this;
	// SCRIMBLE 2026-12-22: the app's name in Qt's own dialogs; Scribus -> Scrimble in every translated string.
	// (applicationName is left alone: it names the settings and data folders.)
	setApplicationDisplayName(QStringLiteral("Scrimble"));
	installTranslator(new ScrimbleNameTranslator(this));
	initDLMgr();
#ifdef Q_OS_ANDROID
	// ANDROID PORT 2026-12-21
	installEventFilter(new AndroidDialogFitter(this));
#endif
	// SCRIMBLE 2026-12-24: corner sizing handles and two-finger move for dialogs and floating panels, as in Krimble.
	if (ScrimbleWorkspace::isPhone())
		installEventFilter(new ScrimbleWindowKeeper(this));
}

ScribusQApp::~ScribusQApp()
{
	delete m_ScCore;
	delete m_scDLMgr;
	LanguageManager::deleteInstance();
}

void ScribusQApp::initLang()
{
	QStringList langs = getLang(QString(m_lang));

	if (!langs.isEmpty())
		installTranslators(langs);
}

void ScribusQApp::initDLMgr()
{
	m_scDLMgr = new ScDLManager(this);
	//connect(m_scDLMgr, SIGNAL(fileReceived(const QString&)), SLOT(downloadComplete(const QString&)));
}

void ScribusQApp::parseCommandLine()
{
	m_showSplash = !neverSplashExists();
	// SCRIMBLE 2026-12-23: no start-up splash on phones. It is 490 x 454, wider than the screen, and the owner asked for
	// the start-up clutter to go ("it had a lot of crap load at start which was bigger than my screen").
	// if (ScrimbleWorkspace::isPhone())
	// 	m_showSplash = false;
	// SCRIMBLE 2026-12-24: phones show the owner's banner, fitted to the screen (ScribusCore::initSplash). A .neversplash
	// file that the build above could leave behind (Preferences, OK) is ignored there.
	if (ScrimbleWorkspace::isPhone())
		m_showSplash = true;
	QString arg;
	bool usage = false;
	bool header = false;
	bool availlangs = false;
	bool version = false;
	bool runUpgradeCheck = false;
#ifdef WITH_TESTS
	bool runtests = false;
	char** testargsv;
	int testargsc;
#endif
	m_showFontInfo = false;
	m_showProfileInfo = false;
	bool neversplash = false;

	//Parse for command line options
	// Qt5 port: do this in a Qt compatible manner
	QStringList args = arguments();
	int argsc = args.count();

	useGUI = true;
	int argi = 1;
	for ( ; argi < argsc; argi++)
	{ //handle options (not positional parameters)
		arg = args[argi];
		if (arg == ARG_PYTHONSCRIPT || arg == ARG_PYTHONSCRIPT_SHORT)
		{
			if (argi + 1 == argsc)
			{
				std::cout << tr("Option %1 requires an argument.").arg(arg).toLocal8Bit().data() << std::endl;
				std::exit(EXIT_FAILURE);
			}
			pythonScript = QFile::decodeName(args[argi + 1].toLocal8Bit());
			if (!QFileInfo::exists(pythonScript))
			{
				std::cout << tr("Python script %1 does not exist, aborting.").arg(pythonScript).toLocal8Bit().data() << std::endl;
				std::exit(EXIT_FAILURE);
			}
			++argi;

			while (++argi < argsc && (args[argi] != CMD_OPTIONS_END))
			{
				pythonScriptArgs.append(args[argi]); // script argument
			}
			// We reached end of all arguments or CMD_OPTIONS_END marker. Stop parsing options
			if (argi < argsc)
			{
				argi++; // skip CMD_OPTIONS_END
			}
			break;
		}
		if (arg == ARG_LANG || arg == ARG_LANG_SHORT)
		{
			if  (++argi < argsc)
				m_lang = args[argi];
			else
			{
				std::cout << tr("Option %1 requires an argument.").arg(arg).toLocal8Bit().data() << std::endl;
				std::exit(EXIT_FAILURE);
			}
		}
		else if (arg == ARG_VERSION || arg == ARG_VERSION_SHORT)
		{
			header = true;
			version = true;
		}
		else if (arg == ARG_HELP || arg == ARG_HELP_SHORT)
		{
			header = true;
			usage = true;
		}
#ifdef WITH_TESTS
		else if (arg == ARG_TESTS || arg == ARG_TESTS_SHORT)
		{
			header = true;
			runtests = true;
			testargsc = argc() - argi;
			testargsv = argv() + argi;
			break;
		}
#endif
		else if (arg == ARG_AVAILLANG || arg == ARG_AVAILLANG_SHORT)
		{
			header = true;
			availlangs = true;
		}
		else if (arg == ARG_UPGRADECHECK || arg == ARG_UPGRADECHECK_SHORT)
		{
			header = true;
			runUpgradeCheck = true;
		}
		else if (arg == ARG_CONSOLE || arg == ARG_CONSOLE_SHORT)
		{
			continue;
		}
		else if (arg == ARG_NOSPLASH || arg == ARG_NOSPLASH_SHORT)
		{
			m_showSplash = false;
		}
		else if (arg == ARG_NEVERSPLASH || arg == ARG_NEVERSPLASH_SHORT)
		{
			m_showSplash = false;
			neversplash = true;
		}
		else if (arg == ARG_NOGUI || arg == ARG_NOGUI_SHORT)
		{
			useGUI = false;
		}
		else if (arg == ARG_FONTINFO || arg == ARG_FONTINFO_SHORT)
		{
			m_showFontInfo = true;
		}
		else if (arg == ARG_PROFILEINFO || arg == ARG_PROFILEINFO_SHORT)
		{
			m_showProfileInfo = true;
		}
		else if ((arg == ARG_DISPLAY || arg == ARG_DISPLAY_SHORT || arg == ARG_DISPLAY_QT) && ++argi < argsc)
		{
			// allow setting of display, QT expect the option -display <display_name> so we discard the
			// last argument. FIXME: Qt only understands -display not --display and -d , we need to work
			// around this.
		}
		else if (arg == ARG_PREFS || arg == ARG_PREFS_SHORT)
		{
			if (argi + 1 == argsc)
			{
				std::cout << tr("Option %1 requires an argument.").arg(arg).toLocal8Bit().data() << std::endl;
				std::exit(EXIT_FAILURE);
			}
			m_prefsUserDir = QFile::decodeName(args[argi + 1].toLocal8Bit());
			if (!m_prefsUserDir.endsWith("/"))
				m_prefsUserDir.append('/');
			if (!QDir(m_prefsUserDir).exists())
			{
				std::cout << tr("Preferences directory %1 does not exist, aborting.").arg(m_prefsUserDir).toLocal8Bit().data() << std::endl;
				std::exit(EXIT_FAILURE);
			} else {
				++argi;
			}
		}
		else if (strncmp(arg.toLocal8Bit().data(), "-psn_", 4) == 0)
		{
			// Andreas Vox: Qt/Mac has -psn_blah flags that must be accepted.
		}
		else if (arg == CMD_OPTIONS_END)
		{ //double dash, indicates end of command line options, see http://unix.stackexchange.com/questions/11376/what-does-double-dash-mean-also-known-as-bare-double-dash
			argi++;
			break;
		}
		else
		{ //argument is not a known option, but either positional parameter or invalid.
			if (arg.at(0) == '-')
			{
				std::cout << tr("Invalid argument: %1").arg(arg).toLocal8Bit().data() << std::endl;
				std::exit(EXIT_FAILURE);
			}
			m_fileName = QFile::decodeName(args[argi].toLocal8Bit());
			if (!QFileInfo::exists(m_fileName))
			{
				std::cout << tr("File %1 does not exist, aborting.").arg(m_fileName).toLocal8Bit().data() << std::endl;
				std::exit(EXIT_FAILURE);
			}
			else
			{
				m_filesToLoad.append(m_fileName);
			}
		}
	}
	// parse for remaining (positional) arguments, if any
	for ( ; argi < argsc; argi++)
	{
		m_fileName = QFile::decodeName(args[argi].toLocal8Bit());
		if (!QFileInfo::exists(m_fileName))
		{
			std::cout << tr("File %1 does not exist, aborting.").arg(m_fileName).toLocal8Bit().data() << std::endl;
			std::exit(EXIT_FAILURE);
		}
		else
		{
			m_filesToLoad.append(m_fileName);
		}
	}
	//Init translations
	initLang();
	
	//Show command line info
	if (header)
	{
		useGUI = false;
		showHeader();
	}
	if (version)
		showVersion();
	if (availlangs)
		showAvailLangs();
	if (usage)
		showUsage();
#ifdef WITH_TESTS
	if (runtests)
		RunTests::runTests(testargsc, testargsv);
#endif
	if (runUpgradeCheck)
	{
		UpgradeChecker uc;
		uc.fetch();
	}
	//Don't run the GUI init process called from main.cpp, and return
	if (header)
		std::exit(EXIT_SUCCESS);
	//proceed
	if (neversplash)
		neverSplash(true);
	
}

int ScribusQApp::init()
{
	m_ScCore = new ScribusCore();
	Q_CHECK_PTR(m_ScCore);
	if (!m_ScCore)
		return EXIT_FAILURE;
	ScCore = m_ScCore;
	processEvents(QEventLoop::ExcludeUserInputEvents|QEventLoop::ExcludeSocketNotifiers, 1000);
	ScCore->init(useGUI, m_filesToLoad);
	processEvents();
	/* TODO:
	 * When Scribus is truly able to run without GUI
	 * we should uncomment if (useGUI)
	 * and delete if (true)
	 */
	// if (useGUI)
	int retVal = ScCore->startGUI(m_showSplash, m_showFontInfo, m_showProfileInfo, m_lang);
	// A hook for plugins and scripts to trigger on. Some plugins and scripts
	// require the app to be fully set up (in particular, the main window to be
	// built and shown) before running their setup.
	emit appStarted();

	return retVal;
}

QStringList ScribusQApp::getLang(QString lang)
{
	QStringList langs;

	// read the locales
	if (!lang.isEmpty())
		langs.append(lang);

	//add in user preferences lang, only overridden by lang command line option
	QString Pff = QDir::toNativeSeparators(ScPaths::preferencesDir());
	QFileInfo Pffi(Pff);
	if (Pffi.exists())
	{
		QString PrefsPfad;
		if (Pffi.isDir())
			PrefsPfad = Pff;
		else
			PrefsPfad = ScPaths::preferencesDir();
		QString prefsXMLFile = QDir::toNativeSeparators(PrefsPfad + "prefs172.xml");
		QFileInfo infoPrefsFile(prefsXMLFile);
		if (infoPrefsFile.exists())
		{
			PrefsFile* prefsFile = new PrefsFile(prefsXMLFile);
			if (prefsFile)
			{
				PrefsContext* userprefsContext = prefsFile->getContext("user_preferences");
				if (userprefsContext)
				{
					QString prefslang(cleanupLang(userprefsContext->get("gui_language", "")));
					if (!prefslang.isEmpty())
						langs.append(prefslang);
				}
			}
			delete prefsFile;
		}
	}

	if (!(lang = ::getenv("LANG")).isEmpty())
	{
		lang = cleanupLang(lang);
		if (lang == "C")
			lang = "en";
		if (!lang.isEmpty())
			langs.append(lang);
	}
	if (!(lang = ::getenv("LC_MESSAGES")).isEmpty())
	{
		lang = cleanupLang(lang);
		if (lang == "C")
			lang = "en";
		if (!lang.isEmpty())
			langs.append(lang);
	}
	if (!(lang = ::getenv("LC_ALL")).isEmpty())
	{
		lang = cleanupLang(lang);
		if (lang == "C")
			lang = "en";
		if (!lang.isEmpty())
			langs.append(lang);
	}

#if defined(_WIN32)
	wchar_t out[256];
	QString language, sublanguage;
	LCID lcIdo = GetUserDefaultLCID();
	WORD sortId = SORTIDFROMLCID(lcIdo);
	LANGID langId = GetUserDefaultUILanguage();
	LCID lcIdn = MAKELCID(langId, sortId);
	if (GetLocaleInfoW(lcIdn, LOCALE_SISO639LANGNAME , out, 255))
	{
		language = QString::fromUtf16( (ushort*)out );
		if (GetLocaleInfoW(lcIdn, LOCALE_SISO3166CTRYNAME, out, 255))
		{
			sublanguage = QString::fromUtf16( (ushort*)out ).toLower();
			lang = language;
			if (sublanguage != language && !sublanguage.isEmpty() )
				lang += "_" + sublanguage.toUpper();
			langs.append(lang);
		}
	}
#endif

	langs.append(QLocale::system().name());
	langs.removeDuplicates();
//	// remove duplicate entries...
//	QStringList::Iterator it = langs.end();
//	while (it != langs.begin())
//	{
//		--it;
//		if (langs.count(*it) > 1)
//			it = langs.erase(it);
//	}
	return langs;
}

void ScribusQApp::installTranslators(const QStringList & langs)
{
	static QTranslator *transQt = nullptr;
	static QTranslator *trans = nullptr;

	if (transQt)
	{
		removeTranslator( transQt );
		delete transQt;
		transQt = nullptr;
	}
	if (trans)
	{
		removeTranslator( trans );
		delete trans;
		trans = nullptr;
	}

	transQt = new QTranslator(nullptr);
	trans = new QTranslator(nullptr);
	QString path(ScPaths::instance().translationDir());

	bool loadedQt = false;
	bool loadedScribus = false;
	QString lang;
	for (QStringList::const_iterator it = langs.constBegin(); it != langs.constEnd() && !loadedScribus; ++it)
	{
		lang=(*it);
		if (lang == "en")
		{
			m_GUILang = lang;
			break;
		}

		//CB: This might need adjusting for qm files distribution locations
		if (transQt->load("qt_" + lang,	QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
			loadedQt = true;
		if (trans->load(QString("scribus." + lang), path))
			loadedScribus = true;
		if (!loadedScribus)
		{
			QString altLang(LanguageManager::instance()->getAlternativeAbbrevfromAbbrev(lang));
			if (!altLang.isEmpty())
				if (trans->load(QString("scribus." + altLang), path))
					loadedScribus = true;
		}
	}
	if (loadedQt)
		installTranslator(transQt);
	if (loadedScribus)
	{
		installTranslator(trans);
		m_GUILang = lang;
	}
	else if (lang == "en")
		m_GUILang = lang;
	/* CB TODO, currently disabled, because its broken broken broken
	path = ScPaths::instance().pluginDir();
	QDir dir(path , "*.*", QDir::Name, QDir::Files | QDir::NoSymLinks);
	if (dir.exists() && (dir.count() != 0))
	{
		for (uint i = 0; i < dir.count(); ++i)
		{
			QFileInfo file(path + dir[i]);
			if ((file.extension(false).toLower() == "qm")
			&& (file.extension(true).toLower().left(5) == lang))
			{
				trans = new QTranslator(0);
				trans->load(QString(path + dir[i]), ".");
				installTranslator(trans);
			}
		}
	}*/
}

void ScribusQApp::changeGUILanguage(const QString & newGUILang)
{
	QStringList newLangs;
	if (newGUILang.isEmpty())
	{
		newLangs = getLang(QString());
		newLangs.append("en");
	}
	else
		newLangs.append(newGUILang);
	if (newLangs[0] != m_GUILang)
		installTranslators(newLangs);
}

void ScribusQApp::changeIconSet(const QString& newIconSet)
{
	IconManager& iconManager = IconManager::instance();
	//iconManager.clearCache();
	iconManager.rebuildCache();
	iconManager.setActiveFromPrefs(newIconSet);
	emit iconSetChanged();
}

void ScribusQApp::setLocale()
{
	QLocale::setDefault(LocaleManager::instance().userPreferredLocale());
	emit localeChanged();
}

void ScribusQApp::changeLabelVisibility(bool visibility)
{
	emit labelVisibilityChanged(visibility);
}

/*! \brief Format an arguments line for printing
Helper procedure */
static void printArgLine(QTextStream & ts, const char * smallArg, const char* fullArg, const QString& desc)
{
	ts << QString("     %1 %2 %3").arg(QString("%1,").arg(smallArg), -5).arg(fullArg, -32).arg(desc);
	Qt::endl(ts);
}

void ScribusQApp::showUsage()
{
	QFile f;
	if (!f.open(stderr, QIODevice::WriteOnly))
		return;

	QTextStream ts(&f);
	ts << tr("Usage: scribus [options] [files]") ; Qt::endl(ts); Qt::endl(ts);
	ts << tr("Options:") ; Qt::endl(ts);
	printArgLine(ts, ARG_FONTINFO_SHORT, ARG_FONTINFO, tr("Show information on the console when fonts are being loaded") );
	printArgLine(ts, ARG_HELP_SHORT, ARG_HELP, tr("Print help (this message) and exit") );
	printArgLine(ts, ARG_LANG_SHORT, ARG_LANG, tr("Uses xx as shortcut for a language, eg `en' or `de'") );
	printArgLine(ts, ARG_AVAILLANG_SHORT, ARG_AVAILLANG, tr("List the currently installed interface languages") );
	printArgLine(ts, ARG_NOSPLASH_SHORT, ARG_NOSPLASH, tr("Do not show the splashscreen on startup") );
	printArgLine(ts, ARG_NEVERSPLASH_SHORT, ARG_NEVERSPLASH, tr("Stop showing the splashscreen on startup. Writes an empty file called .neversplash in ~/.config/scribus") );
	printArgLine(ts, ARG_PREFS_SHORT, qPrintable(QString("%1 <%2>").arg(ARG_PREFS, tr("path"))), tr("Use path for user given preferences location") );
	printArgLine(ts, ARG_PROFILEINFO_SHORT, ARG_PROFILEINFO, tr("Show location of ICC profile information on console while starting") );
	printArgLine(ts, ARG_UPGRADECHECK_SHORT, ARG_UPGRADECHECK, tr("Download a file from the Scribus website and show the latest available version") );
	printArgLine(ts, ARG_VERSION_SHORT, ARG_VERSION, tr("Output version information and exit") );
	printArgLine(ts, ARG_PYTHONSCRIPT_SHORT, qPrintable(QString("%1 <%2> [%3] ").arg(ARG_PYTHONSCRIPT, tr("script"), tr("arguments ..."))), tr("Run script in Python [with optional arguments]. This option must be last option used") );
	printArgLine(ts, ARG_NOGUI_SHORT, ARG_NOGUI, tr("Do not start GUI") );
	ts << (QString("     %1").arg(CMD_OPTIONS_END,-39)) << tr("Explicit end of command line options"); Qt::endl(ts);
	
#if defined(_WIN32) && !defined(_CONSOLE)
	printArgLine(ts, ARG_CONSOLE_SHORT, ARG_CONSOLE, tr("Display a console window") );
#endif

#if WITH_TESTS
	printArgLine(ts, ARG_TESTS_SHORT, ARG_TESTS, tr("Run unit tests and exit") );
#endif

/* Delete me?
	std::cout << "-file|-- name Open file 'name'" ; endl(ts);
	std::cout << "name          Open file 'name', the file name must not begin with '-'" ; endl(ts);
	std::cout << "QT specific options as -display ..." ; endl(ts);
*/
	Qt::endl(ts);
	f.close();
}

void ScribusQApp::showAvailLangs()
{
	QFile f;
	if (!f.open(stderr, QIODevice::WriteOnly))
		return;

	QTextStream ts(&f);
	ts << tr("Installed interface languages for Scribus are as follows:") << Qt::endl;
	Qt::endl(ts);

	LanguageManager::instance()->printInstalledList();
	Qt::endl(ts);

	ts << tr("To override the default language choice:") << Qt::endl;
	ts << tr("scribus -l xx or scribus --lang xx, where xx is the language of choice.") << Qt::endl;
}

void ScribusQApp::showVersion()
{
	std::cout << tr("Scribus Version").toLocal8Bit().data() << " " << VERSION << std::endl;
}

void ScribusQApp::showHeader()
{
	QFile f;
	if (!f.open(stderr, QIODevice::WriteOnly))
		return;

	QTextStream ts(&f);
	ts << Qt::endl;
	QString heading( tr("Scribus, Open Source Desktop Publishing") );
	// Build a separator of ----s the same width as the heading
	QString separator = QString("").rightJustified(heading.length(),'-');
	// Then output the heading, separator, and docs/www/etc info in an aligned table
	const int urlwidth = 23;
	const int descwidth = -(heading.length() - urlwidth - 1);
	ts << heading << Qt::endl;
	ts << separator << Qt::endl;
	ts << QString("%1 %2").arg( tr("Homepage") + ":",      descwidth).arg("https://www.scribus.net" ) << Qt::endl;
	ts << QString("%1 %2").arg( tr("Documentation") + ":", descwidth).arg("https://docs.scribus.net") << Qt::endl;
	ts << QString("%1 %2").arg( tr("Wiki") + ":",          descwidth).arg("https://wiki.scribus.net") << Qt::endl;
	ts << QString("%1 %2").arg( tr("Issues") + ":",        descwidth).arg("https://bugs.scribus.net") << Qt::endl;
	ts << Qt::endl;
}

void ScribusQApp::neverSplash(bool splashOff)
{
	QString prefsDir = ScPaths::preferencesDir(true);
	QFile nsFile(prefsDir + ".neversplash");
	if (splashOff)
	{
		if (!nsFile.exists() && nsFile.open(QIODevice::WriteOnly))
			nsFile.close();
	}
	else
	{
		if (neverSplashExists())
			nsFile.remove();
	}
}

bool ScribusQApp::neverSplashExists()
{
	return QFileInfo::exists(ScPaths::preferencesDir() + ".neversplash");
}

void ScribusQApp::downloadComplete(const QString &t)
{
	Q_UNUSED(t)
	//qDebug()<<"ScribusQApp: download finished:"<<t;
}

bool ScribusQApp::event(QEvent *event)
{
	switch (event->type())
	{
	case QEvent::FileOpen:
	{
		QString filename = static_cast<QFileOpenEvent*>(event)->file();
		if (m_ScCore && m_ScCore->initialized())
		{
			ScribusMainWindow* mw = m_ScCore->primaryMainWindow();
			mw->loadDoc(filename);
		}
		else
		{
			m_filesToLoad.append(filename);
		}
		return true;
	}
	case QEvent::ApplicationPaletteChange:
	{
		IconManager& im = IconManager::instance();
		im.rebuildCache();
		emit iconSetChanged();
	}
		break;
	default:
		break;
	}

	return QApplication::event(event);
}
