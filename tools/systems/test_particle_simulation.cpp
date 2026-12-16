// SDK emitter profile translation, not an independent particle runtime.
#define emit
#include "../../CppProject/Particles/ParticleSimulation.hpp"
#undef emit
#include <cassert>
int main()
{
    using namespace MotionForge::Particles;
    assert(profile(Mode::Falling,20,4).maximum[2]<0);
    assert(profile(Mode::Rising,20,4).minimum[2]>0);
    assert(profile(Mode::Random,10,4).minimum[0]==-10);
    assert(profile(Mode::Circle,10,4).maximum[2]==0.8);
    bool rejected=false;
    try { (void)profile(Mode::Falling,513,4); } catch(const std::invalid_argument&) { rejected=true; }
    assert(rejected);
}
