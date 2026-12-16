#include "../../CppProject/MeshImport/MeshImport.hpp"
#include <QCoreApplication>
#include <cassert>
#include <iostream>
using namespace MotionForge::MeshImport;
static void save(const QString& path,const QByteArray& bytes) {
    QFile file(path); assert(file.open(QIODevice::WriteOnly)); assert(file.write(bytes)==bytes.size());
}
static QJsonObject object(const QString& path){return QJsonDocument::fromJson(readBounded(path)).object();}
static void put32(QByteArray& b,uint32_t v){for(int i=0;i<4;++i)b.append(static_cast<char>(v>>(8*i)));}
static void putFloat(QByteArray& b,float x){uint32_t v;std::memcpy(&v,&x,4);put32(b,v);}
static QJsonObject check(const Result& result) {
    const auto scene=object(result.path);assert(scene.value("format").toInt()==36);
    const auto directory=QFileInfo(result.path).absolutePath();
    const auto timelines=scene.value("timelines").toArray();
    assert(timelines.size()==2&&timelines[1].toObject().value("type").toString()=="model_part");
    assert(timelines[1].toObject().value("default_values").toObject().contains("RGB_MUL"));
    for(const auto& r:scene.value("resources").toArray()){
        const auto res=r.toObject();const auto path=QDir(directory).filePath(res.value("filename").toString());assert(QFileInfo(path).isFile());
        if(res.value("type").toString()=="model"){
            const QJsonObject model=object(path);
            const auto shape=model.value("parts").toArray()[0].toObject().value("shapes").toArray()[0].toObject();
            assert(shape.value("vertices").toArray().size()==3&&shape.value("normals").toArray().size()==3);
            assert(shape.value("uv_normalized").toBool());
            assert(shape.value("texture_size").toArray()==QJsonArray({4,2}));
            assert(QFileInfo(QDir(directory).filePath(shape.value("texture").toString())).isFile());
            assert(shape.contains("texture_normal")&&shape.contains("texture_material"));
            return shape;
        }
    }
    assert(false);return {};
}
int main(int argc,char** argv){
    QCoreApplication app(argc,argv);QTemporaryDir dir;assert(dir.isValid());
    const auto root=dir.path(),work=QDir(root).filePath("imports");
    QImage image(4,2,QImage::Format_RGBA8888);image.fill(QColor(160,100,200));assert(image.save(QDir(root).filePath("diffuse.png")));
    const auto mtl=QDir(root).filePath("mesh.mtl");
    save(mtl,"newmtl Color\nKd .4 .6 .8\nd .65\nPr .4\nPm .3\nmap_Kd diffuse.png\nnorm diffuse.png\nmap_Pr diffuse.png\n");
    const auto obj=QDir(root).filePath("mesh.obj");
    save(obj,"mtllib mesh.mtl\no Model\nv 0 0 0\nv 1 0 0\nv 0 1 0\nvt 0 0\nvt 1 0\nvt 0 1\nusemtl Color\nf 1/1 2/2 3/3\n");
    const auto converted=Converter().convert(obj,work);assert(converted.warnings.isEmpty());check(converted);
    // A GLB scene containing one textured triangle, two maps, and translated node.
    QByteArray bin;
    for(float x:{0.f,0.f,0.f,1.f,0.f,0.f,0.f,1.f,0.f,0.f,0.f,1.f,0.f,0.f,1.f})putFloat(bin,x);
    QBuffer png;png.open(QIODevice::WriteOnly);assert(image.save(&png,"PNG"));
    const int imageOffset=bin.size(),imageLength=png.data().size();bin.append(png.data());
    const int length=bin.size();while(bin.size()%4)bin.append(char(0));
    auto gltf=QJsonDocument::fromJson(R"({
      "asset":{"version":"2.0"},
      "scene":0,"scenes":[{"nodes":[0]}],"nodes":[{"mesh":0,"translation":[2,0,0]}],
      "meshes":[{"primitives":[{"attributes":{"POSITION":0,"TEXCOORD_0":1},"material":0}]}],
      "accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3"},{"bufferView":1,"componentType":5126,"count":3,"type":"VEC2"}],
      "images":[{"bufferView":2,"mimeType":"image/png"}],"textures":[{"source":0}],
      "materials":[{"name":"Color","normalTexture":{"index":0},"pbrMetallicRoughness":{"baseColorTexture":{"index":0},"metallicRoughnessTexture":{"index":0},"baseColorFactor":[0.4,0.6,0.8,1],"roughnessFactor":0.5,"metallicFactor":0.4}}]
    })").object();
    gltf.insert("buffers",QJsonArray{QJsonObject{{"byteLength",length}}});
    gltf.insert("bufferViews",QJsonArray{QJsonObject{{"buffer",0},{"byteOffset",0},{"byteLength",36}},QJsonObject{{"buffer",0},{"byteOffset",36},{"byteLength",24}},QJsonObject{{"buffer",0},{"byteOffset",imageOffset},{"byteLength",imageLength}}});
    QByteArray json=QJsonDocument(gltf).toJson(QJsonDocument::Compact);while(json.size()%4)json.append(' ');
    QByteArray data;put32(data,0x46546c67);put32(data,2);put32(data,static_cast<uint32_t>(28+json.size()+bin.size()));
    put32(data,json.size());put32(data,0x4e4f534a);data+=json;put32(data,bin.size());put32(data,0x004e4942);data+=bin;
    const auto glb=QDir(root).filePath("mesh.glb");save(glb,data);
    const auto imported=Converter().convert(glb,work);assert(imported.warnings.isEmpty());const auto shape=check(imported);
    assert(shape.value("from").toArray()[0].toDouble()==32);
    // Invalid input is rejected without leaving a partially populated workspace.
    const auto invalid=QDir(root).filePath("bad.glb");save(invalid,data.left(40));
    const auto count=QDir(work).entryList(QDir::Dirs|QDir::NoDotAndDotDot).size();
    bool rejected=false;try{Converter().convert(invalid,work);}catch(const std::exception&){rejected=true;}
    assert(rejected&&QDir(work).entryList(QDir::Dirs|QDir::NoDotAndDotDot).size()==count);
    std::cout<<"OBJ+MTL and GLB native geometry/material/texture conversion fixtures passed\n";
}
