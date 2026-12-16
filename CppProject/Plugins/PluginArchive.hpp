#pragma once
// Strict, deterministic ZIP32 STORE subset. No extraction before complete validation.
#include <cstdint>
#include <string>
#include <string_view>
#include <map>
#include <set>
#include <stdexcept>
#include <algorithm>
#include <cctype>
#include <array>
namespace MotionForge::PluginArchive {
constexpr size_t MaxArchive=64u*1024*1024,MaxFile=32u*1024*1024,MaxFiles=512;
inline void need(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
inline uint16_t u16(std::string_view b,size_t p){need(p<=b.size()&&b.size()-p>=2,"Truncated archive");return uint16_t(uint8_t(b[p]))|(uint16_t(uint8_t(b[p+1]))<<8);}
inline uint32_t u32(std::string_view b,size_t p){return uint32_t(u16(b,p))|(uint32_t(u16(b,p+2))<<16);}
inline std::string lower(std::string s){for(char& c:s)if(c>='A'&&c<='Z')c=char(c+32);return s;}
inline bool starts(std::string_view s,std::string_view p){return s.substr(0,p.size())==p;}
inline bool ends(std::string_view s,std::string_view p){return s.size()>=p.size()&&s.substr(s.size()-p.size())==p;}
inline void path(const std::string& s){
 need(!s.empty()&&s.size()<=200,"Invalid archive path");
 for(char c:s)need((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c=='/',"Invalid archive path character");
 size_t p=0;
 while(p<=s.size()){auto q=s.find('/',p);auto c=s.substr(p,q==std::string::npos?q:q-p);auto d=lower(c.substr(0,c.find('.')));
  need(!c.empty()&&c!="."&&c!=".."&&c.back()!='.'&&d!="con"&&d!="prn"&&d!="aux"&&d!="nul"&&!(d.size()==4&&(starts(d,"com")||starts(d,"lpt"))&&d[3]>='0'&&d[3]<='9'),"Unsafe Windows path");
  if(q==std::string::npos)break;
  p=q+1;
 }
 const auto l=lower(s);
 bool root=s=="manifest.json"||s=="signature.mf"||s=="LICENSE"||s=="README.md";
 for(auto v:{"binaries/","dependencies/","resources/","ui/","schemas/","migrations/","presets/","locales/"})root=root||starts(s,v);
 need(root,"Unknown package path");
 if(ends(l,".exe"))need(s=="binaries/plugin.exe","Unexpected executable");
 if(ends(l,".dll"))need(s=="binaries/plugin.dll"||starts(s,"binaries/modules/")||starts(s,"dependencies/"),"Unexpected DLL");
 for(auto ext:{".bat",".cmd",".ps1",".msi",".com",".scr",".lnk",".vbs",".js",".hta",".sys",".reg"})need(!ends(l,ext),"Unsupported executable resource");
}
inline void pe(std::string_view b,bool dll){
 need(b.size()>=64&&b.substr(0,2)=="MZ","Expected Windows PE binary");
 size_t p=u32(b,60);need(p<=b.size()&&b.size()-p>=26&&u32(b,p)==0x4550&&u16(b,p+4)==0x8664&&u16(b,p+20)>=112&&u16(b,p+24)==0x20b,"Expected Windows x64 PE32+");
 auto ch=u16(b,p+22);need((ch&2)&&bool(ch&0x2000)==dll,"Wrong PE binary kind");
}
inline uint32_t crc(std::string_view b){static const auto table=[](){std::array<uint32_t,256> t{};for(unsigned n=0;n<256;++n){uint32_t c=n;for(int i=0;i<8;++i)c=(c>>1)^(0xedb88320u&uint32_t(-int(c&1)));t[n]=c;}return t;}();uint32_t c=~0u;for(unsigned char x:b)c=(c>>8)^table[(c^x)&255];return ~c;}
using Files=std::map<std::string,std::string_view>;
inline Files parse(std::string_view b){
 need(b.size()>=22&&b.size()<=MaxArchive,"Archive size limit");size_t e=b.size()-22;
 need(u32(b,e)==0x06054b50&&u16(b,e+4)==0&&u16(b,e+6)==0&&u16(b,e+20)==0,"Invalid ZIP end");
 size_t n=u16(b,e+10),cd=u32(b,e+16),cs=u32(b,e+12);
 need(n>0&&n<=MaxFiles&&u16(b,e+8)==n&&cd<=e&&cs==e-cd,"Invalid ZIP directory");
 Files files;std::set<std::string> names,dirs;size_t p=cd,local=0;
 for(size_t i=0;i<n;++i){
  need(p<=e&&e-p>=46&&u32(b,p)==0x02014b50,"Invalid ZIP central record");
  auto flags=u16(b,p+8),method=u16(b,p+10);size_t sz=u32(b,p+24),nl=u16(b,p+28),off=u32(b,p+42);
  need(flags==0&&method==0&&sz==u32(b,p+20)&&sz<=MaxFile&&nl&&nl<=200&&e-p-46>=nl&&u16(b,p+30)==0&&u16(b,p+32)==0&&u16(b,p+34)==0&&u32(b,p+38)==0&&off==local,"Unsupported ZIP feature");
  std::string name(b.substr(p+46,nl));path(name);auto l=lower(name);
  need(names.insert(l).second&&!dirs.count(l),"Duplicate archive path");
  for(size_t q=l.find('/');q!=std::string::npos;q=l.find('/',q+1)){auto d=l.substr(0,q);need(!names.count(d),"Archive file/directory conflict");dirs.insert(d);}
  need(local<=cd&&cd-local>=30&&u32(b,local)==0x04034b50&&u16(b,local+6)==0&&u16(b,local+8)==0&&u32(b,local+14)==u32(b,p+16)&&u32(b,local+18)==sz&&u32(b,local+22)==sz&&u16(b,local+26)==nl&&u16(b,local+28)==0&&cd-local-30>=nl,"Invalid ZIP local record");
  need(b.substr(local+30,nl)==name,"ZIP path mismatch");size_t start=local+30+nl;need(sz<=cd-start,"Overlapping ZIP data");
  auto data=b.substr(start,sz);need(crc(data)==u32(b,p+16),"ZIP CRC mismatch");
  if(ends(l,".dll")||ends(l,".exe"))pe(data,ends(l,".dll"));
  files.emplace(name,data);local=start+sz;p+=46+nl;
 }
 need(p==e&&local==cd&&files.count("manifest.json")&&files.count("signature.mf")&&(files.count("binaries/plugin.exe")+files.count("binaries/plugin.dll")==1)&&files.count("LICENSE")&&files.count("README.md"),"Incomplete plugin archive");
 need(files.at("manifest.json").size()<=65536&&files.at("signature.mf").size()<=262144,"Manifest/signature size limit");return files;
}
}
