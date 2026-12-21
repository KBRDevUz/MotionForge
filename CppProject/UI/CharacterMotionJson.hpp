#pragma once
#include "../Rig/CharacterMotion.hpp"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QString>

namespace MotionForge::CharacterMotion
{
inline bool validTarget(const QString& id){
    // Native save IDs are stable opaque identifiers, not filesystem paths.
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9_-]{1,128}$"));
    return re.match(id).hasMatch();
}
inline bool validRequest(const QJsonObject& motion,const QString& preset={}){
    if(!motion.value("target").isString()||!validTarget(motion.value("target").toString())||
       !motion.value("clip").isString()||!motion.value("frames").isDouble()||
       !motion.value("strength").isDouble())return false;
    const auto clip=motion.value("clip").toString();
    const double frames=motion.value("frames").toDouble(),strength=motion.value("strength").toDouble();
    if(!std::isfinite(frames)||frames!=std::floor(frames)||frames<4||frames>600||
       !std::isfinite(strength)||strength<=0||strength>1)return false;
    for(auto it=motion.begin();it!=motion.end();++it)
        if(it.key()!="target"&&it.key()!="clip"&&it.key()!="frames"&&it.key()!="strength"&&it.key()!="slot")return false;
    bool known=false;
    for(const auto& id:{"face-feminine","lapis-feminine","lapis-masculine","cat-ears"})
        if((preset.isEmpty()||preset==id)&&clipKnown(id,clip.toStdString()))known=true;
    if(!known)return false;
    if(clip=="mouth-slot"){
        const auto slot=motion.value("slot");
        if(!slot.isDouble()||slot.toDouble()!=std::floor(slot.toDouble())||slot.toDouble()<0||slot.toDouble()>15)return false;
    }else if(motion.contains("slot"))return false;
    return true;
}
inline QJsonObject jsonPlan(const QString& preset,const QJsonObject& request){
    if(!validRequest(request,preset))return {{"error","Invalid character motion action."}};
    const auto plan=makePlan(preset.toStdString(),request.value("clip").toString().toStdString(),request.value("frames").toInt(),
        request.value("strength").toDouble(),request.contains("slot")?request.value("slot").toInt():-1);
    if(!plan.error.empty())return {{"error",QString::fromStdString(plan.error)}};
    QJsonArray controls;
    for(const auto& track:plan.controls){
        QJsonArray samples;
        for(const auto& sample:track.samples)samples.append(QJsonObject{{"frame",sample.frame},{"value",sample.value},{"absolute",sample.absolute}});
        controls.append(QJsonObject{{"name",QString::fromStdString(track.control.name)},{"modelPart",track.control.modelPart},
            {"channel",QString::fromStdString(track.control.channel)},{"samples",samples}});
    }
    return {{"controls",controls}};
}
inline QJsonArray catalog(const QString& preset){
    QJsonArray result;
    for(const auto& clip:clips(preset.toStdString()))result.append(QJsonObject{{"id",clip.id},{"label",clip.label},
        {"description",clip.description},{"defaultFrames",clip.defaultFrames},{"mouthSlot",clip.mouthSlot}});
    return result;
}
}
