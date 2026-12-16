#include "../../CppProject/Plugins/PluginRuntime.hpp"
#include "../../CppProject/Plugins/PluginRenderOutput.hpp"
#include <iostream>
#include <fstream>
#include <iomanip>
int main(int argc,char** argv){using namespace MotionForge::PluginRuntime;
 if(argc!=3)return 2;
 try{ std::ifstream f(argv[2]); std::string source((std::istreambuf_iterator<char>(f)),{});auto p=compile(argv[1],source);
 Context input{{"project.tempo",24},{"project.frame",48},{"project.width",1920},{"project.height",1080},{"selection.count",1},{"render.exposure",1},{"selected.audio.volume",.8}};
 const auto out=run(p,input);std::cout<<std::setprecision(17);
 for(const auto& field:out.fields)std::cout<<"F "<<field.first<<" "<<field.second<<"\n";
 for(const auto& row:out.frames){std::cout<<"R";for(auto v:row)std::cout<<" "<<v;std::cout<<"\n";}
 if(out.reported)std::cout<<"T "<<out.report<<"\n";
 return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
