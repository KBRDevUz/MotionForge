#include "../../CppProject/SecondaryMotion/LiveMeshMotion.hpp"
#include <cassert>
#include <iostream>
using namespace MotionForge::MeshMotion;
using MotionForge::Rig::norm;
static Matrix host(double x=0){return {1,0,0,0,0,1,0,0,0,0,1,0,x,0,0,1};}
int main(){
    std::vector<Vec3> corners;
    for(int col=0;col<3;col++)for(int row=0;row<4;row++){
        Vec3 a{double(col),0,5.-row},b{col+1.,0,5.-row},c{double(col),0,4.-row},d{col+1.,0,4.-row};
        corners.insert(corners.end(),{a,c,b,b,c,d});
    }
    const auto t=weld(corners);Options o;o.pinFraction=0;o.physics.wind={0,9,0};
    o.physics.stepsPerFrame=8;o.physics.iterations=6;o.physics.fps=30;o.physics.floor=true;o.physics.particleRadius=.03;
    const auto fixed=pins(t,o);
    for(bool hair:{false,true}){
        o.hair=hair;LiveState live(t,o),fractional(t,o);
        std::vector<Matrix> matrices;
        std::vector<std::vector<Vec3>> samples;
        for(int f=0;f<=90;f++){auto m=host(f*.05);matrices.push_back(m);samples.push_back(sample(t,corners,m));}
        const auto cached=bake(t,o,samples,matrices);
        bool moved=false;
        // Linear host motion sampled at different rates still reaches the
        // same quantized simulation steps and attachments.
        for(int frame=0;frame<=90;frame++){
            auto m=host(frame*.05);auto sampleA=sample(t,corners,m);
            auto a=live.evaluate(sampleA,m,{},frame);
            if(frame>0){auto half=host((frame-.5)*.05);fractional.evaluate(sample(t,corners,half),half,{},frame-.5);}
            auto b=fractional.evaluate(sampleA,m,{},frame);
            for(std::size_t i=0;i<a.size();i++){
                assert(norm(a[i]-b[i])<1e-7);
                assert(norm(a[i]-cached[frame][i])<1e-7);
                if(fixed[i])assert(norm(a[i]-t.rest[i])<1e-9);
                else if(norm(a[i]-t.rest[i])>.1)moved=true;
            }
            auto duplicate=live.evaluate(sampleA,m,{},frame);
            for(std::size_t i=0;i<a.size();i++)assert(norm(a[i]-duplicate[i])<1e-9);
        }
        assert(moved);
        auto initial=live.evaluate(sample(t,corners,host()),host(),{},0);
        for(std::size_t i=0;i<initial.size();i++)assert(norm(initial[i]-t.rest[i])<1e-9);
        auto seek=live.evaluate(sample(t,corners,host(1)),host(1),{},50);
        for(std::size_t i=0;i<seek.size();i++)assert(norm(seek[i]-t.rest[i])<1e-9);
        auto edit=sample(t,corners,host(1));for(auto& p:edit)p.y+=2;
        auto edited=live.evaluate(edit,host(1),{},50);
        for(std::size_t i=0;i<edited.size();i++)assert(norm(edited[i]-(t.rest[i]+Vec3{0,2,0}))<1e-9);
        std::vector<Box> box{{{-1,-1,0},{4,-.9,5}}};
        const auto still=sample(t,corners,host());
        live.evaluate(still,host(),box,0);
        fractional.evaluate(still,host(),box,0);
        for(int f=1;f<=12;f++){
            const auto prior=box[0];
            box[0].minimum.y+=.15;box[0].maximum.y+=.15;
            // More than one render sample per solver tick: the collider
            // sweep should still cover the full motion between actual ticks.
            for(int s=1;s<=32;s++){
                const Box b=MotionForge::SecondaryMotion::interpolateBox(prior,box[0],s/32.);
                auto refined=fractional.evaluate(still,host(),{b},f-1+s/32.);
                if(s==32){
                    auto output=live.evaluate(still,host(),box,f);
                    for(std::size_t i=0;i<output.size();i++){
                        assert(MotionForge::Rig::finite(output[i]));
                        assert(norm(output[i]-refined[i])<1e-7);
                    }
                }
            }
        }
    }
    std::vector<Vec3> sheet;
    for(int col=0;col<16;col++)for(int row=0;row<16;row++){
        Vec3 a{col*.2,0,4.-row*.2},b{(col+1)*.2,0,4.-row*.2},c{col*.2,0,4.-(row+1)*.2},d{(col+1)*.2,0,4.-(row+1)*.2};
        sheet.insert(sheet.end(),{a,c,b,b,c,d});
    }
    const auto dense=weld(sheet);assert(dense.rest.size()==289);
    o.hair=false;LiveState stress(dense,o);
    bool displaced=false;
    for(int f=0;f<=120;f++){
        auto m=host(.2*std::sin(f*.1));auto local=stress.evaluate(sample(dense,sheet,m),m,{},f);
        for(std::size_t i=0;i<local.size();i++){
            assert(MotionForge::Rig::finite(local[i])&&transformPoint(m,local[i]).z>=o.physics.particleRadius-1e-8);
            if(norm(local[i]-dense.rest[i])>.1)displaced=true;
        }
    }
    assert(displaced);
    std::cout<<"PASS: live cloth/hair, fixed substeps, fractional playback and bake parity, moving pins/colliders, same-frame edits and seek reset\n";
}
