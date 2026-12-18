#include "../../CppProject/Rig/RigCore.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
using namespace MotionForge::Rig;
int main(){
 const auto start=std::chrono::steady_clock::now();
 std::vector<Bone> base{{"root",-1,{0,0,0},{}},{"knee",0,{1,0,0},{}},{"tip",1,{1,0,0},{}}};
 for(int i=0;i<1000;++i){auto b=base;b[0].id="root"+std::to_string(i);auto p=forward(b);assert(norm(p.positions.back()-Vec3{2,0,0})<1e-8);}
 for(int i=0;i<10000;++i){auto b=base;double a=i*.017;b[0].rotation={std::cos(a/2),0,0,std::sin(a/2)};auto p=forward(b);assert(norm(p.positions.back()-Vec3{2*std::cos(a),2*std::sin(a),0})<1e-7);}
 for(int i=0;i<1000;++i){const double a=i*.047;const Vec3 target{1.25*std::cos(a),1.25*std::sin(a),.2};const auto fk=forward(inverseRig(base,{0,1,2},target,0));assert(norm(fk.positions.back()-Vec3{2,0,0})<1e-8);const auto ik=forward(inverseRig(base,{0,1,2},target,1));assert(norm(ik.positions.back()-target)<1e-4);}
 for(int count:{100,1000,4096}){std::vector<Bone> chain;chain.reserve(count);for(int i=0;i<count;++i)chain.push_back({"b"+std::to_string(i),i-1,{1,0,0},{}});const auto pose=forward(chain);assert(pose.positions.size()==size_t(count)&&std::abs(pose.positions.back().x-count)<1e-6);}
 bool rejected=false;try{std::vector<Bone> excessive(5000);forward(excessive);}catch(const std::invalid_argument&){rejected=true;}assert(rejected);
 const auto us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count();
 std::cout<<"1,000 rig constructions, 10,000 FK transforms, 1,000 FK->IK switch pairs, 100/1,000/4,096 bone chains, 5,000-bone rejection PASS; elapsed "<<us<<" us\n";
}
