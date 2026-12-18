#include "../../CppProject/Plugins/PluginPlatform.hpp"
#include "../../CppProject/Plugins/PluginProjectProfile.hpp"
#include "../../CppProject/Plugins/PluginRenderOutput.hpp"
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
    const auto presets=package(data,valid).presets;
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

    const QJsonObject motion{{"id","slow-push"},{"name","Camera push"},{"description","Native animated camera"},
        {"target","camera"},{"channels",QJsonArray{"position.y","fov"}},
        {"frames",QJsonArray{QJsonArray{0,0,45},QJsonArray{48,24,60}}},{"transition","easeinoutquad"}};
    const QJsonObject physics{{"id","ball-body"},{"name","Ball"},{"description","Native body profile"},
        {"target","physics"},{"settings",QJsonObject{{"mode",1},{"shape",1},{"mass",1},{"bounce",.8},
        {"friction",.5},{"damping",.05},{"velocity.x",0},{"velocity.y",0},{"velocity.z",0},{"gravity_scale",1},{"bake_frames",120}}}};
    const QJsonObject material{{"id","copper-color"},{"name","Copper"},{"description","Native tint"},
        {"target","material"},{"channels",QJsonArray{"tint","roughness"}},
        {"frames",QJsonArray{QJsonArray{0,"#123456",.5}}},{"transition","linear"}};
    const QJsonObject manifest{{"schema",2},{"api_version",2},{"kind","editor-extensions"},{"id","example.sparks"},
        {"version","1.0.1"},{"capabilities",QJsonArray{"camera","material","physics","particle"}},
        {"commands",QJsonArray{motion,physics,material}},{"presets",QJsonArray{p}}};
    auto bytes=QJsonDocument(manifest).toJson();
    auto e2=e;e2.insert("id","example.sparks");e2.insert("version","1.0.1");e2.insert("release_tag","v1.0.1");
    e2.insert("api_version",2);e2.insert("kind","editor-extensions");e2.insert("capabilities",manifest.value("capabilities"));
    e2.insert("sha256",QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()));
    auto verified=entry(e2);
    auto loaded=package(bytes,verified);
    assert(loaded.commands.size()==3 && loaded.presets.size()==1);
    assert(loaded.commands[0].context()=="camera");
    assert(loaded.commands[1].normalized.value("settings").toArray().size()==11);
    assert(loaded.commands[2].normalized.value("frames").toArray().at(0).toArray().at(1).toInt()==0x563412);
    assert(previewPackage(bytes).commands.size()==3);
    assert(registry(QJsonDocument(QJsonObject{{"schema",1},{"plugins",QJsonArray{e2}}}).toJson()).size()==1);
    const auto rejects=[&](QJsonObject bad)
    {
        const auto raw=QJsonDocument(bad).toJson();auto current=verified;
        current.sha=QString::fromLatin1(QCryptographicHash::hash(raw,QCryptographicHash::Sha256).toHex());
        bool caught=false;try{package(raw,current);}catch(const std::exception&){caught=true;}assert(caught);
    };
    auto changed=manifest;changed.insert("capabilities",QJsonArray{"camera"});rejects(changed);
    changed=manifest;changed.insert("script","not allowed");rejects(changed);
    changed=manifest;auto m=motion;m.insert("channels",QJsonArray{"fov","fov"});changed.insert("commands",QJsonArray{m,physics,material});rejects(changed);
    changed=manifest;m=motion;m.insert("frames",QJsonArray{QJsonArray{0,0,45},QJsonArray{0,0,45}});changed.insert("commands",QJsonArray{m,physics,material});rejects(changed);
    changed=manifest;m=motion;m.insert("frames",QJsonArray{QJsonArray{0,0,171}});changed.insert("commands",QJsonArray{m,physics,material});rejects(changed);
    changed=manifest;m=motion;m.insert("target","camera-effect");m.insert("effect","dof");changed.insert("commands",QJsonArray{m,physics,material});rejects(changed);
    changed=manifest;m=material;m.insert("frames",QJsonArray{QJsonArray{0,"#123",.5}});changed.insert("commands",QJsonArray{motion,physics,m});rejects(changed);
    changed=manifest;m=physics;auto settings=physics.value("settings").toObject();settings.insert("mass",0);m.insert("settings",settings);changed.insert("commands",QJsonArray{motion,m,material});rejects(changed);

    auto v3=manifest;v3.insert("schema",3);v3.insert("api_version",3);
    const QJsonObject audio{{"id","quiet-audio"},{"name","Quiet"},{"description","Native sound key"},
        {"target","audio"},{"settings",QJsonObject{{"volume",.4},{"pitch",1.1}}}};
    const QJsonObject render{{"id","soft-render"},{"name","Soft"},{"description","Native project render"},
        {"target","render"},{"settings",QJsonObject{{"gamma",1.1},{"material_maps",1}}}};
    v3.insert("capabilities",QJsonArray{"audio","render"});v3.remove("presets");
    v3.insert("commands",QJsonArray{audio,render});
    const auto b3=QJsonDocument(v3).toJson();
    assert(previewPackage(b3).commands.size()==2);
    auto r3=e2;r3.insert("api_version",3);r3.insert("capabilities",v3.value("capabilities"));
    r3.insert("asset","motionforge-plugin.mfplugin");r3.insert("sha256",QString::fromLatin1(QCryptographicHash::hash(b3,QCryptographicHash::Sha256).toHex()));
    assert(package(b3,entry(r3)).commands.size()==2);
    r3.insert("asset","motionforge-plugin.json");blocked=false;
    try{entry(r3);}catch(const std::exception&){blocked=true;}assert(blocked);
    blocked=false;try{command(audio,2);}catch(const std::exception&){blocked=true;}assert(blocked);
    auto invalidAudio=audio;invalidAudio.insert("settings",QJsonObject{{"pitch",3}});
    blocked=false;try{command(invalidAudio,3);}catch(const std::exception&){blocked=true;}assert(blocked);

    auto v5=v3;v5.insert("schema",5);v5.insert("api_version",5);
    const auto b5=QJsonDocument(v5).toJson();
    auto r5=r3;r5.insert("api_version",5);r5.insert("asset","motionforge-plugin.mfsettings");
    r5.insert("sha256",QString::fromLatin1(QCryptographicHash::hash(b5,QCryptographicHash::Sha256).toHex()));
    assert(package(b5,entry(r5)).commands.size()==2);
    r5.insert("asset","motionforge-plugin.mfplugin");blocked=false;
    try{entry(r5);}catch(const std::exception&){blocked=true;}assert(blocked);
    r5.insert("kind","native-plugin");r5.insert("publisher_key_sha256",QString(64,'a'));
    assert(entry(r5).native());blocked=false;
    try{package(b5,entry(r5));}catch(const std::exception&){blocked=true;}assert(blocked);
    v5.insert("runtime",QJsonObject{});blocked=false;
    try{previewPackage(QJsonDocument(v5).toJson());}catch(const std::exception&){blocked=true;}assert(blocked);
    const QJsonObject mod{{"name","camera.js"},{"language","js-subset-1"},{"source","let i=0; while(i<3){frame(i*24,i*8,55-i*5);i=i+1;}"}};
    const QJsonObject act{{"id","compute-camera"},{"name","Compute camera"},{"description","Generated clip"},
        {"target","camera"},{"module","camera.js"},{"channels",QJsonArray{"position.y","fov"}},{"transition","linear"}};
    QJsonObject m4{{"schema",4},{"api_version",4},{"kind","editor-extensions"},{"id","example.sparks"},{"version","1.0.2"},
        {"capabilities",QJsonArray{"camera"}},{"runtime",QJsonObject{{"modules",QJsonArray{mod}},{"actions",QJsonArray{act}}}}};
    auto decoded=previewPackage(QJsonDocument(m4).toJson());
    assert(decoded.runtime.size()==1&&decoded.commands.isEmpty());
    const auto generated=runtimeCommand(decoded.runtime.front(),{});
    assert(generated.normalized.value("frames").toArray().size()==3);
    assert(generated.normalized.value("frames").toArray().at(2).toArray().at(2).toInt()==45);
    auto wrong=m4;auto badModule=mod;badModule.insert("source","frame(0,0,read('secret.file'));");
    wrong.insert("runtime",QJsonObject{{"modules",QJsonArray{badModule}},{"actions",QJsonArray{act}}});
    blocked=false;try{previewPackage(QJsonDocument(wrong).toJson());}catch(const std::exception&){blocked=true;}assert(blocked);
    wrong=m4;badModule=mod;badModule.insert("source","frame(0,0,400);");
    wrong.insert("runtime",QJsonObject{{"modules",QJsonArray{badModule}},{"actions",QJsonArray{act}}});
    auto wrongOutput=previewPackage(QJsonDocument(wrong).toJson());blocked=false;
    try{runtimeCommand(wrongOutput.runtime.front(),{});}catch(const std::exception&){blocked=true;}assert(blocked);
    ProjectProfile profile;profile.insert(verified.id,{verified.version,verified.sha});
    auto reopened=projectProfile(serializeProjectProfile(profile));
    assert(projectAllows(reopened,verified));
    auto updated=verified;updated.version="2.0.0";assert(!projectAllows(reopened,updated));
    updated=verified;updated.sha=QString(64,'a');assert(!projectAllows(reopened,updated));
    assert(!projectAllows(projectProfile(""),verified));
    blocked=false;try{projectProfile("{\"schema\":1,\"plugins\":[{\"id\":\"../bad\",\"version\":\"1.0.0\",\"sha256\":\"bad\"}]}");}catch(const std::exception&){blocked=true;}assert(blocked);
    // Actual Qt SDK 6 platform validator and registry entry (Windows/Qt QA target).
    Package platformPackage;RuntimeAction renderAction;renderAction.id="grade-image";renderAction.target="render-output";platformPackage.runtime.append(renderAction);
    QJsonObject platformData{{"type","system"},{"compatibility",QJsonObject{{"application",QJsonObject{{"min","0.1.0"},{"max","2.0.0"}}},{"api_min",6},{"api_max",6},{"allow_prerelease",true}}},
        {"dependencies",QJsonArray{}},{"conflicts",QJsonArray{}},{"load_after",QJsonArray{}},{"permissions",QJsonArray{"editor.read","render.output"}},
        {"providers",QJsonArray{QJsonObject{{"id","grade-provider"},{"service","render.output"},{"action","grade-image"},{"priority",20}}}},{"update_channel","beta"}};
    const auto meta=platform(platformData,"studio.render.grade",platformPackage);
    assert(meta.providers.size()==1&&meta.providers.front().priority==20&&meta.channel=="beta");
    auto invalidPlatform=platformData;invalidPlatform.insert("permissions",QJsonArray{"editor.read","network"});
    blocked=false;try{platform(invalidPlatform,"studio.render.grade",platformPackage);}catch(const std::exception&){blocked=true;}assert(blocked);
    invalidPlatform=platformData;invalidPlatform.insert("type","total-conversion");
    blocked=false;try{platform(invalidPlatform,"studio.render.grade",platformPackage);}catch(const std::exception&){blocked=true;}assert(blocked);
    auto r6=r5;r6.insert("api_version",6);r6.insert("id","studio.render.grade");r6.insert("capabilities",QJsonArray{"render-output"});r6.insert("update_channel","beta");
    assert(entry(r6).native()&&entry(r6).channel=="beta");
    r6.remove("update_channel");blocked=false;try{entry(r6);}catch(const std::exception&){blocked=true;}assert(blocked);

}


