#include "../../CppProject/UI/CharacterPresets.hpp"
#include "../../CppProject/Prisma/PrismaArchive.hpp"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QJsonDocument>
#include <QSet>
#include <cassert>
#include <iostream>
#define ZIP_STATIC
#include <zip.h>
using namespace MotionForge;
static void makeZip(const QString& file,const QList<QPair<QString,QByteArray>>& entries){
    int err=0;auto* zip=zip_open(file.toUtf8().constData(),ZIP_CREATE|ZIP_TRUNCATE,&err);assert(zip);
    for(const auto& pair:entries){
        auto* data=zip_source_buffer(zip,pair.second.constData(),static_cast<zip_uint64_t>(pair.second.size()),0);
        assert(data&&zip_file_add(zip,pair.first.toUtf8().constData(),data,ZIP_FL_ENC_UTF_8)>=0);
    }
    assert(zip_close(zip)==0);
}
static QByteArray read(const QString& file){QFile f(file);assert(f.open(QIODevice::ReadOnly));return f.readAll();}
static QJsonObject json(const QString& file){return QJsonDocument::fromJson(read(file)).object();}
int main(int argc,char** argv){
    QCoreApplication app(argc,argv);
    QTemporaryDir work;assert(work.isValid());
    const auto all=CharacterPresets::catalog(work.path());assert(all.size()==274);
    QSet<QString> ids;QMap<QString,int> types;int issues=0;
    for(const auto& value:all){
        const auto row=value.toObject();const auto id=row.value("id").toString();
        assert(!id.isEmpty()&&!ids.contains(id)&&!row.contains("path")&&!row.contains("entry"));
        ids.insert(id);types[row.value("kind").toString()]++;
        if(!row.value("missing").toString().isEmpty())issues++;
    }
    assert(types["rig"]==4&&types["model"]==208&&types["object"]==29&&types["clip"]==33&&issues==10);
    assert(CharacterPresets::find("new-year-hat")->attachable);
    assert(!CharacterPresets::find("school-desk")->attachable);
    assert(CharacterPresets::find("fc5-walking-confident")->kind=="clip");
    const auto relevant=CharacterPresets::catalogForPrompt("snowy pine tree",work.path());assert(relevant.size()<=40);
    bool pine=false;for(const auto& value:relevant)pine|=value.toObject().value("id")=="fc5-pine-tree-snowy-3d";
    assert(pine);
    const auto pack=QDir(work.path()).filePath("fixture.zip");
    const QByteArray model=R"({"name":"Test model","texture":"base.png","parts":[{"name":"Test","texture":"base.png","shapes":[]}]})";
    const QByteArray object=R"({"format":35,"timelines":[{"name":"Fixture"}],"resources":[]})";
    const QByteArray clip=R"({"format":34,"tempo":24,"length":12,"keyframes":[{"position":0,"part_name":"head","values":{}}]})";
    const QByteArray texture="test image payload";
    makeZip(pack,{{"A/Test.mimodel",model},{"A/base.png",texture},{"B/Test.miobject",object},{"C/Test.miframes",clip},{"common/same.png",texture},{"Helpful note!.txt","fixture credit"}});
    CharacterPresets::Preset preset;
    preset.id="fixture-model";preset.kind="model";preset.entry="A/Test.mimodel";preset.sha=CharacterPresets::digest(pack);preset.aliases.insert("recover.png","common/same.png");
    const auto output=Prisma::extractVerifiedAsset(pack,work.path(),preset);
    assert(QFileInfo::exists(output)&&read(output)==model&&QFileInfo(output).fileName().startsWith("asset-fixture-model-"));
    const auto folder=QFileInfo(output).dir();
    assert(read(folder.filePath("base.png"))==texture&&read(folder.filePath("recover.png"))==texture);
    assert(read(folder.filePath("Helpful note!.txt"))=="fixture credit");
    assert(!QFileInfo::exists(folder.filePath("B/Test.miobject")));
    const auto second=Prisma::extractVerifiedAsset(pack,work.path(),preset);assert(second!=output&&QFileInfo::exists(second));
    preset.aliases.clear();preset.kind="object";preset.entry="B/Test.miobject";
    assert(read(Prisma::extractVerifiedAsset(pack,work.path(),preset))==object);
    preset.kind="clip";preset.entry="C/Test.miframes";
    assert(read(Prisma::extractVerifiedAsset(pack,work.path(),preset))==clip);
    preset.entry="../outside.miframes";assert(Prisma::extractVerifiedAsset(pack,work.path(),preset).contains("blocked"));
    preset.entry="C/Test.miframes";preset.sha="incorrect";assert(Prisma::extractVerifiedAsset(pack,work.path(),preset).contains("integrity"));
    const auto hat=QDir(work.path()).filePath("hat-fixture.zip");
    const QString tex=QString::fromUtf8(u8"\u0448\u0430\u043f\u043a\u0430 \u0442\u0435\u043a\u0441\u0442\u0443\u0440\u0430.png");
    makeZip(hat,{{"hat/model.mimodel",R"({"texture":"default.png","texture_size":[16,16],"parts":[{"name":"hat","texture":"H0?:0 B5:ABC@0.png","shapes":[{"texture":"H0?:0 B5:ABC@0.png"}]}]})"},{"hat/"+tex,texture}});
    preset.id="new-year-hat";preset.kind="model";preset.entry="hat/model.mimodel";preset.sha=CharacterPresets::digest(hat);
    const auto fixed=Prisma::extractVerifiedAsset(hat,work.path(),preset);assert(QFileInfo::exists(fixed));
    assert(json(fixed).value("texture")==tex&&json(fixed).value("texture_size").toArray()[0].toInt()==64);
    assert(json(fixed).value("parts").toArray()[0].toObject().value("texture")==tex);
    assert(read(QFileInfo(fixed).dir().filePath(tex))==texture);
    // Test the exact installer payload, not fixtures, when the bundle root is supplied.
    const auto bundles=qEnvironmentVariable("MF_BUNDLED_ASSET_PACKS");
    if(!bundles.isEmpty()){
        const auto actual=CharacterPresets::catalog(work.path(),bundles);
        assert(actual.size()==274);
        int verified=0;int clips=0;
        for(const auto& row:CharacterPresets::entries()){
            const auto path=CharacterPresets::availableArchive(row,work.path(),bundles);
            assert(!path.isEmpty()&&CharacterPresets::digest(path)==CharacterPresets::bundledArchive(row).second);
            const auto result=Prisma::extractVerifiedAsset(path,work.path(),row);
            if(!QFileInfo::exists(result)){std::cerr<<row.id.toStdString()<<": "<<result.toStdString()<<'\n';return 1;}
            if(row.kind=="clip") { assert(json(result).value("keyframes").toArray().size()>0);++clips; }
            ++verified;
            // The extraction test does not need to retain 274 workspaces.
            assert(QFileInfo(result).dir().removeRecursively());
        }
        for(const auto& row:actual)assert(row.toObject().value("installed").toBool());
        assert(verified==274&&clips==33);
        std::cout<<"Verified installer archive extraction: "<<verified<<" entries, "<<clips<<" native animation clips\n";
    }
    // Optional verification against the unfiltered owner archives.
    const auto originals=qEnvironmentVariable("MF_ORIGINAL_ASSET_PACKS");
    if(!originals.isEmpty()){
        QTemporaryDir local;assert(local.isValid());
        const auto installed=CharacterPresets::installFolder(originals,local.path());
        assert(installed.errors.isEmpty());
        int verified=0;
        for(const auto& row:CharacterPresets::entries()){
            if(row.kind=="rig")continue;
            const auto source=CharacterPresets::availableArchive(row,local.path());
            if(source.isEmpty())continue;
            auto result=Prisma::extractVerifiedAsset(source,work.path(),row);
            if(!QFileInfo::exists(result)){std::cerr<<row.id.toStdString()<<": "<<result.toStdString()<<'\n';return 1;}
            verified++;
        }
        std::cout<<"Verified original archive members prepared: "<<verified<<'\n';
    }
    std::cout<<"PASS: 274 catalogue entries, prompt search, exact checked model/object/clip extraction, unique resources, recovered alias, attribution, hat texture repair and rejected invalid path/hash (fixture).\n";
}
