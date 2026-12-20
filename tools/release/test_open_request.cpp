#include "../../CppProject/Launch/OpenRequest.hpp"

#include <QCoreApplication>
#include <QFile>
#include <QTemporaryDir>
#include <iostream>
#include <stdexcept>

int main(int argc, char** argv)
{
    QCoreApplication application(argc, argv);
    QTemporaryDir directory;
    try
    {
        if (!directory.isValid()) throw std::runtime_error("Temporary directory is unavailable");
        const auto check = [](bool value, const char* message) { if (!value) throw std::runtime_error(message); };
        const auto file = [&](const QString& name)
        {
            const auto path = directory.path() + "/" + name;
            QFile data(path);
            check(data.open(QIODevice::WriteOnly), "Could not create a test document");
            data.write("fixture");
            return path;
        };
        using MotionForge::Launch::startupFile;
        const QString unicode = file(QString::fromUtf8("Loyiha 雪 with spaces.PRISMA"));
        check(startupFile({"MotionForge.exe", "--open", unicode}) == unicode, "Unicode, spaces or mixed-case suffix was changed");
        for (const auto& suffix : {"miproject", "mproj", "miobject", "mani", "mimodel", "bbmodel", "prisma", "proj", "pobject", "pclip"})
        {
            const auto path = file(QString("asset.") + suffix);
            check(startupFile({"app", "--open", path}) == path, "Supported shell extension was refused");
        }
        check(startupFile({"app", "--open"}).isEmpty(), "Missing filename was accepted");
        check(startupFile({"app", "--open", "--gfx", "opengl"}).isEmpty(), "Another option was consumed as a filename");
        check(startupFile({"app", "--", "--open", unicode}).isEmpty(), "The end-of-options marker was ignored");
        check(startupFile({"app", "--open", unicode, "--open", unicode}).isEmpty(), "Ambiguous multiple documents were accepted");
        check(startupFile({"app", "--open", directory.path() + "/missing.prisma"}).isEmpty(), "Missing file was accepted");
        check(startupFile({"app", "--open", directory.path()}).isEmpty(), "A directory was accepted as a document");
        check(startupFile({"app", "--open", file("generic.zip")}).isEmpty(), "Generic ZIP was registered as a shell document");
        check(startupFile({"app", "--open", file("generic.json")}).isEmpty(), "Generic JSON was registered as a shell document");
        for(const auto suffix: {"mfplugin","mfsettings","mfrequest"})
            check(startupFile({"app","--open",file(QString("retired.")+suffix)}).isEmpty(), "Retired package accepted");
        check(startupFile({"app", "--gfx", "opengl", "--open", unicode}) == unicode, "Existing graphics options broke file opening");
        std::cout << "PASS startup --open: supported extensions, Unicode/spaces, option boundaries, missing and unsupported inputs\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "FAIL startup --open: " << error.what() << '\n';
        return 1;
    }
}

SRC_END_1; git add tools/release/test_open_request.cpp; git -c user.name=Codex -c user.email=codex@local commit -qm baseline-open-request
