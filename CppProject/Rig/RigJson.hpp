#pragma once
#include <QByteArray>
namespace MotionForge::Rig
{
// A validated JSON entrypoint to renderer-independent rig/material/secondary motion.
// This does not mutate an editor scene; the caller owns applying any returned pose.
QByteArray evaluateJson(const QByteArray& request);
}
