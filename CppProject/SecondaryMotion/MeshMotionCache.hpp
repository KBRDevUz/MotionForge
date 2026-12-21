#pragma once
#include "MeshMotion.hpp"
#include <QByteArray>
#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtEndian>
#include <cstring>

namespace MotionForge::MeshMotion {
constexpr int PayloadLimit=8000000;
inline QJsonArray vectorJson(Vec3 p){return {p.x,p.y,p.z};}
inline double number(const QJsonValue& v){
    check(v.isDouble()&&std::isfinite(v.toDouble()),"Invalid numeric mesh motion field");return v.toDouble();
}
inline double field(const QJsonObject& obj,const char* key,double min,double max){
    const auto v=number(obj.value(key));check(v>=min&&v<=max,"Mesh motion setting outside range");return v;
}
inline unsigned integralField(const QJsonObject& obj,const char* key,unsigned minimum,unsigned maximum){
    const auto value=field(obj,key,minimum,maximum);
    check(std::floor(value)==value,"Mesh motion integer setting required");return static_cast<unsigned>(value);
}
inline bool boolean(const QJsonObject& obj,const char* key){
    const auto v=obj.value(key);check(v.isBool(),"Invalid mesh motion option");return v.toBool();
}
inline Vec3 vector(const QJsonValue& value){
    check(value.isArray()&&value.toArray().size()==3,"Invalid mesh motion vector");auto a=value.toArray();return {number(a[0]),number(a[1]),number(a[2])};
}
inline Options options(const QJsonObject& config,double fps,double units){
    check(std::isfinite(fps)&&fps>=1&&fps<=240&&std::isfinite(units)&&units>0&&units<=10000,"Invalid project tempo or scale");
    Options o;const auto mode=config.value("mode").toString();check(mode=="cloth"||mode=="hair","Unknown mesh simulation mode");
    o.hair=mode=="hair";o.axis=static_cast<int>(integralField(config,"axis",0,2));o.high=boolean(config,"high");
    o.perIsland=boolean(config,"perIsland");o.pinFraction=field(config,"pin",0,.9);
    o.stretch=field(config,"stretch",0,1);o.bend=field(config,"bend",0,1);
    o.physics.fps=fps;o.physics.gravity={0,0,-9.81*units*field(config,"gravity",0,5)};
    o.physics.wind=vector(config.value("wind"))*units;
    o.physics.damping=field(config,"damping",0,1);o.physics.particleRadius=field(config,"thickness",0,1)*units;
    o.physics.contactFriction=field(config,"friction",0,1);o.physics.floor=boolean(config,"ground");
    o.physics.selfCollision=boolean(config,"self");o.physics.iterations=integralField(config,"iterations",1,20);
    o.physics.stepsPerFrame=integralField(config,"substeps",1,16);return o;
}
inline std::vector<Box> boxes(const QJsonValue& value){
    check(value.isArray()&&value.toArray().size()<=64,"Invalid mesh collision proxies");
    std::vector<Box> out;
    for(const auto item:value.toArray()){
        check(item.isArray()&&item.toArray().size()==2,"Invalid collision bounds");auto v=item.toArray();out.push_back({vector(v[0]),vector(v[1])});
    }
    return out;
}
inline QString fingerprint(const std::vector<Vec3>& corners,const std::vector<std::array<double,2>>& uv){
    check(corners.size()==uv.size(),"Invalid source mesh fingerprint");
    QCryptographicHash hash(QCryptographicHash::Sha256);
    // Hash canonical numeric values and corner order, independent of buffer IDs.
    for(std::size_t i=0;i<corners.size();i++){
        const double values[]{corners[i].x,corners[i].y,corners[i].z,uv[i][0],uv[i][1]};
        for(double value:values){
            check(std::isfinite(value),"Invalid source mesh fingerprint");if(value==0)value=0;
            quint64 bits;std::memcpy(&bits,&value,sizeof(bits));bits=qToLittleEndian(bits);
            hash.addData(reinterpret_cast<const char*>(&bits),sizeof(bits));
        }
    }
    return QString::fromLatin1(hash.result().toHex());
}
struct Cache{
    int start=0;
    std::vector<std::vector<Vec3>> frames;
};
// Fixed-size binary payload (LE) avoids decompression bombs and repeated JSON
// parsing. Geometry fingerprint, counts and exact length are checked first.
inline void appendU32(QByteArray& data,quint32 value){
    value=qToLittleEndian(value);data.append(reinterpret_cast<const char*>(&value),4);
}
inline void appendDouble(QByteArray& data,double value){
    quint64 bits;std::memcpy(&bits,&value,8);bits=qToLittleEndian(bits);data.append(reinterpret_cast<const char*>(&bits),8);
}
inline QByteArray encode(const Cache& c,const QString& source){
    check(c.start>=0&&c.start<=10000000&&c.frames.size()>=2&&c.frames.size()<=FrameLimit+1,"Invalid mesh cache range");
    const auto n=c.frames.front().size();
    check(n>=3&&n<=VertexLimit&&n*c.frames.size()<=SampleLimit&&source.size()==64,"Mesh cache exceeds sample budget");
    QByteArray raw;raw.reserve(static_cast<int>(76+n*c.frames.size()*24));raw.append(source.toLatin1());
    appendU32(raw,static_cast<quint32>(c.start));appendU32(raw,static_cast<quint32>(n));appendU32(raw,static_cast<quint32>(c.frames.size()));
    for(const auto& frame:c.frames){
        check(frame.size()==n,"Mesh cache vertex count changed");
        for(auto p:frame){
            check(Rig::finite(p)&&Rig::norm(p)<=1.6e7,"Invalid cached vertex");
            appendDouble(raw,p.x);appendDouble(raw,p.y);appendDouble(raw,p.z);
        }
    }
    const auto payload=QByteArray("MFM1:")+raw.toBase64();
    check(payload.size()<=PayloadLimit,"Mesh cache exceeds saved size limit");return payload;
}
inline Cache decode(const QByteArray& payload,const QString& source,std::size_t vertices){
    check(payload.startsWith("MFM1:")&&payload.size()<=PayloadLimit,"Invalid mesh cache prefix or size");
    const auto raw=QByteArray::fromBase64(payload.mid(5));
    check(raw.size()>=76&&raw.left(64)==source.toLatin1()&&source.size()==64&&raw.toBase64()==payload.mid(5),"Mesh cache source changed or invalid encoding");
    const auto* data=reinterpret_cast<const uchar*>(raw.constData());
    const auto start=qFromLittleEndian<quint32>(data+64),n=qFromLittleEndian<quint32>(data+68),frames=qFromLittleEndian<quint32>(data+72);
    check(start<=10000000&&n==vertices&&n>=3&&n<=VertexLimit&&frames>=2&&frames<=FrameLimit+1&&
          std::size_t(n)*frames<=SampleLimit&&std::size_t(raw.size())==76+std::size_t(n)*frames*24,"Invalid mesh cache sample counts");
    auto read=[&](std::size_t index){const auto bits=qFromLittleEndian<quint64>(data+index);double value;std::memcpy(&value,&bits,8);return value;};
    Cache result;result.start=static_cast<int>(start);std::size_t offset=76;
    for(quint32 i=0;i<frames;i++){
        std::vector<Vec3> frame;frame.reserve(n);
        for(quint32 j=0;j<n;j++,offset+=24){
            Vec3 p{read(offset),read(offset+8),read(offset+16)};
            check(Rig::finite(p)&&Rig::norm(p)<=1.6e7,"Invalid cached vertex");frame.push_back(p);
        }
        result.frames.push_back(std::move(frame));
    }
    return result;
}
constexpr int LiveConfigLimit=4096;
inline QString livePayload(const QJsonObject& config,const QString& source,double fps,double units){
    check(source.size()==64&&boolean(config,"live"),"Invalid live mesh configuration");
    (void)options(config,fps,units);(void)boolean(config,"collision");
    const auto result=QString("MFL1:")+source+":"+QString::fromUtf8(QJsonDocument(config).toJson(QJsonDocument::Compact));
    check(result.size()<=LiveConfigLimit,"Live mesh configuration exceeds size limit");
    return result;
}
inline QJsonObject liveConfig(const QString& payload,const QString& source,double fps,double units){
    check(source.size()==64&&payload.size()<=LiveConfigLimit&&payload.startsWith("MFL1:"+source+":"),"Live mesh source changed");
    auto doc=QJsonDocument::fromJson(payload.mid(70).toUtf8());
    check(doc.isObject(),"Invalid live mesh configuration JSON");const auto config=doc.object();
    check(boolean(config,"live"),"Not a live mesh configuration");
    (void)options(config,fps,units);(void)boolean(config,"collision");
    return config;
}

}
