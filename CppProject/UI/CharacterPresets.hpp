#pragma once
// The catalogue identifies the exact owner-supplied archives. The original
// assets are installed locally, not reconstructed or redistributed by this code.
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

namespace MotionForge::CharacterPresets {
struct Preset {
    QString id, label, file, sha, entry, credit, description, controls;
};
inline const QList<Preset>& entries(){
    static const QList<Preset> values={
        {"face-feminine","Face Model · Feminine","Face Model.zip","bd035b084aa712d340b18e7efbd32fccb4a9f32726c397da6f817849eb19102d","Face Model/FaceModel V1.miobject","Original Face Model archive","Face controls, eyes, eyebrows, blush and mouth textures.","EyesCtrl, EyesPupil, HighLight, UpperEyelid, LowerEyelid, Mouths, Emotion. Preserve locked Base1/Base2 and the authored mouth item sheet."},
        {"lapis-feminine","LapisFR v2 · Feminine","LapisFR.v2.0.0.zip","c9c3b95caf1bac45943f61ec636d4a46d4371a9994145be4be63a7aa65ce88cd","LapisFR v2.0.0/FEMININE/!!! IMPORT !!!.miobject","Jossamations / realCUYT","Feminine facial rig with its original textures and controls.","Inspect model part names such as Right Eye, R T Lid, R B Lid, L B Lid, Alpha R; keep pivots, lashes and blush meshes."},
        {"lapis-masculine","LapisFR v2 · Masculine","LapisFR.v2.0.0.zip","c9c3b95caf1bac45943f61ec636d4a46d4371a9994145be4be63a7aa65ce88cd","LapisFR v2.0.0/MASCULINE/!!! IMPORT !!!.miobject","Jossamations / realCUYT","Masculine facial rig with its original textures and controls.","Inspect model part names such as Right Eye, R T Lid, R B Lid, L B Lid, Alpha R; confirm actual channels per joint and preserve internal helpers."},
        {"cat-ears","Cat Ears","Cat ears.zip","a4a2efdc134aba1ca097c874676051a43786e6bd1ce39bd87a1e3b18aeb42f69","Cat ears/Cat Ears.miobject","Original Cat Ears archive","Separate head accessory with its authored hierarchy and textures.","LeftEars, RightEars, NoColor1, NoColor2; keep hidden Body, align to the host head and animate the original ear pivots."}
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
inline QString availableArchive(const Preset& preset,const QString& root=rootPath()){
    QStringList candidates;
    if(!root.isEmpty())candidates.append(QDir(root).filePath(preset.file));
    // Portable installations can put authorized originals in Data/CharacterPresets.
    candidates.append(QDir(QCoreApplication::applicationDirPath()).filePath("Data/CharacterPresets/"+preset.file));
    for(const auto& candidate:candidates)if(digest(candidate)==preset.sha)return candidate;
    return {};
}
struct InstallResult{QStringList installed,errors;};
inline InstallResult install(const QStringList& paths,const QString& root=rootPath()){
    InstallResult result;
    if(root.isEmpty()||!QDir().mkpath(root)){result.errors.append("Cannot create the local character library.");return result;}
    for(const auto& path:paths){
        const auto sha=digest(path);
        const Preset* matched=nullptr;
        for(const auto& preset:entries())if(preset.sha==sha){matched=&preset;break;}
        if(!matched){result.errors.append(QFileInfo(path).fileName()+": not one of the verified original archives.");continue;}
        const auto destination=QDir(root).filePath(matched->file);
        if(digest(destination)==matched->sha){result.installed.append(matched->file);continue;}
        QFile source(path);QSaveFile output(destination);
        if(!source.open(QIODevice::ReadOnly)||!output.open(QIODevice::WriteOnly)){
            result.errors.append(matched->file+": cannot open source or destination.");continue;
        }
        const auto bytes=source.read(16*1024*1024+1);
        // Verify the bytes again after reading, before committing atomically.
        if(bytes.size()>16*1024*1024||QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex())!=matched->sha||
            output.write(bytes)!=bytes.size()||!output.commit()){
            result.errors.append(matched->file+": copy or integrity verification failed.");continue;
        }
        result.installed.append(matched->file);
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
    for(const auto& preset:entries())if(!expected.contains(preset.file,Qt::CaseInsensitive))expected.append(preset.file);
    const auto files=dir.entryInfoList(expected,QDir::Files|QDir::NoSymLinks|QDir::NoDotAndDotDot,QDir::Name);
    for(const auto& file:files)if(expected.contains(file.fileName(),Qt::CaseInsensitive))candidates.append(file.absoluteFilePath());
    if(candidates.isEmpty())return {{},{"No original character ZIP filenames were found in this folder. Use Install ZIPs to select renamed archives."}};
    if(candidates.size()>12)return {{},{"Too many matching filenames; select the exact archives using Install ZIPs."}};
    auto result=install(candidates,root);
    return result;
}
inline QJsonArray catalog(const QString& root=rootPath()){
    QJsonArray result;
    QMap<QString,bool> installed;
    for(const auto& preset:entries()){
        if(!installed.contains(preset.sha))installed.insert(preset.sha,!availableArchive(preset,root).isEmpty());
        // Never include local paths, raw assets or texture data in AI context.
        result.append(QJsonObject{{"id",preset.id},{"name",preset.label},{"installed",installed.value(preset.sha)},
            {"description",preset.description},{"credit",preset.credit},{"controlHints",preset.controls}});
    }
    return result;
}
}
