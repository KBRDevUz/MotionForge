#pragma once
#include <QString>

namespace MotionForge::Prisma
{
    // Convert a preserved archive into a native editable static model.
    // The caller must label the result as bind-pose/partial, not animated import.
    QString prepareStaticModel(const QString& contentRoot,const QString& output);
}
