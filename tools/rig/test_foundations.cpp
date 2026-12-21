#include "../../CppProject/Rig/RigCore.hpp"
#include "../../CppProject/SecondaryMotion/SecondaryMotion.hpp"
#include "../../CppProject/ShaderSystem/ShaderMaterial.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

static bool near(double a,double b,double tol=1e-5){return std::abs(a-b)<tol;}
template<class F> static void rejects(F fn){bool threw=false;try{fn();}catch(const std::invalid_argument&){threw=true;}assert(threw);}
int main(){
 using namespace MotionForge;
 {
  std::vector<Rig::Bone> rig{
    {"root",-1,{1,0,0},{}},
    {"spine",0,{0,2,0},{}},
    {"head",1,{0,1,0},{}}
  };
  auto pose=Rig::forward(rig);
  assert(pose.positions.size()==3&&near(pose.positions[2].x,1)&&near(pose.positions[2].y,3));
  rejects([&]{rig[1].parent=2;Rig::forward(rig);});
 }
 {
  std::vector<Rig::Vec3> joints{{0,0,0},{1,0,0},{2,0,0}};
  auto reached=Rig::inversePositions(joints,{1,1,0});
  assert(near(Rig::norm(reached[2]-Rig::Vec3{1,1,0}),0,0.002));
  assert(near(Rig::norm(reached[0]-Rig::Vec3{0,0,0}),0));
  assert(near(Rig::norm(reached[1]-reached[0]),1));
  assert(near(Rig::norm(reached[2]-reached[1]),1));
  auto straight=Rig::inversePositions(joints,{1.2,0,0});
  assert(near(Rig::norm(straight[2]-Rig::Vec3{1.2,0,0}),0));
  assert(near(Rig::norm(straight[1]-straight[0]),1)&&near(Rig::norm(straight[2]-straight[1]),1));
  auto folded=Rig::inversePositions(joints,{0,0,0});assert(near(Rig::norm(folded[2]),0));
  auto inner=Rig::inversePositions({{0,0,0},{3,0,0},{4,0,0}},{.1,0,0});
  assert(near(Rig::norm(inner[2]),2)&&near(Rig::norm(inner[2]-inner[1]),1));
  auto huge=Rig::normalized({1e300,1e300,0,0});assert(near(huge.w,std::sqrt(.5))&&near(huge.x,std::sqrt(.5)));
  for(int i=0;i<10000;++i){
    const double a=i*.031;const Rig::Vec3 target{1.25*std::cos(a),1.25*std::sin(a),.2*std::sin(2*a)};
    const auto solved=Rig::inversePositions(joints,target);
    assert(Rig::norm(solved[2]-target)<1e-6);
    assert(near(Rig::norm(solved[1]-solved[0]),1)&&near(Rig::norm(solved[2]-solved[1]),1));
  }
  auto far=Rig::inversePositions(joints,{100,0,0});
  assert(near(far[2].x,2));
  std::vector<Rig::Bone> limb{
    {"hip",-1,{0,0,0},{}},
    {"knee",0,{1,0,0},{}},
    {"foot",1,{1,0,0},{}}
  };
  const auto baseline=Rig::forward(limb);
  auto fk=Rig::inverseRig(limb,{0,1,2},{1,1,0},0);
  const auto unchanged=Rig::forward(fk);
  assert(near(Rig::norm(unchanged.positions.back()-baseline.positions.back()),0));
  auto pose=Rig::inverseRig(limb,{0,1,2},{1,1,0},1);
  auto solved=Rig::forward(pose);
  assert(Rig::norm(solved.positions.back()-Rig::Vec3{1,1,0})<.005);
  auto polePose=Rig::inverseRig(limb,{0,1,2},{1,1,0},1,{0,0,5},true);
  auto bent=Rig::forward(polePose);
  assert(bent.positions[1].z>0.1);
  assert(Rig::norm(bent.positions.back()-Rig::Vec3{1,1,0})<.005);
  auto blended=Rig::inverseRig(limb,{0,1,2},{1,1,0},.5);
  assert(Rig::forward(blended).positions.back().y>0);
  for(std::size_t i=0;i<2;++i){
   auto expected=Rig::slerp(limb[i].rotation,pose[i].rotation,.5);
   auto actual=blended[i].rotation;
   double similarity=std::abs(expected.w*actual.w+expected.x*actual.x+expected.y*actual.y+expected.z*actual.z);
   assert(near(similarity,1));
  }
  // Three to 32-joint straight chains used to stall on aligned targets.
  for(int count:{4,5,8,16,32}){
   std::vector<Rig::Bone> chain;std::vector<std::size_t> ids;
   for(int i=0;i<count;++i){chain.push_back({std::to_string(i),i-1,{i?1.:0.,0,0},{}});ids.push_back(i);}
   const double radius=(count-1)*.55;
   const auto solvedChain=Rig::inverseRig(chain,ids,{radius,0,0},1,{0,1,3},true,128);
   const auto evaluated=Rig::forward(solvedChain);
   assert(Rig::norm(evaluated.positions.back()-Rig::Vec3{radius,0,0})<.02);
   for(int i=1;i<count;++i)assert(near(Rig::norm(evaluated.positions[i]-evaluated.positions[i-1]),1));
   const auto partial=Rig::inverseRig(chain,ids,{radius,0,0},0,{0,1,3},true,128);
   assert(near(Rig::forward(partial).positions.back().x,count-1));
  }
  // Evaluate a moving target and animated FK/IK weight repeatedly without
  // modifying authored rotations. A non-chain sibling remains unchanged.
  std::vector<Rig::Bone> live={{"host",-1,{3,4,1},Rig::normalized({.95,0,0,.31})},
    {"upper",0,{0,0,0},{}},{"mid",1,{2,0,0},{}},{"tip",2,{2,0,0},{}},{"other",0,{0,1,0},{}}};
  const auto liveFk=Rig::forward(live);
  for(int frame=0;frame<240;frame++){
   const double phase=frame*.031;
   const Rig::Vec3 target=liveFk.positions[1]+Rig::Vec3{2.4*std::cos(phase),2.4*std::sin(phase),.6};
   auto solved=Rig::inverseRig(live,{1,2,3},target,1,liveFk.positions[1]+Rig::Vec3{0,0,5},true,64);
   auto world=Rig::forward(solved);
   assert(Rig::norm(world.positions[3]-target)<.001);
   assert(Rig::norm(world.positions[4]-liveFk.positions[4])<1e-10);
   auto original=Rig::forward(Rig::inverseRig(live,{1,2,3},target,0));
   assert(Rig::norm(original.positions[3]-liveFk.positions[3])<1e-10);
  }
  // Per-joint rotation cone limits retain FK reference and bound the
  // impossible target rather than producing invalid local rotations.
  {
   std::vector<Rig::Bone> limb={{"root",-1,{0,0,0},{}},{"middle",0,{2,0,0},{}},{"tip",1,{2,0,0},{}}};
   auto locked=Rig::inverseRig(limb,{0,1,2},{0,4,0},1,{},false,64,{0,0,180});
   assert(Rig::norm(Rig::forward(locked).positions.back()-Rig::Vec3{4,0,0})<1e-9);
   auto limited=Rig::inverseRig(limb,{0,1,2},{0,4,0},1,{},false,64,{20,45,180});
   auto pose=Rig::forward(limited);
   assert(Rig::rotationDistance(limb[0].rotation,limited[0].rotation)<=20*3.14159265358979323846/180.+1e-8);
   assert(Rig::rotationDistance(limb[1].rotation,limited[1].rotation)<=45*3.14159265358979323846/180.+1e-8);
   assert(Rig::norm(pose.positions.back()-Rig::Vec3{0,4,0})<Rig::norm(Rig::Vec3{4,-4,0}));
   assert(std::abs(Rig::norm(pose.positions[1]-pose.positions[0])-2)<1e-9);
   assert(std::abs(Rig::norm(pose.positions[2]-pose.positions[1])-2)<1e-9);
  }
  const auto unequal=Rig::inversePositions({{0,0,0},{5,0,0},{6,0,0},{7,0,0}},{.1,0,0},128);
  assert(near(Rig::norm(unequal.back()),3));
  for(int angle=0;angle<720;++angle){
   const double a=angle*.031;
   const auto q=Rig::normalized({std::cos(a),std::sin(a)*.5,std::sin(a)*.5,std::sin(a)*std::sqrt(.5)});
   const auto basis=Rig::rotationBasis(q);
   const auto actual=Rig::basisRotation(basis);
   assert(near(std::abs(actual.w*q.w+actual.x*q.x+actual.y*q.y+actual.z*q.z),1));
  }
  rejects([&]{Rig::basisRotation({Rig::Vec3{2,0,0},Rig::Vec3{0,1,0},Rig::Vec3{0,0,1}});});
  rejects([&]{Rig::basisRotation({Rig::Vec3{-1,0,0},Rig::Vec3{0,1,0},Rig::Vec3{0,0,1}});});
  rejects([&]{Rig::inverseRig(limb,{0,2},{1,1,0});});
  rejects([&]{Rig::inversePositions({{0,0,0},{0,0,0}},{2,0,0});});
 }
 {
  std::vector<Rig::Influence> weights{{0,1}};
  Rig::paint(weights,1,.25);
  assert(weights.size()==2&&near(weights[0].weight,.75)&&near(weights[1].weight,.25));
  Rig::paint(weights,2,.8);
  double sum=0;for(auto w:weights)sum+=w.weight;
  assert(near(sum,1));
  std::vector<Rig::Influence> full{{0,.4},{1,.3},{2,.2},{3,.1}};
  Rig::paint(full,4,1);
  assert(full.size()==1&&full[0].bone==4&&near(full[0].weight,1));
  std::vector<Rig::Influence> tiny{{0,.8},{1,.2},{2,1e-12}};
  Rig::erase(tiny,1,.1);
  sum=0;for(auto w:tiny)sum+=w.weight;
  assert(tiny.size()==2&&near(sum,1,1e-14));
  assert(near(Rig::brush({5,0,0},{0,0,0},10,1),.5));
  Rig::Matrix id{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
  Rig::Matrix shifted=id;shifted[12]=10;
  const auto result=Rig::skin({1,0,0},{{0,.25},{1,.75}},{id,shifted});
  assert(near(result.x,8.5));
  rejects([&]{Rig::skin({1,0,0},{{2,1}},{id,shifted});});
  rejects([&]{Rig::paint(weights,0,-.5);});
  std::vector<Rig::Bone> generic{
    {"mob_root",-1,{0,0,0},{}},
    {"front_left",0,{1,1,-1},{}},
    {"front_right",0,{1,-1,-1},{}},
    {"rear_left",0,{-1,1,-1},{}},
    {"rear_right",0,{-1,-1,-1},{}},
    {"wing",0,{0,0,2},{}}
  };
  auto autoWeight=Rig::automaticWeights({1,1,-1},generic);
  assert(autoWeight.size()<=4&&autoWeight[0].bone==1);
  double totalAuto=0;for(auto w:autoWeight)totalAuto+=w.weight;
  assert(near(totalAuto,1));
  Rig::erase(autoWeight,1,.5);
  double totalErased=0;for(auto w:autoWeight)totalErased+=w.weight;
  assert(near(totalErased,1));
  rejects([&]{std::vector<Rig::Influence> sole{{0,1}};Rig::erase(sole,0,1);});
 }
 {
  SecondaryMotion::Scene hair;
  hair.settings.fps=30;
  hair.settings.gravity={0,0,-9.81};
  hair.particles={
   {{0,0,2},{0,0,2},0,true},
   {{0,0,1},{0,0,1},1,false},
   {{0,0,0},{0,0,0},1,false}
  };
  hair.links={{0,1,1,1},{1,2,1,1}};
  auto a=SecondaryMotion::bake(hair,15);
  auto b=SecondaryMotion::bake(hair,15);
  assert(a.size()==16&&b.size()==16);
  for(std::size_t f=0;f<a.size();++f)
   for(std::size_t p=0;p<a[f].size();++p){
    assert(near(a[f][p].x,b[f][p].x)&&near(a[f][p].y,b[f][p].y)
      &&near(a[f][p].z,b[f][p].z));
    assert(std::isfinite(a[f][p].z));
   }
  assert(near(a.back()[0].z,2));
  hair.settings.wind={2,0,0};
  auto blown=SecondaryMotion::bake(hair,15);
  assert(blown.back()[2].x>0);
  hair.colliders.push_back({{0,0,0},.5});
  auto collided=SecondaryMotion::bake(hair,15);
  for(std::size_t f=1;f<collided.size();++f)assert(Rig::norm(collided[f][2]-Rig::Vec3{0,0,0})>=.5-1e-6);
  // A head anchor moving from x=0 to x=2 drags the pinned root and strand.
  hair.colliders.clear();
  hair.bends={{0,2,2,.5}};
  std::vector<std::vector<Rig::Vec3>> anchors(11,std::vector<Rig::Vec3>(3));
  for(std::size_t f=0;f<anchors.size();++f)anchors[f][0]={double(f)*.2,0,2};
  const auto follow=SecondaryMotion::bakeAnchored(hair,10,anchors);
  assert(follow.size()==11&&near(follow.back()[0].x,2));
  assert(follow.back()[1].x>0);
  auto followAgain=SecondaryMotion::bakeAnchored(hair,10,anchors);
  assert(near(follow.back()[1].x,followAgain.back()[1].x));
  rejects([&]{SecondaryMotion::bakeAnchored(hair,10,{{}});});
  hair.bends={{0,2,-1,.5}};
  rejects([&]{SecondaryMotion::bake(hair,2);});
  hair.bends.clear();
  hair.links[0].rest=0;
  rejects([&]{SecondaryMotion::bake(hair,2);});
  const auto strand=SecondaryMotion::strand({0,0,2},{0,0,-.2},8,.5);
  assert(strand.particles.size()==9&&strand.links.size()==8&&strand.bends.size()==7);
  auto strandFrames=SecondaryMotion::bake(strand,20);
  assert(strandFrames.size()==21);
  assert(near(strandFrames.back()[0].z,2));
  const auto cloth=SecondaryMotion::clothGrid(6,5,{0,0,2},{5,0,0},{0,0,-4});
  assert(cloth.triangles.size()==40&&cloth.scene.particles.size()==30);
  assert(cloth.scene.links.size()>30&&!cloth.scene.bends.empty());
  auto clothFrames=SecondaryMotion::bake(cloth.scene,6);
  assert(clothFrames.size()==7&&near(clothFrames.back()[0].z,2));
  rejects([&]{SecondaryMotion::clothGrid(65,2,{0,0,0},{1,0,0},{0,0,1});});
 }
 {
  auto m=Shaders::smooth();Shaders::validate(m);
  m=Shaders::stylized();Shaders::validate(m);
  m.roughness=std::nan("");
  rejects([&]{Shaders::validate(m);});
  m=Shaders::vanilla();m.normalStrength=9;
  rejects([&]{Shaders::validate(m);});
 }
 std::cout<<"Rig, IK/FK positions, weight brush, bounded secondary motion and material contracts passed\n";
}

