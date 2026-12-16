// Apache-2.0. Wind formula adapted from BeHaVeZ/Pyroclast
// src/simulation/wind.cpp at cee1f18359a8a2a671077e0f70024e58bd806a55.
// Changes: use the existing SDK snapshot, sample one bounded time, and map
// wind magnitude to editable emitter fields. No GPU/continuous simulation.
#include "mfplugin.hpp"
#include <cmath>
#include <algorithm>
namespace {
double finiteOr(double value,double fallback) {
    return std::isfinite(value)?value:fallback;
}
double sampledWind(double elapsed,double speed,double gustiness) {
    constexpr double tau=6.28318530717958647692;
    const double gust=0.55*std::sin(tau*elapsed/7.3)+0.3*std::sin(tau*elapsed/2.9+1.7)
        +0.15*std::sin(tau*elapsed/1.3+0.4);
    return speed*(1+gustiness*gust);
}
}
extern "C" MFPLUGIN_EXPORT int32_t MFPLUGIN_CALL mfplugin_run_v1(const char* request,size_t length,char* output,size_t capacity,size_t* used) {
    return mf::invoke(request,length,output,capacity,used,[](const mf::Request& r,mf::Reply& out) {
        if(r.action!="smoke-emitter")return false;
        const auto fps=std::clamp(finiteOr(r.get("project.tempo",30),30),1.,1000.);
        const auto seconds=std::clamp(finiteOr(r.get("project.frame",0),0)/fps,0.,1.0e6);
        const auto input=std::clamp(finiteOr(r.get("selected.environment.wind.strength",3),3),0.,40.);
        const auto wind=sampledWind(seconds,input,.3);
        out.field("color",0x909098);
        out.field("rate",36);out.field("lifetime",8);
        out.field("speed",12+wind*.25);out.field("spread",3+wind*.6);
        out.field("size",2.4);out.field("opacity",.68);out.field("radius",2);
        return true;
    });
}
