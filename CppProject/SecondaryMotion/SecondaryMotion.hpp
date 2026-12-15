#pragma once
// Deterministic fixed-step position-based secondary motion prototype.
// Supports pinned hair strands, chains and triangle/quad cloth *edges*;
// no mesh render binding, angular joint or editor bake integration yet.
#include "../Rig/RigCore.hpp"
#include <cstdint>
#include <vector>
namespace MotionForge::SecondaryMotion
{
using Rig::Vec3; using Rig::finite; using Rig::norm; using Rig::normal;
struct Particle{
 Vec3 position;
 Vec3 previous;
 double inverseMass=1;
 bool pinned=false;
};
struct Link{std::size_t a=0,b=0;double rest=1;double stiffness=1;};
struct Sphere{Vec3 center;double radius=1;};
struct Settings{
 Vec3 gravity={0,0,-9.81};
 Vec3 wind={};
 double damping=0.02;
 unsigned iterations=8;
 unsigned stepsPerFrame=8;
 double fps=30;
 bool floor=false;
 double floorZ=0;
};
struct Scene{
 std::vector<Particle> particles;
 std::vector<Link> links;
 std::vector<Sphere> colliders;
 Settings settings;
};
inline void validate(const Scene& scene){
 Rig::check(!scene.particles.empty()&&scene.particles.size()<=4096,"Particle count invalid");
 Rig::check(scene.links.size()<=16384&&scene.colliders.size()<=256,"Secondary motion element limit exceeded");
 const auto& s=scene.settings;
 Rig::check(finite(s.gravity)&&finite(s.wind)&&norm(s.gravity)<1e5&&norm(s.wind)<1e5,"Invalid environmental forces");
 Rig::check(std::isfinite(s.fps)&&s.fps>=1&&s.fps<=240&&s.stepsPerFrame>=1&&s.stepsPerFrame<=64
 &&s.iterations>=1&&s.iterations<=64&&std::isfinite(s.damping)&&s.damping>=0&&s.damping<=1
 &&std::isfinite(s.floorZ),"Invalid secondary motion settings");
 for(auto p:scene.particles)
  Rig::check(finite(p.position)&&finite(p.previous)&&std::isfinite(p.inverseMass)
    &&p.inverseMass>=0&&p.inverseMass<=1e6,"Invalid secondary motion particle");
 for(auto l:scene.links)
  Rig::check(l.a<scene.particles.size()&&l.b<scene.particles.size()&&l.a!=l.b
   &&std::isfinite(l.rest)&&l.rest>0&&l.rest<1e8
   &&std::isfinite(l.stiffness)&&l.stiffness>=0&&l.stiffness<=1,"Invalid secondary motion link");
 for(auto c:scene.colliders)
  Rig::check(finite(c.center)&&std::isfinite(c.radius)&&c.radius>0,"Invalid secondary motion collider");
}
inline void tick(Scene& scene,double dt){
 const auto& s=scene.settings;
 const Vec3 accel=s.gravity+s.wind;
 for(auto& p:scene.particles){
  if(p.pinned||p.inverseMass==0){p.previous=p.position;continue;}
  Vec3 current=p.position;
  p.position=p.position+(p.position-p.previous)*(1-s.damping)+accel*(dt*dt);
  p.previous=current;
 }
 for(unsigned iter=0;iter<s.iterations;++iter){
  for(const auto& l:scene.links){
   auto& a=scene.particles[l.a];auto& b=scene.particles[l.b];
   double wa=a.pinned?0:a.inverseMass, wb=b.pinned?0:b.inverseMass;
   if(wa+wb<=0)continue;
   Vec3 d=b.position-a.position;double distance=norm(d);
   if(distance<1e-12)continue;
   Vec3 fix=d*((distance-l.rest)/distance*l.stiffness/(wa+wb));
   a.position=a.position+fix*wa;b.position=b.position-fix*wb;
  }
  for(auto& p:scene.particles){
   if(p.pinned||p.inverseMass<=0)continue;
   if(s.floor&&p.position.z<s.floorZ)p.position.z=s.floorZ;
   for(const auto& c:scene.colliders){
    Vec3 delta=p.position-c.center;
    if(norm(delta)<c.radius)p.position=c.center+normal(delta)*c.radius;
   }
  }
 }
}
inline std::vector<std::vector<Vec3>> bake(Scene scene,unsigned frames){
 validate(scene);
 Rig::check(frames<=1800&&static_cast<std::uint64_t>(frames+1)*scene.particles.size()<=200000,
    "Secondary motion bake would exceed sample budget");
 std::vector<std::vector<Vec3>> result;
 result.reserve(frames+1);
 for(unsigned frame=0;frame<=frames;++frame){
  std::vector<Vec3> positions;positions.reserve(scene.particles.size());
  for(const auto& p:scene.particles)positions.push_back(p.position);
  result.push_back(std::move(positions));
  if(frame==frames)break;
  const double dt=1.0/(scene.settings.fps*scene.settings.stepsPerFrame);
  for(unsigned i=0;i<scene.settings.stepsPerFrame;++i)tick(scene,dt);
 }
 return result;
}
}
