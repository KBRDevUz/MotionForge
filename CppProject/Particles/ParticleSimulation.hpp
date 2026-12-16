#pragma once
// Translate validated SDK emitter fields to the original native particle format.
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
namespace MotionForge::Particles
{
    using Vec = std::array<double,3>;
    enum class Mode { Plume, Falling, Rising, Circle, Random };
    struct Profile { Vec minimum{}, maximum{}, acceleration{}; };
    inline Profile profile(Mode mode,double speed,double spread)
    {
        if (!std::isfinite(speed) || !std::isfinite(spread) || speed<0 || speed>512 || spread<0 || spread>512)
            throw std::invalid_argument("Invalid particle velocity");
        const auto lateral=std::min(spread,512.);
        switch(mode)
        {
            case Mode::Plume: return {{-lateral,-lateral,speed*.7},{lateral,lateral,speed*1.3},{0,0,-speed*.25}};
            case Mode::Falling: return {{-lateral,-lateral,-speed*1.3},{lateral,lateral,-speed*.7},{0,0,-speed*.5}};
            case Mode::Rising: return {{-lateral,-lateral,speed*.7},{lateral,lateral,speed*1.3},{0,0,speed*.15}};
            case Mode::Circle: return {{-speed,-speed,-lateral*.2},{speed,speed,lateral*.2},{0,0,0}};
            default: return {{-speed,-speed,-speed},{speed,speed,speed},{0,0,0}};
        }
    }
}
