#include "../../CppProject/Blockbench/BlockbenchModel.hpp"
#include <QCoreApplication>
#include <QFileInfo>
#include <iostream>
int main(int argc,char** argv)
{
    QCoreApplication app(argc,argv);
    if(argc<3 || argc>5)
    {
        std::cerr<<"Usage: blockbench-convert source.bbmodel output-parent [fps=30] [clip-index=-1]\n";return 2;
    }
    bool ok=true;const double fps=argc>3?QString::fromUtf8(argv[3]).toDouble(&ok):30;
    if(!ok) return 2;
    const int clip=argc>4?QString::fromUtf8(argv[4]).toInt(&ok):-1;
    if(!ok) return 2;
    const auto result=MotionForge::Blockbench::convertFile(QString::fromUtf8(argv[1]),QString::fromUtf8(argv[2]),fps,clip);
    std::cout<<result.toStdString()<<'\n';return QFileInfo::exists(result)?0:1;
}
