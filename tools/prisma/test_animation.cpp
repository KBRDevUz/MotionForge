#include "../../CppProject/Prisma/PrismaAnimation.hpp"
#include <cassert>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace MotionForge::Prisma;

namespace
{
    struct Pack
    {
        Bytes data;
        explicit Pack(bool modern=true):data(modern?Bytes{0x14,0xd3,0x82,0x18}:Bytes{0x25,0x20,0,0}) {}
        void byte(unsigned value) {data.push_back(static_cast<std::uint8_t>(value));}
        void integer(int value)
        {
            if(value>=0 && value<=127) byte(static_cast<unsigned>(value));
            else if(value>=-32 && value<0) byte(static_cast<unsigned>(value)&255);
            else
            {
                byte(0xd2);
                const auto bits=static_cast<std::uint32_t>(value);
                for(int shift=24;shift>=0;shift-=8) byte(bits>>shift);
            }
        }
        void number(double value)
        {
            byte(0xcb);
            std::uint64_t bits;
            std::memcpy(&bits,&value,sizeof(bits));
            for(int shift=56;shift>=0;shift-=8) byte(static_cast<unsigned>(bits>>shift));
        }
        void text(const std::string& value)
        {
            assert(value.size()<256);
            if(value.size()<32) byte(0xa0+static_cast<unsigned>(value.size()));
            else {byte(0xd9);byte(static_cast<unsigned>(value.size()));}
            data.insert(data.end(),value.begin(),value.end());
        }
        void array(std::size_t size)
        {
            if(size<16) byte(0x90+static_cast<unsigned>(size));
            else {assert(size<65536);byte(0xdc);byte(static_cast<unsigned>(size>>8));byte(static_cast<unsigned>(size));}
        }
        void map(std::size_t size) {assert(size<16);byte(0x80+static_cast<unsigned>(size));}
        void nil() {byte(0xc0);}
        void boolean(bool value) {byte(value?0xc3:0xc2);}
    };
    void curves(Pack& pack,const std::vector<AnimationCurve>& value,bool modern)
    {
        pack.array(modern?2:1);pack.array(value.size());
        for(const auto& curve:value)
        {
            pack.array(3);pack.array(curve.keys.size());
            for(const auto& key:curve.keys)
            {
                pack.array(modern?7:4);
                pack.number(key.time);pack.number(key.value);pack.number(key.inTangent);pack.number(key.outTangent);
                if(modern) {pack.integer(static_cast<int>(key.weightedMode));pack.number(key.inWeight);pack.number(key.outWeight);}
            }
            pack.integer(curve.preWrap);pack.integer(curve.postWrap);
        }
        if(modern) pack.nil();
    }
    Bytes clip(const AnimationCurve& curve,const std::string& path="joint/transform.localPosition")
    {
        Pack pack;
        pack.array(9);pack.text("clip-id");pack.text("Test clip");pack.map(1);pack.text(path);
        curves(pack,{curve},true);
        pack.number(1);pack.text("");pack.boolean(false);pack.array(0);pack.number(999999);pack.nil();
        return pack.data;
    }
    Bytes project(bool modern,const AnimationCurve& curve,double modifier=0)
    {
        Pack pack(modern);
        pack.array(modern?5:4);
        pack.array(5);pack.integer(1280);pack.integer(720);pack.number(30);pack.number(0);pack.number(30);
        if(modern)
        {
            pack.array(0);pack.array(0);
            pack.array(1);pack.array(3);pack.text("owner");pack.array(1);pack.array(15);
            pack.text("clip-id");pack.text("Test clip");pack.number(0);pack.number(0);pack.number(1);pack.number(0);
            pack.array(1);pack.array(2);pack.text("PAudioClipTag");pack.array(2);
            pack.array(3);pack.text("audioClip");pack.text("./res/music.mp3");pack.text("AudioClip");
            pack.array(3);pack.text("audioVolume");pack.text("0.75");pack.text("Single");
            pack.array(3);pack.number(0);pack.number(0);pack.number(0);
            pack.number(modifier);pack.boolean(true);pack.number(0);pack.nil();
            pack.array(3);pack.number(1);pack.number(1);pack.number(1);pack.number(1);pack.number(999999);
            pack.array(0);pack.number(0);
        }
        else
        {
            pack.array(1);pack.array(6);pack.integer(7);pack.text("Joint");pack.array(1);
            pack.array(2);pack.text("PTransform");pack.array(1);pack.array(3);
            pack.text("localPosition");pack.text("{\"x\":0,\"y\":0,\"z\":0}");curves(pack,{curve},false);
            pack.integer(-1);pack.boolean(true);pack.boolean(false);
            pack.array(1);pack.array(3);pack.integer(3);pack.text("Material");pack.array(1);pack.array(3);
            pack.text("alpha");pack.text("1");curves(pack,{curve},false);
            pack.array(0);
        }
        return pack.data;
    }
    bool close(double a,double b) {return std::abs(a-b)<0.00000001;}
    template<class Function> bool rejected(Function function)
    {
        try {function();} catch(const std::exception&) {return true;}
        return false;
    }
}

int main(int argc,char** argv)
{
    if(argc==3)
    {
        std::ifstream file(argv[1],std::ios::binary);
        if(!file) return 2;
        Bytes bytes((std::istreambuf_iterator<char>(file)),{});
        if(std::string(argv[2])=="clip")
        {
            const auto data=readAnimationClip(bytes);
            std::size_t scalars=0;
            for(const auto& channel:data.channels)
            {
                scalars+=channel.curves.size();
                for(const auto& curve:channel.curves)
                    for(const auto& key:curve.keys) assert(std::isfinite(evaluateCurve(curve,key.time)));
            }
            std::cout<<data.channels.size()<<" tracks, "<<scalars<<" scalar curves, "<<data.keyCount<<" keys, "<<data.duration<<" seconds\n";
        }
        else
        {
            const auto data=readProjectAnimation(bytes);
            std::size_t scalars=0;
            for(const auto& channel:data.legacyClip.channels) scalars+=channel.curves.size();
            std::cout<<data.fps<<" fps, "<<data.placements.size()<<" placements, "<<data.legacyClip.channels.size()<<" legacy tracks, "
                <<scalars<<" scalar curves, "<<data.legacyClip.keyCount<<" keys, "<<data.warnings.size()<<" placement warnings\n";
        }
        return 0;
    }
    AnimationCurve smooth{{{0,0,0,0},{1,1,0,0}},8,8};
    assert(close(evaluateCurve(smooth,0.25),0.15625));
    assert(close(evaluateCurve(smooth,0.5),0.5));
    assert(close(evaluateCurve(smooth,-1),0) && close(evaluateCurve(smooth,2),1));
    AnimationCurve linear{{{0,0,1,1},{1,1,1,1}},8,8};
    assert(close(evaluateCurve(linear,0.25),0.25));
    auto step=smooth;step.keys[1].inTangent=std::numeric_limits<double>::infinity();
    assert(close(evaluateCurve(step,0.5),0));
    assert(close(evaluateCurve(step,1),1));
    step.keys[1].time=1.0000001;
    assert(close(evaluateCurve(step,1),1)); // Preserve a step on its exact integer frame

    auto weighted=smooth;
    weighted.keys[0].weightedMode=2;weighted.keys[0].outWeight=0.1;
    weighted.keys[1].weightedMode=1;weighted.keys[1].inWeight=0.7;
    assert(close(evaluateCurve(weighted,0.275),0.5)); // Parametric midpoint is not the time midpoint
    weighted.keys[0].outWeight=weighted.keys[1].inWeight=0;
    assert(close(evaluateCurve(weighted,0.25),0.25));
    auto wrapped=linear;wrapped.preWrap=2;wrapped.postWrap=2;
    assert(close(evaluateCurve(wrapped,-0.25),0.75) && close(evaluateCurve(wrapped,1.25),0.25));
    wrapped.preWrap=wrapped.postWrap=4;
    assert(close(evaluateCurve(wrapped,-0.25),0.25) && close(evaluateCurve(wrapped,1.25),0.75));
    assert(close(evaluateCurve(AnimationCurve{},0,7),7));
    assert(rejected([&]{evaluateCurve(smooth,std::numeric_limits<double>::quiet_NaN());}));

    auto parsed=readAnimationClip(clip(smooth));
    assert(parsed.id=="clip-id" && parsed.channels.size()==1 && parsed.keyCount==2);
    const auto& channel=parsed.channels[0];
    assert(channel.target=="joint" && channel.component=="transform" && channel.property=="localPosition");
    assert(close(evaluateChannel(channel,0.25)[0],0.15625));
    auto parsedStep=readAnimationClip(clip(step));
    assert(close(evaluateChannel(parsedStep.channels[0],0.5)[0],0));
    const auto parsedWeighted=readAnimationClip(clip(weighted));
    assert(parsedWeighted.weightedKeys==2 && parsedWeighted.warnings.size()==1);
    assert(close(evaluateChannel(parsedWeighted.channels[0],0.25)[0],0.25));
    AnimationCurve unsorted{{{1,2,0,0},{0,0,0,0},{1,3,0,0}},8,8};
    auto deduplicated=readAnimationClip(clip(unsorted));
    assert(deduplicated.duplicateKeys==1 && deduplicated.keyCount==3);
    assert(deduplicated.channels[0].curves[0].keys.size()==2);
    assert(close(evaluateChannel(deduplicated.channels[0],1)[0],3));
    AnimationCurve defaultOnly{{{-9999,4,0,0}},8,8};
    assert(close(evaluateChannel(readAnimationClip(clip(defaultOnly)).channels[0],0)[0],4));
    assert(!readAnimationClip(clip(smooth,"unknown-property-path")).warnings.empty());

    AnimationCurve frameCurve{{{0,0,1,1},{30,30,1,1}},8,8};
    auto legacy=readProjectAnimation(project(false,frameCurve));
    assert(!legacy.modern && legacy.fps==30 && legacy.legacyClip.channels.size()==2 && legacy.legacyClip.keyCount==4);
    const auto& normalized=legacy.legacyClip.channels[0];
    assert(normalized.target=="7" && normalized.component=="transform");
    assert(close(normalized.curves[0].keys[1].time,1) && close(normalized.curves[0].keys[1].inTangent,30));
    assert(close(evaluateChannel(normalized,0.5)[0],15));
    assert(legacy.legacyClip.channels[1].materialTarget && legacy.legacyClip.channels[1].target=="3");
    assert(primary(legacy,{}).size()==1);

    auto modern=readProjectAnimation(project(true,smooth));
    assert(modern.modern && modern.placements.size()==1 && modern.warnings.empty());
    const auto& placement=modern.placements[0];
    assert(placement.owner=="owner" && placement.clip=="clip-id" && placement.duration==1);
    assert(placement.tags.at("PAudioClipTag").at("audioClip")=="./res/music.mp3");
    assert(!placement.rawJson.empty() && placement.commonTiming);
    auto modified=readProjectAnimation(project(true,smooth,0.1333333));
    assert(!modified.placements[0].commonTiming && !modified.warnings.empty());
    assert(modified.placements[0].start==0 && modified.placements[0].sourceStart==0);
    const std::map<std::string,AnimationClip> clips={{parsed.id,parsed}};
    assert(primary(modern,clips).size()==1);
    std::vector<std::string> warnings;
    assert(primary(modern,{},&warnings).empty() && warnings.size()==1);

    auto invalid=smooth;invalid.keys[1].inTangent=std::numeric_limits<double>::quiet_NaN();
    assert(rejected([&]{readAnimationClip(clip(invalid));}));
    invalid=smooth;invalid.keys[1].value=std::numeric_limits<double>::infinity();
    assert(rejected([&]{readAnimationClip(clip(invalid));}));
    invalid=smooth;invalid.keys[1].weightedMode=7;
    assert(rejected([&]{readAnimationClip(clip(invalid));}));
    invalid=smooth;invalid.keys[1].inWeight=-0.1;
    assert(rejected([&]{readAnimationClip(clip(invalid));}));
    auto truncated=clip(smooth);truncated.pop_back();
    assert(rejected([&]{readAnimationClip(truncated);}));
    assert(rejected([&]{readAnimationClip(Bytes{0x14,0xd3});}));
    std::cout<<"Prisma animation parser and curve tests passed\n";
}
