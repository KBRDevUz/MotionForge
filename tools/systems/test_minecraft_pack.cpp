#include "../../CppProject/Import/MinecraftPack.hpp"
#include <QTemporaryDir>
#include <iostream>

namespace MP=MotionForge::MinecraftPack;
static void makeZip(const QString& filename,const QList<QPair<QByteArray,QByteArray>>& data) {
    int error=0;
    MP::Archive archive(zip_open(filename.toUtf8().constData(),ZIP_CREATE|ZIP_TRUNCATE,&error),zip_discard);
    MP::require(bool(archive),"Cannot create archive fixture");
    for(const auto& item:data) {
        auto* source=zip_source_buffer(archive.get(),item.second.constData(),zip_uint64_t(item.second.size()),0);
        MP::require(source!=nullptr,"Cannot create fixture entry");
        if(zip_file_add(archive.get(),item.first.constData(),source,0)<0){zip_source_free(source);throw std::runtime_error("Fixture add failed");}
    }
    MP::require(zip_close(archive.get())==0,"Fixture finalization failed");archive.release();
}
static bool has(const QString& archiveName,const char* name) {
    int error=0;MP::Archive archive(zip_open(archiveName.toUtf8().constData(),ZIP_RDONLY,&error),zip_discard);
    MP::require(bool(archive),"Cannot reopen normalized fixture");
    return zip_name_locate(archive.get(),name,0)>=0;
}
int main(){
    try {
        QTemporaryDir dir;MP::require(dir.isValid(),"Temporary directory creation failed");
        const auto destination=dir.filePath("packs");
        const QByteArray png=QByteArray::fromBase64("iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAQAAAC1HAwCAAAAC0lEQVR42mP8/x8AAwMCAO+X2xkAAAAASUVORK5CYII=");
        const auto jar=dir.filePath("example.jar");
        makeZip(jar,{{"assets/custom/models/block/crystal.json",R"({"parent":"minecraft:block/cube_all"})"},
                     {"assets/custom/blockstates/crystal.json",R"({"variants":{"":{"model":"custom:block/crystal"}}})"},
                     {"assets/custom/textures/block/crystal.png",png},
                     {"assets/custom/textures/block/crystal.png.mcmeta",R"({"animation":{"frametime":2}})"},
                     {"example/Mod.class","not executed"},{"assets/custom/models/../escape.json","rejected"}});
        const auto j=MP::normalize(jar,destination);
        MP::require(j.assets==4&&!j.bedrock&&j.path!=jar,"Java archive asset count");
        MP::require(has(j.path,"assets/custom/models/block/crystal.json")&&has(j.path,"assets/custom/blockstates/crystal.json"),"Java model/blockstate preservation");
        MP::require(has(j.path,"assets/custom/textures/block/crystal.png")&&has(j.path,"assets/custom/textures/block/crystal.png.mcmeta"),"Java texture animation preservation");
        MP::require(!has(j.path,"example/Mod.class")&&!has(j.path,"assets/custom/models/../escape.json"),"Executable/traversal exclusion");
        MP::require(MP::normalize(jar,destination).path==j.path,"Repeated import identity");
        const auto bed=dir.filePath("example.mcpack");
        makeZip(bed,{{"manifest.json",R"({"modules":[{"type":"resources"}]})"},{"textures/blocks/stone.png",png},{"textures/items/apple.png",png},
                     {"models/entity/test.geo.json","{}"},{"animations/test.animation.json","{}"},{"scripts/main.js","unsafe"}});
        const auto b=MP::normalize(bed,destination);
        MP::require(b.bedrock&&b.assets==2,"Bedrock compatible texture count");
        MP::require(has(b.path,"assets/minecraft/textures/block/stone.png")&&has(b.path,"assets/minecraft/textures/item/apple.png"),"Bedrock texture mapping");
        MP::require(!has(b.path,"models/entity/test.geo.json")&&!has(b.path,"scripts/main.js"),"Unsupported assets not passed off as converted");
        const auto behavior=dir.filePath("behavior.mcpack");
        makeZip(behavior,{{"manifest.json",R"({"modules":[{"type":"data"}]})"},{"textures/blocks/stone.png",png}});
        bool rejected=false;try{MP::normalize(behavior,destination);}catch(const std::runtime_error&){rejected=true;}
        MP::require(rejected,"Behavior-only archive rejected");
        const auto normal=dir.filePath("java.zip");
        makeZip(normal,{{"pack.mcmeta","{}"},{"manifest.json","not JSON"},{"assets/minecraft/textures/block/stone.png",png}});
        MP::require(MP::normalize(normal,destination).path==normal,"Existing Java pack passed through");
        std::cout<<"Resource archive import: safe Java data, Bedrock compatible textures, behavior rejection, repeat imports and legacy ZIP compatibility passed\n";
        return 0;
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
