#include "../../CppProject/Blockbench/BlockbenchModel.hpp"
#include "../../CppProject/Blockbench/BlockbenchMath.hpp"
#include <QBuffer>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <cassert>
#include <cmath>
#include <iostream>

using namespace MotionForge::Blockbench;
using O=QJsonObject;
using A=QJsonArray;
namespace
{
    O load(const QString& filename)
    {
        QFile f(filename);assert(f.open(QIODevice::ReadOnly));
        const auto doc=QJsonDocument::fromJson(f.readAll());assert(doc.isObject());return doc.object();
    }
    void save(const QString& filename,const O& obj)
    {
        QFile f(filename);assert(f.open(QIODevice::WriteOnly));
        const auto bytes=QJsonDocument(obj).toJson();assert(f.write(bytes)==bytes.size());
    }
    QString embedded()
    {
        QImage image(8,4,QImage::Format_RGBA8888);image.fill(Qt::red);image.setPixelColor(1,2,Qt::blue);
        QByteArray bytes;QBuffer buffer(&bytes);buffer.open(QIODevice::WriteOnly);assert(image.save(&buffer,"PNG"));
        return "data:image/png;base64,"+QString::fromLatin1(bytes.toBase64());
    }
    O key(double time,A points,const QString& channel="position",const QString& interpolation="linear")
    {return {{"time",time},{"channel",channel},{"interpolation",interpolation},{"data_points",points}};}
    O point(double x,double y=0,double z=0){return {{"x",x},{"y",y},{"z",z}};}
    O fixture(bool modern)
    {
        O faces;for(const auto& name:{"north","south","east","west","up","down"}) faces.insert(name,O{{"uv",A{0,0,16,8}},{"texture",0}});
        O cube{{"uuid","cube"},{"name","Cube"},{"type","cube"},{"from",A{1,2,3}},{"to",A{17,10,7}},
            {"origin",A{1,2,3}},{"rotation",A{15,25,35}},{"faces",faces}};
        O group{{"uuid","bone"},{"name","Bone"},{"origin",A{4,8,12}},{"rotation",A{10,20,30}}};
        O outline=modern?O{{"uuid","bone"},{"children",A{"cube"}}}:group;
        if(!modern) outline.insert("children",A{"cube"});
        const O animator{{"type","bone"},{"keyframes",A{key(0,A{point(0)}),key(1,A{point(modern?16:-16,8,4)})}}};
        O animation{{"name","Move"},{"length",1},{"loop","once"},{"animators",O{{"bone",animator}}}};
        O result{{"meta",O{{"format_version",modern?"5.0":"4.10"},{"model_format","free"}}},
            {"resolution",O{{"width",16},{"height",8}}},{"elements",A{cube}},{"outliner",A{outline}},
            {"textures",A{O{{"uuid","tex"},{"name","example.png"},{"uv_width",16},{"uv_height",8},{"source",embedded()}}}},
            {"animations",A{animation}}};
        if(modern) result.insert("groups",A{group});
        return result;
    }
    O timeline(const O& scene,const QString& name)
    {
        for(const auto& value:scene.value("timelines").toArray()) if(value.toObject().value("name").toString()==name) return value.toObject();
        assert(false);return {};
    }
    O frame(const O& timeline,int index){return timeline.value("keyframes").toObject().value(QString::number(index)).toObject();}
    A cubeVertices(const QString& converted)
    {
        const auto scene=load(converted);
        const auto model=load(QFileInfo(converted).dir().filePath(scene.value("resources").toArray()[0].toObject().value("filename").toString()));
        return model.value("parts").toArray()[0].toObject().value("parts").toArray()[0].toObject().value("shapes").toArray()[0].toObject().value("vertices").toArray();
    }
    bool warning(const O& report,const QString& code)
    {
        for(const auto& item:report.value("warnings").toArray()) if(item.toObject().value("code")==code) return true;
        return false;
    }
    void close(double a,double b,double tolerance=1e-8){assert(std::abs(a-b)<=tolerance);}
    void rotationMath()
    {
        for(int i=-180;i<=180;i+=9)
        {
            const Math::Vec3 input{double(i),double(i)*.73,double(i)*1.17};
            for(bool xyz:{false,true})
            {
                const auto expected=Math::reflected(Math::sourceRotation(input,xyz));
                const auto actual=Math::nativeRotation(Math::nativeEuler(input,xyz));
                for(unsigned j=0;j<9;++j) close(expected[j],actual[j]);
            }
        }
        close(Math::bezier(0,10,0,0,1,1./3,-1./3,.5),5);
        close(Math::catmull(0,1,2,3,.25),1.25);
    }
}
int main(int argc,char** argv)
{
    QCoreApplication app(argc,argv);QTemporaryDir dir;assert(dir.isValid());rotationMath();
    O modernScene,legacyScene;
    for(bool modern:{false,true})
    {
        const auto source=dir.filePath(modern?"modern.bbmodel":"legacy.bbmodel");save(source,fixture(modern));
        QFile original(source);assert(original.open(QIODevice::ReadOnly));const auto originalBytes=original.readAll();original.close();
        assert(animationNames(source)==QStringList{"Move"});
        const auto converted=convertFile(source,dir.path(),30,0);assert(QFile::exists(converted));
        const auto scene=load(converted);const auto folder=QFileInfo(converted).absolutePath();
        const auto report=load(QDir(folder).filePath("blockbench-import-report.json"));
        assert(report.value("triangles").toInt()==12 && report.value("nodes").toInt()==2);
        assert(report.value("sourceKeys").toInt()==2 && report.value("mappedAnimationChannels").toInt()==1);
        assert(report.value("destinationKeyframes").toInt()==31 && report.value("destinationEndFrame").toInt()==30);
        const auto bone=timeline(scene,"Bone"),cube=timeline(scene,"Cube");
        close(frame(bone,15).value("POS_X").toDouble(),12);close(frame(bone,30).value("POS_Z").toDouble(),16);
        close(cube.value("default_values").toObject().value("POS_X").toDouble(),-3);
        close(cube.value("default_values").toObject().value("POS_Y").toDouble(),-9);
        const auto modelFile=scene.value("resources").toArray()[0].toObject().value("filename").toString();
        const auto model=load(QDir(folder).filePath(modelFile));
        const auto shape=model.value("parts").toArray()[0].toObject().value("parts").toArray()[0].toObject().value("shapes").toArray()[0].toObject();
        assert(shape.value("vertices").toArray().size()==36);
        const QImage texture(QDir(folder).filePath(shape.value("texture").toString()));
        assert(texture.size()==QSize(8,4) && texture.pixelColor(1,2)==QColor(Qt::blue));
        double maxU=0,maxV=0;
        for(const auto& value:shape.value("vertices").toArray())
        {const auto a=value.toArray();maxU=std::max(maxU,a[3].toDouble());maxV=std::max(maxV,a[4].toDouble());}
        close(maxU,1);close(maxV,.5);
        assert(original.open(QIODevice::ReadOnly) && original.readAll()==originalBytes);
        if(modern) modernScene=scene;else legacyScene=scene;
    }
    assert(timeline(modernScene,"Bone").value("keyframes")==timeline(legacyScene,"Bone").value("keyframes"));
    const auto source=dir.filePath("test.bbmodel");
    {
        O model=fixture(true);
        O vertices{{"a",A{0,0,0}},{"b",A{4,0,0}},{"c",A{4,4,0}},{"d",A{2,2,0}},{"e",A{0,4,0}}};
        O uv{{"a",A{0,0}},{"b",A{4,0}},{"c",A{4,4}},{"d",A{2,2}},{"e",A{0,4}}};
        O mesh{{"type","mesh"},{"uuid","mesh"},{"name","Concave"},{"vertices",vertices},
            {"faces",O{{"polygon",O{{"vertices",A{"a","b","c","d","e"}},{"uv",uv},{"texture",0}}}}}};
        model.insert("elements",A{mesh});model.insert("groups",A{});model.insert("outliner",A{"mesh"});save(source,model);
        const auto converted=convertFile(source,dir.path(),24);assert(QFile::exists(converted));
        const auto report=load(QFileInfo(converted).dir().filePath("blockbench-import-report.json"));assert(report.value("triangles").toInt()==3);
    }
    {
        O model=fixture(true);auto animation=model.value("animations").toArray()[0].toObject();
        const A stepKeys{key(0,A{point(1)},"position","step"),key(.5,A{point(4)}),key(1,A{point(8)})};
        animation.insert("animators",O{{"bone",O{{"keyframes",stepKeys}}}});
        model.insert("animations",A{animation});save(source,model);
        const auto converted=convertFile(source,dir.path(),30,0);assert(QFile::exists(converted));
        const auto bone=timeline(load(converted),"Bone");close(frame(bone,14).value("POS_X").toDouble(),5);close(frame(bone,15).value("POS_X").toDouble(),8);
        auto keys=animation.value("animators").toObject().value("bone").toObject().value("keyframes").toArray();
        keys[1]=key(.5,A{O{{"x","query.anim_time"},{"y",0},{"z",0}}});
        animation.insert("animators",O{{"bone",O{{"keyframes",keys}}}});model.insert("animations",A{animation});save(source,model);
        const auto skipped=convertFile(source,dir.path(),30,0);assert(QFile::exists(skipped));
        const auto report=load(QFileInfo(skipped).dir().filePath("blockbench-import-report.json"));
        assert(warning(report,"unsupported_animation_values") && report.value("unmappedAnimationChannels").toInt()==1);
    }
    {
        // The second split point must not silently become a zero/default transform
        for(const auto& invalid:A{"query.anim_time",QJsonValue::Null,7})
        {
            O model=fixture(true);auto animation=model.value("animations").toArray()[0].toObject();
            animation.insert("animators",O{{"bone",O{{"keyframes",A{key(0,A{point(5),invalid})}}}}});
            model.insert("animations",A{animation});save(source,model);
            const auto converted=convertFile(source,dir.path(),30,0);assert(QFile::exists(converted));
            const auto report=load(QFileInfo(converted).dir().filePath("blockbench-import-report.json"));
            assert(warning(report,"unsupported_animation_values") && report.value("mappedAnimationChannels").toInt()==0);
            assert(report.value("unmappedAnimationChannels").toInt()==1);
            assert(timeline(load(converted),"Bone").value("keyframes").toObject().isEmpty());
        }
    }
    {
        // Keep real fractional endpoints while tolerating only floating arithmetic noise
        for(double length:{1.00000000001,1.1})
        {
            O model=fixture(true);auto animation=model.value("animations").toArray()[0].toObject();
            animation.insert("length",length);model.insert("animations",A{animation});save(source,model);
            const auto converted=convertFile(source,dir.path(),30,0);assert(QFile::exists(converted));
            const auto report=load(QFileInfo(converted).dir().filePath("blockbench-import-report.json"));
            assert(report.value("destinationEndFrame").toInt()==(length<1.1?31:33));
        }
    }
    {
        // Pre-4.5 shade=false must match the codec's explicit mirror_uv migration
        O legacy=fixture(false);auto meta=legacy.value("meta").toObject();
        meta.insert("format_version","4.4");meta.insert("box_uv",true);legacy.insert("meta",meta);
        auto cube=legacy.value("elements").toArray()[0].toObject();cube.insert("shade",false);legacy.insert("elements",A{cube});
        save(source,legacy);const auto oldFile=convertFile(source,dir.path());assert(QFile::exists(oldFile));
        const auto oldVertices=cubeVertices(oldFile);
        O migrated=legacy;meta.insert("format_version","4.5");migrated.insert("meta",meta);
        cube.insert("mirror_uv",true);migrated.insert("elements",A{cube});save(source,migrated);
        const auto newFile=convertFile(source,dir.path());assert(QFile::exists(newFile));
        assert(oldVertices==cubeVertices(newFile));
        cube.insert("mirror_uv",false);migrated.insert("elements",A{cube});save(source,migrated);
        const auto plainFile=convertFile(source,dir.path());assert(QFile::exists(plainFile));
        assert(oldVertices!=cubeVertices(plainFile));
    }
    {
        auto model=fixture(true);model.insert("textures",A{O{{"uuid","tex"},{"relative_path","../../not-authorized.png"}}});save(source,model);
        const auto converted=convertFile(source,dir.path());assert(QFile::exists(converted));
        assert(warning(load(QFileInfo(converted).dir().filePath("blockbench-import-report.json")),"missing_texture"));
        model.insert("outliner",A{O{{"uuid","bone"},{"children",A{"cube","cube"}}}});save(source,model);
        const auto before=QDir(dir.path()).entryList(QDir::Dirs|QDir::NoDotAndDotDot);
        assert(convertFile(source,dir.path()).startsWith("Blockbench import failed:"));
        assert(QDir(dir.path()).entryList(QDir::Dirs|QDir::NoDotAndDotDot)==before);
        model=fixture(true);model.insert("meta",O{{"format_version","6.0"}});save(source,model);
        assert(convertFile(source,dir.path()).startsWith("Blockbench import failed:"));
        assert(convertFile(source,dir.path(),0).startsWith("Blockbench import failed:"));
    }
    std::cout<<"Blockbench 4.x/5.x hierarchy, numeric animation, rotations, UVs, legacy mirror migration, embedded textures, concave mesh, frame timing, malformed split points, expression diagnostics and rollback tests passed\n";
}
