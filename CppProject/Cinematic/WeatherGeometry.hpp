#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace MotionForge::Cinematic
{
    struct SurfaceContact { double distance=-1,normalZ=0; };
    constexpr double NoSurface = -1.0e12;
    // Verify that a patch is supported at its middle, four corners and edge
    // midpoints. It must be on an exposed, upward-facing, level surface.
    // A hole, eave, sloped wall, unsupported corner, or ground behind an
    // overhang cannot be painted across by this patch.
    template<class Probe>
    double ExposedSnowPatch(double x,double y,double top,double radius,double span,Probe&& probe)
    {
        if(!std::isfinite(top)||!std::isfinite(radius)||radius<=0||span<=0)return NoSurface;
        const auto c=probe(x,y);
        if(c.distance<0||c.distance>span||c.normalZ<.9)return NoSurface;
        const std::array<std::array<int,2>,8> offsets={{{-1,-1},{-1,1},{1,-1},{1,1},{-1,0},{1,0},{0,-1},{0,1}}};
        for(const auto& p:offsets){
            const auto h=probe(x+radius*p[0],y+radius*p[1]);
            if(h.distance<0||h.distance>span||h.normalZ<.9||std::abs(h.distance-c.distance)>.12)
                return NoSurface;
        }
        return top-c.distance;
    }
    // A deterministic center-plus-cross footprint probe limits penetration of
    // large flakes at ledges. No collision response can accelerate a flake
    // through the first contact.
    template<class Probe>
    double SweptFootprint(double x,double y,double radius,double maxDistance,Probe&& probe) {
        auto hit=probe(x,y);double best=hit>=0&&hit<=maxDistance?hit:maxDistance;
        bool found=hit>=0&&hit<=maxDistance;
        if(radius>.05)for(const auto& p:std::array<std::array<int,2>,4>{{{-1,0},{1,0},{0,-1},{0,1}}}){
            const auto d=probe(x+radius*p[0],y+radius*p[1]);
            if(d>=0&&d<=maxDistance){best=std::min(best,d);found=true;}
        }
        return found?best:-1;
    }
}
