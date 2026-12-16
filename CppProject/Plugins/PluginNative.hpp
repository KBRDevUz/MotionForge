#pragma once
#include "PluginPlatform.hpp"
#include "PluginArchive.hpp"
#include "PluginWorkspace.hpp"
#include "PluginWorkerProtocol.hpp"
namespace MotionForge::Plugins {
constexpr int MaxNativePackage=int(PluginArchive::MaxArchive);
struct NativePackage {QJsonObject manifest;QString fingerprint;Package data;};
bool nativeSignature(const QByteArray& pub,const QByteArray& payload,const QByteArray& signature);
PluginRuntime::Output runNativeWorker(const QByteArray& archive,const RuntimeAction& action,const PluginRuntime::Context& context);
inline QByteArray array(std::string_view b){return QByteArray(b.data(),int(b.size()));}
inline QJsonObject parseNativeJson(const QByteArray& b){QJsonParseError e;auto d=QJsonDocument::fromJson(b,&e);require(e.error==QJsonParseError::NoError&&d.isObject(),"Invalid native package JSON");return d.object();}
inline QString digest(const QByteArray& b){return QString::fromLatin1(QCryptographicHash::hash(b,QCryptographicHash::Sha256).toHex());}
inline NativePackage nativePackage(const QByteArray& bytes,const Entry* expected=nullptr){
 const auto files=PluginArchive::parse(std::string_view(bytes.constData(),size_t(bytes.size())));
 auto m=parseNativeJson(array(files.at("manifest.json")));const int api=m.value("api_version").toInt();exact(m,{"schema","api_version","kind","id","version","name","author","description","capabilities","runtime","actions","platform"});
 require((api==5||api==6)&&m.value("schema").toDouble()==api&&m.value("api_version").toDouble()==api&&(api==6||!m.contains("platform"))&&m.value("kind").toString()=="native-plugin","Invalid native manifest version");
 auto id=string(m,"id",64),version=string(m,"version",32);
 require(PluginKernel::id(id.toStdString())&&match(version,R"(^(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})$)"),"Invalid native package identity");
 string(m,"name",96);string(m,"author",96);string(m,"description",1024);
 auto r=m.value("runtime").toObject();exact(r,{"engine","entry","platform","protocol"});
 const auto engine=r.value("engine").toString(),entry=r.value("entry").toString();
 require(((engine=="native-worker-v1"&&entry=="binaries/plugin.exe")||(engine=="native-dll-v1"&&entry=="binaries/plugin.dll"))&&r.value("platform").toString()=="windows-x64"&&r.value("protocol").toDouble()==1&&files.count(entry.toStdString()),"Unsupported or missing native runtime");
 const auto caps=capabilities(m.value("capabilities"));QSet<QString> ids,used;Package p;
 auto actions=m.value("actions").toArray();require(m.value("actions").isArray()&&!actions.isEmpty()&&actions.size()<=MaxCommands,"Invalid native action count");
 for(auto v:actions){require(v.isObject(),"Invalid native action");auto a=actionMetadata(v.toObject(),true,api>=6);require(!ids.contains(a.id),"Duplicate native action");ids.insert(a.id);used.insert(a.target);p.runtime.append(a);}
 require(used==caps,"Native capabilities mismatch");
 if(api==6)p.platform=platform(m.value("platform"),id,p);
 auto s=parseNativeJson(array(files.at("signature.mf")));exact(s,{"schema","algorithm","public_key","payload","signature"});
 auto key=string(s,"public_key",128),sig=string(s,"signature",128);
 require(s.value("schema").toDouble()==1&&s.value("algorithm").toString()=="ECDSA-P256-SHA256"&&match(key,"^[a-f0-9]{128}$")&&match(sig,"^[a-f0-9]{128}$"),"Invalid signature envelope");
 auto pub=QByteArray::fromHex(key.toLatin1());auto encoded=string(s,"payload",262144).toLatin1(),payload=QByteArray::fromBase64(encoded);
 require(payload.toBase64()==encoded&&nativeSignature(pub,payload,QByteArray::fromHex(sig.toLatin1())),"Native publisher signature invalid or unsupported");
 auto signedData=parseNativeJson(payload);exact(signedData,{"schema","id","version","files"});auto signedFiles=signedData.value("files").toArray();
 require(signedData.value("schema").toDouble()==1&&signedData.value("id").toString()==id&&signedData.value("version").toString()==version&&signedData.value("files").isArray()&&signedFiles.size()==int(files.size()-1),"Signature identity mismatch");
 int i=0;for(auto& [name,data]:files){if(name=="signature.mf")continue;auto f=signedFiles.at(i++).toObject();exact(f,{"path","size","sha256"});require(f.value("path").toString()==QString::fromStdString(name)&&f.value("size").toDouble()==double(data.size())&&f.value("sha256").toString()==digest(array(data)),"Signed package file mismatch");}
 if(files.count("ui/layouts/workspace.json")){
  const auto& layout=files.at("ui/layouts/workspace.json");
  require(api==6&&layout.size()<=32768,"Workspace UI requires SDK 6 and at most 32 KiB");
  p.workspace=workspaceLayout(parseNativeJson(array(layout)),p.runtime);
 }
 auto fingerprint=digest(pub);
 if(expected)require(expected->native()&&expected->api==api&&(api!=6||expected->channel==QString::fromStdString(p.platform.channel))&&expected->id==id&&expected->version==version&&expected->publisherKey==fingerprint&&expected->sha==digest(bytes)&&expected->permissions==caps&&expected->name==m.value("name").toString()&&expected->author==m.value("author").toString()&&expected->description==m.value("description").toString(),"Package does not match registry or pinned publisher");
 return {m,fingerprint,std::move(p)};
}
}
