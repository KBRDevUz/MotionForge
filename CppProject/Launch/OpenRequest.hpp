#pragma once

#include <QDir>
#include <QFileInfo>
#include <QSet>
#include <QStringList>

namespace MotionForge::Launch
{
    // Qt's argument list preserves Windows Unicode and already contains correctly unquoted arguments
    inline QString startupFile(const QStringList& arguments)
    {
        static const QSet<QString> supported = {"miproject", "mproj", "miobject", "mani", "mimodel",
            "bbmodel", "obj", "glb", "prisma", "proj", "pobject", "pclip", "mfplugin", "mfsettings", "mfrequest"};
        QString filename;
        bool selected = false;
        for (int i = 1; i < arguments.size(); ++i)
        {
            if (arguments[i] == "--") break;
            if (arguments[i] != "--open") continue;
            // One shell document is supported per launch; never consume another switch as its filename
            if (selected || ++i >= arguments.size() || arguments[i].startsWith('-') || arguments[i].contains(QChar(0))) return {};
            selected = true;
            const QFileInfo file(arguments[i]);
            if (!file.isFile() || !supported.contains(file.suffix().toLower())) return {};
            filename = QDir::cleanPath(file.absoluteFilePath());
        }
        return filename;
    }
}
