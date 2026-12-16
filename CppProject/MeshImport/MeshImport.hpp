#pragma once

#include "MeshImportCore.hpp"
#include <QBuffer>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QImage>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QMatrix4x4>
#include <QQuaternion>
#include <QSaveFile>
#include <QSet>
#include <QStringList>
#include <QTemporaryDir>
#include <QUrl>
#include <QUuid>
#include <QVector3D>

namespace MotionForge::MeshImport
{
    inline QString qstr(const std::string& s){return QString::fromUtf8(s.data(),static_cast<int>(s.size()));}
    inline std::string_view view(const QByteArray& a){return {a.constData(),static_cast<size_t>(a.size())};}
    inline size_t integer(const QJsonValue& v,size_t maximum,const char* error)
    {
        const double d=v.toDouble(-1);
        require(v.isDouble()&&std::isfinite(d)&&d>=0&&d<=double(maximum)&&std::floor(d)==d,error);
        return static_cast<size_t>(d);
    }
    inline size_t optionalInt(const QJsonObject& o,const char* key,size_t def,size_t maximum)
    {const auto v=o.value(key);return v.isUndefined()?def:integer(v,maximum,"Invalid GLB integer property");}
    inline double scalar(const QJsonObject& o,const char* key,double fallback)
    {const auto v=o.value(key);if(v.isUndefined())return fallback;require(v.isDouble(),"Invalid material number");return finite(v.toDouble());}
    inline QJsonObject objectAt(const QJsonArray& a,size_t i)
    {require(i<static_cast<size_t>(a.size())&&a[static_cast<int>(i)].isObject(),"Invalid GLB reference");return a[static_cast<int>(i)].toObject();}
    inline QJsonObject ref(const QJsonArray& a,const QJsonValue& i)
    {return objectAt(a,integer(i,MaxVertices,"Invalid GLB reference"));}
    inline QByteArray readBounded(const QString& path,size_t limit=MaxFileBytes)
    {
        QFile file(path);require(file.open(QIODevice::ReadOnly),"Cannot open mesh resource");
        require(file.size()>=0&&static_cast<quint64>(file.size())<=limit,"Mesh resource exceeds size limit");
        const auto data=file.readAll();require(data.size()==file.size(),"Incomplete mesh resource read");return data;
    }
    inline QString localPath(const QString& root,const QString& directory,QString reference)
    {
        reference=QDir::fromNativeSeparators(reference.trimmed());
        if(reference.startsWith('"')&&reference.endsWith('"'))reference=reference.mid(1,reference.size()-2);
        if(reference.isEmpty()||reference.contains(QChar(0))||reference.contains(':')||QDir::isAbsolutePath(reference))return {};
        const auto canonical=QFileInfo(QDir(directory).filePath(reference)).canonicalFilePath();
        if(canonical.isEmpty()||!QFileInfo(canonical).isFile())return {};
        const auto relative=QDir(root).relativeFilePath(canonical);
        if(relative==".."||relative.startsWith("../")||QDir::isAbsolutePath(relative))return {};
        return canonical;
    }
    inline void writeJson(const QString& path,const QJsonObject& object)
    {
        QSaveFile file(path);require(file.open(QIODevice::WriteOnly),"Cannot create native mesh JSON");
        const auto contents=QJsonDocument(object).toJson(QJsonDocument::Compact);
        require(file.write(contents)==contents.size()&&file.commit(),"Cannot save native mesh JSON");
    }
    inline QJsonArray vec(const V3& v){return {v[0],v[1],v[2]};}
    inline V3 native(const V3& p,double factor=16.){return {finite(p[0]*factor),finite(p[2]*factor),finite(p[1]*factor)};}
    inline double clamp01(double x){return std::clamp(x,0.,1.);}
    struct Material
    {
        QString name;QImage color,normal,roughMap,metalMap,emissiveMap,opacityMap,pbr;
        V3 rgb{1,1,1};double alpha=1,roughness=.5,metallic=0,emissive=0,normalStrength=1;
        bool doubleSided=false,blend=false,mask=false,opaque=false;
        V2 scale{1,1},offset{0,0};
    };
    struct Result {QString path;QStringList warnings;};
    class Converter
    {
        QString root,source,output,prefix;
        size_t imagePixels=0,generatedPixels=0,bumpPixels=0,maskPixels=0,resourceBytes=0,triangles=0;
        QHash<QString,QImage> imageCache;
        QHash<QString,Material> materials;
        QStringList warnings;
        QJsonArray resources;
        int savedImages=0;
        void warn(const QString& s){if(warnings.size()<64&&!warnings.contains(s))warnings.append(s);}
        QByteArray resource(const QString& path,size_t limit=MaxFileBytes)
        {
            const auto data=readBounded(path,limit);
            require(static_cast<size_t>(data.size())<=2*MaxFileBytes-resourceBytes,"Combined mesh resources exceed budget");
            resourceBytes+=static_cast<size_t>(data.size());return data;
        }
        QImage decode(const QByteArray& bytes,const QString& label)
        {
            if(bytes.isEmpty())return {};
            QBuffer buffer;buffer.setData(bytes);buffer.open(QIODevice::ReadOnly);
            QImageReader reader(&buffer);reader.setDecideFormatFromContent(true);
            const auto size=reader.size();
            const auto pixels=quint64(std::max(0,size.width()))*quint64(std::max(0,size.height()));
            if(!size.isValid()||size.width()>8192||size.height()>8192||pixels>16777216||pixels>67108864-imagePixels)
            {warn("Unsupported or oversized texture: "+label);return {};}
            auto image=reader.read().convertToFormat(QImage::Format_RGBA8888);
            if(image.isNull()){warn("Could not decode texture: "+label);return {};}
            require(image.size()==size,"Texture dimensions changed during decode");imagePixels+=static_cast<size_t>(pixels);return image;
        }
        QImage localImage(const QString& directory,const QString& reference)
        {
            const auto path=localPath(root,directory,reference);
            if(path.isEmpty()){warn("Texture missing or outside source folder: "+reference);return {};}
            if(imageCache.contains(path))return imageCache.value(path);
            auto image=decode(resource(path,64*1024*1024),QFileInfo(path).fileName());imageCache.insert(path,image);return image;
        }
        // MTL texture options: preserve common offset/scale/bump settings.
        QString mapPath(std::istringstream& in, Material& m,bool diffuse)
        {
            std::vector<std::string> tokens;std::string token;while(in>>token)tokens.push_back(token);
            size_t i=0;
            auto numeric=[](const std::string& t,double& v){try{size_t n;v=std::stod(t,&n);return n==t.size()&&std::isfinite(v);}catch(...){return false;}};
            while(i<tokens.size()&&tokens[i].size()>1&&tokens[i][0]=='-')
            {
                const auto option=tokens[i++];
                if(option=="-s"||option=="-o"||option=="-t")
                {
                    double a[3]={option=="-s"?1.:0.,option=="-s"?1.:0.,0.};size_t n=0;
                    while(i<tokens.size()&&n<3&&numeric(tokens[i],a[n])){finite(a[n]);++n;++i;}
                    if(!n){warn("Invalid MTL texture option");return {};}
                    if(diffuse&&option=="-s")m.scale={a[0],a[1]};
                    if(diffuse&&option=="-o")m.offset={a[0],a[1]};
                }
                else if(option=="-bm")
                {double v=1.;if(i>=tokens.size()||!numeric(tokens[i++],v))return {};m.normalStrength=std::clamp(v,0.,20.);}
                else if(option=="-mm"){if(i+2>tokens.size())return {};i+=2;}
                else if(option=="-blendu"||option=="-blendv"||option=="-clamp"||option=="-imfchan"||option=="-type"||option=="-texres"||option=="-cc"){if(i>=tokens.size())return {};++i;}
                else {warn("Unsupported MTL texture option: "+qstr(option));return {};}
            }
            std::string p;for(;i<tokens.size();++i){if(!p.empty())p+=" ";p+=tokens[i];}return qstr(p);
        }
        QImage heightNormal(const QImage& src,double amount)
        {
            if(src.isNull())return {};
            const auto pixels=static_cast<size_t>(src.width())*static_cast<size_t>(src.height());
            require(pixels<=67108864-bumpPixels,"Generated bump textures exceed budget");bumpPixels+=pixels;
            QImage img(src.size(),QImage::Format_RGBA8888);
            auto sample=[&](int x,int y){return qGray(src.pixel(std::clamp(x,0,src.width()-1),std::clamp(y,0,src.height()-1)))/255.;};
            for(int y=0;y<src.height();++y)for(int x=0;x<src.width();++x){
                auto n=unit({(sample(x-1,y)-sample(x+1,y))*amount,(sample(x,y+1)-sample(x,y-1))*amount,1});
                img.setPixelColor(x,y,QColor::fromRgbF(n[0]*.5+.5,n[1]*.5+.5,n[2]*.5+.5,1));}
            return img;
        }
        void loadMtl(const QString& path)
        {
            const auto bytes=resource(path,8*1024*1024);std::istringstream input{std::string(view(bytes))};std::string line;
            Material* m=nullptr;const auto directory=QFileInfo(path).absolutePath();
            while(std::getline(input,line))
            {
                auto in=row(line);std::string op;in>>op;
                if(op=="newmtl")
                {
                    const auto name=qstr(rest(in));if(name.isEmpty())continue;
                    require(materials.size()<static_cast<int>(MaxGroups)||materials.contains(name),"MTL material budget exceeded");
                    Material next;next.name=name;materials.insert(name,next);m=&materials[name];
                }
                else if(m)
                {
                    if(op=="Kd")m->rgb={clamp01(number(in)),clamp01(number(in)),clamp01(number(in))};
                    else if(op=="d"){m->alpha=clamp01(number(in));m->blend=m->alpha<1;}
                    else if(op=="Tr"){m->alpha=1-clamp01(number(in));m->blend=m->alpha<1;}
                    else if(op=="Ns"){m->roughness=std::sqrt(2./(std::max(0.,number(in))+2.));}
                    else if(op=="Pr")m->roughness=clamp01(number(in));
                    else if(op=="Pm")m->metallic=clamp01(number(in));
                    else if(op=="Ke"){const V3 rgb{number(in),number(in),number(in)};m->emissive=clamp01(std::max({rgb[0],rgb[1],rgb[2]}));}
                    else if(op=="map_Kd"||op=="map_d"||op=="norm"||op=="map_normal"||op=="map_Bump"||op=="map_bump"||op=="bump"||op=="map_Pr"||op=="map_Pm"||op=="map_Ke")
                    {
                        const auto name=mapPath(in,*m,op=="map_Kd");if(name.isEmpty())continue;
                        auto image=localImage(directory,name);
                        if(op=="map_Kd")m->color=image;
                        else if(op=="map_d"){m->opacityMap=image;m->blend=true;}
                        else if(op=="norm"||op=="map_normal")m->normal=image;
                        else if(op=="map_Bump"||op=="map_bump"||op=="bump")
                        {m->normal=heightNormal(image,m->normalStrength);m->normalStrength=1;}
                        else if(op=="map_Pr")m->roughMap=image;
                        else if(op=="map_Pm")m->metalMap=image;
                        else if(op=="map_Ke"){m->emissiveMap=image;if(m->emissive==0)m->emissive=1;}
                    }
                }
            }
        }
        void obj(std::vector<Group>& groups,const QByteArray& bytes)
        {
            auto parsed=parseObj(view(bytes));groups=std::move(parsed.groups);
            QSet<QString> used;
            for(const auto& entry:parsed.libraries)
            {
                const auto name=qstr(entry);auto path=localPath(root,root,name);
                if(!path.isEmpty()){if(!used.contains(path)){loadMtl(path);used.insert(path);}continue;}
                // OBJ permits a list of material libraries as well as names containing spaces.
                std::istringstream list(entry);std::string piece;bool loaded=false;
                while(list>>piece){path=localPath(root,root,qstr(piece));if(!path.isEmpty()){loaded=true;if(!used.contains(path)){loadMtl(path);used.insert(path);}}}
                if(!loaded)warn("MTL file missing or outside source directory: "+name);
            }
            for(auto& g:groups)if(!g.material.empty()&&!materials.contains(qstr(g.material)))warn("Missing OBJ material: "+qstr(g.material));
        }
        QJsonObject gltf;QList<QByteArray> buffers;QHash<int,QImage> gltfImages;
        QByteArray uri(const QString& value)
        {
            if(value.startsWith("data:"))
            {
                const auto comma=value.indexOf(',');require(comma>0&&value.left(comma).endsWith(";base64")&&value.size()<=MaxFileBytes,"Unsupported GLB data URI");
                const auto data=QByteArray::fromBase64(value.mid(comma+1).toLatin1(),QByteArray::AbortOnBase64DecodingErrors);
                require(!data.isEmpty(),"Malformed GLB data URI");
                require(static_cast<size_t>(data.size())<=2*MaxFileBytes-resourceBytes,"Combined GLB resource budget exceeded");resourceBytes+=static_cast<size_t>(data.size());return data;
            }
            const auto path=localPath(root,root,QUrl::fromPercentEncoding(value.toUtf8()));require(!path.isEmpty(),"GLB external resource missing or outside source directory");return resource(path);
        }
        std::string_view bufferView(const QJsonValue& index)
        {
            const auto b=ref(gltf.value("bufferViews").toArray(),index);
            const auto n=integer(b.value("buffer"),MaxVertices,"Invalid GLB buffer");
            require(n<static_cast<size_t>(buffers.size()),"GLB buffer missing");
            const auto data=view(buffers[static_cast<int>(n)]);
            const auto off=optionalInt(b,"byteOffset",0,MaxFileBytes),len=integer(b.value("byteLength"),MaxFileBytes,"Invalid GLB buffer view length");
            require(off<=data.size()&&len<=data.size()-off,"GLB buffer view out of range");return data.substr(off,len);
        }
        Accessor accessor(const QJsonValue& index,size_t components)
        {
            const auto a=ref(gltf.value("accessors").toArray(),index);require(!a.contains("sparse"),"Sparse GLB accessors are not supported");
            const auto type=a.value("type").toString();
            require((components==1&&type=="SCALAR")||(components==2&&type=="VEC2")||(components==3&&type=="VEC3")||(components==4&&type=="VEC4"),"GLB accessor dimension mismatch");
            const auto bv=ref(gltf.value("bufferViews").toArray(),a.value("bufferView"));
            Accessor result;result.data=bufferView(a.value("bufferView"));result.components=components;
            result.count=integer(a.value("count"),MaxVertices,"Invalid GLB accessor count");
            result.type=static_cast<int>(integer(a.value("componentType"),65535,"Invalid GLB component type"));
            result.stride=optionalInt(bv,"byteStride",componentSize(result.type)*components,252);
            result.offset=optionalInt(a,"byteOffset",0,MaxFileBytes);result.normalized=a.value("normalized").toBool();result.validate();return result;
        }
        QImage gltfImage(const QJsonValue& info)
        {
            if(!info.isObject())return {};
            const auto t=info.toObject();
            require(optionalInt(t,"texCoord",0,16)==0,"Only glTF TEXCOORD_0 texture sets are supported");
            require(!t.value("extensions").toObject().contains("KHR_texture_transform"),"GLB texture transforms are not supported");
            const auto texture=ref(gltf.value("textures").toArray(),t.value("index"));
            const int i=static_cast<int>(integer(texture.value("source"),MaxGroups,"GLB texture image missing"));
            if(gltfImages.contains(i))return gltfImages.value(i);
            const auto image=objectAt(gltf.value("images").toArray(),static_cast<size_t>(i));QByteArray data;
            if(image.contains("bufferView")){const auto b=bufferView(image.value("bufferView"));data=QByteArray(b.data(),static_cast<int>(b.size()));}
            else if(image.value("uri").isString())data=uri(image.value("uri").toString());
            else throw std::runtime_error("GLB image has no data");
            auto result=decode(data,"GLB image "+QString::number(i));gltfImages.insert(i,result);return result;
        }
        void gltfMaterial(const QString& key,const QJsonObject& o)
        {
            Material m;m.name=o.value("name").toString(key);const auto p=o.value("pbrMetallicRoughness").toObject();
            const auto color=p.value("baseColorFactor").toArray();
            if(!color.isEmpty()){require(color.size()==4,"Invalid GLB base color factor");for(int i=0;i<3;++i)m.rgb[size_t(i)]=clamp01(finite(color[i].toDouble()));m.alpha=clamp01(finite(color[3].toDouble()));}
            m.color=gltfImage(p.value("baseColorTexture"));m.pbr=gltfImage(p.value("metallicRoughnessTexture"));
            m.roughness=clamp01(scalar(p,"roughnessFactor",1));m.metallic=clamp01(scalar(p,"metallicFactor",1));
            m.normal=gltfImage(o.value("normalTexture"));m.normalStrength=std::clamp(scalar(o.value("normalTexture").toObject(),"scale",1),0.,20.);
            m.emissiveMap=gltfImage(o.value("emissiveTexture"));
            const auto e=o.value("emissiveFactor").toArray();if(!e.isEmpty()){require(e.size()==3,"Invalid GLB emissive factor");m.emissive=clamp01(std::max({e[0].toDouble(),e[1].toDouble(),e[2].toDouble()}));}
            m.doubleSided=o.value("doubleSided").toBool();const auto alpha=o.value("alphaMode").toString("OPAQUE");
            m.opaque=alpha=="OPAQUE";m.blend=alpha=="BLEND";m.mask=alpha=="MASK";if(m.opaque)m.alpha=1;
            if(m.mask){const auto cutoff=clamp01(scalar(o,"alphaCutoff",.5));if(!m.color.isNull()){const auto pixels=static_cast<size_t>(m.color.width())*static_cast<size_t>(m.color.height());require(pixels<=67108864-maskPixels,"Generated alpha masks exceed budget");maskPixels+=pixels;for(int y=0;y<m.color.height();++y)for(int x=0;x<m.color.width();++x){auto c=m.color.pixelColor(x,y);c.setAlpha(c.alphaF()*m.alpha>=cutoff?255:0);m.color.setPixelColor(x,y,c);}m.alpha=1;}else m.alpha=m.alpha>=cutoff?1:0;}
            if(o.contains("occlusionTexture"))warn("GLB ambient occlusion texture is not separately rendered by MotionForge.");
            if(!o.value("extensions").toObject().isEmpty())warn("Optional GLB material extensions are not imported.");
            materials.insert(key,m);
        }
        static QMatrix4x4 localMatrix(const QJsonObject& o)
        {
            QMatrix4x4 m;const auto matrix=o.value("matrix").toArray();
            if(!matrix.isEmpty()){require(matrix.size()==16,"Invalid node matrix");for(int r=0;r<4;++r)for(int c=0;c<4;++c)m(r,c)=float(finite(matrix[c*4+r].toDouble()));}
            else
            {
                const auto t=o.value("translation").toArray(),r=o.value("rotation").toArray(),s=o.value("scale").toArray();
                if(!t.isEmpty()){require(t.size()==3,"Invalid node translation");m.translate(float(finite(t[0].toDouble())),float(finite(t[1].toDouble())),float(finite(t[2].toDouble())));}
                if(!r.isEmpty()){require(r.size()==4,"Invalid node rotation");const QQuaternion q{float(finite(r[3].toDouble())),float(finite(r[0].toDouble())),float(finite(r[1].toDouble())),float(finite(r[2].toDouble()))};require(q.lengthSquared()>1e-10f,"Invalid node quaternion");m.rotate(q.normalized());}
                if(!s.isEmpty()){require(s.size()==3,"Invalid node scale");m.scale(float(finite(s[0].toDouble())),float(finite(s[1].toDouble())),float(finite(s[2].toDouble())));}
            }
            return m;
        }
        void gltfMesh(std::vector<Group>& groups,const QJsonObject& mesh,const QString& name,const QMatrix4x4& world)
        {
            const auto primitives=mesh.value("primitives").toArray();const auto normalMatrix=world.normalMatrix();const bool reflected=world.determinant()<0;
            for(const auto& primitive:primitives)
            {
                require(groups.size()<MaxGroups,"GLB mesh group budget exceeded");const auto o=primitive.toObject(),a=o.value("attributes").toObject();
                const auto positions=accessor(a.value("POSITION"),3);require(positions.type==5126,"GLB POSITION must be float");
                Accessor normals,uv;const bool hasNormals=a.contains("NORMAL"),hasUV=a.contains("TEXCOORD_0");
                if(hasNormals){normals=accessor(a.value("NORMAL"),3);require(normals.count==positions.count,"GLB normal count mismatch");}
                if(hasUV){uv=accessor(a.value("TEXCOORD_0"),2);require(uv.count==positions.count,"GLB UV count mismatch");}
                std::vector<size_t> indices;
                if(o.contains("indices")){const auto ids=accessor(o.value("indices"),1);require(!ids.normalized&&(ids.type==5121||ids.type==5123||ids.type==5125),"Invalid GLB index type");indices.reserve(ids.count);for(size_t i=0;i<ids.count;++i){const auto index=static_cast<size_t>(ids.get(i,0));require(index<positions.count,"GLB index exceeds vertices");indices.push_back(index);}}
                else{indices.reserve(positions.count);for(size_t i=0;i<positions.count;++i)indices.push_back(i);}
                const auto tris=gltfTriangles(indices,static_cast<int>(optionalInt(o,"mode",4,6)));
                require(tris.size()<=MaxTriangles-triangles,"GLB triangle budget exceeded");triangles+=tris.size();
                QString key;if(o.contains("material")){const auto mi=integer(o.value("material"),MaxGroups,"Invalid GLB material");key=QString::number(static_cast<int>(mi));if(!materials.contains(key))gltfMaterial(key,objectAt(gltf.value("materials").toArray(),mi));}
                Group g{name.toStdString(),key.toStdString(),{}};g.corners.reserve(tris.size()*3);
                for(auto tri:tris)
                {
                    if(reflected)std::swap(tri[1],tri[2]);
                    if(tri[0]==tri[1]||tri[0]==tri[2]||tri[1]==tri[2])continue;
                    std::array<Corner,3> corners;
                    for(size_t j=0;j<3;++j)
                    {
                        const auto i=tri[j];const QVector3D p(float(positions.get(i,0)),float(positions.get(i,1)),float(positions.get(i,2)));
                        const auto transformed=world.map(p);auto& c=corners[j];c.p={finite(transformed.x()),finite(transformed.y()),finite(transformed.z())};
                        if(hasUV)c.uv={uv.get(i,0),uv.get(i,1)};
                        if(hasNormals){V3 n{};for(int r=0;r<3;++r)for(int k=0;k<3;++k)n[size_t(r)]+=normalMatrix(r,k)*normals.get(i,size_t(k));c.normal=unit(n);c.hasNormal=true;}
                    }
                    const auto face=cross(sub(corners[1].p,corners[0].p),sub(corners[2].p,corners[0].p));if(dot(face,face)<1e-24)continue;
                    for(auto& c:corners){if(!c.hasNormal)c.normal=unit(face);g.corners.push_back(c);}
                }
                if(a.contains("COLOR_0"))warn("GLB vertex color attribute is not imported; base color material remains editable.");
                if(o.contains("targets"))warn("GLB morph targets are not imported; base mesh is used.");
                if(!g.corners.empty())groups.push_back(std::move(g));
            }
        }
        void node(std::vector<Group>& groups,size_t i,const QMatrix4x4& parent,QSet<size_t>& active,size_t depth,size_t& visited)
        {
            require(depth<=96&&visited++<MaxGroups&&!active.contains(i),"GLB scene has a cycle or exceeds node budget");
            active.insert(i);const auto n=objectAt(gltf.value("nodes").toArray(),i);const auto world=parent*localMatrix(n);
            if(n.contains("skin"))warn("GLB skinning is not imported; bind-pose geometry is editable.");
            if(n.contains("mesh"))gltfMesh(groups,ref(gltf.value("meshes").toArray(),n.value("mesh")),n.value("name").toString("Mesh "+QString::number(static_cast<int>(i+1))),world);
            for(const auto& child:n.value("children").toArray())node(groups,integer(child,MaxVertices,"Invalid GLB child"),world,active,depth+1,visited);
            active.remove(i);
        }
        void glb(std::vector<Group>& groups,const QByteArray& bytes)
        {
            const auto chunks=glbChunks(view(bytes));QJsonParseError error;
            const auto doc=QJsonDocument::fromJson(QByteArray(chunks.json.data(),static_cast<int>(chunks.json.size())),&error);
            require(error.error==QJsonParseError::NoError&&doc.isObject(),"Invalid GLB JSON");
            gltf=doc.object();Material defaults;defaults.roughness=1;defaults.metallic=1;defaults.opaque=true;materials.insert("",defaults);require(gltf.value("asset").toObject().value("version").toString()=="2.0","Only glTF 2.0 is supported");
            require(gltf.value("extensionsRequired").toArray().isEmpty(),"GLB requires an unsupported extension (for example Draco compression)");
            const auto list=gltf.value("buffers").toArray();require(list.size()<=128,"Too many GLB buffers");
            for(int i=0;i<list.size();++i)
            {
                const auto o=list[i].toObject();QByteArray data;
                if(o.value("uri").isString())data=uri(o.value("uri").toString());
                else{require(i==0&&!chunks.bin.empty(),"GLB BIN buffer missing");data=QByteArray(chunks.bin.data(),static_cast<int>(chunks.bin.size()));}
                const auto length=integer(o.value("byteLength"),MaxFileBytes,"Invalid GLB buffer length");require(length<=static_cast<size_t>(data.size()),"GLB buffer shorter than declared");data.resize(static_cast<int>(length));buffers.append(data);
            }
            if(!gltf.value("animations").toArray().isEmpty())warn("GLB animation clips are not imported; use native timeline keyframes.");
            const auto scenes=gltf.value("scenes").toArray();require(!scenes.isEmpty(),"GLB contains no scene");
            const auto scene=objectAt(scenes,optionalInt(gltf,"scene",0,MaxVertices));QMatrix4x4 identity;QSet<size_t> active;size_t visited=0;
            for(const auto& n:scene.value("nodes").toArray())node(groups,integer(n,MaxVertices,"Invalid GLB root node"),identity,active,0,visited);
            require(!groups.empty(),"GLB contains no supported triangles");
        }
        QString saveImage(const QImage& img,int format=2)
        {
            if(img.isNull())return {};
            const auto pixels=static_cast<size_t>(img.width())*static_cast<size_t>(img.height());
            require(pixels<=67108864-generatedPixels,"Generated textures exceed budget");generatedPixels+=pixels;
            const auto name=prefix+"_tex_"+QString::number(savedImages++)+".png";
            QSaveFile file(QDir(output).filePath(name));require(file.open(QIODevice::WriteOnly)&&img.save(&file,"PNG")&&file.commit(),"Cannot save imported mesh texture");
            resources.append(QJsonObject{{"id",prefix+"_r"+QString::number(savedImages)},{"type","texture"},{"filename",name},{"material_format",format}});return name;
        }
        struct NativeMaterial {Material m;QString diffuse,normal,material;int width=1,height=1;};
        QHash<QString,NativeMaterial> nativeMaterials;
        NativeMaterial prepare(const QString& key,const QString& white)
        {
            if(nativeMaterials.contains(key))return nativeMaterials.value(key);
            Material m=materials.value(key);QImage diffuse=m.color;
            if(diffuse.isNull()&&!m.opacityMap.isNull()){diffuse=QImage(m.opacityMap.size(),QImage::Format_RGBA8888);diffuse.fill(Qt::white);}
            if(!diffuse.isNull())
            {
                QImage opacity=m.opacityMap;
                if(!opacity.isNull()&&opacity.size()!=diffuse.size())opacity=opacity.scaled(diffuse.size(),Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
                for(int y=0;y<diffuse.height();++y)for(int x=0;x<diffuse.width();++x){if(!m.opaque&&opacity.isNull())continue;auto c=diffuse.pixelColor(x,y);c.setAlpha(m.opaque?255:qGray(opacity.pixel(x,y))*c.alpha()/255);diffuse.setPixelColor(x,y,c);}
            }
            NativeMaterial n;n.m=m;n.diffuse=diffuse.isNull()?white:saveImage(diffuse);if(!diffuse.isNull()){n.width=diffuse.width();n.height=diffuse.height();}
            n.normal=saveImage(m.normal);
            if(!m.pbr.isNull()||!m.roughMap.isNull()||!m.metalMap.isNull()||!m.emissiveMap.isNull())
            {
                const auto size=!m.pbr.isNull()?m.pbr.size():!m.roughMap.isNull()?m.roughMap.size():!m.metalMap.isNull()?m.metalMap.size():m.emissiveMap.size();
                const auto resize=[&](const QImage& i){return i.isNull()||i.size()==size?i:i.scaled(size,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);};
                const auto rough=resize(m.roughMap),metal=resize(m.metalMap),em=resize(m.emissiveMap);
                QImage packed(size,QImage::Format_RGBA8888);
                for(int y=0;y<size.height();++y)for(int x=0;x<size.width();++x)
                {
                    const double r=!m.pbr.isNull()?m.pbr.pixelColor(x,y).greenF()*m.roughness:rough.isNull()?m.roughness:qGray(rough.pixel(x,y))/255.;
                    const double g=!m.pbr.isNull()?m.pbr.pixelColor(x,y).blueF()*m.metallic:metal.isNull()?m.metallic:qGray(metal.pixel(x,y))/255.;
                    const double b=em.isNull()?0:qGray(em.pixel(x,y))/255.*m.emissive;
                    packed.setPixelColor(x,y,QColor::fromRgbF(1-clamp01(r),clamp01(g),clamp01(b),1));
                }
                n.material=saveImage(packed,1);if(!em.isNull())n.m.emissive=0;
            }
            nativeMaterials.insert(key,n);return n;
        }
        QString nativeScene(const std::vector<Group>& groups,bool glbFormat)
        {
            QImage w(1,1,QImage::Format_RGBA8888);w.fill(Qt::white);const auto white=saveImage(w);
            QJsonArray parts,partIds,timelines;const auto modelId=prefix+"_model",tempId=prefix+"_template",rootId=prefix+"_root";
            size_t count=0,total=0;
            for(const auto& group:groups)
            {
                if(group.corners.empty())continue;
                const auto material=prepare(qstr(group.material),white);const auto& m=material.m;
                const auto partName="MeshPart_"+QString::number(static_cast<int>(++count)),partId=prefix+"_"+partName;
                const auto label=qstr(group.name)+(m.name.isEmpty()?QString():QString(" / ")+m.name);
                V3 lo{1e30,1e30,1e30},hi{-1e30,-1e30,-1e30};QJsonArray vertices,normals;
                for(size_t i=0;i<group.corners.size();i+=3)for(size_t offset:{0u,2u,1u})
                {
                    const auto& c=group.corners[i+offset];const auto p=native(c.p),n=native(c.normal,1);
                    for(size_t a=0;a<3;++a){lo[a]=std::min(lo[a],p[a]);hi[a]=std::max(hi[a],p[a]);}
                    const double u=c.uv[0]*m.scale[0]+m.offset[0],v=1-((1-c.uv[1])*m.scale[1]+m.offset[1]);
                    vertices.append(QJsonArray{p[0],p[1],p[2],finite(u),finite(v)});normals.append(vec(n));
                }
                total+=group.corners.size()/3;require(total<=MaxTriangles,"Native mesh exceeds triangle budget");
                QJsonObject shape{{"type","motionforge_mesh"},{"description",label},{"uv_normalized",true},{"from",vec(lo)},{"to",vec(hi)},{"uv",QJsonArray{0,0}},
                    {"texture",material.diffuse},{"texture_size",QJsonArray{material.width,material.height}},{"color_blend","#ffffff"},{"color_alpha",1.},{"use_model_color",true},{"bend",false},{"vertices",vertices},{"normals",normals}};
                if(!material.normal.isEmpty())shape.insert("texture_normal",material.normal);
                if(!material.material.isEmpty())shape.insert("texture_material",material.material);
                parts.append(QJsonObject{{"name",partName},{"position",QJsonArray{0,0,0}},{"rotation",QJsonArray{0,0,0}},{"scale",QJsonArray{1,1,1}},{"show_position",true},{"backfaces",m.doubleSided},{"shapes",QJsonArray{shape}}});
                partIds.append(partId);
                const auto color=QColor::fromRgbF(clamp01(m.rgb[0]),clamp01(m.rgb[1]),clamp01(m.rgb[2])).name();
                QJsonObject values{{"RGB_MUL",color},{"ALPHA",m.alpha},{"ROUGHNESS",m.roughness},{"METALLIC",m.metallic},{"EMISSIVE",m.emissive},{"NORMAL_STRENGTH",m.normalStrength}};
                timelines.append(QJsonObject{{"id",partId},{"name",label},{"type","model_part"},{"parent",rootId},{"part_of",rootId},{"has_temp",true},{"temp",tempId},{"model_part_name",partName},{"scale_resize",false},{"scale_local",true},{"rot_point_custom",true},{"rot_point",QJsonArray{0,0,0}},{"backfaces",m.doubleSided},{"alpha_mode",m.mask?1:0},{"texture_blur",true},{"inherit",QJsonObject{{"color",true},{"alpha",true},{"texture",true},{"surface",true}}},{"prisma_material_inherit_v2",true},{"default_values",values},{"keyframes",QJsonObject{}}});
            }
            require(total>0,"No visible triangle geometry to import");
            const auto display=(glbFormat?QString("GLB / "):QString("OBJ / "))+QFileInfo(source).completeBaseName();
            const auto modelName=prefix+".mimodel";
            writeJson(QDir(output).filePath(modelName),QJsonObject{{"name",display},{"texture",white},{"texture_size",QJsonArray{1,1}},{"parts",parts}});
            resources.append(QJsonObject{{"id",modelId},{"type","model"},{"filename",modelName},{"material_format",1}});
            timelines.prepend(QJsonObject{{"id",rootId},{"name",display},{"type","model"},{"has_temp",true},{"temp",tempId},{"scale_resize",false},{"scale_local",true},{"parts",partIds},{"default_values",QJsonObject{}},{"keyframes",QJsonObject{}}});
            const QJsonArray templates{QJsonObject{{"id",tempId},{"name",display},{"type","model"},{"model",modelId},{"model_tex",QJsonValue::Null},{"model_tex_material",QJsonValue::Null},{"model_tex_normal",QJsonValue::Null},{"model_use_blend_color",true},{"model_blend_color","#ffffff"}}};
            const auto file=QDir(output).filePath(prefix+".miobject");
            QJsonArray reports;for(const auto& warning:warnings)reports.append(warning);
            writeJson(file,QJsonObject{{"format",36},{"created_with","MotionForge mesh importer"},{"project",QJsonObject{{"name",QFileInfo(source).completeBaseName()}}},{"resources",resources},{"templates",templates},{"timelines",timelines},{"mesh_import",QJsonObject{{"schema",1},{"source_format",glbFormat?"glb":"obj"},{"triangles",static_cast<int>(total)},{"warnings",reports}}}});
            writeJson(QDir(output).filePath("import-report.json"),QJsonObject{{"source",QFileInfo(source).fileName()},{"parts",static_cast<int>(count)},{"triangles",static_cast<int>(total)},{"warnings",reports}});
            return file;
        }
    public:
        Result convert(const QString& filename,const QString& workspace)
        {
            source=QFileInfo(filename).canonicalFilePath();require(!source.isEmpty(),"Mesh file does not exist");root=QFileInfo(source).absolutePath();
            require(QDir().mkpath(workspace),"Cannot create mesh import workspace");
            QTemporaryDir directory(QDir(workspace).filePath("mesh-XXXXXX"));require(directory.isValid(),"Cannot create private mesh import workspace");
            output=directory.path();prefix="mesh_"+QUuid::createUuid().toString(QUuid::Id128);
            const auto bytes=readBounded(source);resourceBytes=static_cast<size_t>(bytes.size());
            std::vector<Group> groups;const auto suffix=QFileInfo(source).suffix().toLower();require(suffix=="obj"||suffix=="glb","Unsupported mesh extension");
            if(suffix=="obj")obj(groups,bytes);else glb(groups,bytes);
            const auto result=nativeScene(groups,suffix=="glb");directory.setAutoRemove(false);return {result,warnings};
        }
    };
}
