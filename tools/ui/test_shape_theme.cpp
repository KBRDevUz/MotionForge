#include "../../CppProject/UI/NativeDialogTheme.hpp"
#include "../../CppProject/UI/MaterialStudio.hpp"
#include "../../CppProject/UI/LucideIcons.hpp"
#include <QApplication>
#include <QDialogButtonBox>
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
    MaterialStudio studio(material,true,true);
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
    QMessageBox warning(QMessageBox::Warning,"Warning","Test alert",QMessageBox::Ok);
    warning.show();
    app.processEvents();
    assert(warning.property("motionforgeThemeApplied").toBool());
    assert(!warning.iconPixmap().isNull());
    warning.close();
    assert(!MotionForge::Ui::LineIcon("folder-open",Qt::white).isNull());
}
