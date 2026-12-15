#include "Generated/GmlFunc.hpp"
#include "Rig/RigJson.hpp"

namespace CppProject
{
StringType motionforge_rig_evaluate(StringType request)
{
 return StringType(QString::fromUtf8(MotionForge::Rig::evaluateJson(request.ToUtf8())));
}
}
