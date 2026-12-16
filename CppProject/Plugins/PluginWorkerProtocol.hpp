#pragma once
#include "PluginRuntime.hpp"
#include <iomanip>
namespace MotionForge::PluginWorker {
using namespace PluginRuntime;
constexpr size_t MaxMessage=128*1024;
inline std::string request(const std::string& action,const Context& context){
 check(key(action)&&context.size()<=MaxInputs,"Invalid native worker request");
 std::ostringstream out;out.imbue(std::locale::classic());out<<std::setprecision(17)<<"MFW1\naction "<<action<<"\n";
 for(auto& [k,v]:context){check(key(k),"Invalid context key");out<<"context "<<k<<" "<<finite(v)<<"\n";}
 out<<"end\n";return out.str();
}
inline Output response(const std::string& bytes){
 check(bytes.size()<=MaxMessage,"Native worker output too large");std::istringstream input(bytes);input.imbue(std::locale::classic());std::string line;
 auto read=[&](){if(!std::getline(input,line))return false;if(!line.empty()&&line.back()=='\r')line.pop_back();return true;};
 check(read()&&line=="MFW1","Invalid native worker protocol");Output out;bool end=false;
 while(read()){
  if(line=="end"){end=true;break;}
  std::istringstream row(line);std::string op,k,v,extra;row>>op;
  if(op=="field"){check(bool(row>>k>>v)&&!(row>>extra)&&key(k)&&out.fields.size()<MaxFields&&out.fields.emplace(k,number(v)).second,"Invalid worker field");}
  else if(op=="frame"){std::vector<double> f;while(row>>v){check(f.size()<17,"Native frame width");f.push_back(number(v));}check(f.size()>=2&&out.frames.size()<MaxFrames,"Invalid worker frame");out.frames.push_back(std::move(f));}
  else if(op=="report"){check(!out.reported&&bool(row>>v)&&!(row>>extra),"Invalid worker report");out.reported=true;out.report=number(v);}
  else throw std::runtime_error("Unknown native worker response");
 }
 check(end&&!read(),"Incomplete or trailing native worker output");return out;
}
}
