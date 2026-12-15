#include "Generated/GmlFunc.hpp"
#include "Physics/PhysicsJson.hpp"

namespace CppProject
{

StringType motionforge_physics_bake(StringType scene)
{
	return StringType(QString::fromUtf8(MotionForge::Physics::bakeJson(scene.ToUtf8())));
}

}
