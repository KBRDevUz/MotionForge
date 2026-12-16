#include "Generated/Scripts.hpp"
#include "AppHandler.hpp"
#include "Asset/Buffer.hpp"
#include "../Recovery/RecoveryStore.hpp"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QSettings>
#include <QMessageBox>
#include <QProgressDialog>
#include <QStandardPaths>
#include <QTimer>
#include <QUuid>
#include <algorithm>
#include <atomic>
#include <exception>
#include <thread>

namespace CppProject
{
    namespace
    {
        QString& recoveryError()
        {
            static QString error;
            return error;
        }

        bool& snapshotWritten()
        {
            static bool written = false;
            return written;
        }

        MotionForge::Recovery::Store recoveryStore()
        {
            static const QString session = QUuid::createUuid().toString(QUuid::WithoutBraces);
            const QString data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
            return MotionForge::Recovery::Store(data.isEmpty() ? QString() : data + "/MotionForge/Recovery", session);
        }

        bool projectBytes(IntType id, IntType length, QByteArray* bytes)
        {
            recoveryError().clear();
            Buffer* buffer = FindBuffer(id);
            if (!buffer || length <= 0 || length > buffer->data.Size() || length > MotionForge::Recovery::MaxProjectBytes)
            {
                recoveryError() = "The serialized project buffer is missing, incomplete or exceeds 256 MiB";
                return false;
            }
            *bytes = QByteArray(reinterpret_cast<const char*>(buffer->data.Data()), int(length));
            return true;
        }
    }

    BoolType motionforge_project_write(IntType buffer, IntType length, StringType filename)
    {
        QByteArray bytes;
        if (!projectBytes(buffer, length, &bytes)) return false;
        return MotionForge::Recovery::writeProject(filename.QStr(), bytes, &recoveryError());
    }

    StringType motionforge_recovery_write(IntType buffer, IntType length, StringType projectFile,
        StringType projectFolder, StringType reason, IntType keep)
    {
        QByteArray bytes;
        if (!projectBytes(buffer, length, &bytes)) return "";
        const QString result = recoveryStore().write(bytes, projectFile.QStr(), projectFolder.QStr(), reason.QStr(),
            int(std::clamp(keep, IntType(1), IntType(MotionForge::Recovery::MaxSnapshotsPerProject))), &recoveryError());
        if (!result.isEmpty()) snapshotWritten() = true;
        return result;
    }

    StringType motionforge_recovery_last_error()
    {
        return recoveryError();
    }

    BoolType motionforge_recovery_is_snapshot(StringType filename)
    {
        return recoveryStore().isSnapshotPath(filename.QStr());
    }

    StringType motionforge_recovery_source_directory(StringType filename)
    {
        MotionForge::Recovery::Snapshot snapshot;
        if (!recoveryStore().inspect(filename.QStr(), &snapshot, nullptr, &recoveryError())) return "";
        return snapshot.sourceDirectory;
    }

    StringType motionforge_recovery_workspace()
    {
        return recoveryStore().workspace(&recoveryError());
    }

    StringType motionforge_recovery_choose(BoolType startup)
    {
        if (App->headless) return "";
        auto snapshots = recoveryStore().list(startup, &recoveryError());
        QSettings prompts("MotionForge", "RecoveryPrompts");
        if (startup)
        {
            snapshots.erase(std::remove_if(snapshots.begin(), snapshots.end(), [&](const auto& snapshot)
            { return prompts.value(snapshot.id, false).toBool(); }), snapshots.end());
        }
        if (snapshots.isEmpty())
        {
            if (!startup || !recoveryError().isEmpty())
            {
                QMessageBox notice(recoveryError().isEmpty() ? QMessageBox::Information : QMessageBox::Warning,
                    "MotionForge recovery", recoveryError().isEmpty() ? "No recovery snapshots are available." : recoveryError(), QMessageBox::Ok);
                App->ExecDialog(&notice);
            }
            return "";
        }

        QStringList choices;
        const int count = std::min(snapshots.size(), 200);
        for (int i = 0; i < count; ++i)
        {
            const auto& snapshot = snapshots[i];
            QString name = snapshot.name.isEmpty() ? "Untitled project" : snapshot.name;
            name.replace('\n', ' ');
            name.replace('\r', ' ');
            choices.append(QString::number(i + 1) + ". " + name + " — " +
                snapshot.created.toLocalTime().toString("yyyy-MM-dd HH:mm:ss") + " (" + snapshot.reason + ")");
        }
        QDialog dialog;
        dialog.setWindowTitle("MotionForge project recovery");
        auto* layout = new QVBoxLayout(&dialog);
        auto* label = new QLabel(startup ?
            "MotionForge found unsaved snapshots from a prior interrupted session. Choose one to recover as a separate project, or dismiss this startup suggestion. All snapshots remain available in Recovery." :
            "Choose a snapshot to recover as a separate unsaved copy. Original project files are kept.", &dialog);
        label->setWordWrap(true);
        layout->addWidget(label);
        auto* combo = new QComboBox(&dialog);
        combo->addItems(choices);
        combo->setCurrentIndex(0);
        layout->addWidget(combo);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
        buttons->button(QDialogButtonBox::Ok)->setText("Recover selected");
        buttons->button(QDialogButtonBox::Cancel)->setText(startup ? "Dismiss suggestion" : "Cancel");
        QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        layout->addWidget(buttons);
        dialog.resize(700, dialog.sizeHint().height());
        const bool accepted = App->ExecDialog(&dialog) == QDialog::Accepted;
        if (startup)
        {
            for (const auto& snapshot : snapshots) prompts.setValue(snapshot.id, true);
            prompts.sync();
        }
        if (!accepted) return "";
        const int selected = combo->currentIndex();
        return selected >= 0 && selected < count ? snapshots[selected].path : QString();
    }

    StringType motionforge_recovery_prepare_restore(StringType filename)
    {
        if (App->headless)
        {
            recoveryError() = "Interactive recovery is unavailable in headless mode";
            return "";
        }
        const auto store = recoveryStore();
        const QString path = filename.QStr();
        std::atomic<bool> cancelled{false}, finished{false};
        std::atomic<qint64> completed{0}, total{0};
        QString result, failure;
        QProgressDialog progress("Preparing a separate recovery copy…", "Cancel", 0, 0);
        progress.setWindowTitle("MotionForge project recovery");
        progress.setMinimumDuration(0);
        progress.setAutoClose(false);
        progress.setAutoReset(false);
        QObject::connect(&progress, &QProgressDialog::canceled, [&] { cancelled = true; });
        std::thread worker([&]
        {
            try
            {
                result = store.prepareRestore(path, [&](qint64 done, qint64 size)
                { completed = done; total = size; return !cancelled.load(); }, &failure);
            }
            catch (const std::exception& error)
            {
                failure = QString("Recovery failed: ") + QString::fromUtf8(error.what());
            }
            catch (...)
            {
                failure = "Recovery failed unexpectedly; the original project was left untouched";
            }
            finished = true;
        });
        QTimer timer;
        QObject::connect(&timer, &QTimer::timeout, [&]
        {
            if (finished.load()) { progress.accept(); return; }
            const qint64 size = total.load();
            if (size > 0)
            {
                progress.setRange(0, 1000);
                progress.setValue(int(std::min(qint64(1000), completed.load() * 1000 / size)));
            }
        });
        timer.start(50);
        const bool accepted = App->ExecDialog(&progress) == QDialog::Accepted;
        if (!accepted) cancelled = true;
        worker.join();
        timer.stop();
        recoveryError() = failure;
        if (!accepted)
        {
            recoveryError() = "Recovery restoration cancelled";
            return "";
        }
        return result;
    }

    void motionforge_recovery_clean_exit()
    {
        if (!snapshotWritten()) return;
        if (!recoveryStore().markClean(&recoveryError()))
            WARNING("Could not record a clean recovery session exit: " + recoveryError());
    }
}
