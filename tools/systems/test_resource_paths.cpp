#include "../../CppProject/Resource/ProjectResourcePath.hpp"
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>

using namespace MotionForge::Resources;

int main()
{
    const auto token=std::chrono::steady_clock::now().time_since_epoch().count();
    const auto fixture=fs::temp_directory_path()/("motionforge-path-"+std::to_string(token));
    const auto root=fixture/"project";
    const auto put=[&](const fs::path& p) {
        fs::create_directories(p.parent_path());
        std::ofstream out(p); out<<"fixture"; assert(out.good());
    };
    struct Cleanup { fs::path dir; ~Cleanup(){std::error_code ec; fs::remove_all(dir,ec);} } cleanup{fixture};
    put(root/"models/robot/model.mimodel");
    put(root/"models/robot/textures/Face.PNG");
    put(root/"textures/Face.PNG");
    put(root/"models/shared.png");
    put(root/"sound/voice.wav");
    put(root/"sound/second.wav");
    put(fixture/"secret.png");
    const auto resolve=[&](std::string ref,std::string base={}){return resolveProjectFile(root.u8string(),ref,base);};
    assert(resolve("models/robot/model.mimodel")=="models/robot/model.mimodel");
    assert(resolve("textures/Face.PNG","models/robot")=="models/robot/textures/Face.PNG");
    assert(resolve("textures/face.png","models/robot")=="models/robot/textures/Face.PNG");
    assert(resolve("textures/Face.PNG")=="textures/Face.PNG");
    assert(resolve("../shared.png","models/robot")=="models/shared.png");
    assert(resolve("models\\robot\\textures\\Face.PNG")=="models/robot/textures/Face.PNG");
    assert(resolve("C:\\OldProject\\voice.wav")=="sound/voice.wav");
    assert(resolve("old/VOICE.WAV")=="sound/voice.wav");
    assert(resolve("old/Face.PNG").empty());
    assert(resolve("../secret.png").empty());
    assert(resolve("../../secret.png","models/robot").empty());
    assert(resolve("not-present.png").empty());
    assert(resolveProjectFile(root.u8string(),"old/voice.wav","",1).empty());
    std::error_code ec;
    fs::create_symlink(fixture/"secret.png",root/"outside-link.png",ec);
    if(!ec) assert(resolve("outside-link.png").empty());
    std::ifstream source(root/"sound/voice.wav");std::string bytes;source>>bytes;
    assert(bytes=="fixture");
    std::cout<<"Resource paths: exact/relative/case/relocated/ambiguous/safety checks passed\n";
}
