/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
#ifndef SPLASHSCREEN_H
#define SPLASHSCREEN_H

#include <QLabel>
#include <QSplashScreen>
#include <QPixmap>
#include <QString>
#include "scribusapi.h"


//! \brief Scribus splash screen
class SCRIBUS_API ScSplashScreen : public QSplashScreen
{
	Q_OBJECT

	public:
		/*!
		\author Franz Schmid
		\brief Constructor for SplashScreen
		 */
		ScSplashScreen ( const QPixmap & pixmap = QPixmap(), const QRect messageRect = QRect(), Qt::WindowFlags f = Qt::WindowFlags() );
		~ScSplashScreen() {}
		/*!
		\author Franz Schmid
		\brief Sets new status on SplashScreen and calls for a SplashScreen::repaint afterwards.
		\param message const QString& message to display as actions are performed on startup when SplashScreen is displayed.
		*/
		void setStatus( const QString &message );
		// RESTART 2026-12-26 (from android-port ef028ab): with a banner set (phones), the splash is black with the whole
		// picture drawn as large as it fits, and no status or version text over it.
		void setBanner( const QPixmap &banner ) { m_banner = banner; }

	protected:
		QRect m_messageRect;
		QPixmap m_banner; // RESTART 2026-12-26
		void drawContents(QPainter *painter);
};

#endif

