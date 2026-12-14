#pragma once
#include "PrismaDocument.hpp"
#include <array>
#include <map>
#include <algorithm>

namespace MotionForge::Prisma
{
    // Geometry decoder for the two observed native polygon layouts.
    // Original corner order, UV seams, material slot and skin presence are preserved.
    struct Corner { double x,y,z,u,v; };
    struct MeshRecord
    {
        std::string id;
        bool skinned=false;
        std::map<int,std::vector<Corner>> triangles;
        std::size_t triangleCount=0;
    };
    using Properties=std::map<std::string,std::string>;
    struct SceneNode
    {
        std::string id,name,parent;
        bool visible=true;
        Properties transform,mesh;
        std::vector<std::string> components;
    };
    struct GeometryDocument
    {
        bool modern=false;
        std::vector<SceneNode> nodes;
        std::map<std::string,MeshRecord> meshes;
        std::map<std::string,Properties> materials;
    };
    inline void geometryRequire(bool ok,const char* message)
    {
        if(!ok) throw std::runtime_error(message);
    }
    inline Properties properties(Reader& r,const Token& t)
    {
        Properties out;
        for(const auto& item:r.fields(t,1024))
        {
            const auto v=r.fields(item,32);
            geometryRequire(v.size()>=2,"Invalid property record");
            if(v[1].type==Token::String || v[1].type==Token::Integer || v[1].type==Token::Nil)
                out[r.value(v[0])]=r.value(v[1]);
        }
        return out;
    }
    inline std::string property(const Properties& p,const std::string& key)
    {
        auto it=p.find(key); return it==p.end()?std::string():it->second;
    }
    inline std::size_t indexValue(Reader& r,const Token& t,std::size_t maxExclusive)
    {
        geometryRequire(t.type==Token::Integer && !(t.signedInteger && (t.integer>>63)) && t.integer<maxExclusive,"Invalid polygon index");
        return static_cast<std::size_t>(t.integer);
    }
    inline MeshRecord readMesh(Reader& r,const Token& token,bool modern)
    {
        const auto f=r.fields(token,32);
        geometryRequire(f.size()==(modern?11u:9u),"Unsupported polygon mesh layout");
        MeshRecord mesh; mesh.id=r.value(f[0]); mesh.skinned=f.back().type==Token::Array && f.back().count>0;
        const auto points=r.fields(f[modern?8:6],200000);
        const auto faceSizes=r.fields(f[2],200000);
        const auto slots=r.fields(f[1],200000);
        const auto indices=r.fields(f[4],1000000);
        const auto uvs=r.fields(f[5],1000000);
        geometryRequire(faceSizes.size()==slots.size() && indices.size()==uvs.size(),"Mismatched mesh tables");
        std::vector<std::array<double,3>> positions; positions.reserve(points.size());
        for(const auto& p:points)
        {
            const auto v=r.fields(p,3);
            geometryRequire(v.size()==3,"Invalid vertex");
            std::array<double,3> pos={r.numeric(v[0]),r.numeric(v[1]),r.numeric(v[2])};
            for(double x:pos) geometryRequire(std::abs(x)<=1000000,"Vertex exceeds supported coordinate range");
            positions.push_back(pos);
        }
        std::vector<Corner> corners; corners.reserve(indices.size());
        for(std::size_t i=0;i<indices.size();++i)
        {
            const auto index=indexValue(r,indices[i],positions.size());
            const auto uv=r.fields(uvs[i],2);
            geometryRequire(uv.size()==2,"Invalid UV coordinate");
            const double u=r.numeric(uv[0]),v=r.numeric(uv[1]);
            geometryRequire(std::abs(u)<=100000 && std::abs(v)<=100000,"UV exceeds supported range");
            const auto& p=positions[index];
            corners.push_back({p[0],p[1],p[2],u,v});
        }
        std::size_t start=0;
        for(std::size_t i=0;i<faceSizes.size();++i)
        {
            const auto n=indexValue(r,faceSizes[i],129);
            geometryRequire(n>=3 && n<=corners.size()-start,"Invalid polygon corner count");
            auto slot=static_cast<int>(indexValue(r,slots[i],4096));
            auto& out=mesh.triangles[slot];
            geometryRequire(mesh.triangleCount+n-2<=200000,"Mesh triangle budget exceeded");
            // Fan triangulation is exact for convex polygons. Concave n-gons are an explicit limitation.
            for(std::size_t j=1;j+1<n;++j)
            {
                out.push_back(corners[start]);out.push_back(corners[start+j]);out.push_back(corners[start+j+1]);
                ++mesh.triangleCount;
            }
            start+=n;
        }
        geometryRequire(start==corners.size(),"Unused polygon corners");
        return mesh;
    }
    inline GeometryDocument readGeometry(const Bytes& bytes,Kind kind)
    {
        Reader r(bytes);
        GeometryDocument out;
        out.modern=bytes[0]==0x14 && bytes[1]==0xd3 && bytes[2]==0x82 && bytes[3]==0x18;
        const bool old=bytes[0]==0x25 && bytes[1]==0x20 && bytes[2]==0 && bytes[3]==0;
        geometryRequire(out.modern || old,"Unknown geometry version");
        const auto root=r.fields(r.next(),32);
        geometryRequire(kind!=Kind::Clip,"Clip has no mesh table");
        geometryRequire(kind==Kind::Object ? out.modern && root.size()==3 : root.size()==(out.modern?5u:4u),"Invalid geometry root");
        for(const auto& item:r.fields(root[1],100000))
        {
            const auto f=r.fields(item,32);
            geometryRequire(f.size()>=5,"Invalid scene node");
            SceneNode node; node.id=r.value(f[0]);node.name=r.value(f[1]);node.parent=r.value(f[3]);node.visible=r.boolean(f[4]);
            geometryRequire(!node.id.empty(),"Missing scene node ID");
            for(const auto& component:r.fields(f[2],1024))
            {
                const auto c=r.fields(component,32);
                geometryRequire(c.size()>=2,"Invalid component");
                const auto name=r.value(c[0]);node.components.push_back(name);
                if(name=="PTransform") node.transform=properties(r,c[1]);
                if(name=="PMeshRenderer") node.mesh=properties(r,c[1]);
            }
            out.nodes.push_back(std::move(node));
        }
        if(kind==Kind::Project)
            for(const auto& item:r.fields(root[2],10000))
            {
                const auto f=r.fields(item,32);
                geometryRequire(f.size()>=3,"Invalid material");
                out.materials.emplace(r.value(f[0]),properties(r,f[2]));
            }
        if(kind==Kind::Object || !out.modern)
        {
            std::size_t total=0;
            for(const auto& item:r.fields(root[kind==Kind::Object?2:3],10000))
            {
                auto m=readMesh(r,item,out.modern);
                total+=m.triangleCount;
                geometryRequire(total<=1000000,"Document triangle budget exceeded");
                auto id=m.id;
                geometryRequire(out.meshes.emplace(id,std::move(m)).second,"Duplicate mesh ID");
            }
        }
        return out;
    }
}
