#pragma once

#include <QString>

namespace MotionForge::Prisma
{
    // Empty result for an ordinary ZIP, otherwise a user-facing diagnostic.
    QString inspectFile(const QString& filename);
    // Extract a validated project archive to a new unique subdirectory.
    // No source archive or current Mine-imator scene is modified.
    QString extractFile(const QString& filename, const QString& parent, bool convertStatic = false);
}
