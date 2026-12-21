#include "../../CppProject/Rig/RigJson.hpp"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <cassert>
#include <cmath>
#include <iostream>
using MotionForge::Rig::evaluateJson;
static QJsonObject evaluate(const QByteArray& input){
 auto json=QJsonDocument::fromJson(evaluateJson(input));
 assert(json.isObject());return json.object();
}
static void success(const QByteArray& input){
 auto r=evaluate(input);
 if(r.value("ok")!=true){
  std::cerr<<r.value("error").toString().toStdString()<<"\n";
  assert(false);
 }
}
static void failure(const QByteArray& input){assert(evaluate(input).value("ok")==false);}
int main(){
 const QByteArray bones=R"("bones":[{"id":"root","parent":-1,"translation":[0,0,0]},{"id":"joint","parent":0,"translation":[1,0,0]},{"id":"end","parent":1,"translation":[1,0,0]}])";
 auto fk=evaluate("{\"op\":\"fk\","+bones+"}");
 assert(fk.value("ok")==true);
 assert(fk.value("pose").toArray().size()==3);
 auto ik=evaluate("{\"op\":\"ik\","+bones+R"(,"chain":[0,1,2],"target":[1,1,0],"blend":1,"pole":[0,0,2]})");
 assert(ik.value("ok")==true);
 auto pose=ik.value("pose").toArray(),world=pose[2].toObject().value("position").toArray();
 assert(std::hypot(world[0].toDouble()-1,world[1].toDouble()-1)<.01);
 assert(pose[1].toObject().value("position").toArray()[2].toDouble()>.1);
 success("{\"op\":\"ik\","+bones+R"(,"chain":[0,1,2],"target":[100,0,0]})");
 failure("{\"op\":\"ik\","+bones+R"(,"chain":[0,2],"target":[1,1,0]})");
 failure("{\"op\":\"ik\","+bones+R"(,"chain":[0,1,2],"target":[1,1,0],"iterations":1e300})");
 auto matrixSolve=evaluate(R"({"op":"ik_matrix_chain","joints":[{"position":[0,0,0],"basis":[[1,0,0],[0,1,0],[0,0,1]]},{"position":[1,0,0],"basis":[[1,0,0],[0,1,0],[0,0,1]]},{"position":[1,0,0],"basis":[[1,0,0],[0,1,0],[0,0,1]]},{"position":[1,0,0],"basis":[[1,0,0],[0,1,0],[0,0,1]]}],"target":[1.5,0,0],"pole":[0,0,3],"blend":1})");
 assert(matrixSolve.value("ok")==true&&matrixSolve.value("bases").toArray().size()==4&&matrixSolve.value("tipError").toDouble()<.01);
 failure(R"({"op":"ik_matrix_chain","joints":[{"position":[0,0,0],"basis":[[2,0,0],[0,1,0],[0,0,1]]},{"position":[1,0,0],"basis":[[1,0,0],[0,1,0],[0,0,1]]}],"target":[1,0,0]})");
 auto constrained=evaluate(R"({"op":"ik_matrix_chain","joints":[{"position":[0,0,0],"basis":[[1,0,0],[0,1,0],[0,0,1]],"limitDegrees":0},{"position":[1,0,0],"basis":[[1,0,0],[0,1,0],[0,0,1]],"limitDegrees":0}],"target":[0,1,0],"blend":1})");
 assert(constrained.value("ok")==true&&std::abs(constrained.value("tipError").toDouble()-std::sqrt(2.))<1e-8);
 failure(R"({"op":"ik_matrix_chain","joints":[{"position":[0,0,0],"basis":[[1,0,0],[0,1,0],[0,0,1]],"limitDegrees":181},{"position":[1,0,0],"basis":[[1,0,0],[0,1,0],[0,0,1]]}],"target":[0,1,0]})");
 auto weights=evaluate("{\"op\":\"auto_weights\","+bones+R"(,"vertices":[[0.8,0,0],[1.8,0,0]]})");
 assert(weights.value("ok")==true);
 assert(weights.value("weights").toArray().size()==2);
 success(R"({"op":"paint","weights":[{"bone":0,"weight":1}],"bone":1,"strength":0.5})");
 success(R"({"op":"paint","weights":[{"bone":0,"weight":0.5},{"bone":1,"weight":0.5}],"bone":0,"strength":0.3,"mode":"erase"})");
 failure(R"({"op":"paint","weights":[{"bone":0,"weight":1}],"bone":0,"strength":1,"mode":"erase"})");
 success(R"({"op":"shader","preset":"smooth","roughness":0.45,"metallic":0.2})");
 failure(R"({"op":"shader","preset":"smooth","metallic":9})");
 failure(R"({"op":"shader","preset":"injected"})");
 const QByteArray secondary=R"({"op":"secondary","frames":3,"particles":[{"position":[0,0,2],"pinned":true},{"position":[0,0,1]}],"links":[{"a":0,"b":1,"rest":1}],"settings":{"fps":30,"gravity":[0,0,-9.81],"wind":[1,0,0]}})";
 auto a=evaluate(secondary),b=evaluate(secondary);
 assert(a.value("ok")==true);
 assert(QJsonDocument(a).toJson()==QJsonDocument(b).toJson());
 assert(a.value("frames").toArray().size()==4);
 success(R"({"op":"secondary","frames":2,"particles":[{"position":[0,0,2],"pinned":true},{"position":[0,0,1]}],"links":[{"a":0,"b":1,"rest":1}],"bends":[{"a":0,"b":1,"rest":1,"stiffness":0.3}],"anchors":[[[0,0,2],[0,0,0]],[[1,0,2],[0,0,0]],[[2,0,2],[0,0,0]]]})");
 failure(R"({"op":"secondary","particles":[{"position":[0,0,0]}],"frames":-1})");
 failure(R"({"op":"secondary","particles":[{"position":[0,0,0]}],"frames":1801})");
 failure(R"({"op":"secondary","particles":[{"position":[0,0,0]}],"links":[{"a":1,"b":0}]})");
 failure(R"({"op":"fk","bones":[{"id":"r","parent":1,"translation":[0,0,0]}]})");
 failure(R"({"op":"unknown"})");failure("{invalid}");
 QByteArray giant(2097153,'x');failure(giant);
 std::cout<<"Rig JSON API: FK/IK/pole, weights, paint, materials, secondary bake and malformed inputs passed\n";
}
