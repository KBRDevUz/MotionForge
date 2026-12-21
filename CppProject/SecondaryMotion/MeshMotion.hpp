#pragma once
// Actual triangle-mesh cloth / hair-card deformation, independent of the
// renderer and file format. All simulation points are welded source vertices;
// render corners retain separate UVs and normal seams.
#include "SecondaryMotion.hpp"
#include "../Render/MeshSkin.hpp"
#include <map>
#include <set>
#include <tuple>
#include <numeric>

namespace MotionForge::MeshMotion {
using Rig::Vec3;
using SecondaryMotion::Face;
using SecondaryMotion::Box;
using SecondaryMotion::BoxFrames;
using Matrix=MeshSkin::Matrix;
using Rig::check;
constexpr std::size_t CornerLimit=36000,VertexLimit=4096,SampleLimit=200000;
constexpr unsigned FrameLimit=240;
struct Topology {
    std::vector<Vec3> rest;
    std::vector<std::size_t> corners;
    std::vector<Face> faces;
    std::vector<std::vector<std::size_t>> components;
};
using Edge=std::pair<std::size_t,std::size_t>;
inline Edge edge(std::size_t a,std::size_t b){return std::minmax(a,b);}
inline Topology weld(const std::vector<Vec3>& corners,double epsilon=1e-5){
    check(corners.size()>=3&&corners.size()<=CornerLimit&&corners.size()%3==0&&
          std::isfinite(epsilon)&&epsilon>=1e-8&&epsilon<=.01,"Invalid mesh triangle corners");
    Topology t;
    using Key=std::tuple<long long,long long,long long>;
    std::map<Key,std::size_t> ids;
    for(auto p:corners){
        check(Rig::finite(p)&&Rig::norm(p)<=1.6e7,"Invalid mesh vertex");
        Key key{std::llround(p.x/epsilon),std::llround(p.y/epsilon),std::llround(p.z/epsilon)};
        auto [it,inserted]=ids.emplace(key,t.rest.size());
        if(inserted){check(t.rest.size()<VertexLimit,"Mesh exceeds 4,096 welded simulation vertices");t.rest.push_back(p);}
        t.corners.push_back(it->second);
    }
    std::vector<std::vector<std::size_t>> graph(t.rest.size());
    std::set<std::array<std::size_t,3>> uniqueFaces;
    for(std::size_t i=0;i<t.corners.size();i+=3){
        auto a=t.corners[i],b=t.corners[i+1],c=t.corners[i+2];
        if(a==b||b==c||a==c||Rig::norm(Rig::cross(t.rest[b]-t.rest[a],t.rest[c]-t.rest[a]))<1e-12)continue;
        std::array<std::size_t,3> key{a,b,c};std::sort(key.begin(),key.end());
        if(!uniqueFaces.insert(key).second)continue; // double-sided render corners share physics
        t.faces.push_back({a,b,c});
        for(auto e:{edge(a,b),edge(b,c),edge(c,a)}){graph[e.first].push_back(e.second);graph[e.second].push_back(e.first);}
    }
    check(!t.faces.empty(),"Mesh has no nondegenerate triangles");
    std::vector<bool> seen(t.rest.size());
    for(std::size_t i=0;i<t.rest.size();i++){
        if(seen[i])continue;
        std::vector<std::size_t> group{i};seen[i]=true;
        for(std::size_t j=0;j<group.size();j++)for(auto n:graph[group[j]])if(!seen[n]){seen[n]=true;group.push_back(n);}
        t.components.push_back(std::move(group));
    }
    return t;
}
inline Vec3 transformPoint(const Matrix& m,Vec3 p){
    return {m[0]*p.x+m[4]*p.y+m[8]*p.z+m[12],
            m[1]*p.x+m[5]*p.y+m[9]*p.z+m[13],
            m[2]*p.x+m[6]*p.y+m[10]*p.z+m[14]};
}
inline Vec3 inversePoint(const Matrix& m,Vec3 p){
    check(MeshSkin::validMatrix(m),"Invalid mesh host transform");
    const Vec3 a{m[0],m[1],m[2]},b{m[4],m[5],m[6]},c{m[8],m[9],m[10]};
    const double d=Rig::dot(a,Rig::cross(b,c));
    check(std::isfinite(d)&&std::abs(d)>1e-12,"Mesh host has zero scale");
    p=p-Vec3{m[12],m[13],m[14]};
    Vec3 q{Rig::dot(p,Rig::cross(b,c))/d,Rig::dot(p,Rig::cross(c,a))/d,Rig::dot(p,Rig::cross(a,b))/d};
    check(Rig::finite(q)&&Rig::norm(q)<=1.6e7,"Mesh sample outside scene bounds");
    return q;
}
// A source seam may have coincident positions but incompatible skin weights.
// Reject divergent samples rather than tear a UV seam or merge distinct limbs.
inline std::vector<Vec3> sample(const Topology& topology,const std::vector<Vec3>& posed,const Matrix& m){
    check(MeshSkin::validMatrix(m)&&posed.size()==topology.corners.size(),"Pose does not match source mesh");
    std::vector<Vec3> result(topology.rest.size());
    std::vector<bool> filled(result.size());
    for(std::size_t i=0;i<posed.size();i++){
        auto p=transformPoint(m,posed[i]);const auto j=topology.corners[i];
        check(Rig::finite(p)&&Rig::norm(p)<=1.6e7,"Invalid animated mesh sample");
        if(filled[j])check(Rig::norm(result[j]-p)<.02,"Coincident source corners have divergent skin transforms");
        else{result[j]=p;filled[j]=true;}
    }
    return result;
}
struct Options{
    bool hair=false,high=true,perIsland=true;
    int axis=2;
    double pinFraction=.1,stretch=.96,bend=.2;
    SecondaryMotion::Settings physics;
};
inline std::vector<bool> pins(const Topology& t,const Options& o){
    check(o.axis>=0&&o.axis<=2&&std::isfinite(o.pinFraction)&&o.pinFraction>=0&&o.pinFraction<1,"Invalid mesh pin region");
    std::vector<bool> fixed(t.rest.size());
    auto mark=[&](const std::vector<std::size_t>& group){
        double lo=1e30,hi=-1e30;
        for(auto i:group){const double v=SecondaryMotion::component(t.rest[i],o.axis);lo=std::min(lo,v);hi=std::max(hi,v);}
        for(auto i:group){
            const double v=SecondaryMotion::component(t.rest[i],o.axis);
            fixed[i]=o.high?v>=hi-(hi-lo)*o.pinFraction-1e-8:v<=lo+(hi-lo)*o.pinFraction+1e-8;
        }
    };
    if(o.perIsland)for(const auto& group:t.components)mark(group);
    else{std::vector<std::size_t> all(t.rest.size());std::iota(all.begin(),all.end(),0);mark(all);}
    check(std::find(fixed.begin(),fixed.end(),true)!=fixed.end()&&std::find(fixed.begin(),fixed.end(),false)!=fixed.end(),
          "Pin selection fixes every vertex or none; choose a different local axis or fraction");
    return fixed;
}
inline SecondaryMotion::Scene createScene(const Topology& t,const std::vector<Vec3>& start,const Options& o){
    check(start.size()==t.rest.size()&&std::isfinite(o.stretch)&&o.stretch>=0&&o.stretch<=1&&
          std::isfinite(o.bend)&&o.bend>=0&&o.bend<=1,"Invalid mesh simulation settings");
    auto fixed=pins(t,o);
    SecondaryMotion::Scene scene;scene.settings=o.physics;
    std::vector<double> area(start.size());
    std::map<Edge,std::vector<std::size_t>> sides;
    for(auto f:t.faces){
        const auto a=start[f.a],b=start[f.b],c=start[f.c];
        double mass=Rig::norm(Rig::cross(b-a,c-a))/6.;
        check(std::isfinite(mass)&&mass>1e-12,"Degenerate animated mesh triangle");
        for(auto i:{f.a,f.b,f.c})area[i]+=mass;
        sides[edge(f.a,f.b)].push_back(f.c);
        sides[edge(f.b,f.c)].push_back(f.a);
        sides[edge(f.c,f.a)].push_back(f.b);
        scene.faces.push_back(f);
    }
    const double mean=std::accumulate(area.begin(),area.end(),0.)/area.size();
    for(std::size_t i=0;i<start.size();i++){
        if(area[i]<=0)fixed[i]=true;
        const auto p=start[i];
        scene.particles.push_back({p,p,fixed[i]?0.:std::clamp(mean/std::max(area[i],1e-12),.02,50.),fixed[i]});
    }
    std::set<Edge> bends;
    for(const auto& pair:sides){
        const auto [a,b]=pair.first;
        const auto delta=t.rest[b]-t.rest[a];
        const double axial=std::abs(SecondaryMotion::component(Rig::normal(delta),o.axis));
        // Hair cards resist width collapse, while long edges retain the user stretch setting.
        const double stretch=o.hair?o.stretch+(1-o.stretch)*(1-axial)*.9:o.stretch;
        scene.links.push_back({a,b,Rig::norm(start[a]-start[b]),stretch});
        // Distance between opposite vertices is a bounded bending proxy
        // for each manifold hinge. Non-manifold edges retain stretch only.
        if(pair.second.size()==2&&pair.second[0]!=pair.second[1]&&o.bend>0){
            const auto hinge=edge(pair.second[0],pair.second[1]);
            if(!sides.count(hinge)&&bends.insert(hinge).second){
                auto rest=Rig::norm(start[hinge.first]-start[hinge.second]);
                if(rest>1e-8)scene.bends.push_back({hinge.first,hinge.second,rest,o.bend});
            }
        }
    }
    SecondaryMotion::validate(scene);
    return scene;
}
// Bake in world space from actual per-frame skin/host samples and convert
// to local vertices using each frame's host matrix. This preserves moving
// attachments and makes cache playback independent of playback direction.
inline std::vector<std::vector<Vec3>> bake(const Topology& t,const Options& o,
    const std::vector<std::vector<Vec3>>& frames,const std::vector<Matrix>& meshMatrices,
    const std::vector<Box>& staticBoxes={},const BoxFrames& movingBoxes={}){
    check(frames.size()>=2&&frames.size()<=FrameLimit+1&&frames.size()==meshMatrices.size()&&
          frames.size()*t.rest.size()<=SampleLimit,"Mesh bake exceeds frame/vertex sample budget");
    for(std::size_t f=0;f<frames.size();f++){
        check(frames[f].size()==t.rest.size(),"Animated shape vertex count changed");
        for(auto p:frames[f])check(Rig::finite(p)&&Rig::norm(p)<=1.6e7,"Invalid mesh trajectory");
        (void)inversePoint(meshMatrices[f],{});
    }
    auto scene=createScene(t,frames.front(),o);scene.boxes=staticBoxes;
    const auto work=std::uint64_t(frames.size()-1)*scene.settings.iterations*scene.settings.stepsPerFrame*
        (scene.links.size()+scene.bends.size()+scene.particles.size()*(1+staticBoxes.size()));
    check(work<=36000000,"Mesh constraint workload exceeds budget; shorten bake or simplify mesh");
    auto result=SecondaryMotion::bakeAnchored(std::move(scene),static_cast<unsigned>(frames.size()-1),frames,movingBoxes);
    for(std::size_t f=0;f<result.size();f++)for(auto& p:result[f])p=inversePoint(meshMatrices[f],p);
    return result;
}
// Construct per-corner smooth normals while retaining the source normal seam
// (including opposite-facing hair cards). Tangents are calculated by renderer.
inline std::vector<Vec3> normals(const std::vector<Vec3>& local,const std::vector<std::size_t>& corners,
                                 const std::vector<Vec3>& sourceNormals){
    check(corners.size()==sourceNormals.size()&&corners.size()%3==0,"Invalid mesh normal topology");
    using Key=std::tuple<std::size_t,int,int,int>;
    std::map<Key,Vec3> sums;std::vector<Key> keys;keys.reserve(corners.size());
    for(std::size_t i=0;i<corners.size();i++){
        check(corners[i]<local.size()&&Rig::finite(sourceNormals[i]),"Invalid mesh normal index");
        auto n=Rig::normal(sourceNormals[i],{0,0,1});
        keys.emplace_back(corners[i],int(std::round(n.x*20)),int(std::round(n.y*20)),int(std::round(n.z*20)));
    }
    for(std::size_t i=0;i<corners.size();i+=3){
        const auto n=Rig::cross(local[corners[i+1]]-local[corners[i]],local[corners[i+2]]-local[corners[i]]);
        for(unsigned j=0;j<3;j++)sums[keys[i+j]]=sums[keys[i+j]]+n;
    }
    std::vector<Vec3> out;out.reserve(corners.size());
    for(std::size_t i=0;i<corners.size();i++)out.push_back(Rig::normal(sums[keys[i]],Rig::normal(sourceNormals[i],{0,0,1})));
    return out;
}
}
