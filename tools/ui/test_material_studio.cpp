// Standalone Qt test (Qt Widgets + Gui + Core, C++17). No MotionForge runtime required.
#include "../../CppProject/UI/MaterialStudio.hpp"
#include <QApplication>
#include <cassert>

int main(int argc,char** argv)
{
    QApplication app(argc,argv);
    using namespace MotionForge::EditingUI;
    Material original;
    original.alpha=.26;original.roughness=.06;original.metallic=.3;original.emission=2;
    original.color=0x7c8832;original.format=1;
    QImage image(8,8,QImage::Format_RGBA8888);image.fill(QColor(10,50,230,90));
    QBuffer buffer(&original.maps[0].png);buffer.open(QIODevice::WriteOnly);
    assert(image.save(&buffer,"PNG"));buffer.close();
    original.maps[2].useDefault=true;
    Material loaded;
    const auto bytes=QJsonDocument(materialJson(original)).toJson(QJsonDocument::Compact);
    assert(parseMaterial(bytes,loaded));
    assert(loaded.alpha==original.alpha&&loaded.roughness==original.roughness);
    assert(loaded.color==original.color&&loaded.format==1);
    assert(loaded.maps[0].changed&&loaded.maps[0].png==original.maps[0].png);
    assert(!loaded.maps[1].changed&&loaded.maps[2].useDefault);
    assert(materialColorValue(materialColor(original.color))==original.color);
    const auto swatch=materialPreview(original,image,128);
    assert(!swatch.isNull() && swatch.width()==128);
    Material opaque=original;opaque.alpha=1;
    assert(materialPreview(opaque,image,128).pixel(64,64)!=swatch.pixel(64,64));
    Material shiny=opaque;shiny.metallic=1;shiny.roughness=.1;
    assert(materialPreview(shiny,image,128).pixel(64,64)!=materialPreview(opaque,image,128).pixel(64,64));
    auto json=materialJson(original);
    json.insert("version",2);assert(!parseMaterial(QJsonDocument(json).toJson(),loaded));
    json=materialJson(original);json.insert("alpha",1.01);assert(!parseMaterial(QJsonDocument(json).toJson(),loaded));
    json=materialJson(original);json.insert("color",0.5);assert(!parseMaterial(QJsonDocument(json).toJson(),loaded));
    json=materialJson(original);json.insert("maps",QJsonArray{QJsonObject{{"mode","external"},{"path","../../outside.png"}}});
    assert(!parseMaterial(QJsonDocument(json).toJson(),loaded));
    json=materialJson(original);auto maps=json.value("maps").toArray();
    maps[0]=QJsonObject{{"mode","embedded"},{"png","not a png"}};
    json.insert("maps",maps);assert(!parseMaterial(QJsonDocument(json).toJson(),loaded));
}

