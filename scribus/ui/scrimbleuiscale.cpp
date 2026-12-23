/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimbleuiscale.cpp - the size of the whole interface on phones (ANDROID PORT 2026-12-23)
 ***************************************************************************/

#include "scrimbleuiscale.h"

#include <QAction>
#include <QActionGroup>
#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QMenu>
#include <QMessageBox>

namespace
{
	const int defaultPercent = 75;
	const int choices[] = { 60, 65, 75, 85, 100 };

	QString settingPath()
	{
		return QDir::homePath() + QStringLiteral("/scrimble_ui_scale");
	}

	bool onPhone()
	{
#if defined(Q_OS_ANDROID)
		return true;
#else
		return qgetenv("SCRIMBLE_PHONE") == "1";
#endif
	}
}

namespace ScrimbleUiScale
{

int percent()
{
	QFile file(settingPath());
	if (!file.open(QIODevice::ReadOnly))
		return defaultPercent;
	bool ok = false;
	const int value = file.readAll().trimmed().toInt(&ok);
	return ok ? qBound(50, value, 150) : defaultPercent;
}

void setPercent(int percent)
{
	QFile file(settingPath());
	if (file.open(QIODevice::WriteOnly | QIODevice::Truncate))
		file.write(QByteArray::number(qBound(50, percent, 150)));
}

void apply()
{
	if (!onPhone())
		return;
	qputenv("QT_SCALE_FACTOR", QByteArray::number(percent() / 100.0, 'f', 2));
}

void addMenu(QMenu* menu, QWidget* parent)
{
	if (menu == nullptr || !onPhone())
		return;
	QMenu* sizes = menu->addMenu(QCoreApplication::translate("ScrimbleUiScale", "Interface size"));
	auto* group = new QActionGroup(sizes);
	const int current = percent();
	for (int value : choices)
	{
		QAction* action = sizes->addAction(QString("%1 %").arg(value));
		action->setCheckable(true);
		action->setChecked(value == current);
		group->addAction(action);
		QObject::connect(action, &QAction::triggered, parent, [value, parent]() {
			if (value == percent())
				return;
			setPercent(value);
			QMessageBox::information(parent,
				QCoreApplication::translate("ScrimbleUiScale", "Interface size"),
				QCoreApplication::translate("ScrimbleUiScale", "Close Scrimble and open it again to use the new size."));
		});
	}
}

} // namespace ScrimbleUiScale
