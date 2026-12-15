#pragma once

#include <QByteArray>

namespace MotionForge::Physics
{

// Return a complete bake or an error object without mutating the source scene
QByteArray bakeJson(const QByteArray& input);

}
