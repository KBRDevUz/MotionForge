#pragma once

#include "PrismaModel.hpp"

namespace MotionForge::Prisma
{
    // Empty result for an ordinary ZIP, otherwise a user-facing diagnostic
    QString inspectFile(const QString& filename);
    // Empty for an ordinary non-project ZIP; otherwise a unique project path or diagnostic.
    QString extractMineArchive(const QString& filename,const QString& parent);
    // Extract a validated native archive to a new unique subdirectory
    // Conversion prepares a scene file; insertion into the editor is a separate operation
    QString extractFile(const QString& filename, const QString& parent, bool convertScene = false, double targetFps = 0,const AudioResolver& resolver = {},const TextureResolver& textureResolver = {});
    // Convert either a native archive or a standalone .proj/.pobject/.pclip
    // The original source is preserved and failed conversions roll back their output directory
    QString convertFile(const QString& filename, const QString& parent, double targetFps = 0,const AudioResolver& resolver = {},const TextureResolver& textureResolver = {});
}

