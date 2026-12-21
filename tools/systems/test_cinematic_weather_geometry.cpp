#include "../../CppProject/Cinematic/WeatherGeometry.hpp"
#include <cassert>
#include <iostream>
using namespace MotionForge::Cinematic;
int main(){
    auto roof=[](double x,double y)->SurfaceContact{return std::abs(x)<=8&&std::abs(y)<=8?SurfaceContact{100,1}:SurfaceContact{120,1};};
    assert(ExposedSnowPatch(0,0,150,5,150,roof)==50);
    assert(ExposedSnowPatch(7,0,150,5,150,roof)==NoSurface);
    auto slope=[](double x,double)->SurfaceContact{return {100+x,.7};};
    assert(ExposedSnowPatch(0,0,150,5,150,slope)==NoSurface);
    auto hole=[](double x,double y)->SurfaceContact{return x>4&&y>4?SurfaceContact{-1,0}:SurfaceContact{100,1};};
    assert(ExposedSnowPatch(0,0,150,5,150,hole)==NoSurface);
    auto ledge=[](double x,double)->double{return x>=.8?4:-1;};
    assert(SweptFootprint(0,0,1,30,ledge)==4);
    assert(SweptFootprint(0,0,.1,30,ledge)==-1);
    // Diagonal-only collision escapes the historical cross footprint.
    auto corner=[](double x,double y)->FlightContact{return x>.65&&y>.65?FlightContact{3,.6,0,.8}:FlightContact{};};
    const auto contact=SweptContact(0,0,1,10,corner);
    assert(contact.distance==3&&contact.normalZ==.8);
    const auto earliest=SweptContact(0,0,1,10,[](double x,double y)->FlightContact{
        if(x>.65&&y>.65)return {3,0,0,1};
        if(x<-.9)return {2,-1,0,0};
        return {8,0,0,1};
    });
    assert(earliest.distance==2&&earliest.normalX==-1);
    assert(SweptContact(0,0,.01,10,corner).distance==-1);
    assert(SweptContact(0,0,1,std::numeric_limits<double>::infinity(),corner).distance==-1);
    assert(SweptContact(0,0,1,10,[](double,double){return FlightContact{2,0,0,std::numeric_limits<double>::quiet_NaN()};}).distance==-1);
    // Snow caps follow exposed ramps but reject holes, vertical faces and cliffs.
    const auto ramp=ExposedCoverPatch(0,0,10,2,20,[](double x,double y){return SurfaceContact{7-x*.2-y*.1,.97};});
    assert(ramp.supported&&std::abs(ramp.heights[0]-3)<1e-8&&ramp.heights[1]<ramp.heights[5]);
    assert(!ExposedCoverPatch(0,0,10,2,20,[](double x,double){return x>1?SurfaceContact{}:SurfaceContact{3,1};}).supported);
    assert(!ExposedCoverPatch(0,0,10,2,20,[](double x,double){return SurfaceContact{x>1?8.:3.,1};}).supported);
    assert(!ExposedCoverPatch(0,0,10,2,20,[](double,double){return SurfaceContact{3,.1};}).supported);
    assert(!ExposedCoverPatch(0,0,10,2,20,[](double,double){return SurfaceContact{std::numeric_limits<double>::quiet_NaN(),1};}).supported);
    // Behind a roof no deeper surface can be selected by a downward query.
    for(int i=1;i<1000;++i){
        const double ground=20+i*.01,roofZ=ground+10;
        const auto probe=[&](double,double){return SurfaceContact{100-roofZ,1};};
        assert(std::abs(ExposedSnowPatch(0,0,100,.5,100,probe)-roofZ)<1e-9);
    }
    std::cout<<"1005 footprint and exposed-surface geometry cases passed\n";
}
