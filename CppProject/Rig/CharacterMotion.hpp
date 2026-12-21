#pragma once
// Compact, deterministic clip plan for the exact owner-supplied character rigs.
// These are authored control motions, not procedural replacement geometry.
#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace MotionForge::CharacterMotion
{
struct Clip {
    const char* id;
    const char* label;
    const char* description;
    int defaultFrames;
    bool mouthSlot=false;
};
inline bool presetKnown(const std::string& preset){
    return preset=="face-feminine"||preset=="lapis-feminine"||preset=="lapis-masculine"||preset=="cat-ears";
}
inline std::vector<Clip> clips(const std::string& preset){
    if(preset=="cat-ears")return {
        {"ear-twitch","Ear twitch","Mirrored bend with a quick overshoot and settling motion.",12},
        {"ear-perk","Ear perk","Both ears bend forward, hold briefly and return.",20},
        {"ear-listen","Listening ears","Opposing ear bends, then return to the original pose.",24}
    };
    if(!presetKnown(preset))return {};
    std::vector<Clip> out{
        {"blink","Eyelid motion","A blink-shaped motion on the authored eyelid controls.",8},
        {"look-left","Look left","Move the existing eye control left and return.",18},
        {"look-right","Look right","Move the existing eye control right and return.",18}
    };
    if(preset=="face-feminine")out.push_back({"mouth-slot","Mouth sheet pose","Hold a chosen original 4×4 mouth-sheet slot, then restore the prior slot.",12,true});
    else out.push_back({"brow-lift","Brow lift","Raise the existing eyebrow control and return.",16});
    return out;
}
inline bool clipKnown(const std::string& preset,const std::string& clip){
    for(const auto& option:clips(preset))if(option.id==clip)return true;
    return false;
}
struct Control {
    std::string name;
    bool modelPart;
    std::string channel;
    double amount;
    bool absolute=false;
};
struct Sample { int frame; double value; bool absolute; };
struct TrackPlan { Control control; std::vector<Sample> samples; };
struct Plan { std::vector<TrackPlan> controls; std::string error; };
inline Plan makePlan(const std::string& preset,const std::string& clip,int frames,double strength,int slot=-1){
    if(!clipKnown(preset,clip))return {{},"Clip is not available for this preset."};
    if(frames<4||frames>600||!std::isfinite(strength)||strength<=0||strength>1)
        return {{},"Use 4–600 frames and strength greater than zero and at most 1."};
    if(clip=="mouth-slot"?(slot<0||slot>15):slot!=-1)
        return {{},"Mouth sheet slot must be 0–15 and is only valid for the mouth clip."};
    std::vector<Control> controls;
    std::array<double,5> profile={0.,.7,1.,.7,0.};
    if(preset=="cat-ears"){
        const bool perk=clip=="ear-perk";
        const double amplitude=perk?12:clip=="ear-listen"?15:18;
        controls={{"LeftEars",true,perk?"bend.x":"bend.y",amplitude},
                  {"RightEars",true,perk?"bend.x":"bend.y",perk?amplitude:-amplitude}};
        if(clip=="ear-twitch")profile={0.,1.,-.35,.15,0.};
        if(clip=="ear-listen")profile={0.,1.,1.,.6,0.};
    }else if(clip=="blink"){
        if(preset=="face-feminine")controls={{"UpperEyelid",false,"position.z",-.55},{"LowerEyelid",false,"position.z",.22}};
        else controls={{"R T Lid",true,"position.z",-1.0},{"L T Lid",true,"position.z",-1.0},
                       {"R B Lid",true,"position.z",.65},{"L B Lid",true,"position.z",.65}};
        profile={0.,.8,1.,.35,0.};
    }else if(clip=="look-left"||clip=="look-right"){
        const bool face=preset=="face-feminine";
        controls={{face?"EyesCtrl":"Pupils",!face,"position.x",(clip=="look-left"?-1:1)*(face?.28:.35)}};
        profile={0.,1.,1.,.5,0.};
    }else if(clip=="brow-lift"){
        controls={{"Eyebrows",true,"position.z",.38}};
    }else if(clip=="mouth-slot"){
        controls={{"Mouths",false,"item.slot",double(slot),true}};
    }
    Plan result;
    for(const auto& c:controls){
        TrackPlan track{c,{}};
        for(int i=0;i<5;++i){
            const int position=static_cast<int>(std::lround(frames*i/4.0));
            const bool absolute=c.absolute&&i>0&&i<4;
            const double delta=c.absolute?(absolute?c.amount:0):c.amount*strength*profile[i];
            track.samples.push_back({position,delta,absolute});
        }
        result.controls.push_back(std::move(track));
    }
    if(result.controls.empty())result.error="No controls defined for this clip.";
    return result;
}
}
