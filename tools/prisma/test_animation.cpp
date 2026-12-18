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
        void number32(double value)
        {
            byte(0xca);
            const float scalar=static_cast<float>(value);
            std::uint32_t bits;
            std::memcpy(&bits,&scalar,sizeof(bits));
            for(int shift=24;shift>=0;shift-=8) byte(bits>>shift);
        }
        void time(double value,bool float32) {if(float32) number32(value);else number(value);}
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
    void curves(Pack& pack,const std::vector<AnimationCurve>& value,bool modern,bool floatTimes=false)
    {
        pack.array(modern?2:1);pack.array(value.size());
        for(const auto& curve:value)
        {
            pack.array(3);pack.array(curve.keys.size());
            for(const auto& key:curve.keys)
            {
                pack.array(modern?7:4);
                pack.time(key.time,floatTimes);
                pack.number(key.value);pack.number(key.inTangent);pack.number(key.outTangent);
                if(modern) {pack.integer(static_cast<int>(key.weightedMode));pack.number(key.inWeight);pack.number(key.outWeight);}
            }
            pack.integer(curve.preWrap);pack.integer(curve.postWrap);
        }
        if(modern) pack.nil();
    }
    Bytes clip(const AnimationCurve& curve,const std::string& path="joint/transform.localPosition",bool floatTimes=false,double duration=1)
    {
        Pack pack;
        pack.array(9);pack.text("clip-id");pack.text("Test clip");pack.map(1);pack.text(path);
        curves(pack,{curve},true,floatTimes);
        pack.time(duration,floatTimes);pack.text("");pack.boolean(false);pack.array(0);pack.number(999999);pack.nil();
        return pack.data;
    }
    Bytes project(bool modern,const AnimationCurve& curve,double modifier=0,bool floatTimes=false,double endFrame=30,double duration=1,bool december=false)
    {
        Pack pack(modern);
        pack.array(modern?5:4);
        pack.array(5);pack.integer(1280);pack.integer(720);pack.number(30);
        if(december){pack.data[0]=0x26;pack.integer(-2147483647-1);pack.integer(-2147483647-1);}
        else {pack.number(0);pack.time(endFrame,floatTimes);}
        if(modern)
        {
            pack.array(0);pack.array(0);
            pack.array(1);pack.array(3);pack.text("owner");pack.array(1);pack.array(15);
            pack.text("clip-id");pack.text("Test clip");pack.number(0);pack.number(0);pack.time(duration,floatTimes);pack.number(0);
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
            pack.text("localPosition");pack.text("{\"x\":0,\"y\":0,\"z\":0}");curves(pack,{curve},false,floatTimes);
            pack.integer(-1);pack.boolean(true);pack.boolean(false);
            pack.array(1);pack.array(3);pack.integer(3);pack.text("Material");pack.array(1);pack.array(3);
            pack.text("alpha");pack.text("1");curves(pack,{curve},false,floatTimes);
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
    // Source float32 endpoints must be recognized before a loop can wrap them
    const AnimationCurve loopSource{{{0.1,2,0,0},{1.3,7,0,0}},2,2};
    auto parsedLoop=readAnimationClip(clip(loopSource,"joint/transform.localPosition",true));
    const auto& loop=parsedLoop.channels[0].curves[0];
    assert(close(evaluateCurve(loop,3./30),2));
    assert(close(evaluateCurve(loop,39./30),7));
    assert(evaluateCurve(loop,0.1-1./30)>6.9);
    assert(evaluateCurve(loop,1.3+1./30)<2.1);

    // Deliberately off-grid endpoints must still wrap outside their source rounding intervals
    const AnimationCurve offGridSource{{{0.100001,2,0,0},{1.299999,7,0,0}},2,2};
    for(bool floatTimes:{false,true})
    {
        const auto offGridClip=readAnimationClip(clip(offGridSource,"joint/transform.localPosition",floatTimes));
        const auto& offGrid=offGridClip.channels[0].curves[0];
        assert(close(evaluateCurve(offGrid,0.1),7));
        assert(close(evaluateCurve(offGrid,1.3),2));
    }

    // Float32 precision decreases with absolute time, even when keys are one frame apart
    const double infinity=std::numeric_limits<double>::infinity();
    const AnimationCurve lateStep{{{511.2,0,0,0},{512.2,1,infinity,0},{513.2,1,0,0}},8,8};
    auto parsedLate=readAnimationClip(clip(lateStep,"joint/transform.localPosition",true));
    const auto& late=parsedLate.channels[0].curves[0];
    assert(close(evaluateCurve(late,15366./30),1));
    assert(close(evaluateCurve(late,15365./30),0));
    const AnimationCurve adjacentStep{{{128+1./60,0,0,0},{128+2./60,1,infinity,0},{128+3./60,1,0,0}},8,8};
    auto parsedAdjacent=readAnimationClip(clip(adjacentStep,"joint/transform.localPosition",true));
    const auto& adjacent=parsedAdjacent.channels[0].curves[0];
    assert(close(evaluateCurve(adjacent,7682./60),1));
    assert(close(evaluateCurve(adjacent,(7682.-0.5)/60),0));
    assert(late.keys[1].timeTolerance>0 && adjacent.keys[1].timeTolerance>0);
    assert(close(evaluateCurve(AnimationCurve{},0,7),7));
    assert(rejected([&]{evaluateCurve(smooth,std::numeric_limits<double>::quiet_NaN());}));

    // B5/B6 clip headers are real Prisma3D modern formats.
    for(const std::uint8_t revision:{std::uint8_t(0xb5),std::uint8_t(0xb6)})
    {
        auto bytes=clip(smooth);bytes[2]=0x81;bytes[3]=revision;
        const auto parsedVariant=readAnimationClip(bytes);
        assert(parsedVariant.id=="clip-id" && parsedVariant.channels.size()==1);
    }
    // B6 projects encode placements as 14 fields instead of the prior 15.
    {
        Pack pack;pack.data[2]=0x81;pack.data[3]=0xb6;
        pack.array(5);pack.array(5);pack.integer(1280);pack.integer(720);pack.number(30);pack.integer(-1);pack.integer(-1);
        pack.array(0);pack.array(0);pack.array(1);pack.array(3);pack.text("owner");pack.array(1);pack.array(14);
        pack.text("clip-id");pack.text("Test clip");pack.number(0);pack.number(0);pack.number(3.3);pack.number(0);
        pack.array(0);pack.array(3);pack.number(0);pack.number(0);pack.number(0);
        pack.number(0);pack.boolean(true);pack.number(0);pack.nil();
        pack.array(3);pack.number(1);pack.number(1);pack.number(1);pack.number(1);
        pack.array(0);pack.number(0); // placement group paths and project trailing field
        const auto parsedVariant=readProjectAnimation(pack.data);
        assert(parsedVariant.modern && parsedVariant.placements.size()==1 && close(parsedVariant.placements[0].duration,3.3));
    }
    auto parsed=readAnimationClip(clip(smooth));
    assert(parsed.id=="clip-id" && parsed.channels.size()==1 && parsed.keyCount==2);
    assert(parsed.durationTolerance==0 && parsed.channels[0].curves[0].keys[1].timeTolerance==0);
    const auto floatDuration=readAnimationClip(clip(smooth,"joint/transform.localPosition",true,512.2));
    assert(floatDuration.duration>512.2 && floatDuration.duration-floatDuration.durationTolerance<512.2);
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
    const auto december=project(false,frameCurve,0,false,30,1,true);
    const auto parsedDecember=readProjectAnimation(december);
    assert(parsedDecember.startFrame==0 && parsedDecember.endFrame==-1 && close(parsedDecember.legacyClip.duration,1));
    auto unknown=december;unknown[0]=0x27;assert(rejected([&]{readProjectAnimation(unknown);}));
    unknown[0]=0x25;assert(rejected([&]{readProjectAnimation(unknown);}));
    auto legacy=readProjectAnimation(project(false,frameCurve));
    assert(!legacy.modern && legacy.fps==30 && legacy.legacyClip.channels.size()==2 && legacy.legacyClip.keyCount==4);
    const auto& normalized=legacy.legacyClip.channels[0];
    assert(normalized.target=="7" && normalized.component=="transform");
    assert(close(normalized.curves[0].keys[1].time,1) && close(normalized.curves[0].keys[1].inTangent,30));
    assert(close(evaluateChannel(normalized,0.5)[0],15));
    assert(legacy.legacyClip.channels[1].materialTarget && legacy.legacyClip.channels[1].target=="3");
    assert(primary(legacy,{}).size()==1);
    AnimationCurve lateFrames{{{0,0,0,0},{15366.3,1,0,0}},8,8};
    const auto floatLegacy=readProjectAnimation(project(false,lateFrames,0,true));
    const auto& finalKey=floatLegacy.legacyClip.channels[0].curves[0].keys.back();
    assert(close(floatLegacy.legacyClip.duration,finalKey.time));
    assert(close(floatLegacy.legacyClip.durationTolerance,finalKey.timeTolerance));
    assert(finalKey.timeTolerance>0 && finalKey.timeTolerance<0.0001);

    auto modern=readProjectAnimation(project(true,smooth));
    assert(modern.modern && modern.placements.size()==1 && modern.warnings.empty());
    const auto& placement=modern.placements[0];
    assert(placement.owner=="owner" && placement.clip=="clip-id" && placement.duration==1);
    assert(placement.tags.at("PAudioClipTag").at("audioClip")=="./res/music.mp3");
    assert(!placement.rawJson.empty() && placement.commonTiming);
    const auto floatProject=readProjectAnimation(project(true,smooth,0,true,512.2,512.2));
    assert(floatProject.endFrame>512.2 && floatProject.endFrame-floatProject.endFrameTolerance<512.2);
    const auto& floatPlacement=floatProject.placements[0];
    assert(floatPlacement.duration>512.2 && floatPlacement.duration-floatPlacement.durationTolerance<512.2);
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

