// Win32 headers define legacy near/far macros. Keep them active while this
// translation unit includes the weight painting headers to catch collisions.
#ifndef near
#define near
#endif
#ifndef far
#define far
#endif
#include "../../CppProject/Rig/WeightPaintCore.hpp"
#include "../../CppProject/Rig/WeightPaintCodec.hpp"
#include "../../CppProject/Rig/WeightPaintSession.hpp"
#include "../../CppProject/Rig/WeightPaintPreview.hpp"
#include <random>
#include <chrono>
#include <set>
#include <cassert>
#include <iostream>
using namespace MotionForge::WeightPaint;
static bool approximatelyEqual(double a,double b){return std::abs(a-b)<1e-8;}
static void valid(const Rows& rows,std::size_t bones){
 for(const auto& row:rows){
  double sum=0;std::set<std::size_t> distinct;
  assert(row.size()<=4);
  for(auto v:row){assert(v.bone<bones&&v.weight>0&&distinct.insert(v.bone).second);sum+=v.weight;}
  assert(row.empty()||approximatelyEqual(sum,1));
 }
}
template<class Function> static void rejects(Function f){
 bool rejected=false;try{f();}catch(const std::invalid_argument&){rejected=true;}assert(rejected);
}
static void codecAndSpatial(){
 std::mt19937 rng(12347);
 std::uniform_real_distribution<double> unit(0,1),position(-100,100);
 Rows input;
 for(int i=0;i<12000;++i){
    Row row;for(int j=0;j<4;++j)row.push_back({static_cast<std::size_t>(rng()%4096),unit(rng)});
    input.push_back(normalize(row,4096));
 }
 const auto binary=encodeWeights(input,4096);
 auto restored=decodeWeights(binary,input.size(),4096);
 valid(restored,4096);
 for(std::size_t i=0;i<input.size();++i)for(auto v:input[i])assert(std::abs(weight(restored[i],v.bone)-v.weight)<=2./65535);
 auto malformed=binary;malformed[0]='X';rejects([&]{decodeWeights(malformed,input.size(),4096);});
 malformed=binary;malformed.pop_back();rejects([&]{decodeWeights(malformed,input.size(),4096);});
 malformed=binary;malformed[EncodedHeaderBytes]=5;rejects([&]{decodeWeights(malformed,input.size(),4096);});
 malformed=binary;malformed[EncodedHeaderBytes+3]=0;malformed[EncodedHeaderBytes+4]=0;rejects([&]{decodeWeights(malformed,input.size(),4096);});
 rejects([&]{decodeWeights(binary,input.size(),4095);});
 std::vector<Vec3> pivots;
 for(int i=0;i<4096;++i)pivots.push_back({position(rng),position(rng),position(rng)});
 PivotIndex tree(pivots);
 for(int i=0;i<1000;++i){
    Vec3 p={position(rng),position(rng),position(rng)};
    std::vector<std::pair<double,std::size_t>> exact;
    for(std::size_t j=0;j<pivots.size();++j){const auto d=p-pivots[j];exact.push_back({MotionForge::Rig::dot(d,d),j});}
    std::partial_sort(exact.begin(),exact.begin()+4,exact.end());
    Row expected;for(int j=0;j<4;++j)expected.push_back({exact[j].second,1./exact[j].first});
    expected=normalize(expected,pivots.size());const auto result=tree.automatic(p);
    assert(result.size()==expected.size());
    for(auto v:result)assert(approximatelyEqual(v.weight,weight(expected,v.bone)));
    assert(tree.fallback(p,exact[0].second)==exact[1].second);
 }
 auto start=std::chrono::steady_clock::now();
 for(int i=0;i<120000;++i){auto row=tree.automatic({position(rng),position(rng),position(rng)});assert(row.size()==4);}
 std::cout<<"120,000 nearest-weight queries / 4,096 bones: "<<std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count()<<" ms\n";
}
static void transactionsAndPreview(){
 const std::vector<Vec3> vertices={{0,0,0},{2,0,0},{0,0,2},{0,2,0},{2,2,0},{0,2,2}};
 const std::vector<Vec3> joints={{0,0,0},{2,0,0}};
 Rows rows(6,Row{{0,1}});
 Session session(Mesh(vertices,joints,rows));
 auto corner=session.mesh.group[0];
 session.begin();session.brush({{corner,.5},{corner,.2}},1,Mesh::Mode::Add);
 assert(approximatelyEqual(weight(session.mesh.rows[0],1),.5));
 assert(session.finish()&&session.canUndo());
 assert(session.undo()&&approximatelyEqual(weight(session.mesh.rows[0],1),0));
 assert(session.canRedo()&&session.redo()&&approximatelyEqual(weight(session.mesh.rows[0],1),.5));
 session.begin();session.brush({{corner,1}},1,Mesh::Mode::Add);session.cancel();
 assert(approximatelyEqual(weight(session.mesh.rows[0],1),.5));
 session.begin();session.brush({{corner,0}},1,Mesh::Mode::Add);assert(!session.finish());
 auto translated=identityMatrix();translated[12]=4;
 auto points=deformCorners(session.mesh,{identityMatrix(),translated});
 assert(approximatelyEqual(points[0].x,2)&&approximatelyEqual(points[1].x,2));
 auto inverse=identityMatrix();inverse[12]=-3;inverse[13]=2;inverse[14]=-4;
 Vec3 pivot;assert(bindPivot(inverse,pivot));assert(approximatelyEqual(pivot.x,3)&&approximatelyEqual(pivot.y,-2)&&approximatelyEqual(pivot.z,4));
 inverse[0]=0;assert(!bindPivot(inverse,pivot));
 // Front triangle entirely obscures back. X-ray intentionally reaches both.
 std::vector<ScreenVertex> projected={{20,20,0},{80,20,0},{20,80,0},{20,20,10},{80,20,10},{20,80,10}};
 Raster raster(100,100);
 raster.draw(projected[3],projected[4],projected[5],1,1,1,1);
 raster.draw(projected[0],projected[1],projected[2],0,0,0,0);
 assert(raster.triangle[raster.index(30,30)]==0);
 auto visible=brushHits(session.mesh,projected,raster,20,20,8,1,.1,false);
 auto through=brushHits(session.mesh,projected,raster,20,20,8,1,.1,true);
 assert(visible.size()==1&&visible[0].first==session.mesh.group[0]);
 assert(through.size()==2);
 for(int i=0;i<100;++i){session.begin();session.brush({{corner,1}},i%2,Mesh::Mode::Add);session.finish();}
 int undos=0;while(session.undo())++undos;
 assert(undos<=static_cast<int>(Session::HistoryCommands)&&undos>0);
 while(session.redo()){}
 assert(!session.canRedo());
}
int main(){
 codecAndSpatial();transactionsAndPreview();
 std::vector<Vec3> v={{-1,0,0},{0,0,0},{-1,1,0},{1,0,0},{1,1,0},{0,0,0}};
 std::vector<Vec3> pivots={{-1,0,0},{1,0,0},{0,2,0}};
 Rows rows={{{0,1}},{{0,.5},{1,.5}},{{0,1}},{{1,1}},{{1,1}},{{0,.5},{1,.5}}};
 Mesh m(v,pivots,rows);
 assert(m.group[1]==m.group[5]&&m.points.size()==5);
 auto center=m.group[1];m.stroke({{center,.5}},1,Mesh::Mode::Add);
 assert(approximatelyEqual(weight(m.rows[1],1),.75)&&approximatelyEqual(weight(m.rows[5],1),.75));
 m.stroke({{center,.1}},1,Mesh::Mode::Subtract);assert(approximatelyEqual(weight(m.rows[1],1),.65));
 m.stroke({{center,1}},1,Mesh::Mode::Erase);assert(approximatelyEqual(weight(m.rows[1],1),0));
 m.stroke({{m.group[0],1}},0,Mesh::Mode::Erase);assert(approximatelyEqual(weight(m.rows[0],0),0));
 auto before=m.groupWeight(center,1);m.stroke({{center,1}},1,Mesh::Mode::Smooth);
 assert(m.groupWeight(center,1)>before);
 m.autoAll();assert(approximatelyEqual(weight(m.rows[0],0),1)&&approximatelyEqual(weight(m.rows[3],1),1));
 m.setGroup(m.group[0],0,.23);auto matches=m.mirror(0,1);
 assert(matches==m.points.size()&&approximatelyEqual(weight(m.rows[3],1),.23));
 valid(m.rows,pivots.size());
 auto limited=setWeight({{0,.2},{1,.2},{2,.2},{3,.4}},4,.7,1,5);valid({limited},5);assert(approximatelyEqual(weight(limited,4),.7));
 assert(setWeight({},1,0,0,2).empty());
 assert(approximatelyEqual(weight(setWeight({{0,1}},0,0,0,1),0),1));
 bool bad=false;try{Mesh invalid(v,pivots,{{{0,1}}});}catch(const std::invalid_argument&){bad=true;}assert(bad);
 bad=false;try{normalize({{20,1}},3);}catch(const std::invalid_argument&){bad=true;}assert(bad);
 std::cout<<"PASS: weight add/subtract/erase/smooth/automatic/mirror, welded seams, four-influence limits and invalid input\n";
}
