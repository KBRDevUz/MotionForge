#include "../../CppProject/MeshImport/MeshImportCore.hpp"
#include <cassert>
#include <iostream>
using namespace MotionForge::MeshImport;
template<class F> void rejects(F fn) {bool failed=false;try{fn();}catch(const std::exception&){failed=true;}assert(failed);}
void append32(std::string& b,uint32_t v){for(int i=0;i<4;++i)b.push_back(static_cast<char>(v>>(8*i)));}
int main(){
    const auto mesh=parseObj("mtllib sample.mtl\no Panel\nv 0 0 0\nv 2 0 0\nv 2 2 0\nv 1 1 0\nv 0 2 0\nvt .25 .75\nusemtl Red\nf -5/1 -4/1 -3/1 -2/1 -1/1\nusemtl Blue\nf 1 2 4\n");
    assert(mesh.triangles==4&&mesh.groups.size()==2&&mesh.libraries.at(0)=="sample.mtl");
    assert(mesh.groups[0].material=="Red"&&mesh.groups[0].corners.size()==9);
    for(const auto& c:mesh.groups[0].corners){assert(c.uv[0]==.25&&c.uv[1]==.25);assert(c.normal[2]>.99);}
    rejects([]{parseObj("v 0 0 0\nv 1 0 0\nf 1 2 0\n");});
    rejects([]{parseObj("v 0 0 0\nv 1 0 0\nv 2 0 0\nf 1 2 3\n");});
    rejects([]{parseObj("v nan 0 0\n");});
    std::string binary;append32(binary,0x46546c67);append32(binary,2);append32(binary,32);append32(binary,4);append32(binary,0x4e4f534a);binary+="{}  ";append32(binary,0);append32(binary,0x004e4942);
    assert(glbChunks(binary).json=="{}  ");
    rejects([&]{glbChunks(std::string_view(binary).substr(0,23));});
    auto bad=binary;bad[12]=8;rejects([&]{glbChunks(bad);});
    const std::string uv{char(0),char(255),char(128),char(64)};
    Accessor a{uv,2,2,2,0,5121,true};a.validate();assert(a.get(0,1)==1&&std::abs(a.get(1,0)-128./255.)<1e-10);
    a.count=3;rejects([&]{a.validate();});
    std::string f;append32(f,0x3f800000);Accessor p{f,1,1,4,0,5126,false};p.validate();assert(p.get(0,0)==1);
    append32(f,0x7f800000);p.data=f;p.count=2;p.validate();rejects([&]{p.get(1,0);});
    const auto strip=gltfTriangles({0,1,2,3},5);assert(strip.size()==2&&strip[1][0]==2&&strip[1][1]==1);
    rejects([]{gltfTriangles({0,1},4);});
    std::cout<<"OBJ and glTF parser: polygon, materials, UV, normals, bounds and malformed input tests passed\n";
}
