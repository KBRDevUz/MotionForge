#pragma once
#include "SecondaryMotion.hpp"
#include <cstdint>

namespace MotionForge::SecondaryMotion
{
enum class TrackMode{Chain,Hair,Cloth};
struct TrackOptions
{
    TrackMode mode=TrackMode::Chain;
    unsigned columns=1,frames=90;
    double stiffness=.95,bending=.25;
    Settings settings;
};
constexpr std::size_t TrackLimit=128;
constexpr std::size_t TrackSampleLimit=4096;

inline std::size_t pinnedCount(const TrackOptions& options,std::size_t count)
{
    Rig::check(count>=2&&count<=TrackLimit&&options.frames>=1&&options.frames<=900,
        "Select 2–128 compatible scene tracks and a valid bake length");
    Rig::check(count*(options.frames+1)<=TrackSampleLimit,"Bake exceeds 4,096 track/frame samples");
    Rig::check(std::isfinite(options.stiffness)&&options.stiffness>=0&&options.stiffness<=1&&
        std::isfinite(options.bending)&&options.bending>=0&&options.bending<=1,"Invalid secondary stiffness");
    if(options.mode==TrackMode::Cloth||options.mode==TrackMode::Hair)
    {
        const unsigned minColumns=options.mode==TrackMode::Cloth?2:1;
        Rig::check(options.columns>=minColumns&&options.columns<=16&&count%options.columns==0&&count/options.columns>=2,
            "Order tracks by rows and choose a column/strand count that divides the selection");
        return options.columns;
    }
    Rig::check(options.mode==TrackMode::Chain,"Unknown secondary topology");
    return 1;
}
inline Scene trackScene(const std::vector<Vec3>& points,const TrackOptions& options,const std::vector<Box>& boxes={})
{
    const auto fixed=pinnedCount(options,points.size());
    Scene scene;scene.settings=options.settings;scene.boxes=boxes;
    Rig::check(boxes.size()<=64,"Too many secondary collision proxies");
    for(std::size_t i=0;i<points.size();++i)
    {
        Rig::check(finite(points[i])&&norm(points[i])<=1.6e7,"Invalid scene track position");
        scene.particles.push_back({points[i],points[i],i<fixed?0.:1.,i<fixed});
    }
    const auto add=[&](std::size_t a,std::size_t b,double stiffness,bool bend){
        const double rest=norm(points[a]-points[b]);
        Rig::check(std::isfinite(rest)&&rest>1e-7,"Two linked scene tracks have coincident origins");
        if(bend)scene.bends.push_back({a,b,rest,stiffness});
        else scene.links.push_back({a,b,rest,stiffness});
    };
    if(options.mode==TrackMode::Chain)
    {
        for(std::size_t i=1;i<points.size();++i)
        {
            add(i-1,i,options.stiffness,false);
            if(i>1&&options.bending>0)add(i-2,i,options.bending,true);
        }
    }
    else
    {
        const auto cols=options.columns,rows=static_cast<unsigned>(points.size()/cols);
        auto at=[cols](unsigned x,unsigned y){return static_cast<std::size_t>(y)*cols+x;};
        for(unsigned y=0;y<rows;++y)for(unsigned x=0;x<cols;++x)
        {
            if(options.mode==TrackMode::Cloth&&x+1<cols)add(at(x,y),at(x+1,y),options.stiffness,false);
            if(y+1<rows)add(at(x,y),at(x,y+1),options.stiffness,false);
            if(options.mode==TrackMode::Cloth&&x+1<cols&&y+1<rows)
            {
                add(at(x,y),at(x+1,y+1),options.stiffness*.7,false);
                add(at(x+1,y),at(x,y+1),options.stiffness*.7,false);
                scene.faces.push_back({at(x,y),at(x+1,y),at(x,y+1)});
                scene.faces.push_back({at(x+1,y),at(x+1,y+1),at(x,y+1)});
            }
            if(options.mode==TrackMode::Cloth&&options.bending>0&&x+2<cols)add(at(x,y),at(x+2,y),options.bending,true);
            if(options.bending>0&&y+2<rows)add(at(x,y),at(x,y+2),options.bending,true);
        }
    }
    const auto surfaces=surfacePairs(scene);
    const auto pairs=options.settings.selfCollision?selfContactPairs(scene).size()+surfaces.segments.size()+surfaces.faces.size():0;
    const auto work=static_cast<std::uint64_t>(options.frames)*scene.settings.iterations*scene.settings.stepsPerFrame*
        (scene.links.size()+scene.bends.size()+scene.particles.size()*(1+boxes.size())+pairs);
    Rig::check(work<=24000000,"Secondary motion workload exceeds the editor bake budget");
    validate(scene);
    return scene;
}
// The first track (or the first cloth-grid / hair-strand row) follows original timeline
// positions. Output contains only dynamic tracks; pinned animation is untouched.
inline std::vector<std::vector<Vec3>> bakeTracks(const std::vector<Vec3>& points,const TrackOptions& options,
    const std::vector<std::vector<Vec3>>& fixedSamples,const std::vector<Box>& boxes={},const BoxFrames& movingBoxes={})
{
    auto scene=trackScene(points,options,boxes);
    const auto fixed=pinnedCount(options,points.size());
    Rig::check(fixedSamples.size()==options.frames+1,"Missing timeline anchor samples");
    std::vector<std::vector<Vec3>> anchors;
    anchors.reserve(fixedSamples.size());
    for(const auto& frame:fixedSamples)
    {
        Rig::check(frame.size()==fixed,"Wrong number of pinned anchor tracks");
        std::vector<Vec3> full(points.size());
        for(std::size_t i=0;i<fixed;++i)
        {
            Rig::check(finite(frame[i])&&norm(frame[i])<=1.6e7,"Invalid animated anchor trajectory");
            full[i]=frame[i];
        }
        anchors.push_back(std::move(full));
    }
    const auto samples=bakeAnchored(std::move(scene),options.frames,anchors,movingBoxes);
    std::vector<std::vector<Vec3>> output(points.size()-fixed);
    for(const auto& sample:samples)for(std::size_t i=fixed;i<points.size();++i)
        output[i-fixed].push_back(sample[i]);
    return output;
}
}
