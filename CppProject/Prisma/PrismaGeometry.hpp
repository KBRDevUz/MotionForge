#pragma once
#include "PrismaDocument.hpp"
#include <array>
#include <map>
#include <algorithm>
#include <numeric>

namespace MotionForge::Prisma
{
    // Source indices survive triangulation so every UV seam keeps its skin weights
    struct Corner
    {
        double x,y,z,u,v;
        std::size_t positionIndex=0;
        std::array<double,3> normal={0,0,0};
    };
    struct BoneWeight
    {
        std::array<int,4> bones={0,0,0,0};
        std::array<double,4> weights={0,0,0,0};
    };
    struct MeshRecord
    {
        std::string id;
        bool skinned=false;
        std::map<int,std::vector<Corner>> triangles;
        std::size_t triangleCount=0;
        std::vector<std::array<double,3>> positions,faceNormals;
        std::vector<BoneWeight> boneWeights;
        // Column-major affine inverse bind matrices, in PMeshRenderer.skinBones order
        std::vector<std::array<double,16>> bindPoses;
        // Modern layout adds two integer topology tables whose semantics are unconfirmed
        std::array<std::vector<std::string>,2> cornerMetadata;
        std::size_t degenerateFaces=0,rejectedFaces=0,nonPlanarFaces=0,unnormalizedWeights=0,unweightedVertices=0;
        std::vector<std::size_t> skippedFaceIndices;
    };
    using Properties=std::map<std::string,std::string>;
    struct SceneNode
    {
        std::string id,name,parent;
        bool visible=true;
        Properties transform,mesh;
        std::vector<std::string> components;
        std::map<std::string,Properties> componentProperties;
        // Ordered complete component records retain unknown fields and duplicate types
        std::vector<std::string> componentRecords;
        std::size_t duplicateComponents=0;
    };
    struct GeometryDocument
    {
        bool modern=false;
        std::vector<SceneNode> nodes;
        std::map<std::string,MeshRecord> meshes;
        std::map<std::string,Properties> materials;
        Properties projectSettings;
        std::string settingsJson;
        std::vector<std::string> trailingJson;
        std::size_t trailingRecords=0;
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
            const auto name=r.value(v[0]);
            geometryRequire(!name.empty(),"Missing property name");
            const auto& value=v[1];
            const auto text=(value.type==Token::String || value.type==Token::Integer || value.type==Token::Nil ||
                value.type==Token::Boolean || value.type==Token::Float) ? r.value(value) : r.json(value);
            geometryRequire(out.emplace(name,text).second,"Duplicate component property");
        }
        return out;
    }
    inline std::string property(const Properties& p,const std::string& key)
    {
        const auto it=p.find(key); return it==p.end()?std::string():it->second;
    }
    inline std::size_t indexValue(Reader&,const Token& t,std::size_t maxExclusive)
    {
        geometryRequire(t.type==Token::Integer && !(t.signedInteger && (t.integer>>63)) && t.integer<maxExclusive,"Invalid polygon index");
        return static_cast<std::size_t>(t.integer);
    }
    namespace GeometryDetail
    {
        using Vec3=std::array<double,3>;
        using Vec2=std::array<double,2>;
        inline Vec3 subtract(const Vec3& a,const Vec3& b) { return {a[0]-b[0],a[1]-b[1],a[2]-b[2]}; }
        inline Vec3 cross(const Vec3& a,const Vec3& b) { return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]}; }
        inline double dot(const Vec3& a,const Vec3& b) { return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]; }
        inline Vec3 position(const Corner& v) { return {v.x,v.y,v.z}; }
        inline Vec3 normalized(const Vec3& v)
        {
            const double length=std::sqrt(dot(v,v));
            return length>0 ? Vec3{v[0]/length,v[1]/length,v[2]/length} : Vec3{0,0,0};
        }
        inline double orientation(const Vec2& a,const Vec2& b,const Vec2& c)
        {
            return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]);
        }
        inline bool onSegment(const Vec2& a,const Vec2& b,const Vec2& p,double areaEpsilon,double lengthEpsilon)
        {
            return std::abs(orientation(a,b,p))<=areaEpsilon &&
                p[0]>=std::min(a[0],b[0])-lengthEpsilon && p[0]<=std::max(a[0],b[0])+lengthEpsilon &&
                p[1]>=std::min(a[1],b[1])-lengthEpsilon && p[1]<=std::max(a[1],b[1])+lengthEpsilon;
        }
        inline bool intersects(const Vec2& a,const Vec2& b,const Vec2& c,const Vec2& d,double ae,double le)
        {
            const double ab1=orientation(a,b,c),ab2=orientation(a,b,d),cd1=orientation(c,d,a),cd2=orientation(c,d,b);
            if(((ab1>ae && ab2<-ae) || (ab1<-ae && ab2>ae)) &&
               ((cd1>ae && cd2<-ae) || (cd1<-ae && cd2>ae))) return true;
            return onSegment(a,b,c,ae,le) || onSegment(a,b,d,ae,le) || onSegment(c,d,a,ae,le) || onSegment(c,d,b,ae,le);
        }
        inline void spend(std::size_t& work)
        {
            geometryRequire(++work<=20000000,"Polygon triangulation work budget exceeded");
        }
        enum class PolygonState { Valid, Degenerate, Rejected };
        struct Triangulation
        {
            PolygonState state=PolygonState::Valid;
            std::vector<std::array<std::size_t,3>> triangles;
            bool nonPlanar=false;
        };
        inline Triangulation triangulate(const std::vector<Corner>& corners,std::size_t start,std::size_t count,std::size_t& work)
        {
            Triangulation result;
            const auto origin=position(corners[start]);
            Vec3 normal={0,0,0},fallback={0,0,0};
            Vec3 lo=origin,hi=origin;
            for(std::size_t i=0;i<count;++i)
            {
                const auto p=position(corners[start+i]);
                for(unsigned a=0;a<3;++a) { lo[a]=std::min(lo[a],p[a]); hi[a]=std::max(hi[a],p[a]); }
                const auto n=cross(subtract(p,origin),subtract(position(corners[start+(i+1)%count]),origin));
                for(unsigned a=0;a<3;++a) normal[a]+=n[a];
                if(dot(n,n)>dot(fallback,fallback)) fallback=n;
            }
            const double extent=std::max({hi[0]-lo[0],hi[1]-lo[1],hi[2]-lo[2]});
            const double areaEpsilon=extent*extent*1e-12;
            const double lengthEpsilon=extent*1e-10;
            if(!(extent>0) || dot(fallback,fallback)<=areaEpsilon*areaEpsilon)
            {
                result.state=PolygonState::Degenerate; return result;
            }
            const auto planeNormal=normalized(dot(normal,normal)>areaEpsilon*areaEpsilon ? normal : fallback);
            unsigned axis=0;
            if(std::abs(planeNormal[1])>std::abs(planeNormal[axis])) axis=1;
            if(std::abs(planeNormal[2])>std::abs(planeNormal[axis])) axis=2;
            const unsigned x=(axis+1)%3,y=(axis+2)%3;
            std::vector<Vec2> projected; projected.reserve(count);
            for(std::size_t i=0;i<count;++i)
            {
                const auto p=subtract(position(corners[start+i]),origin);
                projected.push_back({p[x],p[y]});
                if(std::abs(dot(p,planeNormal))>extent*1e-5) result.nonPlanar=true;
            }
            std::vector<std::size_t> polygon;
            for(std::size_t i=0;i<count;++i)
            {
                if(!polygon.empty())
                {
                    const auto a=projected[polygon.back()],b=projected[i];
                    if(std::abs(a[0]-b[0])<=lengthEpsilon && std::abs(a[1]-b[1])<=lengthEpsilon) continue;
                }
                polygon.push_back(i);
            }
            if(polygon.size()>1)
            {
                const auto a=projected[polygon.front()],b=projected[polygon.back()];
                if(std::abs(a[0]-b[0])<=lengthEpsilon && std::abs(a[1]-b[1])<=lengthEpsilon) polygon.pop_back();
            }
            if(polygon.size()<3) { result.state=PolygonState::Degenerate; return result; }
            // A self-intersecting polygon has no unambiguous surface; never render a guessed fan
            for(std::size_t i=0;i<polygon.size();++i)
                for(std::size_t j=i+1;j<polygon.size();++j)
                {
                    const auto in=(i+1)%polygon.size(),jn=(j+1)%polygon.size();
                    if(j==in || jn==i) continue;
                    spend(work);
                    if(intersects(projected[polygon[i]],projected[polygon[in]],projected[polygon[j]],projected[polygon[jn]],areaEpsilon,lengthEpsilon))
                    {
                        result.state=PolygonState::Rejected; return result;
                    }
                }
            double area=0;
            for(std::size_t i=0;i<polygon.size();++i)
            {
                const auto a=projected[polygon[i]],b=projected[polygon[(i+1)%polygon.size()]];
                area+=a[0]*b[1]-b[0]*a[1];
            }
            if(std::abs(area)<=areaEpsilon) { result.state=PolygonState::Degenerate; return result; }
            const double winding=area>0 ? 1 : -1;
            while(polygon.size()>3)
            {
                bool found=false;
                for(std::size_t i=0;i<polygon.size();++i)
                {
                    spend(work);
                    const auto a=polygon[(i+polygon.size()-1)%polygon.size()],b=polygon[i],c=polygon[(i+1)%polygon.size()];
                    if(winding*orientation(projected[a],projected[b],projected[c])<=areaEpsilon) continue;
                    bool occupied=false;
                    for(const auto v:polygon)
                    {
                        if(v==a || v==b || v==c) continue;
                        spend(work);
                        if(winding*orientation(projected[a],projected[b],projected[v])>=-areaEpsilon &&
                           winding*orientation(projected[b],projected[c],projected[v])>=-areaEpsilon &&
                           winding*orientation(projected[c],projected[a],projected[v])>=-areaEpsilon)
                        { occupied=true; break; }
                    }
                    if(occupied) continue;
                    result.triangles.push_back({start+a,start+b,start+c});
                    polygon.erase(polygon.begin()+i); found=true; break;
                }
                if(!found)
                {
                    // Remove only a zero-area corner if numerical collinearity prevents the last ears
                    for(std::size_t i=0;i<polygon.size();++i)
                    {
                        const auto a=polygon[(i+polygon.size()-1)%polygon.size()],b=polygon[i],c=polygon[(i+1)%polygon.size()];
                        if(onSegment(projected[a],projected[c],projected[b],areaEpsilon,lengthEpsilon))
                        { polygon.erase(polygon.begin()+i); found=true; break; }
                    }
                }
                if(!found)
                {
                    result.triangles.clear(); result.state=PolygonState::Rejected; return result;
                }
            }
            if(polygon.size()==3 && winding*orientation(projected[polygon[0]],projected[polygon[1]],projected[polygon[2]])>areaEpsilon)
                result.triangles.push_back({start+polygon[0],start+polygon[1],start+polygon[2]});
            if(result.triangles.empty()) result.state=PolygonState::Degenerate;
            return result;
        }
        inline std::vector<Token> optionalFields(Reader& r,const Token& token,std::size_t limit)
        {
            return token.type==Token::Nil ? std::vector<Token>{} : r.fields(token,limit);
        }
    }
    inline MeshRecord readMesh(Reader& r,const Token& token,bool modern)
    {
        using namespace GeometryDetail;
        const auto f=r.fields(token,32);
        geometryRequire(f.size()==(modern?11u:9u),"Unsupported polygon mesh layout");
        MeshRecord mesh; mesh.id=r.value(f[0]);
        geometryRequire(!mesh.id.empty(),"Missing mesh ID");
        const auto points=r.fields(f[modern?8:6],200000);
        const auto faceSizes=r.fields(f[2],200000);
        const auto slots=r.fields(f[1],200000);
        const auto normals=optionalFields(r,f[3],200000);
        const auto indices=r.fields(f[4],1000000);
        const auto uvs=optionalFields(r,f[5],1000000);
        geometryRequire(faceSizes.size()==slots.size() && (uvs.empty() || indices.size()==uvs.size()),"Mismatched mesh tables");
        geometryRequire(normals.empty() || normals.size()==faceSizes.size(),"Mismatched polygon normals");
        mesh.positions.reserve(points.size());
        for(const auto& p:points)
        {
            const auto v=r.fields(p,3);
            geometryRequire(v.size()==3,"Invalid vertex");
            const Vec3 pos={r.numeric(v[0]),r.numeric(v[1]),r.numeric(v[2])};
            for(double x:pos) geometryRequire(std::abs(x)<=1000000,"Vertex exceeds supported coordinate range");
            mesh.positions.push_back(pos);
        }
        for(const auto& n:normals)
        {
            const auto v=r.fields(n,3);
            geometryRequire(v.size()==3,"Invalid polygon normal");
            const Vec3 normal={r.numeric(v[0]),r.numeric(v[1]),r.numeric(v[2])};
            for(double x:normal) geometryRequire(std::abs(x)<=1000000,"Normal exceeds supported range");
            mesh.faceNormals.push_back(normalized(normal));
        }
        for(const auto& record:optionalFields(r,f[modern?10:8],4096))
        {
            const auto values=r.fields(record,16);
            geometryRequire(values.size()==16,"Invalid inverse bind matrix");
            std::array<double,16> matrix;
            for(std::size_t i=0;i<16;++i)
            {
                matrix[i]=r.numeric(values[i]);
                geometryRequire(std::abs(matrix[i])<=1000000,"Inverse bind matrix exceeds supported range");
            }
            geometryRequire(std::abs(matrix[3])<=1e-5 && std::abs(matrix[7])<=1e-5 && std::abs(matrix[11])<=1e-5 && std::abs(matrix[15]-1)<=1e-5,
                "Non-affine inverse bind matrix");
            mesh.bindPoses.push_back(matrix);
        }
        mesh.skinned=!mesh.bindPoses.empty();
        const auto weights=optionalFields(r,f[modern?9:7],200000);
        geometryRequire(weights.empty() || weights.size()==mesh.positions.size(),"Mismatched skin weights");
        geometryRequire(!mesh.skinned || weights.size()==mesh.positions.size(),"Missing skin weights");
        for(const auto& record:weights)
        {
            const auto values=r.fields(record,8);
            geometryRequire(values.size()==8,"Invalid skin weight record");
            BoneWeight weight; double sum=0;
            for(std::size_t i=0;i<4;++i)
            {
                weight.weights[i]=r.numeric(values[i+4]);
                geometryRequire(weight.weights[i]>=0 && weight.weights[i]<=1.00001,"Invalid skin weight");
                geometryRequire(values[i].type==Token::Integer,"Invalid skin joint index");
                const bool negative=values[i].signedInteger && (values[i].integer>>63);
                if(weight.weights[i]>0)
                {
                    geometryRequire(!negative && values[i].integer<mesh.bindPoses.size(),"Skin joint index out of range");
                    weight.bones[i]=static_cast<int>(values[i].integer);
                }
                else
                {
                    // Unused joint slots may contain -1 or unsigned sentinels
                    weight.bones[i]=negative || values[i].integer>std::uint64_t(std::numeric_limits<int>::max()) ? -1 : static_cast<int>(values[i].integer);
                }
                sum+=weight.weights[i];
            }
            if(sum==0) ++mesh.unweightedVertices;
            else if(std::abs(sum-1)>1e-5) ++mesh.unnormalizedWeights;
            mesh.boneWeights.push_back(weight);
        }
        if(weights.empty()) mesh.unweightedVertices=mesh.positions.size();
        if(modern)
            for(std::size_t table=0;table<2;++table)
            {
                const auto values=optionalFields(r,f[6+table],1000000);
                for(const auto& value:values)
                {
                    geometryRequire(value.type==Token::Integer,"Invalid extra corner value");
                    mesh.cornerMetadata[table].push_back(r.value(value));
                }
            }
        std::vector<Corner> corners; corners.reserve(indices.size());
        for(std::size_t i=0;i<indices.size();++i)
        {
            const auto index=indexValue(r,indices[i],mesh.positions.size());
            double u=0,v=0;
            if(!uvs.empty())
            {
                const auto uv=r.fields(uvs[i],2);
                geometryRequire(uv.size()==2,"Invalid UV coordinate");
                u=r.numeric(uv[0]); v=r.numeric(uv[1]);
                geometryRequire(std::abs(u)<=100000 && std::abs(v)<=100000,"UV exceeds supported range");
            }
            const auto& p=mesh.positions[index];
            corners.push_back({p[0],p[1],p[2],u,v,index,{0,0,0}});
        }
        std::size_t start=0,work=0;
        for(std::size_t i=0;i<faceSizes.size();++i)
        {
            const auto n=indexValue(r,faceSizes[i],129);
            geometryRequire(n>=3 && start<=corners.size() && n<=corners.size()-start,"Invalid polygon corner count");
            const auto slot=static_cast<int>(indexValue(r,slots[i],4096));
            const auto polygon=triangulate(corners,start,n,work);
            if(polygon.nonPlanar) ++mesh.nonPlanarFaces;
            if(polygon.state!=PolygonState::Valid)
            {
                if(polygon.state==PolygonState::Degenerate) ++mesh.degenerateFaces;
                else ++mesh.rejectedFaces;
                mesh.skippedFaceIndices.push_back(i);
                start+=n; continue;
            }
            auto& out=mesh.triangles[slot];
            geometryRequire(polygon.triangles.size()<=200000-mesh.triangleCount,"Mesh triangle budget exceeded");
            for(const auto& triangle:polygon.triangles)
            {
                auto normal=mesh.faceNormals.empty()?Vec3{0,0,0}:mesh.faceNormals[i];
                if(dot(normal,normal)==0)
                    normal=normalized(cross(subtract(position(corners[triangle[1]]),position(corners[triangle[0]])),subtract(position(corners[triangle[2]]),position(corners[triangle[0]]))));
                for(auto index:triangle)
                {
                    auto corner=corners[index]; corner.normal=normal; out.push_back(corner);
                }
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
        if(kind==Kind::Project)
        {
            out.settingsJson=r.json(root[0]);
            const auto settings=r.fields(root[0],64);
            const char* names[]={"width","height","fps","startFrame","endFrame"};
            for(std::size_t i=0;i<5 && i<settings.size();++i) out.projectSettings[names[i]]=r.value(settings[i]);
        }
        std::set<std::string> nodeIds;
        for(const auto& item:r.fields(root[1],100000))
        {
            const auto f=r.fields(item,32);
            geometryRequire(f.size()>=5,"Invalid scene node");
            SceneNode node; node.id=r.value(f[0]); node.name=r.value(f[1]); node.parent=r.value(f[3]); node.visible=r.boolean(f[4]);
            geometryRequire(!node.id.empty() && nodeIds.insert(node.id).second,"Missing or duplicate scene node ID");
            for(const auto& component:r.fields(f[2],1024))
            {
                const auto c=r.fields(component,32);
                geometryRequire(c.size()>=2,"Invalid component");
                const auto name=r.value(c[0]);
                geometryRequire(!name.empty(),"Missing component type");
                node.components.push_back(name);
                const auto data=properties(r,c[1]);
                const bool inserted=node.componentProperties.emplace(name,data).second;
                if(!inserted)
                {
                    ++node.duplicateComponents;
                    geometryRequire(name!="PTransform" && name!="PMeshRenderer","Ambiguous duplicate transform or mesh component");
                }
                node.componentRecords.push_back(r.json(component));
                if(name=="PTransform") node.transform=data;
                if(name=="PMeshRenderer") node.mesh=data;
            }
            out.nodes.push_back(std::move(node));
        }
        if(kind==Kind::Project)
            for(const auto& item:r.fields(root[2],10000))
            {
                const auto f=r.fields(item,32);
                geometryRequire(f.size()>=3,"Invalid material");
                const auto id=r.value(f[0]);
                geometryRequire(!id.empty() && out.materials.emplace(id,properties(r,f[2])).second,"Missing or duplicate material ID");
            }
        if(kind==Kind::Object || !out.modern)
        {
            std::size_t total=0,totalVertices=0;
            for(const auto& item:r.fields(root[kind==Kind::Object?2:3],10000))
            {
                auto m=readMesh(r,item,out.modern);
                geometryRequire(m.triangleCount<=1000000-total,"Document triangle budget exceeded");
                total+=m.triangleCount;
                geometryRequire(m.positions.size()<=1000000-totalVertices,"Document source vertex budget exceeded");
                totalVertices+=m.positions.size();
                const auto id=m.id;
                geometryRequire(out.meshes.emplace(id,std::move(m)).second,"Duplicate mesh ID");
            }
        }
        // Legacy project tails are valid records; validate and preserve rather than silently ignore
        while(!r.done())
        {
            geometryRequire(out.trailingRecords<100000,"Trailing record budget exceeded");
            out.trailingJson.push_back(r.json(r.next())); ++out.trailingRecords;
        }
        return out;
    }
}
