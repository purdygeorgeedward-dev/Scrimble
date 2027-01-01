#include <QApplication>
#include <QMainWindow>
#include <QScreen>
#include <QRect>
#include <cassert>
#include <iostream>
#include "../scribus/ui/scrimbleportraitgeometry.h"
int main(int argc, char** argv)
{
 QApplication app(argc,argv);
 using ScrimblePhone::portraitWindowTarget;
 // Portrait available work area keeps system insets.
 const QRect portrait(0,0,1080,2340);
 const QRect avail(0,48,1080,2250);
 assert(portraitWindowTarget(portrait,avail)==avail);
 // Landscape untouched even when available rectangle is narrow.
 assert(portraitWindowTarget(QRect(0,0,2340,1080),QRect(90,0,2250,1030)).isEmpty());
 assert(portraitWindowTarget(QRect(0,0,2340,1080),QRect(0,0,400,1060)).isEmpty());
 assert(portraitWindowTarget(QRect(0,0,1024,1024),QRect(0,0,1024,1000)).isEmpty());
 assert(portraitWindowTarget(QRect(),avail).isEmpty());
 assert(portraitWindowTarget(portrait,QRect()).isEmpty());
 QMainWindow editor;
 editor.setGeometry(QRect(108,100,864,1800)); // old centered 80% width
 const QRect target=portraitWindowTarget(portrait,avail);
 editor.setGeometry(target);
 assert(editor.geometry()==avail);
 // Compile the exact runtime lambda against Qt and connect a queued signal.
	const auto fitAndroidPortrait = [&editor]() -> bool
	{
		const QScreen* currentScreen = editor.screen();
		if (!currentScreen)
			return false;
		const QRect target = ScrimblePhone::portraitWindowTarget(currentScreen->geometry(), currentScreen->availableGeometry());
		if (target.isEmpty())
			return false;
		// Qt already manages maximized/fullscreen geometry.
		if (!editor.isMaximized() && !editor.isFullScreen() && editor.geometry() != target)
			editor.setGeometry(target);
		return true;
	};
 if (QScreen* editorScreen = editor.screen())
  QObject::connect(editorScreen, &QScreen::geometryChanged, &editor,
   [fitAndroidPortrait](const QRect&) { fitAndroidPortrait(); }, Qt::QueuedConnection);
 std::cout << "Qt portrait work-area and landscape preservation tests passed\n";
 return 0;
}
