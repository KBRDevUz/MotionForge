#pragma once

// Bounded, dependency-free parts of the OBJ / GLB importer. Qt is used only
// for JSON, local file access and image conversion in MeshImport.hpp.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <locale>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace MotionForge::MeshImport
{
    constexpr size_t MaxTriangles = 250000, MaxVertices = 1000000, MaxGroups = 2048;
    constexpr size_t MaxFileBytes = 128 * 1024 * 1024;
    inline void require(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
    using V2 = std::array<double,2>;
    using V3 = std::array<double,3>;
    struct Corner { V3 p{}, normal{}; V2 uv{}; bool hasNormal=false; };
    struct Group { std::string name, material; std::vector<Corner> corners; };
    struct Obj { std::vector<Group> groups; std::vector<std::string> libraries; size_t triangles=0; };
    inline V3 sub(const V3& a,const V3& b) { return {a[0]-b[0],a[1]-b[1],a[2]-b[2]}; }
    inline V3 cross(const V3& a,const V3& b) { return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]}; }
    inline double dot(const V3& a,const V3& b) { return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]; }
    inline V3 unit(const V3& a) { const double n=std::sqrt(dot(a,a)); return n>1e-20 ? V3{a[0]/n,a[1]/n,a[2]/n} : V3{0,0,1}; }
    inline double finite(double v) { require(std::isfinite(v)&&std::abs(v)<=1e10,"Non-finite or excessive mesh component"); return v; }
    inline std::string trim(std::string s)
    {
        const auto b=s.find_first_not_of(" \t\r\n");
        if(b==std::string::npos) return {};
        return s.substr(b,s.find_last_not_of(" \t\r\n")-b+1);
    }
    inline std::string rest(std::istringstream& line) { std::string s;std::getline(line,s);return trim(s); }
    inline std::istringstream row(std::string line)
    {
        const auto comment=line.find('#');if(comment!=std::string::npos)line.resize(comment);
        std::istringstream input(line); input.imbue(std::locale::classic()); return input;
    }
    inline double number(std::istream& input)
    { double v=0;require(bool(input>>v),"Invalid mesh number");return finite(v); }
    inline size_t objIndex(std::string_view value,size_t count)
    {
        require(!value.empty()&&value.size()<=16,"Invalid OBJ index");
        size_t pos=0;long long i=0;
        try { i=std::stoll(std::string(value),&pos); } catch(...) { throw std::runtime_error("Invalid OBJ index"); }
        require(pos==value.size()&&i!=0,"Invalid OBJ index");
        const auto index=i>0?i-1:static_cast<long long>(count)+i;
        require(index>=0&&static_cast<unsigned long long>(index)<count,"OBJ index out of range");
        return static_cast<size_t>(index);
    }
    // Project a planar polygon onto its dominant axis and ear-clip it.
    // Reject degenerate polygons and polygons which cannot be triangulated.
    inline std::vector<std::array<size_t,3>> triangulate(const std::vector<Corner>& face)
    {
        require(face.size()>=3&&face.size()<=1024,"Unsupported OBJ face vertex count");
        V3 n{};
        for(size_t i=0;i<face.size();++i)
        { const auto c=cross(face[i].p,face[(i+1)%face.size()].p); for(size_t a=0;a<3;++a)n[a]+=c[a]; }
        const size_t drop=std::abs(n[0])>std::abs(n[1])?(std::abs(n[0])>std::abs(n[2])?0:2):(std::abs(n[1])>std::abs(n[2])?1:2);
        require(std::abs(n[drop])>1e-16,"Degenerate OBJ polygon");
        std::vector<V2> points;points.reserve(face.size());
        for(const auto& v:face)points.push_back({v.p[(drop+1)%3],v.p[(drop+2)%3]});
        const auto orient=[](const V2& a,const V2& b,const V2& c){return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]);};
        const double sign=n[drop]>0?1:-1;
        // Common triangles/quads take this same bounded path.
        std::vector<size_t> remaining;for(size_t i=0;i<face.size();++i)remaining.push_back(i);
        std::vector<std::array<size_t,3>> out;out.reserve(face.size()-2);
        while(remaining.size()>3)
        {
            bool found=false;
            for(size_t j=0;j<remaining.size();++j)
            {
                const auto a=remaining[(j+remaining.size()-1)%remaining.size()],b=remaining[j],c=remaining[(j+1)%remaining.size()];
                if(sign*orient(points[a],points[b],points[c])<=1e-16)continue;
                bool inside=false;
                for(const auto k:remaining) if(k!=a&&k!=b&&k!=c &&
                    sign*orient(points[a],points[b],points[k])>=-1e-16 &&
                    sign*orient(points[b],points[c],points[k])>=-1e-16 &&
                    sign*orient(points[c],points[a],points[k])>=-1e-16) {inside=true;break;}
                if(inside)continue;
                out.push_back({a,b,c});remaining.erase(remaining.begin()+static_cast<std::ptrdiff_t>(j));found=true;break;
            }
            require(found,"Cannot triangulate degenerate or non-simple OBJ polygon");
        }
        require(sign*orient(points[remaining[0]],points[remaining[1]],points[remaining[2]])>1e-16,"Degenerate OBJ triangle");
        out.push_back({remaining[0],remaining[1],remaining[2]});return out;
    }
    inline Obj parseObj(std::string_view bytes)
    {
        require(bytes.size()<=MaxFileBytes,"OBJ exceeds import size limit");
        Obj out;std::vector<V3> positions,normals;std::vector<V2> uv;
        std::map<std::pair<std::string,std::string>,size_t> groups;
        std::string name="Mesh",part="Default",material,line;std::istringstream input{std::string(bytes)};
        while(std::getline(input,line))
        {
            require(line.size()<=1024*1024,"OBJ line exceeds limit");
            auto in=row(line);std::string op;in>>op;
            if(op=="v"||op=="vn")
            {
                V3 v{number(in),number(in),number(in)};
                auto& list=op=="v"?positions:normals;
                require(list.size()<MaxVertices,"OBJ vertex budget exceeded");list.push_back(v);
            }
            else if(op=="vt")
            {
                V2 value{number(in),number(in)};
                require(uv.size()<MaxVertices,"OBJ UV budget exceeded");uv.push_back(value);
            }
            else if(op=="o"||op=="g"||op=="usemtl")
            {
                auto value=rest(in);require(value.size()<=1024,"OBJ name exceeds limit");
                if(op=="o"){name=value.empty()?"Mesh":value;part="Default";}
                else if(op=="g")part=value.empty()?"Default":value;
                else material=value;
            }
            else if(op=="mtllib")
            {
                auto value=rest(in);require(!value.empty()&&value.size()<=4096&&out.libraries.size()<128,"Invalid OBJ material library");out.libraries.push_back(value);
            }
            else if(op=="f")
            {
                std::vector<Corner> face;std::string token;
                while(in>>token)
                {
                    require(face.size()<1024,"OBJ face vertex budget exceeded");
                    const auto first=token.find('/'), second=first==std::string::npos?first:token.find('/',first+1);
                    const std::string_view t(token);
                    Corner c;c.p=positions[objIndex(t.substr(0,first),positions.size())];
                    if(first!=std::string::npos)
                    {
                        const auto a=t.substr(first+1,second==std::string::npos?second:second-first-1);
                        if(!a.empty()){c.uv=uv[objIndex(a,uv.size())];c.uv[1]=1-c.uv[1];}
                        if(second!=std::string::npos) {const auto b=t.substr(second+1);if(!b.empty()){c.normal=unit(normals[objIndex(b,normals.size())]);c.hasNormal=true;}}
                    }
                    face.push_back(c);
                }
                const auto tris=triangulate(face);
                require(tris.size()<=MaxTriangles-out.triangles,"OBJ triangle budget exceeded");out.triangles+=tris.size();
                const auto key=std::make_pair(name+" / "+part,material);
                const auto entry=groups.emplace(key,out.groups.size());
                if(entry.second){require(out.groups.size()<MaxGroups,"OBJ group budget exceeded");out.groups.push_back({key.first,key.second,{}});}
                auto& target=out.groups[entry.first->second].corners;
                for(const auto& tri:tris)
                {
                    const auto n=unit(cross(sub(face[tri[1]].p,face[tri[0]].p),sub(face[tri[2]].p,face[tri[0]].p)));
                    for(auto index:tri){auto c=face[index];if(!c.hasNormal)c.normal=n;target.push_back(c);}
                }
            }
        }
        require(out.triangles>0,"OBJ contains no supported polygon faces");return out;
    }
    inline uint32_t le32(std::string_view bytes,size_t offset)
    {
        require(offset<=bytes.size()&&bytes.size()-offset>=4,"Truncated 32-bit field");
        const auto* p=reinterpret_cast<const unsigned char*>(bytes.data()+offset);
        return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);
    }
    struct Glb { std::string_view json,bin; };
    inline Glb glbChunks(std::string_view bytes)
    {
        require(bytes.size()>=20&&bytes.size()<=MaxFileBytes,"Invalid GLB size");
        require(le32(bytes,0)==0x46546c67&&le32(bytes,4)==2&&le32(bytes,8)==bytes.size(),"Invalid GLB 2.0 header");
        Glb out;size_t offset=12;bool first=true,binSeen=false;
        while(offset<bytes.size())
        {
            require(bytes.size()-offset>=8,"Truncated GLB chunk header");
            const size_t n=le32(bytes,offset);const auto type=le32(bytes,offset+4);offset+=8;
            require(n%4==0&&n<=bytes.size()-offset,"Invalid GLB chunk length");
            if(first){require(type==0x4e4f534a&&n>0&&n<=16*1024*1024,"GLB JSON chunk missing or too large");out.json=bytes.substr(offset,n);}
            else if(type==0x004e4942){require(!binSeen,"Duplicate GLB BIN chunk");out.bin=bytes.substr(offset,n);binSeen=true;}
            else require(type!=0x4e4f534a,"Duplicate GLB JSON chunk");
            first=false;offset+=n;
        }
        return out;
    }
    inline size_t componentSize(int type)
    { switch(type){case 5120:case 5121:return 1;case 5122:case 5123:return 2;case 5125:case 5126:return 4;default:throw std::runtime_error("Unsupported glTF accessor component");} }
    struct Accessor
    {
        std::string_view data;size_t count=0,components=0,stride=0,offset=0;int type=0;bool normalized=false;
        void validate() const
        {
            const size_t width=componentSize(type)*components;
            require(components>=1&&components<=4&&count>0&&count<=MaxVertices&&stride>=width&&stride<=252&&offset<=data.size(),"Invalid glTF accessor");
            require(width<=data.size()-offset&&(count-1)<=(data.size()-offset-width)/stride,"glTF accessor exceeds buffer view");
        }
        double get(size_t i,size_t c) const
        {
            require(i<count&&c<components,"glTF accessor index out of range");
            const auto size=componentSize(type),pos=offset+i*stride+c*size;
            require(pos<=data.size()&&size<=data.size()-pos,"glTF accessor read out of range");
            uint32_t bits=0;for(size_t j=0;j<size;++j)bits|=uint32_t(static_cast<unsigned char>(data[pos+j]))<<(8*j);
            if(type==5126){float f;std::memcpy(&f,&bits,sizeof(f));return finite(f);}
            if(type==5120||type==5122)
            {
                const int max=type==5120?127:32767;
                const int x=bits>static_cast<unsigned>(max)?static_cast<int>(bits)-2*(max+1):static_cast<int>(bits);
                return normalized?std::max(-1.,double(x)/max):double(x);
            }
            if(normalized)return double(bits)/(type==5121?255.:type==5123?65535.:4294967295.);
            return double(bits);
        }
    };
    inline std::vector<std::array<size_t,3>> gltfTriangles(const std::vector<size_t>& indices,int mode)
    {
        std::vector<std::array<size_t,3>> triangles;
        if(mode==4){require(indices.size()%3==0,"glTF TRIANGLES index count is not divisible by three");for(size_t i=0;i+2<indices.size();i+=3)triangles.push_back({indices[i],indices[i+1],indices[i+2]});}
        else if(mode==5||mode==6){for(size_t i=2;i<indices.size();++i)triangles.push_back(mode==6?std::array<size_t,3>{indices[0],indices[i-1],indices[i]}:i%2?std::array<size_t,3>{indices[i-1],indices[i-2],indices[i]}:std::array<size_t,3>{indices[i-2],indices[i-1],indices[i]});}
        else throw std::runtime_error("Only glTF triangle meshes, strips and fans are supported");
        require(triangles.size()<=MaxTriangles,"glTF triangle budget exceeded");return triangles;
    }
}
