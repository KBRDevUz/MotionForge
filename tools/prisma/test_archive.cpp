#include "../../CppProject/Prisma/PrismaArchive.hpp"
#include "../../CppProject/Prisma/PrismaModel.hpp"
#include <QJsonArray>
#include <QFileInfo>
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <cassert>
#include <iostream>
#include <zip.h>

int main(int argc,char** argv)
{
    QCoreApplication app(argc,argv);
    QTemporaryDir tmp;
    assert(tmp.isValid());
    auto path=QDir(tmp.path()).filePath("test.prisma");
    int error=0;
    zip_t* z=zip_open(path.toUtf8().constData(),ZIP_CREATE|ZIP_TRUNCATE,&error);
    assert(z);
    const unsigned char document[]={0x14,0xd3,0x82,0x18,0x95,0x90,0x90,0x90,0x90,0xc0};
    const char video[]="embedded test video bytes";
    assert(zip_file_add(z,"project.proj",zip_source_buffer(z,document,sizeof(document),0),0)>=0);
    assert(zip_file_add(z,"video/example.mp4",zip_source_buffer(z,video,sizeof(video),0),0)>=0);
    assert(zip_close(z)==0);
    QFile file(path); assert(file.open(QIODevice::ReadWrite)); assert(file.write("\x60",1)==1); file.close();
    auto result=MotionForge::Prisma::inspectFile(path);
    assert(result.contains("Project files: 1") && result.contains("Videos: 1"));
    result=MotionForge::Prisma::extractFile(path,tmp.path());
    assert(result.startsWith("Prisma3D files extracted"));
    auto dirs=QDir(tmp.path()).entryList(QStringList{"MotionForge-Prisma-*"},QDir::Dirs);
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
    // A minimal visible mesh exercises the complete static-model conversion.
    QByteArray source;
    auto byte=[&](int n){source.append(static_cast<char>(n));};
    auto str=[&](const QByteArray& s){assert(s.size()<32);byte(0xa0+s.size());source.append(s);};
    for(int n:{0x25,0x20,0,0,0x94,0x90,0x91,0x95,0}) byte(n);
    str("Triangle");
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
    assert(vertices.size()==3 && vertices.at(1).toArray().at(0).toDouble()==16);
    assert(project.open(QIODevice::ReadOnly) && project.readAll()==source);
    assert(QFileInfo::exists(QDir(output).filePath(data.value("texture").toString())));
    std::cout<<"Prisma archive and static conversion tests passed\n";
}
