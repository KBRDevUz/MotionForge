#pragma once
// Deterministic fixed-step position-based secondary motion.
// Particle constraints are designed for strands and cloth grid topology.
// The editor can bake existing scene-track positions; this is not a soft-mesh renderer.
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
// Optional second-neighbor distance constraint for strand/cloth bending.
struct Bend{std::size_t a=0,b=0;double rest=1;double stiffness=.25;};
struct Sphere{Vec3 center;double radius=1;};
struct Box{Vec3 minimum,maximum;};
struct Face{std::size_t a,b,c;};
using BoxFrames=std::vector<std::vector<Box>>;
struct Settings{
 Vec3 gravity={0,0,-9.81};
 Vec3 wind={};
 double damping=0.02;
 unsigned iterations=8;
 unsigned stepsPerFrame=8;
 double fps=30;
 bool floor=false;
 double floorZ=0;
 double particleRadius=0;
 double contactFriction=.15;
 bool selfCollision=false;
};
struct Scene{
 std::vector<Particle> particles;
 std::vector<Link> links;
 std::vector<Bend> bends;
 std::vector<Sphere> colliders;
 std::vector<Box> boxes;
 std::vector<Face> faces;
 Settings settings;
};
inline void validate(const Scene& scene){
 Rig::check(!scene.particles.empty()&&scene.particles.size()<=4096,"Particle count invalid");
 Rig::check(scene.links.size()<=16384&&scene.bends.size()<=16384&&scene.colliders.size()+scene.boxes.size()<=256&&scene.faces.size()<=8192,"Secondary motion element limit exceeded");
 const auto& s=scene.settings;
 Rig::check(finite(s.gravity)&&finite(s.wind)&&norm(s.gravity)<1e5&&norm(s.wind)<1e5,"Invalid environmental forces");
 Rig::check(std::isfinite(s.fps)&&s.fps>=1&&s.fps<=240&&s.stepsPerFrame>=1&&s.stepsPerFrame<=64
 &&s.iterations>=1&&s.iterations<=64&&std::isfinite(s.damping)&&s.damping>=0&&s.damping<=1
 &&std::isfinite(s.floorZ)&&std::isfinite(s.particleRadius)&&s.particleRadius>=0&&s.particleRadius<1e6
 &&std::isfinite(s.contactFriction)&&s.contactFriction>=0&&s.contactFriction<=1,"Invalid secondary motion settings");
 Rig::check(!s.selfCollision||(s.particleRadius>0&&scene.particles.size()<=128),"Self-collision requires positive thickness and at most 128 particles");
 for(auto p:scene.particles)
  Rig::check(finite(p.position)&&finite(p.previous)&&std::isfinite(p.inverseMass)
    &&p.inverseMass>=0&&p.inverseMass<=1e6,"Invalid secondary motion particle");
 for(auto l:scene.links)
  Rig::check(l.a<scene.particles.size()&&l.b<scene.particles.size()&&l.a!=l.b
   &&std::isfinite(l.rest)&&l.rest>0&&l.rest<1e8
   &&std::isfinite(l.stiffness)&&l.stiffness>=0&&l.stiffness<=1,"Invalid secondary motion link");
 for(auto l:scene.bends)
  Rig::check(l.a<scene.particles.size()&&l.b<scene.particles.size()&&l.a!=l.b
   &&std::isfinite(l.rest)&&l.rest>0&&l.rest<1e8
   &&std::isfinite(l.stiffness)&&l.stiffness>=0&&l.stiffness<=1,"Invalid secondary motion bending constraint");
 for(const auto f:scene.faces)
  Rig::check(f.a<scene.particles.size()&&f.b<scene.particles.size()&&f.c<scene.particles.size()&&
    f.a!=f.b&&f.a!=f.c&&f.b!=f.c,"Invalid cloth face");
 for(auto c:scene.colliders)
  Rig::check(finite(c.center)&&std::isfinite(c.radius)&&c.radius>0&&c.radius<1e8,"Invalid secondary motion collider");
 for(auto box:scene.boxes)
  Rig::check(finite(box.minimum)&&finite(box.maximum)&&box.minimum.x<box.maximum.x&&box.minimum.y<box.maximum.y&&box.minimum.z<box.maximum.z,"Invalid secondary motion box");
}
inline double component(Vec3 p,int i){return i==0?p.x:i==1?p.y:p.z;}
inline Vec3 axisNormal(int i,double sign){return i==0?Vec3{sign,0,0}:i==1?Vec3{0,sign,0}:Vec3{0,0,sign};}
// Contact response uses the previous Verlet point so an impact does not
// introduce artificial velocity when the particle is pushed out of geometry.
inline void applyContact(Particle& p,Vec3 position,Vec3 n,double friction){
 Vec3 velocity=p.position-p.previous;
 double inward=Rig::dot(velocity,n);
 if(inward<0)velocity=velocity-n*inward;
 Vec3 normalVelocity=n*Rig::dot(velocity,n);
 p.position=position;
 p.previous=p.position-(normalVelocity+(velocity-normalVelocity)*(1-friction));
}
inline bool sphereContact(Particle& p,const Sphere& sphere,double thickness,double friction){
 double radius=sphere.radius+thickness;
 Vec3 from=p.previous-sphere.center,movement=p.position-p.previous;
 double a=Rig::dot(movement,movement),b=Rig::dot(from,movement),c=Rig::dot(from,from)-radius*radius;
 // Continuous entry is checked first so an endpoint just inside the far side
 // cannot be projected entirely through the collider.
 if(a>1e-18&&c>=0&&b<0){
    double discriminant=b*b-a*c;
    if(discriminant>=0){
       double t=(-b-std::sqrt(discriminant))/a;
       if(t>=0&&t<=1){
          Vec3 hit=p.previous+movement*t,n=normal(hit-sphere.center,{0,0,1});
          applyContact(p,hit,n,friction);return true;
       }
    }
 }
 Vec3 delta=p.position-sphere.center;
 double distance=norm(delta);
 if(distance<radius){
    Vec3 n=distance>1e-12?delta/distance:normal(p.previous-sphere.center,{0,0,1});
    applyContact(p,sphere.center+n*radius,n,friction);return true;
 }
 return false;
}
inline bool boxContact(Particle& p,const Box& box,double thickness,double friction){
 Vec3 lo=box.minimum-Vec3{thickness,thickness,thickness},hi=box.maximum+Vec3{thickness,thickness,thickness};
 bool inside=true,previousInside=true;
 for(int i=0;i<3;++i){
    inside=inside&&component(p.position,i)>component(lo,i)&&component(p.position,i)<component(hi,i);
    previousInside=previousInside&&component(p.previous,i)>component(lo,i)&&component(p.previous,i)<component(hi,i);
 }
 if(!previousInside){
    Vec3 movement=p.position-p.previous;double entry=0,exit=1;Vec3 n{};bool intersects=true;
    for(int i=0;i<3;++i){
       double from=component(p.previous,i),d=component(movement,i),lower=component(lo,i),upper=component(hi,i);
       if(std::abs(d)<1e-12){if(from<=lower||from>=upper){intersects=false;break;}continue;}
       double a=(lower-from)/d,b=(upper-from)/d;Vec3 plane=axisNormal(i,d>0?-1:1);
       if(a>b)std::swap(a,b);
       if(a>=entry){entry=a;n=plane;}
       exit=std::min(exit,b);if(entry>exit){intersects=false;break;}
    }
    if(intersects&&entry>=0&&entry<=1&&norm(n)>1e-12&&Rig::dot(movement,n)<0){
       applyContact(p,p.previous+movement*entry,n,friction);return true;
    }
 }
 if(inside){
    double best=std::numeric_limits<double>::infinity();Vec3 n;
    for(int i=0;i<3;++i){
       double a=component(p.position,i)-component(lo,i),b=component(hi,i)-component(p.position,i);
       if(a<best){best=a;n=axisNormal(i,-1);}
       if(b<best){best=b;n=axisNormal(i,1);}
    }
    applyContact(p,p.position+n*best,n,friction);return true;
 }
 return false;
}
// Moving AABB contact in the collider's relative frame. The previous
// particle is translated by collider motion so a fast obstacle cannot sweep
// through a stationary particle unnoticed. Rotation/expansion are bounds
// approximations, not deformable triangle mesh collision.
inline Box interpolateBox(const Box& a,const Box& b,double t){
 return {a.minimum*(1-t)+b.minimum*t,a.maximum*(1-t)+b.maximum*t};
}
inline bool movingBoxContact(Particle& p,const Box& previous,const Box& current,double thickness,double friction){
 const Vec3 displacement=((current.minimum+current.maximum)-(previous.minimum+previous.maximum))*.5;
 const Vec3 originalPrevious=p.previous;
 p.previous=p.previous+displacement;
 if(!boxContact(p,current,thickness,friction)){p.previous=originalPrevious;return false;}
 p.previous=p.previous-displacement;
 return true;
}
// Adjacent particles already share a stretch constraint. Their collision
// spheres may deliberately overlap, especially in thick chains and cloth.
using ContactPair=std::array<std::size_t,2>;
inline std::vector<ContactPair> selfContactPairs(const Scene& scene){
 std::vector<ContactPair> pairs;
 if(!scene.settings.selfCollision)return pairs;
 const auto count=scene.particles.size();
 Rig::check(count<=128&&scene.settings.particleRadius>0,"Invalid secondary self-collision selection");
 std::vector<bool> linked(count*count,false);
 for(const auto& link:scene.links){
  Rig::check(link.a<count&&link.b<count,"Invalid self-collision link");
  linked[link.a*count+link.b]=linked[link.b*count+link.a]=true;
 }
 for(std::size_t a=0;a<count;++a)for(std::size_t b=a+1;b<count;++b){
  if(linked[a*count+b])continue;
  const auto& x=scene.particles[a];const auto& y=scene.particles[b];
  if((x.pinned||x.inverseMass==0)&&(y.pinned||y.inverseMass==0))continue;
  pairs.push_back({a,b});
 }
 return pairs;
}
// Separate overlapping unlinked spheres. Inverse mass distributes correction;
// a pinned anchor is never displaced. Correct previous points as well so
// contact alone does not create an explosive Verlet velocity.
inline bool particleContact(Particle& a,Particle& b,double diameter){
 const double wa=a.pinned?0:a.inverseMass,wb=b.pinned?0:b.inverseMass,total=wa+wb;
 if(total<=0||diameter<=0)return false;
 const Vec3 delta=b.position-a.position;
 const double squared=Rig::dot(delta,delta);
 if(squared>=diameter*diameter)return false;
 const double distance=std::sqrt(squared);
 const Vec3 n=distance>1e-12?delta/distance:normal(b.previous-a.previous,{1,0,0});
 Vec3 va=a.position-a.previous,vb=b.position-b.previous;
 const double penetration=diameter-distance;
 const double fractionA=wa/total,fractionB=wb/total;
 const double closing=Rig::dot(vb-va,n);
 if(closing<0){
  va=va+n*(closing*fractionA);
  vb=vb-n*(closing*fractionB);
 }
 if(wa>0){a.position=a.position-n*(penetration*fractionA);a.previous=a.position-va;}
 if(wb>0){b.position=b.position+n*(penetration*fractionB);b.previous=b.position-vb;}
 return true;
}
// Vertex-to-triangle and vertex-to-segment contacts cover gaps between
// particle spheres. Barycentric inverse masses share each correction with
// moving vertices, preserving pinned anchors and avoiding artificial kicks.
struct SurfacePair{std::size_t particle,element;};
struct SurfacePairs{std::vector<SurfacePair> segments,faces;};
inline SurfacePairs surfacePairs(const Scene& scene){
 SurfacePairs result;
 if(!scene.settings.selfCollision)return result;
 const auto n=scene.particles.size();
 Rig::check(n<=128,"Surface self-contact is limited to 128 particles");
 std::vector<bool> adjacent(n*n);
 for(const auto l:scene.links){adjacent[l.a*n+l.b]=adjacent[l.b*n+l.a]=true;}
 auto excluded=[&](std::size_t p,std::size_t q){return p==q||adjacent[p*n+q];};
 for(std::size_t p=0;p<n;++p){
  // Cloth uses its faces; hair and chain use actual structural segments.
  if(scene.faces.empty())for(std::size_t l=0;l<scene.links.size();++l){
   const auto edge=scene.links[l];
   if(!excluded(p,edge.a)&&!excluded(p,edge.b))result.segments.push_back({p,l});
  }
  for(std::size_t f=0;f<scene.faces.size();++f){
   const auto face=scene.faces[f];
   if(!excluded(p,face.a)&&!excluded(p,face.b)&&!excluded(p,face.c))result.faces.push_back({p,f});
  }
 }
 return result;
}
inline double mass(const Particle& p){return p.pinned?0:p.inverseMass;}
inline void shiftContact(Particle& p,Vec3 delta){
 if(mass(p)>0){p.position=p.position+delta;p.previous=p.previous+delta;}
}
inline bool segmentContact(Particle& p,Particle& a,Particle& b,double radius){
 const auto ab=b.position-a.position;const auto length2=Rig::dot(ab,ab);
 if(length2<1e-14)return false;
 const double t=Rig::dot(p.position-a.position,ab)/length2;
 if(t<=0||t>=1)return false; // endpoint sphere contacts already handle this
 const auto closest=a.position+ab*t,delta=p.position-closest;
 const double distance=norm(delta);
 if(distance>=radius)return false;
 const auto axis=normal(ab);
 auto side=p.previous-(a.previous*(1-t)+b.previous*t);
 side=side-axis*Rig::dot(side,axis);
 const auto fallback=normal(Rig::cross(axis,std::abs(axis.z)<.8?Vec3{0,0,1}:Vec3{0,1,0}));
 const auto n=distance>1e-10?delta/distance:normal(side,fallback);
 const double wp=mass(p),wa=mass(a),wb=mass(b),u=1-t;
 const double denom=wp+wa*u*u+wb*t*t;
 if(denom<=0)return false;
 const auto correction=n*((radius-distance)/denom);
 shiftContact(p,correction*wp);shiftContact(a,correction*(-wa*u));shiftContact(b,correction*(-wb*t));
 return true;
}
inline bool faceContact(Particle& p,Particle& a,Particle& b,Particle& c,double radius){
 const auto ab=b.position-a.position,ac=c.position-a.position;
 const auto normalVector=Rig::cross(ab,ac);
 if(norm(normalVector)<1e-10)return false;
 const auto n=normal(normalVector);
 const auto delta=p.position-a.position;
 const double signedDistance=Rig::dot(delta,n);
 const auto projected=delta-n*signedDistance;
 const double d00=Rig::dot(ab,ab),d01=Rig::dot(ab,ac),d11=Rig::dot(ac,ac);
 const double denominator=d00*d11-d01*d01;
 if(denominator<1e-18)return false;
 const double v=(d11*Rig::dot(projected,ab)-d01*Rig::dot(projected,ac))/denominator;
 const double w=(d00*Rig::dot(projected,ac)-d01*Rig::dot(projected,ab))/denominator,u=1-v-w;
 if(u<0||v<0||w<0)return false;
 const auto oldNormal=normal(Rig::cross(b.previous-a.previous,c.previous-a.previous),n);
 const double oldDistance=Rig::dot(p.previous-(a.previous*u+b.previous*v+c.previous*w),oldNormal);
 // Preserve the previous side when a particle crossed the face in this
 // substep; use thickness on both sides of the current triangle.
 const double sign=std::abs(oldDistance)>1e-9?(oldDistance>0?1.:-1.):(signedDistance>=0?1.:-1.);
 if(signedDistance*sign<0&&std::abs(oldDistance)>1e-9){
  const double t=std::clamp(oldDistance/(oldDistance-signedDistance),0.,1.);
  const auto pa=a.previous*(1-t)+a.position*t,pb=b.previous*(1-t)+b.position*t,pc=c.previous*(1-t)+c.position*t;
  const auto point=p.previous*(1-t)+p.position*t,edge1=pb-pa,edge2=pc-pa,q=point-pa;
  const double aa=Rig::dot(edge1,edge1),ab2=Rig::dot(edge1,edge2),bb=Rig::dot(edge2,edge2),den=aa*bb-ab2*ab2;
  if(den<=1e-18)return false;
  const double vb=(bb*Rig::dot(q,edge1)-ab2*Rig::dot(q,edge2))/den;
  const double wc=(aa*Rig::dot(q,edge2)-ab2*Rig::dot(q,edge1))/den;
  if(vb<0||wc<0||vb+wc>1)return false;
 }
 const double penetration=radius-signedDistance*sign;
 if(penetration<=0)return false;
 const double wp=mass(p),wa=mass(a),wb=mass(b),wc=mass(c),total=wp+wa*u*u+wb*v*v+wc*w*w;
 if(total<=0)return false;
 const auto correction=n*(sign*penetration/total);
 shiftContact(p,correction*wp);shiftContact(a,correction*(-wa*u));shiftContact(b,correction*(-wb*v));shiftContact(c,correction*(-wc*w));
 return true;
}
inline void tick(Scene& scene,double dt,const std::vector<ContactPair>& selfPairs={},const SurfacePairs& surfaces={},
 const std::vector<Box>& oldBoxes={},const std::vector<Box>& newBoxes={}){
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
  for(const auto& l:scene.bends){
   auto& a=scene.particles[l.a];auto& b=scene.particles[l.b];
   double wa=a.pinned?0:a.inverseMass,wb=b.pinned?0:b.inverseMass;
   if(wa+wb<=0)continue;
   Vec3 d=b.position-a.position;double distance=norm(d);
   if(distance<1e-12)continue;
   Vec3 fix=d*((distance-l.rest)/distance*l.stiffness/(wa+wb));
   a.position=a.position+fix*wa;b.position=b.position-fix*wb;
  }
  for(const auto& pair:selfPairs)
   particleContact(scene.particles[pair[0]],scene.particles[pair[1]],s.particleRadius*2);
  for(const auto pair:surfaces.segments){const auto edge=scene.links[pair.element];segmentContact(scene.particles[pair.particle],scene.particles[edge.a],scene.particles[edge.b],s.particleRadius*2);}
  for(const auto pair:surfaces.faces){const auto face=scene.faces[pair.element];faceContact(scene.particles[pair.particle],scene.particles[face.a],scene.particles[face.b],scene.particles[face.c],s.particleRadius*2);}
  for(auto& p:scene.particles){
   if(p.pinned||p.inverseMass<=0)continue;
   if(s.floor&&p.position.z<s.floorZ+s.particleRadius)
    applyContact(p,{p.position.x,p.position.y,s.floorZ+s.particleRadius},{0,0,1},s.contactFriction);
   for(const auto& c:scene.colliders)sphereContact(p,c,s.particleRadius,s.contactFriction);
   for(const auto& box:scene.boxes)boxContact(p,box,s.particleRadius,s.contactFriction);
   for(std::size_t b=0;b<newBoxes.size();++b){
    if(iter==0)movingBoxContact(p,oldBoxes[b],newBoxes[b],s.particleRadius,s.contactFriction);
    else{
     // The swept pass already established obstacle-side contact and imparted
     // collider velocity. Reusing that historical Verlet position against a
     // static end box would incorrectly sweep back through the obstacle.
     // Subsequent constraint iterations only resolve end-pose penetration.
     Particle endPose=p;
     endPose.previous=endPose.position;
     if(boxContact(endPose,newBoxes[b],s.particleRadius,s.contactFriction))
      applyContact(p,endPose.position,normal(endPose.position-p.position),s.contactFriction);
    }
   }
  }
 }
}
// Anchor samples contain one world-space point per particle at every frame.
// Only particles explicitly marked pinned consume their anchor samples.
// This supports following animated scalp/helmet/cloth attachment transforms.
inline std::vector<std::vector<Vec3>> bakeAnchored(
 Scene scene,unsigned frames,const std::vector<std::vector<Vec3>>& anchorFrames,const BoxFrames& movingBoxes={}){
 validate(scene);
 Rig::check(frames<=1800&&static_cast<std::uint64_t>(frames+1)*scene.particles.size()<=200000,
    "Secondary motion bake would exceed sample budget");
 Rig::check(anchorFrames.empty()||anchorFrames.size()==static_cast<std::size_t>(frames+1),
    "Anchor frame count mismatch");
 for(const auto& frame:anchorFrames){
  Rig::check(frame.size()==scene.particles.size(),"Anchor particle count mismatch");
  for(std::size_t p=0;p<frame.size();++p)
   if(scene.particles[p].pinned)Rig::check(finite(frame[p]),"Nonfinite animated anchor");
 }
 Rig::check(movingBoxes.empty()||movingBoxes.size()==static_cast<std::size_t>(frames+1),"Moving collider frame count mismatch");
 const auto movingCount=movingBoxes.empty()?0:movingBoxes.front().size();
 Rig::check(movingCount<=64&&(movingCount==0||movingCount+scene.boxes.size()<=64),"Too many collision proxies");
 for(const auto& frame:movingBoxes){
  Rig::check(frame.size()==movingCount,"Moving collider identities changed");
  for(const auto box:frame)Rig::check(finite(box.minimum)&&finite(box.maximum)&&
   box.minimum.x<box.maximum.x&&box.minimum.y<box.maximum.y&&box.minimum.z<box.maximum.z,"Invalid moving collider bounds");
 }
 const auto surfaces=surfacePairs(scene);
 std::vector<std::vector<Vec3>> result;
 result.reserve(frames+1);
 const auto selfPairs=selfContactPairs(scene);
 Rig::check(static_cast<std::uint64_t>(frames)*scene.settings.stepsPerFrame*scene.settings.iterations*(selfPairs.size()+surfaces.segments.size()+surfaces.faces.size()+movingCount*scene.particles.size())<=24000000,
    "Secondary self-collision workload exceeds budget; reduce track count, frames or iterations");
 const double dt=1.0/(scene.settings.fps*scene.settings.stepsPerFrame);
 for(unsigned frame=0;frame<=frames;++frame){
  if(!anchorFrames.empty()){
   const auto& anchors=anchorFrames[frame];
   for(std::size_t p=0;p<scene.particles.size();++p)if(scene.particles[p].pinned){
    scene.particles[p].position=anchors[p];
    scene.particles[p].previous=anchors[p];
   }
  }
  std::vector<Vec3> positions;positions.reserve(scene.particles.size());
  for(const auto& p:scene.particles){
   Rig::check(finite(p.position)&&norm(p.position)<=1.6e7,"Secondary motion exceeded a safe scene extent");
   positions.push_back(p.position);
  }
  result.push_back(std::move(positions));
  if(frame==frames)break;
  for(unsigned i=0;i<scene.settings.stepsPerFrame;++i){
   // Move pinned points between author-sampled frames, avoiding a teleport
   // of the root only at the following frame. Sim runs at fixed substeps.
   if(!anchorFrames.empty()){
    double alpha=static_cast<double>(i+1)/scene.settings.stepsPerFrame;
    for(std::size_t p=0;p<scene.particles.size();++p)if(scene.particles[p].pinned){
     Vec3 target=anchorFrames[frame][p]*(1-alpha)+anchorFrames[frame+1][p]*alpha;
     scene.particles[p].position=target;
     scene.particles[p].previous=target;
    }
   }
   std::vector<Box> previous,current;
   if(!movingBoxes.empty()){
    const double a=double(i)/scene.settings.stepsPerFrame,b=double(i+1)/scene.settings.stepsPerFrame;
    for(std::size_t c=0;c<movingCount;++c){previous.push_back(interpolateBox(movingBoxes[frame][c],movingBoxes[frame+1][c],a));current.push_back(interpolateBox(movingBoxes[frame][c],movingBoxes[frame+1][c],b));}
   }
   tick(scene,dt,selfPairs,surfaces,previous,current);
  }
 }
 return result;
}
inline std::vector<std::vector<Vec3>> bake(Scene scene,unsigned frames){
 return bakeAnchored(std::move(scene),frames,{});
}

// Procedural topology helpers. They create editable simulation data, but they
// do not replace the editor's render-mesh and skinning/binding pipelines.
struct ClothGrid{
 Scene scene;
 unsigned columns=0, rows=0;
 std::vector<std::array<std::size_t,3>> triangles;
};
inline ClothGrid clothGrid(unsigned columns,unsigned rows,Vec3 origin,Vec3 right,Vec3 down){
 Rig::check(columns>=2&&rows>=2&&columns<=64&&rows<=64
  &&static_cast<std::uint64_t>(columns)*rows<=4096,"Cloth grid must be 2..64 by 2..64");
 Rig::check(finite(origin)&&finite(right)&&finite(down)&&norm(right)>1e-6&&norm(down)>1e-6
  &&norm(right)<1e6&&norm(down)<1e6,"Invalid cloth extent");
 ClothGrid output;
 output.columns=columns;output.rows=rows;
 const unsigned count=columns*rows;
 output.scene.particles.reserve(count);
 output.triangles.reserve(std::size_t(columns-1)*(rows-1)*2);
 auto id=[columns](unsigned x,unsigned y){return std::size_t(y)*columns+x;};
 for(unsigned y=0;y<rows;++y){
  for(unsigned x=0;x<columns;++x){
   Vec3 position=origin+right*(double(x)/(columns-1))+down*(double(y)/(rows-1));
   bool pinned=y==0;
   output.scene.particles.push_back({position,position,pinned?0.0:1.0,pinned});
  }
 }
 auto connect=[&](unsigned x,unsigned y,unsigned x2,unsigned y2,double stiffness,bool bend){
  std::size_t a=id(x,y),b=id(x2,y2);
  double distance=norm(output.scene.particles[a].position-output.scene.particles[b].position);
  Rig::check(distance>1e-8,"Degenerate cloth edge");
  if(bend)output.scene.bends.push_back({a,b,distance,stiffness});
  else output.scene.links.push_back({a,b,distance,stiffness});
 };
 for(unsigned y=0;y<rows;++y)for(unsigned x=0;x<columns;++x){
  if(x+1<columns)connect(x,y,x+1,y,1,false);
  if(y+1<rows)connect(x,y,x,y+1,1,false);
  if(x+1<columns&&y+1<rows){
   connect(x,y,x+1,y+1,.65,false);
   connect(x+1,y,x,y+1,.65,false);
   output.triangles.push_back({id(x,y),id(x+1,y),id(x,y+1)});
   output.triangles.push_back({id(x+1,y),id(x+1,y+1),id(x,y+1)});
  }
  if(x+2<columns)connect(x,y,x+2,y,.3,true);
  if(y+2<rows)connect(x,y,x,y+2,.3,true);
 }
 validate(output.scene);
 return output;
}
// Strand or segmented chain with an anchored root and optional bend links.
// Use many strands in parallel for hair, and fewer rigidly connected particles
// for a hanging chain. Per-segment meshes are left to the renderer.
inline Scene strand(Vec3 root,Vec3 step,unsigned segments,double bending=.25){
 Rig::check(segments>=1&&segments<=127&&finite(root)&&finite(step)
  &&norm(step)>1e-8&&std::isfinite(bending)&&bending>=0&&bending<=1,
  "Invalid hair or chain strand");
 Scene out;
 for(unsigned i=0;i<=segments;++i){
  Vec3 position=root+step*double(i);
  bool pinned=i==0;
  out.particles.push_back({position,position,pinned?0.0:1.0,pinned});
  if(i>0)out.links.push_back({i-1,i,norm(step),1});
  if(i>1)out.bends.push_back({i-2,i,norm(step)*2,bending});
 }
 validate(out);
 return out;
}
}
