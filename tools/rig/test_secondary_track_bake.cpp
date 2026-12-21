#include "../../CppProject/SecondaryMotion/TrackBake.hpp"
#include <cassert>
#include <iostream>
#include <random>
using namespace MotionForge::SecondaryMotion;
bool near(double a,double b,double tolerance=1e-7){return std::abs(a-b)<=tolerance;}
template<class F>void reject(F function){bool rejected=false;try{function();}catch(const std::invalid_argument&){rejected=true;}assert(rejected);}
int main(){
    // Fast crossing of both thin axis-aligned proxies and round colliders.
    Box box{{-1,-1,-.1},{1,1,.1}};
    Particle fast{{0,0,-5},{0,0,5},1,false};
    assert(boxContact(fast,box,.05,.4)&&near(fast.position.z,.15));
    assert(fast.previous.z>=fast.position.z-1e-8);
    Particle farInside{{0,0,-.08},{0,0,5},1,false};
    assert(boxContact(farInside,box,0,0)&&near(farInside.position.z,.1));
    Particle sphere{{5,0,0},{-5,0,0},1,false};
    assert(sphereContact(sphere,{{0,0,0},1},.1,.1)&&near(sphere.position.x,-1.1));
    Particle center{{0,0,0},{0,0,0},1,false};
    assert(sphereContact(center,{{0,0,0},1},.1,0)&&near(norm(center.position),1.1));
    Particle outside{{2,2,-5},{2,2,5},1,false};assert(!boxContact(outside,box,0,0));
    // Self-contacts separate unlinked particle spheres without kinetic kicks.
    Particle a{{0,0,1},{-.2,0,1},1,false},b{{.2,0,1},{.4,0,1},1,false};
    assert(particleContact(a,b,1)&&near(norm(b.position-a.position),1));
    assert(near(a.position.x,-.4)&&near(b.position.x,.6));
    assert(near(norm(a.position-a.previous),0)&&near(norm(b.position-b.previous),0));
    Particle anchor{{0,0,1},{0,0,1},0,true},coincident{{0,0,1},{0,0,1},1,false};
    assert(particleContact(anchor,coincident,1)&&near(anchor.position.x,0)&&near(coincident.position.x,1));
    Particle heavy{{0,0,1},{0,0,1},.25,false},light{{.2,0,1},{.2,0,1},1,false};
    assert(particleContact(heavy,light,1)&&near(heavy.position.x,-.16)&&near(light.position.x,.84));
    assert(!particleContact(heavy,light,1-1e-7));
    // A moving obstacle sweeps past a stationary point between sampled frames.
    Particle stationary{{0,0,0},{0,0,0},1,false};
    const Box oldBox{{-4,-1,-1},{-2,1,1}},newBox{{2,-1,-1},{4,1,1}};
    assert(movingBoxContact(stationary,oldBox,newBox,.05,.1));
    assert(stationary.position.x>=4.05-1e-7);
    Particle outsideMoving{{0,3,0},{0,3,0},1,false};
    assert(!movingBoxContact(outsideMoving,oldBox,newBox,.05,.1)&&near(outsideMoving.previous.y,3));
    // Nonadjacent strand segment and cloth triangle, even when endpoints
    // are far from the penetrating particle.
    Particle pa{{-2,0,0},{-2,0,0},0,true},pb{{2,0,0},{2,0,0},0,true};
    Particle strand{{0,.05,0},{0,.05,0},1,false};
    assert(segmentContact(strand,pa,pb,.2)&&near(strand.position.y,.2));
    Particle fa{{0,0,0},{0,0,0},0,true},fb{{4,0,0},{4,0,0},0,true},fc{{0,4,0},{0,4,0},0,true};
    Particle penetrating{{1,1,-.5},{1,1,.5},1,false};
    assert(faceContact(penetrating,fa,fb,fc,.1)&&near(penetrating.position.z,.1));
    Particle farFromFace{{5,5,-.5},{5,5,.5},1,false};
    assert(!faceContact(farFromFace,fa,fb,fc,.1));
    Scene moving;moving.settings.gravity={0,0,0};moving.settings.fps=1;moving.settings.stepsPerFrame=1;
    moving.particles={{{0,0,0},{0,0,0},1,false}};
    const auto swept=bakeAnchored(moving,1,{},{{oldBox},{newBox}});
    assert(swept.back()[0].x>=4-1e-7);
    reject([&]{bakeAnchored(moving,1,{},{{oldBox},{}});});
    Scene contacts;contacts.settings.gravity={0,0,0};contacts.settings.particleRadius=.5;contacts.settings.selfCollision=true;
    contacts.particles={{{0,0,1},{0,0,1},0,true},{{.25,0,1},{.25,0,1},1,false},{{0,0,1},{0,0,1},1,false}};
    contacts.links={{0,1,.25,1}};
    const auto pairs=selfContactPairs(contacts);
    assert(pairs.size()==2&&pairs[0][0]==0&&pairs[0][1]==2&&pairs[1][0]==1&&pairs[1][1]==2);
    const auto selfFrames=bake(contacts,3);
    assert(near(selfFrames.back()[0].x,0)&&near(norm(selfFrames.back()[1]-selfFrames.back()[0]),.25));
    assert(norm(selfFrames.back()[1]-selfFrames.back()[2])>=1-1e-6);
    assert(norm(selfFrames.back()[2]-selfFrames.back()[0])>=1-1e-6);
    contacts.settings.selfCollision=false;
    assert(selfContactPairs(contacts).empty()&&near(norm(bake(contacts,3).back()[2]-contacts.particles[0].position),0));
    contacts.settings.selfCollision=true;contacts.settings.particleRadius=0;
    reject([&]{bake(contacts,3);});
    Scene dense;dense.settings.selfCollision=true;dense.settings.particleRadius=.25;
    dense.particles.resize(129);
    reject([&]{bake(dense,1);});
    dense.particles.resize(128);dense.settings.iterations=64;dense.settings.stepsPerFrame=64;
    reject([&]{bake(dense,10);});
    TrackOptions options;options.frames=90;options.settings.floor=true;options.settings.particleRadius=.02;
    std::vector<Vec3> points={{0,0,4},{0,0,3},{0,0,2},{0,0,1}};
    std::vector<std::vector<Vec3>> anchors;
    for(unsigned f=0;f<=options.frames;++f)anchors.push_back({{std::sin(f*.02),0,4}});
    auto baked=bakeTracks(points,options,anchors);
    auto repeated=bakeTracks(points,options,anchors);
    assert(baked.size()==3);
    for(std::size_t t=0;t<baked.size();++t){
        assert(baked[t].size()==91);
        for(std::size_t f=0;f<baked[t].size();++f){
            auto p=baked[t][f],q=repeated[t][f];
            assert(finite(p)&&p.z>=options.settings.particleRadius-1e-7);
            assert(near(p.x,q.x)&&near(p.y,q.y)&&near(p.z,q.z));
            auto anchor=t==0?anchors[f][0]:baked[t-1][f];
            assert(std::abs(norm(p-anchor)-1)<.15);
        }
    }
    assert(std::abs(baked.back().back().x)>.1);
    options.mode=TrackMode::Hair;options.bending=.75;
    options.settings.wind={4,0,0};
    auto hair=bakeTracks(points,options,anchors);
    assert(std::abs(hair.back().back().x-baked.back().back().x)>.05);
    // Independent hair strands: the first row has two animated scalp tracks,
    // no lateral spring can pull the other strand when one anchor moves.
    TrackOptions bundle;bundle.mode=TrackMode::Hair;bundle.columns=2;bundle.frames=90;
    const std::vector<Vec3> strands={{0,0,4},{8,0,4},{0,0,3},{8,0,3},{0,0,2},{8,0,2}};
    std::vector<std::vector<Vec3>> scalp;
    for(unsigned f=0;f<=bundle.frames;f++)scalp.push_back({{std::sin(f*.02),0,4},{8,0,4}});
    const auto bundleScene=trackScene(strands,bundle);
    assert(bundleScene.links.size()==4&&bundleScene.bends.size()==2);
    const auto hairBundle=bakeTracks(strands,bundle,scalp);
    assert(hairBundle.size()==4);
    for(auto p:hairBundle[1])assert(near(p.x,8));
    for(auto p:hairBundle[3])assert(near(p.x,8));
    assert(std::abs(hairBundle[2].back().x)>.1);
    options.mode=TrackMode::Cloth;options.columns=3;options.frames=120;
    options.settings.gravity={0,0,-9.81};options.settings.wind={0,4,0};
    std::vector<Vec3> grid;
    for(int row=0;row<4;++row)for(int col=0;col<3;++col)grid.push_back({double(col),0,4.-row});
    std::vector<std::vector<Vec3>> pins(121,std::vector<Vec3>(grid.begin(),grid.begin()+3));
    for(std::size_t f=0;f<pins.size();++f)for(auto& p:pins[f])p.x+=std::sin(f*.01);
    const auto topology=trackScene(grid,options);
    assert(topology.particles.size()==12&&topology.links.size()==29);
    assert(topology.bends.size()==10&&topology.faces.size()==12);
    auto cloth=bakeTracks(grid,options,pins,{{{-2,-2,-.2},{4,3,0}}});
    assert(cloth.size()==9);
    for(const auto& track:cloth)for(auto p:track)assert(finite(p)&&p.z>=.02-1e-5);
    assert(std::abs(cloth.back().back().y)>.05);
    reject([&]{auto invalid=options;invalid.columns=5;bakeTracks(grid,invalid,pins);});
    reject([&]{auto invalid=grid;invalid[4]=invalid[3];bakeTracks(invalid,options,pins);});
    reject([&]{auto invalid=options;invalid.frames=900;bakeTracks(grid,invalid,pins);});
    reject([&]{auto invalid=pins;invalid.pop_back();bakeTracks(grid,options,invalid);});
    reject([&]{auto invalid=pins;invalid[2][0].z=std::numeric_limits<double>::infinity();bakeTracks(grid,options,invalid);});
    std::cout<<"PASS: track chain, hair strand, cloth topology, animated anchors, deterministic baking, swept AABB/sphere contacts, ground radius, inverse-mass self-contact, linked-neighbor exclusion, validation and budgets\n";
}
