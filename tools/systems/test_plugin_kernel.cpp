#include "../../CppProject/Plugins/PluginKernel.hpp"
#include <cassert>
#include <iostream>
using namespace MotionForge::PluginKernel;
Candidate plugin(std::string name){return {name,version("1.2.3"),Metadata{},true,true};}
int main(){
 assert(id("com.example.motionforge.plugin")&&!id("../bad")&&!id("a..b")&&!id("A.b"));
 assert(version("10.0.0")>version("2.9.9"));for(const auto* v:{"1.0","01.0.0","1.0.0.0","1.a.0","1.0.0-beta"}){bool bad=false;try{version(v);}catch(...){bad=true;}assert(bad);}
 std::map<std::string,Candidate> all{{"test.base",plugin("test.base")},{"test.tool",plugin("test.tool")},{"test.render",plugin("test.render")}};
 all["test.tool"].meta.dependencies.push_back({"test.base",{version("1.0.0"),version("2.0.0")},false});
 all["test.render"].meta.loadAfter={"test.tool"};
 auto r=resolve(all,version("0.1.0"),true,false);assert(r.order==std::vector<std::string>({"test.base","test.tool","test.render"}));
 all["test.base"].pinned=false;r=resolve(all,version("0.1.0"),true,false);assert(!r.active("test.tool")&&!r.active("test.base")&&r.active("test.render"));
 all["test.base"].pinned=true;all["test.base"].version=version("2.0.0");r=resolve(all,version("0.1.0"),true,false);assert(!r.active("test.tool"));
 all["test.base"].version=version("1.2.3");all["test.base"].meta.conflicts={"test.render"};r=resolve(all,version("0.1.0"),true,false);assert(r.order.empty());
 all["test.base"].meta.conflicts.clear();all["test.base"].meta.loadAfter={"test.tool"};r=resolve(all,version("0.1.0"),true,false);assert(r.order.empty()&&r.blocked.size()==3);
 all["test.base"].meta.loadAfter.clear();all["test.tool"].meta.dependencies[0].optional=true;all["test.base"].enabled=false;r=resolve(all,version("0.1.0"),true,false);assert(r.active("test.tool"));
 all["test.base"].enabled=true;all["test.tool"].meta.allowPrerelease=false;r=resolve(all,version("0.1.0"),true,false);assert(!r.active("test.tool"));
 all["test.tool"].meta.allowPrerelease=true;all["test.render"].meta.apiMax=5;r=resolve(all,version("0.1.0"),false,false);assert(!r.active("test.render"));
 all["test.render"].meta.apiMax=6;all["test.render"].meta.providers={{"render-z","render.output","grade",20},{"render-a","render.output","grade",20}};
 all["test.tool"].meta.providers={{"render-high","render.output","grade",50},{"particle","particle.emitter","emit",20}};
 r=resolve(all,version("0.1.0"),true,false);auto p=providers(all,r,"render.output");assert(p.size()==3&&p[0].provider=="render-high"&&p[1].provider=="render-a"&&p[2].provider=="render-z");
 assert(providers(all,r,"particle.emitter").size()==1);r=resolve(all,version("0.1.0"),true,true);assert(r.order.empty()&&providers(all,r,"render.output").empty());
 assert(permissions({"tool","camera","ui","render-output","render"})==std::set<std::string>({"editor.read","scene.modify","ui.modify","render.output","project.modify"}));
 std::cout<<"Kernel: version/range, pins, dependencies, optional dependencies, conflict/cycle, priority, permissions and safe mode passed.\n";
}
