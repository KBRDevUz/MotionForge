#pragma once
#include <iostream>
#include <iomanip>
#include <map>
#include <string>
#include <sstream>
#include <vector>
#include <locale>
#include <stdexcept>
namespace mf {
struct Request{std::string action;std::map<std::string,double> context; double get(const std::string& key,double fallback=0)const{auto i=context.find(key);return i==context.end()?fallback:i->second;}};
inline Request read(){
 std::cin.imbue(std::locale::classic());std::string line;Request r;
 auto next=[&]{if(!std::getline(std::cin,line))throw std::runtime_error("Missing request");if(!line.empty()&&line.back()=='\r')line.pop_back();};
 next();if(line!="MFW1")throw std::runtime_error("Protocol");next();if(line.rfind("action ",0)!=0)throw std::runtime_error("Action");r.action=line.substr(7);
 for(size_t n=0;n<=384;++n){next();if(line=="end")return r;std::istringstream in(line);in.imbue(std::locale::classic());std::string op,k;double v;if(!(in>>op>>k>>v)||op!="context")throw std::runtime_error("Context");r.context.emplace(k,v);}
 throw std::runtime_error("Too many inputs");
}
struct Reply{
 Reply(){std::cout.imbue(std::locale::classic());std::cout<<std::setprecision(17)<<"MFW1\n";}
 void field(const std::string& name,double v){std::cout<<"field "<<name<<" "<<v<<"\n";}
 void frame(double offset,const std::vector<double>& values){std::cout<<"frame "<<offset;for(double v:values)std::cout<<" "<<v;std::cout<<"\n";}
 void report(double v){std::cout<<"report "<<v<<"\n";}
 void finish(){std::cout<<"end\n";}
};
}
