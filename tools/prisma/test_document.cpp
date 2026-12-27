#include "../../CppProject/Prisma/PrismaDocument.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <functional>

using namespace MotionForge::Prisma;
namespace
{
    void rejects(const std::function<void()>& operation)
    {
        bool failed=false;
        try { operation(); } catch(const std::runtime_error&) { failed=true; }
        assert(failed);
    }
    Bytes wrap(std::initializer_list<std::uint8_t> payload)
    {
        Bytes bytes{0x14,0xd3,0x82,0x18}; bytes.insert(bytes.end(),payload); return bytes;
    }
    Bytes text(const std::string& value)
    {
        assert(value.size()<32);
        Bytes bytes{static_cast<std::uint8_t>(0xa0+value.size())};
        bytes.insert(bytes.end(),value.begin(),value.end()); return bytes;
    }
    Bytes array(const std::vector<Bytes>& values)
    {
        assert(values.size()<16);
        Bytes bytes{static_cast<std::uint8_t>(0x90+values.size())};
        for(const auto& value:values) bytes.insert(bytes.end(),value.begin(),value.end());
        return bytes;
    }
}
int main(int argc,char** argv)
{
    if(argc==3)
    {
        std::ifstream f(argv[1],std::ios::binary);
        if(!f) return 2;
        const Bytes bytes((std::istreambuf_iterator<char>(f)),{});
        const std::string kind=argv[2];
        try
        {
            const auto doc=readDocument(bytes,kind=="proj"?Kind::Project:kind=="pobject"?Kind::Object:Kind::Clip);
            std::cout<<doc.objects.size()<<" objects, "<<doc.meshes<<" meshes, "<<doc.materials<<" materials, "<<doc.trailingRecords<<" trailing records\n";
        }
        catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
        return 0;
    }
    Bytes modern={0x14,0xd3,0x82,0x18,0x95,0x90,0x91,0x94,0xa1,'a',0xa1,'N',0x90,0xc0,0x90,0x90,0xc0};
    auto d=readDocument(modern,Kind::Project);
    assert(d.modern && d.objects.size()==1 && d.objects[0].id=="a" && d.objects[0].name=="N");
    auto hamburger=modern; hamburger[3]=0x1b;
    assert(readDocument(hamburger,Kind::Project).objects.size()==1);
    auto unsupported=hamburger; unsupported[3]=0x1c;
    rejects([&]{readDocument(unsupported,Kind::Project);});
    const auto object821b=array({text("id"),array({}),array({})});
    Bytes newObject{0x14,0xd3,0x82,0x1b};
    newObject.insert(newObject.end(),object821b.begin(),object821b.end());
    assert(readDocument(newObject,Kind::Object).modern);
    // Regression: a real 2026 .prisma uses 14d381b5 / 14d381b6,
    // with a four-field .pobject root containing an asset reference table.
    for(const std::uint8_t revision:{std::uint8_t(0xb5),std::uint8_t(0xb6)})
    {
        auto project=modern; project[2]=0x81; project[3]=revision;
        const auto parsed=readDocument(project,Kind::Project);
        assert(parsed.modern && parsed.objects.size()==1);
        const auto objectRoot=array({text("object-id"),array({}),array({}),array({text("shared-id")})});
        Bytes object{0x14,0xd3,0x81,revision};
        object.insert(object.end(),objectRoot.begin(),objectRoot.end());
        const auto parsedObject=readDocument(object,Kind::Object);
        assert(parsedObject.modern && parsedObject.objects.empty() && parsedObject.meshes==0);
        object.pop_back();
        rejects([&]{readDocument(object,Kind::Object);});
    }
    const Bytes old={0x25,0x20,0,0,0x94,0x90,0x91,0x94,0x01,0xa1,'B',0x90,0xff,0x90,0x90,0xc3};
    d=readDocument(old,Kind::Project);
    assert(!d.modern && d.objects[0].parent=="-1" && d.trailingRecords==1);
    auto december=old;december[0]=0x26;
    assert(readDocument(december,Kind::Project).objects.size()==1);
    december[0]=0x27;rejects([&]{readDocument(december,Kind::Project);});
    const Bytes duplicate={0x14,0xd3,0x82,0x18,0x95,0x90,0x92,
        0x94,0xa1,'a',0xa1,'N',0x90,0xc0,0x94,0xa1,'a',0xa1,'M',0x90,0xc0,0x90,0x90,0xc0};
    rejects([&]{readDocument(duplicate,Kind::Project);});
    for(const auto& bad:{Bytes{},Bytes{0x14,0xd3,0x82,0x18},wrap({0xdd,0xff,0xff,0xff,0xff}),wrap({0x95,0x90}),wrap({0xc1}),
        wrap({0xca,0,0}),wrap({0xc5,0,3,1}),wrap({0xc7,3,0,1}),wrap({0xd8,0,1})})
        rejects([&]{Reader reader(bad); reader.next();});
    auto truncated=modern; truncated.push_back(0xd9);
    rejects([&]{readDocument(truncated,Kind::Project);});
    auto invalidVersion=modern; invalidVersion[0]=0;
    rejects([&]{readDocument(invalidVersion,Kind::Project);});

    // Preflight must accept the typed transform maps already understood by scene conversion
    const Bytes position{0x83,0xa1,'x',1,0xa1,'y',2,0xa1,'z',3};
    const Bytes rotation{0x83,0xa1,'x',0,0xa1,'y',90,0xa1,'z',0};
    const Bytes scale{0x83,0xa1,'x',2,0xa1,'y',3,0xa1,'z',4};
    const auto transform=array({text("PTransform"),array({
        array({text("localPosition"),position}),
        array({text("localEulerAnglesHint"),rotation}),
        array({text("localScale"),scale})})});
    const auto typedNodes=array({array({text("typed"),text("Typed transform"),array({transform}),Bytes{0xff},Bytes{0xc3}})});
    for(bool modernFormat:{false,true})
    {
        const auto root=modernFormat ? array({array({}),typedNodes,array({}),array({}),Bytes{0xc0}}) :
            array({array({}),typedNodes,array({}),array({})});
        Bytes project=modernFormat ? Bytes{0x14,0xd3,0x82,0x18} : Bytes{0x25,0x20,0,0};
        project.insert(project.end(),root.begin(),root.end());
        const auto typed=readDocument(project,Kind::Project);
        assert(typed.modern==modernFormat && typed.objects.size()==1);
        assert(typed.objects[0].position=="{\"x\":1,\"y\":2,\"z\":3}");
        assert(typed.objects[0].rotation=="{\"x\":0,\"y\":90,\"z\":0}");
        assert(typed.objects[0].scale=="{\"x\":2,\"y\":3,\"z\":4}");
    }
    auto nested=wrap({0x90}); nested.resize(4);
    for(int i=0;i<98;++i) nested.push_back(0x91);
    nested.push_back(0xc0);
    rejects([&]{Reader reader(nested); reader.next();});

    // Native scalar types and map iteration retain exact types and do not consume the following record
    auto bytes=wrap({0x82,0xa1,'a',0xc3,0xa1,'b',0xca,0x3f,0xc0,0,0,0xc2});
    Reader reader(bytes); const auto map=reader.next(); const auto items=reader.pairs(map);
    assert(items.size()==2 && reader.value(items[0].first)=="a" && reader.boolean(items[0].second));
    assert(reader.numeric(items[1].second)==1.5 && reader.value(items[1].second)=="1.5");
    assert(reader.json(map)=="{\"a\":true,\"b\":1.5}");
    rejects([&]{reader.fields(map);});
    assert(!reader.boolean(reader.next()) && reader.done());
    auto mapBytes=wrap({0x82,0x01,0xc3,0x02,0xc0});
    Reader nonStringMap(mapBytes);
    assert(nonStringMap.json(nonStringMap.next())=="{\"$map\":[[1,true],[2,null]]}");
    mapBytes=wrap({0x82,0xa1,'x',0x01,0xa1,'x',0x02});
    Reader repeatedMap(mapBytes);
    assert(repeatedMap.json(repeatedMap.next())=="{\"$map\":[[\"x\",1],[\"x\",2]]}");

    // Integer IDs must never round through floating point
    auto integerBytes=wrap({0x92,0xcf,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xd3,0x80,0,0,0,0,0,0,0});
    Reader ids(integerBytes); const auto ints=ids.fields(ids.next());
    assert(ids.value(ints[0])=="18446744073709551615" && ids.value(ints[1])=="-9223372036854775808");
    auto textBytes=wrap({0xa5,'"','\\','\n',0,'x'});
    Reader escaped(textBytes); const auto text=escaped.next();
    assert(escaped.value(text).size()==5 && escaped.json(text)=="\"\\\"\\\\\\u000a\\u0000x\"");
    rejects([&]{escaped.json(text,5);});

    // Infinity is meaningful for stepped curve tangents, but is forbidden by default for geometry
    auto floatBytes=wrap({0x92,0xcb,0x7f,0xf0,0,0,0,0,0,0,0xcb,0x7f,0xf8,0,0,0,0,0,0});
    Reader numbers(floatBytes); const auto floats=numbers.fields(numbers.next());
    rejects([&]{numbers.numeric(floats[0]);});
    rejects([&]{numbers.numeric(floats[1]);});
    assert(std::isinf(numbers.numeric(floats[0],false)) && std::isnan(numbers.numeric(floats[1],false)));
    assert(numbers.json(floats[0])=="{\"$number\":\"Infinity\"}" && numbers.json(floats[1])=="{\"$number\":\"NaN\"}");

    // Unrecognized binary and extension fields survive metadata export losslessly
    auto binaryBytes=wrap({0x92,0xc4,3,0,0xff,0x7f,0xd5,0xff,0,0x42});
    Reader binary(binaryBytes); const auto values=binary.fields(binary.next());
    assert(binary.json(values[0])=="{\"$binary\":\"00ff7f\"}");
    assert(binary.json(values[1])=="{\"$extension\":\"0042\",\"type\":-1}");
    assert(binary.raw(values[0])==Bytes({0xc4,3,0,0xff,0x7f}));
    std::cout<<"Prisma document tests passed (typed scalars, maps, integer IDs, metadata preservation and malformed input)\n";
}

