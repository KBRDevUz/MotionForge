#include "../../CppProject/Rig/CharacterMotion.hpp"
#include <cassert>
#include <iostream>
#include <limits>
#include <set>
using namespace MotionForge::CharacterMotion;
int main(){
    int cases=0;
    for(const auto& preset:{"face-feminine","lapis-feminine","lapis-masculine","cat-ears"}){
        std::set<std::string> ids;
        for(const auto& clip:clips(preset)){
            assert(ids.insert(clip.id).second&&clip.defaultFrames>=4);
            for(int frames:{4,5,8,12,24,599,600}){
                for(double strength:{.05,.4,.8,1.}){
                    auto plan=makePlan(preset,clip.id,frames,strength,clip.mouthSlot?8:-1);
                    assert(plan.error.empty()&&!plan.controls.empty()&&plan.controls.size()<=4);
                    for(const auto& track:plan.controls){
                        assert(track.samples.size()==5);
                        assert(track.samples.front().frame==0&&track.samples.back().frame==frames);
                        assert(track.samples.front().value==0&&track.samples.back().value==0);
                        assert(!track.samples.front().absolute&&!track.samples.back().absolute);
                        for(std::size_t i=0;i<track.samples.size();++i){
                            const auto& k=track.samples[i];
                            if(i)assert(k.frame>track.samples[i-1].frame);
                            assert(std::isfinite(k.value));
                            if(clip.mouthSlot&&i>0&&i<4)assert(k.absolute&&k.value==8);
                            else assert(!k.absolute);
                        }
                    }
                    ++cases;
                }
            }
        }
    }
    auto ears=makePlan("cat-ears","ear-twitch",12,1);
    assert(ears.controls[0].control.name=="LeftEars"&&ears.controls[1].control.name=="RightEars");
    for(int i=0;i<5;++i)assert(ears.controls[0].samples[i].value==-ears.controls[1].samples[i].value);
    auto eyelid=makePlan("lapis-masculine","blink",8,.5);
    assert(eyelid.controls.size()==4&&eyelid.controls[0].control.name=="R T Lid"&&eyelid.controls[3].control.name=="L B Lid");
    for(int slot=0;slot<16;++slot){auto mouth=makePlan("face-feminine","mouth-slot",12,1,slot);assert(mouth.error.empty()&&mouth.controls[0].samples[2].value==slot);}
    for(int bad:{-1,0,3,601})assert(!makePlan("cat-ears","ear-twitch",bad,1).error.empty());
    for(double bad:{0.,-1.,2.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
        assert(!makePlan("cat-ears","ear-twitch",12,bad).error.empty());
    assert(!makePlan("cat-ears","blink",12,1).error.empty());
    assert(!makePlan("face-feminine","mouth-slot",12,1,16).error.empty());
    assert(!makePlan("face-feminine","mouth-slot",12,1,-1).error.empty());
    assert(!makePlan("lapis-feminine","blink",12,1,2).error.empty());
    assert(clips("../untrusted.zip").empty());
    std::cout<<"PASS: "<<cases<<" character clip plans, 16 mouth slots, mirrored ears, invalid input guards and strict frame ordering\n";
}
