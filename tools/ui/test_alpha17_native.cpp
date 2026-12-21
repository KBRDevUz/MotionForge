#include "../../CppProject/UI/RigWorkspace.hpp"
#include "../../CppProject/UI/CharacterPresets.hpp"
#include "../../CppProject/UI/CharacterStudio.hpp"
#include "../../CppProject/UI/CharacterMotionStudio.hpp"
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
    assert(catalog.size()==274);
    for(const auto& row:catalog){const auto item=row.toObject();assert(!item.value("id").toString().isEmpty()&&!item.contains("path"));}
    QFile incorrect(QDir(temp.path()).filePath("unrelated.zip"));assert(incorrect.open(QIODevice::WriteOnly));incorrect.write("not an archive");incorrect.close();
    const auto result=MotionForge::CharacterPresets::install({incorrect.fileName()},temp.path());
    assert(result.installed.isEmpty()&&result.errors.size()==1);
    // Folder installation does not scan unrelated ZIPs or create fake rigs.
    const auto noArchive=MotionForge::CharacterPresets::installFolder(temp.path(),temp.path());
    assert(noArchive.installed.isEmpty()&&noArchive.errors.size()==1);
    QFile spoof(QDir(temp.path()).filePath("Face Model.zip"));assert(spoof.open(QIODevice::WriteOnly));spoof.write("wrong SHA");spoof.close();
    const auto invalidFolder=MotionForge::CharacterPresets::installFolder(temp.path(),temp.path());
    assert(invalidFolder.installed.isEmpty()&&invalidFolder.errors.size()==1&&invalidFolder.errors[0].contains("verified"));
    using Studio=MotionForge::Ui::CharacterStudio;
    Studio::ViewState startup;startup.selectedId="face-feminine";startup.category="Character rigs";
    Studio studio(temp.path(),startup);
    MotionForge::Ui::ApplyDialogTheme(&studio,MotionForge::Ui::DialogTheme{});
    studio.setMaximumSize(1600,1000);studio.show();app.processEvents();
    auto* search=studio.findChild<QLineEdit*>("characterSearch");
    auto* filter=studio.findChild<QCheckBox*>("characterInstalledOnly");
    auto* presets=studio.findChild<QListWidget*>("characterPresetCatalog");
    auto* details=studio.findChild<QTextBrowser*>("characterPresetDetails");
    auto* installFolder=studio.findChild<QPushButton*>("characterInstallFolder");
    auto* installFiles=studio.findChild<QPushButton*>("characterInstallFiles");
    auto* addPreset=studio.findChild<QPushButton*>("primaryButton");
    assert(search&&filter&&presets&&details&&installFolder&&installFiles&&addPreset);
    assert(presets->count()==4&&!addPreset->isEnabled()&&details->toPlainText().contains("EyesPupil"));
    search->setText("Lapis masculine");assert(presets->count()==1&&presets->currentItem()==nullptr);
    presets->setCurrentRow(0);assert(studio.selection().selectedId=="lapis-masculine"&&details->toPlainText().contains("Right Eye")&&!addPreset->isEnabled());
    filter->setChecked(true);assert(presets->count()==0&&details->toPlainText().contains("No matching"));
    filter->setChecked(false);assert(presets->count()==1&&presets->currentItem()!=nullptr&&studio.selection().selectedId=="lapis-masculine");
    search->clear();assert(presets->count()==4&&studio.selection().selectedId=="lapis-masculine");
    const auto characterShot=qEnvironmentVariable("MF_CHARACTER_SCREENSHOT");
    for(int width:{720,520}){
        studio.resize(width,580);app.processEvents();assert(studio.width()==width);
        assert(addPreset->isVisible()&&installFiles->isVisible()&&presets->horizontalScrollBar()->maximum()==0);
        auto* cancel=studio.findChild<QPushButton*>("characterCancel");assert(cancel);
        for(auto* button:{installFiles,installFolder,cancel,addPreset})assert(button->width()>=button->sizeHint().width());
        assert(addPreset->geometry().left()>cancel->geometry().right());
        if(!characterShot.isEmpty())assert(studio.grab().save(characterShot+QString(".%1.png").arg(width)));
    }
    installFolder->click();assert(studio.result()==QDialog::Accepted&&studio.action()==Studio::Action::InstallFolder);
    Studio restored(temp.path(),studio.selection(),"Verified archive required.");
    assert(restored.selection().selectedId=="lapis-masculine");
    restored.findChild<QPushButton*>("characterInstallFiles")->click();
    assert(restored.action()==Studio::Action::InstallFiles);
    Studio attachDialog(temp.path(),startup,{},nullptr,"KANROJIXON / Head");
    auto* attach=attachDialog.findChild<QCheckBox*>("characterAttachToHead");
    assert(attach&&attach->isChecked()&&attachDialog.selection().attachToHead);
    attach->setChecked(false);assert(!attachDialog.selection().attachToHead);
    assert(!studio.findChild<QCheckBox*>("characterAttachToHead")->isVisible());
    Studio::ViewState allState;Studio library(temp.path(),allState);
    auto* packList=library.findChild<QListWidget*>("characterPresetCatalog");
    auto* packCategory=library.findChild<QComboBox*>("characterCategory");
    assert(packList->count()==274&&packCategory->findData("Animation clips")>=0);
    packCategory->setCurrentIndex(packCategory->findData("Animation clips"));assert(packList->count()==33);
    library.findChild<QLineEdit*>("characterSearch")->setText("Walking confident");assert(packList->count()==1);
    packList->setCurrentRow(0);assert(!library.findChild<QPushButton*>("primaryButton")->isEnabled());
    using Motion=MotionForge::Ui::CharacterMotionStudio;
    Motion motion("cat-ears","group-1","Cat Ears",30);
    MotionForge::Ui::ApplyDialogTheme(&motion,MotionForge::Ui::DialogTheme{});
    motion.show();app.processEvents();
    auto* motionClip=motion.findChild<QComboBox*>("characterMotionClip");
    auto* motionFrames=motion.findChild<QSpinBox*>("characterMotionFrames");
    auto* motionSlot=motion.findChild<QSpinBox*>("characterMotionMouthSlot");
    auto* motionAdd=motion.findChild<QPushButton*>("primaryButton");
    assert(motionClip&&motionFrames&&motionSlot&&motionAdd&&motionClip->count()==3&&!motionSlot->isVisible());
    motionClip->setCurrentIndex(motionClip->findData("ear-listen"));assert(motionFrames->value()==24);
    const auto motionShot=qEnvironmentVariable("MF_CHARACTER_MOTION_SCREENSHOT");
    if(!motionShot.isEmpty())assert(motion.grab().save(motionShot+".ears.png"));
    motionAdd->click();assert(motion.result()==QDialog::Accepted);
    const auto command=motion.resultCommand();assert(command.value("target")=="group-1"&&command.value("clip")=="ear-listen");
    assert(MotionForge::CharacterMotion::jsonPlan("cat-ears",command).value("controls").toArray().size()==2);
    Motion face("face-feminine","group-2","Face",30);
    MotionForge::Ui::ApplyDialogTheme(&face,MotionForge::Ui::DialogTheme{});
    face.show();app.processEvents();
    auto* faceClip=face.findChild<QComboBox*>("characterMotionClip");
    faceClip->setCurrentIndex(faceClip->findData("mouth-slot"));app.processEvents();
    auto* faceSlot=face.findChild<QSpinBox*>("characterMotionMouthSlot");assert(faceSlot->isVisible());faceSlot->setValue(15);
    assert(!face.findChild<QDoubleSpinBox*>("characterMotionStrength")->isEnabled());
    if(!motionShot.isEmpty())assert(face.grab().save(motionShot+".face.png"));
    face.findChild<QPushButton*>("primaryButton")->click();
    assert(face.resultCommand().value("slot").toInt()==15);
    assert(!MotionForge::CharacterMotion::validRequest(face.resultCommand(),"cat-ears"));
    // Optional integration using exact owner-authorized originals in a local
    // directory. Public Actions has no third-party archive bytes; it exercises
    // missing/rejected states only.
    const auto originals=qEnvironmentVariable("MF_ORIGINAL_CHARACTER_ARCHIVES");
    if(!originals.isEmpty()){
        QTemporaryDir installed;assert(installed.isValid());
        const auto verified=MotionForge::CharacterPresets::installFolder(originals,installed.path());
        assert(verified.installed.size()>=3&&verified.errors.isEmpty());
        const auto ready=MotionForge::CharacterPresets::catalog(installed.path());
        assert(ready.size()==274);
        for(const auto& value:ready)if(value.toObject().value("kind")=="rig")assert(value.toObject().value("installed").toBool());
        Studio installedDialog(installed.path(),startup,{},nullptr,"Player / Head");
        auto* button=installedDialog.findChild<QPushButton*>("primaryButton");assert(button&&button->isEnabled());
        button->click();assert(installedDialog.action()==Studio::Action::Add&&installedDialog.selection().selectedId=="face-feminine"&&installedDialog.selection().attachToHead);
        std::cout<<"Verified local original character archives installed and available in the shared catalog\n";
    }
    std::cout<<"PASS: native Bone Editor hierarchy and commands, independent target picker, character catalogue search, filter, folder/file workflow and wrong-archive rejection (Qt fixture)\n";
}

