#include "RecoveryStore.hpp"

#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QUuid>
#include <algorithm>
#include <cmath>

namespace MotionForge::Recovery
{
    namespace
    {
        constexpr qint64 MaxIndexBytes = 1024 * 1024;
        const char* MetadataKey = "_motionforge_recovery";

        bool fail(QString* error, const QString& message)
        {
            if (error) *error = message;
            return false;
        }

        QString normalized(const QString& path)
        {
            return path.isEmpty() ? QString() : QDir::cleanPath(QFileInfo(path).absoluteFilePath());
        }

        QString identityPath(const QString& path)
        {
            QString result = normalized(path);
#ifdef Q_OS_WIN
            result = result.toCaseFolded();
#endif
            return result;
        }

        bool identifier(const QString& value)
        {
            static const QRegularExpression pattern("^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$");
            return pattern.match(value).hasMatch();
        }

        bool projectKey(const QString& value)
        {
            static const QRegularExpression pattern("^[0-9a-f]{64}$");
            return pattern.match(value).hasMatch();
        }

        bool regularFile(const QString& path)
        {
            const QFileInfo info(path);
            return info.isFile() && !info.isSymLink();
        }

        bool ensureDirectory(const QString& path, QString* error, bool create)
        {
            if (path.isEmpty()) return fail(error, "The per-user recovery directory is unavailable");
            const QFileInfo info(path);
            if (info.isSymLink() || (info.exists() && !info.isDir()))
                return fail(error, "Recovery path is not an ordinary directory: " + path);
            if (!info.exists() && (!create || !QDir().mkpath(path)))
                return fail(error, "Could not create the recovery directory: " + path);
            return true;
        }

        bool readFile(const QString& filename, qint64 limit, QByteArray* bytes, QString* error)
        {
            const QFileInfo info(filename);
            if (!regularFile(filename) || info.size() <= 0 || info.size() > limit)
                return fail(error, "Recovery file is missing, linked, empty or too large: " + filename);
            QFile file(filename);
            if (!file.open(QIODevice::ReadOnly))
                return fail(error, "Could not read recovery data: " + file.errorString());
            *bytes = file.read(limit + 1);
            if (bytes->size() != info.size() || !file.atEnd() || file.error() != QFile::NoError)
                return fail(error, "Recovery file changed or could not be read completely: " + filename);
            return true;
        }

        bool atomicWrite(const QString& filename, const QByteArray& bytes, QString* error)
        {
            if (QFileInfo(filename).isSymLink())
                return fail(error, "Saving through a symbolic link is not supported: " + filename);
            QSaveFile file(filename);
            file.setDirectWriteFallback(false);
            // Buffered QFile writes can defer a short write until commit; reject it before replacement
            if (!file.open(QIODevice::WriteOnly | QIODevice::Unbuffered))
                return fail(error, "Could not create a temporary save file: " + file.errorString());
            if (file.write(bytes) != bytes.size() || !file.flush() || file.size() != bytes.size())
            {
                file.cancelWriting();
                return fail(error, "Could not write the complete project: " + file.errorString());
            }
            if (!file.commit())
                return fail(error, "Could not commit the project safely: " + file.errorString());
            return true;
        }

        bool parseProject(const QByteArray& bytes, QJsonObject* object, QString* error)
        {
            if (bytes.isEmpty() || bytes.size() > MaxProjectBytes)
                return fail(error, "Project recovery supports serialized projects up to 256 MiB");
            QJsonParseError parseError;
            const QJsonDocument document = QJsonDocument::fromJson(bytes, &parseError);
            if (parseError.error != QJsonParseError::NoError || !document.isObject())
                return fail(error, "The serialized project is incomplete or invalid JSON: " + parseError.errorString());
            *object = document.object();
            const QJsonValue format = object->value("format");
            if (!format.isDouble() || !std::isfinite(format.toDouble()) || format.toDouble() <= 0 ||
                !object->value("project").isObject() || !object->value("templates").isArray() ||
                !object->value("timelines").isArray() || !object->value("resources").isArray())
                return fail(error, "The serialized data is not a complete native project");
            return true;
        }

        QString digest(const QByteArray& bytes)
        {
            return QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
        }

        bool fileDigest(const QString& filename, qint64 expectedBytes, const QString& expectedHash,
            const std::function<bool()>& progress = {})
        {
            if (!regularFile(filename) || QFileInfo(filename).size() != expectedBytes) return false;
            QFile file(filename);
            QCryptographicHash hash(QCryptographicHash::Sha256);
            if (!file.open(QIODevice::ReadOnly)) return false;
            qint64 read = 0;
            while (!file.atEnd())
            {
                if (progress && !progress()) return false;
                const auto chunk = file.read(256 * 1024);
                if (chunk.isEmpty() || file.error() != QFile::NoError) return false;
                read += chunk.size();
                if (read > expectedBytes) return false;
                hash.addData(chunk);
            }
            return read == expectedBytes && QString::fromLatin1(hash.result().toHex()) == expectedHash;
        }

        QJsonObject record(const Snapshot& entry)
        {
            return {{"id", entry.id}, {"session", entry.session}, {"project_file", entry.projectFile},
                {"source_directory", entry.sourceDirectory}, {"name", entry.name}, {"reason", entry.reason},
                {"created_at", entry.created.toString(Qt::ISODateWithMs)}, {"bytes", double(entry.bytes)},
                {"sha256", entry.sha256}};
        }

        bool readIndex(const QString& group, const QString& key, QList<Snapshot>* entries, QString* error)
        {
            const QString filename = group + "/index.json";
            if (!QFileInfo::exists(filename)) return true;
            QByteArray bytes;
            if (!readFile(filename, MaxIndexBytes, &bytes, error)) return false;
            QJsonParseError parseError;
            const auto document = QJsonDocument::fromJson(bytes, &parseError);
            const auto object = document.object();
            const auto snapshots = object.value("snapshots").toArray();
            if (parseError.error != QJsonParseError::NoError || object.value("schema").toInt() != 1 ||
                object.value("project_key").toString() != key || !object.value("snapshots").isArray() ||
                snapshots.size() > MaxSnapshotsPerProject)
                return fail(error, "The recovery index is invalid; existing snapshots were left untouched");
            QSet<QString> ids;
            for (const auto& value : snapshots)
            {
                const auto item = value.toObject();
                Snapshot entry;
                entry.id = item.value("id").toString();
                entry.session = item.value("session").toString();
                entry.projectKey = key;
                entry.projectFile = item.value("project_file").toString();
                entry.sourceDirectory = item.value("source_directory").toString();
                entry.name = item.value("name").toString();
                entry.reason = item.value("reason").toString();
                entry.created = QDateTime::fromString(item.value("created_at").toString(), Qt::ISODateWithMs);
                const double size = item.value("bytes").toDouble(-1);
                entry.sha256 = item.value("sha256").toString();
                if (!identifier(entry.id) || ids.contains(entry.id) || !identifier(entry.session) || !entry.created.isValid() ||
                    !std::isfinite(size) || size <= 0 || size > MaxProjectBytes || std::floor(size) != size ||
                    !projectKey(entry.sha256) || entry.sourceDirectory.contains(QChar(0)) || entry.projectFile.contains(QChar(0)))
                    return fail(error, "The recovery index has an invalid entry; no snapshots were removed");
                ids.insert(entry.id);
                entry.bytes = qint64(size);
                entry.path = group + "/snapshot-" + entry.id + ".miproject";
                if (regularFile(entry.path) && QFileInfo(entry.path).size() == entry.bytes)
                    entries->append(entry);
            }
            return true;
        }

        bool cleanSession(const QString& root, const QString& session)
        {
            const QFileInfo folder(root + "/sessions");
            if (!folder.isDir() || folder.isSymLink()) return false;
            QByteArray bytes;
            if (!readFile(folder.filePath() + "/" + session + ".closed", 16384, &bytes, nullptr)) return false;
            QJsonParseError error;
            const auto marker = QJsonDocument::fromJson(bytes, &error).object();
            return error.error == QJsonParseError::NoError && marker.value("schema").toInt() == 1 &&
                marker.value("session").toString() == session &&
                QDateTime::fromString(marker.value("closed_at").toString(), Qt::ISODateWithMs).isValid();
        }

        bool relativeAsset(const QString& input)
        {
            if (input.isEmpty()) return true;
            QString path = input;
            path.replace('\\', '/');
            if (path.startsWith('/') || path.contains(':') || path.contains(QChar(0))) return false;
            for (const QString& component : path.split('/'))
                if (component.isEmpty() || component == "." || component == "..") return false;
            return true;
        }

        void removeWorkspace(const QString& path, const QString& expectedRoot)
        {
            if (QFileInfo(path).isSymLink() || QFileInfo(path).absolutePath() != expectedRoot) return;
            if (!identifier(QFileInfo(path).fileName())) return;
            if (regularFile(path + "/.motionforge-workspace.json")) QDir(path).removeRecursively();
        }
    }

    bool writeProject(const QString& filename, const QByteArray& project, QString* error)
    {
        if (error) error->clear();
        if (filename.isEmpty() || filename.contains(QChar(0))) return fail(error, "No project save filename was selected");
        QJsonObject object;
        return parseProject(project, &object, error) && atomicWrite(filename, project, error);
    }

    Store::Store(QString directory, QString session) : root(normalized(directory)), sessionId(std::move(session)) {}

    QString Store::write(const QByteArray& project, const QString& projectFile,
        const QString& sourceDirectory, const QString& reason, int keep, QString* error)
    {
        if (error) error->clear();
        QJsonObject object;
        if (root.isEmpty()) { fail(error, "The per-user recovery directory is unavailable"); return {}; }
        if (!identifier(sessionId)) { fail(error, "Invalid recovery session identity"); return {}; }
        if (projectFile.contains(QChar(0)) || sourceDirectory.contains(QChar(0)))
        { fail(error, "Project recovery paths contain an invalid character"); return {}; }
        if (!parseProject(project, &object, error)) return {};
        const QString source = normalized(sourceDirectory);
        const QString original = normalized(projectFile);
        const QString identity = !original.isEmpty() ? "file:" + identityPath(original) :
            (!source.isEmpty() ? "directory:" + identityPath(source) : "session:" + sessionId);
        const QString key = digest(identity.toUtf8());
        const QString groups = root + "/snapshots", group = groups + "/" + key;
        if (!ensureDirectory(root, error, true) || !ensureDirectory(groups, error, true) || !ensureDirectory(group, error, true)) return {};
        QLockFile lock(group + "/index.lock");
        lock.setStaleLockTime(60000);
        if (!lock.tryLock()) { fail(error, "Another MotionForge instance is writing this project's recovery snapshot"); return {}; }
        QList<Snapshot> previous;
        if (!readIndex(group, key, &previous, error)) return {};

        Snapshot entry;
        entry.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        entry.session = sessionId;
        entry.projectKey = key;
        entry.projectFile = original;
        entry.sourceDirectory = source;
        entry.name = object.value("project").toObject().value("name").toString().left(256);
        entry.reason = reason.left(64);
        entry.created = QDateTime::currentDateTimeUtc();
        entry.path = group + "/snapshot-" + entry.id + ".miproject";
        QJsonObject metadata = record(entry);
        metadata.remove("bytes");
        metadata.remove("sha256");
        metadata.insert("schema", 1);
        metadata.insert("project_key", key);
        object.insert(MetadataKey, metadata);
        const QByteArray bytes = QJsonDocument(object).toJson(QJsonDocument::Compact);
        entry.bytes = bytes.size();
        entry.sha256 = digest(bytes);
        if (entry.bytes > MaxProjectBytes) { fail(error, "Recovery metadata would exceed the project size limit"); return {}; }
        if (!atomicWrite(entry.path, bytes, error) || !fileDigest(entry.path, entry.bytes, entry.sha256))
        {
            if (error && error->isEmpty()) *error = "The new recovery snapshot could not be verified";
            return {};
        }

        QList<Snapshot> retained = previous;
        retained.prepend(entry);
        keep = std::clamp(keep, 1, MaxSnapshotsPerProject);
        while (retained.size() > keep) retained.removeLast();
        QJsonArray records;
        for (const auto& item : retained) records.append(record(item));
        const QByteArray index = QJsonDocument(QJsonObject{{"schema", 1}, {"project_key", key}, {"snapshots", records}}).toJson();
        if (index.size() > MaxIndexBytes)
        {
            fail(error, "Recovery index metadata exceeds its size limit; previous snapshots were retained");
            return {};
        }
        // Publish the completed snapshot before deleting any previously valid one
        if (!atomicWrite(group + "/index.json", index, error)) return {};
        for (int i = keep - 1; i < previous.size(); ++i)
            if (fileDigest(previous[i].path, previous[i].bytes, previous[i].sha256)) QFile::remove(previous[i].path);
        return entry.path;
    }

    QList<Snapshot> Store::list(bool uncleanOnly, QString* error) const
    {
        if (error) error->clear();
        QList<Snapshot> result;
        if (root.isEmpty()) { fail(error, "The per-user recovery directory is unavailable"); return result; }
        const QString groups = root + "/snapshots";
        if (!QFileInfo::exists(groups)) return result;
        if (!ensureDirectory(root, error, false) || !ensureDirectory(groups, error, false)) return result;
        const auto directories = QDir(groups).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        int count = 0;
        for (const auto& info : directories)
        {
            if (info.isSymLink() || !projectKey(info.fileName())) continue;
            if (++count > 4096) { fail(error, "There are too many recovery projects to list at once"); break; }
            QList<Snapshot> entries;
            QString entryError;
            if (!readIndex(info.absoluteFilePath(), info.fileName(), &entries, &entryError))
            {
                if (error && error->isEmpty()) *error = entryError;
                continue;
            }
            for (const auto& entry : entries)
            {
                if (uncleanOnly && (entry.session == sessionId || cleanSession(root, entry.session))) break;
                result.append(entry);
                if (uncleanOnly) break;
            }
        }
        std::sort(result.begin(), result.end(), [](const Snapshot& a, const Snapshot& b)
        { return a.created == b.created ? a.id > b.id : a.created > b.created; });
        return result;
    }

    bool Store::isSnapshotPath(const QString& filename) const
    {
        if (root.isEmpty() || filename.isEmpty() || filename.contains(QChar(0))) return false;
        const QFileInfo info(normalized(filename));
        const QFileInfo group(info.absolutePath());
        QString name = info.fileName(), key = group.fileName();
#ifdef Q_OS_WIN
        name = name.toCaseFolded();
        key = key.toCaseFolded();
#endif
        return projectKey(key) && identityPath(group.absolutePath()) == identityPath(root + "/snapshots") &&
            name.startsWith("snapshot-") && name.endsWith(".miproject") && identifier(name.mid(9, name.size() - 19));
    }

    bool Store::inspect(const QString& filename, Snapshot* snapshot, QByteArray* project, QString* error) const
    {
        if (error) error->clear();
        if (!isSnapshotPath(filename)) return fail(error, "The selected file is not an owned recovery snapshot");
        const QFileInfo info(filename);
        const QString group = info.absolutePath();
        QString key = QFileInfo(group).fileName();
#ifdef Q_OS_WIN
        key = key.toCaseFolded();
#endif
        if (!projectKey(key) || identityPath(QFileInfo(group).absolutePath()) != identityPath(root + "/snapshots") ||
            !ensureDirectory(root, error, false) || !ensureDirectory(root + "/snapshots", error, false) ||
            !ensureDirectory(group, error, false) || !regularFile(filename))
            return fail(error, "The selected file is not an owned recovery snapshot");
        QList<Snapshot> entries;
        if (!readIndex(group, key, &entries, error)) return false;
        for (const auto& entry : entries)
        {
            if (identityPath(entry.path) != identityPath(filename)) continue;
            QByteArray bytes;
            if (!readFile(entry.path, MaxProjectBytes, &bytes, error) || digest(bytes) != entry.sha256)
                return fail(error, "The recovery snapshot failed its integrity check; it was left untouched");
            QJsonObject object;
            if (!parseProject(bytes, &object, error)) return false;
            const QJsonObject metadata = object.value(MetadataKey).toObject();
            if (metadata.value("schema").toInt() != 1 || metadata.value("id").toString() != entry.id ||
                metadata.value("session").toString() != entry.session || metadata.value("project_key").toString() != key ||
                metadata.value("source_directory").toString() != entry.sourceDirectory ||
                metadata.value("project_file").toString() != entry.projectFile)
                return fail(error, "The recovery snapshot metadata differs from its index");
            if (snapshot) *snapshot = entry;
            if (project) *project = bytes;
            return true;
        }
        return fail(error, "The selected recovery snapshot is no longer in the verified index");
    }

    QString Store::workspace(QString* error) const
    {
        if (error) error->clear();
        if (root.isEmpty()) { fail(error, "The per-user recovery directory is unavailable"); return {}; }
        const QString workspaces = root + "/workspaces";
        if (!ensureDirectory(root, error, true) || !ensureDirectory(workspaces, error, true)) return {};
        const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        const QString path = workspaces + "/" + id;
        if (!QDir(workspaces).mkdir(id)) { fail(error, "Could not create a new recovery workspace"); return {}; }
        const QByteArray marker = QJsonDocument(QJsonObject{{"schema", 1}, {"id", id}, {"session", sessionId}}).toJson();
        if (!atomicWrite(path + "/.motionforge-workspace.json", marker, error)) { QDir().rmdir(path); return {}; }
        return path;
    }

    QString Store::prepareRestore(const QString& filename,
        const std::function<bool(qint64, qint64)>& progress, QString* error) const
    {
        Snapshot entry;
        QByteArray project;
        if (!inspect(filename, &entry, &project, error)) return {};
        const auto object = QJsonDocument::fromJson(project).object();
        for (const auto& resource : object.value("resources").toArray())
            if (!relativeAsset(resource.toObject().value("filename").toString()))
            { fail(error, "This snapshot references assets outside its project folder. Collect those assets with Save As before restoring a separate copy."); return {}; }

        QList<QFileInfo> files, directories;
        qint64 total = 0;
        QString sourceIdentity;
        if (!entry.sourceDirectory.isEmpty())
        {
            if (!ensureDirectory(entry.sourceDirectory, error, false)) return {};
            if (QDir(entry.sourceDirectory).isRoot())
            { fail(error, "A filesystem root cannot be used as a recovery source directory"); return {}; }
            sourceIdentity = identityPath(QFileInfo(entry.sourceDirectory).canonicalFilePath());
            const QString storeIdentity = identityPath(QFileInfo(root).canonicalFilePath());
            if (storeIdentity == sourceIdentity || storeIdentity.startsWith(sourceIdentity + "/"))
            { fail(error, "The source project contains the recovery store; automatic recursive copying was stopped"); return {}; }
            QDirIterator iterator(entry.sourceDirectory, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System,
                QDirIterator::Subdirectories);
            while (iterator.hasNext())
            {
                iterator.next();
                const QFileInfo info = iterator.fileInfo();
                if (info.isSymLink() || (!info.isDir() && !info.isFile()))
                { fail(error, "Recovery cannot copy linked or special files: " + info.filePath()); return {}; }
                if (info.isDir()) directories.append(info);
                else { files.append(info); total += info.size(); }
                if (files.size() + directories.size() > MaxRestoreEntries || total > MaxRestoreBytes)
                { fail(error, "Automatic recovery copying is limited to 20,000 entries and 8 GiB; the snapshot and original files were retained"); return {}; }
                if (progress && !progress(0, total)) { fail(error, "Recovery restoration cancelled"); return {}; }
            }
        }
        const QString destination = workspace(error);
        if (destination.isEmpty()) return {};
        struct Cleanup
        {
            QString path, parent;
            bool keep = false;
            ~Cleanup() { if (!keep) removeWorkspace(path, parent); }
        } cleanup{destination, root + "/workspaces"};
        const auto abort = [&](const QString& message) -> QString
        { fail(error, message); return {}; };
        const QDir source(entry.sourceDirectory), target(destination);
        for (const auto& info : directories)
        {
            const QString relative = source.relativeFilePath(info.absoluteFilePath());
            if (!relativeAsset(relative) || !QDir().mkpath(target.filePath(relative)))
                return abort("Could not create a directory in the recovery copy");
        }
        qint64 completed = 0;
        for (const auto& info : files)
        {
            const QString relative = source.relativeFilePath(info.absoluteFilePath());
            // A restored workspace receives its own ownership marker
            if (relative == ".motionforge-workspace.json") continue;
            if (!relativeAsset(relative)) return abort("Invalid path in the recovery source directory");
            if (progress && !progress(completed, total)) return abort("Recovery restoration cancelled");
            QFile original(info.absoluteFilePath());
            const QFileInfo current(info.absoluteFilePath());
            if (current.isSymLink() || !identityPath(current.canonicalFilePath()).startsWith(sourceIdentity + "/") ||
                !original.open(QIODevice::ReadOnly))
                return abort("Could not read a recovery asset: " + info.absoluteFilePath());
            QSaveFile copy(target.filePath(relative));
            copy.setDirectWriteFallback(false);
            if (!copy.open(QIODevice::WriteOnly | QIODevice::Unbuffered)) return abort("Could not write a recovery asset: " + copy.errorString());
            QCryptographicHash hash(QCryptographicHash::Sha256);
            qint64 copied = 0;
            while (!original.atEnd())
            {
                const QByteArray chunk = original.read(256 * 1024);
                if (chunk.isEmpty() || original.error() != QFile::NoError || copy.write(chunk) != chunk.size())
                    return abort("A recovery asset could not be copied completely");
                hash.addData(chunk);
                copied += chunk.size();
                if (copied > info.size()) return abort("A source asset changed during recovery copying");
                if (progress && !progress(completed + copied, total)) return abort("Recovery restoration cancelled");
            }
            original.close();
            const QString copiedHash = QString::fromLatin1(hash.result().toHex());
            bool cancelled = false;
            const auto verifyProgress = [&]
            {
                cancelled = progress && !progress(completed + copied, total);
                return !cancelled;
            };
            if (copied != info.size() || !fileDigest(info.absoluteFilePath(), copied, copiedHash, verifyProgress))
                return abort(cancelled ? "Recovery restoration cancelled" : "A source asset changed during recovery copying");
            if (!copy.flush() || copy.size() != copied || !copy.commit() ||
                !fileDigest(target.filePath(relative), copied, copiedHash, verifyProgress))
                return abort(cancelled ? "Recovery restoration cancelled" : "A recovered asset could not be committed and verified");
            completed += copied;
        }
        if (progress && !progress(total, total)) return abort("Recovery restoration cancelled");
        cleanup.keep = true;
        return destination;
    }

    bool Store::markClean(QString* error) const
    {
        if (error) error->clear();
        if (root.isEmpty()) return fail(error, "The per-user recovery directory is unavailable");
        if (!identifier(sessionId)) return fail(error, "Invalid recovery session identity");
        if (!QFileInfo::exists(root + "/snapshots")) return true;
        if (!ensureDirectory(root, error, true) || !ensureDirectory(root + "/sessions", error, true)) return false;
        const QByteArray marker = QJsonDocument(QJsonObject{{"schema", 1}, {"session", sessionId},
            {"closed_at", QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)}}).toJson();
        return atomicWrite(root + "/sessions/" + sessionId + ".closed", marker, error);
    }
}
