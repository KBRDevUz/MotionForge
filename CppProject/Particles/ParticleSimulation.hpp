#pragma once
// Original MotionForge particle sampling and bounded fixed-step reference simulation.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <stdexcept>
namespace MotionForge::Particles
{
    using Vec = std::array<double,3>;
    constexpr double Pi=3.14159265358979323846;
    constexpr std::size_t Capacity=50000;
    inline std::uint64_t mix(std::uint64_t x)
    {
        x += 0x9e3779b97f4a7c15ULL;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        return x ^ (x >> 31);
    }
    inline double unit(std::uint64_t seed,std::uint64_t index,unsigned axis)
    {
        return double(mix(seed ^ mix(index) ^ mix(axis)) >> 11) * (1.0/9007199254740992.0);
    }
    inline Vec sphere(std::uint64_t seed,std::uint64_t index)
    {
        // Uniform volume, not a uniformly sampled radius/polar angle.
        const auto z=2*unit(seed,index,0)-1;
        const auto theta=2*Pi*unit(seed,index,1);
        const auto radius=std::cbrt(unit(seed,index,2));
        const auto xy=std::sqrt(std::max(0.,1-z*z))*radius;
        return {xy*std::cos(theta),xy*std::sin(theta),z*radius};
    }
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
    struct Particle { Vec position{}, velocity{}; double remaining=0; };
    class Pool
    {
        std::vector<Particle> particles;
        std::size_t next=0;
    public:
        explicit Pool(std::size_t count) : particles(std::clamp<std::size_t>(count,1,Capacity)) {}
        void spawn(const Particle& p)
        {
            if (!std::isfinite(p.remaining) || p.remaining<=0 || p.remaining>120) return;
            for (unsigned i=0;i<3;++i)
                if (!std::isfinite(p.position[i]) || !std::isfinite(p.velocity[i])) return;
            particles[next]=p;
            next=(next+1)%particles.size();
        }
        void step(const Vec& acceleration)
        {
            for (double a:acceleration) if (!std::isfinite(a)) return;
            constexpr double dt=1./60.;
            for (auto& p:particles)
            {
                if (p.remaining<=0) continue;
                p.remaining=std::max(0.,p.remaining-dt);
                for (unsigned i=0;i<3;++i)
                {
                    p.velocity[i]+=acceleration[i]*dt;
                    p.position[i]+=p.velocity[i]*dt;
                }
            }
        }
        const std::vector<Particle>& data() const {return particles;}
    };
}
