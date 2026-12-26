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
// 2026-12-26: the metal scale box (owner: "a nice metal UI", "Aepro"; mockup okayed Dec 26).
#include <QAbstractButton>
#include <QImage>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QPixmap>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <functional>

#include "scrimblesteeldisc.h"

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

// ---------------------------------------------------------------------------------------------------------------------
// 2026-12-26: the metal Interface scale box.
// Owner, Dec 26, 2026: "The scale prompt is the only thing that will make this app functional." / "I'd rather it had
// the little metal gadget from the other apps on the scaling and a nice metal UI." / "Aepro" / (on the mockup) "No metal
// things at the ends. Just triangles." / "Ok". Mockup: /mnt/project-files/scrimble/mockups/2026-12-26_scale_box_metal_mockup_v2.png
// The look follows Audio Everything Pro (ProTheme.java, BalanceSliderView.java, SteelSwitchView.java): dark brushed
// metal, the owner's steel disc as the thumb, orange accent glow. Qt has no blur, so glows are stacked soft strokes.
// ---------------------------------------------------------------------------------------------------------------------
namespace
{
	const QColor metalAccent(0xFF, 0x93, 0x1F);   // AE Pro default accent #FF931F
	const QColor metalText(0xEE, 0xE8, 0xE2);     // ProTheme.TEXT
	const QColor metalTextDim(0xB9, 0xB0, 0xA8);  // ProTheme.TEXT_DIM

	const QPixmap& steelDisc()
	{
		static QPixmap disc;
		if (disc.isNull())
		{
			QImage image;
			image.loadFromData(scrimbleSteelDiscPng, int(sizeof(scrimbleSteelDiscPng)), "PNG");
			disc = QPixmap::fromImage(image);
		}
		return disc;
	}

	// Horizontal brushed-metal streaks, the same on every start (fixed seed).
	const QImage& brushedTile()
	{
		static QImage tile;
		if (tile.isNull())
		{
			const int w = 64, h = 512;
			tile = QImage(w, h, QImage::Format_RGB32);
			QRandomGenerator rng(7);
			for (int y = 0; y < h; ++y)
			{
				const int base = 30 + int(rng.bounded(17));
				for (int x = 0; x < w; ++x)
				{
					const int v = qBound(0, base + int(rng.bounded(11)) - 5, 255);
					tile.setPixel(x, y, qRgb(qMin(255, v + 2), v, qMax(0, v - 3)));
				}
			}
			tile = tile.scaled(w * 8, h, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
		}
		return tile;
	}

	void paintBrushed(QPainter& p, const QRectF& r, qreal radius)
	{
		QPainterPath path;
		path.addRoundedRect(r, radius, radius);
		p.save();
		p.setClipPath(path);
		p.drawTiledPixmap(r, QPixmap::fromImage(brushedTile()), QPointF(0, 0));
		QLinearGradient shade(r.topLeft(), r.bottomLeft());
		shade.setColorAt(0.0, QColor(0, 0, 0, 0));
		shade.setColorAt(1.0, QColor(0, 0, 0, 90));
		p.fillPath(path, shade);
		p.restore();
	}

	// Soft glow: wide faint strokes down to a narrow strong one.
	void glowLine(QPainter& p, const QPointF& a, const QPointF& b, qreal width, const QColor& c)
	{
		for (int i = 5; i >= 1; --i)
		{
			QColor g = c;
			g.setAlpha(28 + (5 - i) * 18);
			p.setPen(QPen(g, width * (1.0 + i * 0.9), Qt::SolidLine, Qt::RoundCap));
			p.drawLine(a, b);
		}
	}

	void glowRoundedRect(QPainter& p, const QRectF& r, qreal radius, const QColor& c, qreal spread)
	{
		p.setBrush(Qt::NoBrush);
		for (int i = 5; i >= 1; --i)
		{
			QColor g = c;
			g.setAlpha(22 + (5 - i) * 16);
			p.setPen(QPen(g, spread * i / 2.5));
			p.drawRoundedRect(r, radius, radius);
		}
	}

	void drawSteel(QPainter& p, const QPointF& c, qreal r)
	{
		// shadow under the disc, as ProTheme.drawSteel
		QRadialGradient shadow(c + QPointF(0, r * 0.18), r * 1.25);
		shadow.setColorAt(0.55, QColor(0, 0, 0, 176));
		shadow.setColorAt(0.80, QColor(0, 0, 0, 96));
		shadow.setColorAt(1.00, QColor(0, 0, 0, 0));
		p.setPen(Qt::NoPen);
		p.setBrush(shadow);
		p.drawEllipse(c + QPointF(0, r * 0.18), r * 1.25, r * 1.25);
		p.drawPixmap(QRectF(c.x() - r, c.y() - r, 2 * r, 2 * r), steelDisc(), steelDisc().rect());
	}

	/// The panel the box is drawn on: brushed metal, bevel, four screws.
	class MetalDialog : public QDialog
	{
	public:
		using QDialog::QDialog;
	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter p(this);
			p.setRenderHint(QPainter::Antialiasing);
			p.fillRect(rect(), Qt::black);
			const qreal u = height() / 620.0;
			const QRectF r = QRectF(rect()).adjusted(2, 2, -2, -2);
			const qreal radius = 22 * u;
			paintBrushed(p, r, radius);
			p.setBrush(Qt::NoBrush);
			p.setPen(QPen(QColor(90, 86, 82), 1.5));
			p.drawRoundedRect(r, radius, radius);
			p.setPen(QPen(QColor(20, 19, 18), 1.5));
			p.drawRoundedRect(r.adjusted(2, 2, -2, -2), radius - 2, radius - 2);
			p.setPen(QPen(QColor(150, 145, 140), 1.5));
			p.drawLine(QPointF(r.left() + radius, r.top() + 0.5), QPointF(r.right() - radius, r.top() + 0.5));
			const qreal sr = qMax(4.0, 6.5 * u), inset = 21 * u;
			for (const QPointF& sc : { QPointF(r.left() + inset, r.top() + inset), QPointF(r.right() - inset, r.top() + inset),
			                           QPointF(r.left() + inset, r.bottom() - inset), QPointF(r.right() - inset, r.bottom() - inset) })
			{
				p.setPen(QPen(QColor(110, 106, 102), 1));
				p.setBrush(QColor(28, 27, 26));
				p.drawEllipse(sc, sr, sr);
				p.setPen(QPen(QColor(8, 8, 8), 1.5));
				p.drawLine(sc + QPointF(-sr * 0.6, sr * 0.6), sc + QPointF(sr * 0.6, -sr * 0.6));
			}
		}
	};

	/// "INTERFACE SCALE" with a thin line on each side, as the "VOLUME" heading in AE Pro.
	class MetalTitle : public QWidget
	{
	public:
		MetalTitle(const QString& text, QWidget* parent) : QWidget(parent), m_text(text.toUpper())
		{
			setMinimumHeight(52);
		}
	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter p(this);
			p.setRenderHint(QPainter::Antialiasing);
			QFont f = font();
			f.setPixelSize(26);
			f.setBold(true);
			f.setLetterSpacing(QFont::AbsoluteSpacing, 5);
			p.setFont(f);
			const qreal tw = QFontMetricsF(f).horizontalAdvance(m_text);
			const qreal cx = width() / 2.0, cy = height() / 2.0;
			p.setPen(metalText);
			p.drawText(rect(), Qt::AlignCenter, m_text);
			p.setPen(QPen(QColor(95, 91, 87), 1));
			p.drawLine(QPointF(20, cy), QPointF(cx - tw / 2 - 14, cy));
			p.drawLine(QPointF(cx + tw / 2 + 14, cy), QPointF(width() - 20, cy));
		}
	private:
		QString m_text;
	};

	/// Orange triangle at each end of the slider (owner: "No metal things at the ends. Just triangles.").
	class TriangleButton : public QAbstractButton
	{
	public:
		TriangleButton(bool pointsRight, QWidget* parent) : QAbstractButton(parent), m_right(pointsRight)
		{
			setFixedSize(64, 88);
			setAutoRepeat(true);
			setAutoRepeatDelay(400);
			setAutoRepeatInterval(140);
			setFocusPolicy(Qt::NoFocus);
		}
	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter p(this);
			p.setRenderHint(QPainter::Antialiasing);
			const qreal cx = width() / 2.0, cy = height() / 2.0, hw = 17, hh = 22;
			const qreal dir = m_right ? 1.0 : -1.0;
			QPolygonF tri;
			tri << QPointF(cx - dir * hw, cy - hh) << QPointF(cx - dir * hw, cy + hh) << QPointF(cx + dir * hw, cy);
			for (int i = 4; i >= 1; --i)
			{
				QColor g = metalAccent;
				g.setAlpha(30 + (4 - i) * 22);
				p.setPen(QPen(g, i * 4.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
				p.setBrush(Qt::NoBrush);
				p.drawPolygon(tri);
			}
			p.setPen(Qt::NoPen);
			p.setBrush(isDown() ? QColor(255, 200, 130) : QColor(255, 160, 60));
			p.drawPolygon(tri);
		}
	private:
		bool m_right;
	};

	/// The slider: dark slot, glowing orange fill up to the steel thumb, ticks every 5 %, labels at 50/75/100/125/150.
	/// Values are steps of 5 % (10..30), as before.
	class SteelSlider : public QWidget
	{
	public:
		std::function<void(int)> onChanged;

		explicit SteelSlider(QWidget* parent) : QWidget(parent)
		{
			setMinimumHeight(112);
			setMinimumWidth(200);
			setAttribute(Qt::WA_AcceptTouchEvents, false); // Qt turns touches into mouse presses
		}
		int value() const { return m_value; }
		void setValue(int v)
		{
			v = qBound(m_min, v, m_max);
			if (v == m_value)
				return;
			m_value = v;
			update();
			if (onChanged)
				onChanged(m_value);
		}
	protected:
		qreal trackLeft() const { return 30; }
		qreal trackRight() const { return width() - 30; }
		qreal trackY() const { return 34; }

		void paintEvent(QPaintEvent*) override
		{
			QPainter p(this);
			p.setRenderHint(QPainter::Antialiasing);
			const qreal l = trackLeft(), r = trackRight(), y = trackY(), th = 7;
			const qreal frac = (m_value - m_min) / qreal(m_max - m_min);
			const qreal tx = l + (r - l) * frac;

			p.setPen(QPen(QColor(50, 47, 45), 1));
			p.setBrush(QColor(6, 6, 6));
			p.drawRoundedRect(QRectF(l, y - th / 2, r - l, th), th / 2, th / 2);
			if (tx > l + 1)
			{
				glowLine(p, QPointF(l, y), QPointF(tx, y), 8, metalAccent);
				p.setPen(Qt::NoPen);
				p.setBrush(QColor(255, 190, 120));
				p.drawRoundedRect(QRectF(l, y - th / 2, tx - l, th), th / 2, th / 2);
				p.setPen(QPen(QColor(255, 220, 170), 1.5));
				p.drawLine(QPointF(l + 3, y - 1), QPointF(tx, y - 1));
			}

			QFont f = font();
			f.setPixelSize(17);
			p.setFont(f);
			const int steps = m_max - m_min;
			for (int i = 0; i <= steps; ++i)
			{
				const qreal x = l + (r - l) * i / steps;
				const bool major = (m_min + i) % 5 == 0;
				const QColor col = x <= tx + 0.5 ? QColor(255, 205, 150) : (major ? QColor(216, 210, 204) : QColor(138, 131, 125));
				p.setPen(QPen(col, major ? 2.0 : 1.0));
				p.drawLine(QPointF(x, y + 22), QPointF(x, y + 22 + (major ? 11 : 6)));
				if (major)
				{
					p.setPen(metalTextDim);
					p.drawText(QRectF(x - 30, y + 38, 60, 24), Qt::AlignCenter, QString::number((m_min + i) * 5));
				}
			}

			drawSteel(p, QPointF(tx, y), 28);
			p.setPen(QPen(QColor(42, 39, 37), 2.5, Qt::SolidLine, Qt::RoundCap));
			p.drawLine(QPointF(tx, y - 15), QPointF(tx, y - 5));
		}

		void mousePressEvent(QMouseEvent* e) override { m_dragging = true; follow(e); }
		void mouseMoveEvent(QMouseEvent* e) override { if (m_dragging) follow(e); }
		void mouseReleaseEvent(QMouseEvent* e) override { if (m_dragging) follow(e); m_dragging = false; }

	private:
		void follow(QMouseEvent* e)
		{
			const qreal f = qBound(0.0, (e->position().x() - trackLeft()) / (trackRight() - trackLeft()), 1.0);
			setValue(m_min + qRound(f * (m_max - m_min)));
		}
		int m_min { 50 / 5 };
		int m_max { 150 / 5 };
		int m_value { 75 / 5 };
		bool m_dragging { false };
	};

	/// On/off switch with the steel thumb, as Volume Boost in AE Pro.
	class SteelSwitch : public QAbstractButton
	{
	public:
		explicit SteelSwitch(QWidget* parent) : QAbstractButton(parent)
		{
			setCheckable(true);
			setFixedSize(104, 56);
			setFocusPolicy(Qt::NoFocus);
		}
	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter p(this);
			p.setRenderHint(QPainter::Antialiasing);
			const QRectF pill(6, 7, width() - 12, height() - 14);
			const qreal rr = pill.height() / 2;
			if (isChecked())
				glowRoundedRect(p, pill, rr, metalAccent, 6);
			p.setPen(QPen(QColor(20, 18, 16), 1.5));
			p.setBrush(isChecked() ? QColor(226, 128, 30) : QColor(40, 38, 36));
			p.drawRoundedRect(pill, rr, rr);
			const qreal x = isChecked() ? pill.right() - rr : pill.left() + rr;
			drawSteel(p, QPointF(x, pill.center().y()), rr + 2);
		}
	};

	/// OK: a brushed-metal bar with a glowing orange edge, as the Volume Boost card in AE Pro.
	class MetalButton : public QPushButton
	{
	public:
		MetalButton(const QString& text, QWidget* parent) : QPushButton(text, parent)
		{
			setMinimumHeight(86);
			setFocusPolicy(Qt::NoFocus);
		}
	protected:
		void paintEvent(QPaintEvent*) override
		{
			QPainter p(this);
			p.setRenderHint(QPainter::Antialiasing);
			const QRectF r = QRectF(rect()).adjusted(9, 9, -9, -9);
			const qreal radius = r.height() / 2.8;
			glowRoundedRect(p, r, radius, metalAccent, 7);
			paintBrushed(p, r, radius);
			if (isDown())
			{
				QPainterPath path;
				path.addRoundedRect(r, radius, radius);
				p.fillPath(path, QColor(255, 147, 31, 60));
			}
			p.setBrush(Qt::NoBrush);
			p.setPen(QPen(QColor(255, 160, 60), 2));
			p.drawRoundedRect(r, radius, radius);
			p.setPen(QPen(QColor(120, 114, 108), 1));
			p.drawLine(QPointF(r.left() + radius, r.top() + 4), QPointF(r.right() - radius, r.top() + 4));
			QFont f = font();
			f.setPixelSize(34);
			f.setBold(true);
			f.setLetterSpacing(QFont::AbsoluteSpacing, 6);
			p.setFont(f);
			p.setPen(Qt::white);
			p.drawText(r, Qt::AlignCenter, text());
		}
	};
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
#if 0
		// Until 2026-12-26: the plain grey box (Qt widgets and a style sheet). Replaced by the metal box below.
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

#endif
		// 2026-12-26: the metal box (owner, Dec 26: "a nice metal UI", "Aepro", "Just triangles", "Ok").
		// Same choices as before: 50 to 150 % in steps of 5, "Show this at start-up", OK.
		MetalDialog dialog;
		dialog.setObjectName(QStringLiteral("ScrimbleScaleDialog"));
		dialog.setProperty("scrimbleNoGrip", true);
		// Closing it must not count as the last window closing: the main window is not there yet.
		dialog.setAttribute(Qt::WA_QuitOnClose, false);
		dialog.setWindowTitle(QCoreApplication::translate("ScrimbleUiScale", "Interface scale"));
		// Large and high in contrast: it is read before any size has been chosen.
		dialog.setStyleSheet(QStringLiteral(
			"QLabel { color: #eee8e2; font-size: 23px; font-weight: bold; background: transparent; }"
			"QLabel#percent { color: #ffffff; font-size: 96px; font-weight: bold; }"));

		auto* layout = new QVBoxLayout(&dialog);
		layout->setContentsMargins(28, 34, 28, 34);
		layout->setSpacing(10);
		layout->addWidget(new MetalTitle(dialog.windowTitle(), &dialog));
		auto* value = new QLabel(&dialog);
		value->setObjectName(QStringLiteral("percent"));
		value->setAlignment(Qt::AlignCenter);
		layout->addWidget(value);
		layout->addSpacing(16);

		auto* row = new QHBoxLayout();
		row->setSpacing(0);
		auto* minus = new TriangleButton(false, &dialog);
		auto* plus = new TriangleButton(true, &dialog);
		auto* slider = new SteelSlider(&dialog);
		row->addWidget(minus, 0, Qt::AlignTop);
		row->addWidget(slider, 1);
		row->addWidget(plus, 0, Qt::AlignTop);
		minus->setContentsMargins(0, 0, 0, 0);
		layout->addLayout(row);
		layout->addSpacing(18);

		auto* askRow = new QHBoxLayout();
		auto* askLabel = new QLabel(QCoreApplication::translate("ScrimbleUiScale", "Show this at start-up"), &dialog);
		auto* always = new SteelSwitch(&dialog);
		always->setChecked(true);
		askRow->addWidget(askLabel, 1);
		askRow->addWidget(always);
		layout->addLayout(askRow);
		layout->addSpacing(18);

		auto* ok = new MetalButton(QCoreApplication::translate("ScrimbleUiScale", "OK"), &dialog);
		ok->setDefault(true);
		layout->addWidget(ok);

		auto show = [value](int steps) { value->setText(QStringLiteral("%1%").arg(steps * 5)); };
		slider->onChanged = show;
		QObject::connect(minus, &QAbstractButton::clicked, &dialog, [slider]() { slider->setValue(slider->value() - 1); });
		QObject::connect(plus, &QAbstractButton::clicked, &dialog, [slider]() { slider->setValue(slider->value() + 1); });
		QObject::connect(ok, &QPushButton::clicked, &dialog, &QDialog::accept);
		slider->setValue((before + 2) / 5);
		show(slider->value());

		if (QScreen* screen = QGuiApplication::primaryScreen())
			dialog.setMinimumWidth(qMin(560, int(screen->availableGeometry().width() * 0.92)));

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
