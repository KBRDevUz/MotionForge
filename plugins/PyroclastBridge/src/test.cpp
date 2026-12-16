#include "mfplugin_abi.h"
#include <cassert>
#include <string>
#include <sstream>
#include <map>
#include <cmath>
static std::map<std::string,double> run(const std::string& request) {
    char output[4096];size_t used=0;
    assert(mfplugin_run_v1(request.data(),request.size(),output,sizeof output,&used)==0);
    std::istringstream in(std::string(output,used)); std::string op,key; double value;
    in>>op; assert(op=="MFW1"); std::map<std::string,double> fields;
    while(in>>op&&op=="field"){in>>key>>value;assert(std::isfinite(value));fields.emplace(key,value);}
    assert(op=="end"&&fields.size()==8);return fields;
}
int main(){
    auto a=run("MFW1\naction smoke-emitter\ncontext project.tempo 30\ncontext project.frame 0\nend\n");
    auto b=run("MFW1\naction smoke-emitter\ncontext project.tempo 30\ncontext project.frame 30\nend\n");
    assert(a!=b && a.at("rate")==36 && a.at("speed")>=12 && b.at("spread")>=3);
    assert(run("MFW1\naction smoke-emitter\ncontext project.tempo 0\ncontext selected.environment.wind.strength 999\nend\n").at("spread")<36);
    char buf[64];size_t used=0;const std::string bad="MFW1\naction unrelated\nend\n";
    assert(mfplugin_run_v1(bad.data(),bad.size(),buf,sizeof buf,&used)!=0);
}
