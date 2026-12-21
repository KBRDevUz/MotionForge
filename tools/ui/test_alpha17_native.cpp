#include "../../CppProject/UI/RigWorkspace.hpp"
#include "../../CppProject/UI/CharacterPresets.hpp"
#include "../../CppProject/UI/NativeDialogTheme.hpp"
#include <QApplication>
#include <QTemporaryDir>
#include <cassert>
#include <iostream>

using MotionForge::Ui::RigWorkspace;
static QPushButton* button(RigWorkspace& dialog,const QString& text){
    for(auto* b:dialog.findChildren<QPushButton*>())if(b->text()==text)return b;
    return nullptr;
}
static QJsonObject joint(const QString& id,const QString& name,const QString& parent,bool rigid,bool ik){
    return {{"id",id},{"name",name},{"parent",parent},{"kind",rigid?"Rigid bone":"Bend joint"},
        {"rigid",rigid},{"locked",false},{"canWrap",!rigid},{"leaf",true},{"hasRest",false},{"canDuplicate",rigid},
        {"pose",QJsonArray{0,0,0,0,0,0,1,1,1,12,0,0}},
        {"channels",QJsonArray{true,true,true,true,true,true,true,true,true,ik,false,false}},
        {"bendMin",QJsonArray{-90,0,0}},{"bendMax",QJsonArray{90,0,0}},
        {"ik",ik},{"ikTarget",ik?"target":""},{"poleTarget",""},{"ikBlend",ik?.4:0},{"poleOffset",0}};
}
int main(int argc,char** argv){
    QApplication app(argc,argv);
    const auto root=joint("root","Root","",true,false);
    const auto limb=joint("arm","Arm","root",false,true);
    const auto target=QJsonObject{{"id","target"},{"name","Hand target"},{"parent",""},{"eligible",true}};
    const auto descendant=QJsonObject{{"id","finger"},{"name","Finger"},{"parent","arm"},{"eligible",true}};
    const QJsonArray nodes={QJsonObject{{"id","root"},{"name","Root"},{"parent",""},{"eligible",true}},
        QJsonObject{{"id","arm"},{"name","Arm"},{"parent","root"},{"eligible",true}},target,descendant};
    const QJsonObject snapshot{{"selected","arm"},{"frame",15},{"joints",QJsonArray{root,limb}},{"targets",nodes}};
    RigWorkspace dialog(snapshot);
    MotionForge::Ui::ApplyDialogTheme(&dialog,MotionForge::Ui::DialogTheme{});
    dialog.show();app.processEvents();
    auto* tree=dialog.findChild<QTreeWidget*>("rigHierarchy");
    assert(tree&&tree->topLevelItemCount()==1&&tree->topLevelItem(0)->childCount()==1);
    assert(tree->currentItem()->data(0,Qt::UserRole).toString()=="arm");
    auto* fk=button(dialog,"FK · 0%");auto* apply=button(dialog,"Apply IK / FK");
    assert(fk&&apply&&fk->isEnabled()&&apply->isEnabled());
    // No feedback-loop target may be selected from the combo boxes.
    for(auto* combo:dialog.findChildren<QComboBox*>())assert(combo->findData("finger")<0&&combo->findData("arm")<0);
    bool actualTarget=false;for(auto* combo:dialog.findChildren<QComboBox*>())if(combo->currentData().toString()=="target")actualTarget=true;
    assert(actualTarget);
    const auto screenshot=qEnvironmentVariable("MF_RIG_SCREENSHOT");
    auto* tabs=dialog.findChild<QTabWidget*>("rigEditorTabs");assert(tabs&&tabs->count()==3);
    for(const int width:{900,540}){
        dialog.resize(width,580);app.processEvents();
        for(int tab=0;tab<tabs->count();++tab){
            tabs->setCurrentIndex(tab);app.processEvents();
            auto* scroll=qobject_cast<QScrollArea*>(tabs->currentWidget());assert(scroll);
            assert(scroll->widget()->width()<=scroll->viewport()->width());
            assert(scroll->horizontalScrollBar()->maximum()==0);
            assert(button(dialog,"Apply pose at playhead")->isVisible()==(tab==0));
            assert(button(dialog,"Apply IK / FK")->isVisible()==(tab==1));
            const auto pageColor=scroll->widget()->grab().toImage().pixelColor(2,2);
            assert(pageColor.lightness()<100); // native dark theme must cover the scroll content
            if(!screenshot.isEmpty())assert(dialog.grab().save(screenshot+QString(".%1-%2.png").arg(width).arg(tab)));
        }
    }
    tabs->setCurrentIndex(1);app.processEvents();
    fk->click();apply->click();const auto edit=QJsonDocument::fromJson(dialog.result().toUtf8()).object();
    assert(edit.value("action")=="ik"&&edit.value("id")=="arm"&&edit.value("target")=="target"&&edit.value("blend").toDouble()==0);
    RigWorkspace rootDialog(QJsonObject{{"selected","root"},{"joints",QJsonArray{root,limb}},{"targets",nodes}});
    assert(button(rootDialog,"Add child bone")->isEnabled());assert(!button(rootDialog,"Apply IK / FK")->isEnabled());
    button(rootDialog,"Add child bone")->click();
    assert(QJsonDocument::fromJson(rootDialog.result().toUtf8()).object().value("action")=="child");
    QTemporaryDir temp;assert(temp.isValid());
    const auto catalog=MotionForge::CharacterPresets::catalog(temp.path());
    assert(catalog.size()==4);
    for(const auto& row:catalog){const auto item=row.toObject();assert(!item.value("id").toString().isEmpty()&&!item.contains("path"));}
    QFile incorrect(QDir(temp.path()).filePath("unrelated.zip"));assert(incorrect.open(QIODevice::WriteOnly));incorrect.write("not an archive");incorrect.close();
    const auto result=MotionForge::CharacterPresets::install({incorrect.fileName()},temp.path());
    assert(result.installed.isEmpty()&&result.errors.size()==1);
    std::cout<<"PASS: native Bone Editor hierarchy and commands, independent target picker, character catalogue and wrong-archive rejection (Qt fixture)\n";
}
