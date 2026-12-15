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
inline double norm(Vec3 a){return std::sqrt(dot(a,a));}
inline bool finite(Vec3 a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
inline Vec3 normal(Vec3 a,Vec3 fallback={1,0,0}){double n=norm(a);return n>1e-12?a/n:fallback;}
inline void check(bool ok,const char* message){if(!ok)throw std::invalid_argument(message);}
struct Quat {double w=1,x=0,y=0,z=0;};
inline bool finite(Quat q){return std::isfinite(q.w)&&std::isfinite(q.x)&&std::isfinite(q.y)&&std::isfinite(q.z);}
inline Quat normalized(Quat q){
 check(finite(q),"Nonfinite rotation");
 double n=std::sqrt(q.w*q.w+q.x*q.x+q.y*q.y+q.z*q.z);
 check(n>1e-12,"Zero rotation");return {q.w/n,q.x/n,q.y/n,q.z/n};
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
 if(norm(target-root)>=reach){
  Vec3 direction=normal(target-root);
  for(std::size_t i=1;i<joints.size();++i)joints[i]=joints[i-1]+direction*lengths[i-1];
  return joints;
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
 if(sum>0)for(auto& v:work)v.weight/=sum;
 if(amount==0){influences=work;return;}
 for(auto& v:work)v.weight*=1-amount;
 bool found=false;
 for(auto& v:work)if(v.bone==bone){v.weight+=amount;found=true;break;}
 if(!found)work.push_back({bone,amount});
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
}
