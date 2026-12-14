#include "../../CppProject/Prisma/PrismaGeometry.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace MotionForge::Prisma;

int main(int argc,char** argv)
{
    if(argc==3)
    {
        std::ifstream f(argv[1],std::ios::binary);
        if(!f) return 2;
        Bytes data((std::istreambuf_iterator<char>(f)),{});
        auto d=readGeometry(data,std::string(argv[2])=="proj"?Kind::Project:Kind::Object);
        std::size_t triangles=0,skinned=0;
        for(const auto& m:d.meshes) {triangles+=m.second.triangleCount;skinned+=m.second.skinned;}
        std::cout<<d.nodes.size()<<" nodes, "<<d.meshes.size()<<" meshes, "<<triangles<<" triangles, "<<skinned<<" skinned meshes\n";
        return 0;
    }
    // Legacy triangle, with 3 positions and independent UV corners.
    Bytes b={0x25,0x20,0,0,0x94,0x90,0x90,0x90,0x91,0x99,0,
        0x91,0,0x91,3,0x91,0x93,0,0,1,0x93,0,1,2,
        0x93,0x92,0,0,0x92,1,0,0x92,0,1,
        0x93,0x93,0,0,0,0x93,1,0,0,0x93,0,1,0,0x90,0x90};
    auto d=readGeometry(b,Kind::Project);
    assert(d.meshes.size()==1 && d.meshes.at("0").triangleCount==1);
    auto& v=d.meshes.at("0").triangles.at(0);
    assert(v.size()==3 && v[1].x==1 && v[1].u==1 && v[2].y==1 && v[2].v==1);
    b[21]=9; // Out-of-range corner index
    bool failed=false;
    try {readGeometry(b,Kind::Project);} catch(const std::exception&) {failed=true;}
    assert(failed);
    std::cout<<"Prisma geometry tests passed\n";
}
