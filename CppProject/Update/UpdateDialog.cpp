#include "UpdateDialog.hpp"
#include "UpdateNetwork.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include "../UI/LucideIcons.hpp"
#include <QPointer>
#include <QProgressBar>
#include <QProcess>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QThread>
#include <QTextBrowser>
#include <QTextDocument>
#include <QVariant>
#include <QTimer>
#include <QVBoxLayout>
#include <QStyle>
#include <atomic>
#include <memory>
#include <stdexcept>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <wincred.h>
#endif

namespace MotionForge::Updates
{
    namespace
    {
        QByteArray sessionToken;

        struct Preferences
        {
            bool beta = true;
            bool startup = false;
            QDateTime lastAttempt;
        };

        QString preferenceFile()
        {
            const auto folder = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
            return folder.isEmpty() ? QString() : QDir(folder).filePath("updates.ini");
        }

        Preferences preferences()
        {
            if (preferenceFile().isEmpty()) return {};
            QSettings settings(preferenceFile(), QSettings::IniFormat);
            Preferences result;
            result.beta = settings.value("channel", "beta").toString() == "beta";
            result.startup = settings.value("check_at_startup", false).toBool();
            result.lastAttempt = QDateTime::fromString(settings.value("last_attempt_utc").toString(), Qt::ISODate);
            return result;
        }

        bool savePreferences(const Preferences& value)
        {
            const auto filename = preferenceFile();
            if (filename.isEmpty() || !QDir().mkpath(QFileInfo(filename).absolutePath())) return false;
            QSettings settings(filename, QSettings::IniFormat);
            settings.setAtomicSyncRequired(true);
            settings.setValue("channel", value.beta ? "beta" : "stable");
            settings.setValue("check_at_startup", value.startup);
            settings.setValue("last_attempt_utc", value.lastAttempt.toUTC().toString(Qt::ISODate));
            settings.sync();
            return settings.status() == QSettings::NoError;
        }

        bool validToken(const QByteArray& token)
        {
            if (token.size() > 2048) return false;
            for (const auto c : token)
                if (uchar(c) < 33 || uchar(c) > 126) return false;
            return true;
        }

        QByteArray credential(bool* stored = nullptr)
        {
            if (stored) *stored = false;
#ifdef Q_OS_WIN
            PCREDENTIALW entry = nullptr;
            if (CredReadW(L"MotionForge/GitHub/KBRDevUz/MotionForge", CRED_TYPE_GENERIC, 0, &entry))
            {
                QByteArray result;
                if (entry->CredentialBlobSize <= 2048)
                    result = QByteArray(reinterpret_cast<const char*>(entry->CredentialBlob), int(entry->CredentialBlobSize));
                CredFree(entry);
                if (!result.isEmpty() && validToken(result))
                {
                    if (stored) *stored = true;
                    return result;
                }
            }
#endif
            return sessionToken;
        }

        bool saveCredential(const QByteArray& token, bool remember)
        {
            if (!validToken(token)) return false;
#ifdef Q_OS_WIN
            if (remember && !token.isEmpty())
            {
                CREDENTIALW entry{};
                entry.Type = CRED_TYPE_GENERIC;
                entry.TargetName = const_cast<wchar_t*>(L"MotionForge/GitHub/KBRDevUz/MotionForge");
                entry.UserName = const_cast<wchar_t*>(L"GitHub");
                entry.CredentialBlobSize = DWORD(token.size());
                entry.CredentialBlob = reinterpret_cast<LPBYTE>(const_cast<char*>(token.constData()));
                entry.Persist = CRED_PERSIST_LOCAL_MACHINE;
                if (!CredWriteW(&entry, 0)) return false;
            }
            else if (!CredDeleteW(L"MotionForge/GitHub/KBRDevUz/MotionForge", CRED_TYPE_GENERIC, 0) && GetLastError() != ERROR_NOT_FOUND)
                return false;
#else
            Q_UNUSED(remember)
#endif
            sessionToken = token;
            return true;
        }

        QLabel* paragraph(const QString& text, QWidget* parent)
        {
            auto* label = new QLabel(text, parent);
            label->setTextFormat(Qt::PlainText);
            label->setWordWrap(true);
            label->setTextInteractionFlags(Qt::TextSelectableByMouse);
            return label;
        }

        bool windowsX64()
        {
#if defined(Q_OS_WIN) && (defined(_M_X64) || defined(__x86_64__))
            return true;
#else
            return false;
#endif
        }

        class UpdateDialog final : public QDialog
        {
        public:
            UpdateDialog(const QString& currentVersion, const QString& installDirectory, bool saved, QWidget* parent)
                : QDialog(parent), client(this), version(currentVersion), currentDirectory(installDirectory), projectSaved(saved)
            {
                setWindowTitle("MotionForge updates");
                setMinimumWidth(520);
                auto* outer = new QVBoxLayout(this);
                outer->setContentsMargins(20, 20, 20, 16);
                outer->setSpacing(14);
                auto* heading = new QHBoxLayout;
                heading->setSpacing(12);
                auto* brand = new QLabel(this);
                brand->setPixmap(QApplication::windowIcon().pixmap(36, 36));
                heading->addWidget(brand, 0, Qt::AlignTop);
                auto* headingText = new QVBoxLayout;
                headingText->setSpacing(4);
                auto* title = paragraph("Updates", this);
                title->setObjectName("dialogTitle");
                headingText->addWidget(title);
                auto* subtitle = paragraph("Manage your version, release channel and verified downloads.", this);
                subtitle->setObjectName("dialogSubtitle");
                headingText->addWidget(subtitle);
                heading->addLayout(headingText, 1);
                outer->addLayout(heading);
                scroll = new QScrollArea(this);
                scroll->setWidgetResizable(true);
                scroll->setFrameShape(QFrame::NoFrame);
                auto* content = new QWidget(scroll);
                content->setObjectName("motionforgeDialogContent");
                auto* layout = new QVBoxLayout(content);
                layout->setContentsMargins(2, 10, 12, 10);
                layout->setSpacing(12);
                scroll->setWidget(content);
                outer->addWidget(scroll);
                const auto value = preferences();
                auto* summary = new QGroupBox("Version overview", content);
                auto* summaryLayout = new QVBoxLayout(summary);
                auto* versions = new QHBoxLayout;
                versions->setSpacing(16);
                auto* installedColumn = new QVBoxLayout;
                installedColumn->addWidget(paragraph("INSTALLED VERSION", summary));
                auto* installed = paragraph(version, summary);
                installed->setObjectName("dialogTitle");
                installedColumn->addWidget(installed);
                versions->addLayout(installedColumn, 1);
                auto* availableColumn = new QVBoxLayout;
                availableColumn->addWidget(paragraph("AVAILABLE VERSION", summary));
                availableVersion = paragraph("Not checked", summary);
                availableVersion->setObjectName("dialogTitle");
                availableColumn->addWidget(availableVersion);
                versions->addLayout(availableColumn, 1);
                summaryLayout->addLayout(versions);
                updateChannel = paragraph("", summary);
                updateChannel->setObjectName("dialogSubtitle");
                summaryLayout->addWidget(updateChannel);
                lastChecked = paragraph("", summary);
                lastChecked->setObjectName("dialogSubtitle");
                summaryLayout->addWidget(lastChecked);
                layout->addWidget(summary);
                auto* preferencesCard = new QGroupBox("Update preferences", content);
                auto* preferencesLayout = new QVBoxLayout(preferencesCard);
                preferencesLayout->setSpacing(10);
                auto* form = new QFormLayout;
                form->setRowWrapPolicy(QFormLayout::WrapLongRows);
                channel = new QComboBox(preferencesCard);
                channel->addItem("Stable — ordinary releases", false);
                channel->addItem("Beta — stable and prerelease builds", true);
                channel->setCurrentIndex(value.beta ? 1 : 0);
                form->addRow("Update channel", channel);
                preferencesLayout->addLayout(form);
                startup = new QCheckBox("Check for updates when MotionForge starts", preferencesCard);
                startup->setChecked(value.startup);
                preferencesLayout->addWidget(startup);
                preferencesLayout->addWidget(paragraph("Startup checks notify you. Downloads require your confirmation.", preferencesCard));
                layout->addWidget(preferencesCard);

                auto* access = new QGroupBox("Advanced: GitHub API token (optional)", this);
                auto* accessLayout = new QVBoxLayout(access);
                accessLayout->addWidget(paragraph("MotionForge releases are public; a token is not required. If GitHub API rate limits your connection, you can optionally supply a fine-grained read-only token. Do not enter a token unless needed.", access));
                token = new QLineEdit(access);
                token->setEchoMode(QLineEdit::Password);
                token->setMaxLength(2048);
                token->setPlaceholderText("Optional GitHub token (rate-limit fallback)");
                bool stored = false;
                token->setText(QString::fromUtf8(credential(&stored)));
                accessLayout->addWidget(token);
                remember = new QCheckBox("Remember in Windows Credential Manager for this account", access);
                remember->setChecked(stored);
#ifndef Q_OS_WIN
                remember->setChecked(false);
                remember->setEnabled(false);
                remember->setText("Tokens are kept only for this session on this operating system");
#endif
                accessLayout->addWidget(remember);
                auto* credentialButtons = new QHBoxLayout;
                saveToken = new QPushButton("Save access setting", access);
                saveToken->setProperty("mfIcon","save");
                forgetToken = new QPushButton("Forget token", access);
                forgetToken->setProperty("mfIcon","trash");
                credentialButtons->addWidget(saveToken);
                credentialButtons->addWidget(forgetToken);
                credentialButtons->addStretch();
                accessLayout->addLayout(credentialButtons);
                auto* accessToggle = new QPushButton("GitHub access settings", content);
                accessToggle->setProperty("mfIcon","arrow-right");
                accessToggle->setCheckable(true);
                accessToggle->setChecked(false);
                layout->addWidget(accessToggle);
                layout->addWidget(access);
                access->setVisible(false);
                connect(accessToggle, &QPushButton::toggled, access, &QWidget::setVisible);
                connect(accessToggle, &QPushButton::toggled, this, [this, accessToggle](bool expanded)
                {
                    accessToggle->setIcon(MotionForge::Ui::LineIcon(expanded ? "chevron-down" : "arrow-right", palette().color(QPalette::ButtonText)));
                });

                layout->addWidget(paragraph("Installed copies update in place through verified Windows Setup. Portable copies use a separate verified folder. Save your work and close other MotionForge windows before installation.", this));
                if (!projectSaved)
                    layout->addWidget(paragraph("Save the current project, close this window and reopen Updates to enable installation. You can still check for releases now.", this));
                if (!windowsX64())
                    layout->addWidget(paragraph("Automatic installation currently supports Windows x64. Release checks remain available on this system.", this));

                status = paragraph("Ready to check official GitHub releases. Beta includes alpha builds.", this);
                status->setObjectName("statusPanel");
                status->setMinimumHeight(56);
                outer->addWidget(status);
                progress = new QProgressBar(this);
                progress->setRange(0, 100);
                progress->setValue(0);
                progress->setFormat("%p%");
                progress->setVisible(false);
                outer->addWidget(progress);
                auto* actions = new QHBoxLayout;
                checkButton = new QPushButton("Check for updates", this);
                checkButton->setProperty("mfIcon","rotate-ccw");
                checkButton->setObjectName("primaryButton");
                checkButton->setMinimumHeight(40);
                releaseButton = new QPushButton("Release notes", this);
                releaseButton->setProperty("mfIcon","info");
                releaseButton->setEnabled(false);
                actions->addWidget(checkButton);
                actions->addWidget(releaseButton);
                actions->addStretch();
                outer->addLayout(actions);
                installButton = new QPushButton("Download and install update", this);
                installButton->setProperty("mfIcon","download");
                installButton->setObjectName("primaryButton");
                installButton->setMinimumHeight(42);
                installButton->setEnabled(false);
                outer->addWidget(installButton);
                auto* bottom = new QHBoxLayout;
                folderButton = new QPushButton("Open new version folder", this);
                folderButton->setProperty("mfIcon","folder-open");
                folderButton->setVisible(false);
                bottom->addWidget(folderButton);
                bottom->addStretch();
                closeButton = new QPushButton("Close", this);
                closeButton->setProperty("mfIcon","x");
                bottom->addWidget(closeButton);
                outer->addLayout(bottom);
                const auto screen = QGuiApplication::primaryScreen();
                const auto availableSize = screen ? screen->availableGeometry().size() : QSize(1024, 768);
                resize(std::min(700, availableSize.width() - 60), std::min(720, availableSize.height() - 80));

                connect(channel, qOverload<int>(&QComboBox::currentIndexChanged), this, [this]
                {
                    available.reset();
                    checkComplete = false;
                    checkError = false;
                    releaseButton->setEnabled(false);
                    installButton->setEnabled(false);
                    if (saveOptions()) showStatus("Channel saved. Check for updates to refresh available releases.");
                });
                connect(startup, &QCheckBox::toggled, this, [this] { saveOptions(); });
                connect(saveToken, &QPushButton::clicked, this, [this]
                {
                    const auto value = token->text().trimmed().toUtf8();
                    if (!validToken(value)) { showStatus("The token contains unsupported characters."); return; }
                    if (!saveCredential(value, remember->isChecked()))
                        showStatus("Could not save the credential. It was not written to a settings file. You can still check using the token in this field.");
                    else showStatus(remember->isChecked() && !value.isEmpty() ? "GitHub access saved in Windows Credential Manager." : "Access setting saved. The token is available only in this session.");
                });
                connect(forgetToken, &QPushButton::clicked, this, [this]
                {
                    if (saveCredential({}, false))
                    {
                        token->clear(); remember->setChecked(false);
                        showStatus("The saved GitHub token was removed.");
                    }
                    else showStatus("Windows could not remove the saved token. Remove MotionForge/GitHub/KBRDevUz/MotionForge from Credential Manager.");
                });
                connect(checkButton, &QPushButton::clicked, this, [this] { check(); });
                connect(releaseButton, &QPushButton::clicked, this, [this]
                {
                    if (!available || busy || !readAccess()) return;
                    // Fetch the Markdown from the exact selected tag, not mutable main.
                    const auto selected=*available;
                    setBusy(true);
                    showStatus("Reading tagged release notes...");
                    client.notes(selected, accessToken, [this, selected](const QString& markdown, const QString& error)
                    {
                        setBusy(false);
                        showStatus(error.isEmpty() ? "Showing release notes from " + selected.tag :
                            "Tagged changelog unavailable; showing GitHub release description if available.");
                        QDialog dialog(this);
                        dialog.setWindowTitle("MotionForge " + selected.version + " · Release notes");
                        QVBoxLayout layout(&dialog);
                        // Markdown is data. Do not render raw HTML or fetch embedded resources.
                        class SafeMarkdownView final : public QTextBrowser
                        {
                        public:
                            using QTextBrowser::QTextBrowser;
                        protected:
                            QVariant loadResource(int, const QUrl&) override { return {}; }
                        };
                        auto* view = new SafeMarkdownView(&dialog);
                        view->setOpenExternalLinks(false);
                        view->setOpenLinks(false);
                        const auto notes = markdown.isEmpty() ? QStringLiteral("No release notes returned by GitHub.") : markdown;
#if QT_CONFIG(textmarkdownreader)
                        QTextDocument::MarkdownFeatures features(QTextDocument::MarkdownDialectGitHub);
                        features.setFlag(QTextDocument::MarkdownNoHTML);
                        view->document()->setMarkdown(notes, features);
#else
                         // Non-release/custom Qt builds without MD4C retain safe, readable notes.
                         view->setPlainText(notes);
#endif
                        layout.addWidget(view);
                        auto* web = new QPushButton("View on GitHub", &dialog);
                        connect(web,&QPushButton::clicked,&dialog,[selected]{QDesktopServices::openUrl(releasePage(selected));});
                        layout.addWidget(web);
                        dialog.resize(700,520);
                        dialog.exec();
                    });
                });
                connect(installButton, &QPushButton::clicked, this, [this] { install(); });
                connect(folderButton, &QPushButton::clicked, this, [this]
                {
                    if (!installedDirectory.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(installedDirectory));
                });
                connect(closeButton, &QPushButton::clicked, this, [this] { reject(); });
                refreshOverview();
            }

            ~UpdateDialog() override
            {
                if (cancelled) cancelled->store(true);
                if (worker)
                {
                    worker->wait();
                    delete worker;
                    worker = nullptr;
                }
            }

        protected:
            void reject() override
            {
                if (worker)
                {
                    closeWhenFinished = true;
                    cancelled->store(true);
                    showStatus("Cancelling safely. The previous installation will be retained.");
                    closeButton->setEnabled(false);
                    return;
                }
                client.cancel();
                QDialog::reject();
            }

        private:
            void refreshOverview()
            {
                if (!availableVersion || !updateChannel || !lastChecked) return;
                const auto value = preferences();
                availableVersion->setText(available ? available->version :
                    checking ? "Checking…" : checkError ? "Check failed" :
                    checkComplete ? "No newer release" : "Not checked");
                updateChannel->setText(QString("Channel: ") + (channel->currentData().toBool() ? "Beta (includes Alpha)" : "Stable") +
                    (available ? " · Compatible package available" : ""));
                lastChecked->setText("Last check: " + (value.lastAttempt.isValid() ?
                    QLocale().toString(value.lastAttempt.toLocalTime(), QLocale::ShortFormat) : QString("Never")));
            }

            void showStatus(const QString& message)
            {
                status->setText(message);
                refreshOverview();
            }

            bool saveOptions(bool attempt = false)
            {
                auto value = preferences();
                value.beta = channel->currentData().toBool();
                value.startup = startup->isChecked();
                if (attempt) value.lastAttempt = QDateTime::currentDateTimeUtc();
                if (savePreferences(value)) return true;
                showStatus("Could not save update preferences. The selected channel applies to this window.");
                return false;
            }

            bool readAccess()
            {
                accessToken = token->text().trimmed().toUtf8();
                if (!validToken(accessToken)) { showStatus("The GitHub token contains unsupported characters."); return false; }
                sessionToken = accessToken;
                return true;
            }

            void setBusy(bool value)
            {
                busy = value;
                channel->setEnabled(!busy);
                startup->setEnabled(!busy);
                token->setEnabled(!busy);
#ifdef Q_OS_WIN
                remember->setEnabled(!busy);
#endif
                saveToken->setEnabled(!busy);
                forgetToken->setEnabled(!busy);
                checkButton->setEnabled(!busy);
                checkButton->setText(checking ? "Checking…" : "Check for updates");
                releaseButton->setEnabled(!busy && available.has_value());
                installButton->setEnabled(!busy && projectSaved && windowsX64() && available.has_value());
                folderButton->setEnabled(!busy);
                closeButton->setText(busy ? "Cancel" : "Close");
                progress->setVisible(busy);
            }

            void failed(const QString& message)
            {
                temporary.reset();
                setBusy(false);
                showStatus(message + "\nThe current installation and user files were retained.");
            }

            void check()
            {
                if (busy || !readAccess()) return;
                saveOptions(true);
                available.reset();
                checking = true;
                checkComplete = false;
                checkError = false;
                setBusy(true);
                progress->setRange(0, 0);
                showStatus("Checking GitHub releases...");
                client.check(version, channel->currentData().toBool(), accessToken,
                    [this](std::optional<Release> release, const QString& error)
                    {
                        available = release;
                        checking = false;
                        checkError = !error.isEmpty();
                        checkComplete = !checkError;
                        setBusy(false);
                        if (!error.isEmpty()) showStatus(error);
                        else if (!release) showStatus("No newer compatible " + QString(channel->currentData().toBool() ? "stable or beta" : "stable") + " Windows release is available. Releases without a complete verified package are not offered.");
                        else showStatus("Available: " + release->version + (release->beta ? " (beta channel)" : " (stable)") +
                            "\nDownload: " + QString::number(double(release->package.size) / (1024 * 1024), 'f', 1) + " MiB. Read the release notes before installing.");
                    });
            }

            void install()
            {
                if (busy || !available || !projectSaved || !windowsX64() || !readAccess()) return;
                if (QFileInfo::exists(QDir(currentDirectory).filePath("Uninstall.exe")) &&
                    QFileInfo::exists(QDir(currentDirectory).filePath("unins000.dat")))
                {
                    installSetup();
                    return;
                }
                const QString parent = QFileDialog::getExistingDirectory(this, "Choose the parent folder for the new version",
                    QFileInfo(currentDirectory).dir().absolutePath(), QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
                if (parent.isEmpty()) return;
                destinationParent = parent;
                selectedRelease = *available;
                setBusy(true);
                progress->setRange(0, 0);
                showStatus("Downloading and checking the release manifest...");
                client.manifest(selectedRelease, accessToken, [this](std::optional<Manifest> manifest, const QString& error)
                {
                    if (!error.isEmpty() || !manifest) { failed(error); return; }
                    selectedManifest = *manifest;
                    temporary = std::make_unique<QTemporaryDir>(QDir::temp().filePath("motionforge-download-XXXXXX"));
                    if (!temporary->isValid()) { failed("Cannot create a temporary download folder."); return; }
                    archivePath = QDir(temporary->path()).filePath("update.zip");
                    progress->setRange(0, 100);
                    progress->setValue(0);
                    showStatus("Downloading MotionForge " + selectedRelease.version + "...");
                    client.download(selectedRelease, selectedManifest, accessToken, archivePath,
                        [this](qint64 received, qint64 total)
                        {
                            progress->setValue(total > 0 ? int(received * 100 / total) : 0);
                        },
                        [this](const QString& downloadError)
                        {
                            if (!downloadError.isEmpty()) { failed(downloadError); return; }
                            installDownloaded();
                        });
                });
            }

            void installSetup()
            {
                selectedRelease = *available;
                setBusy(true);
                progress->setRange(0, 0);
                showStatus("Downloading verified Windows Setup manifest...");
                client.manifest(selectedRelease, accessToken, [this](std::optional<Manifest> manifest, const QString& error)
                {
                    if (!error.isEmpty() || !manifest) { failed(error); return; }
                    temporary = std::make_unique<QTemporaryDir>(QDir::temp().filePath("motionforge-setup-XXXXXX"));
                    if (!temporary->isValid()) { failed("Cannot create a temporary download folder."); return; }
                    const QString setupPath = QDir(temporary->path()).filePath(selectedRelease.setup.name);
                    progress->setRange(0, 100);
                    showStatus("Downloading and verifying Windows Setup...");
                    client.downloadSetup(selectedRelease, accessToken, setupPath,
                        [this](qint64 received, qint64 total) { progress->setValue(total > 0 ? int(received * 100 / total) : 0); },
                        [this, setupPath](const QString& downloadError)
                        {
                            if (!downloadError.isEmpty()) { failed(downloadError); return; }
                            if (QMessageBox::question(this, "MotionForge update",
                                "The verified Setup is ready. Save and close MotionForge before continuing in Setup. Your existing installation folder will be reused. Open Setup now?",
                                QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes)
                            { temporary.reset(); setBusy(false); showStatus("Installation cancelled."); return; }
                            if (!QProcess::startDetached(setupPath, QStringList{"/DIR=" + QDir::toNativeSeparators(currentDirectory), "/NORESTART"}, temporary->path()))
                            { failed("Could not start Windows Setup."); return; }
                            // Setup owns its own process. Keep the verified file available until it exits.
                            temporary->setAutoRemove(false);
                            temporary.reset();
                            setBusy(false);
                            showStatus("Verified Setup opened. Close MotionForge before proceeding. Setup will update your existing directory.");
                        });
                });
            }

            void installDownloaded()
            {
                cancelled = std::make_shared<std::atomic_bool>(false);
                struct Outcome { std::optional<InstallResult> result; QString error; };
                auto outcome = std::make_shared<Outcome>();
                InstallRequest request;
                request.archivePath = archivePath;
                request.currentDirectory = currentDirectory;
                request.destinationParent = destinationParent;
                request.manifest = selectedManifest;
                request.cancelled = [flag = cancelled] { return flag->load(); };
                request.progress = [this](const QString& message, int value)
                {
                    QMetaObject::invokeMethod(this, [this, message, value]
                    {
                        if (closeWhenFinished) return;
                        showStatus(message);
                        progress->setRange(0, value < 0 ? 0 : 100);
                        if (value >= 0) progress->setValue(value);
                    }, Qt::QueuedConnection);
                };
                worker = QThread::create([request, outcome]
                {
                    try { outcome->result = installSideBySide(request); }
                    catch (const std::exception& error) { outcome->error = QString::fromUtf8(error.what()); }
                });
                connect(worker, &QThread::finished, this, [this, outcome]
                {
                    worker->wait();
                    worker->deleteLater();
                    worker = nullptr;
                    temporary.reset();
                    if (closeWhenFinished) { QDialog::reject(); return; }
                    if (!outcome->result) { failed(outcome->error); return; }
                    const auto& result = *outcome->result;
                    installedDirectory = result.directory;
                    available.reset();
                    checkComplete = false;
                    setBusy(false);
                    folderButton->setVisible(true);
                    showStatus("MotionForge " + selectedManifest.version + " is ready in:\n" + QDir::toNativeSeparators(result.directory) +
                        "\n" + QString::number(result.copiedFiles) + " user files copied. " + QString::number(result.preservedConflicts.size()) +
                        " custom-file conflicts retained in UpdateRecovery.\nClose this MotionForge session when ready, then start MotionForge.exe in the new folder. Keep the previous folder until you have checked your projects and asset references.\n" + result.warnings.join('\n'));
                });
                worker->start();
            }

            GitHubClient client;
            QString version;
            QString currentDirectory;
            bool projectSaved = false;
            bool busy = false;
            bool checking = false;
            bool checkComplete = false;
            bool checkError = false;
            bool closeWhenFinished = false;
            QByteArray accessToken;
            std::optional<Release> available;
            Release selectedRelease;
            Manifest selectedManifest;
            QString destinationParent;
            QString archivePath;
            QString installedDirectory;
            std::unique_ptr<QTemporaryDir> temporary;
            std::shared_ptr<std::atomic_bool> cancelled;
            QThread* worker = nullptr;
            QComboBox* channel = nullptr;
            QCheckBox* startup = nullptr;
            QLineEdit* token = nullptr;
            QCheckBox* remember = nullptr;
            QPushButton* saveToken = nullptr;
            QPushButton* forgetToken = nullptr;
            QPushButton* checkButton = nullptr;
            QPushButton* releaseButton = nullptr;
            QPushButton* installButton = nullptr;
            QPushButton* folderButton = nullptr;
            QPushButton* closeButton = nullptr;
            QLabel* status = nullptr;
            QLabel* availableVersion = nullptr;
            QLabel* updateChannel = nullptr;
            QLabel* lastChecked = nullptr;
            QProgressBar* progress = nullptr;
            QScrollArea* scroll = nullptr;
        };
    }

    QDialog* createDialog(const QString& version, const QString& installationDirectory, bool projectSaved, QWidget* parent)
    {
        return new UpdateDialog(version, installationDirectory, projectSaved, parent);
    }

    void scheduleStartupCheck(const QString& version, std::function<void(const Release&)> available)
    {
        static bool scheduled = false;
        if (scheduled || !qApp) return;
        scheduled = true;
        QTimer::singleShot(15000, qApp, [version, available]
        {
            auto options = preferences();
            if (!options.startup) return;
            const auto now = QDateTime::currentDateTimeUtc();
            const auto seconds = options.lastAttempt.secsTo(now);
            if (options.lastAttempt.isValid() && seconds >= -300 && seconds < 12 * 60 * 60) return;
            options.lastAttempt = now;
            if (!savePreferences(options)) return;
            auto* client = new GitHubClient(qApp);
            client->check(version, options.beta, credential(),
                [client, available](std::optional<Release> release, const QString& error)
                {
                    client->deleteLater();
                    if (error.isEmpty() && release && preferences().startup) available(*release);
                });
        });
    }
}

