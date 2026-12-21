#include "../../CppProject/UI/SecondaryMotionStudio.hpp"
#include "../../CppProject/UI/NativeDialogTheme.hpp"
#include <QApplication>
#include <QPushButton>
#include <cassert>
#include <iostream>
using namespace MotionForge::SecondaryMotion;
int main(int argc,char** argv){
    QApplication app(argc,argv);
    MotionForge::Ui::SecondaryMotionStudio dialog(QStringList{"Anchor A","Anchor B","Track C","Track D","Track E","Track F"},true);
    MotionForge::Ui::ApplyDialogTheme(&dialog,{});
    dialog.show();app.processEvents();
    auto* topology=dialog.findChild<QComboBox*>("secondaryTopology");
    auto* tracks=dialog.findChild<QListWidget*>("secondaryTracks");
    auto* cols=dialog.findChild<QSpinBox*>("secondaryColumns");
    auto* frames=dialog.findChild<QSpinBox*>("secondaryFrames");
    auto* bake=dialog.findChild<QPushButton*>("primaryButton");
    assert(topology&&tracks&&cols&&frames&&bake);
    assert(!cols->isEnabled()&&tracks->item(0)->text().contains("Anchor")&&tracks->item(1)->text().contains("Simulated"));
    topology->setCurrentIndex(2);cols->setValue(3);frames->setValue(20);
    assert(cols->isEnabled()&&bake->isEnabled()&&tracks->item(2)->text().contains("Anchor")&&tracks->item(3)->text().contains("Simulated"));
    // Change topology, check that its real configuration reaches the solver.
    cols->setValue(2);assert(bake->isEnabled()&&tracks->item(2)->text().contains("Simulated"));
    cols->setValue(3);
    const auto shot=qEnvironmentVariable("MF_SECONDARY_SCREENSHOT");
    for(int w:{790,580}){
        dialog.resize(w,610);app.processEvents();
        assert(tracks->width()>80&&bake->isVisible()&&bake->isEnabled());
        if(!shot.isEmpty())assert(dialog.grab().save(shot+QString(".%1.png").arg(w)));
    }
    bake->click();assert(dialog.result()==QDialog::Accepted);
    auto config=QJsonDocument::fromJson(dialog.config().toUtf8()).object();
    assert(config.value("mode")=="cloth"&&config.value("columns").toInt()==3&&config.value("frames").toInt()==20);
    QJsonArray positions;
    for(int y=0;y<2;++y)for(int x=0;x<3;++x)positions.append(QJsonArray{double(x),0.,3.-y});
    QJsonArray anchors;
    for(int f=0;f<=20;++f){
        QJsonArray frame;for(int x=0;x<3;++x)frame.append(QJsonArray{x+f*.02,0.,3.});
        anchors.append(frame);
    }
    QJsonObject request{{"config",config},{"fps",30},{"units",1},{"positions",positions},{"anchors",anchors},{"boxes",QJsonArray()}};
    auto response=QJsonDocument::fromJson(bakeTrackJson(QString::fromUtf8(QJsonDocument(request).toJson(QJsonDocument::Compact))).toUtf8()).object();
    assert(response.value("ok").toBool()&&response.value("fixed").toInt()==3&&response.value("tracks").toArray().size()==3);
    for(const auto track:response.value("tracks").toArray())assert(track.toArray().size()==21);
    request["anchors"]=QJsonArray();
    response=QJsonDocument::fromJson(bakeTrackJson(QString::fromUtf8(QJsonDocument(request).toJson(QJsonDocument::Compact))).toUtf8()).object();
    assert(!response.value("ok").toBool()&&!response.value("error").toString().isEmpty());
    std::cout<<"PASS: secondary motion native UI mode/grid/anchor controls, bake settings, JSON solver integration and malformed request (Qt component fixture)\n";
}
