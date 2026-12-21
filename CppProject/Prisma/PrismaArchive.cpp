#include "PrismaArchive.hpp"
#include "PrismaDocument.hpp"
#include "PrismaModel.hpp"
#include "../Import/VexelCompatibility.hpp"
#include "../UI/CharacterPresets.hpp"
#include <QProcess>
#include <QElapsedTimer>
#include <QTextCodec>
#include <QStandardPaths>
#include <QSaveFile>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSet>
#include <QStringList>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <memory>
#include <algorithm>
#include <cmath>

#define ZIP_STATIC
#include <zip.h>

namespace MotionForge::Prisma
{
    namespace
    {
        constexpr quint64 MaxDocument = 128ull*1024*1024;
        constexpr quint64 MaxArchive = 16ull*1024*1024*1024;
        constexpr quint64 MaxEntries = 20000;
        struct ArchiveCloser { void operator()(zip_t* z) const { if (z) zip_discard(z); } };
        struct EntryCloser { void operator()(zip_file_t* f) const { if (f) zip_fclose(f); } };
        using ArchivePtr = std::unique_ptr<zip_t, ArchiveCloser>;
        using EntryPtr = std::unique_ptr<zip_file_t, EntryCloser>;
        struct Entry { zip_uint64_t index; QString name; quint64 size; bool directory=false; };
        struct Scan
        {
            int projects=0, objects=0, clips=0, videos=0, audio=0, images=0, fonts=0;
            quint64 nodes=0, meshes=0, materials=0;
            bool modern=false, legacy=false;
            QJsonArray documents;
            QJsonArray assets;
        };
        void require(bool condition, const char* message)
        {
            if (!condition) throw std::runtime_error(message);
        }
        QString ext(const QString& name) { return QFileInfo(name).suffix().toLower(); }
        bool documentType(const QString& suffix) { return suffix=="proj" || suffix=="pobject" || suffix=="pclip"; }
        Kind kind(const QString& suffix)
        {
            return suffix=="proj" ? Kind::Project : suffix=="pobject" ? Kind::Object : Kind::Clip;
        }
        QString mediaType(const QString& suffix)
        {
            if (QStringList{"mp4","mov","webm","m4v","avi","mkv","3gp","mpeg","mpg","wmv","ogv","ts"}.contains(suffix)) return "video";
            if (QStringList{"mp3","wav","ogg","aac","flac","m4a","wma","opus"}.contains(suffix)) return "audio";
            if (QStringList{"png","jpg","jpeg","webp","bmp","tga","gif","hdr","exr"}.contains(suffix)) return "image";
            if (QStringList{"ttf","otf"}.contains(suffix)) return "font";
            return "other";
        }
        void addDocument(Scan& s, const QString& name, const QByteArray& data)
        {
            require(static_cast<quint64>(data.size())<=MaxDocument,"Document too large");
            Bytes bytes(data.begin(), data.end());
            const auto suffix=ext(name);
            const auto doc=readDocument(bytes,kind(suffix));
            if (suffix=="proj") ++s.projects;
            else if (suffix=="pobject") ++s.objects;
            else ++s.clips;
            s.modern |= doc.modern; s.legacy |= !doc.modern;
            s.nodes+=doc.objects.size(); s.meshes+=doc.meshes; s.materials+=doc.materials;
            QJsonArray nodes;
            for (const auto& node: doc.objects)
            {
                QJsonArray components;
                for (const auto& c: node.components) components.append(QString::fromStdString(c));
                nodes.append(QJsonObject{
                    {"id",QString::fromStdString(node.id)},{"name",QString::fromStdString(node.name)},
                    {"parent",QString::fromStdString(node.parent)},{"positionRaw",QString::fromStdString(node.position)},
                    {"rotationRaw",QString::fromStdString(node.rotation)},{"scaleRaw",QString::fromStdString(node.scale)},
                    {"components",components},{"offset",static_cast<double>(node.offset)},{"size",static_cast<double>(node.size)}
                });
            }
            s.documents.append(QJsonObject{{"path",name},{"modern",doc.modern},{"nodes",nodes},
                {"meshes",static_cast<double>(doc.meshes)},{"materials",static_cast<double>(doc.materials)},
                {"clipGroups",static_cast<double>(doc.clipGroups)},{"trailingRecords",static_cast<double>(doc.trailingRecords)}});
        }
        QString safeName(QString name)
        {
            require(!name.isEmpty() && name.size()<2048 && !name.startsWith('/') && !name.contains('\\') && !name.contains(':'),"Unsafe archive entry name");
            if (name.endsWith('/')) name.chop(1);
            const auto parts=name.split('/');
            for (const auto& part: parts)
            {
                require(!part.isEmpty() && part!="." && part!=".." && part.size()<256 && !part.endsWith('.') && !part.endsWith(' '),"Unsafe archive path component");
                for (const auto c:part) require(c.unicode()>=32 && c.unicode()!=127 && !QString("<>\"|?*").contains(c),"Unsafe filename character");
                auto stem=part.section('.',0,0).trimmed().toUpper();
                stem.replace(QChar(0x00b9),'1').replace(QChar(0x00b2),'2').replace(QChar(0x00b3),'3');
                require(!QStringList{"CON","PRN","AUX","NUL","CONIN$","CONOUT$","COM1","COM2","COM3","COM4","COM5","COM6","COM7","COM8","COM9","LPT1","LPT2","LPT3","LPT4","LPT5","LPT6","LPT7","LPT8","LPT9"}.contains(stem),"Reserved filename");
            }
            return name;
        }
        ArchivePtr openArchive(const QString& filename, QTemporaryFile& normalized)
        {
            QFile source(filename);
            require(source.open(QIODevice::ReadOnly),"Cannot read source");
            require(source.size()>=4 && static_cast<quint64>(source.size())<=MaxArchive,"Archive size limit");
            auto header=source.read(4);
            QString path=filename;
            if (header==QByteArray("\x60\x4b\x03\x04",4))
            {
                require(normalized.open(),"Cannot create temporary ZIP");
                header[0]='P';
                require(normalized.write(header)==4,"Cannot write temporary ZIP");
                while (!source.atEnd())
                {
                    auto chunk=source.read(1024*1024);
                    require(!chunk.isEmpty() && normalized.write(chunk)==chunk.size(),"ZIP normalization failed");
                }
                require(normalized.flush(),"Cannot flush temporary ZIP");
                path=normalized.fileName();
                normalized.close();
            }
            else require(header==QByteArray("PK\x03\x04",4) || header==QByteArray("PK\x05\x06",4),"Not a supported ZIP archive");
            int error=0;
            ArchivePtr result(zip_open(path.toUtf8().constData(),ZIP_RDONLY,&error));
            require(bool(result),"Invalid or encrypted ZIP");
            return result;
        }
        bool hasNativeDocument(zip_t* z)
        {
            const auto count=zip_get_num_entries(z,0);
            require(count>=0 && static_cast<quint64>(count)<=MaxEntries,"Archive entry count limit");
            for (zip_int64_t i=0;i<count;++i)
            {
                const char* name=zip_get_name(z,i,ZIP_FL_ENC_GUESS);
                if (name && documentType(ext(QString::fromUtf8(name)))) return true;
            }
            return false;
        }
        std::vector<Entry> inventory(zip_t* z,bool legacyCp866=false)
        {
            const auto count=zip_get_num_entries(z,0);
            require(count>=0 && static_cast<quint64>(count)<=MaxEntries,"Archive entry count limit");
            QSet<QString> explicitNames;
            QHash<QString,QString> pathSpelling;
            QHash<QString,bool> pathDirectory;
            std::vector<Entry> entries;
            quint64 total=0;
            for (zip_int64_t i=0;i<count;++i)
            {
                zip_stat_t stat; zip_stat_init(&stat);
                require(zip_stat_index(z,i,0,&stat)==0 && (stat.valid&ZIP_STAT_NAME) && (stat.valid&ZIP_STAT_SIZE),"Invalid ZIP metadata");
                const QByteArray encodedName(stat.name);
                QString raw;
                if(legacyCp866){
                    const auto* original=zip_get_name(z,i,ZIP_FL_ENC_RAW);
                    auto* codec=QTextCodec::codecForName("IBM 866");
                    require(original&&codec,"Cyrillic archive filename decoder unavailable");
                    raw=codec->toUnicode(original);
                    require(codec->fromUnicode(raw)==QByteArray(original),"Invalid legacy archive filename");
                }else{
                    raw=QString::fromUtf8(encodedName);
                    require(raw.toUtf8()==encodedName,"Invalid UTF-8 archive path");
                }
                QString name=safeName(raw);
                const bool directory=raw.endsWith('/');
                zip_uint8_t operatingSystem=0;
                zip_uint32_t attributes=0;
                require(zip_file_get_external_attributes(z,i,0,&operatingSystem,&attributes)==0,"Cannot inspect archive entry attributes");
                if(operatingSystem==ZIP_OPSYS_UNIX || operatingSystem==ZIP_OPSYS_OS_X)
                {
                    const auto fileType=(attributes>>16)&0170000u;
                    require(fileType==0 || fileType==0100000u || fileType==0040000u,"Symbolic links and special archive entries are unsupported");
                    require(fileType!=0040000u || directory,"Archive directory attribute mismatch");
                    require(fileType!=0100000u || !directory,"Archive file attribute mismatch");
                }
                if(operatingSystem==ZIP_OPSYS_DOS || operatingSystem==ZIP_OPSYS_WINDOWS_NTFS)
                {
                    require((attributes&0x400u)==0,"Archive reparse points are unsupported");
                    require((attributes&0x10u)==0 || directory,"Archive directory attribute mismatch");
                }
                require(!(stat.valid&ZIP_STAT_ENCRYPTION_METHOD) || stat.encryption_method==ZIP_EM_NONE,"Encrypted archive entries are unsupported");
                require(!directory || stat.size==0,"Directory entry contains data");
                const auto folded=name.normalized(QString::NormalizationForm_C).toCaseFolded();
                require(!explicitNames.contains(folded),"Duplicate or case-colliding archive paths");
                explicitNames.insert(folded);
                const auto components=name.split('/');
                QString prefix;
                for(int part=0;part<components.size();++part)
                {
                    if(!prefix.isEmpty()) prefix+='/';
                    prefix+=components[part];
                    const auto canonical=prefix.normalized(QString::NormalizationForm_C).toCaseFolded();
                    const bool isDirectory=part+1<components.size() || directory;
                    if(pathSpelling.contains(canonical))
                    {
                        require(pathSpelling.value(canonical)==prefix,"Case or Unicode normalization collision in archive paths");
                        require(pathDirectory.value(canonical)==isDirectory,"Archive file/directory path collision");
                    }
                    else
                    {
                        pathSpelling.insert(canonical,prefix);
                        pathDirectory.insert(canonical,isDirectory);
                    }
                }
                require(stat.size<=MaxArchive-total,"Archive expansion limit");
                total+=stat.size;
                if (documentType(ext(name))) require(stat.size<=MaxDocument,"Document expansion limit");
                entries.push_back({static_cast<zip_uint64_t>(i),name,stat.size,directory});
            }
            return entries;
        }
        QByteArray transfer(zip_t* z,const Entry& entry,QFile* out)
        {
            EntryPtr file(zip_fopen_index(z,entry.index,0));
            require(bool(file),"Cannot open ZIP entry");
            QByteArray result;
            if (!out) result.reserve(static_cast<int>(entry.size));
            quint64 total=0;
            char buffer[65536];
            while (true)
            {
                auto n=zip_fread(file.get(),buffer,sizeof(buffer));
                require(n>=0,"ZIP read/CRC error");
                if (!n) break;
                require(static_cast<quint64>(n)<=entry.size-total,"ZIP size mismatch");
                total+=n;
                if (out) require(out->write(buffer,n)==n,"Cannot write extracted entry");
                else result.append(buffer,static_cast<int>(n));
            }
            require(total==entry.size,"Truncated ZIP entry");
            require(zip_fclose(file.release())==0,"ZIP close/CRC error");
            return result;
        }
        Scan scanArchive(zip_t* z,const std::vector<Entry>& entries)
        {
            Scan scan;
            for (const auto& e: entries)
            {
                if(e.directory) continue;
                auto suffix=ext(e.name);
                if (documentType(suffix)) addDocument(scan,e.name,transfer(z,e,nullptr));
                else
                {
                    auto type=mediaType(suffix);
                    scan.videos+=type=="video"; scan.audio+=type=="audio";
                    scan.images+=type=="image"; scan.fonts+=type=="font";
                    scan.assets.append(QJsonObject{{"path",e.name},{"type",type},{"bytes",static_cast<double>(e.size)}});
                }
            }
            require(scan.projects+scan.objects+scan.clips>0,"Archive has no supported Prisma3D document");
            return scan;
        }
        QString report(const Scan& s)
        {
            return QString("Prisma3D native format analysis\nVersion: %1\nProject files: %2\nObject files: %3\nAnimation clip files: %4\nObject records (including shared objects): %5\nMesh records: %6\nMaterial records: %7\nImages: %8 | Audio: %9 | Fonts: %10 | Videos: %11\n\nScene conversion supports polygon geometry, hierarchy and bone data, sampled animation, cameras/lights, basic and animated materials, and linked audio where the source data is understood. Unsupported features and uncertain clip modifiers are recorded in the conversion report. Video files are preserved; video-texture playback is not converted. Standalone clips need their matching scene for complete reconstruction.")
                .arg(s.modern && s.legacy ? "mixed" : s.modern ? "modern" : "legacy")
                .arg(s.projects).arg(s.objects).arg(s.clips).arg(s.nodes).arg(s.meshes).arg(s.materials)
                .arg(s.images).arg(s.audio).arg(s.fonts).arg(s.videos);
        }
        void validateTargetFps(double fps)
        {
            require(std::isfinite(fps) && fps>=0 && fps<=1000,"Invalid target frame rate");
        }
        void manifest(const QString& output,const Scan& scan,const QString& source,const QString& converted)
        {
            if(!converted.isEmpty())
            {
                const auto root=QDir(output).canonicalPath();
                const QFileInfo result(converted);
                require(result.isFile() && result.canonicalFilePath().startsWith(root+"/"),"Converted scene is outside its output directory");
            }
            QFile file(QDir(output).filePath("motionforge-prisma-manifest.json"));
            require(file.open(QIODevice::WriteOnly|QIODevice::NewOnly),"Cannot create manifest");
            const auto data=QJsonDocument(QJsonObject{{"schema",2},{"sceneImported",false},
                {"conversionPrepared",!converted.isEmpty()},{"conversionMode",converted.isEmpty()?"extraction_only":"scene"},
                {"preparedFile",converted.isEmpty()?QString():QDir(output).relativeFilePath(converted)},
                {"sourceFile",QFileInfo(source).fileName()},{"documents",scan.documents},{"assets",scan.assets},
                {"contentRoot","content"}}).toJson(QJsonDocument::Indented);
            require(file.write(data)==data.size() && file.flush(),"Cannot write manifest");
        }
    }
    QString inspectFile(const QString& filename)
    {
        const auto suffix=ext(filename);
        try
        {
            if (documentType(suffix))
            {
                QFile file(filename);
                require(file.open(QIODevice::ReadOnly) && file.size()<=static_cast<qint64>(MaxDocument),"Cannot read native document");
                Scan s; addDocument(s,QFileInfo(filename).fileName(),file.readAll());
                return report(s)+"\nReferenced dependencies are resolved from the document's directory when available.";
            }
            QTemporaryFile normalized;
            auto z=openArchive(filename,normalized);
            if (suffix=="zip" && !hasNativeDocument(z.get())) return {};
            return report(scanArchive(z.get(),inventory(z.get())));
        }
        catch (const std::exception& e)
        {
            return QString("Prisma3D import blocked: ")+QString::fromUtf8(e.what())+"\nThe original file and current scene are unchanged.";
        }
    }
    QString extractMineArchive(const QString& filename,const QString& parent,const MineArchivePicker& picker)
    {
        try
        {
            QTemporaryFile normalized;
            auto z=openArchive(filename,normalized);
            const auto entries=inventory(z.get());
            std::vector<Entry> projects,objects;
            for(const auto& entry:entries) {
                if(entry.directory)continue;
                const auto suffix=ext(entry.name);
                if(suffix=="miproject"||suffix=="mproj"||suffix=="mani")projects.push_back(entry);
                else if(suffix=="miobject")objects.push_back(entry);
            }
            if(projects.empty()&&objects.empty())return {};
            const auto& candidates=projects.empty()?objects:projects;
            auto chosen=candidates.front();
            if(candidates.size()!=1){
                require(bool(picker),"Multiple project files in archive; extract and select the intended project");
                QStringList names;
                for(const auto& candidate:candidates) names.append(candidate.name);
                names.sort(Qt::CaseInsensitive);
                const auto selected=picker(names);
                if(selected.isEmpty())return "Template archive import cancelled.";
                const auto match=std::find_if(candidates.begin(),candidates.end(),[&](const Entry& e){return e.name==selected;});
                require(match!=candidates.end(),"Selected template is not in the archive");
                chosen=*match;
            }
            // Keep the selected project's complete directory tree, with its paths
            // intact, in an existing managed import workspace (never Downloads).
            const auto slash=chosen.name.lastIndexOf('/');
            const QString prefix=slash<0?QString():chosen.name.left(slash+1);
            require(!parent.isEmpty()&&QDir().mkpath(parent),"Cannot create template workspace");
            const auto root=QDir(parent).canonicalPath();
            require(!root.isEmpty(),"Invalid template workspace root");
            QTemporaryDir output(QDir(root).filePath("prism-XXXXXX"));
            require(output.isValid(),"Cannot create template workspace");
            for(const auto& entry:entries) {
                if(!entry.name.startsWith(prefix))continue;
                const auto relative=entry.name.mid(prefix.size());
                if(relative.isEmpty())continue;
                require(relative.compare(".motionforge-import-session",Qt::CaseInsensitive)!=0 &&
                    !relative.startsWith(".motionforge-import-session/",Qt::CaseInsensitive),"Reserved template workspace file");
                const auto target=QDir(output.path()).filePath(relative);
                if(entry.directory){require(QDir().mkpath(target),"Cannot create template directory");continue;}
                require(QDir().mkpath(QFileInfo(target).absolutePath()),"Cannot create template directory");
                QFile out(target);
                require(out.open(QIODevice::WriteOnly|QIODevice::NewOnly),"Cannot create template file");
                transfer(z.get(),entry,&out);
                require(out.flush(),"Cannot flush template file");
            }
            // Parent-level credits/license files often describe every variant.
            // Preserve them without replacing a variant's own attribution.
            for(const auto& entry:entries){
                if(entry.directory||entry.name.startsWith(prefix)||entry.size>1024*1024)continue;
                const auto leaf=QFileInfo(entry.name).fileName();
                const auto parentPrefix=entry.name.left(entry.name.size()-leaf.size());
                if(!prefix.startsWith(parentPrefix))continue;
                const auto base=leaf.toLower();
                if(!base.startsWith("credits")&&!base.startsWith("license")&&!base.startsWith("licence")&&!base.startsWith("readme"))continue;
                const auto target=QDir(output.path()).filePath(leaf);
                if(QFileInfo::exists(target))continue;
                QFile out(target);
                require(out.open(QIODevice::WriteOnly|QIODevice::NewOnly),"Cannot preserve template attribution");
                transfer(z.get(),entry,&out);
                require(out.flush(),"Cannot flush template attribution");
            }
            const auto project=QDir(output.path()).filePath(chosen.name.mid(prefix.size()));
            if(ext(project)=="miproject"||ext(project)=="miobject"){
                QFile f(project);require(f.open(QIODevice::ReadOnly)&&f.size()<=64*1024*1024,"Cannot read project JSON");
                QJsonParseError error;const auto doc=QJsonDocument::fromJson(f.readAll(),&error);
                require(error.error==QJsonParseError::NoError&&doc.isObject(),"Invalid project JSON");
                const auto obj=doc.object();
                if(obj.value("format").toDouble()==46){
                    const auto issue=MotionForge::Import::validateVexel(obj);
                    if(!issue.isEmpty())throw std::runtime_error(issue.toUtf8().constData());
                }
            }
            QSaveFile marker(QDir(output.path()).filePath(".motionforge-import-session"));
            const QByteArray signature("MotionForge Prisma workspace v1\n");
            require(marker.open(QIODevice::WriteOnly)&&marker.write(signature)==signature.size()&&marker.commit(),"Cannot mark template workspace");
            output.setAutoRemove(false);
            return project;
        }
        catch(const std::exception& e) {
            return QString("Template archive import blocked: ")+QString::fromUtf8(e.what())+"\nThe current scene and original archive are unchanged.";
        }
    }
    namespace
    {
        // The exact verified RAR is enumerated locally, not in source code.
        // No user archive member names are published or sent to a provider.
        // The OS decoder only writes to bounded stdout, never to disk.
        QByteArray runRarTar(const QStringList& args,int limit){
#ifdef Q_OS_WIN
            const auto program=QDir(qEnvironmentVariable("SystemRoot")).filePath("System32/tar.exe");
#else
            const auto program=QStandardPaths::findExecutable("bsdtar");
#endif
            require(!program.isEmpty()&&QFileInfo(program).isFile(),
                "RAR decoder unavailable. Install the verified MotionForge_School_Furniture.zip fallback.");
            QProcess process;
            process.start(program,args,QIODevice::ReadOnly);
            require(process.waitForStarted(3000),"Cannot start RAR decoder. Use the verified ZIP fallback.");
            QElapsedTimer timer;timer.start();QByteArray data;
            while(process.state()!=QProcess::NotRunning&&timer.elapsed()<8000){
                process.waitForReadyRead(100);
                data+=process.readAllStandardOutput();
                if(data.size()>limit){process.kill();process.waitForFinished(1000);throw std::runtime_error("RAR member exceeded its extraction limit");}
                process.readAllStandardError();
            }
            if(process.state()!=QProcess::NotRunning){process.kill();process.waitForFinished(1000);throw std::runtime_error("RAR decode timed out. Use the verified ZIP fallback.");}
            data+=process.readAllStandardOutput();
            require(process.exitStatus()==QProcess::NormalExit&&process.exitCode()==0&&data.size()<=limit,
                "RAR decoding failed. Use the verified ZIP fallback.");
            return data;
        }
        QStringList schoolRarNames(const QString& archive){
            const auto raw=runRarTar({"-tf",archive},65536);
            const auto names=QString::fromUtf8(raw);
            require(names.toUtf8()==raw,"RAR filename encoding unsupported. Use the verified ZIP fallback.");
            QStringList result;QSet<QString> seen;
            for(auto name:names.split('\n',Qt::SkipEmptyParts)){
                if(name.endsWith('\r'))name.chop(1);
                const bool directory=name.endsWith('/');
                const auto safe=safeName(name);
                const auto folded=safe.normalized(QString::NormalizationForm_C).toCaseFolded();
                require(!seen.contains(folded),"Duplicate RAR path");seen.insert(folded);
                if(!directory)result.append(safe);
                require(seen.size()<=128,"School archive entry count limit");
            }
            return result;
        }
        void writeNew(const QString& folder,const QString& relative,const QByteArray& bytes){
            const auto target=QDir(folder).filePath(safeName(relative));
            require(QDir().mkpath(QFileInfo(target).absolutePath()),"Cannot create asset subdirectory");
            QFile file(target);
            require(file.open(QIODevice::WriteOnly|QIODevice::NewOnly)&&file.write(bytes)==bytes.size()&&file.flush(),"Cannot write verified asset");
        }
        QJsonValue repairHatTexture(const QJsonValue& value,const QString& texture){
            if(value.isObject()){
                auto object=value.toObject();
                for(auto it=object.begin();it!=object.end();++it){
                    if(it.key()=="texture"&&it.value().toString()=="H0?:0 B5:ABC@0.png")it.value()=texture;
                    else it.value()=repairHatTexture(it.value(),texture);
                }
                return object;
            }
            if(value.isArray()){
                QJsonArray result;for(const auto& member:value.toArray())result.append(repairHatTexture(member,texture));return result;
            }
            return value;
        }
        void validatePreparedAsset(const QString& project,const CharacterPresets::Preset& preset){
            QFile input(project);require(input.open(QIODevice::ReadOnly)&&input.size()>0&&input.size()<=MaxDocument,"Unable to read verified asset JSON");
            QJsonParseError error;const auto document=QJsonDocument::fromJson(input.readAll(),&error);input.close();
            require(error.error==QJsonParseError::NoError&&document.isObject(),"Asset JSON is invalid");
            auto object=document.object();
            if(preset.kind=="model")require(object.value("parts").isArray()&&!object.value("parts").toArray().isEmpty(),"Model has no parts");
            else if(preset.kind=="clip")require(object.value("format").isDouble()&&object.value("tempo").toDouble()>0&&object.value("length").toDouble()>=0&&
                object.value("keyframes").isArray()&&!object.value("keyframes").toArray().isEmpty(),"Invalid native animation clip");
            else require(object.value("format").isDouble()&&object.value("timelines").isArray(),"Invalid native object");
            if(preset.id=="new-year-hat"){
                const auto texture=QString::fromUtf8(u8"\u0448\u0430\u043f\u043a\u0430 \u0442\u0435\u043a\u0441\u0442\u0443\u0440\u0430.png");
                require(QFileInfo(QFileInfo(project).dir().filePath(texture)).isFile(),"Original hat texture is missing");
                // The root has a missing 16px placeholder and every authored
                // shape explicitly references the same corrupt 64px name.
                // Repair only the prepared JSON; retain original ZIP bytes.
                object=repairHatTexture(object,texture).toObject();
                object.insert("texture",texture);object.insert("texture_size",QJsonArray{64,64});
                const auto fixed=QJsonDocument(object).toJson(QJsonDocument::Indented);
                QSaveFile output(project);require(output.open(QIODevice::WriteOnly)&&output.write(fixed)==fixed.size()&&output.commit(),"Cannot repair hat texture reference");
            }
        }
    }
    QString extractVerifiedAsset(const QString& filename,const QString& parent,const CharacterPresets::Preset& preset)
    {
        try{
            QFile source(filename);
            require(source.open(QIODevice::ReadOnly)&&source.size()>0&&source.size()<=16*1024*1024,"Invalid verified archive size");
            const auto bytes=source.read(16*1024*1024+1);
            const auto sha=QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex());
            const auto bundle=CharacterPresets::bundledArchive(preset);
            require(sha==preset.sha||(!preset.alternateSha.isEmpty()&&sha==preset.alternateSha)||
                (!bundle.second.isEmpty()&&sha==bundle.second),"Original or bundled archive integrity check failed");
            // Read once and use a private snapshot so the verified bytes are
            // the same bytes passed to the decoder.
            QTemporaryFile snapshot;
            require(snapshot.open()&&snapshot.write(bytes)==bytes.size()&&snapshot.flush(),"Cannot snapshot verified archive");
            const auto snapshotPath=snapshot.fileName();snapshot.close();
            require(!parent.isEmpty()&&QDir().mkpath(parent),"Cannot create asset workspace");
            const auto root=QDir(parent).canonicalPath();require(!root.isEmpty(),"Invalid asset workspace");
            QTemporaryDir output(QDir(root).filePath("prism-XXXXXX"));require(output.isValid(),"Cannot create asset import directory");
            const auto entry=safeName(preset.entry);
            const auto slash=entry.lastIndexOf('/');
            const auto prefix=slash<0?QString():entry.left(slash+1);
            const auto leaf=entry.mid(prefix.size());
            if(bytes.startsWith("Rar!")){
                require(preset.id=="school-desk"||preset.id=="school-chair","Unsupported verified RAR pack");
                bool found=false;int total=0;
                const QStringList supported={"mimodel","png","jpg","jpeg","txt"};
                // The whole source archive SHA was checked before enumeration.
                // Reject unsafe paths and non-asset suffixes; the decoder's
                // successful status includes native compressed-data checks.
                for(const auto& name:schoolRarNames(snapshotPath)){
                    if(!name.startsWith(prefix)||!supported.contains(ext(name)))continue;
                    const auto data=runRarTar({"-xOf",snapshotPath,"--",name},16*1024*1024-total);
                    require(!data.isEmpty(),"Empty RAR asset");total+=data.size();
                    writeNew(output.path(),name.mid(prefix.size()),data);
                    found|=name==entry;
                }
                require(found,"Selected RAR model is missing");
            }else{
                QTemporaryFile normalized;
                auto z=openArchive(snapshotPath,normalized);
                const auto entries=inventory(z.get(),preset.legacyCp866&&sha==preset.sha);
                bool found=false;
                quint64 total=0;
                const QStringList dependencies={"mimodel","miobject","miframes","png","jpg","jpeg","tga","bmp","webp","txt","wav","ogg","mp3"};
                for(const auto& item:entries){
                    if(item.directory)continue;
                    if(item.name==entry)found=true;
                    const bool sibling=item.name.startsWith(prefix)&&dependencies.contains(ext(item.name));
                    const auto name=QFileInfo(item.name).fileName().toLower();
                    const bool credit=!sibling&&prefix.startsWith(item.name.left(item.name.size()-QFileInfo(item.name).fileName().size()))&&
                        (name.startsWith("credits")||name.startsWith("license")||name.startsWith("readme")||name=="helpful note!.txt")&&item.size<1024*1024;
                    if(!sibling&&!credit)continue;
                    const auto relative=sibling?item.name.mid(prefix.size()):QFileInfo(item.name).fileName();
                    if(credit&&QFileInfo::exists(QDir(output.path()).filePath(relative)))continue;
                    require(item.size<=16*1024*1024-total,"Verified asset extraction limit");total+=item.size;
                    writeNew(output.path(),relative,transfer(z.get(),item,nullptr));
                }
                require(found,"Selected asset not found in verified ZIP");
                // Only exact, byte-identical basename recovery audited from the
                // original pack. Ambiguous references remain unresolved.
                for(auto it=preset.aliases.begin();it!=preset.aliases.end();++it){
                    require(!it.key().contains('/')&&!it.key().contains('\\'),"Invalid alias destination");
                    const auto match=std::find_if(entries.begin(),entries.end(),[&](const Entry& e){return !e.directory&&e.name==it.value();});
                    require(match!=entries.end()&&match->size<=16*1024*1024-total,"Missing verified alias source");
                    total+=match->size;writeNew(output.path(),it.key(),transfer(z.get(),*match,nullptr));
                }
            }
            auto prepared=QDir(output.path()).filePath(leaf);
            validatePreparedAsset(prepared,preset);
            if(preset.kind=="model"){
                // The native resource importer identifies replacements by basename.
                // Keep identical source names from different pack folders separate.
                const auto unique=QDir(output.path()).filePath("asset-"+preset.id+"-"+QFileInfo(output.path()).fileName()+".mimodel");
                require(QFile::rename(prepared,unique),"Cannot isolate model resource name");prepared=unique;
            }
            QSaveFile marker(QDir(output.path()).filePath(".motionforge-import-session"));
            const QByteArray signature("MotionForge Prisma workspace v1\n");
            require(marker.open(QIODevice::WriteOnly)&&marker.write(signature)==signature.size()&&marker.commit(),"Cannot mark asset workspace");
            output.setAutoRemove(false);return prepared;
        }catch(const std::exception& e){
            return QString("Verified asset import blocked: ")+QString::fromUtf8(e.what());
        }
    }
    QString extractFile(const QString& filename,const QString& parent,bool convertScene,double targetFps,const AudioResolver& resolver,const TextureResolver& textureResolver)
    {
        try
        {
            validateTargetFps(targetFps);
            QTemporaryFile normalized;
            auto z=openArchive(filename,normalized);
            const auto entries=inventory(z.get());
            const auto scan=scanArchive(z.get(),entries);
            // Caller controls the workspace; never write beside the input file.
            const QFileInfo sourceInfo(filename);
            require(!parent.isEmpty() && QDir().mkpath(parent),"Cannot create Prisma workspace root");
            const auto root=QDir(parent).canonicalPath();
            require(!root.isEmpty(),"Invalid Prisma workspace root");
            QTemporaryDir output(QDir(root).filePath("prism-XXXXXX"));
            require(output.isValid(),"Cannot create extraction directory");
            for (const auto& entry:entries)
            {
                const auto path=QDir(output.path()).filePath("content/"+entry.name);
                if(entry.directory)
                {
                    require(QDir().mkpath(path),"Cannot create archive directory");
                    continue;
                }
                require(QDir().mkpath(QFileInfo(path).absolutePath()),"Cannot create entry directory");
                QFile out(path);
                require(out.open(QIODevice::WriteOnly|QIODevice::NewOnly),"Cannot create entry file");
                transfer(z.get(),entry,&out);
                require(out.flush(),"Cannot flush entry");
            }
            if (convertScene)
            {
                const auto model=prepareScene(QDir(output.path()).filePath("content"),output.path(),targetFps,resolver,sourceInfo.completeBaseName(),textureResolver);
                manifest(output.path(),scan,filename,model);
                output.setAutoRemove(false);
                return model;
            }
            manifest(output.path(),scan,filename,{});
            output.setAutoRemove(false);
            return "Prisma3D files extracted without conversion:\n"+output.path()+"\nAll archive entries, including embedded video, are preserved. No objects have been added to the current scene.";
        }
        catch (const std::exception& e)
        {
            return QString("Prisma3D extraction blocked: ")+QString::fromUtf8(e.what())+"\nThe original archive is unchanged.";
        }
    }
    QString convertFile(const QString& filename,const QString& parent,double targetFps,const AudioResolver& resolver,const TextureResolver& textureResolver)
    {
        if(!documentType(ext(filename))) return extractFile(filename,parent,true,targetFps,resolver,textureResolver);
        try
        {
            validateTargetFps(targetFps);
            QFile source(filename);
            require(source.open(QIODevice::ReadOnly) && source.size()<=static_cast<qint64>(MaxDocument),"Cannot read native document");
            const auto bytes=source.readAll();
            require(source.error()==QFile::NoError,"Cannot snapshot native document");
            Scan scan;addDocument(scan,QFileInfo(filename).fileName(),bytes);
            // Caller controls the workspace; never write beside the input file.
            const QFileInfo sourceInfo(filename);
            require(!parent.isEmpty() && QDir().mkpath(parent),"Cannot create Prisma workspace root");
            const auto root=QDir(parent).canonicalPath();
            require(!root.isEmpty(),"Invalid Prisma workspace root");
            QTemporaryDir output(QDir(root).filePath("prism-XXXXXX"));
            require(output.isValid(),"Cannot create conversion directory");
            require(QDir().mkpath(QDir(output.path()).filePath("content")),"Cannot create source snapshot directory");
            const auto name=safeName(QFileInfo(filename).fileName());
            QFile copy(QDir(output.path()).filePath("content/"+name));
            require(copy.open(QIODevice::WriteOnly|QIODevice::NewOnly),"Cannot create source snapshot");
            require(copy.write(bytes)==bytes.size() && copy.flush(),"Cannot preserve source snapshot");
            copy.close();
            // The converter resolves adjacent dependencies before copying the used assets
            const auto converted=prepareScene(QFileInfo(filename).absoluteFilePath(),output.path(),targetFps,resolver,sourceInfo.completeBaseName(),textureResolver);
            manifest(output.path(),scan,filename,converted);
            output.setAutoRemove(false);
            return converted;
        }
        catch(const std::exception& e)
        {
            return QString("Prisma3D conversion blocked: ")+QString::fromUtf8(e.what())+"\nThe original document and current scene are unchanged.";
        }
    }
}


