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
    struct FlightContact { double distance=-1,normalX=0,normalY=0,normalZ=0; };
    // Center and eight circumference samples form a bounded footprint.
    // Return the earliest real surface normal as well as distance so snow
    // never settles on a vertical wall and rain can follow the impact plane.
    template<class Probe>
    FlightContact SweptContact(double x,double y,double radius,double maxDistance,Probe&& probe)
    {
        if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(radius)||!std::isfinite(maxDistance)||radius<0||maxDistance<=0)return {};
        FlightContact best;
        auto evaluate=[&](double px,double py){
            const auto collision=probe(px,py);
            if(!std::isfinite(collision.distance)||collision.distance<0||collision.distance>maxDistance||
                !std::isfinite(collision.normalX)||!std::isfinite(collision.normalY)||!std::isfinite(collision.normalZ))return;
            if(best.distance<0||collision.distance<best.distance)best=collision;
        };
        evaluate(x,y);
        constexpr double diagonal=.7071067811865475244;
        constexpr std::array<std::array<double,2>,8> offsets={{{-1,0},{1,0},{0,-1},{0,1},
            {-diagonal,-diagonal},{-diagonal,diagonal},{diagonal,-diagonal},{diagonal,diagonal}}};
        if(radius>.05)for(const auto& p:offsets)evaluate(x+radius*p[0],y+radius*p[1]);
        return best;
    }
    template<class Probe>
    double SweptFootprint(double x,double y,double radius,double maxDistance,Probe&& probe) {
        return SweptContact(x,y,radius,maxDistance,[&](double px,double py){return FlightContact{probe(px,py),0,0,1};}).distance;
    }
}
