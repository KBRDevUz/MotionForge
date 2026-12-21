#pragma once
// MotionForge experimental, renderer-independent skeletal editing core.
// This module is not an editor integration or a complete creature rig.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

namespace MotionForge::Rig
{
struct Vec3 { double x=0,y=0,z=0; };
inline Vec3 operator+(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec3 operator-(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec3 operator*(Vec3 a,double k){return {a.x*k,a.y*k,a.z*k};}
inline Vec3 operator/(Vec3 a,double k){return a*(1/k);}
inline double dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline double norm(Vec3 a){return std::hypot(a.x,a.y,a.z);}
inline bool finite(Vec3 a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
inline Vec3 normal(Vec3 a,Vec3 fallback={1,0,0}){double n=norm(a);return n>1e-12?a/n:fallback;}
inline void check(bool ok,const char* message){if(!ok)throw std::invalid_argument(message);}
struct Quat {double w=1,x=0,y=0,z=0;};
inline bool finite(Quat q){return std::isfinite(q.w)&&std::isfinite(q.x)&&std::isfinite(q.y)&&std::isfinite(q.z);}
inline Quat normalized(Quat q){
 check(finite(q),"Nonfinite rotation");
 const double scale=std::max({std::abs(q.w),std::abs(q.x),std::abs(q.y),std::abs(q.z)});
 check(scale>0,"Zero rotation");
 q={q.w/scale,q.x/scale,q.y/scale,q.z/scale};
 double n=std::sqrt(q.w*q.w+q.x*q.x+q.y*q.y+q.z*q.z);
 return {q.w/n,q.x/n,q.y/n,q.z/n};
}
inline Quat mul(Quat a,Quat b){return {
 a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z,
 a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,
 a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,
 a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w};}
inline Vec3 rotate(Quat q,Vec3 v){
 q=normalized(q);Vec3 u{q.x,q.y,q.z};
 Vec3 cross{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
 Vec3 cross2{u.y*cross.z-u.z*cross.y,u.z*cross.x-u.x*cross.z,u.x*cross.y-u.y*cross.x};
 return v+cross*(2*q.w)+cross2*2;
}
// Column-major, right-handed, unit rotation basis. Reject scale/shear rather
// than silently baking an incorrect local rotation for a rigid chain.
using Basis=std::array<Vec3,3>;
inline Basis rotationBasis(Quat q){
 return {rotate(q,{1,0,0}),rotate(q,{0,1,0}),rotate(q,{0,0,1})};
}
inline Quat basisRotation(const Basis& b){
 for(const auto v:b)check(finite(v)&&std::abs(norm(v)-1)<1e-5,"IK basis must have unit scale");
 check(std::abs(dot(b[0],b[1]))<1e-5&&std::abs(dot(b[0],b[2]))<1e-5&&
  std::abs(dot(b[1],b[2]))<1e-5&&dot(cross(b[0],b[1]),b[2])>.99999,"IK basis must be a proper rotation");
 const double m00=b[0].x,m01=b[1].x,m02=b[2].x,m10=b[0].y,m11=b[1].y,m12=b[2].y,m20=b[0].z,m21=b[1].z,m22=b[2].z;
 const double trace=m00+m11+m22;
 Quat q;
 if(trace>0){const double d=2*std::sqrt(trace+1);q={d*.25,(m21-m12)/d,(m02-m20)/d,(m10-m01)/d};}
 else if(m00>m11&&m00>m22){const double d=2*std::sqrt(1+m00-m11-m22);q={(m21-m12)/d,d*.25,(m01+m10)/d,(m02+m20)/d};}
 else if(m11>m22){const double d=2*std::sqrt(1+m11-m00-m22);q={(m02-m20)/d,(m01+m10)/d,d*.25,(m12+m21)/d};}
 else{const double d=2*std::sqrt(1+m22-m00-m11);q={(m10-m01)/d,(m02+m20)/d,(m12+m21)/d,d*.25};}
 return normalized(q);
}
struct Bone {
 std::string id;
 int parent=-1;
 Vec3 translation;
 Quat rotation;
};
struct Pose {std::vector<Vec3> positions;std::vector<Quat> rotations;};
inline Pose forward(const std::vector<Bone>& bones){
 check(!bones.empty()&&bones.size()<=4096,"Rig bone count must be 1..4096");
 Pose result;result.positions.resize(bones.size());result.rotations.resize(bones.size());
 std::unordered_set<std::string> ids;
 for(std::size_t i=0;i<bones.size();++i){
  const Bone& b=bones[i];
  check(!b.id.empty()&&ids.insert(b.id).second,"Bone names must be unique and nonempty");
  check(b.parent>=-1&&b.parent<static_cast<int>(i),"Bones must be in parent-first order");
  check(finite(b.translation)&&norm(b.translation)<=1e8,"Invalid bone translation");
  Quat rotation=normalized(b.rotation);
  if(b.parent==-1){result.positions[i]=b.translation;result.rotations[i]=rotation;}
  else{
   std::size_t p=static_cast<std::size_t>(b.parent);
   result.positions[i]=result.positions[p]+rotate(result.rotations[p],b.translation);
   result.rotations[i]=normalized(mul(result.rotations[p],rotation));
  }
 }
 return result;
}
// A positional FABRIK solver for a single consecutive chain. Root stays fixed.
// This produces world-space joint targets, not native bone rotations.
inline std::vector<Vec3> inversePositions(std::vector<Vec3> joints,Vec3 target,
 int iterations=32,double tolerance=1e-4){
 check(joints.size()>=2&&joints.size()<=128,"IK chain requires 2..128 joints");
 check(finite(target)&&norm(target)<=1e8,"IK target is invalid");
 check(iterations>=1&&iterations<=256&&std::isfinite(tolerance)&&tolerance>0,"Invalid IK solver settings");
 std::vector<double> lengths;double reach=0;
 for(std::size_t i=1;i<joints.size();++i){
  check(finite(joints[i-1])&&finite(joints[i]),"Nonfinite IK joint");
  double d=norm(joints[i]-joints[i-1]);
  check(d>1e-8&&d<1e8,"Degenerate IK segment");
  lengths.push_back(d);reach+=d;
 }
 Vec3 root=joints.front();
 if(joints.size()==3){
  // A straight two-link chain stalls in FABRIK for an aligned interior target.
  // Solve the triangle directly, including the inner unreachable radius.
  const double a=lengths[0],b=lengths[1],distance=norm(target-root);
  const Vec3 axis=normal(target-root,normal(joints[1]-root));
  const double d=std::clamp(distance,std::abs(a-b),a+b);
  if(d<=1e-12){joints[1]=root+normal(joints[1]-root)*a;joints[2]=root;return joints;}
  const double along=std::clamp((a*a-b*b+d*d)/(2*d),-a,a);
  const double height=std::sqrt(std::max(0.0,(a-along)*(a+along)));
  Vec3 bend=joints[1]-root-axis*dot(joints[1]-root,axis);
  if(norm(bend)<1e-8){
   const Vec3 seed=std::abs(axis.x)<.8?Vec3{1,0,0}:Vec3{0,1,0};
   bend=seed-axis*dot(seed,axis);
  }
  joints[1]=root+axis*along+normal(bend)*height;
  joints[2]=root+axis*d;
  return joints;
 }
 const double distance=norm(target-root);
 const Vec3 axis=normal(target-root,normal(joints[1]-root));
 if(distance>=reach){
  for(std::size_t i=1;i<joints.size();++i)joints[i]=joints[i-1]+axis*lengths[i-1];
  return joints;
 }
 // The inner reach constraint applies to arbitrary segment lengths as well.
 const auto longest=std::max_element(lengths.begin(),lengths.end());
 const double minimum=std::max(0.,2*(*longest)-reach);
 if(minimum>0&&distance<=minimum){
  for(std::size_t i=1;i<joints.size();++i)
   joints[i]=joints[i-1]+axis*(lengths[i-1]*(i-1==static_cast<std::size_t>(longest-lengths.begin())?1.:-1.));
  return joints;
 }
 // A straight chain and an interior collinear target otherwise lock FABRIK
 // in a one-dimensional alternating solution. Seed a reproducible bend.
 double offAxis=0;
 for(std::size_t i=1;i+1<joints.size();++i){
  const auto delta=joints[i]-root;
  offAxis=std::max(offAxis,norm(delta-axis*dot(delta,axis)));
 }
 if(offAxis<1e-7*std::max(1.,reach)){
  const Vec3 seed=std::abs(axis.x)<.8?Vec3{1,0,0}:Vec3{0,1,0};
  const Vec3 bend=normal(seed-axis*dot(seed,axis));
  const double height=std::min(reach*.3,std::sqrt(std::max(0.,reach*reach-distance*distance))*.35);
  for(std::size_t i=1;i+1<joints.size();++i){
   const double t=double(i)/double(joints.size()-1);
   joints[i]=joints[i]+bend*(height*std::sin(3.14159265358979323846*t));
  }
 }
 for(int step=0;step<iterations;++step){
  joints.back()=target;
  for(std::size_t i=joints.size()-1;i>0;--i){
   Vec3 direction=normal(joints[i-1]-joints[i],normal(root-target));
   joints[i-1]=joints[i]+direction*lengths[i-1];
  }
  joints[0]=root;
  for(std::size_t i=1;i<joints.size();++i){
   Vec3 direction=normal(joints[i]-joints[i-1]);
   joints[i]=joints[i-1]+direction*lengths[i-1];
  }
  if(norm(joints.back()-target)<=tolerance)break;
 }
 return joints;
}
struct Influence {std::size_t bone=0;double weight=0;};
// Paint a single bone with a falloff while re-normalizing other weights.
// Store four influences max per vertex, for compatibility with the existing
// imported skin format. Empty weights are rejected at the editor boundary.
inline void paint(std::vector<Influence>& influences,std::size_t bone,double amount){
 check(std::isfinite(amount)&&amount>=0&&amount<=1,"Paint intensity must be within 0..1");
 std::vector<Influence> work;
 std::unordered_set<std::size_t> seen;
 double sum=0;
 for(auto v:influences){
  check(std::isfinite(v.weight)&&v.weight>=0,"Invalid skin weight");
  check(seen.insert(v.bone).second,"Duplicate skin influence");
  if(v.weight>0){work.push_back(v);sum+=v.weight;}
 }
 check(std::isfinite(sum),"Invalid skin weight total");
 if(sum>0)for(auto& v:work)v.weight/=sum;
 if(amount==0){influences=work;return;}
 for(auto& v:work)v.weight*=1-amount;
 bool found=false;
 for(auto& v:work)if(v.bone==bone){v.weight+=amount;found=true;break;}
 if(!found)work.push_back({bone,amount});
 // A full-strength stroke leaves exactly the selected bone, not three zeros.
 work.erase(std::remove_if(work.begin(),work.end(),[](auto v){return v.weight<=0;}),work.end());
 std::stable_sort(work.begin(),work.end(),[](auto a,auto b){return a.weight>b.weight;});
 if(work.size()>4)work.resize(4);
 sum=0;for(auto v:work)sum+=v.weight;
 check(sum>0,"No remaining skin weights");
 for(auto& v:work)v.weight/=sum;
 influences=std::move(work);
}
inline double brush(Vec3 vertex,Vec3 center,double radius,double strength){
 check(finite(vertex)&&finite(center)&&std::isfinite(radius)&&radius>0
  &&std::isfinite(strength)&&strength>=0&&strength<=1,"Invalid weight brush");
 double t=std::clamp(1.0-norm(vertex-center)/radius,0.0,1.0);
 return strength*t*t*(3-2*t);
}
// The matrices are column-major skin matrices: currentWorld * inverseBind.
// Imported rigs must supply their own bind transforms. Only position skinning
// is provided; normals and tangents need inverse-transpose handling separately.
using Matrix=std::array<double,16>;
inline Vec3 skin(Vec3 point,const std::vector<Influence>& weights,const std::vector<Matrix>& matrices){
 check(finite(point)&&!weights.empty()&&weights.size()<=4,"Invalid skin point/influence count");
 double sum=0;Vec3 result{};
 std::unordered_set<std::size_t> seen;
 for(const auto& v:weights){
  check(v.bone<matrices.size()&&seen.insert(v.bone).second&&std::isfinite(v.weight)&&v.weight>=0,"Invalid skin influence");
  const Matrix& m=matrices[v.bone];
  for(double x:m)check(std::isfinite(x),"Nonfinite skin matrix");
  double x=m[0]*point.x+m[4]*point.y+m[8]*point.z+m[12];
  double y=m[1]*point.x+m[5]*point.y+m[9]*point.z+m[13];
  double z=m[2]*point.x+m[6]*point.y+m[10]*point.z+m[14];
  double w=m[3]*point.x+m[7]*point.y+m[11]*point.z+m[15];
  check(std::abs(w)>1e-12,"Singular homogeneous skin transform");
  result=result+Vec3{x/w,y/w,z/w}*v.weight;sum+=v.weight;
 }
 check(sum>1e-12,"Zero skin weights");
 return result/sum;
}

// These operators use normalized quaternions to keep the bone hierarchy stable.
inline Quat conjugate(Quat q){q=normalized(q);return {q.w,-q.x,-q.y,-q.z};}
inline Quat fromTo(Vec3 start,Vec3 end){
 Vec3 a=normal(start),b=normal(end);
 double similarity=std::clamp(dot(a,b),-1.0,1.0);
 if(similarity>1-1e-10)return {};
 if(similarity<-1+1e-10){
  Vec3 seed=std::abs(a.x)<.8?Vec3{1,0,0}:Vec3{0,1,0};
  Vec3 axis={a.y*seed.z-a.z*seed.y,a.z*seed.x-a.x*seed.z,a.x*seed.y-a.y*seed.x};
  axis=normal(axis);
  return {0,axis.x,axis.y,axis.z};
 }
 Vec3 axis={a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
 return normalized({1+similarity,axis.x,axis.y,axis.z});
}
inline Quat slerp(Quat qa,Quat qb,double t){
 check(std::isfinite(t)&&t>=0&&t<=1,"IK/FK blend must be in 0..1");
 qa=normalized(qa);qb=normalized(qb);
 double cosAngle=qa.w*qb.w+qa.x*qb.x+qa.y*qb.y+qa.z*qb.z;
 if(cosAngle<0){qb={-qb.w,-qb.x,-qb.y,-qb.z};cosAngle=-cosAngle;}
 if(cosAngle>.9995)return normalized({qa.w*(1-t)+qb.w*t,qa.x*(1-t)+qb.x*t,
     qa.y*(1-t)+qb.y*t,qa.z*(1-t)+qb.z*t});
 double theta=std::acos(std::clamp(cosAngle,-1.0,1.0));
 double denom=std::sin(theta);
 double a=std::sin((1-t)*theta)/denom,b=std::sin(t*theta)/denom;
 return normalized({qa.w*a+qb.w*b,qa.x*a+qb.x*b,qa.y*a+qb.y*b,qa.z*a+qb.z*b});
}
// Quaternion geodesic limit relative to the authored FK orientation.
inline double rotationDistance(Quat a,Quat b){
 a=normalized(a);b=normalized(b);
 return 2*std::acos(std::clamp(std::abs(a.w*b.w+a.x*b.x+a.y*b.y+a.z*b.z),0.,1.));
}
inline Quat limitRotation(Quat authored,Quat solved,double degrees){
 check(std::isfinite(degrees)&&degrees>=0&&degrees<=180,"Invalid IK joint angular limit");
 if(degrees==180)return normalized(solved);
 if(degrees==0)return normalized(authored);
 const double distance=rotationDistance(authored,solved),cap=degrees*3.14159265358979323846/180.;
 return distance<=cap||distance<1e-9?normalized(solved):slerp(authored,solved,cap/distance);
}
// Reconstruct bone-local orientations from a positional IK solution.
// Arbitrary chains are supported; each index must be the direct child of
// the preceding index. Blend leaves the original FK pose unchanged at zero.
// Pole alignment preserves the solved lengths and endpoint for any chain.
inline std::vector<Bone> inverseRig(const std::vector<Bone>& initial,
 const std::vector<std::size_t>& chain,Vec3 target,double blend=1,
 Vec3 pole={0,0,1},bool usePole=false,int iterations=32,const std::vector<double>& limits={}){
 check(chain.size()>=2&&chain.size()<=128,"IK/FK chain must contain 2..128 bones");
 check(std::isfinite(blend)&&blend>=0&&blend<=1,"IK/FK blend must be in 0..1");
 check(finite(target)&&(!usePole||finite(pole)),"IK/FK target or pole is nonfinite");
 check(limits.empty()||limits.size()==chain.size(),"IK angular limit count mismatch");
 bool limited=false;
 for(double cap:limits){check(std::isfinite(cap)&&cap>=0&&cap<=180,"Invalid IK angular limit");limited=limited||cap<180;}
 auto pose=forward(initial);
 std::unordered_set<std::size_t> visited;
 std::vector<Vec3> joints;
 for(std::size_t i=0;i<chain.size();++i){
  auto boneIndex=chain[i];
  check(boneIndex<initial.size()&&visited.insert(boneIndex).second,"Invalid IK/FK bone index");
  if(i)check(initial[boneIndex].parent==static_cast<int>(chain[i-1]),
    "IK/FK chain must follow direct parent-child links");
  joints.push_back(pose.positions[boneIndex]);
 }
 std::vector<Vec3> solved=inversePositions(joints,target,iterations);
 // Rotate interior joints about the axis through their two neighbors.
 // This preserves both segment lengths and the solved endpoint, for arbitrary
 // multi-joint chains as well as the original three-joint limb.
 if(usePole)for(std::size_t i=1;i+1<solved.size();++i){
  const auto origin=solved[i-1],end=solved[i+1];
  const auto axisVector=end-origin;
  if(norm(axisVector)<1e-8)continue;
  const auto axis=normal(axisVector);
  const auto center=origin+axis*dot(solved[i]-origin,axis);
  const auto radius=norm(solved[i]-center);
  const auto poleDirection=pole-center-axis*dot(pole-center,axis);
  if(radius>1e-8&&norm(poleDirection)>1e-8)solved[i]=center+normal(poleDirection)*radius;
 }
 if(blend==0)return initial;
 auto output=initial;
 // Propagate the solved world orientation along the direct chain, rather
 // than recomputing every skeleton bone for every joint. This makes live
 // reconstruction linear in chain length after the initial FK pass.
 const auto parent=initial[chain.front()].parent;
 Quat parentRot=parent>=0?pose.rotations[static_cast<std::size_t>(parent)]:Quat{};
 for(std::size_t i=0;i+1<chain.size();++i){
  const auto idx=chain[i],next=chain[i+1];
  const auto currentWorld=normalized(mul(parentRot,normalized(initial[idx].rotation)));
  const auto currentDir=rotate(currentWorld,initial[next].translation);
  const auto desiredDir=solved[i+1]-solved[i];
  if(norm(currentDir)<1e-10||norm(desiredDir)<1e-10){parentRot=currentWorld;continue;}
  const auto correction=fromTo(currentDir,desiredDir);
  const auto worldDesired=normalized(mul(correction,currentWorld));
  output[idx].rotation=normalized(mul(conjugate(parentRot),worldDesired));
  if(limited)output[idx].rotation=limitRotation(initial[idx].rotation,output[idx].rotation,limits[i]);
  parentRot=normalized(mul(parentRot,output[idx].rotation));
 }
 // Refine a constrained candidate in the actual reachable space. The
 // authored FK quaternion is the center of each permitted rotation cone.
 // Use chain-only FK; branch siblings remain untouched. If the target is
 // unreachable, keep the best valid candidate, never violate its limits.
 if(limited){
  const auto root=chain.front();
  const Quat rootParent=parent>=0?pose.rotations[static_cast<std::size_t>(parent)]:Quat{};
  Pose cp;cp.positions.resize(chain.size());cp.rotations.resize(chain.size());
  auto update=[&](std::size_t start){
   for(std::size_t i=start;i<chain.size();i++){
    auto idx=chain[i];const Quat pr=i?cp.rotations[i-1]:rootParent;
    cp.positions[i]=i?cp.positions[i-1]+rotate(pr,initial[idx].translation):pose.positions[root];
    cp.rotations[i]=normalized(mul(pr,output[idx].rotation));
   }
  };
  update(0);double bestError=norm(cp.positions.back()-target);
  auto best=output;
  const double initialError=norm(joints.back()-target);
  if(initialError<bestError){best=initial;bestError=initialError;}
  for(int pass=0;pass<std::min(iterations,16)&&bestError>1e-4;++pass){
   const double previous=bestError;
   for(std::size_t i=chain.size()-1;i-->0;){
    if(limits[i]<=0)continue;
    const auto delta=cp.positions.back()-cp.positions[i],goal=target-cp.positions[i];
    if(norm(delta)<1e-9||norm(goal)<1e-9)continue;
    const Quat pr=i?cp.rotations[i-1]:rootParent;
    auto desired=normalized(mul(conjugate(pr),mul(fromTo(delta,goal),cp.rotations[i])));
    output[chain[i]].rotation=limitRotation(initial[chain[i]].rotation,desired,limits[i]);
    update(i);
   }
   const auto error=norm(cp.positions.back()-target);
   if(error<bestError){bestError=error;best=output;}
   if(previous-bestError<1e-7)break;
  }
  output=std::move(best);
 }
 // Solve every joint at full IK first. Applying blend inside the solve makes
 // each child depend on a partially blended parent and produces a different
 // pose from interpolation of the actual FK and IK solutions.
 for(std::size_t i=0;i+1<chain.size();++i){
  const auto idx=chain[i];
  output[idx].rotation=slerp(initial[idx].rotation,output[idx].rotation,blend);
 }
 return output;
}
inline double pointSegmentDistance(Vec3 point,Vec3 first,Vec3 second){
 Vec3 segment=second-first;
 double n=dot(segment,segment);
 double t=n>1e-12?std::clamp(dot(point-first,segment)/n,0.0,1.0):0;
 return norm(point-(first+segment*t));
}
// Topology-agnostic automatic weights for *arbitrary* valid skeleton layouts.
// A heuristic starting point only: artists still need to paint and refine it.
inline std::vector<Influence> automaticWeights(Vec3 vertex,const std::vector<Bone>& bones){
 check(finite(vertex),"Nonfinite mesh position");
 auto pose=forward(bones);
 std::vector<Influence> weight;
 weight.reserve(bones.size());
 for(std::size_t i=0;i<bones.size();++i){
  Vec3 start=bones[i].parent<0?pose.positions[i]
    :pose.positions[static_cast<std::size_t>(bones[i].parent)];
  double distance=pointSegmentDistance(vertex,start,pose.positions[i]);
  double influence=1.0/(.0001+distance*distance);
  weight.push_back({i,influence});
 }
 std::stable_sort(weight.begin(),weight.end(),[](auto a,auto b){return a.weight>b.weight;});
 if(weight.size()>4)weight.resize(4);
 double total=0;for(const auto& v:weight)total+=v.weight;
 check(total>0&&std::isfinite(total),"Invalid automatic skin weights");
 for(auto& v:weight)v.weight/=total;
 return weight;
}
// Reduce a bone's influence and redistribute the remainder. Last influence
// must not be erased: this prevents accidentally creating a zero-weight vertex.
inline void erase(std::vector<Influence>& weights,std::size_t bone,double strength){
 check(std::isfinite(strength)&&strength>=0&&strength<=1,"Invalid erase strength");
 if(strength==0)return;
 auto next=weights;
 double total=0;
 bool found=false;
 for(auto& item:next){
  check(std::isfinite(item.weight)&&item.weight>=0,"Invalid skin weights");
  if(item.bone==bone){item.weight*=1-strength;found=true;}
  total+=item.weight;
 }
 if(!found)return;
 check(total>1e-12,"Cannot erase the last skin influence");
 for(auto& item:next)item.weight/=total;
 next.erase(std::remove_if(next.begin(),next.end(),[](auto v){return v.weight<1e-10;}),next.end());
 // Removing negligible influences must not leave the remaining weights unnormalized.
 total=0;for(const auto& item:next)total+=item.weight;
 check(total>0&&std::isfinite(total),"Invalid remaining skin weights");
 for(auto& item:next)item.weight/=total;
 weights=std::move(next);
}
}

