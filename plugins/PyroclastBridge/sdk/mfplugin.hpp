#pragma once
#include <iostream>
#include <iomanip>
#include <map>
#include <string>
#include <sstream>
#include <vector>
#include <locale>
#include <stdexcept>
#include <cstring>
#include "mfplugin_abi.h"
namespace mf {
struct Request{std::string action;std::map<std::string,double> context; double get(const std::string& key,double fallback=0)const{auto i=context.find(key);return i==context.end()?fallback:i->second;}};
inline Request read(std::istream& input=std::cin){
 input.imbue(std::locale::classic());std::string line;Request r;
 auto next=[&]{if(!std::getline(input,line))throw std::runtime_error("Missing request");if(!line.empty()&&line.back()=='\r')line.pop_back();};
 next();if(line!="MFW1")throw std::runtime_error("Protocol");next();if(line.rfind("action ",0)!=0)throw std::runtime_error("Action");r.action=line.substr(7);
 for(size_t n=0;n<=384;++n){next();if(line=="end")return r;std::istringstream in(line);in.imbue(std::locale::classic());std::string op,k;double v;if(!(in>>op>>k>>v)||op!="context")throw std::runtime_error("Context");r.context.emplace(k,v);}
 throw std::runtime_error("Too many inputs");
}
struct Reply{
 std::ostream& output;
 explicit Reply(std::ostream& stream=std::cout):output(stream){output.imbue(std::locale::classic());output<<std::setprecision(17)<<"MFW1\n";}
 void field(const std::string& name,double v){output<<"field "<<name<<" "<<v<<"\n";}
 void frame(double offset,const std::vector<double>& values){output<<"frame "<<offset;for(double v:values)output<<" "<<v;output<<"\n";}
 void report(double v){output<<"report "<<v<<"\n";}
 void finish(){output<<"end\n";}
};
template<class Handler> int32_t invoke(const char* bytes,size_t length,char* output,size_t capacity,size_t* used,Handler handler) noexcept {
 try{
  if(!bytes||!output||!used||length>128*1024||capacity>128*1024)return 1;
  *used=0;std::istringstream input{std::string(bytes,length)};auto request=read(input);
  std::ostringstream stream;Reply reply(stream);if(!handler(request,reply))return 2;reply.finish();
  auto result=stream.str();if(result.size()>capacity)return 3;
  std::memcpy(output,result.data(),result.size());*used=result.size();return 0;
 }catch(...){return 4;}
}
}
