#include "../../CppProject/Prisma/PrismaArchive.hpp"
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
    std::cout<<"Prisma archive tests passed\n";
}
