#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QString>
#include <functional>

namespace MotionForge::Recovery
{
    constexpr qint64 MaxProjectBytes = 256LL * 1024 * 1024;
    constexpr qint64 MaxRestoreBytes = 8LL * 1024 * 1024 * 1024;
    constexpr int MaxRestoreEntries = 20000;
    constexpr int MaxSnapshotsPerProject = 100;

    struct Snapshot
    {
        QString path, id, projectKey, session, projectFile, sourceDirectory, name, reason, sha256;
        QDateTime created;
        qint64 bytes = 0;
    };

    // A failed save never falls back to truncating the destination in place
    bool writeProject(const QString& filename, const QByteArray& project, QString* error);

    class Store
    {
    public:
        Store(QString directory, QString session);

        QString write(const QByteArray& project, const QString& projectFile,
            const QString& sourceDirectory, const QString& reason, int keep, QString* error);
        QList<Snapshot> list(bool uncleanOnly, QString* error) const;
        // Classify before validation so a damaged snapshot cannot become an ordinary editable project
        bool isSnapshotPath(const QString& filename) const;
        bool inspect(const QString& filename, Snapshot* snapshot, QByteArray* project, QString* error) const;
        QString workspace(QString* error) const;
        QString prepareRestore(const QString& filename,
            const std::function<bool(qint64, qint64)>& progress, QString* error) const;
        bool markClean(QString* error) const;

        const QString& directory() const { return root; }

    private:
        QString root, sessionId;
    };
}
