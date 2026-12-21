#include "BlockbenchModel.hpp"
#include "BlockbenchMath.hpp"
#include "../Prisma/PrismaGeometry.hpp"
#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QMap>
#include <QSet>
#include <QUuid>
#include <QVersionNumber>
#include <limits>
#include <map>
#include <stdexcept>
#include <vector>

namespace MotionForge::Blockbench
{
    namespace
    {
        using Math::Vec3;
        using Array=QJsonArray;
        using Object=QJsonObject;
        using Value=QJsonValue;
        constexpr int MaxNodes=10000,MaxFrames=36000,MaxKeys=500000,MaxTriangles=250000;
        void require(bool condition,const char* message)
        {
            if(!condition) throw std::runtime_error(message);
        }
        double number(const Value& value,double fallback=0)
        {
            if(value.isUndefined()) return fallback;
            bool ok=value.isDouble();
            double result=value.toDouble();
            if(value.isString()) result=value.toString().toDouble(&ok);
            require(ok && std::isfinite(result) && std::abs(result)<=16000000,"Invalid or nonnumeric value");
            return result;
        }
        Vec3 vector(const Value& value,Vec3 fallback={0,0,0})
        {
            if(value.isUndefined()) return fallback;
            require(value.isArray() && value.toArray().size()==3,"Invalid three-component vector");
            const auto a=value.toArray();
            return {number(a[0]),number(a[1]),number(a[2])};
        }
        Array array(const Vec3& v) { return {v[0],v[1],v[2]}; }
        Object read(const QString& filename)
        {
            QFile f(filename);
            require(f.open(QIODevice::ReadOnly) && f.size()>0 && f.size()<=128ll*1024*1024,"Cannot read .bbmodel or file exceeds 128 MiB");
            QJsonParseError error;
            const auto doc=QJsonDocument::fromJson(f.readAll(),&error);
            require(error.error==QJsonParseError::NoError && doc.isObject(),"Expected an uncompressed JSON .bbmodel file");
            const auto obj=doc.object();
            const auto meta=obj.value("meta").toObject();
            require(!meta.isEmpty(),"Missing Blockbench format metadata");
            const auto version=QVersionNumber::fromString(meta.value("format_version").toString(meta.value("format").toString()));
            require(version>=QVersionNumber(3,2) && version<=QVersionNumber(5,0),"Supported .bbmodel format versions are 3.2 through 5.0");
            require(obj.value("elements").isArray() || obj.value("cubes").isArray(),"Missing Blockbench elements");
            return obj;
        }
        void write(const QString& path,const Object& object)
        {
            const auto data=QJsonDocument(object).toJson(QJsonDocument::Compact);
            require(data.size()<=512ll*1024*1024,"Converted document exceeds output budget");
            QFile f(path);
            require(f.open(QIODevice::WriteOnly|QIODevice::NewOnly),"Cannot create output document");
            require(f.write(data)==data.size() && f.flush(),"Cannot write output document");
        }
        struct Texture { QString file,uuid; double uvWidth=16,uvHeight=16; int width=1,height=1; };
        struct Node
        {
            QString id,name,parent,part,timeline;
            Object source;
            Vec3 origin{0,0,0},rotation{0,0,0},scale{1,1,1};
            QStringList children;
            Array shapes;
            bool visible=true,group=false;
        };
        struct Key
        {
            double time=0;
            Vec3 before{0,0,0},after{0,0,0},leftTime{-.1,-.1,-.1},rightTime{.1,.1,.1},leftValue{0,0,0},rightValue{0,0,0};
            QString interpolation="linear";
            bool split=false;
        };
        using Track=std::vector<Key>;
        Vec3 sample(const Track& keys,double time,Vec3 fallback)
        {
            if(keys.empty()) return fallback;
            const auto right=std::lower_bound(keys.begin(),keys.end(),time,[](const Key& key,double t){return key.time<t;});
            if(right==keys.begin()) return right->before;
            if(right==keys.end()) return keys.back().after;
            if(std::abs(right->time-time)<1e-10) return right->before;
            const auto& a=*(right-1);const auto& b=*right;
            if(a.interpolation=="step") return a.after;
            const double t=(time-a.time)/(b.time-a.time);
            Vec3 v{};
            for(unsigned i=0;i<3;++i)
            {
                if(a.interpolation=="catmullrom" || b.interpolation=="catmullrom")
                {
                    const double p=right-1!=keys.begin() && !a.split?(right-2)->after[i]:2*a.after[i]-b.before[i];
                    const double q=right+1!=keys.end() && !b.split?(right+1)->before[i]:2*b.before[i]-a.after[i];
                    v[i]=Math::catmull(p,a.after[i],b.before[i],q,t);
                }
                else if(a.interpolation=="bezier" || b.interpolation=="bezier")
                    v[i]=Math::bezier(a.after[i],b.before[i],a.interpolation=="bezier"?a.rightValue[i]:0,
                        b.interpolation=="bezier"?b.leftValue[i]:0,b.time-a.time,
                        a.interpolation=="bezier"?a.rightTime[i]:0,b.interpolation=="bezier"?b.leftTime[i]:0,t);
                else v[i]=a.after[i]+(b.before[i]-a.after[i])*t;
            }
            return v;
        }
        struct Builder
        {
            Object source,clip;
            QString filename,output,prefix,sourceRoot,modelFormat;
            QVersionNumber version;
            QMap<QString,Node> nodes;
            QStringList roots;
            std::vector<Texture> textures;
            Texture white;
            Array warnings;
            QSet<QString> warned,seen;
            std::map<QString,std::map<QString,Track>> tracks;
            std::size_t work=0;
            int triangles=0,sourceKeys=0,destinationKeys=0,channels=0,skippedChannels=0,lastFrame=0;
            qint64 texturePixels=0;
            double fps=30,duration=0;
            bool xyz=false;
            void warn(const QString& code,const QString& detail)
            {
                const auto key=code+"|"+detail;
                if(warned.contains(key)) return;
                require(warnings.size()<20000,"Import diagnostic budget exceeded");
                warned.insert(key);warnings.append(Object{{"code",code},{"detail",detail}});
            }
            QString path(const QString& name) const { return QDir(output).filePath(name); }
            void loadTextures()
            {
                white={prefix+"_white.png",{},1,1,1,1};
                QImage image(1,1,QImage::Format_RGBA8888);image.fill(Qt::white);
                require(image.save(path(white.file)),"Cannot save fallback texture");
                const auto list=source.value("textures").toArray();
                require(list.size()<=256,"Texture count exceeds 256");
                const auto resolution=source.value("resolution").toObject();
                const double defaultWidth=number(resolution.value("width"),16),defaultHeight=number(resolution.value("height"),16);
                require(defaultWidth>0 && defaultHeight>0,"Invalid UV resolution");
                for(const auto& item:list)
                {
                    require(item.isObject(),"Invalid texture entry");
                    const auto obj=item.toObject();
                    Texture texture=white;texture.uuid=obj.value("uuid").toString();
                    texture.uvWidth=number(obj.value("uv_width"),defaultWidth);texture.uvHeight=number(obj.value("uv_height"),defaultHeight);
                    require(texture.uvWidth>0 && texture.uvHeight>0,"Invalid per-texture UV resolution");
                    QByteArray bytes;
                    const auto embedded=obj.value("source").toString();
                    if(embedded.startsWith("data:image/"))
                    {
                        const int comma=embedded.indexOf(',');
                        require(comma>0 && embedded.left(comma).endsWith(";base64") && embedded.size()<=48*1024*1024,"Invalid or oversized embedded texture");
                        bytes=QByteArray::fromBase64(embedded.mid(comma+1).toLatin1(),QByteArray::AbortOnBase64DecodingErrors);
                        require(!bytes.isEmpty(),"Invalid base64 texture");
                    }
                    else
                    {
                        QStringList candidates;
                        for(const auto& key:{"relative_path","path","name"})
                        {
                            QString relative=obj.value(key).toString();relative.replace('\\','/');
                            if(relative.isEmpty()) continue;
                            candidates.append(relative);
                            // Older Blockbench versions used the .bbmodel as a path component
                            if(version<QVersionNumber(4,10) && relative.startsWith("../")) candidates.append(relative.mid(3));
                            candidates.append(QFileInfo(relative).fileName());
                        }
                        for(const auto& relative:candidates)
                        {
                            if(QDir::isAbsolutePath(relative) || relative.contains(':')) continue;
                            const QFileInfo file(QDir(sourceRoot).filePath(relative));
                            const QString canonical=file.canonicalFilePath();
                            if(canonical.isEmpty() || !canonical.startsWith(sourceRoot+"/") || !file.isFile() || file.size()>32ll*1024*1024) continue;
                            QFile f(canonical);if(f.open(QIODevice::ReadOnly)){bytes=f.readAll();break;}
                        }
                    }
                    if(!bytes.isEmpty())
                    {
                        QBuffer buffer(&bytes);buffer.open(QIODevice::ReadOnly);
                        QImageReader reader(&buffer);const auto size=reader.size();
                        require(size.isValid() && size.width()<=8192 && size.height()<=8192 && qint64(size.width())*size.height()<=16777216,"Unsupported or oversized texture");
                        texturePixels+=qint64(size.width())*size.height();
                        require(texturePixels<=67108864,"Decoded texture budget exceeded");
                        const auto decoded=reader.read();require(!decoded.isNull(),"Cannot decode texture");
                        texture.file=prefix+"_texture_"+QString::number(textures.size())+".png";
                        texture.width=decoded.width();texture.height=decoded.height();
                        require(decoded.save(path(texture.file)),"Cannot save imported texture");
                    }
                    else warn("missing_texture",obj.value("name").toString(texture.uuid)+": place the image beside the .bbmodel or embed it in Blockbench");
                    if(number(obj.value("frame_time"),1)!=1 || obj.value("frame_order").isString())
                        warn("animated_texture",texture.uuid+": image imported; flipbook timing is retained in the source file");
                    textures.push_back(texture);
                }
            }
            int textureIndex(const Object& face)
            {
                const auto ref=face.value("texture");
                if(ref.isNull()) return -2;
                if(ref.isUndefined()) return textures.empty()?-1:0;
                if(ref.isDouble())
                {
                    const double index=number(ref);
                    if(index>=0 && std::floor(index)==index && index<double(textures.size())) return int(index);
                }
                if(ref.isString())
                {
                    const auto id=ref.toString();
                    for(std::size_t i=0;i<textures.size();++i) if(textures[i].uuid==id) return int(i);
                    bool ok=false;const int index=id.toInt(&ok);
                    if(ok && index>=0 && index<int(textures.size())) return index;
                }
                warn("missing_texture_reference",ref.toVariant().toString());return -1;
            }
            void addNode(const Object& obj,bool group)
            {
                require(nodes.size()<MaxNodes,"Node count exceeds 10000");
                const QString id=obj.value("uuid").toString();
                require(!id.isEmpty() && id.size()<=256 && !nodes.contains(id),"Missing or duplicate node UUID");
                Node node;node.id=id;node.source=obj;node.group=group;
                node.name=obj.value("name").toString(group?"Group":"Element");
                node.part="bb_part_"+QString::number(nodes.size());node.timeline=prefix+"_"+node.part;
                node.origin=vector(obj.value("origin"));node.rotation=vector(obj.value("rotation"));
                node.visible=obj.value("visibility").toBool(true) && obj.value("export").toBool(true);
                node.scale=vector(obj.value("scale"),{1,1,1});
                if(obj.value("rescale").toBool())
                    for(unsigned axis=0;axis<3;++axis)
                    {
                        double factor=1;
                        for(unsigned other=0;other<3;++other) if(axis!=other)
                        {
                            double angle=std::fmod(std::abs(node.rotation[other]),90.);
                            angle=std::min(angle,90.-angle);factor/=std::cos(angle*Math::Pi/180);
                        }
                        node.scale[axis]*=factor;
                    }
                nodes.insert(id,node);
            }
            void hierarchy(const Array& list,const QString& parent={},unsigned depth=0)
            {
                require(depth<=96,"Hierarchy is too deep");
                for(const auto& value:list)
                {
                    const auto obj=value.toObject();
                    const QString id=value.isString()?value.toString():obj.value("uuid").toString();
                    if(!value.isString() && !nodes.contains(id) && version<QVersionNumber(5,0)) addNode(obj,true);
                    require(nodes.contains(id) && !seen.contains(id),"Missing, repeated or cyclic outliner reference");
                    seen.insert(id);nodes[id].parent=parent;
                    if(parent.isEmpty()) roots.append(id);else nodes[parent].children.append(id);
                    if(!value.isString()) hierarchy(obj.value("children").toArray(),id,depth+1);
                }
            }
            void loadNodes()
            {
                const auto elements=source.value("elements").toArray(source.value("cubes").toArray());
                for(const auto& element:elements){require(element.isObject(),"Invalid element");addNode(element.toObject(),false);}
                for(const auto& group:source.value("groups").toArray()){require(group.isObject(),"Invalid group");addNode(group.toObject(),true);}
                hierarchy(source.value("outliner").toArray());
                for(auto it=nodes.begin();it!=nodes.end();++it) if(!seen.contains(it.key()))
                {
                    roots.append(it.key());warn("unreferenced_node",it->name+": imported at scene root");
                }
            }
            Vec3 dataPoint(const Object& point,const QString& channel)
            {
                Vec3 v{};constexpr const char* names[3]={"x","y","z"};
                for(unsigned i=0;i<3;++i) v[i]=number(point.value(names[i]),channel=="scale"?1:0);
                if(version<QVersionNumber(5,0))
                {
                    if(channel=="position" || channel=="rotation") v[0]=-v[0];
                    if(channel=="rotation") v[1]=-v[1];
                }
                return v;
            }
            void loadAnimation(int index)
            {
                if(index<0) return;
                const auto animations=source.value("animations").toArray();
                require(index<animations.size(),"Animation index is out of range");
                clip=animations[index].toObject();duration=number(clip.value("length"));
                require(duration>=0,"Negative animation duration");
                const auto animators=clip.value("animators").toObject();
                for(auto it=animators.begin();it!=animators.end();++it)
                {
                    const auto animator=it.value().toObject();const QString id=it.key();
                    if(!nodes.contains(id)){warn("unsupported_animator",id+": effects, locators or unresolved target retained in source");continue;}
                    if(animator.value("rotation_global").toBool()) warn("global_rotation",nodes[id].name+": imported as local rotation");
                    if(animator.value("quaternion_interpolation").toBool()) warn("quaternion_interpolation",nodes[id].name+": Euler interpolation used");
                    QMap<QString,Array> grouped;
                    for(const auto& value:animator.value("keyframes").toArray())
                    {
                        require(++sourceKeys<=MaxKeys,"Source keyframe budget exceeded");
                        require(value.isObject(),"Invalid animation keyframe");const auto key=value.toObject();
                        grouped[key.value("channel").toString()].append(value);
                    }
                    for(auto channel=grouped.begin();channel!=grouped.end();++channel)
                    {
                        if(channel.key()!="position" && channel.key()!="rotation" && channel.key()!="scale")
                        {++skippedChannels;warn("unsupported_animation_channel",nodes[id].name+" / "+channel.key());continue;}
                        Track track;
                        try
                        {
                            for(const auto& value:channel.value())
                            {
                                const auto obj=value.toObject();Key key;key.time=number(obj.value("time"));
                                require(key.time>=0,"Negative keyframe time");
                                const auto points=obj.value("data_points").toArray();
                                require(!points.isEmpty() && points.size()<=2 && points[0].isObject() && points.last().isObject(),"Expected one or two numeric data points");
                                key.before=dataPoint(points[0].toObject(),channel.key());
                                key.after=dataPoint(points.last().toObject(),channel.key());key.split=points.size()>1;
                                key.interpolation=obj.value("interpolation").toString("linear");
                                require(key.interpolation=="linear" || key.interpolation=="step" || key.interpolation=="catmullrom" || key.interpolation=="bezier","Unsupported interpolation");
                                key.leftTime=vector(obj.value("bezier_left_time"),{-.1,-.1,-.1});key.rightTime=vector(obj.value("bezier_right_time"),{.1,.1,.1});
                                key.leftValue=vector(obj.value("bezier_left_value"));key.rightValue=vector(obj.value("bezier_right_value"));
                                if(version<QVersionNumber(5,0))
                                    for(unsigned axis=0;axis<3;++axis)
                                        if((axis==0 && (channel.key()=="position" || channel.key()=="rotation")) || (axis==1 && channel.key()=="rotation"))
                                        {key.leftValue[axis]=-key.leftValue[axis];key.rightValue[axis]=-key.rightValue[axis];}
                                duration=std::max(duration,key.time);track.push_back(key);
                            }
                            std::stable_sort(track.begin(),track.end(),[](const Key& a,const Key& b){return a.time<b.time;});
                            for(std::size_t i=1;i<track.size();++i) require(track[i-1].time!=track[i].time,"Duplicate keyframe time");
                            tracks[id][channel.key()]=std::move(track);++channels;
                        }
                        catch(const std::exception& error)
                        {++skippedChannels;warn("unsupported_animation_values",nodes[id].name+" / "+channel.key()+": "+QString::fromUtf8(error.what())+"; original channel preserved");}
                    }
                }
                double frames=duration*fps;
                require(std::isfinite(frames),"Animation exceeds 36000 destination frames");
                const double nearest=std::round(frames);
                const double arithmetic=8*std::numeric_limits<double>::epsilon()*std::max(1.,std::abs(frames));
                if(std::abs(frames-nearest)<=arithmetic) frames=nearest;
                require(std::ceil(frames)<=MaxFrames,"Animation exceeds 36000 destination frames");
                lastFrame=int(std::ceil(frames));
                if(clip.value("loop").toString()=="loop") warn("loop_cycle", "One animation cycle imported; repeat its keyframes to extend the loop");
                for(const auto& key:{"anim_time_update","blend_weight","start_delay","loop_delay"})
                    if(!clip.value(key).isUndefined() && !clip.value(key).toVariant().toString().isEmpty() && clip.value(key).toVariant().toString()!="0")
                        warn("animation_expression",QString(key)+": retained in source, not evaluated");
            }
            using Buckets=std::map<int,std::vector<Prisma::Corner>>;
            void face(Buckets& buckets,int texture,const std::vector<Vec3>& positions,const std::vector<std::array<double,2>>& uv,const QString& name)
            {
                if(texture==-2) return;
                require(positions.size()==uv.size() && positions.size()<=1024,"Invalid polygon corner count");
                if(positions.size()<3) return;
                std::vector<Prisma::Corner> corners;
                for(std::size_t i=0;i<positions.size();++i)
                    corners.push_back({positions[i][0],positions[i][1],positions[i][2],uv[i][0],uv[i][1]});
                const auto polygon=Prisma::GeometryDetail::triangulate(corners,0,corners.size(),work);
                if(polygon.state!=Prisma::GeometryDetail::PolygonState::Valid)
                {warn("skipped_polygon",name+": degenerate or self-intersecting face");return;}
                if(polygon.nonPlanar) warn("nonplanar_polygon",name+": triangulated nonplanar face");
                for(const auto& triangle:polygon.triangles)
                {
                    require(++triangles<=MaxTriangles,"Triangle budget exceeded");
                    const auto a=positions[triangle[0]],b=positions[triangle[1]],c=positions[triangle[2]];
                    const auto normal=Prisma::GeometryDetail::normalized(Prisma::GeometryDetail::cross(
                        Prisma::GeometryDetail::subtract(b,a),Prisma::GeometryDetail::subtract(c,a)));
                    for(unsigned corner:{0u,2u,1u})
                    {
                        auto vertex=corners[triangle[corner]];
                        vertex.normal=normal;buckets[texture].push_back(vertex);
                    }
                }
            }
            void cube(Node& node,Buckets& buckets)
            {
                const auto& obj=node.source;
                const auto from=vector(obj.value("from")),to=vector(obj.value("to"));
                const double inflate=number(obj.value("inflate"));
                const auto stretch=vector(obj.value("stretch"),{1,1,1});
                Vec3 lo{},hi{},size{};
                for(unsigned i=0;i<3;++i)
                {
                    require(to[i]>=from[i],"Inverted cube bounds");
                    const double center=(from[i]+to[i])*.5;
                    const double half=((to[i]-from[i])*.5+inflate)*stretch[i];
                    require(half>=0,"Inflation or stretch collapses cube bounds");
                    lo[i]=center-half-node.origin[i];hi[i]=center+half-node.origin[i];size[i]=to[i]-from[i];
                }
                const double x=lo[0],y=lo[1],z=lo[2],X=hi[0],Y=hi[1],Z=hi[2];
                // Ordered outward per-face corners: top-left, bottom-left, bottom-right, top-right
                const std::map<QString,std::vector<Vec3>> geometry={
                    {"east",{{X,Y,Z},{X,y,Z},{X,y,z},{X,Y,z}}},
                    {"west",{{x,Y,z},{x,y,z},{x,y,Z},{x,Y,Z}}},
                    {"up",{{x,Y,z},{x,Y,Z},{X,Y,Z},{X,Y,z}}},
                    {"down",{{x,y,Z},{x,y,z},{X,y,z},{X,y,Z}}},
                    {"south",{{x,Y,Z},{x,y,Z},{X,y,Z},{X,Y,Z}}},
                    {"north",{{X,Y,z},{X,y,z},{x,y,z},{x,Y,z}}}
                };
                std::map<QString,std::array<double,4>> box;
                const bool boxUV=obj.value("box_uv").toBool(source.value("meta").toObject().value("box_uv").toBool());
                if(boxUV)
                {
                    const auto offset=obj.value("uv_offset").toArray();
                    const double u=offset.size()>0?number(offset[0]):0,v=offset.size()>1?number(offset[1]):0;
                    // Native .bbmodel box UV follows the six-face unfolded cuboid
                    const double w=std::floor(size[0]+1e-6),h=std::floor(size[1]+1e-6),d=std::floor(size[2]+1e-6);
                    box={{"east",{u,v+d,u+d,v+d+h}},{"west",{u+d+w,v+d,u+2*d+w,v+d+h}},
                        {"up",{u+d+w,v+d,u+d,v}},{"down",{u+d+2*w,v,u+d+w,v+d}},
                        {"south",{u+2*d+w,v+d,u+2*d+2*w,v+d+h}},{"north",{u+d,v+d,u+d+w,v+d+h}}};
                    // Before 4.5, shade=false represented mirrored box UV in the project codec
                    const bool legacyMirror=version<QVersionNumber(4,5) && source.value("meta").toObject().value("box_uv").toBool() &&
                        obj.value("shade").isBool() && !obj.value("shade").toBool();
                    if(obj.value("mirror_uv").toBool() || legacyMirror)
                    {
                        for(auto& entry:box) std::swap(entry.second[0],entry.second[2]);
                        std::swap(box["east"],box["west"]);
                    }
                }
                const auto faces=obj.value("faces").toObject();
                for(const auto& entry:geometry)
                {
                    const auto f=faces.value(entry.first).toObject();
                    if(!faces.contains(entry.first) && !boxUV) continue;
                    std::array<double,4> rect{};
                    if(boxUV) rect=box.at(entry.first);
                    else
                    {
                        const auto coords=f.value("uv").toArray();require(coords.size()==4,"Missing cube face UV rectangle");
                        for(unsigned i=0;i<4;++i) rect[i]=number(coords[int(i)]);
                    }
                    std::vector<std::array<double,2>> uv={{rect[0],rect[1]},{rect[0],rect[3]},{rect[2],rect[3]},{rect[2],rect[1]}};
                    const double degrees=number(f.value("rotation"));
                    require(std::fmod(degrees,90.)==0,"Cube face UV rotation must be a multiple of 90 degrees");
                    const int turns=(int(degrees/90)%4+4)%4;
                    std::rotate(uv.begin(),uv.begin()+turns,uv.end());
                    face(buckets,textureIndex(f),entry.second,uv,node.name);
                }
            }
            void mesh(Node& node,Buckets& buckets)
            {
                const auto points=node.source.value("vertices").toObject();
                require(points.size()<=750000,"Mesh vertex budget exceeded");
                const auto faces=node.source.value("faces").toObject();
                require(faces.size()<=MaxTriangles,"Mesh face budget exceeded");
                for(auto it=faces.begin();it!=faces.end();++it)
                {
                    const auto f=it.value().toObject();const auto indices=f.value("vertices").toArray();
                    const int texture=textureIndex(f);if(texture==-2) continue;
                    require(indices.size()<=1024,"Polygon has too many vertices");
                    std::vector<Vec3> positions;std::vector<std::array<double,2>> uv;
                    const auto uvMap=f.value("uv").toObject();
                    for(const auto& index:indices)
                    {
                        const auto id=index.toString();require(points.contains(id),"Missing mesh vertex reference");
                        positions.push_back(vector(points.value(id)));
                        const auto coords=uvMap.value(id).toArray();require(coords.size()==2,"Missing mesh corner UV");
                        uv.push_back({number(coords[0]),number(coords[1])});
                    }
                    face(buckets,texture,positions,uv,node.name);
                }
            }
            void geometry(Node& node)
            {
                if(node.group) return;
                const QString type=node.source.value("type").toString("cube");
                Buckets buckets;
                if(type=="cube") cube(node,buckets);
                else if(type=="mesh") mesh(node,buckets);
                else {warn("unsupported_element",node.name+" / "+type+": transform imported without geometry");return;}
                for(const auto& entry:buckets)
                {
                    const Texture& texture=entry.first<0?white:textures.at(std::size_t(entry.first));
                    const double dimension=std::max(texture.width,texture.height);
                    Array vertices,normals;Vec3 lo{1e30,1e30,1e30},hi{-1e30,-1e30,-1e30};
                    for(const auto& c:entry.second)
                    {
                        const auto point=Math::nativeVector({c.x,c.y,c.z}),normal=Math::nativeVector(c.normal);
                        for(unsigned i=0;i<3;++i){lo[i]=std::min(lo[i],point[i]);hi[i]=std::max(hi[i],point[i]);}
                        vertices.append(Array{point[0],point[1],point[2],c.u/texture.uvWidth*texture.width/dimension,c.v/texture.uvHeight*texture.height/dimension});
                        normals.append(array(normal));
                    }
                    node.shapes.append(Object{{"type","motionforge_mesh"},{"from",array(lo)},{"to",array(hi)},
                        {"uv",Array{0,0}},{"texture",texture.file},{"texture_size",Array{texture.width,texture.height}},
                        {"vertices",vertices},{"normals",normals},{"bend",false}});
                }
            }
            Object part(const QString& id)
            {
                const auto& node=nodes[id];Array children;
                for(const auto& child:node.children) children.append(part(child));
                return {{"name",node.part},{"position",Array{0,0,0}},{"rotation",Array{0,0,0}},
                    {"scale",Array{1,1,1}},{"show_position",true},{"shapes",node.shapes},{"parts",children}};
            }
            Object values(const Node& node,double time,Vec3* previousRotation=nullptr)
            {
                Vec3 p=node.origin,r=node.rotation,s=node.scale;
                if(!node.parent.isEmpty()) for(unsigned i=0;i<3;++i) p[i]-=nodes[node.parent].origin[i];
                const auto found=tracks.find(node.id);
                if(found!=tracks.end())
                    for(const auto& entry:found->second)
                    {
                        const auto value=sample(entry.second,time,entry.first=="scale"?Vec3{1,1,1}:Vec3{0,0,0});
                        for(unsigned i=0;i<3;++i)
                        {
                            if(entry.first=="position") p[i]+=value[i];
                            if(entry.first=="rotation") r[i]+=value[i];
                            if(entry.first=="scale") s[i]*=value[i];
                        }
                    }
                p=Math::nativeVector(p);r=Math::nativeEuler(r,xyz);s=Math::nativeVector(s);
                if(previousRotation)
                {
                    for(unsigned i=0;i<3;++i) r[i]+=360*std::round(((*previousRotation)[i]-r[i])/360);
                    *previousRotation=r;
                }
                for(const auto* v:{&p,&r,&s}) for(double component:*v)
                    require(std::isfinite(component) && std::abs(component)<=16000000,"Converted transform exceeds native range");
                return {{"POS_X",p[0]},{"POS_Y",p[1]},{"POS_Z",p[2]},
                    {"ROT_X",r[0]},{"ROT_Y",r[1]},{"ROT_Z",r[2]},
                    {"SCA_X",s[0]},{"SCA_Y",s[1]},{"SCA_Z",s[2]},{"VISIBLE",node.visible}};
            }
            QString finish()
            {
                loadTextures();loadNodes();
                for(auto it=nodes.begin();it!=nodes.end();++it) geometry(it.value());
                require(triangles>0,"No supported visible cube or mesh faces found");
                const QString model=prefix+".mimodel",resource=prefix+"_resource",temp=prefix+"_template",root=prefix+"_root";
                Array parts,timelines,partIds;
                for(const auto& id:roots) parts.append(part(id));
                const QString name=QFileInfo(filename).completeBaseName();
                write(path(model),Object{{"name",name},{"texture",white.file},{"texture_size",Array{1,1}},{"parts",parts}});
                for(auto it=nodes.begin();it!=nodes.end();++it)
                {
                    const auto& node=it.value();partIds.append(node.timeline);
                    const Object defaults=values(node,0);
                    Object frames;
                    if(tracks.count(node.id))
                    {
                        require(destinationKeys+lastFrame+1<=MaxKeys,"Destination keyframe budget exceeded");
                        Vec3 previous{defaults.value("ROT_X").toDouble(),defaults.value("ROT_Y").toDouble(),defaults.value("ROT_Z").toDouble()};
                        for(int frame=0;frame<=lastFrame;++frame)
                        {
                            auto state=values(node,frame/fps,&previous);state.insert("TRANSITION","linear");
                            frames.insert(QString::number(frame),state);++destinationKeys;
                        }
                    }
                    timelines.append(Object{{"id",node.timeline},{"name",node.name},{"type","model_part"},
                        {"parent",node.parent.isEmpty()?root:nodes[node.parent].timeline},{"has_temp",true},{"temp",temp},
                        {"part_of",root},{"model_part_name",node.part},{"default_values",defaults},
                        {"scale_resize",false},{"scale_local",true},{"rot_point_custom",true},{"rot_point",Array{0,0,0}},
                        {"animated",!frames.isEmpty()},{"keyframes",frames},{"blockbench_uuid",node.id}});
                }
                timelines.prepend(Object{{"id",root},{"name",name+(clip.isEmpty()?"":" / "+clip.value("name").toString())},
                    {"type","model"},{"temp",temp},{"has_temp",true},{"parts",partIds},{"default_values",Object{}},
                    {"scale_resize",false},{"scale_local",true},{"rot_point_custom",true},{"rot_point",Array{0,0,0}},
                    {"animated",lastFrame>0},{"keyframes",lastFrame>0?Object{{"0",Object{}},{QString::number(lastFrame),Object{}}}:Object{}}});
                const QString result=path(prefix+".miobject");
                write(result,Object{{"format",36},{"created_with","MotionForge Blockbench importer"},
                    {"resources",Array{Object{{"id",resource},{"type","model"},{"filename",model}}}},
                    {"templates",Array{Object{{"id",temp},{"name",name},{"type","model"},{"model",resource},
                        {"model_tex",Value::Null},{"model_tex_material",Value::Null},{"model_tex_normal",Value::Null}}}},
                    {"timelines",timelines},{"blockbench_import",Object{{"schema",1},{"report","blockbench-import-report.json"}}}});
                write(path("blockbench-import-report.json"),Object{{"schema",1},{"conversionPrepared",true},{"sceneImported",false},
                    {"source",QFileInfo(filename).fileName()},{"formatVersion",version.toString()},{"modelFormat",modelFormat},
                    {"nodes",nodes.size()},{"triangles",triangles},{"textures",int(textures.size())},
                    {"sourceKeys",sourceKeys},{"mappedAnimationChannels",channels},{"unmappedAnimationChannels",skippedChannels},
                    {"destinationKeyframes",destinationKeys},{"destinationFps",fps},{"destinationEndFrame",lastFrame},
                    {"selectedAnimation",clip.value("name")},{"warnings",warnings}});
                return result;
            }
        };
    }
    QStringList animationNames(const QString& filename)
    {
        QStringList result;
        const auto source=read(filename);
        for(const auto& animation:source.value("animations").toArray()) result.append(animation.toObject().value("name").toString("Unnamed animation"));
        return result;
    }
    QString convertFile(const QString& filename,const QString& parent,double targetFps,int clipIndex)
    {
        QString output;
        try
        {
            require(std::isfinite(targetFps) && targetFps>=1 && targetFps<=240,"Destination FPS must be between 1 and 240");
            Builder builder;builder.source=read(filename);builder.filename=filename;
            builder.sourceRoot=QFileInfo(filename).canonicalPath();builder.fps=targetFps;
            const auto meta=builder.source.value("meta").toObject();
            builder.version=QVersionNumber::fromString(meta.value("format_version").toString(meta.value("format").toString()));
            builder.modelFormat=meta.value("model_format").toString();
            // Built-in Blockbench formats use ZYX unless their format explicitly requests XYZ
            builder.xyz=meta.value("euler_order").toString()=="XYZ";
            require(QDir(parent).exists(),"Destination folder does not exist");
            builder.prefix="blockbench_"+QUuid::createUuid().toString(QUuid::WithoutBraces).remove('-');
            const QString candidate=QDir(parent).filePath(builder.prefix);
            require(!QFileInfo::exists(candidate) && QDir().mkdir(candidate),"Cannot create unique import folder");
            output=candidate;
            builder.output=output;
            require(QFile::copy(filename,builder.path("source.bbmodel")),"Cannot preserve original source");
            // Build the target map before resolving animation UUIDs
            builder.loadNodes();builder.loadAnimation(clipIndex);
            builder.nodes.clear();builder.roots.clear();builder.seen.clear();
            return builder.finish();
        }
        catch(const std::exception& error)
        {
            if(!output.isEmpty()) QDir(output).removeRecursively();
            return "Blockbench import failed: "+QString::fromUtf8(error.what());
        }
    }
}

