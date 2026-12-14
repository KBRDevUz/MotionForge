#include "PrismaModel.hpp"
#include "PrismaGeometry.hpp"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QImage>
#include <QImageReader>
#include <QColor>
#include <QHash>
#include <QSet>
#include <QStringList>
#include <QUuid>
#include <functional>

namespace MotionForge::Prisma
{
    namespace
    {
        QString str(const std::string& s) {return QString::fromStdString(s);}
        std::string key(const QJsonValue& v)
        {
            if(v.isString()) return v.toString().toStdString();
            if(v.isDouble() && std::isfinite(v.toDouble())) return QString::number(v.toDouble(),'f',0).toStdString();
            return {};
        }
        QJsonObject object(const std::string& raw)
        {
            return QJsonDocument::fromJson(QByteArray::fromStdString(raw)).object();
        }
        std::array<double,3> vector(const std::string& raw,double fallback)
        {
            auto o=object(raw);
            std::array<double,3> a={o.value("x").toDouble(fallback),o.value("y").toDouble(fallback),o.value("z").toDouble(fallback)};
            for(double v:a) geometryRequire(std::isfinite(v) && std::abs(v)<=1000000,"Invalid transform");
            return a;
        }
        GeometryDocument load(const QString& path,Kind kind)
        {
            QFile f(path);
            geometryRequire(f.open(QIODevice::ReadOnly) && f.size()<=128ll*1024*1024,"Cannot read geometry document");
            auto b=f.readAll();
            return readGeometry(Bytes(b.begin(),b.end()),kind);
        }
        void writeJson(const QString& path,const QJsonObject& object)
        {
            QFile f(path);
            geometryRequire(f.open(QIODevice::WriteOnly|QIODevice::NewOnly),"Cannot create converted model file");
            const auto b=QJsonDocument(object).toJson(QJsonDocument::Compact);
            geometryRequire(f.write(b)==b.size() && f.flush(),"Cannot write converted model");
        }
        struct Texture {QString name;int width=1,height=1;};
        struct Material {Texture texture;QString color="#FFFFFF";double alpha=1;};
        struct Builder
        {
            QString projectDir,output,prefix;
            QHash<QString,Texture> textures;
            Texture white;
            std::map<std::string,Properties> materials;
            std::map<std::string,SceneNode> nodes;
            std::map<std::string,MeshRecord> meshes;
            std::map<std::string,std::vector<std::string>> children;
            QSet<QString> visited,active;
            std::size_t triangles=0,skinned=0,missing=0,hidden=0,primitive=0;
            QJsonArray shapeList(const SceneNode& node);
            Texture texture(const std::string& raw)
            {
                if(raw.empty()) return white;
                const auto root=QDir(projectDir).canonicalPath();
                QFileInfo info(QDir(projectDir).filePath(str(raw)));
                const auto path=info.canonicalFilePath();
                if(root.isEmpty() || path.isEmpty() || !path.startsWith(root+"/") || !info.isFile()) {++missing;return white;}
                if(textures.contains(path)) return textures.value(path);
                auto suffix=info.suffix().toLower();
                if(suffix!="png" && suffix!="jpg" && suffix!="jpeg") {++missing;return white;}
                QImageReader reader(path);
                const auto size=reader.size();
                if(!size.isValid() || size.width()>8192 || size.height()>8192 || qint64(size.width())*size.height()>16777216) {++missing;return white;}
                Texture t{prefix+"_texture_"+QString::number(textures.size())+"."+suffix,size.width(),size.height()};
                geometryRequire(QFile::copy(path,QDir(output).filePath(t.name)),"Cannot preserve texture");
                textures.insert(path,t);
                return t;
            }
            Material material(const QJsonArray& ids,int slot)
            {
                Material m; m.texture=white;
                if(slot<0 || slot>=ids.size()) return m;
                const auto it=materials.find(key(ids.at(slot)));
                if(it==materials.end()) {++missing;return m;}
                const auto p=it->second;
                m.texture=texture(property(p,"texture"));
                const auto c=object(property(p,"color"));
                const auto channel=[&](const char* k){return std::clamp(c.value(k).toDouble(1),0.,1.);};
                m.color=QColor::fromRgbF(channel("r"),channel("g"),channel("b")).name();
                bool ok=false;
                auto a=str(property(p,"alpha")).toDouble(&ok);
                m.alpha=std::clamp((ok && std::isfinite(a) ? a : 1.)*channel("a"),0.,1.);
                return m;
            }
            QJsonObject part(const std::string& id,unsigned depth,bool ancestorVisible=true)
            {
                geometryRequire(depth<=96,"Scene hierarchy depth limit");
                geometryRequire(!active.contains(str(id)) && !visited.contains(str(id)),"Duplicate or cyclic hierarchy");
                active.insert(str(id));visited.insert(str(id));
                const auto& n=nodes.at(id);
                // Prisma3D uses Y-up; MotionForge uses Z-up. One source unit = one 16-unit block.
                const auto p=vector(property(n.transform,"localPosition"),0);
                const auto r=vector(property(n.transform,"localEulerAnglesHint"),0);
                const auto s=vector(property(n.transform,"localScale"),1);
                // Keep unique editable part names, including duplicate labels.
                QJsonObject out{{"name",str(n.name)+" ["+str(id)+"]"},{"position",QJsonArray{p[0]*16,p[2]*16,p[1]*16}},
                    {"rotation",QJsonArray{-r[0],-r[2],-r[1]}},{"scale",QJsonArray{s[0],s[2],s[1]}},
                    {"show_position",true},{"backfaces",true}};
                const bool visible=ancestorVisible && n.visible;
                if(!visible) ++hidden;
                if(visible) out.insert("shapes",shapeList(n));
                QJsonArray parts;
                for(const auto& child:children[id]) parts.append(part(child,depth+1,visible));
                out.insert("parts",parts);
                active.remove(str(id));
                // Hidden nodes are kept in the preserved source; skip their rendered subtree.
                if(!visible) out.insert("visible",false);
                return out;
            }
        };
        QJsonArray Builder::shapeList(const SceneNode& node)
        {
            QJsonArray shapes;
            const auto meshId=key(object(property(node.mesh,"pMesh")).value("id"));
            if(meshId.empty())
            {
                // Explicitly account for unsupported generated primitive components.
                for(const auto& c:node.components) if(c.rfind("Primitives.",0)==0) ++primitive;
                return shapes;
            }
            const auto it=meshes.find(meshId);
            if(it==meshes.end()) {++missing;return shapes;}
            const auto& mesh=it->second;
            if(mesh.skinned || property(node.mesh,"isSkinned")=="True") ++skinned;
            const auto ids=object(property(node.mesh,"materials")).value("ids").toArray();
            for(const auto& entry:mesh.triangles)
            {
                if(entry.second.empty()) continue;
                auto mat=material(ids,entry.first);
                const double dim=std::max(mat.texture.width,mat.texture.height);
                QJsonArray vertices;
                std::array<double,3> lo={1e30,1e30,1e30},hi={-1e30,-1e30,-1e30};
                for(const auto& v:entry.second)
                {
                    const std::array<double,3> p={v.x*16,v.z*16,v.y*16};
                    for(int i=0;i<3;++i) {lo[i]=std::min(lo[i],p[i]);hi[i]=std::max(hi[i],p[i]);}
                    vertices.append(QJsonArray{p[0],p[1],p[2],v.u*mat.texture.width/dim,(1-v.v)*mat.texture.height/dim});
                }
                triangles+=entry.second.size()/3;
                geometryRequire(triangles<=250000,"Converted scene exceeds triangle budget");
                shapes.append(QJsonObject{{"type","motionforge_mesh"},{"description","Prisma mesh "+str(meshId)+" / "+QString::number(entry.first)},
                    {"from",QJsonArray{lo[0],lo[1],lo[2]}},{"to",QJsonArray{hi[0],hi[1],hi[2]}},{"uv",QJsonArray{0,0}},
                    {"texture",mat.texture.name},{"texture_size",QJsonArray{mat.texture.width,mat.texture.height}},
                    {"color_blend",mat.color},{"color_alpha",mat.alpha},{"bend",false},{"vertices",vertices}});
            }
            return shapes;
        }
    }
    QString prepareStaticModel(const QString& contentRoot,const QString& output)
    {
        QStringList projects;
        QDirIterator it(contentRoot,QStringList{"*.proj"},QDir::Files,QDirIterator::Subdirectories);
        while(it.hasNext()) projects.append(it.next());
        geometryRequire(projects.size()==1,"Select an archive containing exactly one Prisma project");
        auto project=load(projects[0],Kind::Project);
        Builder b;
        b.projectDir=QFileInfo(projects[0]).absolutePath();b.output=output;
        b.prefix="mf_prisma_"+QUuid::createUuid().toString(QUuid::Id128);
        b.white={b.prefix+"_white.png",1,1};
        QImage white(1,1,QImage::Format_ARGB32);white.fill(Qt::white);
        geometryRequire(white.save(QDir(output).filePath(b.white.name)),"Cannot create base texture");
        b.materials=std::move(project.materials); b.meshes=std::move(project.meshes);
        for(auto& node:project.nodes)
        {
            auto id=node.id;
            geometryRequire(b.nodes.emplace(id,std::move(node)).second,"Duplicate project node");
        }
        // Modern project roots reference external object files; only merge assets actually present in the project.
        if(project.modern)
        {
            QDirIterator objects(b.projectDir,QStringList{"*.pobject"},QDir::Files,QDirIterator::Subdirectories);
            while(objects.hasNext())
            {
                auto path=objects.next();
                const auto root=QFileInfo(path).completeBaseName().toStdString();
                auto rootNode=b.nodes.find(root);
                if(rootNode==b.nodes.end()) continue;
                auto asset=load(path,Kind::Object);
                for(auto& mesh:asset.meshes)
                    geometryRequire(b.meshes.emplace(mesh.first,std::move(mesh.second)).second,"Duplicate shared mesh ID");
                for(auto& node:asset.nodes)
                {
                    if(node.id==root)
                    {
                        // Root transform/visibility comes from the live project, while mesh geometry comes from the content asset.
                        auto& existing=rootNode->second;
                        auto meshId=key(object(property(existing.mesh,"pMesh")).value("id"));
                        if(meshId.empty() || b.meshes.find(meshId)==b.meshes.end())
                        {
                            auto oldMaterial=property(existing.mesh,"materials");
                            existing.mesh=node.mesh;
                            if(!oldMaterial.empty()) existing.mesh["materials"]=oldMaterial;
                        }
                        for(const auto& c:node.components)
                            if(std::find(existing.components.begin(),existing.components.end(),c)==existing.components.end())
                                existing.components.push_back(c);
                        continue;
                    }
                    auto id=node.id;
                    geometryRequire(b.nodes.emplace(id,std::move(node)).second,"Shared child ID collision");
                }
            }
        }
        geometryRequire(!b.nodes.empty() && b.nodes.size()<=10000,"Unsupported node count");
        std::vector<std::string> roots;
        for(const auto& entry:b.nodes)
        {
            auto parent=entry.second.parent;
            if(parent.empty() || parent=="-1" || b.nodes.find(parent)==b.nodes.end()) roots.push_back(entry.first);
            else b.children[parent].push_back(entry.first);
        }
        QJsonArray parts;
        for(const auto& root:roots) parts.append(b.part(root,0));
        geometryRequire(b.visited.size()==static_cast<int>(b.nodes.size()),"Unreachable/cyclic scene hierarchy");
        geometryRequire(b.triangles>0,"No supported visible polygon geometry");
        auto filename=QDir(output).filePath(b.prefix+".mimodel");
        writeJson(filename,QJsonObject{{"name","Prisma3D static geometry (partial import)"},{"texture",b.white.name},{"texture_size",QJsonArray{1,1}},
            {"description","Bind-pose mesh conversion. Animation, skin deformation, cameras and media playback are not converted."},{"parts",parts}});
        writeJson(QDir(output).filePath("motionforge-conversion-report.json"),QJsonObject{{"mode","static_geometry"},
            {"model",QFileInfo(filename).fileName()},{"nodes",static_cast<double>(b.nodes.size())},{"triangles",static_cast<double>(b.triangles)},
            {"skinnedMeshNodes",static_cast<double>(b.skinned)},{"hiddenNodes",static_cast<double>(b.hidden)},
            {"missingMaterialsOrMeshes",static_cast<double>(b.missing)},{"unsupportedPrimitiveNodes",static_cast<double>(b.primitive)},
            {"sourceUnitToBlock",16},{"skinDeformation",false},{"animationImported",false},{"mediaPlaybackImported",false}});
        return filename;
    }
}
