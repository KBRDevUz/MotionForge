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
		check(result.value("cameraShake").toArray().size() == 61, "Camera shake follows the same inclusive frame range");
        QJsonObject windBall=ball;windBall["wind"]=QJsonArray{12,0,0};
        QJsonObject flexible=scene;flexible["bodies"]=QJsonArray{anchor,windBall};
        flexible["joints"]=QJsonArray{QJsonObject{{"first","anchor"},{"second","ball"},{"stiffness",0.2},{"damping",0.1},{"collideConnected",true}}};
        check(bake(flexible).value("ok").toBool(),"Editable joint and wind settings pass through native JSON");
        flexible["joints"]=QJsonArray{QJsonObject{{"first","anchor"},{"second","ball"},{"stiffness",1.1}}};
        check(!bake(flexible).value("ok").toBool(),"Out-of-range constraint parameters are rejected");
        flexible["joints"]=QJsonArray{};windBall["wind"]=QJsonArray{0,"invalid",0};flexible["bodies"]=QJsonArray{windBall};
        check(!bake(flexible).value("ok").toBool(),"Malformed wind vector rejected");

		QJsonObject ring=anchor;
		ring["shape"]="torus"; ring["radius"]=4; ring["halfExtents"]=QJsonArray{4,4,1};
		ring["position"]=QJsonArray{0,0,1};
		QJsonObject curved=scene; curved.remove("joints"); curved["bodies"]=QJsonArray{ring,ball};
		check(bake(curved).value("ok").toBool(),"Torus is supported through the JSON adapter");
		ring["halfExtents"]=QJsonArray{4,4,3};curved["bodies"]=QJsonArray{ring,ball};
		check(!bake(curved).value("ok").toBool(),"Invalid torus radius is rejected");
		QJsonObject delayed=ball;delayed["launchFrame"]=60.5;curved["bodies"]=QJsonArray{delayed};
		check(!bake(curved).value("ok").toBool(),"Fractional launch frames are rejected");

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


