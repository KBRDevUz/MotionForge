#include "ErrorDialog.hpp"
#include "UI/NativeDialogTheme.hpp"

#include <QApplication>
#include <QBoxLayout>
#include <QClipboard>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QFontDatabase>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QSysInfo>
#include <QUrl>

namespace CppProject
{
	ErrorDialog::ErrorDialog(const QString& error, const QString& logFile, QWidget* parent) : QDialog(parent)
	{
		setWindowTitle("MotionForge — application error");
		setWindowFlag(Qt::WindowContextHelpButtonHint, false);
		setWindowModality(Qt::ApplicationModal);
		resize(640, 570);
		setMinimumSize(420, 360);

		QString version = QCoreApplication::applicationVersion();
		if (version.isEmpty())
			version = MOTIONFORGE_VERSION;
		const QString details = error + "\n\nMotionForge " + version + "\n" +
			QSysInfo::prettyProductName() + " (" + QSysInfo::currentCpuArchitecture() + ")";
		const QString data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
		const QString recoveryFolder = data.isEmpty() ? QString() : QDir(data).filePath("MotionForge/Recovery");

		auto* layout = new QVBoxLayout(this);
		layout->setContentsMargins(20, 20, 20, 20);
		layout->setSpacing(12);
		auto* title = new QLabel("MotionForge stopped after an error", this);
		title->setObjectName("dialogTitle");
		title->setWordWrap(true);
		layout->addWidget(title);

		auto* textArea = new QPlainTextEdit(details, this);
		textArea->setObjectName("errorDetails");
		textArea->setReadOnly(true);
		textArea->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
		layout->addWidget(textArea, 1);

		auto* recovery = new QLabel("Previously completed recovery snapshots are kept. Restart MotionForge to check for available snapshots. Changes made after the latest successful snapshot may be missing. Keep the original project folder available for its assets.", this);
		recovery->setObjectName("recoveryExplanation");
		recovery->setWordWrap(true);
		layout->addWidget(recovery);

		auto* report = new QLabel("When reporting this error, include these details, the log, and the steps that caused it.", this);
		report->setObjectName("dialogSubtitle");
		report->setWordWrap(true);
		layout->addWidget(report);

		auto* status = new QLabel(this);
		status->setObjectName("actionStatus");
		status->setWordWrap(true);
		status->setTextInteractionFlags(Qt::TextSelectableByMouse);
		status->hide();
		auto openLocal = [status](const QString& path, bool folder)
		{
			const QFileInfo info(path);
			if (path.isEmpty() || !info.exists() || (folder && !info.isDir()))
				status->setText(path.isEmpty() ? "This location is unavailable because startup did not finish." :
					"This location has not been created or is no longer available:\n" + QDir::toNativeSeparators(path));
			else if (!QDesktopServices::openUrl(QUrl::fromLocalFile(info.absoluteFilePath())))
				status->setText("The system could not open this location. You can open it manually:\n" + QDir::toNativeSeparators(info.absoluteFilePath()));
			else
			{
				status->hide();
				return;
			}
			status->show();
		};

		auto* fileActions = new QHBoxLayout;
		auto* logButton = new QPushButton("View log", this);
		logButton->setObjectName("viewLogButton");
		logButton->setAutoDefault(false);
		logButton->setToolTip(logFile.isEmpty() ? "The log path is unavailable because startup did not finish" : QDir::toNativeSeparators(logFile));
		connect(logButton, &QPushButton::clicked, this, [openLocal, logFile] { openLocal(logFile, false); });
		fileActions->addWidget(logButton);
		auto* recoveryButton = new QPushButton("Recovery folder", this);
		recoveryButton->setObjectName("recoveryFolderButton");
		recoveryButton->setAutoDefault(false);
		recoveryButton->setToolTip(QDir::toNativeSeparators(recoveryFolder));
		connect(recoveryButton, &QPushButton::clicked, this, [openLocal, recoveryFolder] { openLocal(recoveryFolder, true); });
		fileActions->addWidget(recoveryButton);
		auto* issueButton = new QPushButton("Report an issue", this);
		issueButton->setObjectName("reportIssueButton");
		issueButton->setAutoDefault(false);
		connect(issueButton, &QPushButton::clicked, this, [status]
		{
			const QUrl issues("https://github.com/KBRDevUz/MotionForge/issues");
			if (!QDesktopServices::openUrl(issues))
			{
				status->setText("The browser could not be opened. Visit " + issues.toString());
				status->show();
			}
		});
		fileActions->addWidget(issueButton);
		layout->addLayout(fileActions);
		layout->addWidget(status);

		auto* exitActions = new QHBoxLayout;
		auto* copyButton = new QPushButton("Copy details", this);
		copyButton->setObjectName("copyDetailsButton");
		copyButton->setAutoDefault(false);
		connect(copyButton, &QPushButton::clicked, this, [details] { QApplication::clipboard()->setText(details); });
		exitActions->addWidget(copyButton);
		exitActions->addStretch();
		auto* closeButton = new QPushButton("Close MotionForge", this);
		closeButton->setObjectName("closeButton");
		closeButton->setDefault(true);
		connect(closeButton, &QPushButton::clicked, this, &QDialog::reject);
		exitActions->addWidget(closeButton);
		auto* restartButton = new QPushButton("Restart", this);
		restartButton->setObjectName("restartButton");
		restartButton->setAutoDefault(false);
		connect(restartButton, &QPushButton::clicked, this, [this]
		{
			restartRequested = true;
			accept();
		});
		exitActions->addWidget(restartButton);
		layout->addLayout(exitActions);

		// The renderer and generated application state may be incomplete or damaged
		MotionForge::Ui::ApplyDialogTheme(this, MotionForge::Ui::DialogTheme{});
	}

	void ErrorDialog::ShowRestartFailure(const QString& failure, const QString& originalError)
	{
		QMessageBox message(QMessageBox::Critical, "MotionForge could not restart",
			"The new MotionForge process could not be started. Open MotionForge manually to check for recovery snapshots.\n\n" + failure,
			QMessageBox::Close);
		message.setDetailedText("Original error:\n" + originalError + "\n\nApplication:\n" + QCoreApplication::applicationFilePath());
		MotionForge::Ui::ApplyDialogTheme(&message, MotionForge::Ui::DialogTheme{});
		message.exec();
	}
}
