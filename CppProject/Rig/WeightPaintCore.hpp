#pragma once
// Editable skin weights use the exact expanded triangle-corner order consumed
// by motionforge_mesh_skin. The mesh remains immutable; a scene instance owns
// its override. Welded vertices keep seams synchronized during painting.
#include "RigCore.hpp"
#include <algorithm>
#include <cstdint>
#include <map>
#include <tuple>
#include <unordered_map>
#include <utility>

namespace MotionForge::WeightPaint
{
using Rig::Vec3;
using Rig::Influence;
using Row=std::vector<Influence>;
using Rows=std::vector<Row>;
constexpr std::size_t CornerLimit=120000;
constexpr std::size_t BoneLimit=4096;
inline double weight(const Row& row,std::size_t bone){
 for(auto v:row)if(v.bone==bone)return v.weight;
 return 0;
}
inline Row normalize(Row row,std::size_t boneCount){
 std::map<std::size_t,double> combined;
 for(auto v:row){
  Rig::check(v.bone<boneCount&&std::isfinite(v.weight)&&v.weight>=0,"Invalid weight");
  if(v.weight>1e-12)combined[v.bone]+=v.weight;
 }
 row.clear();
 for(auto item:combined)row.push_back({item.first,item.second});
 std::sort(row.begin(),row.end(),[](auto a,auto b){
  return a.weight!=b.weight?a.weight>b.weight:a.bone<b.bone;
 });
 if(row.size()>4)row.resize(4);
 double sum=0;for(auto v:row)sum+=v.weight;
 Rig::check(std::isfinite(sum),"Invalid weight sum");
 if(sum>1e-12)for(auto& v:row)v.weight/=sum;
 return row;
}
// Setting the selected influence preserves the proportions of the others.
// Removing the sole weight requires a non-selected fallback, not an empty or
// invalid skin. A single-bone mesh cannot lose its only influence.
inline Row setWeight(Row row,std::size_t bone,double target,std::size_t fallback,std::size_t boneCount){
 Rig::check(bone<boneCount&&fallback<boneCount&&std::isfinite(target),"Invalid paint target");
 row=normalize(std::move(row),boneCount);
 target=std::clamp(target,0.,1.);
 if(row.empty()&&target<=1e-12)return {};
 Row others;
 for(auto v:row)if(v.bone!=bone)others.push_back(v);
 if(others.empty()&&target<1.-1e-12){
  if(fallback==bone)return {{bone,1.}};
  others.push_back({fallback,1.});
 }
 const std::size_t limit=target>1e-12?3:4;
 if(others.size()>limit)others.resize(limit);
 double sum=0;for(auto v:others)sum+=v.weight;
 Row result;
 if(target>1e-12)result.push_back({bone,target});
 if(sum>1e-12&&target<1.-1e-12)for(auto v:others)result.push_back({v.bone,v.weight*(1.-target)/sum});
 return normalize(std::move(result),boneCount);
}
// Balanced spatial index for the nearest four bind pivots. Build once per
// bulk assignment (or brush fallback), never scan every joint for every
// expanded triangle corner. Stable joint indices break distance ties.
class PivotIndex
{
    struct Node{std::size_t bone;int left=-1,right=-1,axis=0;};
    using Distance=std::pair<double,std::size_t>;
    std::vector<Vec3> pivots;
    std::vector<Node> nodes;
    int root=-1;
    static double coord(Vec3 p,int axis){return axis==0?p.x:(axis==1?p.y:p.z);}
    int build(std::vector<std::size_t>& ids,std::size_t first,std::size_t end,int axis)
    {
        if(first==end)return -1;
        const auto mid=first+(end-first)/2;
        std::nth_element(ids.begin()+first,ids.begin()+mid,ids.begin()+end,[&](auto a,auto b){
            const auto x=coord(pivots[a],axis),y=coord(pivots[b],axis);
            return x==y?a<b:x<y;
        });
        const int id=static_cast<int>(nodes.size());nodes.push_back({ids[mid],-1,-1,axis});
        const int left=build(ids,first,mid,(axis+1)%3);
        const int right=build(ids,mid+1,end,(axis+1)%3);
        nodes[id].left=left;nodes[id].right=right;
        return id;
    }
    void search(int id,Vec3 point,std::size_t count,std::size_t exclude,std::vector<Distance>& best)const
    {
        if(id<0)return;
        const auto& n=nodes[id];
        const Vec3 delta=point-pivots[n.bone];
        const double d=Rig::dot(delta,delta),split=coord(delta,n.axis);
        const int nearChild=split<0?n.left:n.right,farChild=split<0?n.right:n.left;
        if(n.bone!=exclude)
        {
            Distance next{d,n.bone};
            const auto at=std::lower_bound(best.begin(),best.end(),next);
            if(at!=best.end()||best.size()<count){
                best.insert(at,next);if(best.size()>count)best.pop_back();
            }
        }
        search(nearChild,point,count,exclude,best);
        if(best.size()<count||split*split<=best.back().first)search(farChild,point,count,exclude,best);
    }
public:
    explicit PivotIndex(const std::vector<Vec3>& values):pivots(values)
    {
        Rig::check(!pivots.empty()&&pivots.size()<=BoneLimit,"Invalid automatic weight mesh");
        std::vector<std::size_t> ids;ids.reserve(pivots.size());nodes.reserve(pivots.size());
        for(std::size_t i=0;i<pivots.size();++i){Rig::check(Rig::finite(pivots[i]),"Invalid bind pivot");ids.push_back(i);}
        root=build(ids,0,ids.size(),0);
    }
    Row automatic(Vec3 point)const
    {
        Rig::check(Rig::finite(point),"Invalid automatic weight point");
        std::vector<Distance> nearest;nearest.reserve(5);
        search(root,point,4,pivots.size(),nearest);
        if(nearest.front().first<1e-16)return {{nearest.front().second,1.}};
        Row result;for(auto v:nearest)result.push_back({v.second,1./v.first});
        return normalize(std::move(result),pivots.size());
    }
    std::size_t fallback(Vec3 point,std::size_t exclude)const
    {
        std::vector<Distance> nearest;nearest.reserve(2);
        search(root,point,1,exclude,nearest);
        return nearest.empty()?exclude:nearest.front().second;
    }
};
inline Row automatic(Vec3 point,const std::vector<Vec3>& pivots){return PivotIndex(pivots).automatic(point);}
using Key=std::tuple<std::int64_t,std::int64_t,std::int64_t>;
inline Key weldKey(Vec3 p){
 Rig::check(Rig::finite(p)&&std::max({std::abs(p.x),std::abs(p.y),std::abs(p.z)})<=1e8,"Invalid mesh position");
 return {std::llround(p.x*100000.),std::llround(p.y*100000.),std::llround(p.z*100000.)};
}
struct Mesh {
 std::vector<Vec3> corners,pivots,points;
 std::vector<std::size_t> group;
 std::vector<std::vector<std::size_t>> members,neighbors;
 std::map<Key,std::size_t> lookup;
 Rows rows;
 PivotIndex pivotIndex;
 Mesh(std::vector<Vec3> positions,std::vector<Vec3> bindPivots,Rows weights):
  corners(std::move(positions)),pivots(std::move(bindPivots)),rows(std::move(weights)),pivotIndex(pivots){
  Rig::check(!corners.empty()&&corners.size()<=CornerLimit&&corners.size()%3==0&&rows.size()==corners.size(),"Unsupported skin size");
  Rig::check(!pivots.empty()&&pivots.size()<=BoneLimit,"Invalid skin bones");
  for(auto p:pivots)weldKey(p);
  group.reserve(corners.size());
  for(std::size_t i=0;i<corners.size();i++){
   auto key=weldKey(corners[i]);
   auto [it,inserted]=lookup.emplace(key,points.size());
   if(inserted){points.push_back(corners[i]);members.emplace_back();neighbors.emplace_back();}
   group.push_back(it->second);members[it->second].push_back(i);
   rows[i]=normalize(std::move(rows[i]),pivots.size());
  }
  for(std::size_t i=0;i<group.size();i+=3)for(int a=0;a<3;a++)for(int b=a+1;b<3;b++){
   auto g=group[i+a],h=group[i+b];if(g==h)continue;
   neighbors[g].push_back(h);neighbors[h].push_back(g);
  }
  for(auto& n:neighbors){std::sort(n.begin(),n.end());n.erase(std::unique(n.begin(),n.end()),n.end());}
 }
 double groupWeight(std::size_t g,std::size_t bone)const{
  double sum=0;for(auto i:members[g])sum+=weight(rows[i],bone);
  return sum/members[g].size();
 }
 std::size_t fallback(std::size_t g,std::size_t bone)const{
  return pivotIndex.fallback(points[g],bone);
 }
 void setGroup(std::size_t g,std::size_t bone,double target){
  std::size_t other=bone;
  if(target<1.-1e-12)for(auto i:members[g]){
   const auto& row=rows[i];if(!row.empty()&&std::none_of(row.begin(),row.end(),[&](auto v){return v.bone!=bone&&v.weight>1e-12;})){
    other=fallback(g,bone);break;
   }
   if(row.empty()&&target>1e-12){other=fallback(g,bone);break;}
  }
  for(auto i:members[g])rows[i]=setWeight(std::move(rows[i]),bone,target,other,pivots.size());
 }
 enum class Mode{Add,Subtract,Erase,Smooth};
 void stroke(const std::vector<std::pair<std::size_t,double>>& hits,std::size_t bone,Mode mode){
  Rig::check(bone<pivots.size(),"Invalid brush bone");
  // Validate the whole dab before mutating. Triangle boundaries can return
  // the same welded vertex multiple times: apply the maximum hit once.
  std::map<std::size_t,double> unique;
  for(auto hit:hits){
   Rig::check(hit.first<points.size()&&std::isfinite(hit.second)&&hit.second>=0&&hit.second<=1,"Invalid brush hit");
   if(hit.second>0)unique[hit.first]=std::max(unique[hit.first],hit.second);
  }
  // Snapshot only affected groups (and their smoothing neighbors) before
  // changing any value; smoothing is independent of iteration order.
  std::unordered_map<std::size_t,double> prior;
  for(auto hit:unique){
   prior.emplace(hit.first,groupWeight(hit.first,bone));
   if(mode==Mode::Smooth)for(auto n:neighbors[hit.first])
    if(!prior.count(n))prior.emplace(n,groupWeight(n,bone));
  }
  for(auto hit:unique){
   auto g=hit.first;double alpha=hit.second;
   double target=prior.at(g);
   if(mode==Mode::Add)target+=(1-target)*alpha;
   else if(mode==Mode::Subtract)target-=alpha;
   else if(mode==Mode::Erase)target*=1-alpha;
   else if(!neighbors[g].empty()){
    double average=0;for(auto n:neighbors[g])average+=prior.at(n);
    target+=(average/neighbors[g].size()-target)*alpha;
   }
   setGroup(g,bone,std::clamp(target,0.,1.));
  }
 }
 void normalizeAll(){
  for(auto& row:rows)row=normalize(std::move(row),pivots.size());
 }
 void autoAll(){
  for(std::size_t g=0;g<points.size();g++){
   auto row=pivotIndex.automatic(points[g]);for(auto i:members[g])rows[i]=row;
  }
 }
 // Copy one selected bone's influence to the explicit counterpart reflected
 // about bind-space X=0. Unmatched vertices remain unchanged.
 std::size_t mirror(std::size_t source,std::size_t target,int axis=0,double plane=0){
  Rig::check(source<pivots.size()&&target<pivots.size()&&axis>=0&&axis<3&&std::isfinite(plane)&&std::abs(plane)<=1e8,"Invalid mirror bone or plane");
  std::vector<double> original;original.reserve(points.size());
  for(std::size_t g=0;g<points.size();g++)original.push_back(groupWeight(g,source));
  std::size_t matched=0;
  for(std::size_t g=0;g<points.size();g++){
   Vec3 p=points[g];
   if(axis==0)p.x=2*plane-p.x;
   else if(axis==1)p.y=2*plane-p.y;
   else p.z=2*plane-p.z;
   if(std::max({std::abs(p.x),std::abs(p.y),std::abs(p.z)})>1e8)continue;
   auto it=lookup.find(weldKey(p));if(it==lookup.end())continue;
   setGroup(g,target,original[it->second]);++matched;
  }
  return matched;
 }
};
}
