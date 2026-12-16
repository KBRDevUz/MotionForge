// Simulate Qt keyword configuration before including the standalone header.
#define emit
#include "../../CppProject/Particles/ParticleSimulation.hpp"
#undef emit
#include <cassert>
int main()
{
    using namespace MotionForge::Particles;
    double meanRadius=0;
    for (unsigned i=0;i<10000;++i)
    {
        const auto p=sphere(43,i);
        assert(p==sphere(43,i));
        const double r=std::sqrt(p[0]*p[0]+p[1]*p[1]+p[2]*p[2]);
        assert(r<=1.000001);
        meanRadius+=r/10000.;
    }
    assert(meanRadius>.72 && meanRadius<.78);
    assert(profile(Mode::Falling,20,4).maximum[2]<0);
    assert(profile(Mode::Rising,20,4).minimum[2]>0);
    Pool pool(2);
    pool.spawn({{0,0,0},{1,0,0},1}); pool.spawn({{0,0,0},{1,0,0},2});
    pool.spawn({{0,0,0},{2,0,0},1}); // ring replacement
    for (int i=0;i<60;++i) pool.step({0,0,0});
    assert(pool.data().size()==2);
    assert(pool.data()[0].remaining<1e-9);
    assert(std::abs(pool.data()[0].position[0]-2)<1e-8);
}
