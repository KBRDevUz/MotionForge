#pragma once
#include "PrismaGeometry.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace MotionForge::Prisma
{
    // Both observed formats store scalar Unity-style animation curves
    // All public times and tangents below use seconds and value/second
    struct AnimationKey
    {
        double time=0,value=0,inTangent=0,outTangent=0;
        unsigned weightedMode=0;
        double inWeight=0,outWeight=0;
        // Half a source float32 timestamp step, normalized to seconds
        double timeTolerance=0;
    };
    struct AnimationCurve
    {
        std::vector<AnimationKey> keys;
        int preWrap=8,postWrap=8;
    };
    struct AnimationChannel
    {
        std::string target,component,property,rawPath;
        // True only when the legacy record explicitly belongs to a material
        // Modern targets must be resolved against the scene's node/material IDs
        bool materialTarget=false;
        std::vector<AnimationCurve> curves;
    };
    struct AnimationClip
    {
        std::string id,name,tag;
        double duration=0,durationTolerance=0;
        std::vector<AnimationChannel> channels;
        std::size_t keyCount=0,duplicateKeys=0,weightedKeys=0;
        std::vector<std::string> warnings;
    };
    struct ClipPlacement
    {
        std::string owner,clip,name,rawJson,pathPointsJson;
        std::map<std::string,Properties> tags;
        // The supplied projects use shared global clip time with zero starts
        // Unproven placement modifiers are retained below, never applied as guessed offsets
        double start=0,sourceStart=0,duration=0,durationTolerance=0;
        std::array<double,8> rawTiming{}; // Original fields 2,3,4,5,8,10,13,14
        bool commonTiming=true;
    };
    struct AnimationProject
    {
        bool modern=false;
        double fps=30,startFrame=0,endFrame=-1,endFrameTolerance=0;
        AnimationClip legacyClip;
        std::vector<ClipPlacement> placements;
        std::vector<std::string> warnings;
    };
    struct PlacedAnimation
    {
        const AnimationClip* clip=nullptr;
        const ClipPlacement* placement=nullptr;
    };

    inline std::string animationComponent(const std::string& component)
    {
        if(component=="PTransform") return "transform";
        if(component=="PCamera") return "camera";
        if(component=="PLight") return "light";
        if(component=="PMeshRenderer") return "meshRenderer";
        if(component=="PBone") return "bone";
        return component;
    }
    inline int animationInteger(Reader& r,const Token& token,int minimum,int maximum)
    {
        const double value=r.numeric(token);
        geometryRequire(value>=minimum && value<=maximum && std::floor(value)==value,"Invalid animation integer");
        return static_cast<int>(value);
    }
    inline double animationNumber(Reader& r,const Token& token,double limit=1000000000000.)
    {
        const double value=r.numeric(token);
        geometryRequire(std::abs(value)<=limit,"Animation value exceeds supported range");
        return value;
    }
    inline double animationFloatTolerance(const Token& token,double value)
    {
        // Source units; integer and float64 records keep their original precision
        if(token.type!=Token::Float || token.end-token.start!=5) return 0;
        const float scalar=static_cast<float>(value);
        const double previous=std::nextafter(scalar,-std::numeric_limits<float>::infinity());
        const double next=std::nextafter(scalar,std::numeric_limits<float>::infinity());
        return std::max(value-previous,next-value)*0.5;
    }
    inline double animationTangent(Reader& r,const Token& token,double timeScale)
    {
        const double value=r.numeric(token,false);
        // Infinity is how the supplied native files encode a constant/step tangent
        geometryRequire(!std::isnan(value) && (std::isinf(value) || std::abs(value)<=1000000000000.),"Invalid animation tangent");
        return value/timeScale;
    }
    inline std::vector<AnimationCurve> readAnimationCurves(Reader& r,const Token& token,double timeScale,AnimationClip& clip)
    {
        geometryRequire(std::isfinite(timeScale) && timeScale>0,"Invalid animation time scale");
        const auto wrapper=r.fields(token,8);
        geometryRequire(!wrapper.empty(),"Missing animation curve wrapper");
        std::vector<AnimationCurve> curves;
        for(const auto& scalar:r.fields(wrapper[0],16))
        {
            const auto fields=r.fields(scalar,8);
            geometryRequire(fields.size()==3,"Unsupported scalar curve layout");
            AnimationCurve curve;
            curve.preWrap=animationInteger(r,fields[1],0,16);
            curve.postWrap=animationInteger(r,fields[2],0,16);
            if((curve.preWrap!=0 && curve.preWrap!=1 && curve.preWrap!=2 && curve.preWrap!=4 && curve.preWrap!=8) ||
               (curve.postWrap!=0 && curve.postWrap!=1 && curve.postWrap!=2 && curve.postWrap!=4 && curve.postWrap!=8))
                clip.warnings.push_back("Unrecognized curve wrap mode retained; evaluation clamps outside the keys");
            const auto keys=r.fields(fields[0],200000);
            geometryRequire(clip.keyCount+keys.size()<=2000000,"Animation key budget exceeded");
            clip.keyCount+=keys.size();
            curve.keys.reserve(keys.size());
            for(const auto& key:keys)
            {
                const auto data=r.fields(key,16);
                geometryRequire(data.size()==4 || data.size()==7,"Unsupported native keyframe layout");
                AnimationKey value;
                const double sourceTime=animationNumber(r,data[0],10000000.);
                value.time=sourceTime*timeScale;
                geometryRequire(std::isfinite(value.time),"Invalid normalized animation time");
                value.timeTolerance=animationFloatTolerance(data[0],sourceTime)*timeScale;
                value.value=animationNumber(r,data[1]);
                value.inTangent=animationTangent(r,data[2],timeScale);
                value.outTangent=animationTangent(r,data[3],timeScale);
                if(data.size()==7)
                {
                    // This extension matches Unity's weighted-key layout; supplied samples use mode zero
                    value.weightedMode=static_cast<unsigned>(animationInteger(r,data[4],0,3));
                    value.inWeight=animationNumber(r,data[5],1.);
                    value.outWeight=animationNumber(r,data[6],1.);
                    geometryRequire(value.inWeight>=0 && value.outWeight>=0,"Invalid animation tangent weight");
                    if(value.weightedMode)
                    {
                        if(!clip.weightedKeys)
                            clip.warnings.push_back("Weighted keyframe extension uses the inferred Unity layout; source key data is preserved");
                        ++clip.weightedKeys;
                    }
                }
                curve.keys.push_back(value);
            }
            std::stable_sort(curve.keys.begin(),curve.keys.end(),[](const auto& a,const auto& b){return a.time<b.time;});
            // Duplicate times cannot define a nonzero interpolation segment; the last source key wins
            std::vector<AnimationKey> unique;
            unique.reserve(curve.keys.size());
            for(const auto& key:curve.keys)
            {
                if(!unique.empty() && unique.back().time==key.time) {unique.back()=key;++clip.duplicateKeys;}
                else unique.push_back(key);
            }
            curve.keys=std::move(unique);
            curves.push_back(std::move(curve));
        }
        return curves;
    }
    inline AnimationClip readAnimationClip(const Bytes& bytes)
    {
        Reader reader(bytes);
        geometryRequire(isModernPrismaDocument(bytes),"Unrecognized Prisma3D clip version");
        const auto root=reader.fields(reader.next(),32);
        geometryRequire(root.size()==9,"Unsupported Prisma3D clip layout");
        AnimationClip clip;
        clip.id=reader.value(root[0]);clip.name=reader.value(root[1]);clip.tag=reader.value(root[4]);
        geometryRequire(!clip.id.empty(),"Missing animation clip ID");
        clip.duration=animationNumber(reader,root[3],10000000.);
        clip.durationTolerance=animationFloatTolerance(root[3],clip.duration);
        geometryRequire(clip.duration>=0,"Invalid animation duration");
        for(const auto& entry:reader.pairs(root[2],20000))
        {
            AnimationChannel channel;
            channel.rawPath=reader.value(entry.first);
            geometryRequire(channel.rawPath.size()<=4096,"Animation property path is too long");
            const auto slash=channel.rawPath.find('/');
            const auto dot=slash==std::string::npos?std::string::npos:channel.rawPath.find('.',slash+1);
            if(slash==std::string::npos || dot==std::string::npos || slash==0 || dot==slash+1 || dot+1>=channel.rawPath.size())
                clip.warnings.push_back("Unresolved animation target path: "+channel.rawPath);
            else
            {
                channel.target=channel.rawPath.substr(0,slash);
                channel.component=animationComponent(channel.rawPath.substr(slash+1,dot-slash-1));
                channel.property=channel.rawPath.substr(dot+1);
            }
            channel.curves=readAnimationCurves(reader,entry.second,1.,clip);
            clip.channels.push_back(std::move(channel));
        }
        if(clip.duplicateKeys) clip.warnings.push_back("Duplicate key times were resolved using the final source key");
        bool trailing=false;
        while(!reader.done()) {reader.next();trailing=true;}
        if(trailing) clip.warnings.push_back("Additional clip records are retained in the original source");
        return clip;
    }
    inline void readLegacyPropertyAnimation(Reader& reader,const Token& propertiesToken,const std::string& target,
        const std::string& component,bool material,double fps,AnimationClip& clip)
    {
        for(const auto& token:reader.fields(propertiesToken,1024))
        {
            const auto propertyFields=reader.fields(token,32);
            geometryRequire(propertyFields.size()>=2,"Invalid animated property record");
            if(propertyFields.size()<3 || propertyFields[2].type==Token::Nil) continue;
            if(propertyFields[2].type!=Token::Array)
            {
                clip.warnings.push_back("Unsupported property animation metadata retained for "+target);
                continue;
            }
            if(!propertyFields[2].count) continue;
            AnimationChannel channel;
            channel.target=target;channel.component=animationComponent(component);
            channel.property=reader.value(propertyFields[0]);channel.materialTarget=material;
            channel.rawPath=target+"/"+channel.component+"."+channel.property;
            channel.curves=readAnimationCurves(reader,propertyFields[2],1./fps,clip);
            for(const auto& curve:channel.curves)
                for(const auto& key:curve.keys)
                {
                    // Preserve the strictest lower bound when legacy duration is synthesized from keys
                    const double minimum=std::max(clip.duration-clip.durationTolerance,key.time-key.timeTolerance);
                    clip.duration=std::max(clip.duration,key.time);
                    clip.durationTolerance=std::max(0.,clip.duration-minimum);
                }
            clip.channels.push_back(std::move(channel));
        }
    }
    inline AnimationProject readProjectAnimation(const Bytes& bytes)
    {
        Reader reader(bytes);
        AnimationProject out;
        out.modern=isModernPrismaDocument(bytes);
        const bool legacy=isLegacyPrismaDocument(bytes);
        geometryRequire(out.modern || legacy,"Unrecognized animated project version");
        const auto root=reader.fields(reader.next(),32);
        geometryRequire(root.size()==(out.modern?5u:4u),"Unsupported animated project layout");
        const auto settings=reader.fields(root[0],32);
        if(settings.size()>2)
        {
            out.fps=animationNumber(reader,settings[2],1000.);
            geometryRequire(out.fps>0,"Invalid project frame rate");
        }
        if(settings.size()>4)
        {
            // The 0x2026 source uses INT32_MIN for an unset playback range.
            // Infer duration from actual key times instead of treating the sentinel as a frame.
            const bool explicitUnset=isLegacy2026PrismaDocument(bytes);
            const bool startUnset=explicitUnset && settings[3].type==Token::Integer &&
                reader.value(settings[3])=="-2147483648";
            const bool endUnset=explicitUnset && settings[4].type==Token::Integer &&
                reader.value(settings[4])=="-2147483648";
            out.startFrame=startUnset?0.:std::max(0.,animationNumber(reader,settings[3],10000000.));
            out.endFrame=endUnset?-1.:animationNumber(reader,settings[4],10000000.);
            out.endFrameTolerance=animationFloatTolerance(settings[4],out.endFrame);
        }
        if(legacy)
        {
            auto& clip=out.legacyClip;
            clip.id="legacy-project";clip.name="Prisma3D project animation";
            clip.duration=std::max(0.,out.endFrame/out.fps);
            if(out.endFrame>=0) clip.durationTolerance=out.endFrameTolerance/out.fps;
            geometryRequire(std::isfinite(clip.duration) && std::isfinite(clip.durationTolerance),"Invalid normalized animation duration");
            for(const auto& node:reader.fields(root[1],100000))
            {
                const auto fields=reader.fields(node,32);
                geometryRequire(fields.size()>=3,"Invalid animated node record");
                const auto target=reader.value(fields[0]);
                for(const auto& component:reader.fields(fields[2],1024))
                {
                    const auto data=reader.fields(component,32);
                    geometryRequire(data.size()>=2,"Invalid animated component record");
                    readLegacyPropertyAnimation(reader,data[1],target,reader.value(data[0]),false,out.fps,clip);
                }
            }
            for(const auto& material:reader.fields(root[2],10000))
            {
                const auto fields=reader.fields(material,32);
                geometryRequire(fields.size()>=3,"Invalid animated material record");
                readLegacyPropertyAnimation(reader,fields[2],reader.value(fields[0]),"default",true,out.fps,clip);
            }
            if(clip.duplicateKeys) clip.warnings.push_back("Duplicate key times were resolved using the final source key");
        }
        else
        {
            for(const auto& group:reader.fields(root[3],10000))
            {
                const auto fields=reader.fields(group,8);
                geometryRequire(fields.size()>=2,"Invalid animation placement group");
                const auto owner=reader.value(fields[0]);
                const std::string paths=fields.size()>2?reader.json(fields[2]):"[]";
                for(const auto& reference:reader.fields(fields[1],10000))
                {
                    geometryRequire(out.placements.size()<10000,"Animation placement budget exceeded");
                    const auto data=reader.fields(reference,32);
                    // Modern projects in Prisma3D B5/B6 use 14 fields (no last
                    // optional timing value); earlier 8218 exports use 15.
                    geometryRequire(data.size()==14 || data.size()==15,"Unsupported animation placement layout");
                    ClipPlacement placement;
                    placement.owner=owner;placement.clip=reader.value(data[0]);placement.name=reader.value(data[1]);
                    geometryRequire(!placement.owner.empty() && !placement.clip.empty(),"Missing clip placement ID");
                    placement.rawJson=reader.json(reference);placement.pathPointsJson=paths;
                    const std::array<unsigned,7> indices={2,3,4,5,8,10,13};
                    for(std::size_t i=0;i<indices.size();++i) placement.rawTiming[i]=animationNumber(reader,data[indices[i]],10000000.);
                    placement.rawTiming[7]=data.size()==15 ? animationNumber(reader,data[14],10000000.) : 0.;
                    placement.duration=placement.rawTiming[2];
                    placement.durationTolerance=animationFloatTolerance(data[4],placement.duration);
                    geometryRequire(placement.duration>=0,"Invalid clip placement duration");
                    // Offset, speed, looping and blending meanings are not established by the samples
                    placement.commonTiming=placement.rawTiming[0]==0 && placement.rawTiming[1]==0 &&
                        placement.rawTiming[3]==0 && placement.rawTiming[4]==0 && placement.rawTiming[5]==0 &&
                        placement.rawTiming[6]==1;
                    if(!placement.commonTiming)
                        out.warnings.push_back("Clip "+placement.clip+" has unverified placement modifiers; source/global key times are imported and the full reference is preserved");
                    if(data[6].type!=Token::Nil)
                        for(const auto& tag:reader.fields(data[6],1024))
                        {
                            const auto tagFields=reader.fields(tag,16);
                            geometryRequire(tagFields.size()>=2,"Invalid clip tag");
                            placement.tags[reader.value(tagFields[0])]=properties(reader,tagFields[1]);
                        }
                    out.placements.push_back(std::move(placement));
                }
            }
        }
        // Legacy projects may have additional valid records following the root
        while(!reader.done()) reader.next();
        return out;
    }

    inline double animationBezier(double a,double b,double c,double d,double t)
    {
        const double u=1-t;
        return u*u*u*a+3*u*u*t*b+3*u*t*t*c+t*t*t*d;
    }
    inline double animationTimeTolerance(const AnimationKey& key,double duration)
    {
        // Retain the small existing boundary tolerance, but account for source precision
        // Long float32 timelines can lose more than 0.00001 seconds in a single timestamp
        // Neighboring key windows must not overlap
        return std::min(duration*0.5,std::max(std::min(0.00001,duration*0.0001),key.timeTolerance));
    }
    inline double evaluateCurve(const AnimationCurve& curve,double time,double fallback=0)
    {
        geometryRequire(std::isfinite(time),"Invalid animation evaluation time");
        const auto& keys=curve.keys;
        if(keys.empty()) return fallback;
        if(keys.size()==1) return keys[0].value;
        const double first=keys.front().time,last=keys.back().time,span=last-first;
        if(time<first || time>last)
        {
            // Recognize the intended endpoint frame before wrap mode can move it to the other end
            const auto& endpoint=time<first?keys.front():keys.back();
            const double duration=time<first?keys[1].time-first:last-keys[keys.size()-2].time;
            // Outside the curve, use only source precision and arithmetic roundoff, not the interior heuristic
            const double roundoff=4*std::numeric_limits<double>::epsilon()*std::max(std::abs(time),std::abs(endpoint.time));
            const double tolerance=std::min(duration*0.5,endpoint.timeTolerance+roundoff);
            if(std::abs(time-endpoint.time)<=tolerance) return endpoint.value;
            const int wrap=time<first?curve.preWrap:curve.postWrap;
            if(span>0 && (wrap==2 || wrap==4))
            {
                const double period=span*(wrap==4?2:1);
                double phase=std::fmod(time-first,period);
                if(phase<0) phase+=period;
                time=first+(wrap==4 && phase>span?period-phase:phase);
            }
            else return time<first?keys.front().value:keys.back().value;
        }
        if(time<=first) return keys.front().value;
        if(time>=last) return keys.back().value;
        const auto next=std::upper_bound(keys.begin(),keys.end(),time,[](double value,const auto& key){return value<key.time;});
        const auto& right=*next;
        const auto& left=*(next-1);
        const double duration=right.time-left.time;
        geometryRequire(duration>0,"Unordered animation keys");
        // A float32 source time can be just beyond its exact frame boundary
        if(right.time-time<=animationTimeTolerance(right,duration)) return right.value;
        if(time-left.time<=animationTimeTolerance(left,duration)) return left.value;
        if(std::isinf(left.outTangent) || std::isinf(right.inTangent)) return left.value;
        const double t=(time-left.time)/duration;
        double result;
        if((left.weightedMode&2u) || (right.weightedMode&1u))
        {
            const double outWeight=(left.weightedMode&2u)?left.outWeight:1./3.;
            const double inWeight=(right.weightedMode&1u)?right.inWeight:1./3.;
            geometryRequire(outWeight>=0 && outWeight<=1 && inWeight>=0 && inWeight<=1,"Invalid weighted curve");
            // Invert the monotone Bezier time component before evaluating its value
            double lo=0,hi=1;
            for(unsigned iteration=0;iteration<56;++iteration)
            {
                const double mid=(lo+hi)*0.5;
                if(animationBezier(0,outWeight,1-inWeight,1,mid)<t) lo=mid;else hi=mid;
            }
            result=animationBezier(left.value,left.value+left.outTangent*duration*outWeight,
                right.value-right.inTangent*duration*inWeight,right.value,(lo+hi)*0.5);
        }
        else
        {
            const double t2=t*t,t3=t2*t;
            result=(2*t3-3*t2+1)*left.value+(t3-2*t2+t)*duration*left.outTangent+
                (-2*t3+3*t2)*right.value+(t3-t2)*duration*right.inTangent;
        }
        geometryRequire(std::isfinite(result),"Non-finite animation result");
        return result;
    }
    inline std::vector<double> evaluateChannel(const AnimationChannel& channel,double time)
    {
        std::vector<double> values;values.reserve(channel.curves.size());
        for(const auto& curve:channel.curves) values.push_back(evaluateCurve(curve,time));
        return values;
    }
    inline std::vector<PlacedAnimation> primary(const AnimationProject& project,const std::map<std::string,AnimationClip>& clips,
        std::vector<std::string>* warnings=nullptr)
    {
        if(!project.modern) return {{&project.legacyClip,nullptr}};
        std::vector<PlacedAnimation> result;
        std::set<std::string> seen;
        for(const auto& placement:project.placements)
        {
            const auto it=clips.find(placement.clip);
            if(it==clips.end())
            {
                if(warnings) warnings->push_back("Missing referenced animation clip: "+placement.clip);
                continue;
            }
            // Keep every reference; the caller can resolve track order and repeated/overlapping clips
            if(!seen.insert(placement.clip).second && warnings)
                warnings->push_back("Repeated clip placement uses source/global key times: "+placement.clip);
            result.push_back({&it->second,&placement});
        }
        return result;
    }
}
