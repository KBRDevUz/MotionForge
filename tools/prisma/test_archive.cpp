#include "../../CppProject/Prisma/PrismaArchive.hpp"
#include "../../CppProject/Prisma/PrismaModel.hpp"
#include "../../CppProject/Import/VexelCompatibility.hpp"
#include <QJsonArray>
#include <QFileInfo>
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <array>
#include <cassert>
#include <iostream>
#include <limits>
#include <vector>
#include <zip.h>

namespace
{
    struct ArchiveEntry
    {
        QByteArray name,bytes;
        bool directory=false;
        zip_uint8_t system=ZIP_OPSYS_UNIX;
        zip_uint32_t attributes=0100644u<<16;
        bool encrypted=false;
    };
    void archive(const QString& filename,const std::vector<ArchiveEntry>& entries)
    {
        int error=0;
        zip_t* value=zip_open(filename.toUtf8().constData(),ZIP_CREATE|ZIP_TRUNCATE,&error);
        assert(value);
        for(const auto& entry:entries)
        {
            zip_int64_t index;
            if(entry.directory) index=zip_dir_add(value,entry.name.constData(),ZIP_FL_ENC_UTF_8);
            else
            {
                auto source=zip_source_buffer(value,entry.bytes.constData(),static_cast<zip_uint64_t>(entry.bytes.size()),0);
                assert(source);
                index=zip_file_add(value,entry.name.constData(),source,ZIP_FL_ENC_UTF_8);
            }
            assert(index>=0);
            assert(zip_file_set_external_attributes(value,static_cast<zip_uint64_t>(index),0,entry.system,entry.attributes)==0);
            if(entry.encrypted) assert(zip_file_set_encryption(value,static_cast<zip_uint64_t>(index),ZIP_EM_TRAD_PKWARE,"test-only-password")==0);
        }
        assert(zip_close(value)==0);
    }
    QJsonObject json(const QString& path)
    {
        QFile file(path);assert(file.open(QIODevice::ReadOnly));
        return QJsonDocument::fromJson(file.readAll()).object();
    }
}

int main(int argc,char** argv)
{
    QCoreApplication app(argc,argv);
    QTemporaryDir tmp;
    assert(tmp.isValid());
    auto path=QDir(tmp.path()).filePath("test.prisma");
    int error=0;
    zip_t* z=zip_open(path.toUtf8().constData(),ZIP_CREATE|ZIP_TRUNCATE,&error);
    assert(z);
    const unsigned char document[]={0x14,0xd3,0x82,0x1b,0x95,0x90,0x90,0x90,0x90,0xc0};
    const char video[]="embedded test video bytes";
    assert(zip_file_add(z,"project.proj",zip_source_buffer(z,document,sizeof(document),0),0)>=0);
    assert(zip_file_add(z,"video/example.mp4",zip_source_buffer(z,video,sizeof(video),0),0)>=0);
    assert(zip_close(z)==0);
    QFile file(path); assert(file.open(QIODevice::ReadWrite)); assert(file.write("\x60",1)==1); file.close();
    auto result=MotionForge::Prisma::inspectFile(path);
    assert(result.contains("Project files: 1") && result.contains("Videos: 1"));
    result=MotionForge::Prisma::extractFile(path,tmp.path());
    assert(result.startsWith("Prisma3D files extracted"));
    auto dirs=QDir(tmp.path()).entryList(QStringList{"prism-*"},QDir::Dirs);
    assert(dirs.size()==1);
    QFile extracted(QDir(tmp.path()).filePath(dirs[0]+"/content/video/example.mp4"));
    assert(extracted.open(QIODevice::ReadOnly) && extracted.readAll()==QByteArray(video,sizeof(video)));
    QFile manifest(QDir(tmp.path()).filePath(dirs[0]+"/motionforge-prisma-manifest.json"));
    assert(manifest.open(QIODevice::ReadOnly));
    const auto state=QJsonDocument::fromJson(manifest.readAll()).object().value("sceneImported");
    assert(state.isBool() && !state.toBool());
    assert(file.open(QIODevice::ReadOnly) && file.read(1)==QByteArray("\x60",1));
    auto malicious=QDir(tmp.path()).filePath("unsafe.prisma");
    z=zip_open(malicious.toUtf8().constData(),ZIP_CREATE|ZIP_TRUNCATE,&error); assert(z);
    assert(zip_file_add(z,"project.proj",zip_source_buffer(z,document,sizeof(document),0),0)>=0);
    assert(zip_file_add(z,"../escape.mp4",zip_source_buffer(z,video,sizeof(video),0),0)>=0);
    assert(zip_close(z)==0);
    assert(MotionForge::Prisma::extractFile(malicious,tmp.path()).startsWith("Prisma3D extraction blocked"));
    assert(!QFile::exists(QDir(tmp.path()).filePath("escape.mp4")));
    const QByteArray nativeProject(reinterpret_cast<const char*>(document),sizeof(document));
    const ArchiveEntry primary{"project.proj",nativeProject};
    const auto assertBlocked=[&](const std::vector<ArchiveEntry>& extras)
    {
        auto entries=extras;
        entries.insert(entries.begin(),primary);
        archive(malicious,entries);
        const auto before=QDir(tmp.path()).entryList(QStringList{"prism-*"},QDir::Dirs);
        assert(MotionForge::Prisma::inspectFile(malicious).startsWith("Prisma3D import blocked"));
        assert(MotionForge::Prisma::extractFile(malicious,tmp.path()).startsWith("Prisma3D extraction blocked"));
        assert(QDir(tmp.path()).entryList(QStringList{"prism-*"},QDir::Dirs)==before);
    };
    assertBlocked({{"same.png","a"},{"SAME.png","b"}});
    assertBlocked({{"folder","a"},{"folder/image.png","b"}});
    assertBlocked({{"folder/image.png","b"},{"folder","a"}});
    assertBlocked({{"Folder/image.png","a"},{"folder/other.png","b"}});
    assertBlocked({{"Folder/",{},true,ZIP_OPSYS_UNIX,0040755u<<16},{"folder/",{},true,ZIP_OPSYS_UNIX,0040755u<<16}});
    assertBlocked({{"linked.png","../outside",false,ZIP_OPSYS_UNIX,0120777u<<16}});
    assertBlocked({{"linked.png","../outside",false,ZIP_OPSYS_OS_X,0120777u<<16}});
    assertBlocked({{"pipe","",false,ZIP_OPSYS_UNIX,0010644u<<16}});
    assertBlocked({{"reparse","target",false,ZIP_OPSYS_WINDOWS_NTFS,0x400u}});
    assertBlocked({{"secret.png","bytes",false,ZIP_OPSYS_UNIX,0100644u<<16,true}});
    assertBlocked({{"../escape.mp4","a"}});
    assertBlocked({{"C:/escape.mp4","a"}});
    assertBlocked({{"dir\\escape.mp4","a"}});
    assertBlocked({{"con.png","a"}});
    assertBlocked({{"CONIN$","a"}});
    assertBlocked({{"nul .png","a"}});
    assertBlocked({{QString::fromUtf8("COM\xc2\xb9.png").toUtf8(),"a"}});
    assertBlocked({{"trailing. ","a"}});
    assertBlocked({{QString::fromUtf8("\xc3\xa9.png").toUtf8(),"a"},{QString::fromUtf8("e\xcc\x81.png").toUtf8(),"b"}});

    // Ordinary ZIP import remains available, while object-only and clip-only native ZIPs are recognized
    const auto ordinary=QDir(tmp.path()).filePath("ordinary.zip");
    archive(ordinary,{{"notes.txt","ordinary asset archive"}});
    assert(MotionForge::Prisma::inspectFile(ordinary).isEmpty());
    const unsigned char objectBytes[]={0x14,0xd3,0x82,0x18,0x93,0xa1,'a',0x90,0x90};
    const unsigned char clipBytes[]={0x14,0xd3,0x82,0x18,0x99,0xa1,'c',0xa1,'n',0x80,0,0xc0,0xc2,0x90,0,0xc0};
    const auto objects=QDir(tmp.path()).filePath("objects.zip");
    archive(objects,{{"object.pobject",QByteArray(reinterpret_cast<const char*>(objectBytes),sizeof(objectBytes))},
        {"empty/",{},true,ZIP_OPSYS_UNIX,0040755u<<16}});
    assert(MotionForge::Prisma::inspectFile(objects).contains("Object files: 1"));
    const auto objectExtraction=MotionForge::Prisma::extractFile(objects,tmp.path());
    assert(objectExtraction.startsWith("Prisma3D files extracted"));
    const auto objectDirectory=objectExtraction.split('\n').at(1);
    assert(QFileInfo(QDir(objectDirectory).filePath("content/empty")).isDir());
    const auto objectManifest=json(QDir(objectDirectory).filePath("motionforge-prisma-manifest.json"));
    assert(!objectManifest.value("conversionPrepared").toBool() && !objectManifest.value("sceneImported").toBool());
    const auto clips=QDir(tmp.path()).filePath("clips.zip");
    archive(clips,{{"animation.pclip",QByteArray(reinterpret_cast<const char*>(clipBytes),sizeof(clipBytes))}});
    assert(MotionForge::Prisma::inspectFile(clips).contains("Animation clip files: 1"));

    // A document that passes preflight but has invalid mesh records must roll back its extracted directory
    const unsigned char brokenMesh[]={0x14,0xd3,0x82,0x18,0x93,0xa1,'a',0x90,0x91,0};
    archive(objects,{{"object.pobject",QByteArray(reinterpret_cast<const char*>(brokenMesh),sizeof(brokenMesh))}});
    const auto beforeFailure=QDir(tmp.path()).entryList(QStringList{"prism-*"},QDir::Dirs);
    assert(MotionForge::Prisma::convertFile(objects,tmp.path()).startsWith("Prisma3D extraction blocked"));
    assert(QDir(tmp.path()).entryList(QStringList{"prism-*"},QDir::Dirs)==beforeFailure);
    assert(MotionForge::Prisma::convertFile(path,tmp.path(),std::numeric_limits<double>::quiet_NaN()).startsWith("Prisma3D extraction blocked"));
    // A minimal visible mesh exercises the complete static-model conversion.
    QByteArray source;
    auto byte=[&](int n){source.append(static_cast<char>(n));};
    auto str=[&](const QByteArray& s){assert(s.size()<32);byte(0xa0+s.size());source.append(s);};
    for(int n:{0x25,0x20,0,0,0x94,0x90,0x91,0x95,0}) byte(n);
    str("Triangle");
    const int componentsOffset=source.size();
    byte(0x91);byte(0x92);str("PMeshRenderer");
    byte(0x91);byte(0x92);str("pMesh");str("{\"id\":0}");
    byte(0xff);byte(0xc3);byte(0x90);
    const unsigned char mesh[]={0x91,0x99,0,0x91,0,0x91,3,0x91,0x93,0,0,1,
        0x93,0,1,2,0x93,0x92,0,0,0x92,1,0,0x92,0,1,
        0x93,0x93,0,0,0,0x93,1,0,0,0x93,0,1,0,0x90,0x90};
    source.append(reinterpret_cast<const char*>(mesh),sizeof(mesh));
    const auto input=QDir(tmp.path()).filePath("conversion-input");
    const auto output=QDir(tmp.path()).filePath("conversion-output");
    assert(QDir().mkpath(input) && QDir().mkpath(output));
    QFile project(QDir(input).filePath("triangle.proj"));
    assert(project.open(QIODevice::WriteOnly) && project.write(source)==source.size());
    project.close();
    const auto converted=MotionForge::Prisma::prepareStaticModel(input,output);
    QFile model(converted);
    assert(model.open(QIODevice::ReadOnly));
    const auto data=QJsonDocument::fromJson(model.readAll()).object();
    const auto parts=data.value("parts").toArray();
    assert(parts.size()==1);
    const auto shapes=parts.at(0).toObject().value("shapes").toArray();
    assert(shapes.size()==1 && shapes.at(0).toObject().value("type").toString()=="motionforge_mesh");
    const auto vertices=shapes.at(0).toObject().value("vertices").toArray();
    assert(vertices.size()==3);
    const std::array<std::array<double,3>,3> expected{{{{0,0,0}},{{0,0,16}},{{16,0,0}}}};
    for(int i=0;i<3;++i)
        for(int axis=0;axis<3;++axis)
            assert(vertices.at(i).toArray().at(axis).toDouble()==expected[i][axis]);
    assert(project.open(QIODevice::ReadOnly) && project.readAll()==source);
    assert(QFileInfo::exists(QDir(output).filePath(data.value("texture").toString())));
    const auto scene=MotionForge::Prisma::convertFile(project.fileName(),tmp.path(),30);
    assert(scene.endsWith(".miobject") && QFileInfo::exists(scene));
    const auto sceneDirectory=QFileInfo(scene).absolutePath();
    const auto sceneManifest=json(QDir(sceneDirectory).filePath("motionforge-prisma-manifest.json"));
    assert(sceneManifest.value("conversionPrepared").toBool() && !sceneManifest.value("sceneImported").toBool());
    assert(sceneManifest.value("preparedFile").toString()==QFileInfo(scene).fileName());
    QFile snapshot(QDir(sceneDirectory).filePath("content/triangle.proj"));
    assert(snapshot.open(QIODevice::ReadOnly) && snapshot.readAll()==source);
    QFile original(project.fileName());assert(original.open(QIODevice::ReadOnly) && original.readAll()==source);

    // Typed transform properties must survive both preflight and the full import entry point
    QByteArray typedTransform;
    const auto typedText=[&](const QByteArray& value)
    {
        assert(value.size()<32);
        typedTransform.append(static_cast<char>(0xa0+value.size()));typedTransform.append(value);
    };
    typedTransform.append(static_cast<char>(0x92));typedText("PTransform");
    typedTransform.append(static_cast<char>(0x91));typedTransform.append(static_cast<char>(0x92));
    typedText("localPosition");typedTransform.append(static_cast<char>(0x83));
    typedText("x");typedTransform.append(static_cast<char>(1));
    typedText("y");typedTransform.append(static_cast<char>(2));
    typedText("z");typedTransform.append(static_cast<char>(3));
    QByteArray typedSource=source;
    typedSource.replace(componentsOffset,1,QByteArray(1,static_cast<char>(0x92))+typedTransform);
    QFile typedProject(QDir(input).filePath("typed-transform.proj"));
    assert(typedProject.open(QIODevice::WriteOnly) && typedProject.write(typedSource)==typedSource.size());
    typedProject.close();
    assert(MotionForge::Prisma::inspectFile(typedProject.fileName()).contains("Project files: 1"));
    const auto typedScene=MotionForge::Prisma::convertFile(typedProject.fileName(),tmp.path(),30);
    assert(typedScene.endsWith(".miobject") && QFileInfo::exists(typedScene));
    const auto typedTimelines=json(typedScene).value("timelines").toArray();
    bool foundTypedTransform=false;
    for(const auto& value:typedTimelines)
    {
        const auto timeline=value.toObject();
        if(timeline.value("prisma_source_id").toString()!="0") continue;
        const auto values=timeline.value("default_values").toObject();
        assert(values.value("POS_X").toDouble()==16 && values.value("POS_Y").toDouble()==48 && values.value("POS_Z").toDouble()==32);
        foundTypedTransform=true;
    }
    assert(foundTypedTransform);
    // Synthetic format-46 fixture; user-provided animation assets are not distributed.
    const QByteArray vexel=R"({"format":46,"created_in":"Mine-imator Vexel Build v1.3.2","project":{"video_width":720,"video_height":1280,"tempo":24},"render":{},"background":{},"resources":[],"templates":[{"id":"template","type":"model"}],"timelines":[{"id":"track","type":"model","temp":"template","parent":"root","default_values":{},"keyframes":{"0":{},"24":{"POS_X":2}}}]})";
    const auto vexelRoot=QJsonDocument::fromJson(vexel).object();
    assert(MotionForge::Import::validateVexel(vexelRoot).isEmpty());
    auto invalidVexel=vexelRoot;invalidVexel.insert("created_in","Unknown fork");
    assert(!MotionForge::Import::validateVexel(invalidVexel).isEmpty());
    auto tracks=vexelRoot.value("timelines").toArray();auto track=tracks[0].toObject();track.insert("parent","track");tracks[0]=track;
    invalidVexel=vexelRoot;invalidVexel.insert("timelines",tracks);assert(!MotionForge::Import::validateVexel(invalidVexel).isEmpty());
    const auto templateZip=QDir(tmp.path()).filePath("animation-template.zip");
    archive(templateZip,{{"nested/animation.miproject",vexel},{"nested/texture.png","fixture"}});
    assert(MotionForge::Prisma::inspectFile(templateZip).isEmpty());
    const auto templateProject=MotionForge::Prisma::extractMineArchive(templateZip,tmp.path());
    assert(QFileInfo(templateProject).isFile()&&QFileInfo(QDir(QFileInfo(templateProject).absolutePath()).filePath("texture.png")).isFile());
    assert(QFileInfo(QDir(QFileInfo(templateProject).absolutePath()).filePath(".motionforge-import-session")).isFile());
    archive(templateZip,{{"a.miproject",vexel},{"b.miproject",vexel}});
    assert(MotionForge::Prisma::extractMineArchive(templateZip,tmp.path()).startsWith("Template archive import blocked"));
    archive(templateZip,{{"Rig/FEMININE/Import.miobject",vexel},{"Rig/MASCULINE/Import.miobject",vexel},
                         {"Rig/FEMININE/Eyes.png","female fixture"},{"Rig/MASCULINE/Eyes.png","male fixture"},
                         {"Rig/CREDITS.txt","fixture author"}});
    const auto beforeChoice=QDir(tmp.path()).entryList(QStringList{"prism-*"},QDir::Dirs);
    const auto cancelled=MotionForge::Prisma::extractMineArchive(templateZip,tmp.path(),[](const QStringList&){return QString();});
    assert(cancelled=="Template archive import cancelled.");
    assert(QDir(tmp.path()).entryList(QStringList{"prism-*"},QDir::Dirs)==beforeChoice);
    const auto selected=MotionForge::Prisma::extractMineArchive(templateZip,tmp.path(),[](const QStringList& choices){
        assert(choices.size()==2);return choices.last();
    });
    assert(QFileInfo(selected).isFile());
    const QDir rigFolder(QFileInfo(selected).absolutePath());
    QFile texture(rigFolder.filePath("Eyes.png"));assert(texture.open(QIODevice::ReadOnly)&&texture.readAll()=="male fixture");
    assert(QFileInfo(rigFolder.filePath("CREDITS.txt")).isFile());
    std::cout<<"Prisma archive safety, rollback and conversion tests passed\n";
}



