#pragma once
// Stable, data-only kernel policy; no loading, no filesystem, no editor internals.
#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
namespace MotionForge::PluginKernel {
constexpr int Api=6;
inline void check(bool ok,const char* error){if(!ok)throw std::runtime_error(error);}
inline bool id(std::string_view s){
 if(s.size()<3||s.size()>64)return false;
 int segments=0;size_t start=0;
 for(size_t i=0;i<=s.size();++i)if(i==s.size()||s[i]=='.'){
  if(i==start||i-start>31||s[start]<'a'||s[start]>'z')return false;
  for(size_t p=start+1;p<i;++p)if(!((s[p]>='a'&&s[p]<='z')||(s[p]>='0'&&s[p]<='9')||s[p]=='-'))return false;
  ++segments;start=i+1;
 }
 return segments>=2;
}
using Version=std::array<int,3>;
inline Version version(std::string_view s){
 Version v{};size_t p=0;
 for(size_t i=0;i<3;++i){
  auto e=s.find('.',p);if(i==2)e=s.size();
  check(e!=std::string_view::npos&&e>p&&e-p<=6&&(e-p==1||s[p]!='0'),"Invalid numeric version");
  for(;p<e;++p){check(s[p]>='0'&&s[p]<='9',"Invalid numeric version");v[i]=v[i]*10+s[p]-'0';}
  p=e+1;
 }
 return v;
}
struct Range {Version min{0,0,0},max{999999,999999,999999};bool contains(Version v)const{return v>=min&&v<max;}};
struct Dependency {std::string id;Range range;bool optional=false;};
struct Provider {std::string id,service,action;int priority=0;};
struct Metadata {
 std::string type="extension",channel="stable";
 Range app;int apiMin=1,apiMax=Api;bool allowPrerelease=true;
 std::vector<Dependency> dependencies;std::vector<std::string> conflicts,loadAfter;
 std::vector<Provider> providers;std::set<std::string> permissions;
};
struct Candidate {std::string id;Version version{};Metadata meta;bool enabled=true,pinned=true;};
struct Resolution {
 std::vector<std::string> order;std::map<std::string,std::string> blocked;
 bool active(const std::string& id)const{return std::find(order.begin(),order.end(),id)!=order.end();}
};
inline Resolution resolve(const std::map<std::string,Candidate>& all,Version app,bool prerelease,bool safeMode){
 Resolution out;std::set<std::string> eligible;
 for(auto& [id,c]:all){
  if(safeMode)out.blocked[id]="Safe mode";
  else if(!c.enabled)out.blocked[id]="Disabled";
  else if(!c.pinned)out.blocked[id]="Exact project pin unavailable";
  else if(!c.meta.app.contains(app)||(prerelease&&!c.meta.allowPrerelease)||Api<c.meta.apiMin||Api>c.meta.apiMax)out.blocked[id]="Incompatible host/API";
  else eligible.insert(id);
 }
 // Conflict declarations are symmetric. Block both rather than silently choosing one.
 std::set<std::string> conflicts;
 for(const auto& id:eligible)for(const auto& other:all.at(id).meta.conflicts)if(eligible.count(other)){conflicts.insert(id);conflicts.insert(other);}
 for(auto& id:conflicts){eligible.erase(id);out.blocked[id]="Plugin conflict";}
 bool changed=true;
 while(changed){
  changed=false;std::vector<std::pair<std::string,std::string>> invalid;
  for(const auto& id:eligible)for(const auto& d:all.at(id).meta.dependencies)if(!d.optional){
   auto it=all.find(d.id);
   if(it==all.end()||!eligible.count(d.id)||!d.range.contains(it->second.version)){invalid.emplace_back(id,"Missing/blocked/incompatible dependency: "+d.id);break;}
  }
  for(auto& [id,why]:invalid){eligible.erase(id);out.blocked[id]=why;changed=true;}
 }
 std::map<std::string,std::set<std::string>> pending;
 for(const auto& id:eligible){auto& edges=pending[id];const auto& m=all.at(id).meta;
  for(const auto& d:m.dependencies)if(eligible.count(d.id)&&d.range.contains(all.at(d.id).version))edges.insert(d.id);
  for(const auto& after:m.loadAfter)if(eligible.count(after))edges.insert(after);
 }
 while(!pending.empty()){
  auto ready=std::find_if(pending.begin(),pending.end(),[](const auto& p){return p.second.empty();});
  if(ready==pending.end()){for(auto& [id,edges]:pending)out.blocked[id]="Dependency/load-order cycle or depends on cycle";break;}
  auto id=ready->first;pending.erase(ready);out.order.push_back(id);for(auto& [other,edges]:pending)edges.erase(id);
 }
 return out;
}
struct Choice {std::string plugin,provider,service,action;int priority=0;};
inline std::vector<Choice> providers(const std::map<std::string,Candidate>& all,const Resolution& r,const std::string& service){
 std::vector<Choice> out;
 for(auto& id:r.order)for(auto& p:all.at(id).meta.providers)if(p.service==service)out.push_back({id,p.id,p.service,p.action,p.priority});
 std::sort(out.begin(),out.end(),[](auto& a,auto& b){if(a.priority!=b.priority)return a.priority>b.priority;if(a.plugin!=b.plugin)return a.plugin<b.plugin;return a.provider<b.provider;});
 return out;
}
inline std::set<std::string> permissions(const std::set<std::string>& targets){
 std::set<std::string> result{"editor.read"};
 for(auto& t:targets){
  if(t=="ui")result.insert("ui.modify");
  else if(t=="render-output")result.insert("render.output");
  else if(t=="render"||t=="environment")result.insert("project.modify");
  else if(t!="tool")result.insert("scene.modify");
 }
 return result;
}
inline std::string target(const std::string& service){
 if(service=="render.output")return "render-output";
 if(service=="particle.emitter")return "particle";
 return {};
}
}
