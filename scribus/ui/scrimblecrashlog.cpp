/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
/***************************************************************************
    scrimblecrashlog.cpp - a crash report on the phone (2026-12-25)
 ***************************************************************************/

#include "scrimblecrashlog.h"

#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QTimer>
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

#include "ui/scrimbleuiscale.h"
#include "ui/scrimbleworkspace.h"

namespace
{
	// The last events, oldest overwritten first. Plain arrays, so that the crash handler can read them.
	// Two of them: what was touched (and other notes), and the messages Qt and Scribus wrote, so that a burst of
	// messages does not push the touches out.
	const int logLines = 40;
	const int logLineSize = 240;
	struct Ring
	{
		char lines[logLines][logLineSize];
		std::atomic<int> next {0};
	};
	Ring g_events;
	Ring g_messages;

	char g_reportPath[1024] = { 0 };
	QString g_previousReport;
	QtMessageHandler g_previousMessageHandler = nullptr;

	void addLine(Ring& ring, const char* text)
	{
		const int slot = ring.next.fetch_add(1) % logLines;
		const QByteArray stamp = QTime::currentTime().toString(QStringLiteral("HH:mm:ss.zzz")).toLatin1();
		std::snprintf(ring.lines[slot], logLineSize, "%s %s", stamp.constData(), text);
	}

	void messageHandler(QtMsgType type, const QMessageLogContext& context, const QString& message)
	{
		// 2026-12-26: a message written while this one is being stored (on this thread) is only passed on, never
		// stored, so that the handler can never call itself without end.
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
			const QByteArray text = QString("%1: %2").arg(QLatin1String(kind), message.left(200)).toUtf8();
			addLine(g_messages, text.constData());
		}
		busy = false;
		if (g_previousMessageHandler)
			g_previousMessageHandler(type, context, message);
	}

#ifdef SCRIMBLE_CRASHLOG_POSIX
	struct sigaction g_previousAction[NSIG];
	char g_altStack[64 * 1024];

	void writeText(int fd, const char* text)
	{
		size_t left = std::strlen(text);
		while (left > 0)
		{
			const ssize_t done = ::write(fd, text, left);
			if (done <= 0)
				return;
			text += done;
			left -= size_t(done);
		}
	}

	// "#3 libscribus_arm64-v8a.so +0x12ab34 (_ZN11ScribusView...+0x40)"
	void writeFrame(int fd, int index, uintptr_t pc)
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
		writeText(fd, line);
	}

	void writeRing(int fd, const Ring& ring)
	{
		const int next = ring.next.load();
		for (int i = qMax(0, next - logLines); i < next; ++i)
		{
			writeText(fd, ring.lines[i % logLines]);
			writeText(fd, "\n");
		}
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
		if (entered.fetch_add(1) == 0 && g_reportPath[0] != 0)
		{
			const int fd = ::open(g_reportPath, O_WRONLY | O_CREAT | O_TRUNC, 0644);
			if (fd >= 0)
			{
				char line[400];
				std::snprintf(line, sizeof(line), "Scrimble crash report\n%s, code %d, address %p\n\nWhere it crashed:\n",
							  signalName(sig), info ? info->si_code : 0, info ? info->si_addr : nullptr);
				writeText(fd, line);
				int index = 0;
				// The instruction that failed and its caller, from the processor's registers.
#if defined(__aarch64__)
				if (contextPtr)
				{
					const auto* uc = static_cast<const ucontext_t*>(contextPtr);
					writeFrame(fd, index++, uintptr_t(uc->uc_mcontext.pc));
					writeFrame(fd, index++, uintptr_t(uc->uc_mcontext.regs[30]));
				}
#elif defined(__x86_64__) && defined(REG_RIP)
				if (contextPtr)
				{
					const auto* uc = static_cast<const ucontext_t*>(contextPtr);
					writeFrame(fd, index++, uintptr_t(uc->uc_mcontext.gregs[REG_RIP]));
				}
#else
				Q_UNUSED(contextPtr);
#endif
				writeText(fd, "Calls:\n");
				Unwound unwound;
				_Unwind_Backtrace(unwindStep, &unwound);
				for (int i = 0; i < unwound.count; ++i)
					writeFrame(fd, index++, unwound.pcs[i]);
				writeText(fd, "\nLast touches and notes (oldest first):\n");
				writeRing(fd, g_events);
				writeText(fd, "\nLast messages (oldest first):\n");
				writeRing(fd, g_messages);
				::close(fd);
			}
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

	void showPreviousReport()
	{
		if (g_previousReport.isEmpty())
			return;
		QDialog dialog(QApplication::activeWindow()); // none yet at start-up (2026-12-26)
		dialog.setObjectName(QStringLiteral("ScrimbleCrashReport"));
		dialog.setWindowTitle(QCoreApplication::translate("ScrimbleCrashLog", "Crash report"));
		// Large and high in contrast, as the start-up scale box.
		dialog.setStyleSheet(QStringLiteral(
			"QDialog { background: #404040; }"
			"QLabel { color: #ffffff; font-size: 16pt; }"
			"QPlainTextEdit { color: #ffffff; background: #262626; font-size: 11pt; }"
			"QPushButton { color: #ffffff; background: #5f5f5f; border: 1px solid #b0b0b0; border-radius: 6px;"
			" font-size: 16pt; min-height: 40px; padding: 0 14px; }"
			"QPushButton#copy { background: #1473e6; border-color: #1473e6; }"));
		auto* layout = new QVBoxLayout(&dialog);
		auto* title = new QLabel(QCoreApplication::translate("ScrimbleCrashLog",
			"Scrimble closed unexpectedly last time. Copy this report and paste it into the chat."), &dialog);
		title->setWordWrap(true);
		layout->addWidget(title);
		auto* text = new QPlainTextEdit(g_previousReport, &dialog);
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
		const QString report = g_previousReport;
		QObject::connect(copy, &QPushButton::clicked, &dialog, [report, copy]() {
			QGuiApplication::clipboard()->setText(report);
			copy->setText(QCoreApplication::translate("ScrimbleCrashLog", "Copied"));
		});
		QObject::connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
		if (QScreen* screen = QGuiApplication::primaryScreen())
			dialog.setGeometry(screen->availableGeometry());
		g_previousReport.clear();
		dialog.exec();
	}
}

namespace ScrimbleCrashLog
{

void install()
{
	if (!ScrimbleWorkspace::isPhone())
		return;
	// const QString path = QDir::homePath() + QStringLiteral("/scrimble_crash.txt");   (until 2026-12-26: not writable
	// on Android, so no report was ever kept)
	const QString path = ScrimbleUiScale::writableFolder() + QStringLiteral("scrimble_crash.txt");
	// The report the last run left: kept as the previous one, and shown at once (below).
	QFile last(path);
	if (last.exists() && last.open(QIODevice::ReadOnly))
	{
		g_previousReport = QString::fromUtf8(last.readAll());
		last.close();
		QFile::remove(path + QStringLiteral(".previous"));
		QFile::rename(path, path + QStringLiteral(".previous"));
	}
	const QByteArray native = QFile::encodeName(path);
	std::snprintf(g_reportPath, sizeof(g_reportPath), "%s", native.constData());
	addLine(g_events, "Scrimble started");
	g_previousMessageHandler = qInstallMessageHandler(messageHandler);
#ifdef SCRIMBLE_CRASHLOG_POSIX
	installSignalHandlers();
#endif
	// 2026-12-26: shown at once, before the scale box and the main window. Build 12 crashed on every start just after
	// its main window appeared, so a report waiting for the main window would never be seen. Until 2026-12-26:
	// if (!g_previousReport.isEmpty())
	// {
	// 	// Once the main window is up and nothing else (the start-up scale box) is open.
	// 	auto* wait = new QTimer(qApp);
	// 	wait->setInterval(1000);
	// 	QObject::connect(wait, &QTimer::timeout, qApp, [wait]() {
	// 		if (QApplication::activeModalWidget() != nullptr || QApplication::activePopupWidget() != nullptr)
	// 			return;
	// 		bool mainWindowUp = false;
	// 		const auto windows = QApplication::topLevelWidgets();
	// 		for (const QWidget* w : windows)
	// 			mainWindowUp = mainWindowUp || (w->isVisible() && w->inherits("ScribusMainWindow"));
	// 		if (!mainWindowUp)
	// 			return;
	// 		wait->stop();
	// 		wait->deleteLater();
	// 		showPreviousReport();
	// 	});
	// 	wait->start();
	// }
	if (!g_previousReport.isEmpty())
		showPreviousReport();
}

void note(const QString& line)
{
	const QByteArray text = line.left(220).toUtf8();
	addLine(g_events, text.constData());
}

} // namespace ScrimbleCrashLog
