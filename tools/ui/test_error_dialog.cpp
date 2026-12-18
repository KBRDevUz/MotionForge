// Compiled with actual ErrorDialog.cpp and extracted production AppHandler control flow
// The OS URL/process boundaries are recorded so this test never opens external apps
#include "ErrorDialog.hpp"

#include <QApplication>
#include <QBasicTimer>
#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QUrl>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <iostream>

static int assertions = 0;
static void check(bool passed, const char* description)
{
	if (!passed) { std::cerr << "FAIL: " << description << std::endl; std::exit(2); }
	++assertions;
}

static QList<QUrl> openedUrls;
static bool openUrlSucceeds = true;

// Override the shared Qt desktop launcher only at this external-system boundary
bool QDesktopServices::openUrl(const QUrl& url)
{
	openedUrls.append(url);
	return openUrlSucceeds;
}

static std::atomic<bool> workerFinished{true};
static bool waitForWorker = false, cacheDrained = false, handlerDestroyed = false;
static bool nextRestart = false, launchSucceeds = true;
static int launches = 0, submittedFrames = 0;
static QString launchedProgram, launchedDirectory;
static QStringList launchedArguments;

class RecordingProcess
{
public:
	void setProgram(const QString& value) { launchedProgram = value; }
	void setArguments(const QStringList& value) { launchedArguments = value; }
	void setWorkingDirectory(const QString& value) { launchedDirectory = value; }
	bool startDetached()
	{
		check(workerFinished && cacheDrained && !handlerDestroyed, "restart occurs after workers and cache drain while native callbacks retain their handler");
		++launches;
		return launchSucceeds;
	}
	QString errorString() const { return "simulated native launch failure"; }
};

namespace CppProject
{
	struct WidgetState { bool widgetRender = true; };
	struct AppWindow : QWidget { WidgetState* glWidget = nullptr; };
	struct AppHandler
	{
		AppHandler(int&, char*[])
		{
			fatalExit = true;
			restartRequested = nextRestart;
			fatalError = "original fatal error";
			cacheDrained = handlerDestroyed = false;
			if (waitForWorker)
			{
				workerFinished = false;
				auto* thread = QThread::create([] { QThread::msleep(10); workerFinished = true; });
				threads.append(thread);
				thread->start();
			}
		}
		~AppHandler() { handlerDestroyed = true; }
		int Run();
		bool duplicateLaunch=false;
		void ReleaseSingleInstance() { check(workerFinished && cacheDrained, "single-instance lock is released after shutdown"); }
		void HandleFatalError(const QString& error);
		void FatalFrameProbe();
		bool fatalExit = false, eventLoopRunning = false, restartRequested = false, blocked = false, headless = false;
		QString fatalError, diagnosticLogPath;
		QBasicTimer stepTimer;
		QVector<QThread*> threads;
		QVector<AppWindow*> windows;
		AppWindow* mainWindow = nullptr;
	};
	void PackCacheFinishWrites()
	{
		check(workerFinished, "cache drain runs after producer threads finish");
		cacheDrained = true;
	}
}

// Written by test_error_flow.py directly from production method bodies
#include "error_flow_production.inc"

static QPushButton* button(QDialog& dialog, const char* name)
{
	auto* found = dialog.findChild<QPushButton*>(name);
	check(found != nullptr, "requested dialog action exists");
	return found;
}

int main(int argc, char* argv[])
{
	// This path must work without constructing a QWidget or entering exec()
	{
		CppProject::AppHandler handler(argc, argv);
		handler.HandleFatalError("early startup error");
		check(handler.fatalExit && !handler.restartRequested, "pre-QApplication failure records a non-restarting fatal exit");
		check(handler.Run() == 1 && cacheDrained, "pre-QApplication Run returns failure after normal cleanup");
	}

	QTemporaryDir folder;
	check(folder.isValid(), "temporary test directory exists");
	qputenv("XDG_DATA_HOME", folder.path().toUtf8());
	QApplication application(argc, argv);
	application.setQuitOnLastWindowClosed(false);
	application.setApplicationName("MotionForge");
	application.setApplicationVersion("9.8.7-native-test");
	const QString error = "Original <literal> error\nsecond line";
	const QString logPath = folder.path() + "/log with spaces.txt";
	QFile log(logPath);
	check(log.open(QIODevice::WriteOnly), "test log opens");
	log.write("test log");
	log.close();
	const QString recoveryPath = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/MotionForge/Recovery";
	check(QDir().mkpath(recoveryPath), "test recovery folder exists");

	CppProject::ErrorDialog dialog(error, logPath);
	auto* details = dialog.findChild<QPlainTextEdit*>("errorDetails");
	check(details && details->toPlainText().startsWith(error), "original error remains literal, readable text");
	check(details->toPlainText().contains("MotionForge 9.8.7-native-test"), "version comes from Qt application metadata");
	check(dialog.property("motionforgeThemeApplied").toBool(), "native fallback theme is applied without generated GML");
	auto* explanation = dialog.findChild<QLabel*>("recoveryExplanation");
	check(explanation && explanation->text().contains("may be missing") && explanation->text().contains("snapshots are kept"), "recovery text distinguishes retained snapshots from newer changes");
	button(dialog, "viewLogButton")->click();
	check(openedUrls.last().isLocalFile() && openedUrls.last().toLocalFile() == logPath, "log opens as an escaped local file URL");
	button(dialog, "recoveryFolderButton")->click();
	check(openedUrls.last().isLocalFile() && openedUrls.last().toLocalFile() == recoveryPath, "recovery action targets the native per-user store");
	button(dialog, "reportIssueButton")->click();
	check(openedUrls.last() == QUrl("https://github.com/KBRDevUz/MotionForge/issues"), "report action targets the project issue tracker");
	button(dialog, "copyDetailsButton")->click();
	check(application.clipboard()->text() == details->toPlainText(), "copy preserves complete original diagnostics");
	openUrlSucceeds = false;
	button(dialog, "viewLogButton")->click();
	check(!dialog.findChild<QLabel*>("actionStatus")->isHidden(), "failed local opening is explained in the same dialog");
	openUrlSucceeds = true;

	CppProject::ErrorDialog missing(error, QString());
	const int urlCount = openedUrls.size();
	button(missing, "viewLogButton")->click();
	check(openedUrls.size() == urlCount && missing.findChild<QLabel*>("actionStatus")->text().contains("startup"), "missing startup log path does not launch an arbitrary URL");

	QTimer::singleShot(0, [&] { button(dialog, "restartButton")->click(); });
	check(dialog.exec() == QDialog::Accepted && dialog.RestartRequested(), "Restart records a native request and closes the dialog");
	check(launches == 0, "dialog does not spawn a new process");
	CppProject::ErrorDialog closeDialog(error, logPath);
	QTimer::singleShot(0, [&] { button(closeDialog, "closeButton")->click(); });
	check(closeDialog.exec() == QDialog::Rejected && !closeDialog.RestartRequested(), "Close exits without requesting restart");
	CppProject::ErrorDialog xDialog(error, logPath);
	QTimer::singleShot(0, &xDialog, &QDialog::close);
	check(xDialog.exec() == QDialog::Rejected && !xDialog.RestartRequested(), "window close exits without requesting restart");

	// A failed startup with QApplication already present has not entered Run yet
	{
		CppProject::AppHandler handler(argc, argv);
		CppProject::AppWindow window;
		CppProject::WidgetState renderState;
		window.glWidget = &renderState;
		handler.mainWindow = &window;
		handler.windows.append(&window);
		handler.stepTimer.start(10000, &application);
		QTimer::singleShot(0, [&]
		{
			for (QWidget* widget : application.topLevelWidgets())
				if (auto* errorDialog = dynamic_cast<CppProject::ErrorDialog*>(widget))
					if (errorDialog->isVisible()) button(*errorDialog, "restartButton")->click();
		});
		handler.HandleFatalError(error);
		check(handler.restartRequested && handler.fatalError == error, "native handler records the user's restart request and original error");
		check(!handler.stepTimer.isActive() && !window.updatesEnabled() && !renderState.widgetRender, "fatal handler stops scheduling and background rendering before its modal loop");
		check(handler.Run() == 1 && !handler.eventLoopRunning, "failed startup with QApplication does not enter a fresh main loop");
		bool startupFailureShown = false;
		QTimer::singleShot(0, [&]
		{
			for (QWidget* widget : application.topLevelWidgets())
				if (auto* message = qobject_cast<QMessageBox*>(widget))
				{
					startupFailureShown = message->detailedText().contains(error);
					message->accept();
				}
		});
		CppProject::ErrorDialog::ShowRestartFailure("startup launch failure", error);
		check(startupFailureShown, "a startup exit request does not suppress the launch-failure dialog");
	}

	// Execute the exact fatal-frame catch; anything after it must remain unreachable
	{
		CppProject::AppHandler handler(argc, argv);
		handler.headless = true;
		handler.fatalExit = false;
		QTimer::singleShot(0, [&] { handler.FatalFrameProbe(); });
		check(handler.Run() == 1 && !handler.eventLoopRunning, "runtime fatal stops the active application loop");
		check(handler.fatalExit && submittedFrames == 0, "fatal frame catch returns before submission or scheduling");
	}

	// Run real Qt workers through the exact production Run/main bodies
	waitForWorker = true;
	nextRestart = true;
	char name[] = "MotionForge";
	char stale[] = "--open";
	char oldFile[] = "old-project.prisma";
	char* oldArgs[] = { name, stale, oldFile };
	check(motionforge_test_main(3, oldArgs) == 1, "successful restart preserves original failed-session exit code");
	check(handlerDestroyed, "handler is destroyed after the launch attempt");
	check(launches == 1 && launchedArguments.isEmpty(), "restart omits all stale command-line arguments");
	check(launchedProgram == QCoreApplication::applicationFilePath(), "restart uses the current executable");
	check(launchedDirectory == QCoreApplication::applicationDirPath(), "restart uses the current application directory");
	nextRestart = false;
	check(motionforge_test_main(3, oldArgs) == 1 && launches == 1, "Close joins workers and never launches a new instance");

	nextRestart = true;
	launchSucceeds = false;
	bool failureShown = false;
	QTimer::singleShot(0, [&]
	{
		for (QWidget* widget : application.topLevelWidgets())
			if (auto* message = qobject_cast<QMessageBox*>(widget))
			{
				failureShown = message->windowTitle().contains("could not restart") &&
					message->text().contains("simulated native launch failure") &&
					message->detailedText().contains("original fatal error");
				message->accept();
			}
	});
	check(motionforge_test_main(3, oldArgs) == 1 && failureShown, "failed launch explains the failure and retains the original error");
	std::cout << "PASS: " << assertions << " native error-dialog and production shutdown/restart checks\n";
	return 0;
}

