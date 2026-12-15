#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace MotionForge::Physics
{

struct Vec3
{
	double x = 0, y = 0, z = 0;
	double& operator[](std::size_t axis) { return axis == 0 ? x : axis == 1 ? y : z; }
	double operator[](std::size_t axis) const { return axis == 0 ? x : axis == 1 ? y : z; }
};

inline Vec3 operator+(Vec3 a, Vec3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
inline Vec3 operator*(Vec3 a, double b) { return { a.x * b, a.y * b, a.z * b }; }
inline Vec3 operator/(Vec3 a, double b) { return a * (1.0 / b); }
inline double dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline double length(Vec3 a) { return std::sqrt(dot(a, a)); }
inline bool finite(Vec3 a) { return std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(a.z); }

enum class Shape { Box, Sphere };

struct Body
{
	std::string id;
	Shape shape = Shape::Box;
	bool dynamic = true;
	Vec3 position;
	Vec3 velocity;
	Vec3 halfExtents = { 8, 8, 8 };
	double radius = 8;
	double mass = 1;
	double restitution = 0.3;
	double friction = 0.5;
	double damping = 0.05;
	double gravityScale = 1;
};

struct DistanceJoint
{
	std::size_t first = 0, second = 0;
	double restLength = 1;
	bool collideConnected = false;
};

struct Settings
{
	double fps = 30;
	int frames = 120;
	Vec3 gravity = { 0, 0, -156.96 };
	bool ground = true;
	double groundHeight = 0;
	int iterations = 8;
};

struct Scene
{
	Settings settings;
	std::vector<Body> bodies;
	std::vector<DistanceJoint> joints;
};

struct Track
{
	std::string id;
	std::vector<Vec3> positions;
};

struct Result
{
	bool ok = false;
	std::string error;
	std::vector<Track> tracks;
	std::uint64_t substeps = 0;
};

// Baking uses the same simulation clock regardless of output FPS or frame order
inline constexpr double fixedStep = 1.0 / 240.0;
inline constexpr std::size_t maxBodies = 128;
inline constexpr std::size_t maxSamples = 16384;
inline constexpr int maxFrames = 1800;
inline constexpr double maxDuration = 30;
inline constexpr std::uint64_t maxWork = 150000000;

namespace Detail
{

inline void require(bool condition, const char* message)
{
	if (!condition)
		throw std::invalid_argument(message);
}

inline bool bounded(Vec3 v, double bound)
{
	return finite(v) && std::abs(v.x) <= bound && std::abs(v.y) <= bound && std::abs(v.z) <= bound;
}

inline Vec3 extents(const Body& body)
{
	return body.shape == Shape::Sphere ? Vec3 { body.radius, body.radius, body.radius } : body.halfExtents;
}

inline void validate(const Scene& scene)
{
	const Settings& s = scene.settings;
	require(std::isfinite(s.fps) && s.fps >= 1 && s.fps <= 240, "Physics FPS must be between 1 and 240");
	require(s.frames >= 1 && s.frames <= maxFrames, "Physics frame count must be between 1 and 1800");
	require(s.frames / s.fps <= maxDuration, "Physics bake cannot exceed 30 seconds");
	require(bounded(s.gravity, 10000), "Physics gravity must be finite and within 10000 units/s^2");
	require(std::isfinite(s.groundHeight) && std::abs(s.groundHeight) <= 1e7, "Physics ground height is invalid");
	require(s.iterations >= 1 && s.iterations <= 16, "Physics solver iteration count is invalid");
	require(!scene.bodies.empty() && scene.bodies.size() <= maxBodies, "Physics requires 1 to 128 bodies");
	require(scene.joints.size() <= maxBodies * 4, "Physics joint count exceeds the limit");

	std::set<std::string> ids;
	std::size_t dynamicCount = 0;
	for (const Body& body : scene.bodies)
	{
		require(!body.id.empty() && body.id.size() <= 256 && ids.insert(body.id).second, "Physics body IDs must be unique and nonempty");
		require(body.shape == Shape::Box || body.shape == Shape::Sphere, "Unsupported physics collider shape");
		require(bounded(body.position, 1e7) && bounded(body.velocity, 1e5), "Physics position or velocity is invalid");
		require(std::isfinite(body.mass) && body.mass >= 0.001 && body.mass <= 100000, "Physics mass must be between 0.001 and 100000");
		require(std::isfinite(body.restitution) && body.restitution >= 0 && body.restitution <= 1, "Physics restitution must be between 0 and 1");
		require(std::isfinite(body.friction) && body.friction >= 0 && body.friction <= 2, "Physics friction must be between 0 and 2");
		require(std::isfinite(body.damping) && body.damping >= 0 && body.damping <= 10, "Physics damping must be between 0 and 10");
		require(std::isfinite(body.gravityScale) && body.gravityScale >= 0 && body.gravityScale <= 10, "Physics gravity scale must be between 0 and 10");
		const Vec3 e = extents(body);
		require(bounded(e, 1e6) && e.x >= 0.01 && e.y >= 0.01 && e.z >= 0.01, "Physics collider extents must be between 0.01 and 1000000");
		dynamicCount += body.dynamic ? 1 : 0;
	}
	require(dynamicCount > 0, "Enable at least one dynamic physics body");
	require(dynamicCount * std::size_t(s.frames + 1) <= maxSamples, "Physics bake has too many output samples; shorten it or use fewer dynamic bodies");

	std::set<std::pair<std::size_t, std::size_t>> pairs;
	for (const DistanceJoint& joint : scene.joints)
	{
		require(joint.first < scene.bodies.size() && joint.second < scene.bodies.size() && joint.first != joint.second, "Physics joint references an invalid body");
		require(pairs.insert(std::minmax(joint.first, joint.second)).second, "Duplicate physics joint");
		require(scene.bodies[joint.first].dynamic || scene.bodies[joint.second].dynamic, "A physics joint cannot connect two static bodies");
		require(std::isfinite(joint.restLength) && joint.restLength >= 0.01 && joint.restLength <= 1e7, "Physics joint rest length is invalid");
	}
}

struct Contact
{
	Vec3 normal;
	double penetration = 0;
};

inline bool sphereBox(const Body& sphere, const Body& box, Contact& contact)
{
	Vec3 local = sphere.position - box.position;
	Vec3 closest;
	for (std::size_t a = 0; a < 3; a++)
		closest[a] = std::clamp(local[a], -box.halfExtents[a], box.halfExtents[a]);
	const Vec3 delta = closest - local;
	const double distance = length(delta);
	if (distance >= sphere.radius)
		return false;
	if (distance > 1e-12)
	{
		contact.normal = delta / distance;
		contact.penetration = sphere.radius - distance;
		return true;
	}

	// An embedded center exits through the nearest box face
	std::size_t axis = 0;
	double margin = box.halfExtents.x - std::abs(local.x);
	for (std::size_t a = 1; a < 3; a++)
	{
		const double next = box.halfExtents[a] - std::abs(local[a]);
		if (next < margin) { margin = next; axis = a; }
	}
	contact.normal = {};
	contact.normal[axis] = local[axis] < 0 ? 1 : -1;
	contact.penetration = sphere.radius + margin;
	return true;
}

inline bool collision(const Body& a, const Body& b, Contact& contact)
{
	const Vec3 delta = b.position - a.position;
	const Vec3 sum = extents(a) + extents(b);
	if (std::abs(delta.x) >= sum.x || std::abs(delta.y) >= sum.y || std::abs(delta.z) >= sum.z)
		return false;
	if (a.shape == Shape::Sphere && b.shape == Shape::Sphere)
	{
		const double distance = length(delta);
		if (distance >= a.radius + b.radius)
			return false;
		contact.normal = distance > 1e-12 ? delta / distance : Vec3 { 1, 0, 0 };
		contact.penetration = a.radius + b.radius - distance;
		return true;
	}
	if (a.shape == Shape::Sphere)
		return sphereBox(a, b, contact);
	if (b.shape == Shape::Sphere)
	{
		const bool hit = sphereBox(b, a, contact);
		contact.normal = contact.normal * -1;
		return hit;
	}

	std::size_t axis = 0;
	double overlap = sum.x - std::abs(delta.x);
	for (std::size_t i = 1; i < 3; i++)
	{
		const double next = sum[i] - std::abs(delta[i]);
		if (next < overlap) { overlap = next; axis = i; }
	}
	contact.normal = {};
	contact.normal[axis] = delta[axis] < 0 ? -1 : 1;
	contact.penetration = overlap;
	return true;
}

inline void resolve(Body& a, Body& b, const Contact& contact, double dt, const Settings& settings)
{
	const double wa = a.dynamic ? 1 / a.mass : 0;
	const double wb = b.dynamic ? 1 / b.mass : 0;
	const double total = wa + wb;
	if (total <= 0)
		return;
	const Vec3 correction = contact.normal * (contact.penetration / total);
	a.position = a.position - correction * wa;
	b.position = b.position + correction * wb;
	const Vec3 va = a.dynamic ? a.velocity : Vec3 {};
	const Vec3 vb = b.dynamic ? b.velocity : Vec3 {};
	const double approaching = dot(vb - va, contact.normal);
	if (approaching >= 0)
		return;

	double restitution = std::min(a.restitution, b.restitution);
	const double resting = length(settings.gravity) * std::max(a.gravityScale, b.gravityScale) * dt * 1.5 + 0.001;
	if (-approaching < resting)
		restitution = 0;
	const double impulse = -(1 + restitution) * approaching / total;
	a.velocity = a.velocity - contact.normal * (impulse * wa);
	b.velocity = b.velocity + contact.normal * (impulse * wb);

	const Vec3 relative = (b.dynamic ? b.velocity : Vec3 {}) - (a.dynamic ? a.velocity : Vec3 {});
	const Vec3 tangent = relative - contact.normal * dot(relative, contact.normal);
	const double speed = length(tangent);
	if (speed > 1e-12)
	{
		const double friction = std::sqrt(a.friction * b.friction);
		const Vec3 drag = tangent * (std::min(speed / total, impulse * friction) / speed);
		a.velocity = a.velocity + drag * wa;
		b.velocity = b.velocity - drag * wb;
	}
}

inline void resolveGround(Body& body, const Settings& settings, double dt)
{
	if (!body.dynamic || !settings.ground)
		return;
	const double floor = settings.groundHeight + extents(body).z;
	if (body.position.z > floor)
		return;
	body.position.z = floor;
	if (body.velocity.z >= 0)
		return;
	const double incoming = -body.velocity.z;
	double restitution = body.restitution;
	if (incoming < std::abs(settings.gravity.z * body.gravityScale) * dt * 1.5 + 0.001)
		restitution = 0;
	body.velocity.z = incoming * restitution;
	const double tangent = std::hypot(body.velocity.x, body.velocity.y);
	if (tangent > 1e-12)
	{
		const double friction = std::max(0.0, 1 - body.friction * incoming * (1 + restitution) / tangent);
		body.velocity.x *= friction;
		body.velocity.y *= friction;
	}
}

inline void resolveJoint(Body& a, Body& b, const DistanceJoint& joint)
{
	const double wa = a.dynamic ? 1 / a.mass : 0;
	const double wb = b.dynamic ? 1 / b.mass : 0;
	const double total = wa + wb;
	const Vec3 delta = b.position - a.position;
	const double distance = length(delta);
	const Vec3 normal = distance > 1e-12 ? delta / distance : Vec3 { 1, 0, 0 };
	const Vec3 correction = normal * ((distance - joint.restLength) / total);
	a.position = a.position + correction * wa;
	b.position = b.position - correction * wb;
	const Vec3 va = a.dynamic ? a.velocity : Vec3 {};
	const Vec3 vb = b.dynamic ? b.velocity : Vec3 {};
	const double speed = dot(vb - va, normal);
	a.velocity = a.velocity + normal * (speed * wa / total);
	b.velocity = b.velocity - normal * (speed * wb / total);
}

}

inline Result bake(const Scene& scene)
{
	Result result;
	try
	{
		Detail::validate(scene);
		std::vector<Body> bodies = scene.bodies;
		std::vector<std::size_t> dynamic;
		double feature = std::numeric_limits<double>::max();
		for (std::size_t i = 0; i < bodies.size(); i++)
		{
			const Vec3 e = Detail::extents(bodies[i]);
			feature = std::min(feature, std::min({ e.x, e.y, e.z }));
			if (bodies[i].dynamic)
			{
				dynamic.push_back(i);
				result.tracks.push_back({ bodies[i].id, {} });
				result.tracks.back().positions.reserve(std::size_t(scene.settings.frames + 1));
			}
		}
		std::vector<bool> connected(bodies.size() * bodies.size(), false);
		for (const DistanceJoint& joint : scene.joints)
			if (!joint.collideConnected)
				connected[joint.first * bodies.size() + joint.second] = connected[joint.second * bodies.size() + joint.first] = true;

		std::vector<Vec3> previous;
		previous.reserve(bodies.size());
		for (const Body& body : bodies)
			previous.push_back(body.position);
		std::uint64_t work = 0;
		int tick = 0;

		for (int frame = 0; frame <= scene.settings.frames; frame++)
		{
			const double time = frame / scene.settings.fps;
			while (tick * fixedStep + 1e-12 < time)
			{
				double fastest = 0;
				for (std::size_t i = 0; i < bodies.size(); i++)
				{
					previous[i] = bodies[i].position;
					if (bodies[i].dynamic)
						fastest = std::max(fastest, length(bodies[i].velocity) + length(scene.settings.gravity) * bodies[i].gravityScale * fixedStep);
				}
				// Resolve movement in bounded substeps instead of silently tunnelling through thin colliders
				const double requested = std::ceil(fastest * fixedStep * 4 / feature);
				Detail::require(std::isfinite(requested) && requested <= 64, "Physics motion exceeds safe collision resolution; reduce speed or increase the smallest collider size");
				const int subdivisions = std::max(1, int(requested));
				const double dt = fixedStep / subdivisions;
				for (int step = 0; step < subdivisions; step++)
				{
					for (std::size_t i : dynamic)
					{
						Body& body = bodies[i];
						body.velocity = (body.velocity + scene.settings.gravity * (body.gravityScale * dt)) * std::exp(-body.damping * dt);
						body.position = body.position + body.velocity * dt;
					}
					for (int iteration = 0; iteration < scene.settings.iterations; iteration++)
					{
						for (const DistanceJoint& joint : scene.joints)
							Detail::resolveJoint(bodies[joint.first], bodies[joint.second], joint);
						for (std::size_t a = 0; a < bodies.size(); a++)
						for (std::size_t b = a + 1; b < bodies.size(); b++)
						{
							if (++work > maxWork)
								throw std::invalid_argument("Physics work limit reached; shorten the bake or use fewer bodies");
							if ((!bodies[a].dynamic && !bodies[b].dynamic) || connected[a * bodies.size() + b])
								continue;
							Detail::Contact contact;
							if (Detail::collision(bodies[a], bodies[b], contact))
								Detail::resolve(bodies[a], bodies[b], contact, dt, scene.settings);
						}
						for (std::size_t i : dynamic)
							Detail::resolveGround(bodies[i], scene.settings, dt);
					}
					for (std::size_t i : dynamic)
						Detail::require(Detail::bounded(bodies[i].position, 1e8) && Detail::bounded(bodies[i].velocity, 1e8), "Physics simulation left the supported coordinate range");
					result.substeps++;
				}
				tick++;
			}
			const double blend = tick == 0 ? 1 : std::clamp((time - (tick - 1) * fixedStep) / fixedStep, 0.0, 1.0);
			for (std::size_t t = 0; t < dynamic.size(); t++)
			{
				const std::size_t i = dynamic[t];
				result.tracks[t].positions.push_back(previous[i] * (1 - blend) + bodies[i].position * blend);
			}
		}
		result.ok = true;
	}
	catch (const std::exception& error)
	{
		result.error = error.what();
		result.tracks.clear();
		result.substeps = 0;
	}
	return result;
}

}
