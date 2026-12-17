#include "../../CppProject/Plugins/PluginCatalog.hpp"
#include <cassert>

int main()
{
    using namespace MotionForge::Plugins;
    const QJsonObject presetData{{"name","Portal fixture"},{"mode","plume"},{"color","#FEDCBA"},{"rate",30},{"lifetime",2},
        {"speed",40},{"spread",8},{"size",1},{"opacity",1},{"radius",2}};
    const auto bytes=QJsonDocument(QJsonObject{{"schema",6},{"api_version",6},{"kind","editor-extensions"},
        {"id","example.sparks"},{"version","1.0.0"},{"capabilities",QJsonArray{"particle"}},{"presets",QJsonArray{presetData}}}).toJson();
    QJsonObject record{{"id","example.sparks"},{"name","Portal fixture"},{"author","Test"},{"version","1.0.0"},
        {"description","SDK 6 settings fixture"},{"website","https://s270.surkhandc2.uz/marketplace"},{"icon",""},
        {"repository","MotionForge/Community"},{"release_tag","v1.0.0"},{"asset","motionforge-plugin.mfsettings"},
        {"sha256",QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex())},
        {"kind","editor-extensions"},{"api_version",6},{"capabilities",QJsonArray{"particle"}},{"update_channel","stable"},
        {"download_url","https://s270.surkhandc2.uz/api/plugins/download/example.sparks/1.0.0"}};
    const auto encoded=[](QJsonArray plugins){return QJsonDocument(QJsonObject{{"schema",1},{"sdk_version",6},{"plugins",plugins}}).toJson();};
    assert(QUrl(CatalogUrl).host()=="s270.surkhandc2.uz");
    auto valid=registry(encoded(QJsonArray{record}));
    assert(valid.size()==1&&valid.front().download().toString()==record.value("download_url").toString());
    assert(package(bytes,valid.front()).presets.size()==1);
    assert(previewPackage(bytes).presets.size()==1);
    auto github=record;github.remove("download_url");github.insert("repository","example/sparks");
    assert(entry(github).download().toString()=="https://github.com/example/sparks/releases/download/v1.0.0/motionforge-plugin.mfsettings");
    for(int sdk=1;sdk<6;++sdk)
    {
        auto old=record;old.insert("api_version",sdk);
        assert(registry(encoded(QJsonArray{old})).isEmpty());
        bool rejected=false;try{entry(old);}catch(const std::exception&){rejected=true;}assert(rejected);
    }
    for(const auto* url:{"https://evil.example/api/plugins/download/example.sparks/1.0.0",
                         "https://s270.surkhandc2.uz/api/plugins/download/example.sparks/9.9.9"})
    {
        auto bad=record;bad.insert("download_url",url);
        bool rejected=false;try{entry(bad);}catch(const std::exception&){rejected=true;}assert(rejected);
    }
    bool rejected=false;try{package(bytes+" ",valid.front());}catch(const std::exception&){rejected=true;}assert(rejected);
}
