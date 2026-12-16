#include "UpdateCore.hpp"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QUrlQuery>
#include <QStorageInfo>
#include <QTemporaryDir>
#include <QUuid>
#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

#define ZIP_STATIC
#include <zip.h>

namespace MotionForge::Updates
{
    namespace
    {
        constexpr quint64 MaxExpandedBytes = 4ull * 1024 * 1024 * 1024;
        constexpr quint64 MaxUserBytes = 64ull * 1024 * 1024 * 1024;
        constexpr int MaxEntries = 100000;
        const QString RepoApi = "/repos/KBRDevUz/MotionForge/releases";
        const QString RepoWeb = "/KBRDevUz/MotionForge/releases/download/";

        [[noreturn]] void fail(const QString& message)
        {
            throw std::runtime_error(message.toUtf8().constData());
        }

        void require(bool value, const QString& message)
        {
            if (!value) fail(message);
        }

        void checkCancel(const std::function<bool()>& cancelled)
        {
            if (cancelled && cancelled()) fail("Update cancelled. The current installation was not changed.");
        }

        int compareNumber(const QString& first, const QString& second)
        {
            if (first.size() != second.size()) return first.size() < second.size() ? -1 : 1;
            const int result = QString::compare(first, second, Qt::CaseSensitive);
            return result < 0 ? -1 : result > 0 ? 1 : 0;
        }

        bool digits(const QString& value)
        {
            for (const QChar c : value)
                if (c < '0' || c > '9') return false;
            return !value.isEmpty();
        }

        bool hexDigest(const QByteArray& value)
        {
            if (value.size() != 64) return false;
            for (const auto c : value)
                if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
            return true;
        }

        qint64 integer(const QJsonValue& value, qint64 maximum)
        {
            if (!value.isDouble()) return -1;
            const double number = value.toDouble();
            if (!std::isfinite(number) || number < 0 || number > double(maximum) || std::floor(number) != number) return -1;
            return qint64(number);
        }

        Asset readAsset(const QJsonObject& object)
        {
            Asset asset;
            if (object.value("state").toString() != "uploaded") return asset;
            asset.id = integer(object.value("id"), 9007199254740991ll);
            asset.size = integer(object.value("size"), MaxPackageBytes);
            asset.name = object.value("name").toString();
            const QString digest = object.value("digest").toString();
            if (!digest.isEmpty())
            {
                if (!digest.startsWith("sha256:")) return {};
                asset.digest = digest.mid(7).toLatin1().toLower();
                if (!hexDigest(asset.digest)) return {};
            }
            if (asset.id <= 0 || asset.size <= 0) return {};
            if (object.contains("url") && QUrl(object.value("url").toString()) != assetUrl(asset.id)) return {};
            return asset;
        }

        QString safeRelative(QString name, bool allowDirectory = false)
        {
            require(!name.isEmpty() && name.size() <= 1024 && !name.startsWith('/') &&
                    !name.contains('\\') && !name.contains(':'), "Unsafe update path");
            if (allowDirectory && name.endsWith('/')) name.chop(1);
            const auto parts = name.split('/');
            for (const auto& part : parts)
            {
                require(!part.isEmpty() && part != "." && part != ".." && part.size() < 256 &&
                        !part.endsWith('.') && !part.endsWith(' '), "Unsafe update path component");
                for (const auto c : part)
                    require(c.unicode() >= 32 && c.unicode() != 127 && !QString("<>\"|?*").contains(c), "Invalid update filename");
                auto stem = part.section('.', 0, 0).toUpper();
                stem.replace(QChar(0x00b9), '1').replace(QChar(0x00b2), '2').replace(QChar(0x00b3), '3');
                require(!QStringList{"CON", "PRN", "AUX", "NUL", "CONIN$", "CONOUT$",
                    "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
                    "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9"}.contains(stem),
                    "Reserved Windows update filename");
            }
            return name;
        }

        bool linkOrReparse(const QString& path)
        {
            if (QFileInfo(path).isSymLink()) return true;
#ifdef Q_OS_WIN
            const auto native = QDir::toNativeSeparators(path).toStdWString();
            const DWORD attributes = GetFileAttributesW(native.c_str());
            if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT)) return true;
#endif
            return false;
        }

        QString realDirectory(const QString& directory)
        {
            QFileInfo info(directory);
            require(info.isDir(), "The selected installation folder is unavailable");
            QString current = info.absoluteFilePath();
            while (!current.isEmpty())
            {
                require(!linkOrReparse(current), "Linked folders and junctions are not supported by automatic updates");
                const QString parent = QFileInfo(current).dir().absolutePath();
                if (parent == current) break;
                current = parent;
            }
            const QString canonical = info.canonicalFilePath();
            require(!canonical.isEmpty(), "Cannot resolve the installation folder");
            return QDir::cleanPath(canonical);
        }

        bool inside(const QString& path, const QString& parent)
        {
            const QString normalized = QDir::cleanPath(QDir::fromNativeSeparators(path));
            const QString base = QDir::cleanPath(QDir::fromNativeSeparators(parent));
#ifdef Q_OS_WIN
            constexpr auto sensitivity = Qt::CaseInsensitive;
#else
            constexpr auto sensitivity = Qt::CaseSensitive;
#endif
            return normalized.compare(base, sensitivity) == 0 || normalized.startsWith(base.endsWith('/') ? base : base + '/', sensitivity);
        }

        QByteArray readSmall(const QString& filename, qint64 limit)
        {
            QFile file(filename);
            require(file.open(QIODevice::ReadOnly) && file.size() >= 0 && file.size() <= limit, "Cannot read update metadata");
            const QByteArray bytes = file.readAll();
            require(bytes.size() == file.size(), "Incomplete update metadata");
            return bytes;
        }

        void writeJson(const QString& filename, const QJsonObject& object)
        {
            QSaveFile file(filename);
            file.setDirectWriteFallback(false);
            const auto bytes = QJsonDocument(object).toJson(QJsonDocument::Indented);
            require(file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit(), "Cannot save update recovery information");
        }

        QHash<QString, QByteArray> installationFiles(const QByteArray& bytes, const QString& version, bool strict)
        {
            QJsonParseError error;
            const auto document = QJsonDocument::fromJson(bytes, &error);
            const auto object = document.object();
            if (error.error != QJsonParseError::NoError || !document.isObject() ||
                integer(object.value("schema"), 1) != 1 || !object.value("files").isObject() ||
                (!version.isEmpty() && object.value("version").toString() != version))
            {
                if (strict) fail("Invalid installation manifest in update package");
                return {};
            }
            const auto files = object.value("files").toObject();
            require(files.size() <= MaxEntries, "Installation manifest file limit");
            QHash<QString, QByteArray> result;
            QSet<QString> names;
            for (auto it = files.begin(); it != files.end(); ++it)
            {
                const auto path = safeRelative(it.key());
                const auto folded = path.normalized(QString::NormalizationForm_C).toCaseFolded();
                const auto digest = it.value().toString().toLatin1();
                require(it.value().isString() && hexDigest(digest) && !names.contains(folded), "Invalid installation manifest entry");
                names.insert(folded);
                result.insert(path, digest);
            }
            return result;
        }

        struct ZipCloser { void operator()(zip_t* value) const { if (value) zip_discard(value); } };
        struct ZipFileCloser { void operator()(zip_file_t* value) const { if (value) zip_fclose(value); } };
        using Zip = std::unique_ptr<zip_t, ZipCloser>;
        using ZipFile = std::unique_ptr<zip_file_t, ZipFileCloser>;
        struct Entry { zip_uint64_t index; QString path; quint64 size; bool directory; };

        QVector<Entry> inventory(zip_t* archive, quint64& expanded)
        {
            const auto count = zip_get_num_entries(archive, 0);
            require(count > 0 && count <= MaxEntries, "Update archive entry count limit");
            QVector<Entry> result;
            QSet<QString> explicitNames;
            QHash<QString, QString> spellings;
            QHash<QString, bool> directories;
            expanded = 0;
            for (zip_int64_t i = 0; i < count; i++)
            {
                zip_stat_t stat; zip_stat_init(&stat);
                require(zip_stat_index(archive, i, 0, &stat) == 0 && (stat.valid & ZIP_STAT_NAME) &&
                        (stat.valid & ZIP_STAT_SIZE), "Invalid update ZIP metadata");
                const QByteArray encoded(stat.name);
                const QString raw = QString::fromUtf8(encoded);
                require(raw.toUtf8() == encoded, "Invalid UTF-8 update filename");
                const QString path = safeRelative(raw, true);
                const bool directory = raw.endsWith('/');
                require(path == "MotionForge" || path.startsWith("MotionForge/"), "Update ZIP must have one MotionForge root folder");
                require(path != "MotionForge" || directory, "Invalid update root folder");
                require(!path.startsWith("MotionForge/UpdateRecovery", Qt::CaseInsensitive) &&
                        path.compare("MotionForge/update-recovery.json", Qt::CaseInsensitive) != 0,
                        "Update package uses a reserved recovery path");

                zip_uint8_t system = 0; zip_uint32_t attributes = 0;
                require(zip_file_get_external_attributes(archive, i, 0, &system, &attributes) == 0, "Cannot inspect update ZIP attributes");
                if (system == ZIP_OPSYS_UNIX || system == ZIP_OPSYS_OS_X)
                {
                    const auto type = (attributes >> 16) & 0170000u;
                    require(type == 0 || type == 0100000u || type == 0040000u, "Links and special entries are forbidden in updates");
                    require(type != 0040000u || directory, "Update ZIP directory attribute mismatch");
                    require(type != 0100000u || !directory, "Update ZIP file attribute mismatch");
                }
                if (system == ZIP_OPSYS_DOS || system == ZIP_OPSYS_WINDOWS_NTFS)
                {
                    require((attributes & 0x400u) == 0, "Reparse points are forbidden in updates");
                    require((attributes & 0x10u) == 0 || directory, "Update ZIP directory attribute mismatch");
                }
                require(!(stat.valid & ZIP_STAT_ENCRYPTION_METHOD) || stat.encryption_method == ZIP_EM_NONE, "Encrypted updates are unsupported");
                require(!directory || stat.size == 0, "Update directory contains file data");
                require(stat.size <= MaxExpandedBytes - expanded, "Update archive expansion limit");
                expanded += stat.size;
                const auto folded = path.normalized(QString::NormalizationForm_C).toCaseFolded();
                require(!explicitNames.contains(folded), "Duplicate or case-colliding update paths");
                explicitNames.insert(folded);
                QString prefix;
                const auto parts = path.split('/');
                for (int part = 0; part < parts.size(); part++)
                {
                    if (!prefix.isEmpty()) prefix += '/';
                    prefix += parts[part];
                    const QString key = prefix.normalized(QString::NormalizationForm_C).toCaseFolded();
                    const bool isDirectory = part + 1 < parts.size() || directory;
                    if (spellings.contains(key))
                    {
                        require(spellings.value(key) == prefix, "Unicode or case collision in update paths");
                        require(directories.value(key) == isDirectory, "Update file and directory path collision");
                    }
                    else
                    {
                        spellings.insert(key, prefix);
                        directories.insert(key, isDirectory);
                    }
                }
                result.append({zip_uint64_t(i), path, stat.size, directory});
            }
            return result;
        }

        QByteArray extract(zip_t* archive, const Entry& entry, const QString& destination,
                           const std::function<bool()>& cancelled)
        {
            require(!QFileInfo::exists(destination), "Update extraction refuses to replace existing files");
            require(QDir().mkpath(QFileInfo(destination).absolutePath()), "Cannot create update folder");
            ZipFile input(zip_fopen_index(archive, entry.index, 0));
            require(bool(input), "Cannot read update ZIP entry");
            QSaveFile output(destination);
            output.setDirectWriteFallback(false);
            require(output.open(QIODevice::WriteOnly), "Cannot write update file");
            QCryptographicHash hash(QCryptographicHash::Sha256);
            quint64 total = 0;
            char buffer[65536];
            while (true)
            {
                checkCancel(cancelled);
                const auto count = zip_fread(input.get(), buffer, sizeof(buffer));
                require(count >= 0, "Update ZIP read or CRC error");
                if (!count) break;
                require(quint64(count) <= entry.size - total, "Update ZIP entry size mismatch");
                total += quint64(count);
                require(output.write(buffer, count) == count, "Cannot write update file; check free disk space");
                hash.addData(buffer, int(count));
            }
            require(total == entry.size && zip_fclose(input.release()) == 0, "Truncated update ZIP entry");
            require(output.commit(), "Cannot commit update file");
            return hash.result().toHex();
        }

        struct UserFile
        {
            QString relative;
            qint64 size;
            QDateTime modified;
        };

        void userInventory(const QString& root, const QString& relative, QVector<UserFile>& files,
                           quint64& total, const std::function<bool()>& cancelled, int depth = 0)
        {
            checkCancel(cancelled);
            require(depth < 96, "User-data folder nesting limit");
            const QString path = QDir(root).filePath(relative);
            require(!linkOrReparse(path), "A user-data folder contains a link or junction; automatic update was cancelled");
            const QFileInfo info(path);
            if (!info.exists()) return;
            require(info.isDir() && info.isReadable(), "Cannot read a user-data folder");
            const auto children = QDir(path).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System, QDir::Name);
            for (const auto& child : children)
            {
                checkCancel(cancelled);
                require(!linkOrReparse(child.absoluteFilePath()), "User data contains a link or junction; automatic update was cancelled");
                const QString name = safeRelative(relative + '/' + child.fileName());
                if (child.isDir()) userInventory(root, name, files, total, cancelled, depth + 1);
                else
                {
                    require(child.isFile() && child.isReadable() && child.size() >= 0, "Cannot read a user-data file");
                    require(files.size() < MaxEntries && quint64(child.size()) <= MaxUserBytes - total, "User-data size limit; use a manual update for this installation");
                    total += quint64(child.size());
                    files.append({name, child.size(), child.lastModified()});
                }
            }
        }

        QByteArray copyUserFile(const QString& source, const QString& destination, const UserFile& item,
                                const std::function<bool()>& cancelled)
        {
            require(!linkOrReparse(source), "A user-data path changed into a link");
            QFileInfo before(source);
            require(before.isFile() && before.size() == item.size && before.lastModified() == item.modified, "User data changed during the update; save your work and try again");
            require(QDir().mkpath(QFileInfo(destination).absolutePath()), "Cannot create migrated user-data folder");
            QFile input(source);
            QSaveFile output(destination);
            output.setDirectWriteFallback(false);
            require(input.open(QIODevice::ReadOnly) && output.open(QIODevice::WriteOnly), "Cannot copy user data");
            QCryptographicHash hash(QCryptographicHash::Sha256);
            qint64 total = 0;
            while (!input.atEnd())
            {
                checkCancel(cancelled);
                const auto bytes = input.read(65536);
                require(!bytes.isEmpty() && bytes.size() <= item.size - total, "User data changed or became unreadable during copying");
                require(output.write(bytes) == bytes.size(), "Cannot write user-data copy; check free disk space");
                total += bytes.size();
                hash.addData(bytes);
            }
            QFileInfo after(source);
            require(total == item.size && after.size() == item.size && after.lastModified() == item.modified &&
                    !linkOrReparse(source), "User data changed during the update; the original files were retained");
            const auto digest = hash.result().toHex();
            require(sha256File(source, cancelled) == digest, "User data changed during the update; the original files were retained");
            require(output.commit(), "Cannot commit migrated user-data copy");
            return digest;
        }

        void verifyPe(const QString& filename)
        {
            QFile file(filename);
            require(file.open(QIODevice::ReadOnly) && file.size() > 64, "Update package is missing MotionForge.exe");
            const auto header = file.read(64);
            require(header.startsWith("MZ"), "Update executable is not a Windows binary");
            const auto* bytes = reinterpret_cast<const unsigned char*>(header.constData());
            const quint32 offset = quint32(bytes[60]) | (quint32(bytes[61]) << 8) | (quint32(bytes[62]) << 16) | (quint32(bytes[63]) << 24);
            require(offset >= 64 && offset <= quint64(file.size() - 26) && file.seek(offset), "Invalid Windows executable header");
            const auto pe = file.read(26);
            require(pe.size() == 26 && pe.left(4) == QByteArray("PE\0\0", 4) &&
                    uchar(pe[4]) == 0x64 && uchar(pe[5]) == 0x86 && uchar(pe[24]) == 0x0b && uchar(pe[25]) == 0x02,
                    "Update executable does not target Windows x64");
        }

        int remapRecentProjects(const QString& settings, const QString& listKey, const QString& oldRoot, const QString& newRoot,
                                const QSet<QString>& copiedProjects)
        {
            if (!QFileInfo::exists(settings)) return 0;
            QJsonParseError error;
            const auto bytes = readSmall(settings, 16 * 1024 * 1024);
            auto document = QJsonDocument::fromJson(bytes, &error);
            if (error.error != QJsonParseError::NoError || !document.isObject()) return -1;
            auto object = document.object();
            if (!object.value(listKey).isArray()) return 0;
            auto recent = object.value(listKey).toArray();
            int changed = 0;
            const QString oldProjects = QDir(oldRoot).filePath("Projects");
            for (int i = 0; i < recent.size(); i++)
            {
                if (!recent[i].isObject()) continue;
                auto entry = recent[i].toObject();
                if (!entry.value("filename").isString()) continue;
                const auto path = QDir::cleanPath(QDir::fromNativeSeparators(entry.value("filename").toString()));
                if (!QFileInfo(path).isAbsolute() || !inside(path, oldProjects)) continue;
                const auto relative = QDir(oldRoot).relativeFilePath(path);
                if (!copiedProjects.contains(relative.normalized(QString::NormalizationForm_C).toCaseFolded())) continue;
                entry.insert("filename", QDir::fromNativeSeparators(QDir(newRoot).filePath(relative)));
                recent[i] = entry;
                changed++;
            }
            if (changed)
            {
                object.insert(listKey, recent);
                writeJson(settings, object);
            }
            return changed;
        }
    }

    Version parseVersion(QString text)
    {
        Version version;
        if (text.size() > 128) return version;
        if (text.startsWith('v')) text.remove(0, 1);
        static const QRegularExpression pattern("^(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)(?:-([0-9A-Za-z-]+(?:\\.[0-9A-Za-z-]+)*))?(?:\\+([0-9A-Za-z-]+(?:\\.[0-9A-Za-z-]+)*))?$");
        const auto match = pattern.match(text);
        if (!match.hasMatch()) return version;
        if (match.capturedLength() != text.size()) return version;
        version.numbers = QStringList{match.captured(1), match.captured(2), match.captured(3)};
        if (!match.captured(4).isEmpty()) version.prerelease = match.captured(4).split('.');
        for (const auto& item : version.prerelease)
            if (digits(item) && item.size() > 1 && item.startsWith('0')) return {};
        version.text = text;
        version.valid = true;
        return version;
    }

    int compareVersions(const Version& first, const Version& second)
    {
        require(first.valid && second.valid, "Invalid version comparison");
        for (int i = 0; i < 3; i++)
        {
            const int compared = compareNumber(first.numbers[i], second.numbers[i]);
            if (compared) return compared;
        }
        if (first.prerelease.isEmpty() != second.prerelease.isEmpty()) return first.prerelease.isEmpty() ? 1 : -1;
        for (int i = 0; i < std::min(first.prerelease.size(), second.prerelease.size()); i++)
        {
            const auto& a = first.prerelease[i]; const auto& b = second.prerelease[i];
            const bool numericA = digits(a), numericB = digits(b);
            if (numericA != numericB) return numericA ? -1 : 1;
            const int compared = numericA ? compareNumber(a, b) : QString::compare(a, b, Qt::CaseSensitive);
            if (compared) return compared < 0 ? -1 : 1;
        }
        return first.prerelease.size() < second.prerelease.size() ? -1 : first.prerelease.size() > second.prerelease.size() ? 1 : 0;
    }

    QVector<Release> parseReleases(const QByteArray& json)
    {
        require(json.size() <= 4 * 1024 * 1024, "GitHub release metadata is too large");
        QJsonParseError error;
        const auto document = QJsonDocument::fromJson(json, &error);
        require(error.error == QJsonParseError::NoError && document.isArray(), "GitHub did not return a valid release list");
        const auto array = document.array();
        require(array.size() <= 100, "Unexpected GitHub release page size");
        QVector<Release> releases;
        for (const auto& value : array)
        {
            if (!value.isObject()) continue;
            const auto object = value.toObject();
            if (!object.value("draft").isBool() || object.value("draft").toBool() || !object.value("prerelease").isBool()) continue;
            const auto tag = object.value("tag_name").toString();
            const auto version = parseVersion(tag);
            if (!tag.startsWith('v') || !version.valid) continue;
            Release release;
            release.version = version.text;
            release.tag = tag;
            release.notes = object.value("body").toString().left(128 * 1024);
            release.beta = object.value("prerelease").toBool() || !version.prerelease.isEmpty();
            const auto assets = object.value("assets").toArray();
            if (assets.size() > 128) continue;
            const QString package = "MotionForge-" + version.text + "-windows-x64.zip";
            const QString setup = "MotionForge-" + version.text + "-windows-x64-Setup.exe";
            bool duplicate = false;
            for (const auto& assetValue : assets)
            {
                if (!assetValue.isObject()) continue;
                const auto asset = readAsset(assetValue.toObject());
                if (asset.id <= 0) continue;
                if (asset.name == package)
                {
                    duplicate |= release.package.id > 0;
                    release.package = asset;
                }
                else if (asset.name == setup)
                {
                    duplicate |= release.setup.id > 0;
                    release.setup = asset;
                }
                else if (asset.name == "update-manifest.json" && asset.size <= MaxManifestBytes)
                {
                    duplicate |= release.manifest.id > 0;
                    release.manifest = asset;
                }
            }
            if (!duplicate && release.package.id > 0 && release.manifest.id > 0) releases.append(release);
        }
        return releases;
    }

    std::optional<Release> newestRelease(const QVector<Release>& releases, const QString& installedVersion, bool includeBeta)
    {
        const auto current = parseVersion(installedVersion);
        require(current.valid, "The installed MotionForge version is invalid");
        std::optional<Release> best;
        for (const auto& release : releases)
        {
            const auto candidate = parseVersion(release.version);
            if (!candidate.valid || (!includeBeta && release.beta) || compareVersions(candidate, current) <= 0) continue;
            if (!best || compareVersions(candidate, parseVersion(best->version)) > 0) best = release;
        }
        return best;
    }

    Manifest parseManifest(const QByteArray& json, const Release& release)
    {
        require(json.size() > 0 && json.size() <= MaxManifestBytes, "Update manifest size limit");
        if (!release.manifest.digest.isEmpty())
            require(QCryptographicHash::hash(json, QCryptographicHash::Sha256).toHex() == release.manifest.digest, "GitHub update-manifest digest mismatch");
        QJsonParseError error;
        const auto document = QJsonDocument::fromJson(json, &error);
        require(error.error == QJsonParseError::NoError && document.isObject(), "Invalid update manifest");
        const auto object = document.object();
        Manifest manifest;
        manifest.version = object.value("version").toString();
        manifest.tag = object.value("tag").toString();
        manifest.asset = object.value("asset").toString();
        manifest.sourceCommit = object.value("source_commit").toString();
        manifest.archiveRoot = object.value("archive_root").toString();
        manifest.sha256 = object.value("sha256").toString().toLatin1();
        manifest.size = integer(object.value("size"), MaxPackageBytes);
        require(integer(object.value("schema"), 1) == 1 && object.value("platform").toString() == "windows-x64" &&
                manifest.version == release.version && manifest.tag == release.tag && manifest.asset == release.package.name &&
                manifest.archiveRoot == "MotionForge" && manifest.size == release.package.size && manifest.size > 0 &&
                object.value("channel").toString() == (release.beta ? "beta" : "stable") && hexDigest(manifest.sha256) &&
                manifest.sourceCommit.size() == 40 && QRegularExpression("^[a-f0-9]{40}$").match(manifest.sourceCommit).hasMatch(),
                "The update manifest does not match the selected GitHub release");
        if (!release.package.digest.isEmpty())
            require(release.package.digest == manifest.sha256, "GitHub and package checksums disagree");
        return manifest;
    }

    QUrl releasesUrl(int page)
    {
        require(page >= 1 && page <= 10, "GitHub release page limit");
        return QUrl("https://api.github.com" + RepoApi + "?per_page=100&page=" + QString::number(page));
    }

    QUrl releaseNotesUrl(const Release& release)
    {
        require(parseVersion(release.version).valid && release.tag == "v" + release.version, "Invalid release notes version");
        QUrl url("https://api.github.com");
        url.setPath("/repos/" + QString(Repository) + "/contents/docs/releases/" + release.version + ".md");
        QUrlQuery query; query.addQueryItem("ref", release.tag); url.setQuery(query);
        return url;
    }

    QUrl assetUrl(qint64 id)
    {
        require(id > 0, "Invalid GitHub asset ID");
        return QUrl("https://api.github.com" + RepoApi + "/assets/" + QString::number(id));
    }

    QUrl publicAssetUrl(const Release& release, const Asset& asset)
    {
        require(parseVersion(release.version).valid && release.tag == 'v' + release.version, "Invalid release version");
        require(asset.name == release.manifest.name || asset.name == release.package.name || asset.name == release.setup.name, "Invalid release asset");
        QUrl url("https://github.com");
        url.setPath(RepoWeb + release.tag + "/" + asset.name);
        require(allowedDownloadUrl(url), "Invalid release download address");
        return url;
    }

    QUrl releasePage(const Release& release)
    {
        require(parseVersion(release.version).valid && release.tag == 'v' + release.version, "Invalid release page");
        QUrl url("https://github.com/KBRDevUz/MotionForge/releases/tag/");
        url.setPath(url.path() + release.tag);
        return url;
    }

    bool canAuthorize(const QUrl& url)
    {
        if (!url.isValid() || url.scheme() != "https" || url.host() != "api.github.com" ||
            (url.port(-1) != -1 && url.port(-1) != 443) || !url.userInfo().isEmpty() || url.hasFragment()) return false;
        if (url.path() == RepoApi || QRegularExpression("^" + RepoApi + "/assets/[1-9][0-9]*$").match(url.path()).hasMatch()) return true;
        const QString prefix = "/repos/" + QString(Repository) + "/contents/docs/releases/";
        if (!url.path().startsWith(prefix) || !url.path().endsWith(".md")) return false;
        const auto version = url.path().mid(prefix.size(), url.path().size()-prefix.size()-3);
        const auto query = QUrlQuery(url).queryItems();
        return parseVersion(version).valid && !version.contains('/') && query.size()==1 &&
            query.front().first=="ref" && query.front().second=="v"+version;
    }

    bool allowedDownloadUrl(const QUrl& url)
    {
        if (!url.isValid() || url.scheme() != "https" || (url.port(-1) != -1 && url.port(-1) != 443) ||
            !url.userInfo().isEmpty() || url.hasFragment()) return false;
        if (canAuthorize(url)) return true;
        if (url.host() == "github.com")
        {
            if (!url.path().startsWith(RepoWeb)) return false;
            const auto parts = url.path().mid(RepoWeb.size()).split('/');
            return parts.size() == 2 && parts[0] != "." && parts[0] != ".." && !parts[0].isEmpty() &&
                   parts[1] != "." && parts[1] != ".." && !parts[1].isEmpty();
        }
        return QStringList{"release-assets.githubusercontent.com", "objects.githubusercontent.com", "github-releases.githubusercontent.com"}.contains(url.host());
    }

    QByteArray sha256File(const QString& filename, const std::function<bool()>& cancelled)
    {
        QFile file(filename);
        require(file.open(QIODevice::ReadOnly), "Cannot read file for checksum verification");
        QCryptographicHash hash(QCryptographicHash::Sha256);
        while (!file.atEnd())
        {
            checkCancel(cancelled);
            const auto bytes = file.read(65536);
            require(!bytes.isEmpty(), "Cannot finish file checksum verification");
            hash.addData(bytes);
        }
        return hash.result().toHex();
    }

    InstallResult installSideBySide(const InstallRequest& request)
    {
        checkCancel(request.cancelled);
        require(parseVersion(request.manifest.version).valid && request.manifest.archiveRoot == "MotionForge" &&
                hexDigest(request.manifest.sha256), "Invalid installation request");
        const QString current = realDirectory(request.currentDirectory);
        const QString parent = realDirectory(request.destinationParent);
        require(!inside(parent, current), "Choose a parent folder outside the current MotionForge installation");
        const QFileInfo archiveInfo(request.archivePath);
        require(archiveInfo.isFile() && !linkOrReparse(request.archivePath) && archiveInfo.size() == request.manifest.size &&
                archiveInfo.size() > 0 && archiveInfo.size() <= MaxPackageBytes, "Downloaded package size mismatch");
        if (request.progress) request.progress("Verifying downloaded package", -1);
        require(sha256File(request.archivePath, request.cancelled) == request.manifest.sha256, "Package checksum failed. Nothing was installed.");

        int zipError = 0;
        Zip archive(zip_open(request.archivePath.toUtf8().constData(), ZIP_RDONLY, &zipError));
        require(bool(archive), "Cannot open update ZIP");
        quint64 expanded = 0;
        const auto entries = inventory(archive.get(), expanded);
        QVector<UserFile> userFiles;
        quint64 userBytes = 0;
        for (const QString& folder : QStringList{"Data", "Projects", "Skins", "Packs", "Particles", "Schematics"})
            userInventory(current, folder, userFiles, userBytes, request.cancelled);
        const QStorageInfo storage(parent);
        const quint64 requiredBytes = expanded + 2 * userBytes + 256ull * 1024 * 1024;
        require(storage.isValid() && storage.isReady() && storage.bytesAvailable() >= 0 &&
                quint64(storage.bytesAvailable()) >= requiredBytes,
                "There is not enough free disk space for the update and its recovery copy");

        QTemporaryDir staging(QDir(parent).filePath(".motionforge-update-XXXXXX"));
        require(staging.isValid(), "Cannot create an update staging folder in the selected location");
        const QString root = QDir(staging.path()).filePath("MotionForge");
        QHash<QString, QByteArray> extracted;
        for (int i = 0; i < entries.size(); i++)
        {
            checkCancel(request.cancelled);
            const auto& entry = entries[i];
            const auto destination = QDir(staging.path()).filePath(entry.path);
            if (entry.directory) require(QDir().mkpath(destination), "Cannot create update directory");
            else extracted.insert(entry.path.mid(QString("MotionForge/").size()), extract(archive.get(), entry, destination, request.cancelled));
            if (request.progress) request.progress("Extracting verified update", (i + 1) * 40 / entries.size());
        }
        require(extracted.contains("installation-manifest.json"), "Update package is missing its installation manifest");
        const auto shipped = installationFiles(readSmall(QDir(root).filePath("installation-manifest.json"), 16 * 1024 * 1024), request.manifest.version, true);
        require(shipped.size() + 1 == extracted.size(), "Update installation manifest does not cover every packaged file");
        for (auto it = shipped.begin(); it != shipped.end(); ++it)
            require(extracted.value(it.key()) == it.value(), "An extracted update file failed checksum verification");
        require(readSmall(QDir(root).filePath("VERSION"), 256).trimmed() == request.manifest.version.toUtf8(), "Update package version mismatch");
        require(shipped.contains("vcomp140.dll") && shipped.contains("Data/Languages/english.milanguage"), "Update package is missing required runtime files");
        verifyPe(QDir(root).filePath("MotionForge.exe"));

        QHash<QString, QByteArray> previousShipped;
        const QString previousManifest = QDir(current).filePath("installation-manifest.json");
        if (QFileInfo::exists(previousManifest) && !linkOrReparse(previousManifest))
        {
            try { previousShipped = installationFiles(readSmall(previousManifest, 16 * 1024 * 1024), {}, false); }
            catch (const std::exception&) { previousShipped.clear(); }
        }

        QString finalDirectory = QDir(parent).filePath("MotionForge-" + request.manifest.version);
        if (QFileInfo::exists(finalDirectory)) finalDirectory += '-' + QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
        require(!QFileInfo::exists(finalDirectory), "The new version folder already exists");
        InstallResult result;
        QSet<QString> copiedProjects;
        QJsonArray copies, conflicts;
        for (int i = 0; i < userFiles.size(); i++)
        {
            checkCancel(request.cancelled);
            const auto& item = userFiles[i];
            const QString source = QDir(current).filePath(item.relative);
            const QString destination = QDir(root).filePath(item.relative);
            const QString recovery = QDir(root).filePath("UpdateRecovery/" + item.relative);
            const QByteArray originalHash = copyUserFile(source, recovery, item, request.cancelled);
            const bool preference = QStringList{"Data/settings.midata", "Data/recent.midata", "Data/key.midata"}.contains(item.relative);
            const bool userFolder = item.relative.startsWith("Projects/") || item.relative.startsWith("Skins/") || item.relative.startsWith("Packs/");
            const bool unchangedDefault = previousShipped.value(item.relative) == originalHash;
            const bool destinationExists = QFileInfo::exists(destination);
            if (preference || userFolder || !destinationExists)
            {
                require(!QFileInfo(destination).isDir(), "User data conflicts with a directory in the new version");
                copyUserFile(source, destination, item, request.cancelled);
                copies.append(item.relative);
                result.copiedFiles++;
                if (item.relative.startsWith("Projects/")) copiedProjects.insert(item.relative.normalized(QString::NormalizationForm_C).toCaseFolded());
            }
            else if (!unchangedDefault && extracted.value(item.relative) != originalHash)
            {
                result.preservedConflicts.append(item.relative);
                conflicts.append(item.relative);
            }
            if (request.progress) request.progress("Copying user data and recovery snapshot", 40 + (i + 1) * 55 / std::max(1, userFiles.size()));
        }

        QVector<UserFile> afterFiles;
        quint64 afterBytes = 0;
        for (const QString& folder : QStringList{"Data", "Projects", "Skins", "Packs", "Particles", "Schematics"})
            userInventory(current, folder, afterFiles, afterBytes, request.cancelled);
        require(afterBytes == userBytes && afterFiles.size() == userFiles.size(), "User data changed during the update; please save and try again");
        for (int i = 0; i < userFiles.size(); i++)
            require(afterFiles[i].relative == userFiles[i].relative && afterFiles[i].size == userFiles[i].size &&
                    afterFiles[i].modified == userFiles[i].modified, "User data changed during the update; please save and try again");

        int legacyRemapped = 0, recentRemapped = 0;
        try { legacyRemapped = remapRecentProjects(QDir(root).filePath("Data/settings.midata"), "recent_files", current, finalDirectory, copiedProjects); }
        catch (const std::exception&) { legacyRemapped = -1; }
        try { recentRemapped = remapRecentProjects(QDir(root).filePath("Data/recent.midata"), "list", current, finalDirectory, copiedProjects); }
        catch (const std::exception&) { recentRemapped = -1; }
        if (legacyRemapped < 0 || recentRemapped < 0)
            result.warnings.append("Some recent-project paths were left unchanged; use Open project to select the copied files.");
        if (!result.preservedConflicts.isEmpty())
            result.warnings.append("Some custom files conflict with newer bundled files. Their original bytes are in UpdateRecovery; see update-recovery.json before restoring a custom file.");
        result.warnings.append("External project paths and asset references were retained. The previous installation is kept so existing references continue to resolve.");

        const QJsonObject recovery{{"schema", 1}, {"version", request.manifest.version}, {"source_commit", request.manifest.sourceCommit},
            {"previous_installation", current}, {"created_utc", QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
            {"copied_files", copies}, {"preserved_conflicts", conflicts},
            {"recent_projects_remapped", std::max(0, legacyRemapped) + std::max(0, recentRemapped)},
            {"recent_list_entries_remapped", recentRemapped}, {"legacy_recent_entries_remapped", legacyRemapped},
            {"recovery_directory", "UpdateRecovery"}, {"previous_installation_modified", false}};
        writeJson(QDir(root).filePath("update-recovery.json"), recovery);
        checkCancel(request.cancelled);
        require(QDir().rename(root, finalDirectory), "Cannot finish the new installation; the previous version was retained");
        result.directory = finalDirectory;
        result.recoveryReport = QDir(finalDirectory).filePath("update-recovery.json");
        if (request.progress) request.progress("New version installed; previous version retained", 100);
        return result;
    }
}
