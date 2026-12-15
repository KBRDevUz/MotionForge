#include "Physics/PhysicsJson.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <iostream>
#include <stdexcept>

namespace
{

void check(bool condition, const char* message)
{
	if (!condition)
		throw std::runtime_error(message);
}

QJsonObject bake(const QJsonObject& scene)
{
	return QJsonDocument::fromJson(MotionForge::Physics::bakeJson(QJsonDocument(scene).toJson(QJsonDocument::Compact))).object();
}

}

int main()
{
	try
	{
		const QJsonObject ball {
			{ "id", "ball" }, { "dynamic", true }, { "shape", "sphere" },
			{ "position", QJsonArray { 0, 0, 32 } }, { "radius", 2 }
		};
		const QJsonObject anchor {
			{ "id", "anchor" }, { "dynamic", false }, { "shape", "box" },
			{ "position", QJsonArray { -8, 0, 32 } }, { "halfExtents", QJsonArray { 1, 1, 1 } }
		};
		const QJsonObject scene {
			{ "fps", 29.97 }, { "frames", 60 }, { "ground", true },
			{ "bodies", QJsonArray { anchor, ball } },
			{ "joints", QJsonArray { QJsonObject { { "first", "anchor" }, { "second", "ball" } } } }
		};
		const QJsonObject result = bake(scene);
		check(result.value("ok").toBool(), "JSON adapter produces a successful constrained bake");
		check(result.value("fixedHz").toInt() == 240, "Adapter reports its fixed solver clock");
		const QJsonArray tracks = result.value("tracks").toArray();
		check(tracks.size() == 1 && tracks[0].toObject().value("id").toString() == "ball", "Only dynamic tracks are returned with stable IDs");
		check(tracks[0].toObject().value("positions").toArray().size() == 61, "Both output frame endpoints are present");

		QJsonObject invalid = scene;
		invalid["frames"] = 60.5;
		check(!bake(invalid).value("ok").toBool(), "Fractional frame counts are rejected");
		invalid = scene;
		invalid["ground"] = 1;
		check(!bake(invalid).value("ok").toBool(), "Ambiguous boolean input is rejected");
		invalid = scene;
		invalid["gravity"] = QJsonArray { 0, "bad", 0 };
		check(!bake(invalid).value("ok").toBool(), "Malformed vector input is rejected");
		invalid = scene;
		invalid["joints"] = QJsonArray { QJsonObject { { "first", "missing" }, { "second", "ball" } } };
		const QJsonObject missing = bake(invalid);
		check(!missing.value("ok").toBool() && !missing.contains("tracks"), "Failed requests return no partial tracks");
		invalid = scene;
		invalid["bodies"] = QJsonArray { ball, ball };
		check(!bake(invalid).value("ok").toBool(), "Duplicate source IDs are rejected at the adapter");
		invalid = scene;
		QJsonObject badShape = ball;
		badShape["shape"] = 1;
		invalid["bodies"] = QJsonArray { badShape };
		check(!bake(invalid).value("ok").toBool(), "Non-string collider names are rejected");
		badShape["shape"] = "capsule";
		invalid["bodies"] = QJsonArray { badShape };
		check(!bake(invalid).value("ok").toBool(), "Unsupported collider names are rejected");

		check(!QJsonDocument::fromJson(MotionForge::Physics::bakeJson("{bad")).object().value("ok").toBool(), "Invalid JSON is rejected");
		check(!QJsonDocument::fromJson(MotionForge::Physics::bakeJson(QByteArray(2 * 1024 * 1024 + 1, ' '))).object().value("ok").toBool(), "Request size is bounded");
		std::cout << "Physics JSON tests passed\n";
		return 0;
	}
	catch (const std::exception& error)
	{
		std::cerr << "Physics JSON test failed: " << error.what() << '\n';
		return 1;
	}
}
