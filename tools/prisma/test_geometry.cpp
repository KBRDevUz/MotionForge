#include "../../CppProject/Prisma/PrismaGeometry.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <functional>
using namespace MotionForge::Prisma;

namespace
{
    Bytes integer(int n)
    {
        if(n>=0 && n<128) return {static_cast<std::uint8_t>(n)};
        if(n>=-32 && n<0) return {static_cast<std::uint8_t>(n)};
        const auto u=static_cast<std::uint32_t>(n);
        return {0xd2,static_cast<std::uint8_t>(u>>24),static_cast<std::uint8_t>(u>>16),static_cast<std::uint8_t>(u>>8),static_cast<std::uint8_t>(u)};
    }
    Bytes real(double value)
    {
        std::uint64_t bits=0; std::memcpy(&bits,&value,sizeof(bits));
        Bytes out{0xcb};
        for(int i=7;i>=0;--i) out.push_back(static_cast<std::uint8_t>(bits>>(i*8)));
        return out;
    }
    Bytes text(const std::string& s)
    {
        assert(s.size()<256);
        Bytes out;
        if(s.size()<32) out.push_back(static_cast<std::uint8_t>(0xa0+s.size()));
        else { out.push_back(0xd9); out.push_back(static_cast<std::uint8_t>(s.size())); }
        out.insert(out.end(),s.begin(),s.end()); return out;
    }
    Bytes array(const std::vector<Bytes>& fields)
    {
        assert(fields.size()<65536);
        Bytes out;
        if(fields.size()<16) out.push_back(static_cast<std::uint8_t>(0x90+fields.size()));
        else { out.push_back(0xdc); out.push_back(static_cast<std::uint8_t>(fields.size()>>8)); out.push_back(static_cast<std::uint8_t>(fields.size())); }
        for(const auto& field:fields) out.insert(out.end(),field.begin(),field.end());
        return out;
    }
    Bytes vector3(double x,double y,double z) { return array({real(x),real(y),real(z)}); }
    Bytes document(const Bytes& meshes,bool modern=false,const Bytes& nodes=array({}),const Bytes& materials=array({}))
    {
        Bytes out=modern?Bytes{0x14,0xd3,0x82,0x18}:Bytes{0x25,0x20,0,0};
        const auto root=modern?array({array({}),nodes,meshes}):array({array({}),nodes,materials,meshes});
        out.insert(out.end(),root.begin(),root.end()); return out;
    }
    struct MeshFixture
    {
        bool modern=false;
        std::vector<Bytes> positions={vector3(0,0,0),vector3(1,0,0),vector3(0,1,0)};
        std::vector<Bytes> corners={integer(0),integer(1),integer(2)};
        std::vector<Bytes> uvs={array({real(0),real(0)}),array({real(1),real(0)}),array({real(0),real(1)})};
        std::vector<Bytes> sizes={integer(3)},slots={integer(0)},normals={vector3(0,0,0)};
        std::vector<Bytes> weights,binds;
        Bytes bytes() const
        {
            std::vector<Bytes> f={integer(0),array(slots),array(sizes),array(normals),array(corners),array(uvs)};
            if(modern) { f.push_back(array({integer(72)})); f.push_back(array({})); }
            f.push_back(array(positions)); f.push_back(array(weights)); f.push_back(binds.empty()?Bytes{0xc0}:array(binds));
            return document(array({array(f)}),modern);
        }
        GeometryDocument read() const { return readGeometry(bytes(),modern?Kind::Object:Kind::Project); }
        void polygon(const std::vector<std::array<double,3>>& points)
        {
            positions.clear(); corners.clear(); uvs.clear();
            for(std::size_t i=0;i<points.size();++i)
            {
                positions.push_back(vector3(points[i][0],points[i][1],points[i][2]));
                corners.push_back(integer(static_cast<int>(i)));
                uvs.push_back(array({real(double(i)/points.size()),real(0.25)}));
            }
            sizes={integer(static_cast<int>(points.size()))}; slots={integer(0)}; normals={vector3(0,0,0)};
        }
    };
    void rejects(const std::function<void()>& operation)
    {
        bool failed=false;
        try { operation(); } catch(const std::runtime_error&) { failed=true; }
        assert(failed);
    }
    double triangleArea(const Corner& a,const Corner& b,const Corner& c)
    {
        return ((b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x))/2;
    }
    Bytes identity()
    {
        std::vector<Bytes> values;
        for(unsigned i=0;i<16;++i) values.push_back(real(i%5==0?1:0));
        return array(values);
    }
    Bytes weight(int bone,double amount=1)
    {
        return array({integer(bone),integer(-1),integer(999999),integer(0),real(amount),real(0),real(0),real(0)});
    }
    Bytes node(const std::string& id,const std::vector<Bytes>& components={})
    {
        return array({text(id),text("Node"),array(components),integer(-1),Bytes{0xc3}});
    }
}

int main(int argc,char** argv)
{
    if(argc==3)
    {
        std::ifstream f(argv[1],std::ios::binary);
        if(!f) return 2;
        const Bytes data((std::istreambuf_iterator<char>(f)),{});
        try
        {
            const auto d=readGeometry(data,std::string(argv[2])=="proj"?Kind::Project:Kind::Object);
            std::size_t triangles=0,skinned=0,degenerate=0,rejected=0,nonplanar=0;
            for(const auto& m:d.meshes)
            {
                triangles+=m.second.triangleCount; skinned+=m.second.skinned;
                degenerate+=m.second.degenerateFaces; rejected+=m.second.rejectedFaces; nonplanar+=m.second.nonPlanarFaces;
            }
            std::cout<<d.nodes.size()<<" nodes, "<<d.meshes.size()<<" meshes, "<<triangles<<" triangles, "<<skinned
                <<" skinned meshes, "<<degenerate<<" degenerate faces, "<<rejected<<" rejected faces, "<<nonplanar<<" non-planar faces\n";
        }
        catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
        return 0;
    }
    MeshFixture fixture;
    // B5/B6 exports add a fourth .pobject field of shared asset IDs.
    for(const std::uint8_t revision:{std::uint8_t(0xb5),std::uint8_t(0xb6)})
    {
        auto modernFixture=fixture;modernFixture.modern=true;
        auto bytes=modernFixture.bytes();bytes[2]=0x81;bytes[3]=revision;
        assert(bytes[4]==0x93);bytes[4]=0x94;bytes.push_back(0x90);
        const auto converted=readGeometry(bytes,Kind::Object);
        assert(converted.modern && converted.meshes.size()==1 && converted.meshes.at("0").triangleCount==1);
    }
    auto december=fixture.bytes();december[0]=0x26;
    assert(readGeometry(december,Kind::Project).meshes.at("0").triangleCount==1);
    december[0]=0x27;rejects([&]{readGeometry(december,Kind::Project);});
    auto d=fixture.read();
    const auto& triangle=d.meshes.at("0").triangles.at(0);
    assert(triangle.size()==3 && triangle[1].x==1 && triangle[1].u==1 && triangle[2].y==1 && triangle[2].v==1);
    assert(triangle[1].positionIndex==1 && triangle[0].normal[2]==1);
    fixture.normals={vector3(0,0,4)};
    assert(fixture.read().meshes.at("0").triangles.at(0)[0].normal[2]==1);

    // A concave L polygon must keep area 3, with every triangle inside and source winding unchanged
    const std::vector<std::array<double,3>> concave={{{0,0,0}},{{2,0,0}},{{2,1,0}},{{1,1,0}},{{1,2,0}},{{0,2,0}}};
    for(bool clockwise:{false,true})
    {
        auto points=concave;
        if(clockwise) std::reverse(points.begin(),points.end());
        fixture.polygon(points);
        const auto mesh=fixture.read().meshes.at("0");
        assert(mesh.triangleCount==4 && mesh.rejectedFaces==0);
        double sum=0;
        const auto& v=mesh.triangles.at(0);
        for(std::size_t i=0;i<v.size();i+=3)
        {
            const double area=triangleArea(v[i],v[i+1],v[i+2]);
            assert(clockwise?area<0:area>0); sum+=area;
            const double x=(v[i].x+v[i+1].x+v[i+2].x)/3,y=(v[i].y+v[i+1].y+v[i+2].y)/3;
            assert(x<=1 || y<=1);
        }
        assert(std::abs(sum-(clockwise?-3:3))<1e-12);
    }
    fixture.polygon({{{0,0,0}},{{1,0,0}},{{1,1,0.2}},{{0,1,0}}});
    assert(fixture.read().meshes.at("0").nonPlanarFaces==1);
    fixture.polygon({{{0,0,0}},{{1,1,0}},{{0,1,0}},{{1,0,0}}});
    auto mesh=fixture.read().meshes.at("0");
    assert(mesh.rejectedFaces==1 && mesh.triangleCount==0 && mesh.skippedFaceIndices==std::vector<std::size_t>{0});
    fixture.polygon({{{0,0,0}},{{1,0,0}},{{2,0,0}}});
    assert(fixture.read().meshes.at("0").degenerateFaces==1);
    fixture.polygon({{{0,0,0}},{{1e-9,0,0}},{{0,1e-9,0}}});
    assert(fixture.read().meshes.at("0").triangleCount==1);
    fixture.polygon({{{0,0,0}},{{0.5,0,0}},{{1,0,0}},{{1,1,0}},{{0,1,0}}});
    assert(fixture.read().meshes.at("0").triangleCount==3);

    // Skin weights are attached to source positions, independent of duplicated UV corners
    fixture=MeshFixture{}; fixture.modern=true;
    fixture.binds={identity()}; fixture.weights={weight(0),weight(0),weight(0)};
    fixture.corners={integer(0),integer(1),integer(2),integer(2),integer(1),integer(0)};
    fixture.uvs={array({real(0),real(0)}),array({real(1),real(0)}),array({real(0),real(1)}),array({real(.5),real(.5)}),array({real(.25),real(.75)}),array({real(.75),real(.25)})};
    fixture.sizes={integer(3),integer(3)}; fixture.slots={integer(0),integer(1)}; fixture.normals={vector3(0,0,1),vector3(0,0,-1)};
    mesh=fixture.read().meshes.at("0");
    assert(mesh.skinned && mesh.bindPoses.size()==1 && mesh.boneWeights.size()==3 && mesh.positions.size()==3);
    assert(mesh.triangles.at(0)[0].positionIndex==mesh.triangles.at(1)[2].positionIndex);
    assert(mesh.triangles.at(0)[0].u!=mesh.triangles.at(1)[2].u);
    assert(mesh.boneWeights[0].bones[1]==-1 && mesh.boneWeights[0].bones[2]==999999);
    assert(mesh.cornerMetadata[0]==std::vector<std::string>{"72"});
    fixture.weights[0]=weight(0,0.4);
    assert(fixture.read().meshes.at("0").unnormalizedWeights==1);
    fixture.weights[0]=weight(99);
    rejects([&]{fixture.read();});
    fixture.weights[0]=weight(0,-0.1);
    rejects([&]{fixture.read();});
    fixture.weights[0]=weight(0,std::numeric_limits<double>::infinity());
    rejects([&]{fixture.read();});
    fixture.weights[0]=weight(0); fixture.weights.pop_back();
    rejects([&]{fixture.read();});
    fixture=MeshFixture{}; fixture.weights={weight(999,0),weight(-1,0),weight(0,0)};
    mesh=fixture.read().meshes.at("0");
    assert(!mesh.skinned && mesh.unweightedVertices==3);
    fixture.binds={identity()};
    auto badMatrix=fixture.binds[0];
    // Replace the final affine element with a zero double
    std::fill(badMatrix.end()-8,badMatrix.end(),0); fixture.binds={badMatrix};
    rejects([&]{fixture.read();});

    // Structural errors must fail before any renderer buffer is produced
    fixture=MeshFixture{}; fixture.corners[1]=integer(9);
    rejects([&]{fixture.read();});
    fixture=MeshFixture{}; fixture.sizes[0]=integer(4);
    rejects([&]{fixture.read();});
    fixture=MeshFixture{}; fixture.uvs.pop_back();
    rejects([&]{fixture.read();});
    fixture=MeshFixture{}; fixture.positions[0]=vector3(std::numeric_limits<double>::quiet_NaN(),0,0);
    rejects([&]{fixture.read();});
    fixture=MeshFixture{}; fixture.positions[0]=vector3(1000001,0,0);
    rejects([&]{fixture.read();});
    fixture=MeshFixture{}; fixture.uvs.clear();
    assert(fixture.read().meshes.at("0").triangles.at(0)[1].u==0);
    rejects([&]{readGeometry(Bytes{},Kind::Project);});
    rejects([&]{readGeometry(Bytes{0x25,0x20,0,0},Kind::Project);});
    rejects([&]{readGeometry(document(array({})),Kind::Clip);});
    rejects([&]{readGeometry(document(array({}),false,array({node("same"),node("same")})),Kind::Project);});
    const auto mat=array({integer(2),text("material"),array({})});
    rejects([&]{readGeometry(document(array({}),false,array({}),array({mat,mat})),Kind::Project);});

    // Preserve unfamiliar components and native scalar/structured property types
    const auto component=array({text("PCamera"),array({
        array({text("enabled"),Bytes{0xc3}}),array({text("fov"),real(55.5)}),
        array({text("unknown"),array({integer(1),integer(2)})})})});
    d=readGeometry(document(array({}),false,array({node("camera",{component,component})})),Kind::Project);
    assert(d.nodes[0].componentProperties.at("PCamera").at("enabled")=="true");
    assert(d.nodes[0].componentProperties.at("PCamera").at("fov")=="55.5");
    assert(d.nodes[0].componentProperties.at("PCamera").at("unknown")=="[1,2]");
    assert(d.nodes[0].duplicateComponents==1 && d.nodes[0].componentRecords.size()==2);
    auto legacy=document(array({})); legacy.push_back(0xc3);
    d=readGeometry(legacy,Kind::Project);
    assert(d.trailingRecords==1 && d.trailingJson[0]=="true");
    legacy.push_back(0xd9);
    rejects([&]{readGeometry(legacy,Kind::Project);});
    std::cout<<"Prisma geometry tests passed (concave polygons, skin/UV seams, normals, metadata and malformed input)\n";
}

