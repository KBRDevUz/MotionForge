#include "../../CppProject/Recovery/RecoveryStore.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QTemporaryDir>
#include <QUuid>
#include <functional>
#include <iostream>
#include <stdexcept>
#ifdef Q_OS_UNIX
#include <csignal>
#include <sys/resource.h>
#endif

using namespace MotionForge::Recovery;

namespace
{
    void check(bool condition, const char* expression, int line)
    {
        if (!condition) throw std::runtime_error(std::string("line ") + std::to_string(line) + ": " + expression);
    }
#define CHECK(expression) check(bool(expression), #expression, __LINE__)

    QString session()
    {
        return QUuid::createUuid().toString(QUuid::WithoutBraces);
    }

    QByteArray project(const QString& name = "Original", const QString& asset = QString())
    {
        QJsonArray resources;
        if (!asset.isEmpty()) resources.append(QJsonObject{{"id", 1}, {"filename", asset}});
        return QJsonDocument(QJsonObject{{"format", 34}, {"created_in", "test"},
            {"project", QJsonObject{{"name", name}}}, {"templates", QJsonArray{}},
            {"timelines", QJsonArray{QJsonObject{{"position", QJsonArray{1.5, 2, -3}}}}},
            {"resources", resources}, {"environment", QJsonObject{{"wind", 4}}},
            {"render", QJsonObject{{"samples", 64}}}}).toJson(QJsonDocument::Compact);
    }

    void put(const QString& path, const QByteArray& bytes)
    {
        CHECK(QDir().mkpath(QFileInfo(path).absolutePath()));
        QFile file(path);
        CHECK(file.open(QIODevice::WriteOnly));
        CHECK(file.write(bytes) == bytes.size());
        CHECK(file.flush());
    }

    QByteArray get(const QString& path)
    {
        QFile file(path);
        CHECK(file.open(QIODevice::ReadOnly));
        const auto result = file.readAll();
        CHECK(file.error() == QFile::NoError);
        return result;
    }

    struct Fixture
    {
        QTemporaryDir temp;
        const QString id = session();
        const QString root = temp.path() + "/Recovery";
        Store store{root, id};
        QString error;
        Fixture() { CHECK(temp.isValid()); }
        QString save(const QByteArray& bytes = project(), int keep = 3,
            const QString& source = {}, const QString& file = {})
        {
            const auto result = store.write(bytes, file, source, "test", keep, &error);
            if (result.isEmpty()) throw std::runtime_error(error.toStdString());
            return result;
        }
        int workspaces() const
        {
            return QDir(root + "/workspaces").entryList(QDir::Dirs | QDir::NoDotAndDotDot).size();
        }
    };

    void unsavedAndUnicode()
    {
        Fixture f;
        const auto bytes = project(QString::fromUtf8("Sahna — 雪 ❄"));
        const auto path = f.save(bytes);
        Snapshot entry;
        QByteArray recovered;
        CHECK(f.store.isSnapshotPath(path));
        CHECK(f.store.inspect(path, &entry, &recovered, &f.error));
        CHECK(entry.projectFile.isEmpty() && entry.sourceDirectory.isEmpty());
        auto document = QJsonDocument::fromJson(recovered).object();
        CHECK(document.contains("_motionforge_recovery"));
        document.remove("_motionforge_recovery");
        CHECK(document == QJsonDocument::fromJson(bytes).object());
        CHECK(f.store.list(true, &f.error).isEmpty());
        CHECK(Store(f.root, session()).list(true, &f.error).size() == 1);
        CHECK(f.store.list(false, &f.error).size() == 1);
        const auto first = f.store.workspace(&f.error), second = f.store.workspace(&f.error);
        CHECK(!first.isEmpty() && !second.isEmpty() && first != second);
        const auto restored = f.store.prepareRestore(path, {}, &f.error);
        CHECK(!restored.isEmpty() && restored != first && restored != second);
        CHECK(QFileInfo(restored + "/.motionforge-workspace.json").isFile());
        CHECK(get(path) == recovered);
    }

    void atomicProjectSave()
    {
        Fixture f;
        const QString path = f.temp.path() + QString::fromUtf8("/Loyiha 雪.miproject");
        const auto original = project("Saved original");
        put(path, original);
        CHECK(!writeProject(path, "{truncated", &f.error));
        CHECK(get(path) == original);
        CHECK(!writeProject(path, "{}", &f.error));
        CHECK(get(path) == original);
        CHECK(!writeProject(f.temp.path() + "/missing/scene.miproject", project(), &f.error));
        const auto updated = project("Saved update");
        CHECK(writeProject(path, updated, &f.error));
        CHECK(get(path) == updated);
#ifdef Q_OS_UNIX
        const QString link = f.temp.path() + "/linked.miproject";
        CHECK(QFile::link(path, link));
        CHECK(!writeProject(link, original, &f.error));
        CHECK(get(path) == updated);
#endif
    }

    void retentionAndTampering()
    {
        Fixture f;
        const auto first = f.save(project("one"), 2), second = f.save(project("two"), 2);
        const auto third = f.save(project("three"), 2);
        CHECK(!QFileInfo::exists(first));
        CHECK(QFileInfo::exists(second) && QFileInfo::exists(third));
        CHECK(f.store.list(false, &f.error).size() == 2);
        const QString unknown = QFileInfo(third).absolutePath() + "/user-notes.txt";
        put(unknown, "Do not delete");
        const QByteArray changed(get(second).size(), 'x');
        put(second, changed);
        CHECK(f.store.isSnapshotPath(second));
        CHECK(!f.store.inspect(second, nullptr, nullptr, &f.error));
        const auto fourth = f.save(project("four"), 2);
        CHECK(QFileInfo::exists(third) && QFileInfo::exists(fourth));
        CHECK(get(second) == changed);
        CHECK(get(unknown) == "Do not delete");
        CHECK(f.store.list(false, &f.error).size() == 2);
        CHECK(f.store.inspect(fourth, nullptr, nullptr, &f.error));
    }

    void failedSnapshotPreservesPrevious()
    {
        Fixture f;
        const auto first = f.save();
        const auto original = get(first);
        const auto indexPath = QFileInfo(first).absolutePath() + "/index.json";
        const auto index = get(indexPath);
        CHECK(f.store.write("{}", {}, {}, "bad", 1, &f.error).isEmpty());
        CHECK(get(indexPath) == index && get(first) == original);
        QLockFile lock(QFileInfo(first).absolutePath() + "/index.lock");
        CHECK(lock.tryLock());
        CHECK(f.store.write(project("blocked"), {}, {}, "test", 1, &f.error).isEmpty());
        CHECK(get(indexPath) == index && get(first) == original);
        lock.unlock();
        put(indexPath, "{broken index");
        CHECK(f.store.write(project("blocked"), {}, {}, "test", 1, &f.error).isEmpty());
        CHECK(get(indexPath) == "{broken index" && get(first) == original);
        CHECK(f.store.isSnapshotPath(first));
        CHECK(!f.store.inspect(first, nullptr, nullptr, &f.error));
    }

    void indexCommitFailurePreservesPrevious()
    {
#ifdef Q_OS_UNIX
        Fixture f;
        QStringList previous;
        for (int i = 0; i < 5; ++i) previous.append(f.save(project(QString::number(i)), 5));
        const auto group = QFileInfo(previous.last()).absolutePath();
        const auto oldIndex = get(group + "/index.json");
        const rlim_t limit = rlim_t(QFileInfo(previous.last()).size() + 128);
        CHECK(oldIndex.size() > qint64(limit));
        struct FileSizeLimit
        {
            rlimit old{};
            using Handler = void (*)(int);
            Handler handler = SIG_DFL;
            explicit FileSizeLimit(rlim_t size)
            {
                CHECK(getrlimit(RLIMIT_FSIZE, &old) == 0);
                handler = std::signal(SIGXFSZ, SIG_IGN);
                rlimit limited = old;
                limited.rlim_cur = size;
                CHECK(setrlimit(RLIMIT_FSIZE, &limited) == 0);
            }
            ~FileSizeLimit()
            {
                setrlimit(RLIMIT_FSIZE, &old);
                std::signal(SIGXFSZ, handler);
            }
        };
        QString failed;
        {
            FileSizeLimit fault(limit);
            failed = f.store.write(project("next"), {}, {}, "test", 5, &f.error);
        }
        if (!failed.isEmpty() || f.error.isEmpty())
            std::cerr << "fault detail: snapshot=" << failed.toStdString() << " error=" << f.error.toStdString()
                << " limit=" << limit << " index before=" << oldIndex.size() << " after=" << QFileInfo(group + "/index.json").size() << '\n';
        CHECK(failed.isEmpty() && !f.error.isEmpty());
        CHECK(get(group + "/index.json") == oldIndex);
        for (const auto& path : previous) CHECK(f.store.inspect(path, nullptr, nullptr, &f.error));
        CHECK(f.store.list(false, &f.error).size() == 5);
        // The snapshot completed before the index write failed; no previous snapshot was pruned
        CHECK(QDir(group).entryList({"snapshot-*.miproject"}, QDir::Files).size() == 6);
        const QString ordinary = f.temp.path() + "/ordinary.miproject";
        const auto saved = project("last successful save");
        put(ordinary, saved);
        bool written = true;
        {
            FileSizeLimit fault(512);
            written = writeProject(ordinary, project(QString(4096, 'x')), &f.error);
        }
        CHECK(!written && !f.error.isEmpty());
        CHECK(get(ordinary) == saved);
#else
        std::cout << "  Unix file-size fault injection is not available on this platform\n";
#endif
    }

    void cleanSessionMarkers()
    {
        Fixture f;
        f.save();
        Store startup(f.root, session());
        CHECK(startup.list(true, &f.error).size() == 1);
        CHECK(f.store.markClean(&f.error));
        CHECK(startup.list(true, &f.error).isEmpty());
        CHECK(f.store.list(false, &f.error).size() == 1);
        const QString marker = f.root + "/sessions/" + f.id + ".closed";
        const auto valid = get(marker);
        put(marker, "{truncated");
        CHECK(startup.list(true, &f.error).size() == 1);
        auto changed = QJsonDocument::fromJson(valid).object();
        changed.insert("session", session());
        put(marker, QJsonDocument(changed).toJson());
        CHECK(startup.list(true, &f.error).size() == 1);
        put(marker, valid);
        CHECK(startup.list(true, &f.error).isEmpty());
    }

    void indexSizeLimitPreservesPrevious()
    {
        Fixture f;
        // Long Windows-style project paths can make a 100-entry index exceed its read limit
        const QString source = f.temp.path() + "/" + QString(16000, 'a');
        const QString projectFile = source + "/scene.miproject";
        QString previous;
        QByteArray previousIndex;
        int saved = 0;
        for (; saved < MaxSnapshotsPerProject; ++saved)
        {
            const auto path = f.store.write(project(), projectFile, source, "test", MaxSnapshotsPerProject, &f.error);
            if (path.isEmpty()) break;
            previous = path;
            previousIndex = get(QFileInfo(path).absolutePath() + "/index.json");
        }
        CHECK(saved > 0 && saved < MaxSnapshotsPerProject);
        CHECK(f.error.contains("size limit"));
        CHECK(get(QFileInfo(previous).absolutePath() + "/index.json") == previousIndex);
        CHECK(f.store.inspect(previous, nullptr, nullptr, &f.error));
        CHECK(f.store.list(false, &f.error).size() == saved);
    }

    void restoreSeparateCopy()
    {
        Fixture f;
        const QString source = f.temp.path() + QString::fromUtf8("/Loyiha 雪");
        const QString file = source + "/scene.miproject";
        put(file, project("on disk"));
        put(source + "/textures/skin.png", "original texture");
        put(source + "/empty.bin", {});
        put(source + "/.motionforge-workspace.json", "old workspace marker");
        CHECK(QDir().mkpath(source + "/empty-directory"));
        const auto path = f.save(project("unsaved scene", "textures/skin.png"), 3, source, file);
        const auto snapshot = get(path);
        // A snapshot versions scene JSON; its source assets are copied as they exist when recovered
        put(source + "/textures/skin.png", "current texture");
        const auto destination = f.store.prepareRestore(path, {}, &f.error);
        CHECK(!destination.isEmpty() && destination != source);
        CHECK(get(destination + "/textures/skin.png") == "current texture");
        CHECK(get(destination + "/empty.bin").isEmpty());
        CHECK(QFileInfo(destination + "/empty-directory").isDir());
        CHECK(get(destination + "/scene.miproject") == project("on disk"));
        CHECK(get(destination + "/.motionforge-workspace.json") != "old workspace marker");
        CHECK(get(source + "/textures/skin.png") == "current texture");
        CHECK(get(file) == project("on disk") && get(path) == snapshot);
        put(destination + "/textures/skin.png", "edited recovered copy");
        CHECK(get(source + "/textures/skin.png") == "current texture");
    }

    void cancelledRestoreCleansOnlyWorkspace()
    {
        Fixture f;
        const auto source = f.temp.path() + "/source";
        const QByteArray asset(1024 * 1024, 'a');
        put(source + "/asset.bin", asset);
        const auto path = f.save(project("cancel", "asset.bin"), 3, source);
        const auto snapshot = get(path);
        const int before = f.workspaces();
        bool copiedSome = false;
        const auto restored = f.store.prepareRestore(path, [&](qint64 done, qint64)
        {
            if (done > 0) { copiedSome = true; return false; }
            return true;
        }, &f.error);
        CHECK(copiedSome && restored.isEmpty());
        CHECK(f.workspaces() == before);
        CHECK(get(source + "/asset.bin") == asset);
        CHECK(get(path) == snapshot);
    }

    void unsafeAndMissingSources()
    {
        Fixture f;
        const QString source = f.temp.path() + "/source";
        put(source + "/asset.bin", "asset");
        const auto outside = f.save(project("outside", "../outside.bin"), 3, source);
        CHECK(f.store.prepareRestore(outside, {}, &f.error).isEmpty());
        CHECK(f.workspaces() == 0 && get(source + "/asset.bin") == "asset");
        const auto missing = f.save(project("missing"), 3, f.temp.path() + "/no-such-source");
        CHECK(f.store.prepareRestore(missing, {}, &f.error).isEmpty());
        CHECK(f.workspaces() == 0);
        const auto root = f.save(project("root"), 3, QDir::rootPath());
        CHECK(f.store.prepareRestore(root, {}, &f.error).isEmpty());
        const auto recursive = f.save(project("recursive"), 3, f.temp.path());
        CHECK(f.store.prepareRestore(recursive, {}, &f.error).isEmpty());
#ifdef Q_OS_UNIX
        put(f.temp.path() + "/outside.bin", "outside file");
        CHECK(QFile::link(f.temp.path() + "/outside.bin", source + "/link.bin"));
        const auto linked = f.save(project("linked"), 3, source);
        CHECK(f.store.prepareRestore(linked, {}, &f.error).isEmpty());
        CHECK(get(f.temp.path() + "/outside.bin") == "outside file");
#endif
        CHECK(f.workspaces() == 0);
    }

    void boundedRestore()
    {
        Fixture f;
        const auto source = f.temp.path() + "/source";
        CHECK(QDir().mkpath(source));
        QFile huge(source + "/sparse.bin");
        CHECK(huge.open(QIODevice::WriteOnly));
        CHECK(huge.resize(MaxRestoreBytes + 1));
        huge.close();
        const auto snapshot = f.save(project("too large"), 3, source);
        CHECK(f.store.prepareRestore(snapshot, {}, &f.error).isEmpty());
        CHECK(f.error.contains("8 GiB"));
        CHECK(f.workspaces() == 0 && QFileInfo(huge.fileName()).size() == MaxRestoreBytes + 1);
        CHECK(f.store.inspect(snapshot, nullptr, nullptr, &f.error));
    }

    void unavailableStore()
    {
        Store store({}, session());
        QString error;
        CHECK(store.write(project(), {}, {}, "test", 3, &error).isEmpty() && !error.isEmpty());
        CHECK(store.workspace(&error).isEmpty() && !error.isEmpty());
        CHECK(store.list(false, &error).isEmpty() && !error.isEmpty());
        CHECK(!store.markClean(&error) && !error.isEmpty());
        CHECK(!store.isSnapshotPath("/snapshots/project.miproject"));
    }
}

int main(int argc, char** argv)
{
    QCoreApplication application(argc, argv);
    const std::pair<const char*, std::function<void()>> tests[] = {
        {"unsaved project, Unicode and fresh workspaces", unsavedAndUnicode},
        {"atomic normal save preserves previous bytes on invalid input", atomicProjectSave},
        {"retention preserves changed and unknown files", retentionAndTampering},
        {"invalid input, lock conflict and damaged index preserve snapshots", failedSnapshotPreservesPrevious},
        {"index commit failure preserves all previous snapshots", indexCommitFailurePreservesPrevious},
        {"index size limit cannot publish an unreadable index", indexSizeLimitPreservesPrevious},
        {"only valid clean-exit markers suppress startup offers", cleanSessionMarkers},
        {"restore copies current assets without editing originals", restoreSeparateCopy},
        {"cancel removes only the incomplete owned workspace", cancelledRestoreCleansOnlyWorkspace},
        {"unsafe, linked, recursive and missing sources fail safely", unsafeAndMissingSources},
        {"oversized source is refused before copying", boundedRestore},
        {"missing per-user recovery directory fails safely", unavailableStore}
    };
    int failed = 0;
    for (const auto& test : tests)
    {
        try { test.second(); std::cout << "PASS " << test.first << '\n'; }
        catch (const std::exception& error)
        { ++failed; std::cerr << "FAIL " << test.first << ": " << error.what() << '\n'; }
    }
    return failed == 0 ? 0 : 1;
}
