#pragma once
#include "PluginRuntime.hpp"
#include <array>
namespace MotionForge::PluginRuntime {
// The first replaceable render-output stage: a deterministic RGB color transform.
// Runs once per completed image using an explicitly selected project provider.
// It never changes depth, alpha, render paths, or the native 3D geometry renderer.
struct ColorTransform {
    std::array<double,12> values{1,0,0,0,0,1,0,0,0,0,1,0};
    double gamma=1;
};
inline ColorTransform colorTransform(const Output& output)
{
    check(output.frames.empty()&&!output.fields.empty(),"Invalid render provider output");
    ColorTransform t;
    const std::array<std::string_view,12> names{"r.r","r.g","r.b","r.bias","g.r","g.g","g.b","g.bias","b.r","b.g","b.b","b.bias"};
    for(const auto& field:output.fields){
        if(field.first=="gamma"){check(field.second>=.2&&field.second<=5,"Render provider gamma out of range");t.gamma=field.second;continue;}
        auto it=std::find(names.begin(),names.end(),std::string_view(field.first));
        check(it!=names.end(),"Unknown render provider field");
        auto i=static_cast<size_t>(it-names.begin());const double bound=i%4==3?1:4;
        check(std::isfinite(field.second)&&std::abs(field.second)<=bound,"Render provider matrix value out of range");
        t.values[i]=field.second;
    }
    return t;
}
inline void transformRgba(uint8_t* rgba,size_t width,size_t height,size_t stride,const ColorTransform& t)
{
    check(rgba&&width&&height&&width<=16384&&height<=16384&&width*height<=67108864&&stride>=width*4,"Render provider image size limit");
    // Gamma lookup makes the common path bounded and avoids arbitrary per-pixel code.
    std::array<uint8_t,256> curve{};
    for(size_t i=0;i<curve.size();++i)curve[i]=static_cast<uint8_t>(std::round(std::pow(double(i)/255,1/t.gamma)*255));
    for(size_t y=0;y<height;++y)for(size_t x=0;x<width;++x){
        auto* p=rgba+y*stride+x*4;double r=p[0]/255.,g=p[1]/255.,b=p[2]/255.;
        for(size_t c=0;c<3;++c){
            const size_t i=c*4;
            const auto v=std::clamp(t.values[i]*r+t.values[i+1]*g+t.values[i+2]*b+t.values[i+3],0.,1.);
            p[c]=curve[size_t(std::round(v*255))];
        }
    }
}
}
