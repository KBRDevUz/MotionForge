#include "../../CppProject/Plugins/PluginCatalog.hpp"
#include <cassert>
int main()
{
    using namespace MotionForge::Plugins;
    const QJsonObject p{{"name","Synthetic sparks"},{"mode","plume"},{"color","#FEDCBA"},{"rate",30},{"lifetime",2},
        {"speed",40},{"spread",8},{"size",1},{"opacity",1},{"radius",2}};
    const auto data=QJsonDocument(QJsonObject{{"schema",1},{"id","example.sparks"},{"version","1.0.0"},
        {"api_version",1},{"kind","particle-presets"},{"presets",QJsonArray{p}}}).toJson();
    QJsonObject e{{"id","example.sparks"},{"name","Synthetic fixture"},{"author","Test"},
        {"version","1.0.0"},{"description","Generated test fixture"},{"website","https://github.com/example/sparks"},
        {"icon",""},{"repository","example/sparks"},{"release_tag","v1.0.0"},{"asset","motionforge-plugin.json"},
        {"sha256",QString::fromLatin1(QCryptographicHash::hash(data,QCryptographicHash::Sha256).toHex())},
        {"api_version",1},{"kind","particle-presets"}};
    assert(registry(QJsonDocument(QJsonObject{{"schema",1},{"plugins",QJsonArray{e}}}).toJson()).size()==1);
    auto valid=entry(e);
    const auto presets=package(data,valid);
    assert(presets.size()==1);
    const auto native=QJsonDocument::fromJson(nativePreset(presets.front())).object();
    assert(native.value("format").toInt()==36);
    assert(native.value("particles").toObject().value("spawn_amount").toInt()==1800);
    bool blocked=false;
    try{package(data+" ",valid);}catch(const std::exception&){blocked=true;}
    assert(blocked);
    blocked=false;e.insert("id","../escape");
    try{entry(e);}catch(const std::exception&){blocked=true;}
    assert(blocked);
}
