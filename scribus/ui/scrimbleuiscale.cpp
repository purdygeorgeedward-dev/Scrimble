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
#include <QCheckBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QScreen>
#include <QSlider>
#include <QVBoxLayout>

#if defined(Q_OS_ANDROID)
#include <unistd.h>
#endif

// 2026-12-24: Qt reads QT_SCALE_FACTOR only as the application starts; a size chosen in the start-up box is put in
// force with the private call below, which Qt allows while no window is shown.
#include <private/qhighdpiscaling_p.h>

namespace
{
	const int defaultPercent = 75;
	const int choices[] = { 60, 65, 75, 85, 100 };

	QString settingPath()
	{
		// return QDir::homePath() + QStringLiteral("/scrimble_ui_scale");   (until 2026-12-26: not writable on Android)
		return ScrimbleUiScale::writableFolder() + QStringLiteral("scrimble_ui_scale");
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

QString writableFolder()
{
#if defined(Q_OS_ANDROID)
	// The package name is the process name; the app's files folder is /data/user/<user>/<package>/files.
	static QString folder;
	if (folder.isEmpty())
	{
		QString package;
		QFile cmdline(QStringLiteral("/proc/self/cmdline"));
		if (cmdline.open(QIODevice::ReadOnly))
			package = QString::fromLocal8Bit(cmdline.readAll().split('\0').value(0)).section(QLatin1Char(':'), 0, 0).trimmed();
		const int user = int(::getuid() / 100000);
		if (!package.isEmpty())
		{
			const QString candidate = QStringLiteral("/data/user/%1/%2/files").arg(user).arg(package);
			QDir().mkpath(candidate);
			if (QFileInfo(candidate).isWritable())
				folder = candidate + QLatin1Char('/');
			else if (QFileInfo(QStringLiteral("/data/data/%1/files").arg(package)).isWritable())
				folder = QStringLiteral("/data/data/%1/files/").arg(package);
		}
		if (folder.isEmpty())
			folder = QDir::homePath() + QLatin1Char('/');
	}
	return folder;
#else
	return QDir::homePath() + QLatin1Char('/');
#endif
}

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

bool asksAtStart()
{
	QFile file(settingPath() + QStringLiteral("_ask"));
	if (!file.open(QIODevice::ReadOnly))
		return true;
	return file.readAll().trimmed() != "0";
}

void setAsksAtStart(bool ask)
{
	QFile file(settingPath() + QStringLiteral("_ask"));
	if (file.open(QIODevice::WriteOnly | QIODevice::Truncate))
		file.write(ask ? "1" : "0");
}

void askAtStart()
{
	if (!onPhone() || !asksAtStart())
		return;

	const int before = percent();
	int chosen = before;
	{
		QDialog dialog;
		dialog.setObjectName(QStringLiteral("ScrimbleScaleDialog"));
		dialog.setProperty("scrimbleNoGrip", true);
		// Closing it must not count as the last window closing: the main window is not there yet.
		dialog.setAttribute(Qt::WA_QuitOnClose, false);
		dialog.setWindowTitle(QCoreApplication::translate("ScrimbleUiScale", "Interface scale"));
		// Large and high in contrast: it is read before any size has been chosen.
		dialog.setStyleSheet(QStringLiteral(
			"QDialog { background: #404040; }"
			"QLabel, QCheckBox { color: #ffffff; font-size: 18pt; }"
			"QLabel#percent { font-size: 34pt; font-weight: bold; }"
			"QPushButton { color: #ffffff; background: #5f5f5f; border: 1px solid #b0b0b0; border-radius: 6px;"
			" font-size: 20pt; min-width: 48px; min-height: 44px; }"
			"QPushButton#ok { background: #1473e6; border-color: #1473e6; }"
			"QCheckBox::indicator { width: 26px; height: 26px; }"
			"QSlider { min-height: 44px; }"
			"QSlider::groove:horizontal { height: 8px; background: #8a8a8a; border-radius: 4px; }"
			"QSlider::handle:horizontal { width: 32px; margin: -13px 0; background: #ffffff; border-radius: 16px; }"));

		auto* layout = new QVBoxLayout(&dialog);
		layout->setSpacing(14);
		auto* title = new QLabel(dialog.windowTitle(), &dialog);
		title->setAlignment(Qt::AlignCenter);
		layout->addWidget(title);
		auto* value = new QLabel(&dialog);
		value->setObjectName(QStringLiteral("percent"));
		value->setAlignment(Qt::AlignCenter);
		layout->addWidget(value);

		auto* row = new QHBoxLayout();
		auto* minus = new QPushButton(QStringLiteral("-"), &dialog);
		auto* plus = new QPushButton(QStringLiteral("+"), &dialog);
		auto* slider = new QSlider(Qt::Horizontal, &dialog);
		slider->setRange(50 / 5, 150 / 5); // steps of 5 %
		slider->setPageStep(1);
		row->addWidget(minus);
		row->addWidget(slider, 1);
		row->addWidget(plus);
		layout->addLayout(row);

		auto* always = new QCheckBox(QCoreApplication::translate("ScrimbleUiScale", "Show this at start-up"), &dialog);
		always->setChecked(true);
		layout->addWidget(always);
		auto* ok = new QPushButton(QCoreApplication::translate("ScrimbleUiScale", "OK"), &dialog);
		ok->setObjectName(QStringLiteral("ok"));
		ok->setDefault(true);
		layout->addWidget(ok);

		auto show = [value](int steps) { value->setText(QStringLiteral("%1 %").arg(steps * 5)); };
		QObject::connect(slider, &QSlider::valueChanged, &dialog, show);
		QObject::connect(minus, &QPushButton::clicked, slider, [slider]() { slider->setValue(slider->value() - 1); });
		QObject::connect(plus, &QPushButton::clicked, slider, [slider]() { slider->setValue(slider->value() + 1); });
		QObject::connect(ok, &QPushButton::clicked, &dialog, &QDialog::accept);
		slider->setValue((before + 2) / 5);
		show(slider->value());

		if (QScreen* screen = QGuiApplication::primaryScreen())
			dialog.setMinimumWidth(qMin(380, int(screen->availableGeometry().width() * 0.92)));

		const bool accepted = dialog.exec() == QDialog::Accepted;
		setAsksAtStart(always->isChecked());
		if (accepted)
			chosen = slider->value() * 5;
	}
	// The box and its window are gone here; no window is shown.
	if (chosen != before)
	{
		setPercent(chosen);
		qputenv("QT_SCALE_FACTOR", QByteArray::number(chosen / 100.0, 'f', 2));
		QHighDpiScaling::setGlobalFactor(chosen / 100.0);
	}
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
	QMenu* sizes = menu->addMenu(QCoreApplication::translate("ScrimbleUiScale", "Interface scale"));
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
				QCoreApplication::translate("ScrimbleUiScale", "Interface scale"),
				QCoreApplication::translate("ScrimbleUiScale", "Close Scrimble and open it again to use the new size."));
		});
	}
	// 2026-12-24: the start-up box can be turned back on here after it was unticked.
	sizes->addSeparator();
	QAction* ask = sizes->addAction(QCoreApplication::translate("ScrimbleUiScale", "Show at start-up"));
	ask->setCheckable(true);
	ask->setChecked(asksAtStart());
	QObject::connect(ask, &QAction::toggled, parent, [](bool on) { setAsksAtStart(on); });
}

} // namespace ScrimbleUiScale
