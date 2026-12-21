#include "../../CppProject/SecondaryMotion/MeshMotionCache.hpp"
#include <cassert>
#include <iostream>
using namespace MotionForge::MeshMotion;
template<class F>void rejects(F f){bool rejected=false;try{f();}catch(const std::invalid_argument&){rejected=true;}assert(rejected);}
int main(){
    const std::vector<Vec3> corners={{0,0,0},{1,0,0},{0,1,0}};
    const std::vector<std::array<double,2>> uv={{0,0},{1,0},{0,1}};
    const auto hash=fingerprint(corners,uv);assert(hash.size()==64);
    Cache c{3,{corners,{{0,0,.1},{1,0,.2},{0,1,.3}}}};
    const auto payload=encode(c,hash);const auto result=decode(payload,hash,3);
    assert(result.start==3&&result.frames.size()==2&&result.frames[1][2].z==.3);
    rejects([&]{decode(payload,hash,4);});rejects([&]{decode(payload,QString(64,QChar('a')),3);});
    rejects([&]{decode(payload.left(payload.size()-4),hash,3);});
    auto changed=QByteArray::fromBase64(payload.mid(5));changed[68]=char(255);
    rejects([&]{decode(QByteArray("MFM1:")+changed.toBase64(),hash,3);});
    const auto config=QJsonDocument::fromJson(R"({"mode":"cloth","live":true,"axis":2,"high":true,"perIsland":true,"pin":0.1,"frames":60,"substeps":4,"iterations":6,"stretch":0.9,"bend":0.2,"gravity":1,"damping":0.04,"thickness":0.01,"friction":0.2,"wind":[0,0,0],"ground":true,"collision":true,"self":false})").object();
    const auto live=livePayload(config,hash,30,16);
    assert(liveConfig(live,hash,30,16)==config);
    rejects([&]{liveConfig(live,QString(64,QChar('b')),30,16);});
    auto malformed=config;malformed.insert("axis",1.5);rejects([&]{livePayload(malformed,hash,30,16);});
    std::cout<<"PASS: native mesh cache round-trip and malformed/source-mismatch rejection\n";
}
