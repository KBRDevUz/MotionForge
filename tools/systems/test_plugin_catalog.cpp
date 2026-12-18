#include "../../CppProject/Plugins/PluginPlatform.hpp"
#include "../../CppProject/Plugins/PluginProjectProfile.hpp"
#include "../../CppProject/Plugins/PluginRenderOutput.hpp"
#include <cassert>
int main()
{
    using namespace MotionForge::Plugins;
    const QJsonObject p{{"name","Synthetic sparks"},{"mode","plume"},{"color","#FEDCBA"},{"rate",30},{"lifetime",2},
        {"speed",40},{"spread",8},{"size",1},{"opacity",1},{"radius",2}};
    const auto data=QJsonDocument(QJsonObject{{"schema",6},{"id","example.sparks"},{"version","1.0.0"},
        {"api_version",6},{"kind","editor-extensions"},{"capabilities",QJsonArray{"particle"}},{"presets",QJsonArray{p}}}).toJson();
    QJsonObject e{{"id","example.sparks"},{"name","Synthetic fixture"},{"author","Test"},
        {"version","1.0.0"},{"description","Generated test fixture"},{"website","https://github.com/example/sparks"},
        {"icon",""},{"repository","example/sparks"},{"release_tag","v1.0.0"},{"asset","motionforge-plugin.mfsettings"},
        {"sha256",QString::fromLatin1(QCryptographicHash::hash(data,QCryptographicHash::Sha256).toHex())},
        {"api_version",6},{"kind","editor-extensions"},{"capabilities",QJsonArray{"particle"}},{"update_channel","stable"}};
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
    const QJsonObject manifest{{"schema",6},{"api_version",6},{"kind","editor-extensions"},{"id","example.sparks"},
        {"version","1.0.1"},{"capabilities",QJsonArray{"camera","material","physics","particle"}},
        {"commands",QJsonArray{motion,physics,material}},{"presets",QJsonArray{p}}};
    auto bytes=QJsonDocument(manifest).toJson();
    auto e2=e;e2.insert("id","example.sparks");e2.insert("version","1.0.1");e2.insert("release_tag","v1.0.1");
    e2.insert("api_version",6);e2.insert("kind","editor-extensions");e2.insert("capabilities",manifest.value("capabilities"));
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


    // The old registry and package generations must now be rejected, never
    // silently accepted by enabling their former validators again.
    for(int api=1;api<=5;++api){
        auto legacyEntry=e2;legacyEntry["api_version"]=api;
        assert(registry(QJsonDocument(QJsonObject{{"schema",1},{"plugins",QJsonArray{legacyEntry}}}).toJson()).isEmpty());
        blocked=false;try{entry(legacyEntry);}catch(const std::exception&){blocked=true;}assert(blocked);
        auto legacy=manifest;legacy["api_version"]=api;legacy["schema"]=api;
        blocked=false;try{previewPackage(QJsonDocument(legacy).toJson());}catch(const std::exception&){blocked=true;}assert(blocked);
        assert(!allowedCapability("camera",api));
    }
    const QJsonObject audio{{"id","quiet-audio"},{"name","Quiet"},{"description","Native sound key"},
        {"target","audio"},{"settings",QJsonObject{{"volume",.4},{"pitch",1.1}}}};
    const QJsonObject render{{"id","soft-render"},{"name","Soft"},{"description","Native project render"},
        {"target","render"},{"settings",QJsonObject{{"gamma",1.1},{"material_maps",1}}}};
    auto v6=manifest;v6.insert("capabilities",QJsonArray{"audio","render"});v6.remove("presets");
    v6.insert("commands",QJsonArray{audio,render});
    const auto b6=QJsonDocument(v6).toJson();
    assert(previewPackage(b6).commands.size()==2);
    auto r6static=e2;r6static.insert("capabilities",v6.value("capabilities"));
    r6static.insert("sha256",QString::fromLatin1(QCryptographicHash::hash(b6,QCryptographicHash::Sha256).toHex()));
    assert(package(b6,entry(r6static)).commands.size()==2);
    auto wrongAsset=r6static;wrongAsset.insert("asset","motionforge-plugin.mfplugin");blocked=false;
    try{entry(wrongAsset);}catch(const std::exception&){blocked=true;}assert(blocked);
    auto invalidAudio=audio;invalidAudio.insert("settings",QJsonObject{{"pitch",3}});
    blocked=false;try{command(invalidAudio,6);}catch(const std::exception&){blocked=true;}assert(blocked);
    auto injected=v6;injected.insert("runtime",QJsonObject{});blocked=false;
    try{previewPackage(QJsonDocument(injected).toJson());}catch(const std::exception&){blocked=true;}assert(blocked);
    // SDK6 native callback output is still constrained by the same command rules.
    RuntimeAction action=actionMetadata(QJsonObject{{"id","compute-camera"},{"name","Compute camera"},{"description","Generated clip"},
        {"target","camera"},{"channels",QJsonArray{"position.y","fov"}},{"transition","linear"}},true);
    MotionForge::PluginRuntime::Output output;output.frames={{0,0,55},{24,8,50},{48,16,45}};
    auto generated=commandFromOutput(action,output);
    assert(generated.normalized.value("frames").toArray().size()==3);
    assert(generated.normalized.value("frames").toArray().at(2).toArray().at(2).toDouble()==45);
    output.frames[1][2]=400;blocked=false;try{commandFromOutput(action,output);}catch(const std::exception&){blocked=true;}assert(blocked);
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
    auto r6=r6static;r6.insert("kind","native-plugin");r6.insert("asset","motionforge-plugin.mfplugin");r6.insert("publisher_key_sha256",QString(64,'a'));r6.insert("id","studio.render.grade");r6.insert("capabilities",QJsonArray{"render-output"});r6.insert("update_channel","beta");
    assert(entry(r6).native()&&entry(r6).channel=="beta");
    blocked=false;try{package(b6,entry(r6));}catch(const std::exception&){blocked=true;}assert(blocked);
    r6.remove("update_channel");blocked=false;try{entry(r6);}catch(const std::exception&){blocked=true;}assert(blocked);

}


