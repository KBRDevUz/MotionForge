#pragma once
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QFile>
#include <QHash>
#include <QSet>
#include <QStringList>
#include <cmath>
#include <algorithm>

namespace MotionForge::Import {
    // Only the observed Vexel 1.3.2 format 46 dialect is adapted. It uses
    // Continuation-era flat render settings, BG_* and old camera effect names.
    inline QString validateVexel(const QJsonObject& root)
    {
        if(root.value("format").toDouble()!=46 ||
           root.value("created_in").toString()!="Mine-imator Vexel Build v1.3.2")
            return "Unsupported Vexel project version.";
        if(!root.value("project").isObject()||!root.value("render").isObject()||
           !root.value("background").isObject()||!root.value("resources").isArray()||
           !root.value("templates").isArray()||!root.value("timelines").isArray())
            return "Vexel format 46 project tables are missing or invalid.";
        if(root.contains("environment")||root.value("render").toObject().contains("standard"))
            return "Unexpected newer project layout; no compatible adapter is available.";
        const QJsonObject project=root.value("project").toObject();
        for(const auto& field:{"video_width","video_height","tempo"}) {
            const auto n=project.value(field);
            const double max=QString(field)=="tempo"?240.:16384.;
            if(!n.isDouble()||!std::isfinite(n.toDouble())||n.toDouble()<1||n.toDouble()>max)
                return "Vexel project has invalid output dimensions or frame rate.";
        }
        const QSet<QString> templateTypes={"char","equipment","model","bodypart","modelpart","item","scenery","block","spblock","particles","text","cube","cone","cylinder","sphere","surface"};
        QSet<QString> timelineTypes=templateTypes;
        for(const auto& t:{"camera","cameraeffect","audio","pointlight","spotlight","background","folder"})timelineTypes.insert(t);
        const QSet<QString> resourceTypes={"pack","packunzipped","skin","downloadskin","model","itemsheet","fromworld","scenery","schematic","blocksheet","legacyblocksheet","sound","particlesheet","font","texture"};
        QSet<QString> ids,templates,tracks;
        QHash<QString,QString> parents;
        qint64 totalKeys=0;
        for(const auto& table:{"templates","resources","timelines"}) {
            const auto values=root.value(table).toArray();
            if(values.size()>10000)return "Vexel project exceeds the object budget.";
            const QString category=QString::fromLatin1(table);
            const auto& types=category=="templates"?templateTypes:category=="resources"?resourceTypes:timelineTypes;
            for(const auto& item:values) {
                if(!item.isObject())return "Invalid Vexel object record.";
                const auto obj=item.toObject();
                const auto id=obj.value("id").toString();
                if(id.isEmpty()||id.size()>128||ids.contains(id))return "Missing or duplicate Vexel object ID.";
                ids.insert(id);
                if(!types.contains(obj.value("type").toString()))
                    return "Unsupported Vexel "+category+" type: "+obj.value("type").toString().left(80);
                if(category=="templates")templates.insert(id);
                if(category=="timelines") {
                    tracks.insert(id);
                    const auto parent=obj.value("parent").toString();
                    if(parent.isEmpty())return "Invalid Vexel hierarchy.";
                    parents.insert(id,parent);
                    if(!obj.value("default_values").isObject()||!obj.value("keyframes").isObject())
                        return "Invalid Vexel timeline values or keyframes.";
                    const auto keyframes=obj.value("keyframes").toObject();
                    totalKeys+=keyframes.size();
                    if(totalKeys>200000)return "Vexel keyframe count exceeds the conversion budget.";
                    for(auto it=keyframes.begin();it!=keyframes.end();++it) {
                        bool ok=false; const int frame=it.key().toInt(&ok);
                        if(!ok||frame<0||frame>36000||QString::number(frame)!=it.key()||!it.value().isObject())
                            return "Invalid or unsupported Vexel keyframe position.";
                    }
                }
            }
        }
        // Bound the dense frame arrays allocated by the legacy editor even for sparse timelines.
        qint64 frameSlots=0;
        for(const auto& item:root.value("timelines").toArray()) {
            const auto obj=item.toObject();const auto id=obj.value("id").toString();
            const auto temp=obj.value("temp").toString();
            if(temp!="null"&&!templates.contains(temp))return "Missing Vexel timeline template.";
            int last=0;const auto keys=obj.value("keyframes").toObject();
            for(auto it=keys.begin();it!=keys.end();++it)last=std::max(last,it.key().toInt());
            frameSlots+=qint64(last)+1;
            if(frameSlots>4000000)return "Vexel frame range exceeds the conversion memory budget.";
            // Resolve parent references before the editor resets the currently loaded project.
            QSet<QString> visited;QString cursor=id;
            while(cursor!="root"&&cursor!="null"){
                if(!tracks.contains(cursor)||visited.contains(cursor)||visited.size()>512)
                    return "Unresolved or cyclic Vexel scene hierarchy.";
                visited.insert(cursor);cursor=parents.value(cursor);
            }
        }
        return {};
    }
    inline QString validateVexelFile(const QString& filename)
    {
        QFile f(filename);
        if(!f.open(QIODevice::ReadOnly)||f.size()<1||f.size()>64*1024*1024)
            return "Cannot read Vexel project within the import size limit.";
        QJsonParseError error;
        const auto doc=QJsonDocument::fromJson(f.readAll(),&error);
        if(error.error!=QJsonParseError::NoError||!doc.isObject())return "Invalid Vexel JSON document.";
        return validateVexel(doc.object());
    }
}
