#include "../../CppProject/Update/UpdateCore.hpp"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QTemporaryDir>
#include <functional>
#include <iostream>
#include <stdexcept>

#define ZIP_STATIC
#include <zip.h>

using namespace MotionForge::Updates;

namespace
{
    int checks = 0;

    void check(bool condition, const char* message)
    {
        ++checks;
        if (!condition) throw std::runtime_error(message);
    }

    template<class Function> void rejected(Function function, const char* message)
    {
        bool failed = false;
        try { function(); }
        catch (const std::exception&) { failed = true; }
        check(failed, message);
    }

    QByteArray digest(const QByteArray& bytes)
    {
        return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex();
    }

    QByteArray json(const QJsonObject& value)
    {
        return QJsonDocument(value).toJson(QJsonDocument::Compact);
    }

    void writeFile(const QString& path, const QByteArray& contents)
    {
        check(QDir().mkpath(QFileInfo(path).absolutePath()), "Create fixture directory");
        QFile file(path);
        check(file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size(), "Write fixture file");
    }

    QByteArray readFile(const QString& path)
    {
        QFile file(path);
        check(file.open(QIODevice::ReadOnly), "Read installed fixture file");
        return file.readAll();
    }

    QMap<QString, QByteArray> snapshot(const QString& root)
    {
        QMap<QString, QByteArray> result;
        QDirIterator iterator(root, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
        while (iterator.hasNext())
        {
            const QString path = iterator.next();
            result.insert(QDir(root).relativeFilePath(path), sha256File(path));
        }
        return result;
    }

    struct ZipEntry
    {
        QString name;
        QByteArray bytes;
        zip_uint8_t system = ZIP_OPSYS_DOS;
        zip_uint32_t attributes = 0;
    };

    QByteArray fakePe()
    {
        QByteArray bytes(128, '\0');
        bytes.replace(0, 2, "MZ");
        bytes[60] = 64;
        bytes.replace(64, 4, QByteArray("PE\0\0", 4));
        bytes[68] = char(0x64); bytes[69] = char(0x86);
        bytes[88] = char(0x0b); bytes[89] = char(0x02);
        return bytes;
    }

    struct Fixture
    {
        QTemporaryDir temporary;
        QString current;
        QString parent;
        QString archive;

        Fixture()
        {
            check(temporary.isValid(), "Create fixture temporary directory");
            current = temporary.path() + "/old";
            parent = temporary.path() + "/next";
            archive = temporary.path() + "/update.zip";
            check(QDir().mkpath(current) && QDir().mkpath(parent), "Create fixture installation roots");
        }

        Manifest package(const QVector<ZipEntry>& extra = {},
                         const std::function<void(QJsonObject&)>& changeInventory = {})
        {
            QVector<ZipEntry> entries{
                {"MotionForge/MotionForge.exe", fakePe()},
                {"MotionForge/vcomp140.dll", "runtime"},
                {"MotionForge/VERSION", "2.0.0\n"},
                {"MotionForge/Data/Languages/english.milanguage", "new-language"},
                {"MotionForge/Data/default.midata", "new-default"},
                {"MotionForge/Data/custom-default.midata", "new-custom-default"},
                {"MotionForge/Data/settings.midata", "{}"}
            };
            QJsonObject files;
            for (const auto& entry : entries)
                files.insert(entry.name.mid(12), QString::fromLatin1(digest(entry.bytes)));
            QJsonObject inventory{{"schema", 1}, {"version", "2.0.0"}, {"files", files}};
            if (changeInventory) changeInventory(inventory);
            entries.append({"MotionForge/installation-manifest.json", json(inventory)});
            for (const auto& entry : extra) entries.append(entry);

            int error = 0;
            zip_t* zip = zip_open(archive.toUtf8().constData(), ZIP_CREATE | ZIP_TRUNCATE, &error);
            check(zip != nullptr, "Create ZIP fixture");
            for (const auto& entry : entries)
            {
                auto* source = zip_source_buffer(zip, entry.bytes.constData(), zip_uint64_t(entry.bytes.size()), 0);
                check(source != nullptr, "Create ZIP entry data");
                const auto index = zip_file_add(zip, entry.name.toUtf8().constData(), source, ZIP_FL_ENC_UTF_8);
                check(index >= 0, "Add ZIP entry");
                check(zip_file_set_external_attributes(zip, zip_uint64_t(index), 0, entry.system, entry.attributes) == 0,
                      "Set ZIP entry attributes");
            }
            check(zip_close(zip) == 0, "Finish ZIP fixture");
            Manifest manifest;
            manifest.version = "2.0.0";
            manifest.tag = "v2.0.0";
            manifest.asset = "MotionForge-2.0.0-windows-x64.zip";
            manifest.sourceCommit = QString(40, 'a');
            manifest.archiveRoot = "MotionForge";
            manifest.sha256 = sha256File(archive);
            manifest.size = QFileInfo(archive).size();
            return manifest;
        }

        InstallRequest request(const Manifest& manifest) const
        {
            InstallRequest result;
            result.archivePath = archive;
            result.currentDirectory = current;
            result.destinationParent = parent;
            result.manifest = manifest;
            return result;
        }
    };

    QJsonObject asset(qint64 id, const QString& name, qint64 size, const QByteArray& hash = {})
    {
        QJsonObject result{{"state", "uploaded"}, {"id", double(id)}, {"name", name}, {"size", double(size)},
                           {"url", assetUrl(id).toString()}};
        if (!hash.isEmpty()) result.insert("digest", "sha256:" + QString::fromLatin1(hash));
        return result;
    }

    QJsonObject release(const QString& version, bool beta = false, bool draft = false)
    {
        return {{"draft", draft}, {"prerelease", beta}, {"tag_name", 'v' + version},
                {"assets", QJsonArray{asset(10, "MotionForge-" + version + "-windows-x64.zip", 1000),
                                      asset(11, "update-manifest.json", 256)}}};
    }

    void versionsAndChannels()
    {
        const QStringList ordered{"1.0.0-alpha", "1.0.0-alpha.1", "1.0.0-alpha.beta", "1.0.0-beta",
                                  "1.0.0-beta.2", "1.0.0-beta.11", "1.0.0-rc.1", "1.0.0", "1.0.1", "2.0.0"};
        for (int i = 0; i < ordered.size(); ++i)
        {
            check(parseVersion(ordered[i]).valid, "Valid SemVer rejected");
            for (int j = 0; j < ordered.size(); ++j)
                check(compareVersions(parseVersion(ordered[i]), parseVersion(ordered[j])) == (i < j ? -1 : i > j ? 1 : 0),
                      "SemVer precedence differs from specification");
        }
        for (const auto& invalid : QStringList{"", "1", "1.2", "01.2.3", "1.02.3", "1.2.03", "1.2.3-01", "1.2.3-a..b",
                                               "1.2.3+", "1.2.3\n", "1.2.3 ", "V1.2.3", "1.2.3-β"})
            check(!parseVersion(invalid).valid, "Invalid SemVer accepted");
        check(parseVersion("v1.2.3+001").valid, "Version tag/build metadata rejected");
        check(compareVersions(parseVersion("1.2.3+a"), parseVersion("1.2.3+b")) == 0, "Build metadata affects precedence");
        check(compareVersions(parseVersion("999999999999999999999.0.0"), parseVersion("1000000000000000000000.0.0")) < 0,
              "Version numbers overflow native integers");

        const auto releases = parseReleases(QJsonDocument(QJsonArray{release("1.2.0"), release("1.3.0-beta.2", true),
            release("4.0.0", false, true), release("1.3.0-beta.1"), release("1.1.0")}).toJson());
        check(releases.size() == 4, "Draft release was included");
        const auto stable = newestRelease(releases, "1.1.0", false);
        const auto beta = newestRelease(releases, "1.1.0", true);
        check(stable && stable->version == "1.2.0", "Stable channel selected a prerelease");
        check(beta && beta->version == "1.3.0-beta.2", "Beta channel selected by date/lexical order");
        check(!newestRelease(releases, "1.3.0-beta.2", false), "Channel switch silently downgrades installed beta");
        check(!newestRelease(releases, "9.0.0", true), "Updater selected a downgrade");
        auto duplicate = release("1.2.0");
        auto assets = duplicate["assets"].toArray();
        assets.append(asset(12, "update-manifest.json", 256));
        duplicate["assets"] = assets;
        check(parseReleases(QJsonDocument(QJsonArray{duplicate}).toJson()).isEmpty(), "Ambiguous duplicate update assets accepted");
    }

    void urlsAndManifest()
    {
        check(canAuthorize(releasesUrl()) && canAuthorize(assetUrl(123)), "GitHub API authorization policy rejects repository assets");
        for (const auto& invalid : QStringList{"http://api.github.com/repos/KBRDevUz/MotionForge/releases",
            "https://api.github.com.evil.test/repos/KBRDevUz/MotionForge/releases", "https://api.github.com/repos/other/repo/releases",
            "https://api.github.com:444/repos/KBRDevUz/MotionForge/releases", "https://user@api.github.com/repos/KBRDevUz/MotionForge/releases",
            "https://api.github.com/repos/KBRDevUz/MotionForge/releases#secret", "https://api.github.com/repos/KBRDevUz/MotionForge/releases/../issues"})
            check(!canAuthorize(QUrl(invalid)), "Authorization token allowed outside exact GitHub repository API");
        for (const auto& valid : QStringList{"https://release-assets.githubusercontent.com/path?signature=abc",
            "https://objects.githubusercontent.com/path", "https://github-releases.githubusercontent.com/path",
            "https://github.com/KBRDevUz/MotionForge/releases/download/v1.2.0/MotionForge.zip"})
        {
            check(allowedDownloadUrl(QUrl(valid)), "GitHub release redirect blocked");
            check(!canAuthorize(QUrl(valid)), "Authorization token allowed on download redirect");
        }
        for (const auto& invalid : QStringList{"http://release-assets.githubusercontent.com/path", "file:///tmp/update.zip",
            "https://release-assets.githubusercontent.com.evil.test/path", "https://github.com/other/repo/releases/download/v1/file",
            "https://github.com/KBRDevUz/MotionForge/releases/download/../file", "https://objects.githubusercontent.com:444/file"})
            check(!allowedDownloadUrl(QUrl(invalid)), "Unsafe download redirect accepted");
        rejected([] { releasesUrl(11); }, "Unbounded release pagination accepted");

        const Release selected = parseReleases(QJsonDocument(QJsonArray{release("1.2.0")}).toJson()).front();
        QJsonObject object{{"schema", 1}, {"version", "1.2.0"}, {"tag", "v1.2.0"}, {"channel", "stable"},
            {"platform", "windows-x64"}, {"asset", selected.package.name}, {"sha256", QString(64, 'a')},
            {"size", 1000}, {"archive_root", "MotionForge"}, {"source_commit", QString(40, 'b')}};
        check(parseManifest(json(object), selected).size == 1000, "Valid release manifest rejected");
        for (const auto& key : QStringList{"version", "tag", "channel", "platform", "asset", "sha256", "archive_root", "source_commit"})
        {
            auto invalid = object; invalid[key] = "wrong";
            rejected([&] { parseManifest(json(invalid), selected); }, "Mismatched release manifest accepted");
        }
        for (const auto value : {0.0, 1.5, 1001.0, -1.0})
        {
            auto invalid = object; invalid["size"] = value;
            rejected([&] { parseManifest(json(invalid), selected); }, "Invalid release size accepted");
        }
        auto fractionalSchema = object; fractionalSchema["schema"] = 1.5;
        rejected([&] { parseManifest(json(fractionalSchema), selected); }, "Fractional manifest schema accepted");
        auto pinned = selected;
        pinned.manifest.digest = digest(json(object));
        pinned.package.digest = QByteArray(64, 'a');
        check(parseManifest(json(object), pinned).version == "1.2.0", "Matching GitHub digests rejected");
        pinned.package.digest = QByteArray(64, 'c');
        rejected([&] { parseManifest(json(object), pinned); }, "GitHub package digest mismatch accepted");
        pinned = selected; pinned.manifest.digest = QByteArray(64, 'd');
        rejected([&] { parseManifest(json(object), pinned); }, "GitHub manifest digest mismatch accepted");
    }

    void migration()
    {
        Fixture fixture;
        const QString project = fixture.current + "/Projects/demo.miproject";
        const QString external = fixture.temporary.path() + "/external.miproject";
        writeFile(project, "project-data");
        writeFile(external, "external-project");
        writeFile(fixture.current + "/Skins/custom.png", "skin-data");
        writeFile(fixture.current + "/Packs/custom.zip", "pack-data");
        writeFile(fixture.current + "/Data/default.midata", "old-default");
        writeFile(fixture.current + "/Data/custom-default.midata", "user-edited-default");
        writeFile(fixture.current + "/Data/new-user.midata", "custom-data");
        writeFile(fixture.current + "/Data/key.midata", "private-settings");
        writeFile(fixture.current + "/Data/settings.midata", json({{"theme", "dark"}, {"recent_files", QJsonArray{
            QJsonObject{{"filename", project}}, QJsonObject{{"filename", external}}}}}));
        writeFile(fixture.current + "/Data/recent.midata", json({{"list", QJsonArray{
            QJsonObject{{"filename", project}, {"name", "Scene"}, {"author", "Animator"}, {"description", "Keep this"},
                        {"thumbnail", "preview-data"}, {"last_opened", 456}, {"pinned", true}},
            QJsonObject{{"filename", external}, {"name", "External"}, {"pinned", false}}}}}));
        writeFile(fixture.current + "/installation-manifest.json", json({{"schema", 1}, {"version", "1.0.0"},
            {"files", QJsonObject{{"Data/default.midata", QString::fromLatin1(digest("old-default"))},
                                  {"Data/custom-default.midata", QString::fromLatin1(digest("original-custom-default"))}}}}));
        const auto original = snapshot(fixture.current);
        const auto manifest = fixture.package();
        const auto result = installSideBySide(fixture.request(manifest));
        check(result.directory == fixture.parent + "/MotionForge-2.0.0", "Wrong side-by-side destination");
        check(snapshot(fixture.current) == original, "Updater changed original installation");
        check(readFile(external) == "external-project", "Updater changed external project");
        check(readFile(result.directory + "/Projects/demo.miproject") == "project-data", "Project was not migrated");
        check(readFile(result.directory + "/Skins/custom.png") == "skin-data", "Skin was not migrated");
        check(readFile(result.directory + "/Packs/custom.zip") == "pack-data", "Pack was not migrated");
        check(readFile(result.directory + "/Data/default.midata") == "new-default", "Old bundled default replaced new bundled default");
        check(readFile(result.directory + "/Data/custom-default.midata") == "new-custom-default", "Custom conflict replaced new bundled file");
        check(readFile(result.directory + "/Data/new-user.midata") == "custom-data", "User-created Data file was lost");
        check(readFile(result.directory + "/Data/key.midata") == "private-settings", "Settings were not preserved");
        check(readFile(result.directory + "/UpdateRecovery/Data/custom-default.midata") == "user-edited-default", "Conflict recovery bytes missing");
        check(result.preservedConflicts.contains("Data/custom-default.midata") && !result.preservedConflicts.contains("Data/default.midata"),
              "Default/conflict classification is incorrect");
        for (auto it = original.begin(); it != original.end(); ++it)
            if (!it.key().startsWith("installation-manifest"))
                check(sha256File(result.directory + "/UpdateRecovery/" + it.key()) == it.value(), "Recovery snapshot differs from original user file");
        const auto settings = QJsonDocument::fromJson(readFile(result.directory + "/Data/settings.midata")).object();
        check(settings["theme"] == "dark", "Preferences changed during recent-project remapping");
        const auto recent = QJsonDocument::fromJson(readFile(result.directory + "/Data/recent.midata")).object()["list"].toArray();
        check(recent[0].toObject()["filename"].toString() == result.directory + "/Projects/demo.miproject", "Internal recent project not remapped");
        check(recent[1].toObject()["filename"].toString() == external, "External recent project path changed");
        const auto internalRecent = recent[0].toObject();
        check(internalRecent["name"] == "Scene" && internalRecent["author"] == "Animator" &&
              internalRecent["description"] == "Keep this" && internalRecent["thumbnail"] == "preview-data" &&
              internalRecent["last_opened"] == 456 && internalRecent["pinned"] == true,
              "Recent-project metadata changed during path remapping");
        check(QJsonDocument::fromJson(readFile(result.recoveryReport)).object()["previous_installation_modified"] == false,
              "Recovery report missing old-install preservation record");
        const auto second = installSideBySide(fixture.request(manifest));
        check(second.directory != result.directory && QFileInfo::exists(result.directory + "/MotionForge.exe"), "Existing destination was overwritten");

        Fixture unicode;
        unicode.archive = unicode.temporary.path() + "/янгилаш-日本語.zip";
        unicode.parent += "/é-янги";
        check(QDir().mkpath(unicode.parent), "Create Unicode destination fixture");
        writeFile(unicode.current + "/Projects/саҳна.miproject", "unicode-project");
        const auto unicodeResult = installSideBySide(unicode.request(unicode.package()));
        check(readFile(unicodeResult.directory + "/Projects/саҳна.miproject") == "unicode-project", "Unicode archive/user paths failed");
    }

    void rejectedPackages()
    {
        const QStringList unsafe{"/escape", "MotionForge/../escape", "MotionForge/..\\escape", "MotionForge/Data/x:stream",
            "MotionForge/Data/NUL.txt", "MotionForge/Data/COM¹.txt", "MotionForge/Data/trailing.", "MotionForge/Data/trailing ",
            "MotionForge/Data//double", "MotionForge/UpdateRecovery/data", "MotionForge/update-recovery.json", "OtherRoot/file"};
        for (const auto& name : unsafe)
        {
            Fixture fixture;
            const auto manifest = fixture.package({{name, "unsafe"}});
            rejected([&] { installSideBySide(fixture.request(manifest)); }, "Unsafe archive path accepted");
            check(QDir(fixture.parent).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden).isEmpty(), "Rejected archive left a target installation");
        }
        const QVector<QVector<ZipEntry>> invalidEntries{
            {{"MotionForge/Data/Case/a", "a"}, {"MotionForge/Data/case/b", "b"}},
            {{"MotionForge/Data/\u00e9/a", "a"}, {"MotionForge/Data/e\u0301/b", "b"}},
            {{"MotionForge/Data/clash", "a"}, {"MotionForge/Data/clash/b", "b"}},
            {{"MotionForge/Data/link", "../outside", ZIP_OPSYS_UNIX, zip_uint32_t(0120777u << 16)}},
            {{"MotionForge/Data/junction/", {}, ZIP_OPSYS_DOS, 0x410u}},
            {{"MotionForge/Data/extra", "unlisted"}}
        };
        for (const auto& extra : invalidEntries)
        {
            Fixture fixture;
            const auto manifest = fixture.package(extra);
            rejected([&] { installSideBySide(fixture.request(manifest)); }, "Unsafe or unmanifested archive entry accepted");
        }
        Fixture wrongHash;
        auto manifest = wrongHash.package();
        manifest.sha256 = QByteArray(64, '0');
        rejected([&] { installSideBySide(wrongHash.request(manifest)); }, "Wrong archive digest accepted");
        manifest = wrongHash.package(); manifest.size++;
        rejected([&] { installSideBySide(wrongHash.request(manifest)); }, "Wrong archive size accepted");
        Fixture wrongInventory;
        manifest = wrongInventory.package({}, [](QJsonObject& inventory) {
            auto files = inventory["files"].toObject(); files["MotionForge.exe"] = QString(64, '0'); inventory["files"] = files;
        });
        rejected([&] { installSideBySide(wrongInventory.request(manifest)); }, "Wrong extracted-file digest accepted");
        Fixture wrongVersion;
        manifest = wrongVersion.package({}, [](QJsonObject& inventory) { inventory["version"] = "1.0.0"; });
        rejected([&] { installSideBySide(wrongVersion.request(manifest)); }, "Wrong installation version accepted");
    }

    void cancellationAndSourceGuards()
    {
        Fixture fixture;
        writeFile(fixture.current + "/Projects/a.miproject", QByteArray(200000, 'a'));
        const auto original = snapshot(fixture.current);
        const auto manifest = fixture.package();
        auto request = fixture.request(manifest);
        request.cancelled = [] { return true; };
        rejected([&] { installSideBySide(request); }, "Pre-install cancellation ignored");
        bool cancel = false;
        request.cancelled = [&] { return cancel; };
        request.progress = [&](const QString& text, int) { if (text == "Copying user data and recovery snapshot") cancel = true; };
        rejected([&] { installSideBySide(request); }, "Mid-migration cancellation ignored");
        check(snapshot(fixture.current) == original, "Cancellation changed the source installation");
        check(QDir(fixture.parent).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden).isEmpty(), "Cancellation left a partial target");
        request = fixture.request(manifest); request.destinationParent = fixture.current;
        rejected([&] { installSideBySide(request); }, "Target inside source installation accepted");
        check(QDir().mkpath(fixture.current + "/nested"), "Create nested destination fixture");
        request.destinationParent = fixture.current + "/nested";
        rejected([&] { installSideBySide(request); }, "Nested target inside source accepted");
        request = fixture.request(manifest);
        request.currentDirectory = QDir::rootPath();
        rejected([&] { installSideBySide(request); }, "Drive-root source containment was bypassed");

        Fixture changing;
        writeFile(changing.current + "/Projects/a.miproject", "first-version");
        auto changingRequest = changing.request(changing.package());
        changingRequest.progress = [&](const QString& text, int) {
            if (text == "Extracting verified update") writeFile(changing.current + "/Projects/a.miproject", "edited-after-inventory");
        };
        rejected([&] { installSideBySide(changingRequest); }, "User data change during installation ignored");
        check(readFile(changing.current + "/Projects/a.miproject") == "edited-after-inventory", "Updater discarded a concurrent source change");

#ifndef Q_OS_WIN
        Fixture linked;
        writeFile(linked.temporary.path() + "/outside", "outside-user-data");
        check(QDir().mkpath(linked.current + "/Projects"), "Create link fixture directory");
        check(QFile::link(linked.temporary.path() + "/outside", linked.current + "/Projects/link"), "Create source symlink fixture");
        const auto linkedManifest = linked.package();
        rejected([&] { installSideBySide(linked.request(linkedManifest)); }, "Source user-data symlink followed");
        check(readFile(linked.temporary.path() + "/outside") == "outside-user-data", "Updater modified linked external data");
#endif
    }
}

int main(int argc, char** argv)
{
    QCoreApplication application(argc, argv);
    try
    {
        versionsAndChannels();
        urlsAndManifest();
        migration();
        rejectedPackages();
        cancellationAndSourceGuards();
        std::cout << "Updater tests passed (" << checks << " checks)\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Updater test failed after " << checks << " checks: " << error.what() << '\n';
        return 1;
    }
}
