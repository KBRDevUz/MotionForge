#pragma once
#include "TrackBake.hpp"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

namespace MotionForge::SecondaryMotion
{
inline double number(const QJsonObject& object,const char* key,double min,double max){
    const auto value=object.value(QLatin1String(key));
    const auto n=value.toDouble();
    Rig::check(value.isDouble()&&std::isfinite(n)&&n>=min&&n<=max,"Invalid secondary motion numeric setting");
    return n;
}
inline unsigned integer(const QJsonObject& object,const char* key,unsigned min,unsigned max){
    const auto n=number(object,key,min,max);
    Rig::check(std::floor(n)==n,"Expected integer secondary motion setting");
    return static_cast<unsigned>(n);
}
inline bool boolean(const QJsonObject& object,const char* key){
    const auto value=object.value(QLatin1String(key));
    Rig::check(value.isBool(),"Invalid secondary motion toggle");
    return value.toBool();
}
inline Vec3 vector(const QJsonValue& value,double extent=1.6e7){
    const auto row=value.toArray();
    Rig::check(value.isArray()&&row.size()==3,"Invalid secondary motion vector");
    for(const auto entry:row)Rig::check(entry.isDouble()&&std::isfinite(entry.toDouble())&&std::abs(entry.toDouble())<=extent,"Invalid secondary motion vector component");
    return {row[0].toDouble(),row[1].toDouble(),row[2].toDouble()};
}
inline QJsonArray jsonVector(Vec3 v){return {v.x,v.y,v.z};}
inline TrackOptions readOptions(const QJsonObject& config,double fps,double units){
    TrackOptions out;
    const auto mode=config.value("mode").toString();
    Rig::check(mode=="chain"||mode=="hair"||mode=="cloth","Unknown secondary motion type");
    out.mode=mode=="cloth"?TrackMode::Cloth:mode=="hair"?TrackMode::Hair:TrackMode::Chain;
    out.columns=integer(config,"columns",1,16);out.frames=integer(config,"frames",1,900);
    out.stiffness=number(config,"stiffness",0,1);out.bending=number(config,"bend",0,1);
    out.settings.fps=fps;out.settings.gravity={0,0,-9.81*units*number(config,"gravity",0,5)};
    out.settings.wind=vector(config.value("wind"),100)*units;
    out.settings.damping=number(config,"damping",0,1);
    out.settings.iterations=integer(config,"iterations",2,20);
    out.settings.stepsPerFrame=integer(config,"substeps",1,16);
    out.settings.floor=boolean(config,"ground");
    out.settings.particleRadius=number(config,"thickness",0,4)*units;
    out.settings.contactFriction=number(config,"friction",0,1);
    // Older configurations did not have a self-collision option.
    out.settings.selfCollision=config.contains("selfCollision")&&boolean(config,"selfCollision");
    return out;
}
inline QString bakeTrackJson(const QString& request)
{
    const auto result=[](QJsonObject object){return QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact));};
    try
    {
        Rig::check(request.size()<=2*1024*1024,"Secondary motion request exceeds size budget");
        const auto doc=QJsonDocument::fromJson(request.toUtf8());
        Rig::check(doc.isObject(),"Malformed secondary motion request");
        const auto root=doc.object();const auto config=root.value("config").toObject();
        const auto fps=number(root,"fps",1,240),units=number(root,"units",.01,1024);
        const auto options=readOptions(config,fps,units);
        const auto points=root.value("positions").toArray();
        const auto fixed=pinnedCount(options,static_cast<std::size_t>(points.size()));
        std::vector<Vec3> positions;positions.reserve(points.size());
        for(const auto p:points)positions.push_back(vector(p));
        const auto frames=root.value("anchors").toArray();
        Rig::check(frames.size()==static_cast<int>(options.frames+1),"Timeline anchor frame count mismatch");
        std::vector<std::vector<Vec3>> anchors;anchors.reserve(frames.size());
        for(const auto frame:frames){
            const auto list=frame.toArray();Rig::check(list.size()==static_cast<int>(fixed),"Invalid timeline anchor count");
            std::vector<Vec3> current;current.reserve(fixed);
            for(const auto point:list)current.push_back(vector(point));
            anchors.push_back(std::move(current));
        }
        const auto colliders=root.value("boxes").toArray();
        Rig::check(colliders.size()<=64,"Too many static collision proxies");
        std::vector<Box> boxes;
        if(boolean(config,"collision"))for(const auto value:colliders){
            const auto box=value.toArray();Rig::check(box.size()==2,"Invalid static collider bounds");
            boxes.push_back({vector(box[0]),vector(box[1])});
        }
        BoxFrames movingBoxes;
        if(boolean(config,"collision")&&root.contains("movingBoxes")){
            const auto frames=root.value("movingBoxes").toArray();
            Rig::check(root.value("movingBoxes").isArray()&&frames.size()==static_cast<int>(options.frames+1),"Invalid moving collider samples");
            for(const auto frame:frames){
                Rig::check(frame.isArray()&&frame.toArray().size()<=64,"Invalid moving collider frame");
                std::vector<Box> samples;
                for(const auto value:frame.toArray()){const auto box=value.toArray();Rig::check(value.isArray()&&box.size()==2,"Invalid moving collider");samples.push_back({vector(box[0]),vector(box[1])});}
                movingBoxes.push_back(std::move(samples));
            }
        }
        const auto samples=bakeTracks(positions,options,anchors,boxes,movingBoxes);
        QJsonArray tracks;
        for(const auto& track:samples){QJsonArray rows;for(auto p:track)rows.append(jsonVector(p));tracks.append(rows);}
        return result({{"ok",true},{"fixed",static_cast<int>(fixed)},{"tracks",tracks}});
    }
    catch(const std::exception& e){return result({{"ok",false},{"error",QString::fromUtf8(e.what()).left(512)}});}
}
}
