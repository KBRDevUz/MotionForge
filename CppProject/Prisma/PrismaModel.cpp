#include "PrismaModel.hpp"
#include "PrismaAnimation.hpp"
#include "PrismaTransform.hpp"
#include "PrismaSkinBinding.hpp"
#include <QColor>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSet>
#include <QStringList>
#include <QUuid>
#include <functional>
#include <set>

namespace MotionForge::Prisma
{
    namespace
    {
        constexpr std::size_t MaxNodes=10000,MaxTriangles=250000,MaxKeys=500000;
        constexpr int MaxFrames=36000;
        using Vec3=std::array<double,3>;
        QString text(const std::string& value) { return QString::fromStdString(value); }
        std::string idValue(const QJsonValue& value)
        {
            if(value.isString()) return value.toString().toStdString();
            if(value.isDouble())
            {
                const double id=value.toDouble();
                geometryRequire(std::isfinite(id) && std::floor(id)==id && std::abs(id)<=9007199254740991.,
                    "Numeric resource ID must be a safe JSON integer; use a string ID");
                return QString::number(id,'f',0).toStdString();
            }
            return {};
        }
        std::string animationProperty(const AnimationChannel& channel)
        {
            return channel.component=="light" && channel.property=="Range"?"range":channel.property;
        }
        QJsonObject jsonObject(const std::string& raw)
        {
            if(raw.empty()) return {};
            QJsonParseError error;
            const auto doc=QJsonDocument::fromJson(QByteArray::fromStdString(raw),&error);
            geometryRequire(error.error==QJsonParseError::NoError && doc.isObject(),"Invalid serialized component value");
            return doc.object();
        }
        double number(const Properties& properties,const char* name,double fallback)
        {
            const auto raw=property(properties,name);
            if(raw.empty()) return fallback;
            bool ok=false;
            const double value=text(raw).toDouble(&ok);
            geometryRequire(ok && std::isfinite(value) && std::abs(value)<=1000000000.,"Invalid numeric component value");
            return value;
        }
        bool truth(const std::string& raw,bool fallback=false)
        {
            if(raw.empty()) return fallback;
            const auto value=text(raw).trimmed().toLower();
            return value=="true" || value=="1";
        }
        Vec3 vector(const Properties& properties,const char* name,double fallback)
        {
            const auto obj=jsonObject(property(properties,name));
            Vec3 value{obj.value("x").toDouble(fallback),obj.value("y").toDouble(fallback),obj.value("z").toDouble(fallback)};
            for(double v:value) geometryRequire(std::isfinite(v) && std::abs(v)<=1000000.,"Invalid scene transform");
            return value;
        }
        QJsonArray array(const Vec3& vector) { return {vector[0],vector[1],vector[2]}; }
        QJsonObject rawProperties(const Properties& properties)
        {
            QJsonObject out;
            for(const auto& entry:properties) out.insert(text(entry.first),text(entry.second));
            return out;
        }
        Bytes readBytes(const QString& path)
        {
            QFile file(path);
            geometryRequire(file.open(QIODevice::ReadOnly) && file.size()<=128ll*1024*1024,"Cannot read native document");
            const auto bytes=file.readAll();
            return Bytes(bytes.begin(),bytes.end());
        }
        void writeJson(const QString& path,const QJsonObject& object)
        {
            const auto bytes=QJsonDocument(object).toJson(QJsonDocument::Compact);
            geometryRequire(bytes.size()<=512ll*1024*1024,"Converted document exceeds output budget");
            QFile file(path);
            geometryRequire(file.open(QIODevice::WriteOnly|QIODevice::NewOnly),"Cannot create converted document");
            geometryRequire(file.write(bytes)==bytes.size() && file.flush(),"Cannot write converted document");
        }
        struct Texture { QString name; int width=1,height=1; };
        struct Material
        {
            std::string id;
            Texture texture,normal;
            std::array<double,4> color{1,1,1,1};
            double alpha=1,roughness=1,metallic=0,emissive=0;
            bool filtering=false,backfaces=true;
        };
        struct MeshPart
        {
            QString name;
            Material material;
            QJsonObject shape;
        };
        struct Binding
        {
            const AnimationChannel* channel=nullptr;
            const ClipPlacement* placement=nullptr;
            mutable bool consumed=false;
        };
        using AnimationTarget=std::pair<bool,std::string>; // Material IDs and node IDs are separate source namespaces
        struct Builder
        {
            QString projectDir,bundleRoot,output,prefix,sourceName,sourceDisplayName;
            AudioResolver audioResolver;
            TextureResolver textureResolver;
            QHash<QString,QString> textureRelinks;
            QSet<QString> missingTextureRefs;
            QHash<QString,QString> resolutionFailures,textureFailures,resolvedMedia;
            QHash<QString,QStringList> mediaExact,mediaBasenames;
            QStringList indexedMedia;
            bool mediaIndexBuilt=false,mediaIndexComplete=false;
            QJsonArray textureIssues;
            QHash<QString,QString> soundResourceIds,audioChoices;
            QStringList embeddedAudio;
            bool audioScanned=false;
            int audioPrompts=0;
            bool scene=false,standaloneClip=false,bundledSource=false;
            Texture white;
            GeometryDocument document;
            AnimationProject animation;
            std::map<std::string,AnimationClip> clips;
            std::map<std::string,SceneNode> nodes;
            std::map<std::string,MeshRecord> meshes,primitives;
            std::map<std::string,std::vector<std::string>> children;
            std::map<std::string,std::string> fallbackMeshes;
            std::vector<std::string> roots, projectNodeOrder;
            std::map<std::string,QString> partNames,timelineIds;
            std::map<std::string,std::vector<MeshPart>> geometry;
            std::map<std::string,Material> materials;
            std::map<AnimationTarget,std::vector<Binding>> bindings;
            std::set<AnimationTarget> animatedTargets;
            std::map<std::string,std::string> materialShaders;
            QHash<QString,Texture> textures;
            QHash<QString,QString> textureResourceIds;
            QHash<QString,QString> copied;
            QJsonArray warnings,resourceList,timelineList,partIds,sourceNodes,sourceMaterials,sourceClips;
            QSet<QString> warningSet,visited,active;
            double fps=30,duration=0;
            int lastFrame=0;
            std::size_t triangles=0,skinned=0,skinApplied=0,missing=0,hidden=0,primitiveCount=0;
            std::size_t rejectedFaces=0,degenerateFaces=0,nonPlanarFaces=0,keyframes=0,sourceKeys=0,importedChannels=0,unsupportedChannels=0;
            std::size_t sourceChannels=0,emptyChannels=0;
            std::size_t cameras=0,lights=0,audio=0,unassignedAudio=0,unlinkedAudio=0;
            void warn(const QString& code,const QString& detail)
            {
                const auto key=code+"|"+detail;
                if(warningSet.contains(key)) return;
                geometryRequire(warnings.size()<20000,"Too many import diagnostics");
                warningSet.insert(key);
                warnings.append(QJsonObject{{"code",code},{"detail",detail}});
            }
            double nativeLimit(double value,double minimum,double maximum,const std::string& target,const QString& field)
            {
                if(value<minimum || value>maximum)
                    warn("clamped_native_value",text(target)+" / "+field+": native range is "+QString::number(minimum)+" to "+QString::number(maximum));
                return std::clamp(value,minimum,maximum);
            }
            void includeDuration(double seconds,double tolerance=0)
            {
                geometryRequire(std::isfinite(seconds) && std::isfinite(tolerance) && seconds>=0 && tolerance>=0,"Invalid animation endpoint");
                duration=std::max(duration,seconds);
                // Honor every endpoint separately: a shorter exact time can exceed a float32 endpoint's lower bound
                double frames=std::max(0.,seconds-tolerance)*fps;
                geometryRequire(std::isfinite(frames),"Invalid destination animation duration");
                const double nearest=std::round(frames);
                const double arithmetic=8*std::numeric_limits<double>::epsilon()*std::max(1.,std::abs(frames));
                if(std::abs(frames-nearest)<=arithmetic) frames=nearest;
                const double end=std::ceil(frames);
                geometryRequire(end<=MaxFrames,"Animation exceeds 36000 destination frames");
                lastFrame=std::max(lastFrame,static_cast<int>(end));
            }
            QString sourceRoot() const
            {
                return QDir(bundledSource?bundleRoot:projectDir).canonicalPath();
            }
            bool sourcePathAllowed(const QString& canonical,const QString& root) const
            {
                if(root.isEmpty() || !canonical.startsWith(root+"/")) return false;
                // Opening the same standalone project again must not ingest the
                // generated .pobject/.pclip snapshots or media from older imports.
                const auto converted=QDir(output).canonicalPath();
                if(converted.startsWith(root+"/") && canonical.startsWith(converted+"/")) return false;
                QDir ancestor=QFileInfo(canonical).absoluteDir();
                while(ancestor.absolutePath()!=root && ancestor.absolutePath().startsWith(root+"/"))
                {
                    if(QFileInfo::exists(ancestor.filePath("motionforge-conversion-report.json")) ||
                       QFileInfo::exists(ancestor.filePath("motionforge-source-metadata.json"))) return false;
                    if(!ancestor.cdUp()) break;
                }
                return true;
            }
            void buildMediaIndex()
            {
                if(mediaIndexBuilt)return;
                mediaIndexBuilt=true;
                const auto root=sourceRoot();
                if(root.isEmpty())return;
                QDirIterator assets(root,QDir::Files,QDirIterator::Subdirectories);
                int inspected=0;
                while(assets.hasNext()&&inspected<20000)
                {
                    const auto candidate=assets.next();++inspected;
                    const QFileInfo info(candidate);
                    const auto canonical=info.canonicalFilePath();
                    if(!sourcePathAllowed(canonical,root))continue;
                    indexedMedia.append(canonical);
                    const auto add=[&](QHash<QString,QStringList>& index,const QString& key){
                        auto& matches=index[key.toCaseFolded()];
                        if(!matches.contains(canonical))matches.append(canonical);
                    };
                    add(mediaExact,QDir(root).relativeFilePath(candidate));
                    add(mediaExact,QDir(projectDir).relativeFilePath(candidate));
                    add(mediaBasenames,info.fileName());
                }
                mediaIndexComplete=!assets.hasNext();
                indexedMedia.removeDuplicates();
                indexedMedia.sort();
                if(!mediaIndexComplete)warn("media_index_limit","Source contains more than 20,000 files; automatic fallback matching disabled");
            }
            QString resolve(const std::string& relative)
            {
                if(relative.empty())return {};
                const QString ref=text(relative);
                if(resolvedMedia.contains(ref))return resolvedMedia.value(ref);
                QString value=ref;
                value.replace('\\','/');
                value=QDir::cleanPath(value);
                auto fail=[&](const QString& reason){resolutionFailures[ref]=reason;resolvedMedia.insert(ref,QString());return QString();};
                if(value==".."||value.startsWith("../")||QDir::isAbsolutePath(value)||value.contains(':'))return fail("unsafe_or_external_reference");
                const auto root=sourceRoot();
                if(root.isEmpty())return fail("source_root_unavailable");
                const QFileInfo file(QDir(projectDir).filePath(value));
                const auto path=file.canonicalFilePath();
                if(file.isFile()&&sourcePathAllowed(path,root)){resolvedMedia.insert(ref,path);return path;}
                buildMediaIndex();
                // Never choose a unique-looking basename from a partial scan:
                // a collision could be beyond the scan limit.
                if(!mediaIndexComplete)return fail("search_limit_reached");
                auto matches=mediaExact.value(value.toCaseFolded());
                if(matches.isEmpty())matches=mediaBasenames.value(QFileInfo(value).fileName().toCaseFolded());
                if(matches.size()>1)return fail("ambiguous_reference");
                if(matches.isEmpty())return fail("missing_from_source_assets");
                const auto found=matches.front();
                warn("relinked_media_path",value+" -> "+QDir(root).relativeFilePath(found));
                resolvedMedia.insert(ref,found);return found;
            }
            QString preserve(const QString& path,const QString& category="source")
            {
                const QString canonical=QFileInfo(path).canonicalFilePath();
                if(canonical.isEmpty()) return {};
                if(canonical.startsWith(QDir(output).canonicalPath()+"/")) return QDir(output).relativeFilePath(canonical);
                if(copied.contains(canonical)) return copied.value(canonical);
                const QString name="content/"+category+"_"+QString::number(copied.size())+"_"+QFileInfo(path).fileName();
                geometryRequire(QDir().mkpath(QDir(output).filePath("content")),"Cannot preserve source directory");
                geometryRequire(QFile::copy(canonical,QDir(output).filePath(name)),"Cannot preserve original source file");
                copied.insert(canonical,name);
                return name;
            }
            Texture texture(const std::string& relative,bool optional=false)
            {
                if(relative.empty()) return optional?Texture{}:white;
                QString path=resolve(relative);
                if(path.isEmpty() && textureResolver)
                {
                    const auto ref=text(relative);
                    if(!textureRelinks.contains(ref))
                    {
                        const QFileInfo candidate(textureResolver(ref));
                        const auto canonical=candidate.isFile()?candidate.canonicalFilePath():QString();
                        textureRelinks.insert(ref,canonical);
                    }
                    path=textureRelinks.value(ref);
                    if(!path.isEmpty())warn("relinked_texture",ref+" -> "+QFileInfo(path).fileName());
                }
                if(path.isEmpty())
                {
                    const auto ref=text(relative);
                    if(!missingTextureRefs.contains(ref)){++missing;missingTextureRefs.insert(ref);}
                    textureFailures[ref]=resolutionFailures.value(ref,"missing_from_source_assets");
                    warn("missing_texture",ref+" ("+textureFailures.value(ref)+")");return optional?Texture{}:white;
                }
                preserve(path,"asset");
                if(textures.contains(path)) return textures.value(path);
                QImageReader reader(path);
                const auto size=reader.size();
                if(!size.isValid() || size.width()>8192 || size.height()>8192 || qint64(size.width())*size.height()>16777216)
                {
                    if(!missingTextureRefs.contains(text(relative))){++missing;missingTextureRefs.insert(text(relative));}
                    textureFailures[text(relative)]="unsupported_dimensions_or_format";warn("unsupported_texture",text(relative));return optional?Texture{}:white;
                }
                const auto image=reader.read();
                if(image.isNull())
                {
                    if(!missingTextureRefs.contains(text(relative))){++missing;missingTextureRefs.insert(text(relative));}
                    textureFailures[text(relative)]="image_decode_failed";warn("texture_decode_failed",text(relative));return optional?Texture{}:white;
                }
                Texture result{prefix+"_texture_"+QString::number(textures.size())+".png",image.width(),image.height()};
                geometryRequire(image.save(QDir(output).filePath(result.name)),"Cannot save native texture");
                textures.insert(path,result);
                // Native texture resources can be reassigned on the material timeline.
                // Keep the embedded mesh texture as the default visual fallback.
                const QString resourceId=prefix+"_texture_resource_"+QString::number(textureResourceIds.size());
                textureResourceIds.insert(result.name,resourceId);
                resourceList.append(QJsonObject{{"id",resourceId},{"type","texture"},{"filename",result.name}});
                return result;
            }
            Material material(const std::string& id)
            {
                const auto cached=materials.find(id);
                if(cached!=materials.end()) return cached->second;
                Material result;result.id=id;result.texture=white;
                const auto found=document.materials.find(id);
                if(found==document.materials.end())
                {
                    if(!id.empty()) {++missing;warn("missing_material",text(id));}
                    materials.emplace(id,result);return result;
                }
                const auto& p=found->second;
                result.texture=texture(property(p,"texture"));
                result.normal=texture(property(p,"normalMap"),true);
                // A missing reference is not an imported texture. Preserve source
                // IDs and exact slots so a human can relink the original asset.
                for(const auto* slot:{"texture","normalMap"}){
                    const auto ref=text(property(p,slot));
                    if(!ref.isEmpty()&&textureFailures.contains(ref))
                        textureIssues.append(QJsonObject{{"materialId",text(id)},{"slot",QString::fromLatin1(slot)},{"reference",ref},{"filename",QFileInfo(ref).fileName()},{"reason",textureFailures.value(ref)},{"originalImported",false}});
                }
                const auto color=jsonObject(property(p,"color"));
                const char* channels[4]={"r","g","b","a"};
                for(unsigned i=0;i<4;++i) result.color[i]=std::clamp(color.value(channels[i]).toDouble(1),0.,1.);
                result.alpha=std::clamp(number(p,"alpha",1),0.,1.);
                result.roughness=std::clamp(number(p,"roughness",1-number(p,"glossiness",0)),0.,1.);
                result.metallic=std::clamp(number(p,"metallic",0),0.,1.);
                result.emissive=std::clamp(number(p,"emission",0),0.,1.);
                if(materialShaders[id].find("Unlit")!=std::string::npos) result.emissive=1;
                result.filtering=truth(property(p,"pixelBlending"));
                result.backfaces=property(p,"cullMode")!="Back";
                if(!property(p,"specularMap").empty())
                {
                    const auto source=resolve(property(p,"specularMap"));
                    if(!source.isEmpty()) preserve(source,"asset");
                    warn("specular_map_preserved","Material "+text(id)+": native material packing differs");
                }
                materials.emplace(id,result);
                return result;
            }
            void addNodes(GeometryDocument& source,const std::string& root={})
            {
                for(auto& node:source.nodes)
                {
                    const auto found=nodes.find(node.id);
                    if(found==nodes.end())
                    {
                        geometryRequire(nodes.size()<MaxNodes,"Scene node budget exceeded");
                        const auto id=node.id;
                        if (&source == &document) projectNodeOrder.push_back(id);
                        nodes.emplace(id,std::move(node));
                    }
                    else if(node.id==root)
                    {
                        // The live project wins, but asset defaults still supply missing components
                        auto& live=found->second;
                        const auto assetMesh=idValue(jsonObject(property(node.mesh,"pMesh")).value("id"));
                        if(!assetMesh.empty()) fallbackMeshes[node.id]=assetMesh;
                        for(const auto& component:node.componentProperties)
                        {
                            auto& destination=live.componentProperties[component.first];
                            for(const auto& p:component.second) destination.emplace(p);
                        }
                        for(const auto& p:node.mesh) live.mesh.emplace(p);
                        for(const auto& p:node.transform) live.transform.emplace(p);
                        for(const auto& c:node.components)
                            if(std::find(live.components.begin(),live.components.end(),c)==live.components.end()) live.components.push_back(c);
                        live.componentRecords.insert(live.componentRecords.end(),node.componentRecords.begin(),node.componentRecords.end());
                    }
                    else geometryRequire(false,"Shared object child ID collision");
                }
                for(auto& entry:source.meshes)
                {
                    // Shared IDs must not silently replace another object's geometry
                    geometryRequire(meshes.emplace(entry.first,std::move(entry.second)).second,"Duplicate shared mesh ID");
                }
            }
            void load(const QString& input,double tempo)
            {
                geometryRequire(QDir().mkpath(output),"Cannot create conversion directory");
                prefix="mf_prisma_"+QUuid::createUuid().toString(QUuid::Id128);
                white={prefix+"_white.png",1,1};
                QImage image(1,1,QImage::Format_ARGB32);image.fill(Qt::white);
                geometryRequire(image.save(QDir(output).filePath(white.name)),"Cannot create base texture");
                QString selected=input;
                bundledSource=QFileInfo(input).isDir();
                if(bundledSource) bundleRoot=QDir(input).canonicalPath();
                if(bundledSource)
                {
                    QStringList projects,objects,clipFiles;
                    QDirIterator files(input,QDir::Files,QDirIterator::Subdirectories);
                    while(files.hasNext())
                    {
                        const auto path=files.next(),suffix=QFileInfo(path).suffix().toLower();
                        if(suffix=="proj") projects.append(path);
                        else if(suffix=="pobject") objects.append(path);
                        else if(suffix=="pclip") clipFiles.append(path);
                    }
                    if(projects.size()==1) selected=projects[0];
                    else if(projects.isEmpty() && objects.size()==1) selected=objects[0];
                    else if(projects.isEmpty() && objects.isEmpty() && clipFiles.size()==1) selected=clipFiles[0];
                    else geometryRequire(false,"Select one Prisma project, object or clip; the archive is ambiguous");
                }
                // A Prisma archive's internal project filename may be an opaque ID
                sourceName=sourceDisplayName.trimmed().isEmpty()?QFileInfo(selected).completeBaseName():sourceDisplayName;
                projectDir=QFileInfo(selected).absolutePath();
                const auto bytes=readBytes(selected);
                preserve(selected);
                const auto suffix=QFileInfo(selected).suffix().toLower();
                standaloneClip=suffix=="pclip";
                if(standaloneClip)
                {
                    auto clip=readAnimationClip(bytes);
                    const auto id=clip.id;
                    clips.emplace(id,std::move(clip));
                    animation.modern=true;
                    ClipPlacement placement;placement.clip=id;placement.duration=clips.at(id).duration;
                    placement.durationTolerance=clips.at(id).durationTolerance;
                    animation.placements.push_back(placement);
                    for(const auto& channel:clips.at(id).channels)
                    {
                        if(channel.target.empty() || channel.component=="default") continue;
                        auto& node=nodes[channel.target];node.id=channel.target;node.name="Clip target "+channel.target;
                        if(channel.component=="camera") node.componentProperties["PCamera"]={};
                        else if(channel.component=="light") node.componentProperties["PLight"]={};
                    }
                    warn("standalone_clip_targets","Animation-only target folders were created; bind them to an imported rig by source ID");
                }
                else
                {
                    const auto kind=suffix=="pobject"?Kind::Object:Kind::Project;
                    document=readGeometry(bytes,kind);
                    if(kind==Kind::Project)
                    {
                        animation=readProjectAnimation(bytes);
                        Reader reader(bytes);const auto root=reader.fields(reader.next(),32);
                        for(const auto& record:reader.fields(root[2],10000))
                        {
                            const auto fields=reader.fields(record,32);
                            if(fields.size()>4) materialShaders[reader.value(fields[0])]=reader.value(fields[4]);
                        }
                    }
                    addNodes(document);
                    if(kind==Kind::Project && document.modern)
                    {
                        const auto mediaRoot=sourceRoot();
                        QDirIterator objectFiles(mediaRoot,QDir::Files,QDirIterator::Subdirectories);
                        while(objectFiles.hasNext())
                        {
                            const auto path=objectFiles.next();
                            if(QFileInfo(path).suffix().toLower()!="pobject" || !sourcePathAllowed(QFileInfo(path).canonicalFilePath(),mediaRoot)) continue;
                            const auto id=QFileInfo(path).completeBaseName().toStdString();
                            if(nodes.find(id)==nodes.end()) continue;
                            auto asset=readGeometry(readBytes(path),Kind::Object);
                            preserve(path);addNodes(asset,id);
                        }
                        QDirIterator clipFiles(mediaRoot,QDir::Files,QDirIterator::Subdirectories);
                        std::set<std::string> wanted;
                        for(const auto& placement:animation.placements) wanted.insert(placement.clip);
                        while(clipFiles.hasNext())
                        {
                            const auto path=clipFiles.next();
                            if(QFileInfo(path).suffix().toLower()!="pclip" || !wanted.count(QFileInfo(path).completeBaseName().toStdString()) ||
                               !sourcePathAllowed(QFileInfo(path).canonicalFilePath(),mediaRoot)) continue;
                            auto clip=readAnimationClip(readBytes(path));const auto id=clip.id;
                            geometryRequire(clips.emplace(id,std::move(clip)).second,"Duplicate animation clip ID");
                            preserve(path);
                        }
                    }
                }
                geometryRequire(!nodes.empty() && nodes.size()<=MaxNodes,"Unsupported scene node count");
                fps=tempo==0?animation.fps:tempo;
                geometryRequire(std::isfinite(fps) && fps>=1 && fps<=240,"Timeline tempo must be between 1 and 240 FPS");
                for(const auto& warning:animation.warnings) warn("animation_metadata",text(warning));
                std::vector<std::string> clipWarnings;
                const auto selectedClips=primary(animation,clips,&clipWarnings);
                for(const auto& warning:clipWarnings) warn("animation_metadata",text(warning));
                for(const auto& placed:selectedClips)
                {
                    sourceKeys+=placed.clip->keyCount;
                    if(placed.placement) includeDuration(placed.placement->duration,placed.placement->durationTolerance);
                    includeDuration(placed.clip->duration,placed.clip->durationTolerance);
                    for(const auto& warning:placed.clip->warnings) warn("animation_curve",text(warning));
                    sourceClips.append(QJsonObject{{"id",text(placed.clip->id)},{"name",text(placed.clip->name)},
                        {"channels",static_cast<double>(placed.clip->channels.size())},{"keys",static_cast<double>(placed.clip->keyCount)},
                        {"placementRaw",placed.placement?text(placed.placement->rawJson):QString()},
                        {"pathPointsRaw",placed.placement?text(placed.placement->pathPointsJson):QString()}});
                    for(const auto& channel:placed.clip->channels)
                    {
                        ++sourceChannels;
                        const bool keyless=std::none_of(channel.curves.begin(),channel.curves.end(),[](const auto& curve){return !curve.keys.empty();});
                        if(keyless) {++emptyChannels;continue;}
                        for(const auto& curve:channel.curves)
                            for(const auto& key:curve.keys) if(key.time>=0) includeDuration(key.time,key.timeTolerance);
                        if(channel.target.empty()) {++unsupportedChannels;continue;}
                        const bool materialTrack=channel.materialTarget || (animation.modern && channel.component=="default");
                        const bool node=!materialTrack && nodes.count(channel.target)>0;
                        const bool material=materialTrack && document.materials.count(channel.target)>0;
                        const auto name=animationProperty(channel);
                        std::size_t components=0;
                        if(node && channel.component=="transform" &&
                           (name=="localPosition" || name=="localEulerAnglesHint" || name=="localScale")) components=3;
                        else if(node && nodes.at(channel.target).componentProperties.count("PCamera") && channel.component=="camera" && name=="fieldOfView") components=1;
                        else if(node && nodes.at(channel.target).componentProperties.count("PLight") && channel.component=="light")
                        {
                            const auto type=property(nodes.at(channel.target).componentProperties.at("PLight"),"lightType");
                            if(name=="color") components=3;
                            else if(name=="intensity" || (name=="range" && type!="Directional") || (name=="Angle" && type=="Spot")) components=1;
                        }
                        else if(material && channel.component=="default")
                        {
                            if(name=="color") components=4;
                            else if(name=="alpha" || name=="glossiness" || name=="roughness" || name=="metallic") components=1;
                        }
                        bool hasKeys=false,extraKeys=false;
                        for(std::size_t i=0;i<channel.curves.size();++i)
                            if(!channel.curves[i].keys.empty())
                            {
                                if(i<components) hasKeys=true;
                                else extraKeys=true;
                            }
                        if(hasKeys)
                        {
                            const AnimationTarget key{materialTrack,channel.target};
                            auto& target=bindings[key];
                            for(const auto& previous:target)
                                if(previous.channel->component==channel.component && animationProperty(*previous.channel)==name)
                                    warn("overlapping_animation",text(channel.target+"/"+channel.component+"."+channel.property)+": last placed channel wins; clip blending is not applied");
                            target.push_back({&channel,placed.placement});
                            animatedTargets.insert(key);++importedChannels;
                            if(extraKeys) warn("unmapped_animation_components",text(channel.rawPath)+": additional scalar curves are retained in source only");
                        }
                        else {++unsupportedChannels;warn("unmapped_animation",text(channel.rawPath.empty()?channel.target+"/"+channel.component+"."+channel.property:channel.rawPath));}
                    }
                }
                if(animation.endFrame>=0) includeDuration(animation.endFrame/animation.fps,animation.endFrameTolerance/animation.fps);
                std::size_t ordinal=0;
                for(const auto& entry:nodes)
                {
                    partNames[entry.first]="PrismaNode_"+QString::number(ordinal);
                    timelineIds[entry.first]=prefix+"_node_"+QString::number(ordinal++);
                    const auto& node=entry.second;
                    if(!node.visible) ++hidden;
                    if(node.parent.empty() || node.parent=="-1") roots.push_back(entry.first);
                    else if(nodes.count(node.parent)) children[node.parent].push_back(entry.first);
                    else {roots.push_back(entry.first);warn("orphan_parent",text(node.id)+" -> "+text(node.parent));}
                    QJsonObject components;
                    for(const auto& component:node.componentProperties) components.insert(text(component.first),rawProperties(component.second));
                    QJsonArray records;
                    for(const auto& record:node.componentRecords) records.append(text(record));
                    sourceNodes.append(QJsonObject{{"sourceId",text(node.id)},{"name",text(node.name)},{"parent",text(node.parent)},
                        {"visible",node.visible},{"partName",partNames.at(node.id)},{"components",components},{"componentRecordsRaw",records}});
                    for(const auto& component:node.components)
                        if(component!="PTransform" && component!="PMeshRenderer" && component!="PBone" && component!="PCamera" &&
                           component!="PLight" && component!="PText3D" && component!="PSky" && component.rfind("Primitives.",0)!=0)
                            warn("component_preserved",text(node.id)+" / "+text(component));
                    if(node.componentProperties.count("PSky")) warn("sky_preserved","Source sky properties are preserved; the current project environment is retained");
                    if(node.componentProperties.count("PText3D"))
                    {
                        const auto font=resolve(property(node.componentProperties.at("PText3D"),"font"));
                        if(!font.isEmpty())
                        {
                            const auto preserved=preserve(font,"font");
                            resourceList.append(QJsonObject{{"id",prefix+"_font_"+QString::number(resourceList.size())},{"type","font"},{"filename",preserved}});
                        }
                    }
                }
                for(const auto& entry:document.materials)
                    sourceMaterials.append(QJsonObject{{"sourceId",text(entry.first)},{"properties",rawProperties(entry.second)},
                        {"shader",text(materialShaders[entry.first])}});
                for(const auto& entry:meshes)
                {
                    rejectedFaces+=entry.second.rejectedFaces;degenerateFaces+=entry.second.degenerateFaces;nonPlanarFaces+=entry.second.nonPlanarFaces;
                }
                if(rejectedFaces) warn("rejected_polygons",QString::number(rejectedFaces)+" non-simple polygons were skipped and retained in source");
                if(degenerateFaces) warn("degenerate_polygons",QString::number(degenerateFaces)+" zero-area polygons were skipped");
                if(nonPlanarFaces) warn("nonplanar_polygons",QString::number(nonPlanarFaces)+" polygons were projected for triangulation");
            }
            std::vector<double> sample(const std::string& id,const std::string& component,const std::string& name,double seconds,std::vector<double> fallback,bool material=false) const
            {
                const auto found=bindings.find({material,id});
                if(found==bindings.end()) return fallback;
                for(const auto& binding:found->second)
                {
                    const auto& channel=*binding.channel;
                    if(animationProperty(channel)!=name || channel.component!=component) continue;
                    for(std::size_t i=0;i<std::min(fallback.size(),channel.curves.size());++i)
                        if(!channel.curves[i].keys.empty())
                        {
                            fallback[i]=evaluateCurve(channel.curves[i],seconds);
                            binding.consumed=true;
                        }
                }
                for(double value:fallback) geometryRequire(std::isfinite(value) && std::abs(value)<=1000000000.,"Animation produced invalid values");
                return fallback;
            }
            double scalar(const std::string& id,const std::string& component,const std::string& name,double time,double fallback,bool material=false) const
            {
                return sample(id,component,name,time,{fallback},material)[0];
            }
            QJsonObject nodeValues(const SceneNode& node,double time) const
            {
                const auto p=vector(node.transform,"localPosition",0),r=vector(node.transform,"localEulerAnglesHint",0),s=vector(node.transform,"localScale",1);
                const auto position=sample(node.id,"transform","localPosition",time,{p[0],p[1],p[2]});
                const auto rotation=sample(node.id,"transform","localEulerAnglesHint",time,{r[0],r[1],r[2]});
                const auto scale=sample(node.id,"transform","localScale",time,{s[0],s[1],s[2]});
                for(double value:position) geometryRequire(std::abs(value)<=1000000.,"Animated position exceeds coordinate range");
                return {{"POS_X",position[0]*16},{"POS_Y",position[2]*16},{"POS_Z",position[1]*16},
                    {"ROT_X",rotation[0]},{"ROT_Y",rotation[2]},{"ROT_Z",rotation[1]},
                    {"SCA_X",scale[0]},{"SCA_Y",scale[2]},{"SCA_Z",scale[1]},{"VISIBLE",node.visible}};
            }
            QJsonObject materialValues(const Material& material,double time) const
            {
                const auto color=sample(material.id,"default","color",time,{material.color[0],material.color[1],material.color[2],material.color[3]},true);
                const auto channel=[&](unsigned i){return std::clamp(color[i],0.,1.);};
                const auto rgb=QColor::fromRgbF(channel(0),channel(1),channel(2)).name();
                const double alpha=std::clamp(scalar(material.id,"default","alpha",time,material.alpha,true),0.,1.)*channel(3);
                const double roughness=scalar(material.id,"default","roughness",time,1-scalar(material.id,"default","glossiness",time,1-material.roughness,true),true);
                QJsonObject values{{"RGB_MUL",rgb},{"ALPHA",alpha},{"ROUGHNESS",std::clamp(roughness,0.,1.)},
                    {"METALLIC",std::clamp(scalar(material.id,"default","metallic",time,material.metallic,true),0.,1.)},{"EMISSIVE",material.emissive}};
                // Shape-bound textures are defaults, not explicit keyframe overrides.
                // This preserves each material while allowing ancestor texture edits.
                // The decoded files are also registered as selectable native resources.
                return values;
            }
            void appendTimeline(QJsonObject object,const std::string& target,const std::function<QJsonObject(double)>& values,bool material=false)
            {
                object.insert("scale_resize",false);object.insert("scale_local",true);
                object.insert("rot_point_custom",true);object.insert("rot_point",QJsonArray{0,0,0});
                object.insert("default_values",values(0));
                QJsonObject frames;
                if(animatedTargets.count({material,target}) && lastFrame>0)
                {
                    QJsonObject previous=values(0),current=previous;
                    for(int frame=0;frame<=lastFrame;++frame)
                    {
                        const QJsonObject next=frame<lastFrame?values((frame+1)/fps):current;
                        if(frame==0 || frame==lastFrame || current!=previous || current!=next)
                        {
                            geometryRequire(keyframes<MaxKeys,"Destination keyframe budget exceeded");
                            auto key=current;key.insert("TRANSITION","linear");
                            frames.insert(QString::number(frame),key);++keyframes;
                        }
                        previous=current;current=next;
                    }
                }
                object.insert("animated",!frames.isEmpty());object.insert("keyframes",frames);
                timelineList.append(object);
            }
            const MeshRecord* mesh(const SceneNode& node)
            {
                const auto id=idValue(jsonObject(property(node.mesh,"pMesh")).value("id"));
                if(!id.empty())
                {
                    const auto found=meshes.find(id);
                    if(found!=meshes.end()) return &found->second;
                    const auto fallback=fallbackMeshes.find(node.id);
                    if(fallback!=fallbackMeshes.end())
                    {
                        const auto asset=meshes.find(fallback->second);
                        if(asset!=meshes.end())
                        {
                            warn("asset_mesh_fallback",text(node.id)+": stale project mesh "+text(id)+" restored from object mesh "+text(asset->first));
                            return &asset->second;
                        }
                    }
                    ++missing;warn("missing_mesh",text(node.id)+" -> "+text(id));
                }
                // The observed procedural planes have no serialized vertex table
                const auto plane=node.componentProperties.find("Primitives.PrimitivePlane");
                if(plane!=node.componentProperties.end())
                {
                    MeshRecord generated;generated.id="generated_"+node.id;
                    const auto size=jsonObject(property(plane->second,"Segments"));
                    const int sx=std::clamp(size.value("x").toInt(1),1,128),sy=std::clamp(size.value("y").toInt(1),1,128);
                    auto& corners=generated.triangles[0];
                    for(int y=0;y<sy;++y) for(int x=0;x<sx;++x)
                    {
                        const double u0=double(x)/sx,u1=double(x+1)/sx,v0=double(y)/sy,v1=double(y+1)/sy;
                        const Corner a{u0-.5,0,v0-.5,u0,v0,0,{0,1,0}},b{u0-.5,0,v1-.5,u0,v1,0,{0,1,0}},
                            c{u1-.5,0,v1-.5,u1,v1,0,{0,1,0}},d{u1-.5,0,v0-.5,u1,v0,0,{0,1,0}};
                        corners.insert(corners.end(),{a,b,c,a,c,d});generated.triangleCount+=2;
                    }
                    ++primitiveCount;
                    warn("procedural_plane_approximation",text(node.id)+": unit XZ plane with source segment counts; original primitive dimensions are not serialized");
                    return &primitives.emplace(node.id,std::move(generated)).first->second;
                }
                for(const auto& c:node.components)
                    if(c.rfind("Primitives.",0)==0) warn("unsupported_primitive",text(node.id)+" / "+text(c));
                return nullptr;
            }
            void buildGeometry(const SceneNode& node)
            {
                const auto source=mesh(node);
                if(!source) return;
                const auto ids=jsonObject(property(node.mesh,"materials")).value("ids").toArray();
                QJsonArray boneNames,bindMatrices;
                SkinBinding binding;
                // A resource with bind data can also be used by a deliberately static renderer
                const bool wantsSkin=truth(property(node.mesh,"isSkinned"),source->skinned);
                bool skin=wantsSkin && source->skinned && scene;
                if(wantsSkin) ++skinned;
                if(wantsSkin && !source->skinned) warn("missing_skin_data",text(node.id)+": renderer requests skinning but the mesh has no bind data");
                if(skin)
                {
                    const auto bones=jsonObject(property(node.mesh,"skinBones")).value("ids").toArray();
                    skin=bones.size()==static_cast<int>(source->bindPoses.size()) && !bones.isEmpty() && source->boneWeights.size()==source->positions.size();
                    if(skin)try
                    {
                        std::vector<std::string> sourceIds;
                        for(const auto bone:bones){
                            const auto id=idValue(bone);
                            if(!partNames.count(id))throw std::invalid_argument("Missing referenced joint");
                            sourceIds.push_back(id);
                        }
                        binding=canonicalSkinBinding(sourceIds,source->bindPoses);
                        for(std::size_t i=0;i<binding.joints.size();++i){
                            boneNames.append(partNames.at(binding.joints[i]));
                            QJsonArray matrix;for(double value:nativeBindMatrix(binding.matrices[i]))matrix.append(value);
                            bindMatrices.append(matrix);
                        }
                        if(binding.merged)warn("duplicate_skin_slots",text(node.id)+": equivalent joint slots merged without changing weights");
                        if(binding.distinctDuplicates)warn("multi_bind_joint",text(node.id)+": same joint uses distinct inverse binds; retained separately");
                    }
                    catch(const std::invalid_argument& e){skin=false;warn("invalid_skin_binding",text(node.id)+": "+QString::fromUtf8(e.what()));}
                    if(skin) ++skinApplied;
                    else warn("unresolved_skin",text(node.id)+": missing joints or incompatible bind data; preserved source mesh is used");
                }
                for(const auto& group:source->triangles)
                {
                    if(group.second.empty()) continue;
                    const auto matid=group.first>=0 && group.first<ids.size()?idValue(ids[group.first]):std::string();
                    const auto mat=material(matid);
                    QJsonArray vertices,weights,normals;
                    Vec3 lo{1e30,1e30,1e30},hi{-1e30,-1e30,-1e30};
                    for(std::size_t triangle=0;triangle<group.second.size();triangle+=3)
                        for(unsigned offset:{0u,2u,1u})
                        {
                            const auto& corner=group.second[triangle+offset];
                            const auto p=nativePosition({corner.x,corner.y,corner.z});
                            for(unsigned axis=0;axis<3;++axis) {lo[axis]=std::min(lo[axis],p[axis]);hi[axis]=std::max(hi[axis],p[axis]);}
                            vertices.append(QJsonArray{p[0],p[1],p[2],corner.u,1-corner.v});
                            normals.append(QJsonArray{corner.normal[0],corner.normal[2],corner.normal[1]});
                            if(skin)
                            {
                                const auto& influence=source->boneWeights.at(corner.positionIndex);
                                QJsonArray list;
                                for(const auto& weighted:canonicalSkinWeights(influence.bones,influence.weights,binding)){
                                    list.append(static_cast<int>(weighted.first));list.append(weighted.second);
                                }
                                weights.append(list);
                            }
                        }
                    triangles+=group.second.size()/3;
                    geometryRequire(triangles<=MaxTriangles,"Converted scene exceeds triangle budget");
                    QJsonObject shape{{"type","motionforge_mesh"},{"description","Prisma mesh "+text(source->id)+" / "+QString::number(group.first)},
                        {"from",array(lo)},{"to",array(hi)},{"uv",QJsonArray{0,0}},{"texture",mat.texture.name},
                        {"texture_size",QJsonArray{mat.texture.width,mat.texture.height}},{"uv_normalized",true},{"color_blend",scene?QString("#ffffff"):materialValues(mat,0).value("RGB_MUL").toString()},
                        {"color_alpha",scene?1.:materialValues(mat,0).value("ALPHA").toDouble()},{"use_model_color",scene},{"bend",false},{"vertices",vertices},{"normals",normals}};
                    if(!mat.normal.name.isEmpty()) shape.insert("texture_normal",mat.normal.name);
                    if(skin) shape.insert("skin",QJsonObject{{"bones",boneNames},{"bind_matrices",bindMatrices},{"weights",weights}});
                    const QString name=partNames.at(node.id)+"_material_"+QString::number(group.first);
                    geometry[node.id].push_back({name,mat,shape});
                }
            }
            QJsonObject part(const std::string& id,unsigned depth,bool ancestorVisible=true)
            {
                geometryRequire(depth<=96 && !active.contains(text(id)) && !visited.contains(text(id)),"Cyclic or too-deep scene hierarchy");
                active.insert(text(id));visited.insert(text(id));
                const auto& node=nodes.at(id);
                buildGeometry(node);
                const bool visible=ancestorVisible && node.visible;
                const auto position=scene?Vec3{0,0,0}:nativePosition(vector(node.transform,"localPosition",0));
                const auto rotation=scene?Vec3{0,0,0}:nativeEuler(vector(node.transform,"localEulerAnglesHint",0));
                const auto scale=scene?Vec3{1,1,1}:nativeScale(vector(node.transform,"localScale",1));
                QJsonObject out{{"name",partNames.at(id)},{"position",array(position)},{"rotation",array(rotation)},
                    {"scale",array(scale)},{"show_position",true},{"backfaces",true}};
                // Preserve authored skeletal hierarchy as editable native model parts.
                if(node.componentProperties.count("PBone"))
                    out.insert("description","Prisma3D bone: edit the matching Bone timeline to pose this joint.");
                QJsonArray parts,shapes;
                for(const auto& bucket:geometry[id])
                {
                    if(scene) parts.append(QJsonObject{{"name",bucket.name},{"position",QJsonArray{0,0,0}},{"rotation",QJsonArray{0,0,0}},
                        {"scale",QJsonArray{1,1,1}},{"backfaces",bucket.material.backfaces},{"shapes",QJsonArray{bucket.shape}}});
                    else if(visible) shapes.append(bucket.shape);
                }
                if(!scene) out.insert("shapes",shapes);
                for(const auto& child:children[id]) parts.append(part(child,depth+1,visible));
                out.insert("parts",parts);active.remove(text(id));
                return out;
            }
            static bool isAudio(const QString& path)
            {
                return QStringList{"mp3","wav","ogg","flac","aac","m4a","opus","wma"}.contains(QFileInfo(path).suffix().toLower());
            }
            QStringList audioCandidates()
            {
                if(audioScanned) return embeddedAudio;
                audioScanned=true;
                QStringList candidates;
                const auto root=sourceRoot();
                if(root.isEmpty())return candidates;
                buildMediaIndex();
                for(const auto& path:indexedMedia)
                {
                    if(!isAudio(path))continue;
                    candidates.append(QDir(root).relativeFilePath(path));
                    if(candidates.size()==256)break;
                }
                candidates.removeDuplicates();
                candidates.sort();
                embeddedAudio=candidates;
                return embeddedAudio;
            }
            QString soundResource(const QString& path)
            {
                const auto canonical=QFileInfo(path).canonicalFilePath();
                geometryRequire(!canonical.isEmpty() && isAudio(canonical),"Invalid sound resource");
                if(soundResourceIds.contains(canonical)) return soundResourceIds.value(canonical);
                const auto id=prefix+"_audio_resource_"+QString::number(soundResourceIds.size());
                const auto filename=preserve(canonical,"audio");
                geometryRequire(!filename.isEmpty(),"Cannot preserve sound resource");
                soundResourceIds.insert(canonical,id);
                resourceList.append(QJsonObject{{"id",id},{"type","sound"},{"filename",filename}});
                return id;
            }
            void buildTimelines(const QString& root,const QString& modelTemplate,bool hasGeometry)
            {
                std::set<std::string> skinJoints;
                for(const auto& entry:nodes)
                {
                    if(!truth(property(entry.second.mesh,"isSkinned"),true))continue;
                    const auto ids=jsonObject(property(entry.second.mesh,"skinBones")).value("ids").toArray();
                    for(const auto& value:ids)
                    {
                        const auto id=idValue(value);
                        if(nodes.count(id))skinJoints.insert(id);
                    }
                }
                for(const auto& entry:nodes)
                {
                    const auto& node=entry.second;
                    const auto parent=timelineIds.find(node.parent);
                    const bool bone=node.componentProperties.count("PBone")>0||skinJoints.count(node.id)>0;
                    QJsonObject timeline{{"id",timelineIds.at(node.id)},{"name",bone?QString("Bone: ")+text(node.name):text(node.name)},{"type",hasGeometry?"model_part":"folder"},
                        {"parent",parent==timelineIds.end()?root:parent->second},{"has_temp",hasGeometry},{"prisma_source_id",text(node.id)}};
                    if(bone)timeline.insert("prisma_bone",true);
                    if(hasGeometry)
                    {
                        timeline.insert("temp",modelTemplate);timeline.insert("part_of",root);timeline.insert("model_part_name",partNames.at(node.id));
                        timeline.insert("inherit",QJsonObject{{"color",true},{"alpha",true},{"texture",true},{"surface",true}});
                        timeline.insert("prisma_material_inherit_v2",true);
                        partIds.append(timelineIds.at(node.id));
                    }
                    appendTimeline(timeline,node.id,[&](double t){return nodeValues(node,t);});
                    for(const auto& bucket:geometry[node.id])
                    {
                        const auto id=prefix+"_"+bucket.name;partIds.append(id);
                        QJsonObject child{{"id",id},{"name",text(node.name)+" / material "+bucket.name.section("_material_",-1)},{"type","model_part"},{"parent",timelineIds.at(node.id)},
                            {"temp",modelTemplate},{"has_temp",true},{"part_of",root},{"model_part_name",bucket.name},
                            {"backfaces",bucket.material.backfaces},{"texture_blur",bucket.material.filtering},{"alpha_mode",0},
                            {"inherit",QJsonObject{{"color",true},{"alpha",true},{"texture",true},{"surface",true}}},
                            {"prisma_material_inherit_v2",true}};
                        appendTimeline(child,bucket.material.id,[&](double t){return materialValues(bucket.material,t);},true);
                    }
                    const auto camera=node.componentProperties.find("PCamera");
                    if(camera!=node.componentProperties.end())
                    {
                        ++cameras;
                        const auto& p=camera->second;
                        const bool orthographic=truth(property(p,"orthographic"));
                        // Preserve source dimensions in metadata; the native camera follows project render size by default.
                        const auto sourceWidth=number(document.projectSettings,"width",1280);
                        const auto sourceHeight=number(document.projectSettings,"height",720);
                        const auto width=std::round(std::clamp(sourceWidth,1.,16384.));
                        const auto height=std::round(std::clamp(sourceHeight,1.,16384.));
                        if(orthographic) warn("orthographic_camera","Orthographic source metadata retained; projection support is required in the editor");
                        QJsonObject child{{"id",timelineIds.at(node.id)+"_camera"},{"name",text(node.name)+" / camera"},{"type","camera"},
                            {"parent",timelineIds.at(node.id)},{"has_temp",false},
                            {"prisma_camera",QJsonObject{{"orthographic",orthographic},{"orthographicSize",number(p,"orthographicSize",5)},
                                {"sourceOutputWidth",sourceWidth},
                                {"sourceOutputHeight",sourceHeight},
                                {"backgroundRaw",text(property(p,"background"))}}}};
                        appendTimeline(child,node.id,[&](double t){return QJsonObject{{"CAM_FOV",nativeLimit(scalar(node.id,"camera","fieldOfView",t,number(p,"fieldOfView",60)),1.,170.,node.id,"fieldOfView")},
                            {"CAM_SIZE_USE_PROJECT",true},{"CAM_WIDTH",width},
                            {"CAM_HEIGHT",height}};});
                    }
                    const auto light=node.componentProperties.find("PLight");
                    if(light!=node.componentProperties.end())
                    {
                        ++lights;const auto& p=light->second;
                        const auto type=property(p,"lightType");
                        const bool spot=type=="Spot";
                        const bool directional=type=="Directional";
                        if(directional) warn("directional_light_approximation",text(node.id)+": imported as an editable broad-range point light; directional illumination differs");
                        else if(!type.empty() && type!="Point" && !spot)
                            warn("unsupported_light_type",text(node.id)+": "+text(type)+" retained in source; editable point-light fallback is used");
                        if(spot) warn("spot_angle_interpretation",text(node.id)+": source Angle is interpreted as full cone FOV; compare with Prisma3D spotlight rendering");
                        if(!property(p,"Shadow").empty())
                            warn("light_shadow_control_preserved",text(node.id)+": source Shadow control is preserved; native shadow equivalence is not established");
                        const auto color=jsonObject(property(p,"color"));
                        QJsonObject child{{"id",timelineIds.at(node.id)+"_light"},{"name",text(node.name)+" / light"},{"type",spot?"spot_light":"point_light"},
                            {"parent",timelineIds.at(node.id)},{"has_temp",false},{"prisma_light_type",text(type)}};
                        appendTimeline(child,node.id,[&](double t){
                            const auto c=sample(node.id,"light","color",t,{color.value("r").toDouble(1),color.value("g").toDouble(1),color.value("b").toDouble(1)});
                            QJsonObject values{{"LIGHT_COLOR",QColor::fromRgbF(std::clamp(c[0],0.,1.),std::clamp(c[1],0.,1.),std::clamp(c[2],0.,1.)).name()},
                                {"LIGHT_STRENGTH",std::max(0.,scalar(node.id,"light","intensity",t,number(p,"intensity",1)))},
                                {"LIGHT_RANGE",directional?160000.:std::max(0.01,scalar(node.id,"light","range",t,number(p,"range",number(p,"Range",10))))*16}};
                            // Despite its name, the native spotlight radius is the full projection FOV
                            if(spot) values.insert("LIGHT_SPOT_RADIUS",nativeLimit(scalar(node.id,"light","Angle",t,number(p,"Angle",30)),1.,150.,node.id,"Angle"));
                            return values;
                        });
                    }
                }
                for(const auto& placement:animation.placements)
                {
                    const auto tag=placement.tags.find("PAudioClipTag");
                    if(tag==placement.tags.end()) continue;
                    includeDuration(placement.duration,placement.durationTolerance);
                    const auto reference=property(tag->second,"audioClip");
                    QString path=resolve(reference);
                    if(!path.isEmpty() && !isAudio(path)) path.clear();
                    if(path.isEmpty() && audioResolver)
                    {
                        const auto candidates=audioCandidates();
                        if(!candidates.isEmpty())
                        {
                            // Ask only once per source reference; a malformed archive
                            // must not open thousands of consecutive modal dialogs.
                            const auto choiceKey=reference.empty()?text(placement.clip):text(reference);
                            if(!audioChoices.contains(choiceKey) && audioPrompts<24)
                            {
                                ++audioPrompts;
                                audioChoices.insert(choiceKey,audioResolver(text(reference),candidates));
                            }
                            const auto selected=audioChoices.value(choiceKey);
                            if(candidates.contains(selected))
                            {
                                const auto selectedPath=QFileInfo(QDir(sourceRoot()).filePath(selected)).canonicalFilePath();
                                if(sourcePathAllowed(selectedPath,sourceRoot())) path=selectedPath;
                            }
                        }
                    }
                    QJsonValue resource=QJsonValue::Null;
                    QString name=text(placement.name);
                    if(path.isEmpty())
                    {
                        ++missing;++unassignedAudio;
                        warn("missing_audio",text(reference)+" ("+resolutionFailures.value(text(reference),"unsupported_or_missing_audio")+")");
                        name+=" [Select sound]";
                    }
                    else
                    {
                        resource=soundResource(path);
                        ++audio;
                    }
                    const double maximum=placement.rawTiming[7];
                    const double trim=maximum>0 && maximum<999999 && placement.duration>0?std::min(0.,placement.duration-maximum):0.;
                    QJsonObject values{{"SOUND_OBJ",resource},{"SOUND_VOLUME",std::clamp(number(tag->second,"audioVolume",1),0.,1.)},
                        {"SOUND_PITCH",1.},{"SOUND_START",0.},{"SOUND_END",trim},{"TRANSITION","instant"}};
                    QJsonObject child{{"id",prefix+"_audio_"+QString::number(audio+unassignedAudio)},{"name",name},{"type","audio"},
                        {"parent",root},{"has_temp",false},{"animated",true},{"default_values",values},
                        {"prisma_audio_reference",text(reference)},{"keyframes",QJsonObject{{"0",values}}}};
                    timelineList.append(child);
                }
            }
            QString finish()
            {
                QJsonArray parts;
                for(const auto& root:roots) parts.append(part(root,0));
                geometryRequire(visited.size()==static_cast<int>(nodes.size()),"Unreachable or cyclic scene hierarchy");
                if(!scene) geometryRequire(triangles>0,"No supported visible polygon geometry");
                const auto modelName=prefix+".mimodel";
                const auto modelPath=QDir(output).filePath(modelName);
                if(triangles>0)
                    writeJson(modelPath,QJsonObject{{"name","Prisma3D / "+sourceName},{"texture",white.name},{"texture_size",QJsonArray{1,1}},
                        {"description",scene?"Prisma scene rig; local transforms are stored in the native timelines":"Prisma static mesh snapshot"},{"parts",parts}});
                QString result=modelPath;
                if(scene)
                {
                    const auto resource=prefix+"_model",modelTemplate=prefix+"_template",root=prefix+"_root";
                    QJsonArray templates;
                    if(triangles>0)
                    {
                        resourceList.append(QJsonObject{{"id",resource},{"type","model"},{"filename",modelName}});
                        templates.append(QJsonObject{{"id",modelTemplate},{"name","Prisma3D / "+sourceName},{"type","model"},{"model",resource},
                            {"model_tex",QJsonValue::Null},{"model_tex_material",QJsonValue::Null},{"model_tex_normal",QJsonValue::Null},
                            {"model_use_blend_color",true},{"model_blend_color","#ffffff"}});
                    }
                    buildTimelines(root,modelTemplate,triangles>0);
                    // Register tagged audio first. Retain unlinked archive assets exactly
                    // once, as selectable sound resources, without inventing timing.
                    for(const auto& candidate:(bundledSource?audioCandidates():QStringList{}))
                    {
                        const auto canonical=QFileInfo(QDir(bundleRoot).filePath(candidate)).canonicalFilePath();
                        if(soundResourceIds.contains(canonical)) continue;
                        soundResource(canonical);
                        ++unlinkedAudio;
                    }
                    if(unlinkedAudio)
                        warn("unlinked_audio_preserved",QString::number(unlinkedAudio)+" audio assets retained; assign them to native audio tracks");

                    for(const auto& target:bindings)
                        for(const auto& binding:target.second)
                            if(!binding.consumed)
                            {
                                --importedChannels;++unsupportedChannels;
                                warn("unmapped_animation_target",text(binding.channel->rawPath)+": no converted native timeline uses this target");
                            }
                    QJsonObject rootTimeline{{"id",root},{"name","Prisma3D / "+sourceName},{"type",triangles>0?"model":"folder"},
                        {"has_temp",triangles>0},{"default_values",QJsonObject{}},{"scale_resize",false},{"scale_local",true},
                        {"rot_point_custom",true},{"rot_point",QJsonArray{0,0,0}},{"animated",lastFrame>0},
                        {"keyframes",lastFrame>0?QJsonObject{{"0",QJsonObject{}},{QString::number(lastFrame),QJsonObject{}}}:QJsonObject{}}};
                    if(triangles>0) {rootTimeline.insert("temp",modelTemplate);rootTimeline.insert("parts",partIds);}
                    timelineList.prepend(rootTimeline);
                    QSet<QString> outputIds;
                    for(const auto& list:{resourceList,templates,timelineList})
                        for(const auto& entry:list)
                        {
                            const auto id=entry.toObject().value("id").toString();
                            geometryRequire(!id.isEmpty() && !outputIds.contains(id),"Duplicate or missing converted object ID");
                            outputIds.insert(id);
                        }
                    result=QDir(output).filePath(prefix+".miobject");
                    // The source document has authored ordering. std::map iteration is
                    // UUID order and can select an unrelated camera in multi-camera scenes.
                    QString preferredCamera;
                    for (const auto& id : projectNodeOrder)
                    {
                        const auto& node=nodes.at(id);
                        if (!node.visible || !node.componentProperties.count("PCamera")) continue;
                        bool visible=true;
                        auto parent=node.parent;
                        for (unsigned depth=0;depth<96 && nodes.count(parent);++depth)
                        {
                            const auto& ancestor=nodes.at(parent);
                            if (!ancestor.visible) {visible=false;break;}
                            parent=ancestor.parent;
                        }
                        if (!visible) continue;
                        preferredCamera=timelineIds.at(id)+"_camera";
                        break;
                    }
                    const auto width=std::round(std::clamp(number(document.projectSettings,"width",1280),1.,16384.));
                    const auto height=std::round(std::clamp(number(document.projectSettings,"height",720),1.,16384.));
                    QJsonObject project{{"name",sourceName},{"tempo",fps},
                        {"video_width",width},{"video_height",height},{"video_keep_aspect_ratio",true},
                        {"timeline",QJsonObject{{"region_start",0},{"region_end",lastFrame}}}};
                    if (!preferredCamera.isEmpty()) project.insert("view_main_camera",preferredCamera);
                    writeJson(result,QJsonObject{{"format",36},{"created_with","MotionForge Prisma3D importer"},{"project",project},{"resources",resourceList},
                        {"templates",templates},{"timelines",timelineList},
                        {"prisma_import",QJsonObject{{"schema",2},{"sourceName",sourceName},{"sourceFps",animation.fps},{"destinationFps",fps},{"sourceDuration",duration},{"destinationEndFrame",lastFrame},
                            {"report","motionforge-conversion-report.json"},{"metadata","motionforge-source-metadata.json"}}}});
                }
                QJsonArray trailing;
                for(const auto& raw:document.trailingJson) trailing.append(text(raw));
                writeJson(QDir(output).filePath("motionforge-source-metadata.json"),QJsonObject{{"schema",2},{"source",sourceName},
                    {"settingsRaw",text(document.settingsJson)},{"trailingRaw",trailing},{"nodes",sourceNodes},{"materials",sourceMaterials},{"clips",sourceClips}});
                writeJson(QDir(output).filePath("motionforge-conversion-report.json"),QJsonObject{{"schema",2},{"mode",scene?"editable_scene":"static_geometry"},
                    {"conversionPrepared",true},{"sceneImported",false},{"document",QFileInfo(result).fileName()},
                    {"nodes",static_cast<double>(nodes.size())},{"triangles",static_cast<double>(triangles)},{"skinnedMeshNodes",static_cast<double>(skinned)},
                    {"runtimeSkinNodes",static_cast<double>(skinApplied)},{"hiddenNodes",static_cast<double>(hidden)},
                    {"missingAssets",static_cast<double>(missing)},{"missingTextureReferences",QJsonArray::fromStringList(missingTextureRefs.values())},{"textureIssues",textureIssues},{"proceduralPlanes",static_cast<double>(primitiveCount)},
                    {"rejectedFaces",static_cast<double>(rejectedFaces)},{"degenerateFaces",static_cast<double>(degenerateFaces)},
                    {"sourceKeys",static_cast<double>(sourceKeys)},{"destinationKeyframes",static_cast<double>(keyframes)},
                    {"sourceAnimationChannels",static_cast<double>(sourceChannels)},{"emptyAnimationChannels",static_cast<double>(emptyChannels)},
                    {"mappedAnimationChannels",static_cast<double>(importedChannels)},{"unmappedAnimationChannels",static_cast<double>(unsupportedChannels)},
                    {"cameras",static_cast<double>(cameras)},{"lights",static_cast<double>(lights)},{"audioTracks",static_cast<double>(audio)},{"unassignedAudioTracks",static_cast<double>(unassignedAudio)},{"unlinkedAudioAssets",static_cast<double>(unlinkedAudio)},{"audioPlaybackValidated",false},
                    {"sourceFps",animation.fps},{"destinationFps",fps},{"durationSeconds",duration},{"destinationEndFrame",lastFrame},
                    {"sourceUnitToBlock",16},{"skinDeformation",scene && skinApplied>0},{"animationPrepared",scene && importedChannels>0},
                    {"animationImported",scene && importedChannels>0 && keyframes>0},
                    {"mediaPlaybackImported",false},{"videoPlaybackImported",false},{"warnings",warnings}});
                return result;
            }
        };
    }
    QString prepareStaticModel(const QString& input,const QString& output)
    {
        Builder builder;builder.output=output;builder.load(input,0);return builder.finish();
    }
    QString prepareScene(const QString& input,const QString& output,double targetFps,const AudioResolver& resolver,const QString& displayName,const TextureResolver& textureResolver)
    {
        Builder builder;builder.output=output;builder.scene=true;builder.audioResolver=resolver;builder.textureResolver=textureResolver;builder.sourceDisplayName=displayName;builder.load(input,targetFps);return builder.finish();
    }
}


