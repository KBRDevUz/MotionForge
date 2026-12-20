#include "../../CppProject/UI/NativeDialogTheme.hpp"
#include "../../CppProject/UI/MaterialStudio.hpp"
#include "../../CppProject/UI/LucideIcons.hpp"
#include <QApplication>
#include <QDialogButtonBox>
#include <QComboBox>
#include <QFileInfo>
#include <QImage>
#include <QPushButton>
#include <QSlider>
#include <cassert>

int main(int argc,char** argv)
{
    QApplication app(argc,argv);
    MotionForge::Ui::InstallNativeUi(&app);
    using namespace MotionForge::EditingUI;
    Material material;
    material.color=0x9a7858;
    // Use the real bundled frost texture, exactly as the editor does.
    const auto frostPath=QFileInfo(QStringLiteral("GmProject/datafiles/Data/Render/FrozenGlass.png")).absoluteFilePath();
    const auto frostPng=readMaterialImage(frostPath);
    assert(validateMaterialPng(frostPng));
    MaterialStudio studio(material,true,true,frostPath);
    MotionForge::Ui::DialogTheme theme;
    MotionForge::Ui::ApplyDialogTheme(&studio,theme);
    studio.show();
    app.processEvents();
    assert(studio.property("motionforgeThemeApplied").toBool());
    const auto sliders=studio.findChildren<QSlider*>();
    assert(sliders.size()==3);
    sliders.front()->setValue(470);
    auto* apply=studio.findChild<QPushButton*>("primary");
    assert(apply && !apply->icon().isNull());
    if(argc>1) assert(studio.grab().save(QString::fromLocal8Bit(argv[1]),"PNG"));
    apply->click();
    assert(studio.result()==QDialog::Accepted);
    assert(std::abs(studio.materialResult().alpha-.47)<1e-9);
    // Exercise the new preset separately, starting with existing PBR maps.
    Material previous=material;
    previous.alpha=.35;previous.roughness=.15;previous.metallic=.9;previous.emission=2;previous.format=1;
    previous.maps[1]={frostPng,false,false,"previous-packed.png"};
    previous.maps[2]={frostPng,false,false,"previous-normal.png"};
    MaterialStudio frost(previous,true,true,frostPath);
    MotionForge::Ui::ApplyDialogTheme(&frost,theme);
    frost.show();
    app.processEvents();
    auto* picker=frost.findChild<QComboBox*>("mfMaterialPreset");
    assert(picker);
    const int index=picker->findText("Frozen glass overlay");
    assert(index>0);
    picker->setCurrentIndex(index);
    app.processEvents();
    const auto frozen=frost.materialResult();
    assert(frozen.alpha==1 && std::abs(frozen.roughness-.72)<1e-9 && frozen.metallic==0 && frozen.emission==0);
    assert(frozen.color==0xffffff && frozen.format==0);
    assert(frozen.maps[0].changed && !frozen.maps[0].useDefault && frozen.maps[0].png==frostPng);
    assert(frozen.maps[0].name=="FrozenGlass.png");
    for(int map=1;map<3;++map)
        assert(frozen.maps[map].changed && frozen.maps[map].useDefault && frozen.maps[map].png.isEmpty());
    const auto frozenImage=QImage::fromData(frozen.maps[0].png,"PNG");
    assert(frozenImage.size()==QSize(1586,992) && frozenImage.hasAlphaChannel());
    assert(frozenImage.pixelColor(frozenImage.width()/2,frozenImage.height()/2).alpha()==0);
    if(argc>1) assert(frost.grab().save(QString::fromLocal8Bit(argv[1])+".frost.png","PNG"));
    auto* frostApply=frost.findChild<QPushButton*>("primary");
    assert(frostApply && !frostApply->icon().isNull());
    frostApply->click();
    assert(frost.result()==QDialog::Accepted);
    MaterialStudio disabled(previous,false,true,frostPath);
    auto* disabledPicker=disabled.findChild<QComboBox*>("mfMaterialPreset");
    assert(disabledPicker && disabledPicker->findText("Frozen glass overlay")==-1);
    QMessageBox warning(QMessageBox::Warning,"Warning","Test alert",QMessageBox::Ok);
    warning.show();
    app.processEvents();
    assert(warning.property("motionforgeThemeApplied").toBool());
    assert(!warning.iconPixmap().isNull());
    warning.close();
    assert(!MotionForge::Ui::LineIcon("folder-open",Qt::white).isNull());
}
