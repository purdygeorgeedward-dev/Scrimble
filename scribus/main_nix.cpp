/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
						main.cpp  -  description
							-------------------
	begin                : Fre Apr  6 21:47:55 CEST 2001
	copyright            : (C) 2001 by Franz Schmid
	email                : Franz.Schmid@altmuehlnet.de
	copyright            : (C) 2004 by Alessandro Rimoldi
	email                : http://ideale.ch/contact
	copyright            : (C) 2005 by Craig Bradney
	email                : cbradney@scribus.info
***************************************************************************/

/***************************************************************************
*                                                                         *
*   This program is free software; you can redistribute it and/or modify  *
*   it under the terms of the GNU General Public License as published by  *
*   the Free Software Foundation; either version 2 of the License, or     *
*   (at your option) any later version.                                   *
*                                                                         *
***************************************************************************/

#include <iostream>
#include <csignal>
#include <fontconfig/fontconfig.h>

#include <QApplication>
#include <QImageReader>
#include <QMessageBox>

#include "scribusapp.h"
#include "scribuscore.h"
#include "scribus.h"
#include "scimagecachemanager.h"

#include "scconfig.h"
#include "scpaths.h"  // ANDROID PORT 2026-12-11
#include "ui/scrimbleuiscale.h"  // ANDROID PORT 2026-12-23
#include "ui/scrimblecrashlog.h"  // SCRIMBLE 2026-12-25

int mainApp(int argc, char **argv);
void initCrashHandler();
static void defaultCrashHandler(int sig);

// ANDROID PORT 2026-12-12: on Android main.cpp is in the app library, apart from the Scribus library
// that uses these, so they are defined in scribuscore.cpp there.
#ifndef Q_OS_ANDROID
ScribusCore SCRIBUS_API *ScCore;
ScribusQApp SCRIBUS_API *ScQApp;
bool emergencyActivated;
#else
extern SCRIBUS_API bool emergencyActivated;
#endif

int main(int argc, char *argv[])
{
	return mainApp(argc, argv);
}

/*!
\author Franz Schmid
\author Alessandro Rimoldi
\author Craig Bradney
\date Mon Feb  9 14:07:46 CET 2004
\brief Launches the Gui
\param argc Number of arguments passed to Scribus
\param argv *argv list of the arguments passed to Scribus
\retval int Error code from the execution of Scribus
*/
int mainApp(int argc, char **argv)
{
	emergencyActivated = false;

// Fallback if the Linux OS doesn't support wayland
// ANDROID PORT 2026-12-11: Android has its own Qt platform plugin, so this is skipped there.
// #if !defined(Q_OS_MACOS)
#if !defined(Q_OS_MACOS) && !defined(Q_OS_ANDROID)
	qputenv("QT_QPA_PLATFORM", "wayland;xcb");
#endif

	QImageReader::setAllocationLimit(1024);

#ifdef Q_OS_ANDROID
	// ANDROID PORT 2026-12-11: keep the menu bar in the window, as in InDesign, instead of
	// Android's native options menu.
	QCoreApplication::setAttribute(Qt::AA_DontUseNativeMenuBar);
#endif
	// ANDROID PORT 2026-12-23: the whole interface is scaled down on phones; Qt reads this as the application starts.
	ScrimbleUiScale::apply();
	ScribusQApp app(argc, argv);
	initCrashHandler();
	// SCRIMBLE 2026-12-25 (owner: "It crashes every time I touch it."): on phones a crash also leaves a report,
	// shown at the next start; Scribus's handler above still runs after it.
	ScrimbleCrashLog::install();
	app.parseCommandLine();

#ifdef Q_OS_ANDROID
	// ANDROID PORT 2026-12-11: unpack Scribus's data files and point fontconfig at Android's fonts before FcInit().
	ScPaths::instance();
#endif
	FcInit();

	int appRetVal = app.init();
	if (appRetVal == EXIT_FAILURE)
		return(EXIT_FAILURE);
	if (app.useGUI)
		return app.exec();
	return app.exitCode;
}

void initCrashHandler()
{
	typedef void (*HandlerType)(int);
	HandlerType handler	= nullptr;
	handler = defaultCrashHandler;
	if (!handler)
		handler = SIG_DFL;
	sigset_t mask;
	sigemptyset(&mask);
#ifdef SIGSEGV
	signal (SIGSEGV, handler);
	sigaddset(&mask, SIGSEGV);
#endif
#ifdef SIGFPE
	signal (SIGFPE, handler);
	sigaddset(&mask, SIGFPE);
#endif
#ifdef SIGILL
	signal (SIGILL, handler);
	sigaddset(&mask, SIGILL);
#endif
#ifdef SIGABRT
	signal (SIGABRT, handler);
	sigaddset(&mask, SIGABRT);
#endif
	sigprocmask(SIG_UNBLOCK, &mask, nullptr);
}

void defaultCrashHandler(int sig)
{
	static int crashRecursionCounter = 0;
	crashRecursionCounter++;
	signal(SIGALRM, SIG_DFL);
	if (crashRecursionCounter < 2)
	{
		emergencyActivated = true;
		crashRecursionCounter++;
		QString sigHdr = QObject::tr("Scribus Crash");
		QString sigLine = "-------------";
		QString sigMsg = QObject::tr("Scribus crashes due to Signal #%1").arg(sig);
		std::cout << sigHdr.toStdString() << std::endl;
		std::cout << sigLine.toStdString() << std::endl;
		std::cout << sigMsg.toStdString() << std::endl;
		ScImageCacheManager::instance().removeMasterLock();
		if (ScribusQApp::useGUI)
		{
			ScCore->closeSplash();
			ScribusMainWindow* mainWin = ScCore->primaryMainWindow();
			if (mainWin)
			{
				ScMessageBox::critical(mainWin, sigHdr, sigMsg);
				mainWin->emergencySave();
				mainWin->close();
			}
		}
		alarm(300);
	}
	exit(255);
}
