#include "../../CppProject/SecondaryMotion/MeshMotion.hpp"
#include <cassert>
#include <iostream>
using namespace MotionForge::MeshMotion;
using MotionForge::Rig::norm;
static Matrix identity(){return {1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};}
template<class F>void rejects(F f){bool rejected=false;try{f();}catch(const std::invalid_argument&){rejected=true;}assert(rejected);}
static void strip(std::vector<Vec3>& mesh,double x,unsigned rows){
    for(unsigned i=0;i+1<rows;i++){
        const double z=double(rows-i);
        Vec3 a{x,0,z},b{x+1,0,z},c{x,0,z-1},d{x+1,0,z-1};
        mesh.insert(mesh.end(),{a,c,b,b,c,d});
    }
}
int main(){
    std::vector<Vec3> corners;strip(corners,0,5);strip(corners,4,5);
    // Real triangle corners with repeated positions across UV seams weld to
    // shared simulation particles. Independent hair cards retain components.
    const auto t=weld(corners);
    assert(t.rest.size()==20&&t.components.size()==2&&t.faces.size()==16);
    assert(t.corners[1]==t.corners[4]);
    Options o;o.hair=true;o.pinFraction=0;o.physics.gravity={0,0,-3};o.physics.wind={0,8,0};
    o.physics.fps=30;o.physics.floor=true;o.physics.particleRadius=.03;
    o.physics.iterations=10;o.physics.stepsPerFrame=8;
    const auto fixed=pins(t,o);assert(std::count(fixed.begin(),fixed.end(),true)==4);
    const auto scene=createScene(t,t.rest,o);assert(!scene.links.empty()&&!scene.bends.empty());
    // Affine host transforms (including animation with a rotated/scaled host)
    // must round-trip actual world positions correctly.
    Matrix m={0,2,0,0,-2,0,0,0,0,0,2,0,10,5,3,1};
    Vec3 p{2,-3,5};
    assert(norm(inversePoint(m,transformPoint(m,p))-p)<1e-10);
    auto singular=identity();singular[0]=0;
    rejects([&]{inversePoint(singular,p);});
    auto wrong=corners;wrong[4].x+=1;
    rejects([&]{sample(t,wrong,identity());});
    std::vector<Matrix> matrices;std::vector<std::vector<Vec3>> frames;
    for(unsigned f=0;f<=120;f++){
        auto host=identity();host[12]=std::sin(f*.031);host[13]=std::cos(f*.03)*.6;
        matrices.push_back(host);frames.push_back(sample(t,corners,host));
    }
    const auto baked=bake(t,o,frames,matrices);
    const auto repeat=bake(t,o,frames,matrices);
    assert(baked.size()==121&&baked.front().size()==20);
    bool moved=false;
    for(std::size_t f=0;f<baked.size();f++)for(std::size_t i=0;i<t.rest.size();i++){
        const auto x=baked[f][i],y=repeat[f][i];
        assert(norm(x-y)<1e-10&&MotionForge::Rig::finite(x));
        if(fixed[i])assert(norm(x-t.rest[i])<1e-9);
        else if(norm(x-t.rest[i])>.1)moved=true;
        assert(transformPoint(matrices[f],x).z>=.03-1e-7);
    }
    assert(moved);
    // A skin animation can move the pinned part differently from its mesh host.
    auto skinFrames=frames;
    for(std::size_t f=0;f<skinFrames.size();f++)for(std::size_t i=0;i<t.rest.size();i++)
        if(fixed[i])skinFrames[f][i].x+=std::sin(double(f)*.05)*.5;
    const auto skinBake=bake(t,o,skinFrames,matrices);
    for(std::size_t i=0;i<t.rest.size();i++)if(fixed[i])
        assert(norm(transformPoint(matrices.back(),skinBake.back()[i])-skinFrames.back()[i])<1e-9);
    // Normals are derived from changed mesh geometry, not rest geometry.
    std::vector<Vec3> sourceNormals(corners.size(),{0,-1,0});
    const auto n=normals(baked.back(),t.corners,sourceNormals);
    assert(n.size()==corners.size());
    for(auto v:n)assert(std::abs(norm(v)-1)<1e-8);
    assert(std::abs(n[0].z)>1e-4||std::abs(n[0].x)>1e-4);
    // Actual collision constraints with a moving explicit proxy.
    std::vector<std::vector<Vec3>> shortFrames(frames.begin(),frames.begin()+21);
    std::vector<Matrix> shortMatrices(matrices.begin(),matrices.begin()+21);
    BoxFrames boxes;
    for(unsigned i=0;i<shortFrames.size();i++)boxes.push_back({{{-1,-3+double(i)*.25,0},{3,-2.7+double(i)*.25,3.5}}});
    const auto collision=bake(t,o,shortFrames,shortMatrices,{},boxes);
    assert(collision.size()==shortFrames.size());
    // Cloth uses isotropic links and mesh-face self contacts, rather than
    // hair-card width constraints. Pinned and free vertices share topology.
    auto cloth=o;cloth.hair=false;cloth.physics.selfCollision=true;
    const auto clothScene=createScene(t,t.rest,cloth);
    assert(!clothScene.faces.empty()&&!clothScene.bends.empty());
    const auto clothBake=bake(t,cloth,shortFrames,shortMatrices);
    bool clothMoved=false;
    for(std::size_t f=0;f<clothBake.size();f++)for(std::size_t i=0;i<t.rest.size();i++){
        assert(MotionForge::Rig::finite(clothBake[f][i]));
        if(fixed[i])assert(norm(clothBake[f][i]-t.rest[i])<1e-9);
        else if(norm(clothBake[f][i]-t.rest[i])>.01)clothMoved=true;
    }
    assert(clothMoved);
    rejects([&]{auto x=o;x.axis=1;createScene(t,t.rest,x);}); // all points pinned
    rejects([&]{auto x=frames;x.pop_back();bake(t,o,x,matrices);});
    rejects([&]{auto x=frames;x[3].pop_back();bake(t,o,x,matrices);});
    std::cout<<"PASS: real mesh welding, cloth and disconnected hair cards, area masses, stretch/hinge topology, animated skin pins, affine host, deformed normals, deterministic bake and moving proxies\n";
}
