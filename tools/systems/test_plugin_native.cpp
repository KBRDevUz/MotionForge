#include "../../CppProject/Plugins/PluginArchive.hpp"
#include "../../CppProject/Plugins/PluginWorkerProtocol.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace MotionForge;
template<class F> void reject(F f){bool rejected=false;try{f();}catch(const std::exception&){rejected=true;}assert(rejected);}
int main(int argc,char**argv){
 assert(argc==2);std::ifstream file(argv[1],std::ios::binary);std::string bytes((std::istreambuf_iterator<char>(file)),{});
 auto files=PluginArchive::parse(bytes);assert((files.count("binaries/plugin.exe")+files.count("binaries/plugin.dll")==1)&&files.count("signature.mf"));
 auto corrupted=bytes;corrupted[35]^=1;reject([&]{PluginArchive::parse(corrupted);});reject([&]{PluginArchive::parse(bytes+"x");});
 for(auto p:{"../x","resources/../x","resources/CON.txt","resources/a.exe","resources/a.dll","resources/a.ps1","resources/a\\b","resources/x.","resources//x","C:/a"})reject([&]{PluginArchive::path(p);});
 assert(PluginWorker::request("inspect-frame",{{"project.frame",42}})=="MFW1\naction inspect-frame\ncontext project.frame 42\nend\n");
 auto output=PluginWorker::response("MFW1\nreport 42\nend\n");assert(output.reported&&output.report==42);
 auto rows=PluginWorker::response("MFW1\nframe 0 2.5\nframe 4 8\nend\n");assert(rows.frames.size()==2&&rows.frames[0][1]==2.5);
 auto profile=PluginWorker::response("MFW1\nfield exposure 0.7\nend\n");assert(profile.fields.at("exposure")==.7);
 for(auto malformed:{"MFW1\nreport nan\nend\n","MFW1\nfield a 9\nfield a 2\nend\n","MFW1\nreport 1\nreport 2\nend\n","MFW1\nframe 0\nend\n","MFW1\nreport 9\n","MFW1\nend\nextra\n","MFW1\nunknown 1\nend\n","MFW1\nreport 1e13\nend\n"})reject([&]{PluginWorker::response(malformed);});
 std::cout<<"SDK 5 native ZIP parser interoperability and bounded IPC tests passed.\n";
}
