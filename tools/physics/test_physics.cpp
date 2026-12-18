#include "Physics/Physics.hpp"

#include <iostream>
#include <limits>
#include <stdexcept>

using namespace MotionForge::Physics;

namespace
{

void check(bool condition, const char* message)
{
	if (!condition)
		throw std::runtime_error(message);
}

void close(double actual, double expected, double tolerance, const char* message)
{
	if (std::abs(actual - expected) > tolerance)
	{
		std::cerr << message << ": got " << actual << ", expected " << expected << '\n';
		throw std::runtime_error(message);
	}
}

Body sphere(const char* id, Vec3 position, double radius = 1)
{
	Body b;
	b.id = id;
	b.shape = Shape::Sphere;
	b.position = position;
	b.radius = radius;
	b.damping = 0;
	b.friction = 0;
	b.restitution = 0;
	return b;
}

Result run(Scene scene)
{
	Result result = bake(scene);
	if (!result.ok)
		throw std::runtime_error(result.error);
	return result;
}

void freeFallAndClock()
{
	Scene scene;
	scene.settings.ground = false;
	scene.settings.gravity = { 0, 0, -9.81 };
	scene.settings.fps = 60;
	scene.settings.frames = 120;
	scene.bodies = { sphere("ball", { 1, 2, 100 }) };
	scene.bodies[0].velocity.x = 3;
	const Result sixty = run(scene);
	check(sixty.tracks[0].positions.size() == 121, "Bake includes both endpoints");
	close(sixty.tracks[0].positions.back().z, 100 - 0.5 * 9.81 * 4, 0.05, "Free fall follows elapsed time");
	close(sixty.tracks[0].positions.back().x, 7, 1e-10, "Linear velocity uses seconds");
	check(scene.bodies[0].position.z == 100, "Bake does not mutate its input");
	const Result repeated = run(scene);
	for (std::size_t i = 0; i < sixty.tracks[0].positions.size(); i++)
		check(sixty.tracks[0].positions[i].z == repeated.tracks[0].positions[i].z, "Repeated bakes are identical");

	scene.settings.fps = 30;
	scene.settings.frames = 60;
	const Result thirty = run(scene);
	for (std::size_t i = 0; i < thirty.tracks[0].positions.size(); i++)
		check(thirty.tracks[0].positions[i].z == sixty.tracks[0].positions[i * 2].z, "Fixed simulation clock is independent of output FPS");

	scene.settings.fps = 29.97;
	scene.settings.frames = 17;
	const Result fractional = run(scene);
	const double time = 17 / 29.97;
	close(fractional.tracks[0].positions.back().x, 1 + 3 * time, 1e-10, "Fractional FPS is resampled at its exact time");
	close(fractional.tracks[0].positions.back().z, 100 - 0.5 * 9.81 * time * time, 0.02, "Fractional FPS does not truncate the last frame");
}

void groundAndRestitution()
{
	Scene scene;
	scene.settings.gravity = { 0, 0, -9.81 };
	scene.settings.frames = 120;
	scene.bodies = { sphere("ball", { 0, 0, 5 }) };
	Result result = run(scene);
	for (Vec3 point : result.tracks[0].positions)
		check(point.z >= 1 - 1e-10, "Ground collision cannot sink below the sphere radius");
	close(result.tracks[0].positions.back().z, 1, 1e-10, "A zero restitution body settles on the floor");

	scene.bodies[0].restitution = 0.8;
	result = run(scene);
	bool impact = false, bounced = false;
	for (Vec3 point : result.tracks[0].positions)
	{
		if (point.z < 1.2) impact = true;
		if (impact && point.z > 2) bounced = true;
	}
	check(bounced, "Restitution causes a visible rebound");

	scene.bodies[0] = sphere("box", { 0, 0, 2 });
	scene.bodies[0].shape = Shape::Box;
	scene.bodies[0].halfExtents = { 0.5, 0.5, 2 };
	scene.bodies[0].velocity = { 2, 0, 0 };
	scene.bodies[0].friction = 1;
	result = run(scene);
	close(result.tracks[0].positions.back().z, 2, 1e-10, "Box collision uses its vertical half extent");
	check(result.tracks[0].positions.back().x < 1, "Ground friction dissipates tangential speed");
}

void bodyCollisions()
{
	Scene scene;
	scene.settings.ground = false;
	scene.settings.gravity = {};
	scene.settings.frames = 60;
	scene.bodies = { sphere("left", { -2, 0, 0 }), sphere("right", { 2, 0, 0 }) };
	scene.bodies[0].velocity.x = 2;
	scene.bodies[1].velocity.x = -2;
	scene.bodies[0].restitution = scene.bodies[1].restitution = 1;
	Result result = run(scene);
	close(result.tracks[0].positions.back().x, -4, 0.02, "Elastic collision reverses equal mass body velocity");
	close(result.tracks[0].positions.back().x + result.tracks[1].positions.back().x, 0, 1e-10, "Equal mass collision preserves the center of mass");

	scene.bodies[1].mass = 3;
	scene.bodies[1].velocity = {};
	scene.bodies[0].velocity = { 4, 0, 0 };
	result = run(scene);
	const Vec3 finalA = result.tracks[0].positions.back();
	const Vec3 finalB = result.tracks[1].positions.back();
	close(finalA.x + 3 * finalB.x, 4 + 4 * 2, 0.02, "Impulse is weighted by inverse mass");
	check(finalA.x < -1, "A light body rebounds from a heavier body");

	Body wall;
	wall.id = "wall";
	wall.dynamic = false;
	wall.halfExtents = { 0.05, 10, 10 };
	wall.restitution = 0;
	scene.bodies = { sphere("fast", { -4, 0, 0 }, 0.2), wall };
	scene.bodies[0].velocity = { 30, 0, 0 };
	result = run(scene);
	for (Vec3 point : result.tracks[0].positions)
		check(point.x <= -0.25 + 1e-9, "Fast sphere does not pass through a thin static collider");
	check(result.tracks.size() == 1, "Static colliders do not create animation tracks");

	scene.bodies[0].shape = Shape::Box;
	scene.bodies[0].halfExtents = { 0.2, 0.3, 0.4 };
	result = run(scene);
	check(result.tracks[0].positions.back().x <= -0.25 + 1e-9, "Box against box collision stops at the surface");

	scene.bodies[0] = sphere("embedded", { 0.2, 0, 0 }, 0.5);
	scene.bodies[1].halfExtents = { 2, 2, 2 };
	result = run(scene);
	close(result.tracks[0].positions.back().x, 2.5, 1e-9, "Embedded sphere exits through the nearest face");

	std::swap(scene.bodies[0], scene.bodies[1]);
	result = run(scene);
	close(result.tracks[0].positions.back().x, 2.5, 1e-9, "Sphere-box response is symmetric under body ordering");
}

void constraintsAndStack()
{
	Scene scene;
	scene.settings.ground = false;
	scene.settings.gravity = { 0, 0, -9.81 };
	scene.settings.frames = 120;
	scene.bodies = { sphere("pin", { 0, 0, 10 }, 0.2), sphere("first", { 3, 0, 10 }, 0.2), sphere("second", { 6, 0, 10 }, 0.2) };
	scene.bodies[0].dynamic = false;
	scene.joints = { { 0, 1, 3, false }, { 1, 2, 3, false } };
	const Result result = run(scene);
	for (std::size_t i = 0; i < result.tracks[0].positions.size(); i++)
	{
		close(length(result.tracks[0].positions[i] - scene.bodies[0].position), 3, 0.005, "Pinned chain remains attached to its anchor");
		close(length(result.tracks[1].positions[i] - result.tracks[0].positions[i]), 3, 0.005, "Distance constraint preserves chain segment length");
	}
	check(result.tracks[0].positions.back().z < 9, "The constrained chain responds to gravity");

	scene.settings.ground = true;
	scene.joints.clear();
	scene.bodies = { sphere("lower", { 0, 0, 1 }), sphere("upper", { 0, 0, 3 }) };
	for (Body& body : scene.bodies) { body.shape = Shape::Box; body.halfExtents = { 1, 1, 1 }; }
	const Result stack = run(scene);
	close(stack.tracks[0].positions.back().z, 1, 1e-9, "Bottom box remains on ground");
	close(stack.tracks[1].positions.back().z, 3, 0.001, "Two boxes stay stacked without persistent sinking");
}

void curvedCollidersAndImpact()
{
	Scene scene;
	scene.settings.gravity = {0,0,-9.81};
	scene.settings.frames = 120;
	scene.settings.ground = true;
	Body ring;
	ring.id = "ring";
	ring.shape = Shape::Torus;
	ring.radius = 4;
	ring.halfExtents = {4,4,1};
	ring.dynamic = false;
	ring.position = {0,0,1};
	scene.bodies = { sphere("falling", {0,0,7}, .5), ring };
	const auto throughHole = run(scene);
	close(throughHole.tracks[0].positions.back().z, .5, 1e-8, "Torus has a real open center");
	scene.bodies[0].position = {-2.2,0,.5};
	scene.bodies[0].velocity = {2,0,0};
	const auto blocked = run(scene);
	for (const auto pos : blocked.tracks[0].positions)
		check(std::hypot(pos.x,pos.y) <= 2.2 + 1e-6, "Ring keeps a low-energy object in its center");
	scene.bodies[1].shape = Shape::Cylinder;
	scene.bodies[1].radius = 2;
	scene.bodies[1].halfExtents.z = .5;
	scene.bodies[1].position = {0,0,1};
	scene.bodies[0] = sphere("falling", {0,0,7}, .5);
	const auto onDisk = run(scene);
	close(onDisk.tracks[0].positions.back().z, 2, 1e-6, "Cylinder cap supports a falling body");
	scene.bodies[1].shape = Shape::Cone;
	const auto onCone = run(scene);
	check(onCone.tracks[0].positions.back().z >= .5, "Cone contact remains above ground");
	scene.bodies = {sphere("heavy", {0,0,7}, .5)};
	scene.bodies[0].mass = 50;
	const auto light = run(scene);
	for(auto v:light.cameraShake) close(length(v), 0, 1e-12, "Exactly 50 kg does not shake");
	scene.bodies[0].mass = 80;
	const auto heavy = run(scene);
	bool shook = false;
	for(auto v:heavy.cameraShake) { shook |= length(v) > .01; check(finite(v) && length(v) < 10, "Camera impact is bounded"); }
	check(shook, "Falling heavy body shakes camera");
	close(length(heavy.cameraShake.back()), 0, 1e-12, "Camera returns to its source animation");
	scene.settings.gravity = {};
	scene.settings.ground = false;
	scene.bodies[0].velocity = {12,0,0};
	scene.bodies[0].launchFrame = 30;
	const auto launched = run(scene);
	close(launched.tracks[0].positions[30].x, 0, 1e-8, "Delayed launch remains still before its launch frame");
	close(launched.tracks[0].positions[60].x, 12, 1e-8, "Delayed launch applies velocity at the specified frame");
}

void limitsAndFailures()
{
	Scene scene;
	scene.bodies = { sphere("one", { 0, 0, 10 }) };
	Scene invalid = scene;
	invalid.bodies[0].mass = 0;
	check(!bake(invalid).ok, "Zero mass dynamic body is rejected");
	invalid = scene;
	invalid.bodies.push_back(invalid.bodies[0]);
	check(!bake(invalid).ok, "Duplicate body IDs are rejected");
	invalid = scene;
	invalid.bodies[0].position.z = std::numeric_limits<double>::quiet_NaN();
	check(!bake(invalid).ok, "Nonfinite positions are rejected");
	invalid = scene;
	invalid.settings.frames = 0;
	check(!bake(invalid).ok, "Empty frame interval is rejected");
	invalid = scene;
	invalid.settings.fps = 1;
	check(!bake(invalid).ok, "Unbounded duration is rejected before simulation");
	invalid = scene;
	invalid.joints.push_back({ 0, 1, 1, false });
	check(!bake(invalid).ok, "Missing joint references are rejected");
	invalid = scene;
	invalid.bodies[0].radius = 0.01;
	invalid.bodies[0].velocity.x = 100000;
	const Result tooFast = bake(invalid);
	check(!tooFast.ok && tooFast.tracks.empty() && tooFast.error.find("collision resolution") != std::string::npos, "Unsafe tunnelling is an explicit atomic failure");
	invalid = scene;
	invalid.settings.frames = 900;
	for (int i = 1; i < 20; i++)
		invalid.bodies.push_back(sphere(("body" + std::to_string(i)).c_str(), { i * 10.0, 0, 10 }));
	check(!bake(invalid).ok, "Output allocation is bounded before simulation");

	scene.settings.ground = false;
	scene.bodies[0].gravityScale = 0;
	scene.bodies[0].velocity = { 2, 0, 0 };
	scene.bodies[0].damping = 1;
	const Result damped = run(scene);
	close(damped.tracks[0].positions.back().z, 10, 1e-10, "Per-body gravity scale is applied");
	check(damped.tracks[0].positions.back().x < 2, "Exponential drag is applied");
}

void chainControlsAndWind()
{
    Scene scene;
    scene.settings.ground=false;
    scene.settings.gravity={};
    scene.settings.fps=60;
    scene.settings.frames=60;
    scene.bodies={sphere("anchor",{0,0,0}),sphere("link",{4,0,0})};
    scene.bodies[0].dynamic=false;
    scene.bodies[1].velocity={2,0,0};
    scene.bodies[1].wind={6,0,0};
    scene.joints={{0,1,4,false,1,1}};
    const auto rigid=run(scene);
    close(rigid.tracks[0].positions.back().x,4,1e-9,"Rigid chain retains its rest length under wind");
    scene.joints[0].stiffness=0;
    scene.joints[0].damping=0;
    const auto relaxed=run(scene);
    close(relaxed.tracks[0].positions.back().x,9,0.03,"Unconstrained link integrates wind and velocity");
    scene.joints[0].damping=1;
    const auto damped=run(scene);
    check(damped.tracks[0].positions.back().x<4.1,"Joint damping independently suppresses radial velocity");
    scene.joints[0].stiffness=-0.1;
    check(!bake(scene).ok,"Out of range stiffness rejected");
    scene.joints[0].stiffness=0.5;
    scene.bodies[1].wind.x=std::numeric_limits<double>::infinity();
    check(!bake(scene).ok,"Non-finite wind rejected");
}

}

int main()
{
	try
	{
		freeFallAndClock();
		groundAndRestitution();
		bodyCollisions();
		constraintsAndStack();
		curvedCollidersAndImpact();
		limitsAndFailures();
        chainControlsAndWind();
		std::cout << "Physics kernel tests passed\n";
		return 0;
	}
	catch (const std::exception& error)
	{
		std::cerr << "Physics test failed: " << error.what() << '\n';
		return 1;
	}
}

