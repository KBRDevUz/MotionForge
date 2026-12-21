#pragma once
#include "MeshMotion.hpp"

namespace MotionForge::MeshMotion {
// Retain the Verlet state across sequential timeline samples. Solver time is
// quantized to fixed substeps, even when the editor supplies fractional frames.
// Seeking, changing tempo/configuration or changing the source resets the state.
// This is a preview; cached samples remain the deterministic export path.
class LiveState {
    Topology topology_;
    Options options_;
    SecondaryMotion::Scene scene_;
    std::vector<SecondaryMotion::ContactPair> pairs_;
    SecondaryMotion::SurfacePairs surfaces_;
    std::vector<Vec3> anchors_;
    std::vector<Box> boxes_,tickBoxes_;
    double marker_=0,nextTick_=0;
    bool initialized_=false;

    static bool samePose(const std::vector<Vec3>& a,const std::vector<Vec3>& b){
        if(a.size()!=b.size())return false;
        for(std::size_t i=0;i<a.size();++i)if(Rig::norm(a[i]-b[i])>1e-6)return false;
        return true;
    }
    static bool sameBoxes(const std::vector<Box>& a,const std::vector<Box>& b){
        if(a.size()!=b.size())return false;
        for(std::size_t i=0;i<a.size();++i)
            if(Rig::norm(a[i].minimum-b[i].minimum)>1e-6||Rig::norm(a[i].maximum-b[i].maximum)>1e-6)return false;
        return true;
    }
    void validateSample(const std::vector<Vec3>& points,const std::vector<Box>& boxes,double marker)const{
        check(points.size()==topology_.rest.size()&&std::isfinite(marker)&&marker>=0&&marker<=1e7,
              "Invalid live mesh sample");
        for(auto p:points)check(Rig::finite(p)&&Rig::norm(p)<=1.6e7,"Invalid live mesh position");
        check(boxes.size()<=64,"Too many live collision proxies");
        for(auto b:boxes)check(Rig::finite(b.minimum)&&Rig::finite(b.maximum)&&
            b.minimum.x<b.maximum.x&&b.minimum.y<b.maximum.y&&b.minimum.z<b.maximum.z,
            "Invalid live collider bounds");
    }
    void initialize(const std::vector<Vec3>& points,const std::vector<Box>& boxes,double marker){
        auto next=createScene(topology_,points,options_);
        auto pairs=SecondaryMotion::selfContactPairs(next);
        auto surfaces=SecondaryMotion::surfacePairs(next);
        const auto work=std::uint64_t(next.settings.stepsPerFrame)*next.settings.iterations*
            (next.links.size()+next.bends.size()+next.particles.size()*(1+boxes.size())+
             pairs.size()+surfaces.segments.size()+surfaces.faces.size());
        check(work<=600000,"Live simulation budget exceeded; simplify mesh or reduce substeps/iterations");
        scene_=std::move(next);pairs_=std::move(pairs);surfaces_=std::move(surfaces);
        anchors_=points;boxes_=boxes;tickBoxes_=boxes;marker_=marker;
        nextTick_=marker+1.0/options_.physics.stepsPerFrame;
        initialized_=true;
    }
public:
    LiveState(Topology topology,Options options):topology_(std::move(topology)),options_(std::move(options)){}
    const Topology& topology()const{return topology_;}
    void reset(){initialized_=false;}
    // A same-time pose edit resets the preview to the newly authored geometry.
    // No wall-clock or frame-render count enters the solver.
    std::vector<Vec3> evaluate(const std::vector<Vec3>& points,const Matrix& host,const std::vector<Box>& boxes,double marker){
        validateSample(points,boxes,marker);(void)inversePoint(host,{});
        const double delta=marker-marker_;
        if(!initialized_||delta< -1e-8||delta>2.00001||boxes.size()!=boxes_.size()||
            (std::abs(delta)<=1e-8&&(!samePose(points,anchors_)||!sameBoxes(boxes,boxes_)))){
            initialize(points,boxes,marker);
        }else if(delta>1e-8){
            const double step=1.0/options_.physics.stepsPerFrame;
            const double dt=step/options_.physics.fps;
            // Interpolate animated anchors and proxy motion for every solver tick.
            for(unsigned count=0;nextTick_<=marker+1e-8;++count,nextTick_+=step){
                check(count<=2*options_.physics.stepsPerFrame+1,"Live step budget exceeded");
                const double b=std::clamp((nextTick_-marker_)/delta,0.,1.);
                for(std::size_t p=0;p<scene_.particles.size();++p)if(scene_.particles[p].pinned){
                    auto target=anchors_[p]*(1-b)+points[p]*b;
                    scene_.particles[p].position=scene_.particles[p].previous=target;
                }
                std::vector<Box> after;
                for(std::size_t c=0;c<boxes.size();++c)
                    after.push_back(SecondaryMotion::interpolateBox(boxes_[c],boxes[c],b));
                // Sweep from the last actual solver tick, not the preceding
                // render sample. Fractional samples may occur between ticks.
                SecondaryMotion::tick(scene_,dt,pairs_,surfaces_,tickBoxes_,after);
                tickBoxes_=std::move(after);
            }
            anchors_=points;boxes_=boxes;marker_=marker;
        }
        std::vector<Vec3> local;local.reserve(scene_.particles.size());
        for(std::size_t i=0;i<scene_.particles.size();++i){
            const auto p=scene_.particles[i].pinned?points[i]:scene_.particles[i].position;
            check(Rig::finite(p)&&Rig::norm(p)<=1.6e7,"Live simulation exceeded scene extent");
            local.push_back(inversePoint(host,p));
        }
        return local;
    }
};
}
