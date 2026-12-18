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

enum class Shape { Box, Sphere, Cylinder, Cone, Torus };

struct Body
{
	std::string id;
	Shape shape = Shape::Box;
	bool dynamic = true;
	Vec3 position;
	Vec3 velocity;
	Vec3 halfExtents = { 8, 8, 8 };
	double radius = 8;
	// Circular colliders use radius in XY; torus uses the Z half extent as tube radius.
	double mass = 1;
	double restitution = 0.3;
	double friction = 0.5;
	double damping = 0.05;
	double gravityScale = 1;
	int launchFrame = 0;
	Vec3 wind; // user-authored acceleration in scene units/s²
};

struct DistanceJoint
{
	std::size_t first = 0, second = 0;
	double restLength = 1;
	bool collideConnected = false;
	double stiffness = 1;
	double damping = 1;
};

struct Settings
{
	double fps = 30;
	int frames = 120;
	Vec3 gravity = { 0, 0, -156.96 };
	bool ground = true;
	double groundHeight = 0;
	int iterations = 8;
	double unitsPerMeter = 16;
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
	// Additive camera displacement samples, in scene units.
	std::vector<Vec3> cameraShake;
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
	if (body.shape == Shape::Sphere) return { body.radius, body.radius, body.radius };
	if (body.shape != Shape::Box) return { body.radius, body.radius, body.halfExtents.z };
	return body.halfExtents;
}

inline void validate(const Scene& scene)
{
	const Settings& s = scene.settings;
	require(std::isfinite(s.fps) && s.fps >= 1 && s.fps <= 240, "Physics FPS must be between 1 and 240");
	require(s.frames >= 1 && s.frames <= maxFrames, "Physics frame count must be between 1 and 1800");
	require(s.frames / s.fps <= maxDuration, "Physics bake cannot exceed 30 seconds");
	require(bounded(s.gravity, 10000), "Physics gravity must be finite and within 10000 units/s^2");
	require(std::isfinite(s.groundHeight) && std::abs(s.groundHeight) <= 1e7, "Physics ground height is invalid");
	require(std::isfinite(s.unitsPerMeter) && s.unitsPerMeter >= 0.01 && s.unitsPerMeter <= 10000, "Physics scene unit scale is invalid");
	require(s.iterations >= 1 && s.iterations <= 16, "Physics solver iteration count is invalid");
	require(!scene.bodies.empty() && scene.bodies.size() <= maxBodies, "Physics requires 1 to 128 bodies");
	require(scene.joints.size() <= maxBodies * 4, "Physics joint count exceeds the limit");

	std::set<std::string> ids;
	std::size_t dynamicCount = 0;
	for (const Body& body : scene.bodies)
	{
		require(!body.id.empty() && body.id.size() <= 256 && ids.insert(body.id).second, "Physics body IDs must be unique and nonempty");
		require(body.shape == Shape::Box || body.shape == Shape::Sphere || body.shape == Shape::Cylinder || body.shape == Shape::Cone || body.shape == Shape::Torus, "Unsupported physics collider shape");
		require(bounded(body.position, 1e7) && bounded(body.velocity, 1e5), "Physics position or velocity is invalid");
		require(bounded(body.wind, 10000), "Physics wind acceleration is invalid");
		require(std::isfinite(body.mass) && body.mass >= 0.001 && body.mass <= 100000, "Physics mass must be between 0.001 and 100000");
		require(std::isfinite(body.restitution) && body.restitution >= 0 && body.restitution <= 1, "Physics restitution must be between 0 and 1");
		require(std::isfinite(body.friction) && body.friction >= 0 && body.friction <= 2, "Physics friction must be between 0 and 2");
		require(std::isfinite(body.damping) && body.damping >= 0 && body.damping <= 10, "Physics damping must be between 0 and 10");
		require(std::isfinite(body.gravityScale) && body.gravityScale >= 0 && body.gravityScale <= 10, "Physics gravity scale must be between 0 and 10");
		require(body.launchFrame >= 0 && body.launchFrame <= s.frames, "Physics launch frame is outside the bake range");
		const Vec3 e = extents(body);
		require(bounded(e, 1e6) && e.x >= 0.01 && e.y >= 0.01 && e.z >= 0.01, "Physics collider extents must be between 0.01 and 1000000");
		if (body.shape == Shape::Torus)
			require(e.z < e.x * 0.5 && e.z >= e.x / 64, "Torus requires a tube radius between outer radius / 64 and outer radius / 2");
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
		require(std::isfinite(joint.stiffness) && joint.stiffness >= 0 && joint.stiffness <= 1 && std::isfinite(joint.damping) && joint.damping >= 0 && joint.damping <= 1, "Physics joint stiffness and damping must be between 0 and 1");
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

// Closest point on a finite, upright cylinder, including embedded centers.
inline bool sphereCylinder(const Body& sphere, const Body& cylinder, Contact& contact)
{
	const Vec3 local = sphere.position - cylinder.position;
	const double radial = std::hypot(local.x, local.y);
	const double h = cylinder.halfExtents.z;
	const double r = cylinder.radius;
	const Vec3 outward = radial > 1e-12 ? Vec3{local.x / radial, local.y / radial, 0} : Vec3{1, 0, 0};
	Vec3 closest = outward * std::min(radial, r);
	closest.z = std::clamp(local.z, -h, h);
	const Vec3 delta = closest - local;
	const double distance = length(delta);
	if (distance >= sphere.radius) return false;
	if (distance > 1e-12)
	{
		contact = { delta / distance, sphere.radius - distance };
		return true;
	}
	const double side = r - radial, cap = h - std::abs(local.z);
	contact = side < cap ? Contact{outward * -1, sphere.radius + side} :
		Contact{{0, 0, local.z < 0 ? 1.0 : -1.0}, sphere.radius + cap};
	return true;
}

inline bool cylinderBox(const Body& cylinder, const Body& box, Contact& contact)
{
	const Vec3 delta = box.position - cylinder.position;
	const double vertical = cylinder.halfExtents.z + box.halfExtents.z - std::abs(delta.z);
	if (vertical <= 0) return false;
	const Vec3 local = cylinder.position - box.position;
	const Vec3 closest{std::clamp(local.x, -box.halfExtents.x, box.halfExtents.x),
		std::clamp(local.y, -box.halfExtents.y, box.halfExtents.y), 0};
	const Vec3 toward = closest - Vec3{local.x, local.y, 0};
	const double distance = length(toward);
	if (distance >= cylinder.radius) return false;
	double overlap = cylinder.radius - distance;
	Vec3 normal;
	if (distance > 1e-12) normal = toward / distance;
	else
	{
		const double mx = box.halfExtents.x - std::abs(local.x);
		const double my = box.halfExtents.y - std::abs(local.y);
		overlap += std::min(mx, my);
		normal = mx < my ? Vec3{local.x < 0 ? 1.0 : -1.0, 0, 0} :
			Vec3{0, local.y < 0 ? 1.0 : -1.0, 0};
	}
	contact = vertical < overlap ? Contact{{0, 0, delta.z < 0 ? -1.0 : 1.0}, vertical} : Contact{normal, overlap};
	return true;
}

inline bool primitiveCollision(const Body& a, const Body& b, Contact& contact)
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
	if (a.shape == Shape::Cylinder && b.shape == Shape::Cylinder)
	{
		const double radial = std::hypot(delta.x, delta.y);
		const double overlap = a.radius + b.radius - radial;
		const double vertical = sum.z - std::abs(delta.z);
		if (overlap <= 0 || vertical <= 0) return false;
		contact = vertical < overlap ? Contact{{0, 0, delta.z < 0 ? -1.0 : 1.0}, vertical} :
			Contact{radial > 1e-12 ? Vec3{delta.x / radial, delta.y / radial, 0} : Vec3{1, 0, 0}, overlap};
		return true;
	}
	if (a.shape == Shape::Sphere)
		return b.shape == Shape::Cylinder ? sphereCylinder(a, b, contact) : sphereBox(a, b, contact);
	if (b.shape == Shape::Sphere)
	{
		const bool hit = a.shape == Shape::Cylinder ? sphereCylinder(b, a, contact) : sphereBox(b, a, contact);
		contact.normal = contact.normal * -1;
		return hit;
	}
 
	if (a.shape == Shape::Cylinder) return cylinderBox(a, b, contact);
	if (b.shape == Shape::Cylinder)
	{
		const bool hit = cylinderBox(b, a, contact);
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

// Exact round tube against a sphere. The open center stays empty.
inline bool torusSphere(const Body& torus, const Body& sphere, Contact& contact)
{
	const Vec3 delta = sphere.position - torus.position;
	const double radial = std::hypot(delta.x, delta.y);
	const double major = torus.radius - torus.halfExtents.z;
	const Vec3 center = torus.position + (radial > 1e-12 ?
		Vec3{delta.x / radial, delta.y / radial, 0} : Vec3{1, 0, 0}) * major;
	const Vec3 normal = sphere.position - center;
	const double distance = length(normal);
	const double penetration = torus.halfExtents.z + sphere.radius - distance;
	if (penetration <= 0) return false;
	contact = {distance > 1e-12 ? normal / distance : Vec3{0, 0, 1}, penetration};
	return true;
}

// Compound narrowphase with a fixed, bounded proxy count. Cone slices and
// non-sphere torus contacts conservatively approximate the curved surface.
inline int proxyCount(const Body& b)
{
	return b.shape == Shape::Torus ? 48 : b.shape == Shape::Cone ? 12 : 1;
}
inline Body proxy(const Body& b, int index)
{
	if (b.shape != Shape::Torus && b.shape != Shape::Cone) return b;
	Body p;
	p.position = b.position;
	if (b.shape == Shape::Torus)
	{
		constexpr double pi = 3.14159265358979323846;
		const double tube = b.halfExtents.z, major = b.radius - tube;
		const double angle = index * (2 * pi / proxyCount(b));
		p.shape = Shape::Sphere;
		p.position = p.position + Vec3{std::cos(angle), std::sin(angle), 0} * major;
		// Cover gaps between samples while keeping the conservative error bounded.
		p.radius = tube + 2 * major * std::sin(pi / (2 * proxyCount(b)));
	}
	else
	{
		const double slice = 2 * b.halfExtents.z / proxyCount(b);
		p.shape = Shape::Cylinder;
		p.position.z += -b.halfExtents.z + (index + 0.5) * slice;
		p.radius = b.radius * (1.0 - double(index) / proxyCount(b));
		p.halfExtents.z = slice / 2;
	}
	return p;
}

inline bool collision(const Body& a, const Body& b, Contact& contact, std::uint64_t& work)
{
	const Vec3 delta = b.position - a.position;
	const Vec3 sum = extents(a) + extents(b);
	if (std::abs(delta.x) >= sum.x || std::abs(delta.y) >= sum.y || std::abs(delta.z) >= sum.z) return false;
	if (a.shape == Shape::Torus && b.shape == Shape::Sphere) return torusSphere(a, b, contact);
	if (b.shape == Shape::Torus && a.shape == Shape::Sphere)
	{
		const bool hit = torusSphere(b, a, contact);
		contact.normal = contact.normal * -1;
		return hit;
	}
	const int na = proxyCount(a), nb = proxyCount(b);
	if (na == 1 && nb == 1) return primitiveCollision(a, b, contact);
	work += std::uint64_t(na) * nb;
	require(work <= maxWork, "Physics curved collider work limit reached; shorten the bake or use fewer bodies");
	bool found = false;
	for (int i = 0; i < na; ++i)
	for (int j = 0; j < nb; ++j)
	{
		Contact next;
		if (primitiveCollision(proxy(a, i), proxy(b, j), next) && (!found || next.penetration > contact.penetration))
		{
			contact = next;
			found = true;
		}
	}
	return found;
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

inline void resolveGround(Body& body, const Settings& settings, double dt, double& impact)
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
	// 50 kg is a strict threshold. Resting contacts do not continuously shake the camera.
	if (body.mass > 50 && incoming > std::max(settings.unitsPerMeter * 0.25,
		std::abs(settings.gravity.z * body.gravityScale) * dt * 4))
		impact = std::max(impact, std::min(0.35 * settings.unitsPerMeter,
			0.00012 * body.mass * incoming));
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

inline void resolveJoint(Body& a, Body& b, const DistanceJoint& joint, double stepStiffness, double stepDamping)
{
	const double wa = a.dynamic ? 1 / a.mass : 0;
	const double wb = b.dynamic ? 1 / b.mass : 0;
	const double total = wa + wb;
	const Vec3 delta = b.position - a.position;
	const double distance = length(delta);
	const Vec3 normal = distance > 1e-12 ? delta / distance : Vec3 { 1, 0, 0 };
	if (total <= 0) return;
	const Vec3 correction = normal * ((distance - joint.restLength) * stepStiffness / total);
	a.position = a.position + correction * wa;
	b.position = b.position - correction * wb;
	const Vec3 va = a.dynamic ? a.velocity : Vec3 {};
	const Vec3 vb = b.dynamic ? b.velocity : Vec3 {};
	const double speed = dot(vb - va, normal) * stepDamping;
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
		std::vector<bool> launched(bodies.size(), false);
		double feature = std::numeric_limits<double>::max();
		for (std::size_t i = 0; i < bodies.size(); i++)
		{
			const Vec3 e = Detail::extents(bodies[i]);
			feature = std::min(feature, std::min({ e.x, e.y, e.z }));
			if (bodies[i].shape == Shape::Cone) feature = std::min(feature, std::min(e.z, e.x) / 12);
			if (bodies[i].dynamic)
			{
				dynamic.push_back(i);
				if (bodies[i].launchFrame > 0) bodies[i].velocity = {};
				else launched[i] = true;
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
        std::vector<std::pair<double,double>> constraintRates;
        constraintRates.reserve(scene.joints.size());
        int priorSubdivisions = 0;
		int tick = 0;
		double shake = 0, previousShake = 0;

		for (int frame = 0; frame <= scene.settings.frames; frame++)
		{
			const double time = frame / scene.settings.fps;
			while (tick * fixedStep + 1e-12 < time)
			{
				double fastest = 0;
				previousShake = shake;
				shake *= std::exp(-fixedStep * 9);
				for (std::size_t i = 0; i < bodies.size(); i++)
				{
					previous[i] = bodies[i].position;
					if (bodies[i].dynamic && !launched[i] &&
						tick * fixedStep + 1e-12 >= bodies[i].launchFrame / scene.settings.fps)
					{
						bodies[i].velocity = bodies[i].velocity + scene.bodies[i].velocity;
						launched[i] = true;
					}
					if (bodies[i].dynamic)
						fastest = std::max(fastest, length(bodies[i].velocity) + length(scene.settings.gravity * bodies[i].gravityScale + bodies[i].wind) * fixedStep);
				}
				// Resolve movement in bounded substeps instead of silently tunnelling through thin colliders
				const double requested = std::ceil(fastest * fixedStep * 4 / feature);
				Detail::require(std::isfinite(requested) && requested <= 64, "Physics motion exceeds safe collision resolution; reduce speed or increase the smallest collider size");
				const int subdivisions = std::max(1, int(requested));
				const double dt = fixedStep / subdivisions;
                if (subdivisions != priorSubdivisions)
                {
                    priorSubdivisions = subdivisions;
                    constraintRates.clear();
                    const double exponent = 1.0 / (scene.settings.iterations * subdivisions);
                    for (const auto& joint : scene.joints)
                        constraintRates.emplace_back(1 - std::pow(1 - joint.stiffness, exponent), 1 - std::pow(1 - joint.damping, exponent));
                }
                for (int step = 0; step < subdivisions; step++)
				{
					for (std::size_t i : dynamic)
					{
						Body& body = bodies[i];
						body.velocity = (body.velocity + (scene.settings.gravity * body.gravityScale + body.wind) * dt) * std::exp(-body.damping * dt);
						body.position = body.position + body.velocity * dt;
					}
					for (int iteration = 0; iteration < scene.settings.iterations; iteration++)
					{
						for (std::size_t j = 0; j < scene.joints.size(); ++j)
                        {
                            const auto& joint = scene.joints[j];
                            Detail::resolveJoint(bodies[joint.first], bodies[joint.second], joint, constraintRates[j].first, constraintRates[j].second);
                        }
						for (std::size_t a = 0; a < bodies.size(); a++)
						for (std::size_t b = a + 1; b < bodies.size(); b++)
						{
							if (++work > maxWork)
								throw std::invalid_argument("Physics work limit reached; shorten the bake or use fewer bodies");
							if ((!bodies[a].dynamic && !bodies[b].dynamic) || connected[a * bodies.size() + b])
								continue;
							Detail::Contact contact;
							if (Detail::collision(bodies[a], bodies[b], contact, work))
								Detail::resolve(bodies[a], bodies[b], contact, dt, scene.settings);
						}
						for (std::size_t i : dynamic)
							Detail::resolveGround(bodies[i], scene.settings, dt, shake);
					}
					for (std::size_t i : dynamic)
						Detail::require(Detail::bounded(bodies[i].position, 1e8) && Detail::bounded(bodies[i].velocity, 1e8), "Physics simulation left the supported coordinate range");
					result.substeps++;
				}
				tick++;
			}
			const double blend = tick == 0 ? 1 : std::clamp((time - (tick - 1) * fixedStep) / fixedStep, 0.0, 1.0);
			const double amplitude = frame == scene.settings.frames ? 0 : previousShake * (1 - blend) + shake * blend;
			result.cameraShake.push_back({amplitude * std::sin(time * 61), amplitude * 0.4 * std::sin(time * 83),
				amplitude * std::cos(time * 72)});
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
		result.cameraShake.clear();
		result.substeps = 0;
	}
	return result;
}

}


