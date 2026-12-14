#include "../../CppProject/Prisma/PrismaDocument.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace MotionForge::Prisma;

int main(int argc,char** argv)
{
    if (argc==3)
    {
        std::ifstream f(argv[1],std::ios::binary);
        if (!f) return 2;
        Bytes bytes((std::istreambuf_iterator<char>(f)),{});
        const std::string k=argv[2];
        const auto doc=readDocument(bytes,k=="proj"?Kind::Project:k=="pobject"?Kind::Object:Kind::Clip);
        std::cout<<doc.objects.size()<<" objects, "<<doc.meshes<<" meshes, "<<doc.materials<<" materials, "<<doc.trailingRecords<<" trailing records\n";
        return 0;
    }
    Bytes modern={0x14,0xd3,0x82,0x18,0x95,0x90,0x91,0x94,0xa1,'a',0xa1,'N',0x90,0xc0,0x90,0x90,0xc0};
    auto d=readDocument(modern,Kind::Project);
    assert(d.modern && d.objects.size()==1 && d.objects[0].id=="a" && d.objects[0].name=="N");
    Bytes old={0x25,0x20,0,0,0x94,0x90,0x91,0x94,0x01,0xa1,'B',0x90,0xff,0x90,0x90,0xc3};
    d=readDocument(old,Kind::Project);
    assert(!d.modern && d.objects[0].parent=="-1" && d.trailingRecords==1);
    for (auto bad: {Bytes{},Bytes{0x14,0xd3,0x82,0x18,0xdd,0xff,0xff,0xff,0xff},Bytes{0x14,0xd3,0x82,0x18,0x95,0x90}})
    {
        bool failed=false;
        try { readDocument(bad,Kind::Project); } catch (const std::exception&) { failed=true; }
        assert(failed);
    }
    std::cout<<"Prisma document tests passed\n";
}
