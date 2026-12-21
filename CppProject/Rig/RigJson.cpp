#include "RigJson.hpp"
#include "RigCore.hpp"
#include "../SecondaryMotion/SecondaryMotion.hpp"
#include "../ShaderSystem/ShaderMaterial.hpp"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace MotionForge::Rig
{
namespace
{
void require(bool good,const char* message){if(!good)throw std::invalid_argument(message);}
double scalar(const QJsonValue& v,const char* name){
 require(v.isDouble(),"Expected numeric field");
 double d=v.toDouble();require(std::isfinite(d),name);return d;
}
double field(const QJsonObject& o,const char* key,double fallback){
 QString name=QString::fromLatin1(key);
 return o.contains(name)?scalar(o.value(name),key):fallback;
}
int index(const QJsonValue& v,int limit,const char* name){
 double d=scalar(v,name);
 require(d>=0&&d<limit&&std::floor(d)==d,name);
 return static_cast<int>(d);
}
Vec3 vec(const QJsonValue& value){
 require(value.isArray()&&value.toArray().size()==3,"Expected a three-number vector");
 auto a=value.toArray();
 return {scalar(a[0],"Nonfinite X"),scalar(a[1],"Nonfinite Y"),scalar(a[2],"Nonfinite Z")};
}
QJsonArray vecJson(Vec3 v){return {v.x,v.y,v.z};}
Quat quaternion(const QJsonValue& value){
 require(value.isArray()&&value.toArray().size()==4,"Expected [w,x,y,z] rotation");
 auto a=value.toArray();
 return normalized({scalar(a[0],"Invalid quaternion"),scalar(a[1],"Invalid quaternion"),
  scalar(a[2],"Invalid quaternion"),scalar(a[3],"Invalid quaternion")});
}
QJsonArray quatJson(Quat q){return {q.w,q.x,q.y,q.z};}
QByteArray error(const QString& msg){
 return QJsonDocument(QJsonObject{{"ok",false},{"error",msg}}).toJson(QJsonDocument::Compact);
}
QJsonObject read(const QJsonValue& v){
 require(v.isObject(),"Expected JSON object");return v.toObject();
}
QJsonArray array(const QJsonValue& v){
 require(v.isArray(),"Expected JSON array");return v.toArray();
}
std::vector<Bone> bones(const QJsonValue& v){
 QJsonArray a=array(v);
 require(!a.isEmpty()&&a.size()<=4096,"Rig must contain 1..4096 bones");
 std::vector<Bone> out;out.reserve(a.size());
 for(const QJsonValue& value:a){
  QJsonObject b=read(value);
  require(b.value("id").isString(),"Bone ID must be a string");
  QString id=b.value("id").toString();
  require(!id.isEmpty()&&id.size()<=256,"Invalid bone ID");
  double parentValue=field(b,"parent",-1);
  require(parentValue>=-1&&parentValue<a.size()&&std::floor(parentValue)==parentValue,"Invalid parent");
  Bone bone{id.toStdString(),static_cast<int>(parentValue),
   b.contains("translation")?vec(b.value("translation")):Vec3{},
   b.contains("rotation")?quaternion(b.value("rotation")):Quat{}};
  out.push_back(std::move(bone));
 }
 forward(out);
 return out;
}
std::vector<Influence> weights(const QJsonValue& v,std::size_t count){
 QJsonArray a=array(v);
 require(a.size()>=1&&a.size()<=4,"Skin requires 1..4 influences per vertex");
 std::vector<Influence> output;
 for(const QJsonValue& e:a){
  QJsonObject o=read(e);
  output.push_back({static_cast<std::size_t>(index(o.value("bone"),static_cast<int>(count),"Invalid bone index")),
   scalar(o.value("weight"),"Invalid weight")});
 }
 double sum=0;
 for(auto w:output)sum+=w.weight;
 require(sum>1e-12&&std::isfinite(sum),"Zero or invalid skin weights");
 // paint() validates duplicates and normalizes without adding a new influence.
 paint(output,output.front().bone,0);
 return output;
}
QJsonArray weightsJson(const std::vector<Influence>& values){
 QJsonArray a;
 for(auto w:values)a.append(QJsonObject{{"bone",static_cast<int>(w.bone)},{"weight",w.weight}});
 return a;
}
QJsonArray poseJson(const Pose& p){
 QJsonArray out;
 for(std::size_t i=0;i<p.positions.size();++i)
  out.append(QJsonObject{{"position",vecJson(p.positions[i])},{"rotation",quatJson(p.rotations[i])}});
 return out;
}
QJsonObject solve(const QJsonObject& request){
 QString op=request.value("op").toString();
 QJsonObject response{{"ok",true},{"op",op}};
 if(op=="ik_matrix_chain"){
  const auto input=array(request.value("joints"));
  require(input.size()>=2&&input.size()<=32,"Rigid chain requires 2–32 joints");
  std::vector<Bone> chain;std::vector<std::size_t> indices;std::vector<double> limits;
  for(int i=0;i<input.size();++i){
   const auto joint=read(input[i]);const auto basis=array(joint.value("basis"));
   require(basis.size()==3,"Expected a three-column rotation basis");
   chain.push_back({std::to_string(i),i-1,vec(joint.value("position")),basisRotation({vec(basis[0]),vec(basis[1]),vec(basis[2])})});
   indices.push_back(static_cast<std::size_t>(i));
   limits.push_back(field(joint,"limitDegrees",180));
  }
  const bool withPole=request.contains("pole");
  const auto target=vec(request.value("target"));
  const auto result=inverseRig(chain,indices,target,field(request,"blend",1),
      withPole?vec(request.value("pole")):Vec3{},withPole,128,limits);
  QJsonArray matrices;
  for(const auto& bone:result){QJsonArray basis;for(auto column:rotationBasis(bone.rotation))basis.append(vecJson(column));matrices.append(basis);}
  response.insert("bases",matrices);
  response.insert("tipError",norm(forward(result).positions.back()-target));
  return response;
 }
 if(op=="fk"||op=="ik"||op=="auto_weights"){
  auto b=bones(request.value("bones"));
  if(op=="fk"){response.insert("pose",poseJson(forward(b)));return response;}
  if(op=="ik"){
   auto in=array(request.value("chain"));
   require(in.size()>=2&&in.size()<=128,"Invalid IK chain");
   std::vector<std::size_t> chain;chain.reserve(in.size());
   for(auto entry:in)chain.push_back(static_cast<std::size_t>(index(entry,static_cast<int>(b.size()),"Bad IK bone index")));
   bool withPole=request.contains("pole");
   double iterationCount=field(request,"iterations",32);
   require(iterationCount>=1&&iterationCount<=256&&std::floor(iterationCount)==iterationCount,
       "IK iterations must be an integer between 1 and 256");
   auto solved=inverseRig(b,chain,vec(request.value("target")),field(request,"blend",1),
       withPole?vec(request.value("pole")):Vec3{},withPole,
       static_cast<int>(iterationCount));
   QJsonArray locals;
   for(const auto& bone:solved)locals.append(quatJson(bone.rotation));
   response.insert("rotations",locals);
   response.insert("pose",poseJson(forward(solved)));
   return response;
  }
  QJsonArray vertices=array(request.value("vertices"));
  require(!vertices.isEmpty()&&vertices.size()<=4096,"Auto-weight vertex limit is 4096");
  QJsonArray output;
  for(auto point:vertices)output.append(weightsJson(automaticWeights(vec(point),b)));
  response.insert("weights",output);
  return response;
 }
 if(op=="paint"){
  double strength=field(request,"strength",.5);
  std::size_t bone=static_cast<std::size_t>(index(request.value("bone"),4096,"Invalid paint bone"));
  std::vector<Influence> w=weights(request.value("weights"),4096);
  QString mode=request.value("mode").toString("add");
  if(mode=="add")paint(w,bone,strength);
  else if(mode=="erase")erase(w,bone,strength);
  else require(false,"Paint mode must be add or erase");
  response.insert("weights",weightsJson(w));
  return response;
 }
 if(op=="shader"){
  using namespace MotionForge::Shaders;
  QString preset=request.value("preset").toString("vanilla");
  Material m;
  if(preset=="vanilla")m=vanilla();
  else if(preset=="smooth")m=smooth();
  else if(preset=="stylized")m=stylized();
  else require(false,"Unknown shader preset");
  m.roughness=field(request,"roughness",m.roughness);
  m.metallic=field(request,"metallic",m.metallic);
  m.emission=field(request,"emission",m.emission);
  m.normalStrength=field(request,"normalStrength",m.normalStrength);
  m.opacity=field(request,"opacity",m.opacity);
  if(request.contains("doubleSided")){
   require(request.value("doubleSided").isBool(),"doubleSided must be a boolean");
   m.doubleSided=request.value("doubleSided").toBool();
  }
  validate(m);
  response.insert("material",QJsonObject{{"preset",preset},{"roughness",m.roughness},
   {"metallic",m.metallic},{"emission",m.emission},{"normalStrength",m.normalStrength},
   {"opacity",m.opacity},{"doubleSided",m.doubleSided}});
  return response;
 }
 if(op=="secondary"){
  namespace S=MotionForge::SecondaryMotion;
  S::Scene scene;
  QJsonArray particles=array(request.value("particles"));
  require(!particles.isEmpty()&&particles.size()<=4096,"Particle count is invalid");
  for(auto entry:particles){
   QJsonObject p=read(entry);
   S::Particle part;
   part.position=vec(p.value("position"));
   part.previous=p.contains("previous")?vec(p.value("previous")):part.position;
   part.inverseMass=field(p,"inverseMass",1);
   if(p.contains("pinned")){
    require(p.value("pinned").isBool(),"Pinned must be boolean");
    part.pinned=p.value("pinned").toBool();
   }
   scene.particles.push_back(part);
  }
  const int n=static_cast<int>(scene.particles.size());
  auto readLinks=[&](const char* name,bool bend){
   if(!request.contains(QString::fromLatin1(name)))return;
   QJsonArray entries=array(request.value(QString::fromLatin1(name)));
   require(entries.size()<=16384,"Link count exceeded");
   for(auto item:entries){
    QJsonObject l=read(item);
    std::size_t a=static_cast<std::size_t>(index(l.value("a"),n,"Invalid link A"));
    std::size_t b=static_cast<std::size_t>(index(l.value("b"),n,"Invalid link B"));
    double length=field(l,"rest",1);
    double stiffness=field(l,"stiffness",bend?.25:1);
    if(bend)scene.bends.push_back({a,b,length,stiffness});
    else scene.links.push_back({a,b,length,stiffness});
   }
  };
  readLinks("links",false);readLinks("bends",true);
  if(request.contains("colliders")){
   auto arr=array(request.value("colliders"));
   require(arr.size()<=256,"Too many colliders");
   for(auto item:arr){
    auto o=read(item);scene.colliders.push_back({vec(o.value("center")),field(o,"radius",1)});
   }
  }
  if(request.contains("settings")){
   auto o=read(request.value("settings"));
   if(o.contains("gravity"))scene.settings.gravity=vec(o.value("gravity"));
   if(o.contains("wind"))scene.settings.wind=vec(o.value("wind"));
   scene.settings.fps=field(o,"fps",scene.settings.fps);
   scene.settings.damping=field(o,"damping",scene.settings.damping);
   scene.settings.floorZ=field(o,"floorZ",scene.settings.floorZ);
   if(o.contains("floor")){
    require(o.value("floor").isBool(),"floor must be boolean");
    scene.settings.floor=o.value("floor").toBool();
   }
   double substeps=field(o,"stepsPerFrame",scene.settings.stepsPerFrame);
   double iterations=field(o,"iterations",scene.settings.iterations);
   require(substeps>=1&&substeps<=64&&std::floor(substeps)==substeps
    &&iterations>=1&&iterations<=64&&std::floor(iterations)==iterations,"Invalid iteration count");
   scene.settings.stepsPerFrame=static_cast<unsigned>(substeps);
   scene.settings.iterations=static_cast<unsigned>(iterations);
  }
  double frames=field(request,"frames",30);
  require(frames>=0&&frames<=1800&&std::floor(frames)==frames,"Invalid secondary bake frame count");
  std::vector<std::vector<Vec3>> anchors;
  if(request.contains("anchors")){
   auto fa=array(request.value("anchors"));
   require(fa.size()==static_cast<int>(frames)+1,"Anchor frame count mismatch");
   anchors.reserve(fa.size());
   for(auto frame:fa){
    auto pa=array(frame);
    require(pa.size()==n,"Anchor particle count mismatch");
    std::vector<Vec3> row;row.reserve(n);
    for(auto item:pa)row.push_back(vec(item));
    anchors.push_back(std::move(row));
   }
  }
  auto result=S::bakeAnchored(std::move(scene),static_cast<unsigned>(frames),anchors);
  QJsonArray frameData;
  for(const auto& frame:result){
   QJsonArray positions;
   for(Vec3 p:frame)positions.append(vecJson(p));
   frameData.append(positions);
  }
  response.insert("frames",frameData);
  return response;
 }
 require(false,"Unknown rig operation");
 return response;
}
}
QByteArray evaluateJson(const QByteArray& input){
 if(input.size()>2*1024*1024)return error("Rig request exceeds 2 MiB");
 QJsonParseError parseError;
 QJsonDocument document=QJsonDocument::fromJson(input,&parseError);
 if(parseError.error!=QJsonParseError::NoError||!document.isObject())
  return error("Invalid rig JSON object");
 try{
  return QJsonDocument(solve(document.object())).toJson(QJsonDocument::Compact);
 }catch(const std::exception& e){
  return error(QString::fromUtf8(e.what()));
 }
}
}
