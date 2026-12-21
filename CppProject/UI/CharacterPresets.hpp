#pragma once
// Verified owner-authorized bundles are shipped with the app. The source
// archives remain accepted for repair; selected original asset bytes are unchanged.
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStringList>
#include <QRegularExpression>
#include <algorithm>

namespace MotionForge::CharacterPresets {
struct Preset {
    QString id, label, file, sha, entry, credit, description, controls;
    QString kind="rig",category="Character rigs";
    bool attachable=true;
    QString missing;
    QMap<QString,QString> aliases;
    QString alternateFile,alternateSha;
    bool legacyCp866=false;
};
inline Preset makePackPreset(const QString& pack,const QString& id,const QString& label,const QString& entry,
        const QString& kind,const QString& category,const QString& controls,bool attachable,
        const QString& missing,const QMap<QString,QString>& aliases){
    Preset result;
    result.id=id;result.label=label;result.entry=entry;result.kind=kind;result.category=category;
    result.controls=controls;result.attachable=attachable;result.missing=missing;result.aliases=aliases;
    if(pack=="pharaoh"){
        result.file=QString::fromUtf8(u8"\u0431\u043e\u0433 \u0444\u0430\u0440\u0430\u043e\u043d tt oleg_wolf2017.zip");
        result.sha="e3e657d853514e50b2f53b78e81ec4209ff4ed22d3320f5cd6bf636937ec9409";
        result.credit="oleg_wolf2017 (source archive name)";result.legacyCp866=true;
    }else if(pack=="school"){
        result.file=QString::fromUtf8(u8"\u0440\u0438\u0433 \u043f\u0430\u0440\u0442\u044b \u0438 \u0441\u0442\u0443\u043b\u0430.rar");
        result.sha="8918175415b9cc96d78f457f72c6e1c679b20e2511033d7e57488606cb84d12e";
        result.alternateFile="MotionForge_School_Furniture.zip";
        result.alternateSha="0299dbeadf7e724c2164d72a8bf69fc62d6ba670c635f74e6fff968045582969";
        result.credit="Original supplied school furniture archive; author not specified";
    }else if(pack=="holiday"){
        result.file=QString::fromUtf8(u8"\u043d\u043e\u0432\u043e\u0433\u043e\u0434\u043d\u044f\u044f \u0448\u0430\u043f\u043a\u0430.mimodel.zip");
        result.sha="4b682ea954d51044d039f2020776dcb28721185fe1467e3a4def107356a87186";
        result.credit="Original supplied New Year hat archive; author not specified";
    }else if(pack=="fc5"){
        result.file="FC5 MI pack 2.zip";
        result.sha="61f8317bf84428ca65aa149a1d94fd1a70306f8c5bb7e671afc6ee44003b0825";
        result.credit="BorderCollie_ / Thecolliestalks (FC5 MI pack v2)";
    }
    result.description=(pack=="fc5"?QString("FC5 MI pack v2"):label)+" · "+category+" · "+kind;
    return result;
}
inline const QList<Preset>& entries(){
    static const QList<Preset> values={
        {"face-feminine","Face Model · Feminine","Face Model.zip","bd035b084aa712d340b18e7efbd32fccb4a9f32726c397da6f817849eb19102d","Face Model/FaceModel V1.miobject","Original Face Model archive","Face controls, eyes, eyebrows, blush and mouth textures.","EyesCtrl, EyesPupil, HighLight, UpperEyelid, LowerEyelid, Mouths, Emotion. Preserve locked Base1/Base2 and the authored mouth item sheet."},
        {"lapis-feminine","LapisFR v2 · Feminine","LapisFR.v2.0.0.zip","c9c3b95caf1bac45943f61ec636d4a46d4371a9994145be4be63a7aa65ce88cd","LapisFR v2.0.0/FEMININE/!!! IMPORT !!!.miobject","Jossamations / realCUYT","Feminine facial rig with its original textures and controls.","Inspect model part names such as Right Eye, R T Lid, R B Lid, L B Lid, Alpha R; keep pivots, lashes and blush meshes."},
        {"lapis-masculine","LapisFR v2 · Masculine","LapisFR.v2.0.0.zip","c9c3b95caf1bac45943f61ec636d4a46d4371a9994145be4be63a7aa65ce88cd","LapisFR v2.0.0/MASCULINE/!!! IMPORT !!!.miobject","Jossamations / realCUYT","Masculine facial rig with its original textures and controls.","Inspect model part names such as Right Eye, R T Lid, R B Lid, L B Lid, Alpha R; confirm actual channels per joint and preserve internal helpers."},
        {"cat-ears","Cat Ears","Cat ears.zip","a4a2efdc134aba1ca097c874676051a43786e6bd1ce39bd87a1e3b18aeb42f69","Cat ears/Cat Ears.miobject","Original Cat Ears archive","Separate head accessory with its authored hierarchy and textures.","LeftEars, RightEars, NoColor1, NoColor2; keep hidden Body, align to the host head and animate the original ear pivots."},
#include "AssetPackEntries.inc"
    };
    return values;
}
inline const Preset* find(const QString& id){
    for(const auto& preset:entries())if(preset.id==id)return &preset;
    return nullptr;
}
inline QString rootPath(){
    const auto base=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return base.isEmpty()?QString():QDir(base).filePath("CharacterPresets");
}
inline QString digest(const QString& path){
    QFile file(path);
    if(!QFileInfo(path).isFile()||!file.open(QIODevice::ReadOnly)||file.size()<=0||file.size()>16*1024*1024)return {};
    QCryptographicHash hash(QCryptographicHash::Sha256);
    return hash.addData(&file)?QString::fromLatin1(hash.result().toHex()):QString();
}
// Immutable bundle manifest: source archive SHA -> audited redistribution ZIP.
inline QPair<QString,QString> bundledArchive(const Preset& preset){
    if(preset.sha=="bd035b084aa712d340b18e7efbd32fccb4a9f32726c397da6f817849eb19102d")return qMakePair(QString("MF_face.zip"),QString("64ed2929dd4a3bae2c5f90b1c97236052e2d674daf6c76c4bd170d76c1e60b40"));
    if(preset.sha=="c9c3b95caf1bac45943f61ec636d4a46d4371a9994145be4be63a7aa65ce88cd")return qMakePair(QString("MF_lapis.zip"),QString("e3555df2f8bf96b8593a5cd5fc21fd18fa1bdc9884a4607fa166a9589913496c"));
    if(preset.sha=="a4a2efdc134aba1ca097c874676051a43786e6bd1ce39bd87a1e3b18aeb42f69")return qMakePair(QString("MF_ears.zip"),QString("f311db04a9c16d0d5883292351037f1b344800c2720e6ce101b6da1588138d2b"));
    if(preset.sha=="e3e657d853514e50b2f53b78e81ec4209ff4ed22d3320f5cd6bf636937ec9409")return qMakePair(QString("MF_pharaoh.zip"),QString("7f0d29a036d865df215eeb17e85d964c80cf0704031d7d6025a7507871991d9c"));
    if(preset.sha=="4b682ea954d51044d039f2020776dcb28721185fe1467e3a4def107356a87186")return qMakePair(QString("MF_holiday.zip"),QString("0a3ee7a2215ada89a899c043782deaf6844460ac73404d20c6334138cce355f0"));
    if(preset.sha=="61f8317bf84428ca65aa149a1d94fd1a70306f8c5bb7e671afc6ee44003b0825")return qMakePair(QString("MF_fc5.zip"),QString("624f9a1ff245eb03e6eace80e9f087f9bab6687032f9ab4ef0d90a0de20d5559"));
    if(preset.sha=="8918175415b9cc96d78f457f72c6e1c679b20e2511033d7e57488606cb84d12e")return qMakePair(QString("MF_school.zip"),QString("da0f244a79fd71289e01fbc2cfa2b428e31877232ad3bd8b3e1a7d41e554e03d"));
    return {};
}
inline QString bundledRoot(){
    return QDir(QCoreApplication::applicationDirPath()).filePath("Data/CharacterPresets");
}
inline QString availableArchive(const Preset& preset,const QString& root=rootPath(),const QString& portable=bundledRoot()){
    const auto bundle=bundledArchive(preset);
    if(!bundle.first.isEmpty()&&!portable.isEmpty()){
        const auto candidate=QDir(portable).filePath(bundle.first);
        if(digest(candidate)==bundle.second)return candidate;
    }
    // Prefer the lossless, verified ZIP fallback for older systems without RAR support.
    for(const auto& pair:{qMakePair(preset.alternateFile,preset.alternateSha),qMakePair(preset.file,preset.sha)}){
        if(pair.first.isEmpty()||pair.second.isEmpty())continue;
        for(const auto& folder:{root,portable}){
            if(folder.isEmpty())continue;
            const auto candidate=QDir(folder).filePath(pair.first);
            if(digest(candidate)==pair.second)return candidate;
        }
    }
    return {};
}

struct InstallResult{QStringList installed,errors;};
inline InstallResult install(const QStringList& paths,const QString& root=rootPath()){
    InstallResult result;
    if(root.isEmpty()||!QDir().mkpath(root)){result.errors.append("Cannot create the local character library.");return result;}
    for(const auto& path:paths){
        const auto sha=digest(path);
        const Preset* matched=nullptr;
        for(const auto& preset:entries())if(preset.sha==sha||(!preset.alternateSha.isEmpty()&&preset.alternateSha==sha)){matched=&preset;break;}
        if(!matched){result.errors.append(QFileInfo(path).fileName()+": not one of the verified original archives.");continue;}
        const auto filename=sha==matched->alternateSha?matched->alternateFile:matched->file;
        const auto destination=QDir(root).filePath(filename);
        if(digest(destination)==sha){result.installed.append(filename);continue;}
        QFile source(path);QSaveFile output(destination);
        if(!source.open(QIODevice::ReadOnly)||!output.open(QIODevice::WriteOnly)){
            result.errors.append(filename+": cannot open source or destination.");continue;
        }
        const auto bytes=source.read(16*1024*1024+1);
        // Verify the bytes again after reading, before committing atomically.
        if(bytes.size()>16*1024*1024||QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex())!=sha||
            output.write(bytes)!=bytes.size()||!output.commit()){
            result.errors.append(filename+": copy or integrity verification failed.");continue;
        }
        result.installed.append(filename);
    }
    result.installed.removeDuplicates();
    return result;
}
// Only look in the folder explicitly selected by the user, without recursion
// or symlink traversal. Other ZIPs are not inspected or uploaded.
inline InstallResult installFolder(const QString& folder,const QString& root=rootPath()){
    if(folder.isEmpty()||!QDir(folder).exists())return {{},{"The selected folder does not exist."}};
    QDir dir(folder);
    QStringList candidates,expected;
    for(const auto& preset:entries()){
        if(!expected.contains(preset.file,Qt::CaseInsensitive))expected.append(preset.file);
        if(!preset.alternateFile.isEmpty()&&!expected.contains(preset.alternateFile,Qt::CaseInsensitive))expected.append(preset.alternateFile);
    }
    const auto files=dir.entryInfoList(expected,QDir::Files|QDir::NoSymLinks|QDir::NoDotAndDotDot,QDir::Name);
    for(const auto& file:files)if(expected.contains(file.fileName(),Qt::CaseInsensitive))candidates.append(file.absoluteFilePath());
    if(candidates.isEmpty())return {{},{"No verified asset archive filenames were found. Use Install archives to select renamed originals."}};
    if(candidates.size()>12)return {{},{"Too many matching filenames; select the exact archives using Install archives."}};
    auto result=install(candidates,root);
    return result;
}
inline QJsonArray catalog(const QString& root=rootPath(),const QString& portable=bundledRoot()){
    QJsonArray result;
    QMap<QString,bool> installed;
    for(const auto& preset:entries()){
        if(!installed.contains(preset.sha))installed.insert(preset.sha,!availableArchive(preset,root,portable).isEmpty());
        // Never include local paths, raw assets or texture data in AI context.
        result.append(QJsonObject{{"id",preset.id},{"name",preset.label},{"installed",installed.value(preset.sha)},
            {"description",preset.description},{"credit",preset.credit},{"controlHints",preset.controls},
            {"kind",preset.kind},{"category",preset.category},{"attachable",preset.attachable},{"missing",preset.missing}});
    }
    return result;
}
// Provide a bounded, prompt-relevant catalogue; never send hundreds of assets
// or local archive paths to a provider. The UI always has the complete list.
inline QJsonArray catalogForPrompt(const QString& prompt,const QString& root=rootPath()){
    const auto all=catalog(root);
    QString query=prompt.toCaseFolded();
    // Common Uzbek requests can find the same authored asset IDs.
    const QList<QPair<QString,QString>> words={{"archa","pine tree snowy"},{"qor","snow"},{"shapka","new year hat"},{"shlyapa","hat"},
        {"faraon","pharaoh"},{"parta","school desk"},{"stul","school chair"},{"uy","house"},{"daraxt","tree"},
        {"yur","walking"},{"yugur","running"},{"otir","sit"},{"o‘tir","sit"},{"yotoq","bed"},{"stol","table"},{"mashina","car"}};
    for(const auto& pair:words)if(query.contains(pair.first))query+=" "+pair.second;
    const auto tokens=query.split(QRegularExpression("[^\\p{L}\\p{N}]+"),Qt::SkipEmptyParts);
    struct Match{int score;QJsonObject row;};
    QList<Match> matches;QJsonArray result;
    for(const auto& value:all){
        const auto row=value.toObject();const auto id=row.value("id").toString();
        if(row.value("kind")=="rig"||id=="pharaoh-rig"||id=="new-year-hat"||id=="school-desk"||id=="school-chair"){
            result.append(row);continue;
        }
        const auto label=row.value("name").toString().toCaseFolded(),category=row.value("category").toString().toCaseFolded();
        int score=0;for(const auto& token:tokens){
            if(token.size()<3)continue;
            if(label.contains(token)||id.contains(token))score+=4;
            else if(category.contains(token))score+=1;
        }
        if(score>0)matches.append({score+(row.value("installed").toBool()?1:0),row});
    }
    std::stable_sort(matches.begin(),matches.end(),[](const Match& a,const Match& b){return a.score>b.score;});
    for(int i=0;i<qMin(32,matches.size());++i)result.append(matches[i].row);
    return result;
}
}
