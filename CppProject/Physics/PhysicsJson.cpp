#include "PhysicsJson.hpp"
#include "Physics.hpp"

#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace MotionForge::Physics
{
namespace
{

double number(const QJsonObject& object, const QString& key, double fallback)
{
	if (!object.contains(key))
		return fallback;
	const QJsonValue value = object.value(key);
	if (!value.isDouble() || !std::isfinite(value.toDouble()))
		throw std::invalid_argument((key + " must be a finite number").toStdString());
	return value.toDouble();
}

bool boolean(const QJsonObject& object, const QString& key, bool fallback)
{
	if (!object.contains(key))
		return fallback;
	if (!object.value(key).isBool())
		throw std::invalid_argument((key + " must be a boolean").toStdString());
	return object.value(key).toBool();
}

Vec3 vector(const QJsonObject& object, const QString& key, Vec3 fallback, bool required = false)
{
	if (!object.contains(key) && !required)
		return fallback;
	const QJsonValue value = object.value(key);
	if (!value.isArray() || value.toArray().size() != 3)
		throw std::invalid_argument((key + " must contain three numbers").toStdString());
	const QJsonArray array = value.toArray();
	Vec3 result;
	for (int axis = 0; axis < 3; axis++)
	{
		if (!array[axis].isDouble() || !std::isfinite(array[axis].toDouble()))
			throw std::invalid_argument((key + " must contain finite numbers").toStdString());
		result[std::size_t(axis)] = array[axis].toDouble();
	}
	return result;
}

QByteArray errorJson(const QString& message)
{
	return QJsonDocument(QJsonObject { { "ok", false }, { "error", message } }).toJson(QJsonDocument::Compact);
}

}

QByteArray bakeJson(const QByteArray& input)
{
	if (input.size() > 2 * 1024 * 1024)
		return errorJson(QStringLiteral("Physics request exceeds 2 MiB"));
	QJsonParseError parseError;
	const QJsonDocument doc = QJsonDocument::fromJson(input, &parseError);
	if (parseError.error != QJsonParseError::NoError || !doc.isObject())
		return errorJson(QStringLiteral("Invalid physics scene JSON"));
	try
	{
		const QJsonObject root = doc.object();
		Scene scene;
		scene.settings.fps = number(root, QStringLiteral("fps"), 30);
		const double frames = number(root, QStringLiteral("frames"), 120);
		Detail::require(frames >= 1 && frames <= maxFrames && std::floor(frames) == frames, "Physics frames must be an integer between 1 and 1800");
		scene.settings.frames = int(frames);
		scene.settings.gravity = vector(root, QStringLiteral("gravity"), scene.settings.gravity);
		scene.settings.ground = boolean(root, QStringLiteral("ground"), true);
		scene.settings.groundHeight = number(root, QStringLiteral("groundHeight"), 0);
		scene.settings.unitsPerMeter = number(root, QStringLiteral("unitsPerMeter"), 16);
		Detail::require(root.value("bodies").isArray(), "Physics bodies must be an array");
		const QJsonArray bodies = root.value("bodies").toArray();
		Detail::require(bodies.size() > 0 && bodies.size() <= int(maxBodies), "Physics requires 1 to 128 bodies");
		QHash<QString, std::size_t> indices;
		for (const QJsonValue& entry : bodies)
		{
			Detail::require(entry.isObject(), "Physics body must be an object");
			const QJsonObject json = entry.toObject();
			Body body;
			Detail::require(json.value("id").isString(), "Physics body ID must be a string");
			const QString id = json.value("id").toString();
			Detail::require(!indices.contains(id), "Duplicate physics body ID");
			body.id = id.toStdString();
			body.dynamic = boolean(json, QStringLiteral("dynamic"), true);
			Detail::require(!json.contains("shape") || json.value("shape").isString(), "Physics collider shape must be a string");
			const QString shape = json.value("shape").toString(QStringLiteral("box"));
			Detail::require(shape == "box" || shape == "sphere" || shape == "cylinder" || shape == "cone" || shape == "torus", "Unknown physics collider");
			body.shape = shape == "sphere" ? Shape::Sphere : shape == "cylinder" ? Shape::Cylinder :
				shape == "cone" ? Shape::Cone : shape == "torus" ? Shape::Torus : Shape::Box;
			body.position = vector(json, QStringLiteral("position"), {}, true);
			body.velocity = vector(json, QStringLiteral("velocity"), {});
			body.wind = vector(json, QStringLiteral("wind"), {});
			body.halfExtents = vector(json, QStringLiteral("halfExtents"), body.halfExtents, body.shape != Shape::Sphere);
			body.radius = number(json, QStringLiteral("radius"), body.radius);
			const double launch = number(json, QStringLiteral("launchFrame"), 0);
			Detail::require(launch >= 0 && launch <= frames && std::floor(launch) == launch, "Physics launch frame must be an integer in the bake range");
			body.launchFrame = int(launch);
			body.mass = number(json, QStringLiteral("mass"), body.mass);
			body.restitution = number(json, QStringLiteral("restitution"), body.restitution);
			body.friction = number(json, QStringLiteral("friction"), body.friction);
			body.damping = number(json, QStringLiteral("damping"), body.damping);
			body.gravityScale = number(json, QStringLiteral("gravityScale"), body.gravityScale);
			indices.insert(id, scene.bodies.size());
			scene.bodies.push_back(std::move(body));
		}

		if (root.contains("joints"))
		{
			Detail::require(root.value("joints").isArray(), "Physics joints must be an array");
			const QJsonArray joints = root.value("joints").toArray();
			Detail::require(joints.size() <= int(maxBodies * 4), "Physics joint count exceeds the limit");
			for (const QJsonValue& entry : joints)
			{
				Detail::require(entry.isObject(), "Physics joint must be an object");
				const QJsonObject json = entry.toObject();
				const QString first = json.value("first").toString();
				const QString second = json.value("second").toString();
				Detail::require(!first.isEmpty() && !second.isEmpty() && indices.contains(first) && indices.contains(second), "Physics joint target is missing or disabled");
				DistanceJoint joint;
				joint.first = indices.value(first);
				joint.second = indices.value(second);
				joint.restLength = number(json, QStringLiteral("restLength"), length(scene.bodies[joint.first].position - scene.bodies[joint.second].position));
				joint.collideConnected = boolean(json, QStringLiteral("collideConnected"), false);
				joint.stiffness = number(json, QStringLiteral("stiffness"), 1);
				joint.damping = number(json, QStringLiteral("damping"), 1);
				scene.joints.push_back(joint);
			}
		}

		const Result result = bake(scene);
		if (!result.ok)
			return errorJson(QString::fromStdString(result.error));
		QJsonArray tracks;
		for (const Track& track : result.tracks)
		{
			QJsonArray positions;
			for (Vec3 position : track.positions)
				positions.append(QJsonArray { position.x, position.y, position.z });
			tracks.append(QJsonObject { { "id", QString::fromStdString(track.id) }, { "positions", positions } });
		}
		QJsonArray cameraShake;
		for (Vec3 sample : result.cameraShake)
			cameraShake.append(QJsonArray{ sample.x, sample.y, sample.z });
		return QJsonDocument(QJsonObject {
			{ "cameraShake", cameraShake }, { "ok", true }, { "fps", scene.settings.fps }, { "frames", scene.settings.frames },
			{ "fixedHz", 240 }, { "substeps", double(result.substeps) }, { "tracks", tracks }
		}).toJson(QJsonDocument::Compact);
	}
	catch (const std::exception& error)
	{
		return errorJson(QString::fromUtf8(error.what()));
	}
}

}


