#include "PrismaArchive.hpp"
#include "PrismaDocument.hpp"
#include "PrismaModel.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QStringList>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <memory>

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
        struct Entry { zip_uint64_t index; QString name; quint64 size; };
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
                for (const auto c:part) require(c.unicode()>=32 && !QString("<>\"|?*").contains(c),"Unsafe filename character");
                auto stem=part.section('.',0,0).toUpper();
                require(!QStringList{"CON","PRN","AUX","NUL","COM1","COM2","COM3","COM4","COM5","COM6","COM7","COM8","COM9","LPT1","LPT2","LPT3","LPT4","LPT5","LPT6","LPT7","LPT8","LPT9"}.contains(stem),"Reserved filename");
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
        bool hasProject(zip_t* z)
        {
            const auto count=zip_get_num_entries(z,0);
            require(count>=0 && static_cast<quint64>(count)<=MaxEntries,"Archive entry count limit");
            for (zip_int64_t i=0;i<count;++i)
            {
                const char* name=zip_get_name(z,i,ZIP_FL_ENC_GUESS);
                if (name && ext(QString::fromUtf8(name))=="proj") return true;
            }
            return false;
        }
        std::vector<Entry> inventory(zip_t* z)
        {
            const auto count=zip_get_num_entries(z,0);
            require(count>=0 && static_cast<quint64>(count)<=MaxEntries,"Archive entry count limit");
            QSet<QString> names;
            std::vector<Entry> entries;
            quint64 total=0;
            for (zip_int64_t i=0;i<count;++i)
            {
                zip_stat_t stat; zip_stat_init(&stat);
                require(zip_stat_index(z,i,0,&stat)==0 && (stat.valid&ZIP_STAT_NAME) && (stat.valid&ZIP_STAT_SIZE),"Invalid ZIP metadata");
                QString raw=QString::fromUtf8(stat.name);
                QString name=safeName(raw);
                if (raw.endsWith('/')) continue;
                const auto folded=name.toCaseFolded();
                require(!names.contains(folded),"Duplicate archive paths");
                names.insert(folded);
                require(stat.size<=MaxArchive-total,"Archive expansion limit");
                total+=stat.size;
                if (documentType(ext(name))) require(stat.size<=MaxDocument,"Document expansion limit");
                entries.push_back({static_cast<zip_uint64_t>(i),name,stat.size});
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
            require(scan.projects>0,"Archive has no supported Prisma3D project");
            return scan;
        }
        QString report(const Scan& s)
        {
            return QString("Prisma3D native format analysis\nVersion: %1\nProject files: %2\nObject files: %3\nAnimation clip files: %4\nObject records (including shared objects): %5\nMesh records: %6\nMaterial records: %7\nImages: %8 | Audio: %9 | Fonts: %10 | Videos: %11\n\nStatic polygon conversion is available for supported project archives. Skin deformation, animation and video playback are not imported.")
                .arg(s.modern && s.legacy ? "mixed" : s.modern ? "modern" : "legacy")
                .arg(s.projects).arg(s.objects).arg(s.clips).arg(s.nodes).arg(s.meshes).arg(s.materials)
                .arg(s.images).arg(s.audio).arg(s.fonts).arg(s.videos);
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
                return report(s)+"\nExternal assets are not included in this standalone document.";
            }
            QTemporaryFile normalized;
            auto z=openArchive(filename,normalized);
            if (suffix=="zip" && !hasProject(z.get())) return {};
            return report(scanArchive(z.get(),inventory(z.get())));
        }
        catch (const std::exception& e)
        {
            return QString("Prisma3D import blocked: ")+QString::fromUtf8(e.what())+"\nThe original file and current scene are unchanged.";
        }
    }
    QString extractFile(const QString& filename,const QString& parent,bool convertStatic)
    {
        try
        {
            QTemporaryFile normalized;
            auto z=openArchive(filename,normalized);
            const auto entries=inventory(z.get());
            const auto scan=scanArchive(z.get(),entries);
            QTemporaryDir output(QDir(parent).filePath("MotionForge-Prisma-XXXXXX"));
            require(output.isValid(),"Cannot create extraction directory");
            for (const auto& entry:entries)
            {
                const auto path=QDir(output.path()).filePath("content/"+entry.name);
                require(QDir().mkpath(QFileInfo(path).absolutePath()),"Cannot create entry directory");
                QFile out(path);
                require(out.open(QIODevice::WriteOnly|QIODevice::NewOnly),"Cannot create entry file");
                transfer(z.get(),entry,&out);
                require(out.flush(),"Cannot flush entry");
            }
            QFile manifest(QDir(output.path()).filePath("motionforge-prisma-manifest.json"));
            require(manifest.open(QIODevice::WriteOnly|QIODevice::NewOnly),"Cannot create manifest");
            const auto data=QJsonDocument(QJsonObject{{"schema",1},{"sceneImported",false},
                {"documents",scan.documents},{"assets",scan.assets},{"contentRoot","content"}}).toJson(QJsonDocument::Indented);
            require(manifest.write(data)==data.size() && manifest.flush(),"Cannot write manifest");
            manifest.close();
            if (convertStatic)
            {
                const auto model=prepareStaticModel(QDir(output.path()).filePath("content"),output.path());
                output.setAutoRemove(false);
                return model;
            }
            output.setAutoRemove(false);
            return "Prisma3D files extracted without conversion:\n"+output.path()+"\nAll archive entries, including embedded video, are preserved. Scene conversion and video playback are not implemented.";
        }
        catch (const std::exception& e)
        {
            return QString("Prisma3D extraction blocked: ")+QString::fromUtf8(e.what())+"\nThe original archive is unchanged.";
        }
    }
}
