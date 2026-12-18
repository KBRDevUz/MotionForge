#pragma once
#include <QString>
#include <QStringList>
#include <functional>

namespace MotionForge::Prisma
{
    // Missing diffuse/normal image paths can be explicitly relinked by the caller.
    using TextureResolver=std::function<QString(const QString&)>;
    using AudioResolver=std::function<QString(const QString&,const QStringList&)>;

    // Compatibility entry point for a posed static model
    QString prepareStaticModel(const QString& contentRoot,const QString& output);

    // Convert an extracted bundle or a standalone native document to an editable
    // scene. targetFps is the current editor timeline tempo; zero uses source FPS
    // The returned .miobject is prepared, not inserted into the current scene
    QString prepareScene(const QString& input,const QString& output,double targetFps=0,const AudioResolver& resolver={},const QString& displayName={},const TextureResolver& textureResolver={});
}

