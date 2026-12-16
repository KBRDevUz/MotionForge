#pragma once
#include "PluginCatalog.hpp"
namespace MotionForge::Plugins {
struct ProjectPin {QString version,sha;};
using ProjectProfile=QMap<QString,ProjectPin>;
inline ProjectProfile projectProfile(const QByteArray& raw)
{
    if(raw.isEmpty())return {};
    require(raw.size()<=32768,"Project plugin profile exceeds size limit");
    QJsonParseError error;const auto doc=QJsonDocument::fromJson(raw,&error);
    require(error.error==QJsonParseError::NoError&&doc.isObject(),"Invalid project plugin profile");
    const auto root=doc.object();exact(root,{"schema","plugins"});
    require(root.value("schema").toDouble()==1&&root.value("plugins").isArray(),"Invalid project plugin profile schema");
    auto rows=root.value("plugins").toArray();require(rows.size()<=128,"Project plugin limit exceeded");
    ProjectProfile out;
    for(const auto& value:rows){
        require(value.isObject(),"Invalid project plugin pin");const auto p=value.toObject();exact(p,{"id","version","sha256"});
        auto id=string(p,"id",64),ver=string(p,"version",32),sha=string(p,"sha256",64);
        require(match(id,R"(^[a-z][a-z0-9-]{1,30}\.[a-z][a-z0-9-]{1,30}$)")&&
                match(ver,R"(^(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})$)")&&
                match(sha,R"(^[a-f0-9]{64}$)")&&!out.contains(id),"Invalid or duplicate project plugin pin");
        out.insert(id,{ver,sha});
    }
    return out;
}
inline QByteArray serializeProjectProfile(const ProjectProfile& pins)
{
    require(pins.size()<=128,"Project plugin limit exceeded");
    QJsonArray rows;
    for(auto it=pins.constBegin();it!=pins.constEnd();++it)rows.append(QJsonObject{{"id",it.key()},{"version",it.value().version},{"sha256",it.value().sha}});
    return QJsonDocument(QJsonObject{{"schema",1},{"plugins",rows}}).toJson(QJsonDocument::Compact);
}
inline bool projectAllows(const ProjectProfile& pins,const Entry& entry)
{
    const auto it=pins.constFind(entry.id);
    return it!=pins.constEnd() && it.value().version==entry.version && it.value().sha==entry.sha;
}
}
