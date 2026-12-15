#pragma once
#include <QString>
#include <QStringList>

namespace MotionForge::Blockbench
{
    // Read animation names without evaluating expressions or loading external assets
    QStringList animationNames(const QString& filename);

    // Prepare an editable .miobject in a new child directory of parent
    // clipIndex -1 imports the bind pose; other indices select one animation cycle
    // Returns the scene filename, or a diagnostic beginning with "Blockbench import failed:"
    QString convertFile(const QString& filename, const QString& parent, double targetFps=30, int clipIndex=-1);
}
