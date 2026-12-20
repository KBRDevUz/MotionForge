#pragma once
// Asset-only import adapter. Never loads Java classes or Bedrock behavior scripts.
#include <QByteArray>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QPair>
#include <QRegularExpression>
#include <QSet>
#include <QTemporaryFile>
#include <memory>
#include <stdexcept>
#define ZIP_STATIC
#include <zip.h>

namespace MotionForge::MinecraftPack {
using Archive=std::unique_ptr<zip_t,decltype(&zip_discard)>;
inline void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
inline bool safePath(const QString& path) {
    if(path.isEmpty()||path.size()>512||path.contains('\\')||path.contains(':')||path.startsWith('/')||QDir::cleanPath(path)!=path)return false;
    for(const auto& part:path.split('/'))if(part.isEmpty()||part=="."||part=="..")return false;
    return true;
}
inline QJsonObject readJson(zip_t* archive,const char* name) {
    const auto index=zip_name_locate(archive,name,0);if(index<0)return {};
    zip_stat_t st;zip_stat_init(&st);
    require(zip_stat_index(archive,zip_uint64_t(index),0,&st)==0&&(st.valid&ZIP_STAT_SIZE)&&st.size<=2u*1024u*1024u,"Invalid resource pack metadata size");
    QByteArray bytes(int(st.size),Qt::Uninitialized);
    std::unique_ptr<zip_file_t,decltype(&zip_fclose)> file(zip_fopen_index(archive,zip_uint64_t(index),0),zip_fclose);
    require(bool(file),"Could not read resource pack metadata");
    zip_uint64_t offset=0;
    while(offset<st.size){const auto n=zip_fread(file.get(),bytes.data()+offset,st.size-offset);require(n>0,"Truncated resource pack metadata");offset+=zip_uint64_t(n);}
    QJsonParseError error;
    const auto doc=QJsonDocument::fromJson(bytes,&error);
    require(error.error==QJsonParseError::NoError&&doc.isObject(),"Invalid resource pack JSON");
    return doc.object();
}
inline bool bedrockResource(zip_t* archive){
    if(zip_name_locate(archive,"manifest.json",0)<0)return false;
    const auto manifest=readJson(archive,"manifest.json");
    for(const auto& module:manifest.value("modules").toArray())if(module.toObject().value("type").toString()=="resources")return true;
    return false;
}
struct Result {QString path;bool bedrock=false;int assets=0;};
inline Result normalize(const QString& source,const QString& outputDir){
    const auto suffix=QFileInfo(source).suffix().toLower();
    if(suffix!="jar"&&suffix!="mcpack"&&suffix!="zip")return {source,false,0};
    int error=0;Archive input(zip_open(source.toUtf8().constData(),ZIP_RDONLY,&error),zip_discard);
    require(bool(input),"Cannot open resource archive");
    // Ordinary Java ZIP resource packs stay unchanged. Only the new archive types are normalized.
    if(suffix=="zip"&&zip_name_locate(input.get(),"pack.mcmeta",0)>=0)return {source,false,0};
    const bool bedrock=(suffix!="jar"&&bedrockResource(input.get()));
    if(suffix=="zip"&&!bedrock)return {source,false,0};
    require(suffix!="mcpack"||bedrock,"This is not a Bedrock resource pack (behavior packs are not executed)");
    const auto count=zip_get_num_entries(input.get(),0);
    require(count>0&&count<=100000,"Resource archive entry limit exceeded");
    using Entry=QPair<zip_uint64_t,QString>;
    QList<Entry> entries;QSet<QString> names;quint64 total=0;
    const QRegularExpression javaPattern(QStringLiteral("^assets/[a-z0-9_.-]+/(?:models|blockstates|textures)/[a-z0-9_./-]+\\.(?:json|png|mcmeta)$"));
    const QRegularExpression bedrockPattern(QStringLiteral("^textures/(blocks|items)/([a-z0-9_./-]+)\\.png$"));
    for(zip_int64_t i=0;i<count;i++){
        const char* raw=zip_get_name(input.get(),zip_uint64_t(i),ZIP_FL_ENC_GUESS);if(!raw)continue;
        const auto entry=QString::fromUtf8(raw);if(!safePath(entry))continue;
        QString target;
        if(bedrock){
            const auto match=bedrockPattern.match(entry);if(!match.hasMatch())continue;
            target="assets/minecraft/textures/"+QString(match.captured(1)=="blocks"?"block/":"item/")+match.captured(2)+".png";
        }else{
            if(!javaPattern.match(entry).hasMatch())continue;
            target=entry;
        }
        require(safePath(target)&&!names.contains(target),"Conflicting resource paths");
        zip_stat_t st;zip_stat_init(&st);
        require(zip_stat_index(input.get(),zip_uint64_t(i),0,&st)==0&&(st.valid&ZIP_STAT_SIZE),"Missing resource entry metadata");
        require(st.size<=64ull*1024ull*1024ull&&total<=1024ull*1024ull*1024ull-st.size,"Resource archive decompressed size limit exceeded");
        total+=st.size;names.insert(target);entries.append({zip_uint64_t(i),target});
        require(entries.size()<=32768,"Too many importable resource assets");
    }
    require(!entries.isEmpty(),"No compatible texture or model data was found");
    require(QDir().mkpath(outputDir),"Cannot create pack directory");
    QFile original(source);require(original.open(QIODevice::ReadOnly),"Cannot hash resource archive");
    QCryptographicHash hash(QCryptographicHash::Sha256);require(hash.addData(&original),"Cannot hash resource archive");
    auto base=QFileInfo(source).completeBaseName().left(72);base.replace(QRegularExpression("[^a-zA-Z0-9_-]"),"_");
    const auto target=QDir(outputDir).filePath(base+"-assets-"+QString::fromLatin1(hash.result().toHex())+".zip");
    // A unique temporary file avoids partial packs being picked up by the editor.
    QTemporaryFile temp(QDir(outputDir).filePath(".mf-assets-XXXXXX"));require(temp.open(),"Cannot allocate pack workspace");
    const auto temporary=temp.fileName();temp.close();
    Archive output(zip_open(temporary.toUtf8().constData(),ZIP_CREATE|ZIP_TRUNCATE,&error),zip_discard);
    require(bool(output),"Cannot create normalized pack");
    for(const auto& e:entries){
        auto* data=zip_source_zip(output.get(),input.get(),e.first,0,0,-1);
        require(data!=nullptr,"Cannot read resource entry");
        if(zip_file_add(output.get(),e.second.toUtf8().constData(),data,ZIP_FL_ENC_UTF_8)<0){zip_source_free(data);throw std::runtime_error("Cannot write resource entry");}
    }
    require(zip_close(output.get())==0,"Failed to finalize resource archive");
    output.release();
    if(QFileInfo::exists(target)){
        // The same source may already have been imported; do not overwrite it.
        return {target,bedrock,entries.size()};
    }
    require(QFile::rename(temporary,target),"Cannot install normalized resource archive");
    return {target,bedrock,entries.size()};
}
}
