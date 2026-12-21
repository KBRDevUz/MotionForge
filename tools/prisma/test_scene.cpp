#include "../../CppProject/Prisma/PrismaModel.hpp"
#include "../../CppProject/Prisma/PrismaTransform.hpp"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QTemporaryDir>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <iostream>

using namespace MotionForge::Prisma;

namespace
{
    using A=QJsonArray;
    using O=QJsonObject;
    bool close(double a,double b) { return std::abs(a-b)<1e-8; }
    void encode(QByteArray& bytes,const QJsonValue& value)
    {
        const auto byte=[&](unsigned n){bytes.append(static_cast<char>(n));};
        const auto word=[&](unsigned n){byte(n>>8);byte(n);};
        if(value.isNull() || value.isUndefined()) byte(0xc0);
        else if(value.isBool()) byte(value.toBool()?0xc3:0xc2);
        else if(value.isDouble())
        {
            const double n=value.toDouble();
            if(n==std::floor(n) && n>=-2147483648. && n<=2147483647.)
            {
                if(n>=0 && n<128) byte(static_cast<unsigned>(n));
                else if(n>=-32 && n<0) byte(static_cast<unsigned>(static_cast<int>(n)));
                else
                {
                    byte(0xd2);const auto bits=static_cast<std::uint32_t>(static_cast<int>(n));
                    for(int shift=24;shift>=0;shift-=8) byte(bits>>shift);
                }
            }
            else
            {
                byte(0xcb);std::uint64_t bits;std::memcpy(&bits,&n,sizeof(bits));
                for(int shift=56;shift>=0;shift-=8) byte(static_cast<unsigned>(bits>>shift));
            }
        }
        else if(value.isString())
        {
            const auto s=value.toString().toUtf8();assert(s.size()<65536);
            if(s.size()<32) byte(0xa0+static_cast<unsigned>(s.size()));
            else {byte(0xda);word(static_cast<unsigned>(s.size()));}
            bytes.append(s);
        }
        else if(value.isArray())
        {
            const auto list=value.toArray();assert(list.size()<65536);
            if(list.size()<16) byte(0x90+static_cast<unsigned>(list.size()));
            else {byte(0xdc);word(static_cast<unsigned>(list.size()));}
            for(const auto& child:list) encode(bytes,child);
        }
        else
        {
            const auto map=value.toObject();assert(map.size()<16);byte(0x80+static_cast<unsigned>(map.size()));
            for(auto i=map.begin();i!=map.end();++i) {encode(bytes,i.key());encode(bytes,i.value());}
        }
    }
    QByteArray document(const QJsonValue& value,bool modern=false)
    {
        QByteArray bytes=modern?QByteArray::fromHex("14d38218"):QByteArray::fromHex("25200000");
        encode(bytes,value);return bytes;
    }
    void write(const QString& path,const QByteArray& bytes)
    {
        QFile file(path);assert(file.open(QIODevice::WriteOnly));assert(file.write(bytes)==bytes.size());
    }
    QByteArray read(const QString& path)
    {
        QFile file(path);assert(file.open(QIODevice::ReadOnly));return file.readAll();
    }
    O json(const QString& path) {const auto parsed=QJsonDocument::fromJson(read(path));assert(parsed.isObject());return parsed.object();}
    A prop(const QString& name,const QString& value,const QJsonValue& curves=QJsonValue::Null) {return {name,value,curves};}
    QString vec(double x,double y,double z) {return QString::fromUtf8(QJsonDocument(O{{"x",x},{"y",y},{"z",z}}).toJson(QJsonDocument::Compact));}
    A curve(double start,double end,double frames=30,bool modern=false)
    {
        const double slope=(end-start)/frames;
        A first{0,start,slope,slope},last{frames,end,slope,slope};
        if(modern) {for(auto* key:{&first,&last}) {key->append(0);key->append(0);key->append(0);}}
        return {A{first,last},8,8};
    }
    A curves(const A& list,bool modern=false)
    {
        A out{list};if(modern) out.append(QJsonValue::Null);return out;
    }
    A node(const QString& id,const A& components,const QString& parent="-1",bool visible=true)
    {return {id,id,components,parent,visible};}
    A identity(double tx=0,double ty=0,double tz=0)
    {return {1,0,0,0,0,1,0,0,0,0,1,0,tx,ty,tz,1};}
    A mesh(bool modern=false,const QString& id="mesh")
    {
        A result{id,A{0,1},A{3,3},A{A{0,0,1},A{0,0,1}},A{0,1,2,0,2,3},
            A{A{0,0},A{1,0},A{1,1},A{0,0},A{1,1},A{0,1}}};
        if(modern) {result.append(A{});result.append(A{});}
        result.append(A{A{0,0,0},A{1,0,0},A{1,1,0},A{0,1,0}});
        result.append(A{A{0,-1,-1,-1,1,0,0,0},A{1,-1,-1,-1,1,0,0,0},
            A{0,1,-1,-1,.25,.75,0,0},A{1,-1,-1,-1,1,0,0,0}});
        result.append(A{identity(.5,1,2),identity()});return result;
    }
    O findTimeline(const O& scene,const QString& source)
    {
        for(const auto& item:scene.value("timelines").toArray())
            if(item.toObject().value("prisma_source_id").toString()==source) return item.toObject();
        assert(false);return {};
    }
    O findType(const O& scene,const QString& type)
    {
        for(const auto& item:scene.value("timelines").toArray())
            if(item.toObject().value("type").toString()==type) return item.toObject();
        assert(false);return {};
    }
    O findChild(const O& scene,const QString& source,const QString& type)
    {
        const auto parent=findTimeline(scene,source).value("id");
        for(const auto& item:scene.value("timelines").toArray())
        {
            const auto timeline=item.toObject();
            if(timeline.value("parent")==parent && timeline.value("type")==type) return timeline;
        }
        assert(false);return {};
    }
    O findMaterial(const O& scene,const QString& source,int slot)
    {
        const auto parent=findTimeline(scene,source).value("id");
        for(const auto& item:scene.value("timelines").toArray())
        {
            const auto timeline=item.toObject();
            if(timeline.value("parent")==parent && timeline.value("model_part_name").toString().endsWith("_material_"+QString::number(slot))) return timeline;
        }
        assert(false);return {};
    }
    void checkReferences(const O& scene)
    {
        QSet<QString> all,resources,templates,timelines;
        const auto collect=[&](const char* name,QSet<QString>& ids){
            for(const auto& item:scene.value(name).toArray())
            {
                const auto id=item.toObject().value("id").toString();
                assert(!id.isEmpty() && !all.contains(id));
                all.insert(id);ids.insert(id);
            }
        };
        collect("resources",resources);collect("templates",templates);collect("timelines",timelines);
        for(const auto& item:scene.value("templates").toArray())
            assert(resources.contains(item.toObject().value("model").toString()));
        for(const auto& item:scene.value("timelines").toArray())
        {
            const auto timeline=item.toObject();
            if(timeline.contains("parent")) assert(timelines.contains(timeline.value("parent").toString()));
            if(timeline.value("has_temp").toBool()) assert(templates.contains(timeline.value("temp").toString()));
            if(timeline.contains("part_of")) assert(timelines.contains(timeline.value("part_of").toString()));
            for(const auto& field:{"TEXTURE_OBJ","TEXTURE_NORMAL_OBJ","SOUND_OBJ"})
            {
                const auto ref=timeline.value("default_values").toObject().value(field);
                if(!ref.isUndefined() && !ref.isNull())
                    assert(resources.contains(ref.toString()));
            }
            for(const auto& part:timeline.value("parts").toArray()) assert(timelines.contains(part.toString()));
        }
    }
    O findPart(const A& parts,const QString& name)
    {
        for(const auto& item:parts)
        {
            const auto part=item.toObject();
            if(part.value("name").toString()==name) return part;
            const auto child=findPart(part.value("parts").toArray(),name);
            if(!child.isEmpty()) return child;
        }
        return {};
    }
    bool warning(const O& report,const QString& code)
    {
        for(const auto& item:report.value("warnings").toArray())
            if(item.toObject().value("code").toString()==code) return true;
        return false;
    }
    void checkAnimationCounts(const O& report)
    {
        for(const auto* key:{"sourceAnimationChannels","mappedAnimationChannels","unmappedAnimationChannels","emptyAnimationChannels"})
            assert(report.value(key).isDouble() && report.value(key).toDouble()>=0);
        assert(report.value("sourceAnimationChannels").toDouble()==report.value("mappedAnimationChannels").toDouble()+
            report.value("unmappedAnimationChannels").toDouble()+report.value("emptyAnimationChannels").toDouble());
    }
    O frame(const O& timeline,const char* key) {return timeline.value("keyframes").toObject().value(key).toObject();}
    TransformMatrix multiply(const TransformMatrix& a,const TransformMatrix& b)
    {
        TransformMatrix result{};
        for(unsigned c=0;c<4;++c) for(unsigned r=0;r<4;++r)
            for(unsigned k=0;k<4;++k) result[c*4+r]+=a[k*4+r]*b[c*4+k];
        return result;
    }
    TransformMatrix rotation(unsigned axis,double degrees)
    {
        TransformMatrix out{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        const double rad=degrees*std::acos(-1.)/180.,c=std::cos(rad),s=std::sin(rad);
        const unsigned u=(axis+1)%3,v=(axis+2)%3;
        out[u*4+u]=c;out[v*4+v]=c;out[u*4+v]=s;out[v*4+u]=-s;return out;
    }
    void testTransform()
    {
        // Check the complete basis change with nonuniform/negative scale and compound rotations
        for(int sample=0;sample<24;++sample)
        {
            const std::array<double,3> p{double(sample)-3,2,-5},e{17.+sample,41.-sample*2,-33.+sample*3},s{2.,-.5,3.};
            auto source=multiply(multiply(rotation(1,e[1]),rotation(0,e[0])),rotation(2,e[2]));
            for(unsigned col=0;col<3;++col) for(unsigned row=0;row<3;++row) source[col*4+row]*=s[col];
            for(unsigned i=0;i<3;++i) source[12+i]=p[i];
            const auto ne=nativeEuler(e),ns=nativeScale(s),np=nativePosition(p);
            auto native=multiply(multiply(rotation(2,-ne[2]),rotation(0,-ne[0])),rotation(1,-ne[1]));
            for(unsigned col=0;col<3;++col) for(unsigned row=0;row<3;++row) native[col*4+row]*=ns[col];
            for(unsigned i=0;i<3;++i) native[12+i]=np[i];
            const auto changed=nativeBindMatrix(source);
            for(unsigned i=0;i<16;++i) assert(close(changed[i],native[i]));
        }
    }
    void testCameraLights(const QDir& directory)
    {
        const A emptyCurve{A{},8,8};
        const A nodes{
            node("root",A{A{"PCamera",A{prop("fieldOfView","160",curves(A{curve(160,180)}))}}}),
            node("point",A{A{"PLight",A{prop("lightType","Point"),
                prop("Range","3",curves(A{curve(3,7)})),prop("Angle","30",curves(A{curve(30,60)})),
                prop("color","{\"r\":1,\"g\":1,\"b\":1}",curves(A{emptyCurve,emptyCurve,emptyCurve}))}}}),
            node("sun",A{A{"PLight",A{prop("lightType","Directional"),prop("intensity","1",curves(A{curve(1,2)})),
                prop("Range","10",curves(A{curve(10,20)})),prop("Angle","30",curves(A{curve(30,60)})),prop("Shadow","0.5")}}}),
            node("spot",A{A{"PLight",A{prop("lightType","Spot"),prop("Angle","30",curves(A{curve(30,180)})),
                prop("range","4",curves(A{curve(4,9)})),prop("Range","3",curves(A{curve(3,7)}))}}}),
            node("unknown",A{A{"PLight",A{prop("lightType","Area")}}})};
        const A materials{A{"unused","Unused",A{prop("alpha","0",curves(A{curve(0,1)}))}}};
        const auto path=directory.filePath("camera-light.proj"),output=directory.filePath("camera-light-output");
        const auto source=document(A{A{1280,720,30,0,30},nodes,materials,A{}});write(path,source);
        const auto scene=json(prepareScene(path,output,30));
        const auto report=json(QDir(output).filePath("motionforge-conversion-report.json"));
        checkReferences(scene);checkAnimationCounts(report);
        assert(report.value("mappedAnimationChannels").toInt()==6);
        assert(report.value("unmappedAnimationChannels").toInt()==4);
        assert(report.value("emptyAnimationChannels").toInt()==1 && report.value("sourceAnimationChannels").toInt()==11);
        for(const auto& diagnostic:report.value("warnings").toArray())
            assert(diagnostic.toObject().value("code").toString()!="unmapped_animation" ||
                diagnostic.toObject().value("detail").toString()!="point/light.color");
        assert(report.value("cameras").toInt()==1 && report.value("lights").toInt()==4);
        const auto camera=findChild(scene,"root","camera"),point=findChild(scene,"point","point_light");
        const auto sun=findChild(scene,"sun","point_light"),spot=findChild(scene,"spot","spot_light");
        assert(close(frame(camera,"0").value("CAM_FOV").toDouble(),160));
        assert(close(frame(camera,"30").value("CAM_FOV").toDouble(),170));
        assert(close(frame(point,"30").value("LIGHT_RANGE").toDouble(),112));
        assert(!frame(point,"30").contains("LIGHT_SPOT_RADIUS"));
        assert(close(frame(sun,"30").value("LIGHT_STRENGTH").toDouble(),2));
        assert(close(frame(sun,"30").value("LIGHT_RANGE").toDouble(),160000));
        assert(!frame(sun,"30").contains("LIGHT_SPOT_RADIUS"));
        assert(close(frame(spot,"0").value("LIGHT_SPOT_RADIUS").toDouble(),30));
        assert(close(frame(spot,"15").value("LIGHT_SPOT_RADIUS").toDouble(),105));
        assert(close(frame(spot,"30").value("LIGHT_SPOT_RADIUS").toDouble(),150));
        assert(close(frame(spot,"30").value("LIGHT_RANGE").toDouble(),112)); // Last source Range/range channel wins
        assert(warning(report,"overlapping_animation") && warning(report,"clamped_native_value"));
        assert(warning(report,"directional_light_approximation") && warning(report,"spot_angle_interpretation"));
        assert(warning(report,"unsupported_light_type") && warning(report,"light_shadow_control_preserved"));
        assert(warning(report,"unmapped_animation_target"));
        assert(read(path)==source);
    }
    void testAnimationNamespaces(const QDir& directory)
    {
        // Node IDs and material IDs overlap in real legacy files; one must not animate the other
        const A rgb{curve(1,0),curve(0,1),curve(0,0)};
        const A nodes{
            node("shared",A{A{"PLight",A{prop("lightType","Point"),prop("color","{\"r\":1,\"g\":0,\"b\":0}",curves(rgb))}}}),
            node("materialOnly",A{A{"PTransform",A{prop("localPosition",vec(2,3,4))}}}),
            node("surface",A{A{"PMeshRenderer",A{prop("pMesh","{\"id\":\"mesh\"}"),
                prop("materials","{\"ids\":[\"shared\",\"materialOnly\"]}"),prop("isSkinned","False")}}})};
        const A materials{
            A{"shared","Static blue",A{prop("color","{\"r\":0,\"g\":0,\"b\":1,\"a\":1}")}},
            A{"materialOnly","Fading white",A{prop("alpha","0",curves(A{curve(0,1)}))}}};
        const auto path=directory.filePath("namespaces.proj"),output=directory.filePath("namespaces-output");
        write(path,document(A{A{1280,720,30,0,30},nodes,materials,A{mesh()}}));
        const auto scene=json(prepareScene(path,output,30)),report=json(QDir(output).filePath("motionforge-conversion-report.json"));
        checkReferences(scene);checkAnimationCounts(report);
        const auto blue=findMaterial(scene,"surface",0),alpha=findMaterial(scene,"surface",1);
        assert(blue.value("default_values").toObject().value("RGB_MUL").toString()=="#0000ff");
        assert(blue.value("keyframes").toObject().isEmpty());
        assert(frame(findChild(scene,"shared","point_light"),"30").value("LIGHT_COLOR").toString()=="#00ff00");
        assert(close(frame(alpha,"0").value("ALPHA").toDouble(),0));
        assert(close(frame(alpha,"30").value("ALPHA").toDouble(),1));
        assert(findTimeline(scene,"materialOnly").value("keyframes").toObject().isEmpty());
        assert(report.value("mappedAnimationChannels").toInt()==2 && report.value("unmappedAnimationChannels").toInt()==0);
    }
    void testAuthoredCameraOrder(const QDir& directory)
    {
        const auto path=directory.filePath("synthetic-camera-order.proj");
        const auto output=directory.filePath("synthetic-camera-order-output");
        // Hidden camera, then authored preferred camera, then lexically earlier alternative.
        write(path,document(A{A{720,1280,30,0,0},A{
            node("hidden",A{A{"PCamera",A{}}},"-1",false),
            node("z-first",A{A{"PCamera",A{prop("fieldOfView","40")}}}),
            node("a-second",A{A{"PCamera",A{prop("fieldOfView","65")}}})},A{},A{}}));
        const auto scene=json(prepareScene(path,output,30));
        const auto project=scene.value("project").toObject();
        assert(project.value("video_width").toInt()==720 && project.value("video_height").toInt()==1280);
        const auto preferred=findChild(scene,"z-first","camera");
        assert(project.value("view_main_camera")==preferred.value("id"));
        const auto values=preferred.value("default_values").toObject();
        assert(values.value("CAM_SIZE_USE_PROJECT").toBool(false));
        assert(values.value("CAM_WIDTH").toInt()==720 && values.value("CAM_HEIGHT").toInt()==1280);
        const auto other=findChild(scene,"a-second","camera").value("default_values").toObject();
        assert(other.value("CAM_SIZE_USE_PROJECT").toBool(false));
        assert(other.value("CAM_WIDTH").toInt()==720 && other.value("CAM_HEIGHT").toInt()==1280);
    }
    void testReferenceIds(const QDir& directory)
    {
        const auto makeSource=[](const QString& reference,const QString& meshId){
            return document(A{A{1280,720,30,0,0},
                A{node("camera_0",A{A{"PMeshRenderer",A{prop("pMesh",reference),prop("isSkinned","False")}},A{"PCamera",A{}}}),
                  node("node_0_camera",A{A{"PLight",A{prop("lightType","Point")}}})},A{},A{mesh(false,meshId)}});
        };
        int index=0;
        for(const auto& reference:{QString("{\"id\":1.5}"),QString("{\"id\":9007199254740992}")})
        {
            const auto path=directory.filePath("invalid-id-"+QString::number(index)+".proj");
            const auto source=makeSource(reference,"2");write(path,source);
            bool rejected=false;
            try {prepareScene(path,directory.filePath("invalid-id-output-"+QString::number(index)));}
            catch(const std::exception&) {rejected=true;}
            assert(rejected && read(path)==source);++index;
        }
        // Large IDs are lossless strings, not rounded JSON doubles
        const auto path=directory.filePath("string-id.proj"),output=directory.filePath("string-id-output");
        write(path,makeSource("{\"id\":\"9007199254740993\"}","9007199254740993"));
        const auto scene=json(prepareScene(path,output));checkReferences(scene);
        const auto report=json(QDir(output).filePath("motionforge-conversion-report.json"));
        checkAnimationCounts(report);
        assert(report.value("triangles").toInt()==2 && report.value("missingAssets").toInt()==0);
        assert(findChild(scene,"camera_0","camera").value("id").toString().endsWith("_node_0_camera"));
    }
    void testAudioAssociation(const QDir& directory)
    {
        // Match the real archive topology: extracted source is INSIDE output.
        const auto output=directory.filePath("audio-output"), bundle=QDir(output).filePath("content");
        assert(QDir().mkpath(QDir(bundle).filePath("Media")));
        assert(QDir().mkpath(QDir(bundle).filePath("Project")));
        write(QDir(bundle).filePath("Media/Voice.wav"),"fixture bytes; decoder is covered by Windows QA");
        write(QDir(bundle).filePath("Media/Other.wav"),"other fixture");
        write(QDir(bundle).filePath("Media/Orphan.wav"),"unlinked fixture");
        // A previous conversion snapshot with the same media basename must not
        // compete with the source file or generate a second audio resource.
        assert(QDir().mkpath(QDir(bundle).filePath("Prior-MotionForge/content")));
        write(QDir(bundle).filePath("Prior-MotionForge/motionforge-conversion-report.json"),"{}");
        write(QDir(bundle).filePath("Prior-MotionForge/content/Voice.wav"),"old snapshot");
        const auto placement=[](const QString& name,const QString& reference){
            return A{"audio",name,0,0,3,0,A{A{"PAudioClipTag",A{prop("audioClip",reference),prop("audioVolume","0.4")}}},
                false,0,false,0,false,false,1,4};
        };
        const A placements{placement("first","media/voice.wav"),placement("duplicate","Voice.wav"),
            placement("missing","missing.wav"),placement("remain","remaining.wav")};
        write(QDir(bundle).filePath("Project/project.proj"),document(
            A{A{1280,720,30,0,90},A{node("root",A{})},A{},A{A{"root",placements,A{}}},QJsonValue::Null},true));
        int choices=0;
        const auto scene=json(prepareScene(bundle,output,30,[&](const QString& reference,const QStringList& candidates){
            ++choices;
            assert(candidates.size()==3 && candidates.contains("Media/Voice.wav") && candidates.contains("Media/Other.wav"));
            return reference=="missing.wav"?QString("Media/Other.wav"):QString();
        },"A readable project title"));
        assert(scene.value("project").toObject().value("name").toString()=="A readable project title");
        assert(scene.value("prisma_import").toObject().value("sourceName").toString()=="A readable project title");
        checkReferences(scene);
        const auto report=json(QDir(output).filePath("motionforge-conversion-report.json"));
        assert(choices==2 && report.value("audioTracks").toInt()==3);
        assert(report.value("unassignedAudioTracks").toInt()==1 && report.value("unlinkedAudioAssets").toInt()==1);
        int resources=0,assigned=0,unassigned=0;QString first;
        for(const auto& item:scene.value("resources").toArray())
        {
            const auto resource=item.toObject();
            if(resource.value("type")!="sound") continue;
            ++resources;assert(QFileInfo::exists(QDir(output).filePath(resource.value("filename").toString())));
        }
        for(const auto& item:scene.value("timelines").toArray())
        {
            const auto timeline=item.toObject();
            if(timeline.value("type")!="audio") continue;
            const auto values=timeline.value("default_values").toObject();
            if(values.value("SOUND_OBJ").isNull()) {++unassigned;continue;}
            ++assigned;
            assert(close(values.value("SOUND_VOLUME").toDouble(),0.4));
            if(timeline.value("name")=="first") first=values.value("SOUND_OBJ").toString();
            if(timeline.value("name")=="duplicate") assert(first==values.value("SOUND_OBJ").toString());
        }
        assert(resources==3 && assigned==3 && unassigned==1 && !first.isEmpty());
    }
    void testStandaloneMediaRelinking(const QDir& directory)
    {
        const auto root=directory.filePath("standalone-media"),output=directory.filePath("standalone-media-out");
        assert(QDir().mkpath(QDir(root).filePath("A"))&&QDir().mkpath(QDir(root).filePath("B")));
        write(QDir(root).filePath("A/Voice.wav"),"first");write(QDir(root).filePath("B/Voice.wav"),"second");
        write(QDir(root).filePath("B/Unrelated.wav"),"not selected");
        const auto placement=[](const QString& name,const QString& reference){
            return A{"audio",name,0,0,3,0,A{A{"PAudioClipTag",A{prop("audioClip",reference),prop("audioVolume","0.4")}}},
                false,0,false,0,false,false,1,4};
        };
        const auto path=QDir(root).filePath("scene.proj");
        write(path,document(A{A{1280,720,30,0,90},A{node("root",A{})},A{},
            A{A{"root",A{placement("exact","a/voice.wav"),placement("ambiguous","Voice.wav")},A{}}},QJsonValue::Null},true));
        int choices=0;
        const auto scene=json(prepareScene(path,output,30,[&](const QString& reference,const QStringList& candidates){
            ++choices;assert(reference=="Voice.wav"&&candidates.contains("A/Voice.wav")&&candidates.contains("B/Voice.wav"));return QString("B/Voice.wav");
        }));
        const auto report=json(QDir(output).filePath("motionforge-conversion-report.json"));
        assert(choices==1&&report.value("audioTracks").toInt()==2);
        assert(report.value("unlinkedAudioAssets").toInt()==0);
        int sounds=0;for(const auto& entry:scene.value("resources").toArray())if(entry.toObject().value("type")=="sound")++sounds;
        assert(sounds==2);checkReferences(scene);
    }
    void testEndpointFrames(const QDir& directory)
    {
        const float floatEnd=512.2f;
        const double exactEnd=512.20000002;
        QByteArray wide;encode(wide,double(floatEnd));
        QByteArray narrow;narrow.append(char(0xca));
        std::uint32_t bits;std::memcpy(&bits,&floatEnd,sizeof(bits));
        for(int shift=24;shift>=0;shift-=8) narrow.append(static_cast<char>(bits>>shift));
        for(int test=0;test<3;++test)
        {
            const double end=test==1?exactEnd:double(floatEnd);
            A scalars{curve(0,1,end,true)};
            if(test==2) scalars.append(curve(0,1,exactEnd,true));
            const O channels{{"node/transform.localPosition",curves(scalars,true)}};
            auto source=document(A{"clip","Endpoint",channels,end,"",false,A{},999999,QJsonValue::Null},true);
            if(test!=1) source.replace(wide,narrow);
            const auto path=directory.filePath("endpoint-"+QString::number(test)+".pclip");
            const auto output=directory.filePath("endpoint-output-"+QString::number(test));write(path,source);
            const auto scene=json(prepareScene(path,output,30));
            const auto report=json(QDir(output).filePath("motionforge-conversion-report.json"));
            checkAnimationCounts(report);
            // The float32 endpoint rounds to frame 15366, but a real fractional float64 endpoint needs frame 15367
            const int expected=test==0?15366:15367;
            assert(report.value("destinationEndFrame").toInt()==expected);
            const auto target=findTimeline(scene,"node");
            assert(close(frame(target,QString::number(expected).toUtf8().constData()).value("POS_X").toDouble(),16));
            assert(read(path)==source);
        }
    }
}

int main(int argc,char** argv)
{
    QCoreApplication application(argc,argv);testTransform();
    QTemporaryDir tmp;assert(tmp.isValid());
    const QDir directory(tmp.path());
    QImage texture(2,1,QImage::Format_ARGB32);texture.fill(Qt::red);assert(texture.save(directory.filePath("wide.png")));
    const A transform{prop("localPosition",vec(1,2,3),curves(A{curve(1,3),curve(2,2),curve(3,3)})),
        prop("localEulerAnglesHint",vec(20,30,40)),prop("localScale",vec(2,3,4))};
    const A renderer{prop("pMesh","{\"id\":\"mesh\"}"),prop("materials","{\"ids\":[\"matA\",\"matB\"]}"),
        prop("skinBones","{\"ids\":[\"jointA\",\"jointB\"]}")};
    const A nodes{
        node("rig",A{A{"PTransform",transform}}),
        node("jointA",A{A{"PTransform",A{prop("localPosition",vec(0,0,0))}},A{"PBone",A{}}},"rig"),
        node("jointB",A{A{"PTransform",A{prop("localPosition",vec(0,1,0))}}},"rig"),
        node("hidden",A{A{"PMeshRenderer",renderer}},"rig",false),
        node("static",A{A{"PMeshRenderer",A{prop("pMesh","{\"id\":\"mesh\"}"),prop("isSkinned","False"),prop("skinBones","")}}},"rig"),
        node("unbound",A{A{"PMeshRenderer",A{prop("pMesh","{\"id\":\"mesh\"}"),prop("isSkinned","True"),prop("skinBones","")}}},"rig"),
        node("camera",A{A{"PCamera",A{prop("orthographic","True"),prop("orthographicSize","5",curves(A{curve(5,10)})),
            prop("fieldOfView","60",curves(A{curve(60,90)}))}}},"rig"),
        node("light",A{A{"PLight",A{prop("lightType","Point"),prop("range","3",curves(A{curve(3,7)}))}}},"rig"),
        node("plane",A{A{"Primitives.PrimitivePlane",A{prop("Segments","{\"x\":1,\"y\":1}")}}},"rig")};
    const A materials{A{"matA","Tint",A{prop("texture","assets\\\\WIDE.PNG"),prop("color","{\"r\":0.25,\"g\":0.5,\"b\":1,\"a\":0.5}"),
        prop("alpha","0",curves(A{curve(0,1)}))}},A{"matB","Other",A{prop("color","{\"r\":1,\"g\":0,\"b\":0,\"a\":1}")}}};
    const auto source=document(A{A{1280,720,30,0,30},nodes,materials,A{mesh()}});
    const auto sourcePath=directory.filePath("test.proj");write(sourcePath,source);
    const auto output=directory.filePath("converted");const auto scenePath=prepareScene(sourcePath,output,60);
    const auto scene=json(scenePath),report=json(QDir(output).filePath("motionforge-conversion-report.json"));
    const auto decemberPath=directory.filePath("december.proj");
    auto december=document(A{A{1280,720,30,-2147483648.,-2147483648.},nodes,materials,A{mesh()}});december[0]=char(0x26);
    write(decemberPath,december);const auto decemberOutput=directory.filePath("december-output");
    const auto decemberScene=json(prepareScene(decemberPath,decemberOutput,60));
    checkReferences(decemberScene);assert(close(frame(findTimeline(decemberScene,"rig"),"60").value("POS_X").toDouble(),48));
    const auto fullOutput=directory.filePath("full-fps");
    const auto fullScene=json(prepareScene(sourcePath,fullOutput,0));
    assert(fullScene.value("project").toObject().value("tempo").toInt()==30);
    assert(fullScene.value("project").toObject().value("timeline").toObject().value("region_end").toInt()==30);
    assert(close(frame(findTimeline(fullScene,"rig"),"30").value("POS_X").toDouble(),48));
    const auto missingSource=directory.filePath("missing-source.proj");
    const A missingMaterials{A{"matA","Missing",A{prop("texture","absent.png")}},A{"matB","Other",A{}}};
    write(missingSource,document(A{A{1280,720,30,0,530},nodes,missingMaterials,A{mesh()}}));
    const auto unresolvedOutput=directory.filePath("unresolved-output");
    prepareScene(missingSource,unresolvedOutput,0);
    const auto unresolvedReport=json(QDir(unresolvedOutput).filePath("motionforge-conversion-report.json"));
    const auto issues=unresolvedReport.value("textureIssues").toArray();
    assert(issues.size()==1&&issues[0].toObject().value("materialId")=="matA");
    assert(issues[0].toObject().value("reference")=="absent.png"&&issues[0].toObject().value("reason")=="missing_from_source_assets");
    assert(!issues[0].toObject().value("originalImported").toBool(true));
    const auto missingOutput=directory.filePath("missing-output");
    int relinkCalls=0;
    const auto relinkPath=directory.filePath("relink-image.png");
    QImage relinkImage(19,16,QImage::Format_ARGB32);relinkImage.fill(qRgba(40,80,180,90));assert(relinkImage.save(relinkPath));
    const auto relinkScene=json(prepareScene(missingSource,missingOutput,0,{},"",[&](const QString& ref){
        assert(ref=="absent.png");++relinkCalls;return relinkPath;
    }));
    const auto relinkReport=json(QDir(missingOutput).filePath("motionforge-conversion-report.json"));
    assert(relinkCalls==1&&relinkReport.value("missingTextureReferences").toArray().isEmpty());
    assert(relinkReport.value("destinationEndFrame").toInt()==530&&relinkScene.value("project").toObject().value("tempo").toInt()==30);
    assert(relinkScene.value("project").toObject().value("timeline").toObject().value("region_end").toInt()==530);
    bool foundRelink=false;
    for(const auto& item:relinkScene.value("resources").toArray()){
        const auto resource=item.toObject();
        if(resource.value("type")=="texture"){
            const QImage image(QDir(missingOutput).filePath(resource.value("filename").toString()));
            if(image.size()==QSize(19,16)){assert(qAlpha(image.pixel(0,0))==90);foundRelink=true;}
        }
    }
    assert(foundRelink);
    checkAnimationCounts(report);
    assert(scenePath.endsWith(".miobject") && scene.value("format").toInt()==36);
    assert(scene.value("project").toObject().value("name").toString()=="test");
    assert(scene.value("prisma_import").toObject().value("sourceName").toString()=="test");
    assert(report.value("destinationEndFrame").toInt()==60 && report.value("sourceFps").toInt()==30 && report.value("destinationFps").toInt()==60);
    assert(report.value("skinnedMeshNodes").toInt()==2 && report.value("runtimeSkinNodes").toInt()==1 && report.value("triangles").toInt()==8);
    int unresolved=0;
    for(const auto& diagnostic:report.value("warnings").toArray())
        if(diagnostic.toObject().value("code").toString()=="unresolved_skin")
        {
            ++unresolved;assert(diagnostic.toObject().value("detail").toString().startsWith("unbound:"));
        }
    assert(unresolved==1);
    assert(report.value("mappedAnimationChannels").toInt()==4 && report.value("unmappedAnimationChannels").toInt()==1);
    assert(report.value("animationPrepared").toBool() && !report.value("sceneImported").toBool());
    assert(warning(report,"orthographic_camera") && warning(report,"unmapped_animation"));
    const auto rig=findTimeline(scene,"rig"),hidden=findTimeline(scene,"hidden");
    assert(hidden.value("parent")==rig.value("id"));
    assert(!hidden.value("default_values").toObject().value("VISIBLE").toBool());
    assert(rig.value("scale_local").toBool() && !rig.value("scale_resize").toBool());
    assert(close(frame(rig,"30").value("POS_X").toDouble(),32));
    assert(close(frame(rig,"60").value("POS_X").toDouble(),48));
    assert(close(frame(rig,"30").value("POS_Y").toDouble(),48) && close(frame(rig,"30").value("POS_Z").toDouble(),32));
    assert(close(frame(rig,"30").value("ROT_X").toDouble(),20) && close(frame(rig,"30").value("ROT_Y").toDouble(),40));
    assert(close(frame(rig,"30").value("ROT_Z").toDouble(),30) && close(frame(rig,"30").value("SCA_Y").toDouble(),4));
    assert(frame(rig,"30").value("TRANSITION").toString()=="linear");
    const auto importedCamera=findType(scene,"camera");
    const auto cameraDefaults=importedCamera.value("default_values").toObject();
    assert(cameraDefaults.value("CAM_SIZE_USE_PROJECT").toBool(false));
    assert(cameraDefaults.value("CAM_WIDTH").toInt()==1280 && cameraDefaults.value("CAM_HEIGHT").toInt()==720);
    assert(frame(importedCamera,"60").value("CAM_SIZE_USE_PROJECT").toBool(false));
    assert(frame(importedCamera,"60").value("CAM_WIDTH").toInt()==1280 && frame(importedCamera,"60").value("CAM_HEIGHT").toInt()==720);
    const auto prismaCamera=importedCamera.value("prisma_camera").toObject();
    assert(prismaCamera.value("sourceOutputWidth").toDouble()==1280 && prismaCamera.value("sourceOutputHeight").toDouble()==720);
    assert(close(frame(importedCamera,"60").value("CAM_FOV").toDouble(),90));
    assert(close(frame(findType(scene,"point_light"),"60").value("LIGHT_RANGE").toDouble(),112));
    const auto nativeTemplate=scene.value("templates").toArray().at(0).toObject();
    assert(nativeTemplate.value("model_tex").isNull() && nativeTemplate.value("model_tex_normal").isNull());
    assert(nativeTemplate.value("model_use_blend_color").toBool());
    assert(nativeTemplate.value("model_blend_color").toString()=="#ffffff");
    QString modelName;
    for(const auto& resource:scene.value("resources").toArray())
        if(resource.toObject().value("type").toString()=="model") modelName=resource.toObject().value("filename").toString();
    const auto model=json(QDir(output).filePath(modelName));
    const auto hiddenPart=findPart(model.value("parts").toArray(),hidden.value("model_part_name").toString());
    assert(hiddenPart.value("parts").toArray().size()==2);
    const auto materialPart=hiddenPart.value("parts").toArray().at(0).toObject();
    const auto shape=materialPart.value("shapes").toArray().at(0).toObject();
    assert(shape.value("color_blend").toString()=="#ffffff" && shape.value("color_alpha").toDouble()==1);
    assert(shape.value("use_model_color").toBool());
    const auto vertices=shape.value("vertices").toArray();
    assert(shape.value("uv_normalized").toBool());
    assert(vertices.at(0).toArray()==A({0,0,0,0,1}));
    assert(vertices.at(1).toArray()==A({16,0,16,1,0}));
    assert(vertices.at(2).toArray()==A({16,0,0,1,1}));
    assert(shape.value("normals").toArray().at(0).toArray()==A({0,1,0}));
    const auto skin=shape.value("skin").toObject();
    assert(skin.value("bones").toArray().at(0)==findTimeline(scene,"jointA").value("model_part_name"));
    assert(findTimeline(scene,"jointA").value("name").toString().startsWith("Bone: "));
    assert(findTimeline(scene,"jointB").value("name").toString().startsWith("Bone: "));
    assert(findTimeline(scene,"jointA").value("prisma_bone").toBool()&&findTimeline(scene,"jointB").value("prisma_bone").toBool());
    assert(!findTimeline(scene,"rig").value("prisma_bone").toBool());
    assert(skin.value("bind_matrices").toArray().at(0).toArray()==identity(8,32,16));
    assert(skin.value("weights").toArray().at(1).toArray()==A({0,.25,1,.75}));
    assert(skin.value("weights").toArray().at(2).toArray()==A({1,1}));
    bool materialChecked=false;
    for(const auto& item:scene.value("timelines").toArray())
    {
        const auto timeline=item.toObject();
        if(timeline.value("model_part_name")!=materialPart.value("name")) continue;
        assert(close(frame(timeline,"0").value("ALPHA").toDouble(),0));
        assert(close(frame(timeline,"60").value("ALPHA").toDouble(),.5));
        assert(frame(timeline,"60").value("RGB_MUL").toString()=="#4080ff");
        const auto inheritance=timeline.value("inherit").toObject();
        assert(timeline.value("prisma_material_inherit_v2").toBool());
        assert(inheritance.value("color").toBool() && inheritance.value("alpha").toBool() &&
               inheritance.value("texture").toBool() && inheritance.value("surface").toBool());
        assert(!timeline.value("default_values").toObject().contains("TEXTURE_OBJ"));
        assert(!frame(timeline,"60").contains("TEXTURE_OBJ"));
        assert(!timeline.value("default_values").toObject().contains("TEXTURE_NORMAL_OBJ"));
        const auto shape=materialPart.value("shapes").toArray().at(0).toObject();
        const auto diffuseFile=shape.value("texture").toString();
        assert(!diffuseFile.isEmpty());
        bool diffuseFound=false;
        for(const auto& source:scene.value("resources").toArray())
        {
            const auto resource=source.toObject();
            if(resource.value("filename").toString()!=diffuseFile || resource.value("type")!="texture") continue;
            assert(resource.value("type").toString()=="texture");
            const auto filename=resource.value("filename").toString();
            assert(!filename.isEmpty() && QFileInfo::exists(QDir(output).filePath(filename)));
            QImageReader decoded(QDir(output).filePath(filename));
            const auto size=decoded.size();
            assert(size.width()==2 && size.height()==1);
            diffuseFound=true;
        }
        assert(diffuseFound);
        materialChecked=true;
    }
    assert(materialChecked);
    for(const auto& item:scene.value("timelines").toArray())
    {
        const auto timeline=item.toObject();
        if(timeline.value("type")!="model_part") continue;
        const auto inheritance=timeline.value("inherit").toObject();
        assert(inheritance.value("color").toBool() && inheritance.value("alpha").toBool() &&
               inheritance.value("texture").toBool() && inheritance.value("surface").toBool());
    }
    const auto plane=findPart(model.value("parts").toArray(),findTimeline(scene,"plane").value("model_part_name").toString());
    const auto planeShape=plane.value("parts").toArray().at(0).toObject().value("shapes").toArray().at(0).toObject();
    for(const auto& n:planeShape.value("normals").toArray()) assert(n.toArray()==A({0,0,1}));
    assert(read(sourcePath)==source);

    // Project overrides win, while stale mesh references and omitted TRS use the matching object asset
    const auto modernRoot=directory.filePath("modern");assert(QDir().mkpath(modernRoot));
    const A live{prop("pMesh","{\"id\":\"stale\"}")};
    write(QDir(modernRoot).filePath("project.proj"),document(A{A{1280,720,30,0,0},
        A{node("object",A{A{"PTransform",A{prop("localPosition",vec(5,6,7))}},A{"PMeshRenderer",live}})},A{},A{},QJsonValue::Null},true));
    const A assetProps{prop("pMesh","{\"id\":\"asset\"}")};
    auto unskinned=mesh(true,"asset");unskinned[9]=A{};unskinned[10]=A{};
    write(QDir(modernRoot).filePath("object.pobject"),document(A{"object",A{node("object",A{
        A{"PTransform",A{prop("localPosition",vec(1,2,3)),prop("localScale",vec(2,3,4))}},A{"PMeshRenderer",assetProps}})},A{unskinned}},true));
    const auto modernOutput=directory.filePath("modern-output");
    const auto modernScene=json(prepareScene(QDir(modernRoot).filePath("project.proj"),modernOutput));
    const auto modernReport=json(QDir(modernOutput).filePath("motionforge-conversion-report.json"));
    checkAnimationCounts(modernReport);
    assert(modernReport.value("triangles").toInt()==2 && modernReport.value("missingAssets").toInt()==0);
    assert(warning(modernReport,"asset_mesh_fallback"));
    const auto defaults=findTimeline(modernScene,"object").value("default_values").toObject();
    assert(defaults.value("POS_X").toInt()==80 && defaults.value("SCA_Y").toInt()==4);

    // A standalone clip creates editable source-ID folders; it never guesses a rig to attach to
    const auto clipPath=directory.filePath("animation.pclip");
    const O channels{{"joint/transform.localPosition",curves(A{curve(0,2,1,true)},true)}};
    const auto clip=document(A{"clip","Standalone",channels,1,"",false,A{},999999,QJsonValue::Null},true);write(clipPath,clip);
    const auto clipScene=json(prepareScene(clipPath,directory.filePath("clip-output"),60));
    const auto target=findTimeline(clipScene,"joint");
    assert(target.value("type").toString()=="folder" && !target.value("has_temp").toBool());
    assert(frame(target,"30").value("POS_X").toDouble()==16 && frame(target,"60").value("POS_X").toDouble()==32);
    assert(clipScene.value("templates").toArray().isEmpty() && read(clipPath)==clip);
    write(clipPath,document(A{"clip","Unmapped",O{{"joint/custom.value",curves(A{curve(0,2,1,true)},true)}},1,"",false,A{},999999,QJsonValue::Null},true));
    const auto unsupported=directory.filePath("unmapped-output");prepareScene(clipPath,unsupported,30);
    const auto unsupportedReport=json(QDir(unsupported).filePath("motionforge-conversion-report.json"));
    checkAnimationCounts(unsupportedReport);
    assert(!unsupportedReport.value("animationPrepared").toBool() && !unsupportedReport.value("animationImported").toBool());
    assert(unsupportedReport.value("destinationKeyframes").toInt()==0);
    testCameraLights(directory);testAnimationNamespaces(directory);testReferenceIds(directory);testAuthoredCameraOrder(directory);testEndpointFrames(directory);testAudioAssociation(directory);testStandaloneMediaRelinking(directory);
    std::cout<<"Prisma scene hierarchy, TRS, resampling, material namespaces, UV, normals, skin bindings, camera/light channels, reference IDs, asset fallback and standalone clip tests passed\n";
}


