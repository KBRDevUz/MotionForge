#pragma once
#include "PluginCatalog.hpp"
namespace MotionForge::Plugins {
namespace Kernel=MotionForge::PluginKernel;
inline Kernel::Range versionRange(const QJsonObject& o){
 exact(o,{"min","max"});auto lo=Kernel::version(string(o,"min",32).toStdString()),hi=Kernel::version(string(o,"max",32).toStdString());
 require(lo<hi,"Invalid empty version range");return {lo,hi};
}
inline std::vector<std::string> ids(const QJsonValue& value,const std::string& self){
 require(value.isArray()&&value.toArray().size()<=32,"Invalid plugin ID list");std::set<std::string> seen;std::vector<std::string> out;
 for(const auto v:value.toArray()){auto id=v.toString().toStdString();require(v.isString()&&Kernel::id(id)&&id!=self&&seen.insert(id).second,"Invalid duplicate/self plugin ID");out.push_back(id);}return out;
}
inline Kernel::Metadata platform(const QJsonValue& value,const QString& pluginId,const Package& package){
 require(value.isObject(),"Missing SDK 6 platform manifest");const auto o=value.toObject();exact(o,{"type","compatibility","dependencies","conflicts","load_after","permissions","providers","update_channel"});
 Kernel::Metadata m;auto self=pluginId.toStdString();m.type=string(o,"type",24).toStdString();m.channel=string(o,"update_channel",16).toStdString();
 require(m.type=="extension"||m.type=="system","Total conversion is not supported by this host");
 require(QStringList{"stable","beta","alpha","development"}.contains(QString::fromStdString(m.channel)),"Unknown update channel");
 auto c=o.value("compatibility").toObject();exact(c,{"application","api_min","api_max","allow_prerelease"});
 m.app=versionRange(c.value("application").toObject());
 m.apiMin=int(number(c,"api_min",6,999));m.apiMax=int(number(c,"api_max",6,999));
 require(c.value("api_min").toDouble()==m.apiMin&&c.value("api_max").toDouble()==m.apiMax&&m.apiMin<=6&&m.apiMax>=6&&c.value("allow_prerelease").isBool(),"Incompatible API range");
 m.allowPrerelease=c.value("allow_prerelease").toBool();
 require(o.value("dependencies").isArray()&&o.value("dependencies").toArray().size()<=32,"Invalid dependency list");
 std::set<std::string> dependencies;
 for(const auto& v:o.value("dependencies").toArray()){
  require(v.isObject(),"Invalid dependency");auto d=v.toObject();exact(d,{"id","range","optional"});
  auto id=string(d,"id",64).toStdString();require(Kernel::id(id)&&id!=self&&dependencies.insert(id).second&&d.value("optional").isBool(),"Invalid dependency identity");
  m.dependencies.push_back({id,versionRange(d.value("range").toObject()),d.value("optional").toBool()});
 }
 m.conflicts=ids(o.value("conflicts"),self);m.loadAfter=ids(o.value("load_after"),self);
 for(auto& i:m.conflicts)require(!dependencies.count(i),"Dependency also declared as conflict");
 std::set<std::string> targets;for(auto& a:package.runtime)targets.insert(a.target.toStdString());
 require(o.value("permissions").isArray()&&o.value("permissions").toArray().size()<=8,"Invalid permission list");
 for(auto v:o.value("permissions").toArray())require(v.isString()&&m.permissions.insert(v.toString().toStdString()).second,"Invalid duplicate permission");
 require(m.permissions==Kernel::permissions(targets),"Permission declarations must exactly match supported actions; no file, network or process access");
 require(o.value("providers").isArray()&&o.value("providers").toArray().size()<=8,"Invalid provider list");
 std::set<std::string> providerIds;
 for(auto v:o.value("providers").toArray()){
  require(v.isObject(),"Invalid provider");auto p=v.toObject();exact(p,{"id","service","action","priority"});
  Kernel::Provider r{string(p,"id",48).toStdString(),string(p,"service",48).toStdString(),string(p,"action",48).toStdString(),int(number(p,"priority",-100,100))};
  require(match(QString::fromStdString(r.id),R"(^[a-z][a-z0-9-]{1,47}$)")&&providerIds.insert(r.id).second&&p.value("priority").toDouble()==r.priority,"Invalid provider identity/priority");
  auto target=Kernel::target(r.service);require(!target.empty()&&std::any_of(package.runtime.begin(),package.runtime.end(),[&](const RuntimeAction& a){return a.id.toStdString()==r.action&&a.target.toStdString()==target;}),"Provider references an unsupported service or missing action");
  m.providers.push_back(r);
 }
 require((m.type=="system")==!m.providers.empty(),"System plugins must provide at least one supported service; extensions cannot register providers");
 if(targets.count("render-output"))require(std::any_of(m.providers.begin(),m.providers.end(),[](auto& p){return p.service=="render.output";}),"Native render output requires registered provider");
 return m;
}
}
