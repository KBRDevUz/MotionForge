#include "../../CppProject/Prisma/PrismaArchive.hpp"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <iostream>

int main(int argc,char** argv)
{
    QCoreApplication app(argc,argv);
    if(argc<3 || argc>4)
    {
        std::cerr<<"Usage: prisma-convert INPUT OUTPUT_DIRECTORY [TIMELINE_FPS]\n";
        return 2;
    }
    bool valid=true;
    const double fps=argc==4?QString::fromLocal8Bit(argv[3]).toDouble(&valid):0;
    if(!valid || !QDir().mkpath(QString::fromLocal8Bit(argv[2]))) return 2;
    const QString result=MotionForge::Prisma::convertFile(QString::fromLocal8Bit(argv[1]),QString::fromLocal8Bit(argv[2]),fps);
    const QFileInfo file(result);
    if(!file.isFile() || file.suffix()!="miobject")
    {
        std::cerr<<result.toStdString()<<"\n";
        return 1;
    }
    QFile report(file.dir().filePath("motionforge-conversion-report.json"));
    if(!report.open(QIODevice::ReadOnly)) return 1;
    auto json=QJsonDocument::fromJson(report.readAll()).object();
    json.insert("scenePath",result);
    std::cout<<QJsonDocument(json).toJson(QJsonDocument::Indented).toStdString();
    return 0;
}
