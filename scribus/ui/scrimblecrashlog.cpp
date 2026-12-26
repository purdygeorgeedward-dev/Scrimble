/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblecrashlog.cpp - start-up log and crash report on the phone (RESTART 2026-12-26)
    Based on android-port's ui/scrimblecrashlog.cpp (3c0378a, 814ff2a).
 ***************************************************************************/

#include "scrimblecrashlog.h"

#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDialog>
#include <QEvent>
#include <QFile>
#include <QFont>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QTouchEvent>
#include <QVBoxLayout>

#include <atomic>
#include <csignal>
#include <cstdio>
#include <cstring>

#if !defined(_WIN32)
#include <dlfcn.h>
#include <fcntl.h>
#include <ucontext.h>
#include <unistd.h>
#include <unwind.h>
#define SCRIMBLE_CRASHLOG_POSIX 1
#endif

#include "ui/scrimblephone.h"
#include "ui/scrimbleuiscale.h"

namespace
{
	QString g_lastRun;
	QtMessageHandler g_previousMessageHandler = nullptr;
	std::atomic<int> g_lines {0};
	const int maxLines = 4000; // keeps the file small if something writes without end
#ifdef SCRIMBLE_CRASHLOG_POSIX
	int g_fd = -1;
#endif

	// Writes one line to the log file at once (no buffer), so it is there even if the app hangs or is killed.
	void writeRaw(const char* text)
	{
#ifdef SCRIMBLE_CRASHLOG_POSIX
		if (g_fd < 0)
			return;
		size_t left = std::strlen(text);
		while (left > 0)
		{
			const ssize_t done = ::write(g_fd, text, left);
			if (done <= 0)
				return;
			text += done;
			left -= size_t(done);
		}
#else
		Q_UNUSED(text);
#endif
	}

	void addLine(const char* text)
	{
		if (g_lines.fetch_add(1) >= maxLines)
			return;
		char line[600];
		const QByteArray stamp = QTime::currentTime().toString(QStringLiteral("HH:mm:ss.zzz")).toLatin1();
		std::snprintf(line, sizeof(line), "%s %s\n", stamp.constData(), text);
		writeRaw(line);
	}

	void messageHandler(QtMsgType type, const QMessageLogContext& context, const QString& message)
	{
		// A message written while this one is being stored (on this thread) is only passed on, never stored,
		// so that the handler can never call itself without end (android-port 814ff2a).
		static thread_local bool busy = false;
		if (busy)
		{
			if (g_previousMessageHandler)
				g_previousMessageHandler(type, context, message);
			return;
		}
		busy = true;
		static const char* const kinds[] = { "debug", "warning", "critical", "fatal", "info" };
		const char* kind = (type >= 0 && type <= 4) ? kinds[type] : "message";
		// Font coverage notes come by the hundred at start-up and say nothing about a crash.
		if (!message.contains(QLatin1String("OpenType support missing")))
		{
			const QByteArray text = QString("%1: %2").arg(QLatin1String(kind), message.left(400)).toUtf8();
			addLine(text.constData());
		}
		busy = false;
		if (g_previousMessageHandler)
			g_previousMessageHandler(type, context, message);
	}

	// Notes every touch and press, with what received it, so the log shows the last thing touched.
	class TouchNoter : public QObject
	{
		public:
			explicit TouchNoter(QObject* parent) : QObject(parent) {}

		protected:
			bool eventFilter(QObject* watched, QEvent* event) override
			{
				const QEvent::Type t = event->type();
				if (t == QEvent::TouchBegin || t == QEvent::MouseButtonPress || t == QEvent::MouseButtonRelease || t == QEvent::TouchEnd)
				{
					// Only where the event first arrives at a window, so each touch is noted once.
					if (watched->isWindowType())
					{
						QString where = QString::fromLatin1(watched->metaObject()->className());
						if (!watched->objectName().isEmpty())
							where += QLatin1Char(' ') + watched->objectName();
						QString pos;
						if (auto* pe = dynamic_cast<QPointerEvent*>(event))
						{
							if (pe->pointCount() > 0)
							{
								const QPointF p = pe->point(0).position();
								pos = QString("%1,%2").arg(int(p.x())).arg(int(p.y()));
							}
						}
						static const char* const names[] = { "touch begin", "press", "release", "touch end" };
						const int i = (t == QEvent::TouchBegin) ? 0 : (t == QEvent::MouseButtonPress) ? 1 : (t == QEvent::MouseButtonRelease) ? 2 : 3;
						const QByteArray text = QString("%1 at %2 on %3").arg(QLatin1String(names[i]), pos, where).toUtf8();
						addLine(text.constData());
					}
				}
				return false;
			}
	};

#ifdef SCRIMBLE_CRASHLOG_POSIX
	struct sigaction g_previousAction[NSIG];
	char g_altStack[64 * 1024];

	// "#3 libscribus_arm64-v8a.so +0x12ab34 (_ZN11ScribusView...+0x40)"
	void writeFrame(int index, uintptr_t pc)
	{
		char line[700];
		Dl_info info;
		std::memset(&info, 0, sizeof(info));
		if (pc != 0 && dladdr(reinterpret_cast<void*>(pc), &info) != 0 && info.dli_fname != nullptr)
		{
			const char* name = std::strrchr(info.dli_fname, '/');
			name = name ? name + 1 : info.dli_fname;
			const uintptr_t offset = pc - reinterpret_cast<uintptr_t>(info.dli_fbase);
			if (info.dli_sname != nullptr)
				std::snprintf(line, sizeof(line), "#%d %s +0x%lx (%s+0x%lx)\n", index, name, (unsigned long) offset,
							  info.dli_sname, (unsigned long) (pc - reinterpret_cast<uintptr_t>(info.dli_saddr)));
			else
				std::snprintf(line, sizeof(line), "#%d %s +0x%lx\n", index, name, (unsigned long) offset);
		}
		else
			std::snprintf(line, sizeof(line), "#%d 0x%lx\n", index, (unsigned long) pc);
		writeRaw(line);
	}

	struct Unwound
	{
		uintptr_t pcs[48];
		int count {0};
	};

	_Unwind_Reason_Code unwindStep(struct _Unwind_Context* context, void* arg)
	{
		auto* unwound = static_cast<Unwound*>(arg);
		const uintptr_t pc = _Unwind_GetIP(context);
		if (pc != 0)
			unwound->pcs[unwound->count++] = pc;
		return unwound->count >= 48 ? _URC_END_OF_STACK : _URC_NO_REASON;
	}

	const char* signalName(int sig)
	{
		switch (sig)
		{
			case SIGSEGV: return "SIGSEGV (bad memory access)";
			case SIGBUS: return "SIGBUS (bad memory access)";
			case SIGFPE: return "SIGFPE (arithmetic)";
			case SIGILL: return "SIGILL (illegal instruction)";
			case SIGABRT: return "SIGABRT (abort)";
			default: return "signal";
		}
	}

	void crashHandler(int sig, siginfo_t* info, void* contextPtr)
	{
		static std::atomic<int> entered {0};
		if (entered.fetch_add(1) == 0 && g_fd >= 0)
		{
			char line[400];
			std::snprintf(line, sizeof(line), "\n=== CRASH: %s, code %d, address %p ===\nWhere it crashed:\n",
						  signalName(sig), info ? info->si_code : 0, info ? info->si_addr : nullptr);
			writeRaw(line);
			int index = 0;
			// The instruction that failed and its caller, from the processor's registers.
#if defined(__aarch64__)
			if (contextPtr)
			{
				const auto* uc = static_cast<const ucontext_t*>(contextPtr);
				writeFrame(index++, uintptr_t(uc->uc_mcontext.pc));
				writeFrame(index++, uintptr_t(uc->uc_mcontext.regs[30]));
			}
#elif defined(__x86_64__) && defined(REG_RIP)
			if (contextPtr)
			{
				const auto* uc = static_cast<const ucontext_t*>(contextPtr);
				writeFrame(index++, uintptr_t(uc->uc_mcontext.gregs[REG_RIP]));
			}
#else
			Q_UNUSED(contextPtr);
#endif
			writeRaw("Calls:\n");
			Unwound unwound;
			_Unwind_Backtrace(unwindStep, &unwound);
			for (int i = 0; i < unwound.count; ++i)
				writeFrame(index++, unwound.pcs[i]);
			writeRaw("=== end of crash report ===\n");
		}
		// Then Scribus's own crash handling (its message and emergency save), as before.
		const struct sigaction& previous = g_previousAction[sig];
		if ((previous.sa_flags & SA_SIGINFO) && previous.sa_sigaction)
			previous.sa_sigaction(sig, info, contextPtr);
		else if (previous.sa_handler != SIG_DFL && previous.sa_handler != SIG_IGN && previous.sa_handler != nullptr)
			previous.sa_handler(sig);
		else
		{
			::signal(sig, SIG_DFL);
			::raise(sig);
		}
	}

	void installSignalHandlers()
	{
		stack_t stack;
		std::memset(&stack, 0, sizeof(stack));
		stack.ss_sp = g_altStack;
		stack.ss_size = sizeof(g_altStack);
		::sigaltstack(&stack, nullptr);
		const int crashSignals[] = { SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT };
		for (int sig : crashSignals)
		{
			struct sigaction action;
			std::memset(&action, 0, sizeof(action));
			action.sa_sigaction = crashHandler;
			action.sa_flags = SA_SIGINFO | SA_ONSTACK;
			sigemptyset(&action.sa_mask);
			::sigaction(sig, &action, &g_previousAction[sig]);
		}
	}
#endif
}

namespace ScrimbleCrashLog
{

void install()
{
	if (!ScrimblePhone::isPhone())
		return;
	const QString path = ScrimbleUiScale::writableFolder() + QStringLiteral("scrimble_log.txt");
	// The last run's log: kept for showLastRun(), and as scrimble_log.previous.txt.
	QFile last(path);
	if (last.exists() && last.open(QIODevice::ReadOnly))
	{
		g_lastRun = QString::fromUtf8(last.readAll());
		last.close();
		const QString previous = ScrimbleUiScale::writableFolder() + QStringLiteral("scrimble_log.previous.txt");
		QFile::remove(previous);
		QFile::rename(path, previous);
	}
#ifdef SCRIMBLE_CRASHLOG_POSIX
	const QByteArray native = QFile::encodeName(path);
	g_fd = ::open(native.constData(), O_WRONLY | O_CREAT | O_TRUNC | O_APPEND, 0644);
#endif
	const QByteArray first = QString("Scrimble log, %1, version %2")
		.arg(QDateTime::currentDateTime().toString(Qt::ISODate), QCoreApplication::applicationVersion()).toUtf8();
	addLine(first.constData());
	g_previousMessageHandler = qInstallMessageHandler(messageHandler);
	if (qApp != nullptr)
		qApp->installEventFilter(new TouchNoter(qApp));
#ifdef SCRIMBLE_CRASHLOG_POSIX
	installSignalHandlers();
#endif
}

void showLastRun()
{
	if (!ScrimblePhone::isPhone() || g_lastRun.isEmpty())
		return;
	note(QStringLiteral("showing the last run's log"));
	QDialog dialog;
	dialog.setObjectName(QStringLiteral("ScrimbleLastRunLog"));
	// Closing it must not count as the last window closing: the main window is not there yet.
	dialog.setAttribute(Qt::WA_QuitOnClose, false);
	dialog.setWindowTitle(QCoreApplication::translate("ScrimbleCrashLog", "Last run"));
	// Large and high in contrast, as the start-up scale box.
	dialog.setStyleSheet(QStringLiteral(
		"QDialog { background: #404040; }"
		"QLabel { color: #ffffff; font-size: 16pt; }"
		"QPlainTextEdit { color: #ffffff; background: #262626; font-size: 10pt; }"
		"QPushButton { color: #ffffff; background: #5f5f5f; border: 1px solid #b0b0b0; border-radius: 6px;"
		" font-size: 16pt; min-height: 40px; padding: 0 14px; }"
		"QPushButton#copy { background: #1473e6; border-color: #1473e6; }"));
	auto* layout = new QVBoxLayout(&dialog);
	const bool crashed = g_lastRun.contains(QLatin1String("=== CRASH"));
	auto* title = new QLabel(crashed
		? QCoreApplication::translate("ScrimbleCrashLog", "Scrimble crashed last time. Copy this log and paste it into the chat.")
		: QCoreApplication::translate("ScrimbleCrashLog", "Log of the last run. Copy it and paste it into the chat."), &dialog);
	title->setWordWrap(true);
	layout->addWidget(title);
	auto* text = new QPlainTextEdit(g_lastRun, &dialog);
	text->setReadOnly(true);
	text->setLineWrapMode(QPlainTextEdit::WidgetWidth);
	QFont mono(QStringLiteral("monospace"));
	mono.setStyleHint(QFont::Monospace);
	text->setFont(mono);
	layout->addWidget(text, 1);
	auto* row = new QHBoxLayout();
	auto* copy = new QPushButton(QCoreApplication::translate("ScrimbleCrashLog", "Copy"), &dialog);
	copy->setObjectName(QStringLiteral("copy"));
	auto* close = new QPushButton(QCoreApplication::translate("ScrimbleCrashLog", "Close"), &dialog);
	row->addWidget(copy);
	row->addStretch(1);
	row->addWidget(close);
	layout->addLayout(row);
	const QString report = g_lastRun;
	QObject::connect(copy, &QPushButton::clicked, &dialog, [report, copy]() {
		QGuiApplication::clipboard()->setText(report);
		copy->setText(QCoreApplication::translate("ScrimbleCrashLog", "Copied"));
	});
	QObject::connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
	if (QScreen* screen = QGuiApplication::primaryScreen())
		dialog.setGeometry(screen->availableGeometry());
	g_lastRun.clear();
	dialog.exec();
	note(QStringLiteral("last run's log closed"));
}

void note(const QString& line)
{
	const QByteArray text = (QStringLiteral("STEP ") + line.left(400)).toUtf8();
	addLine(text.constData());
}

} // namespace ScrimbleCrashLog
