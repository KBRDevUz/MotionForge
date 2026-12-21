// Qt component exercise; no claim of a real Windows editor/render test.
#include "../../CppProject/UI/WeightPaintWorkspace.hpp"
#include "../../CppProject/UI/NativeDialogTheme.hpp"
#include "../../CppProject/Rig/WeightPaintStorage.hpp"
#include <QApplication>
#include <QElapsedTimer>
#include <QTemporaryDir>
#include <QSettings>
#include <QScrollBar>
#include <cassert>
#include <iostream>
using namespace MotionForge::WeightPaint;
using MotionForge::Ui::WeightPaintWorkspace;
static QPushButton* button(QDialog& dialog,const QString& text){
    for(auto* choice:dialog.findChildren<QPushButton*>())if(choice->text()==text)return choice;
    return nullptr;
}
static void eventLoop(QApplication& app){
    QElapsedTimer elapsed;elapsed.start();
    while(elapsed.elapsed()<35)app.processEvents(QEventLoop::AllEvents,5);
}
static bool close(double a,double b){return std::abs(a-b)<1e-7;}
int main(int argc,char** argv){
    QApplication app(argc,argv);
    QTemporaryDir preferences;assert(preferences.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,preferences.path());
    QSettings("MotionForge","Editor").clear();
    Source source;
    source.positions={{-1,0,-1},{1,0,-1},{-1,0,1},{1,0,-1},{1,0,1},{-1,0,1}};
    source.uv={{0,0},{1,0},{0,1},{1,0},{1,1},{0,1}};
    source.names=QStringList{"Root","Arm"};
    auto inverse=identityMatrix();inverse[12]=-1;
    source.inverseBinds={identityMatrix(),inverse};
    source.imported=Rows(6,Row{{0,1}});
    prepareSource(source);
    assert(source.signature.size()==64);
    const auto encoded=storeOverride(source,source.imported);
    assert(encodeWeights(loadOverride(source,encoded),2)==encodeWeights(source.imported,2));
    auto changed=source;changed.uv[0][0]=.25;prepareSource(changed);
    bool rejected=false;try{loadOverride(changed,encoded);}catch(const std::invalid_argument&){rejected=true;}assert(rejected);
    auto corrupt=encoded;corrupt[corrupt.size()-2]='$';
    rejected=false;try{loadOverride(source,corrupt);}catch(const std::invalid_argument&){rejected=true;}assert(rejected);
    auto pose=identityMatrix();pose[14]=1;
    WeightPaintWorkspace dialog(Mesh(source.positions,source.pivots,source.imported),source.imported,source.names,
        {identityMatrix(),pose},"Imported skinned mesh");
    MotionForge::Ui::ApplyDialogTheme(&dialog,MotionForge::Ui::DialogTheme{});
    dialog.setMaximumSize(1600,1000); // actual wide component size, even on 800x600 offscreen display
    dialog.show();eventLoop(app);
    auto* bones=dialog.findChild<QListWidget*>("weightBoneList");
    auto* view=dialog.findChild<QComboBox*>("weightView");
    auto* posed=dialog.findChild<QCheckBox*>("weightPosed");
    auto* canvas=dialog.findChild<QWidget*>("weightPaintCanvas");
    auto* search=dialog.findChild<QLineEdit*>("weightBoneSearch");
    assert(bones&&view&&posed&&canvas&&search&&bones->count()==2&&posed->isEnabled());
    search->setText("arm");assert(bones->item(0)->isHidden()&&!bones->item(1)->isHidden());
    bones->setCurrentRow(1);search->clear();view->setCurrentIndex(1);eventLoop(app);
    auto* automatic=button(dialog,"Automatic weights"),*normalize=button(dialog,"Normalize all"),*undo=button(dialog,"Undo"),*redo=button(dialog,"Redo");
    assert(automatic&&normalize&&undo&&redo&&!undo->isEnabled());
    automatic->click();assert(undo->isEnabled()&&weight(dialog.weights()[1],1)>0);
    undo->click();assert(redo->isEnabled()&&close(weight(dialog.weights()[1],1),0));
    // Real mouse event at projected corner touches actual imported corner.
    auto* radius=dialog.findChild<QSlider*>("weightBrushRadius");
    auto* strength=dialog.findChild<QSlider*>("weightBrushStrength");
    assert(radius&&strength);
    radius->setValue(36);strength->setValue(100);eventLoop(app);
    const double scale=.43*std::min(canvas->width(),canvas->height())/std::sqrt(2.);
    const QPointF at(canvas->width()*.5+scale,canvas->height()*.5+scale);
    QMouseEvent press(QEvent::MouseButtonPress,at,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent release(QEvent::MouseButtonRelease,at,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    QApplication::sendEvent(canvas,&press);QApplication::sendEvent(canvas,&release);eventLoop(app);
    assert(weight(dialog.weights()[1],1)>.90&&weight(dialog.weights()[3],1)>.90);
    assert(undo->isEnabled()&&!redo->isEnabled());
    undo->click();assert(close(weight(dialog.weights()[1],1),0));
    redo->click();assert(weight(dialog.weights()[1],1)>.90);
    posed->setChecked(true);eventLoop(app);
    const auto screenshot=qEnvironmentVariable("MF_WEIGHT_SCREENSHOT");
    for(int width:{1060,640}){
        dialog.resize(width,620);eventLoop(app);
        assert(dialog.width()==width&&canvas->width()>=285&&canvas->height()>=220);
        auto* controls=dialog.findChild<QWidget*>("weightPaintControls");
        auto* heading=dialog.findChild<QLabel*>("weightBoneHeading");
        assert(controls&&heading);
        assert(controls->grab().toImage().pixelColor(1,1).lightness()<100);
        assert(heading->fontMetrics().horizontalAdvance(heading->text())<=heading->width());
        const auto image=canvas->grab().toImage();
        assert(!image.isNull());
        bool colored=false;
        for(int y=40;y<image.height()-45&&!colored;y+=4)for(int x=0;x<image.width();x+=4){
            auto color=image.pixelColor(x,y);if(color.red()>150&&color.green()>80&&color.blue()<150){colored=true;break;}
        }
        assert(colored);
        if(!screenshot.isEmpty())assert(dialog.grab().save(screenshot+QString(".%1.png").arg(width)));
    }
    normalize->click();
    auto* apply=button(dialog,"Apply weights");assert(apply);apply->click();
    assert(dialog.acceptedWeights()&&dialog.result()==QDialog::Accepted);
    WeightPaintWorkspace reopened(Mesh(source.positions,source.pivots,source.imported),source.imported,source.names,
        {identityMatrix(),pose},"Another instance");
    auto* reopenedRadius=reopened.findChild<QSlider*>("weightBrushRadius");
    auto* reopenedStrength=reopened.findChild<QSlider*>("weightBrushStrength");
    assert(reopenedRadius&&reopenedStrength&&reopenedRadius->value()==36&&reopenedStrength->value()==100);
    auto* resetBrush=button(reopened,"Reset brush");assert(resetBrush);resetBrush->click();
    assert(reopenedRadius->value()==48&&reopenedStrength->value()==30);
    assert(close(weight(reopened.weights()[1],1),0)); // UI preference reset must not alter skin data
    const auto result=loadOverride(source,storeOverride(source,dialog.weights()));
    assert(weight(result[1],1)>.90);
    std::cout<<"PASS: native weight workspace search, automatic, brush input, undo/redo, pose preview, compact layout, apply and source-bound persistence (Qt component fixture)\n";
}
