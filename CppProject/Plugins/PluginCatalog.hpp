#pragma once
// MotionForge data-only Plugin SDK v1. No dynamic libraries, scripts or external paths.
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QRegularExpression>
#include <QStringList>
#include <QUrl>
#include <QVector>
#include <QSet>
#include <QVersionNumber>
#include <QCryptographicHash>
#include <cmath>
#include <stdexcept>
#include "../Particles/ParticleSimulation.hpp"

namespace MotionForge::Plugins
{
    constexpr int ApiVersion=1, MaxRegistry=512*1024, MaxPackage=256*1024;
    inline constexpr const char* CatalogUrl="https://kbrdevuz.github.io/MotionForgee/api/plugin.json";
    inline void require(bool ok,const char* why){if(!ok) throw std::runtime_error(why);}
    inline bool match(const QString& value,const char* pattern)
    { return QRegularExpression(QString::fromLatin1(pattern)).match(value).hasMatch(); }
    inline QString string(const QJsonObject& o,const char* key,int limit)
    {
        const auto x=o.value(key); require(x.isString(),"Missing plugin string");
        const auto s=x.toString(); require(!s.isEmpty() && s.size()<=limit && !s.contains(QChar(0)),"Invalid plugin text"); return s;
    }
    inline double number(const QJsonObject& o,const char* key,double lo,double hi)
    {
        const auto v=o.value(key); const auto x=v.toDouble();
        require(v.isDouble() && std::isfinite(x) && x>=lo && x<=hi,"Invalid preset number");return x;
    }
    inline bool https(const QString& s)
    {
        const QUrl u(s,QUrl::StrictMode);
        return u.isValid() && u.scheme()=="https" && !u.host().isEmpty() && u.userInfo().isEmpty() &&
            (u.port(-1)==-1 || u.port()==443) && !u.hasFragment();
    }
    struct Entry
    {
        QString id,name,author,version,description,website,icon,repository,tag,sha;
        QJsonObject raw;
        QUrl download() const
        {return QUrl("https://github.com/"+repository+"/releases/download/"+tag+"/motionforge-plugin.json");}
    };
    inline Entry entry(const QJsonObject& o)
    {
        Entry e;
        e.id=string(o,"id",64); e.name=string(o,"name",96);e.author=string(o,"author",96);
        e.version=string(o,"version",32);e.description=string(o,"description",1024);e.website=string(o,"website",512);
        require(o.value("icon").isString(),"Missing plugin icon field");
        e.icon=o.value("icon").toString();e.repository=string(o,"repository",200);e.tag=string(o,"release_tag",40);
        e.sha=string(o,"sha256",64);
        require(match(e.id,R"(^[a-z][a-z0-9-]{1,30}\.[a-z][a-z0-9-]{1,30}$)"),"Invalid plugin ID");
        require(match(e.version,R"(^(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})$)"),"Invalid plugin version");
        require(match(e.repository,R"(^[A-Za-z0-9][A-Za-z0-9-]{0,38}/[A-Za-z0-9][A-Za-z0-9_.-]{0,99}$)") &&
            !e.repository.contains("..") && !e.repository.endsWith('.'),"Invalid plugin repository");
        require(e.tag=="v"+e.version && o.value("asset").toString()=="motionforge-plugin.json","Invalid release asset");
        require(match(e.sha,R"(^[a-f0-9]{64}$)") && o.value("api_version").toInt()==ApiVersion &&
            o.value("kind").toString()=="particle-presets","Unsupported plugin API or checksum");
        require(https(e.website) && (e.icon.isEmpty() || (e.icon.size()<=512 && https(e.icon) &&
            QUrl(e.icon).host()=="raw.githubusercontent.com")),"Invalid plugin website or icon");
        e.raw=o;return e;
    }
    inline QVector<Entry> registry(const QByteArray& bytes)
    {
        require(!bytes.isEmpty() && bytes.size()<=MaxRegistry,"Invalid catalog size");
        QJsonParseError error;const auto doc=QJsonDocument::fromJson(bytes,&error);
        require(error.error==QJsonParseError::NoError && doc.isObject(),"Invalid catalog JSON");
        const auto o=doc.object();
        require(o.value("schema").toInt()==1 && o.value("plugins").isArray(),"Unsupported registry schema");
        const auto array=o.value("plugins").toArray();require(array.size()<=200,"Catalog limit exceeded");
        QSet<QString> ids;QVector<Entry> out;
        for(const auto& v:array)
        {
            require(v.isObject(),"Invalid catalog entry");auto e=entry(v.toObject());
            require(!ids.contains(e.id),"Duplicate plugin ID");ids.insert(e.id);out.append(e);
        }
        return out;
    }
    inline Particles::Mode mode(const QString& m)
    {
        if(m=="plume") return Particles::Mode::Plume;
        if(m=="falling") return Particles::Mode::Falling;
        if(m=="rising") return Particles::Mode::Rising;
        if(m=="circle") return Particles::Mode::Circle;
        if(m=="random") return Particles::Mode::Random;
        throw std::runtime_error("Unknown particle mode");
    }
    struct Preset {QString name,kind,color;double rate,lifetime,speed,spread,size,opacity,radius;};
    inline Preset preset(const QJsonObject& o)
    {
        Preset p{string(o,"name",80),string(o,"mode",16),string(o,"color",7),
            number(o,"rate",1,300),number(o,"lifetime",.1,30),number(o,"speed",0,512),
            number(o,"spread",0,512),number(o,"size",.1,16),number(o,"opacity",0,1),number(o,"radius",0,512)};
        mode(p.kind); require(match(p.color,R"(^#[a-fA-F0-9]{6}$)"),"Invalid particle color");return p;
    }
    inline QVector<Preset> package(const QByteArray& bytes,const Entry& e)
    {
        require(!bytes.isEmpty() && bytes.size()<=MaxPackage,"Plugin package size exceeded");
        require(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()==e.sha.toLatin1(),"Plugin checksum mismatch");
        QJsonParseError error;const auto doc=QJsonDocument::fromJson(bytes,&error);const auto o=doc.object();
        require(error.error==QJsonParseError::NoError && doc.isObject() && o.value("schema").toInt()==1 &&
            o.value("id").toString()==e.id && o.value("version").toString()==e.version &&
            o.value("api_version").toInt()==ApiVersion && o.value("kind").toString()=="particle-presets" &&
            o.value("presets").isArray(),"Plugin manifest does not match catalog");
        const auto a=o.value("presets").toArray();require(a.size()>0 && a.size()<=32,"Invalid preset count");
        QVector<Preset> out;QSet<QString> names;
        for(const auto& v:a)
        { require(v.isObject(),"Invalid preset");auto p=preset(v.toObject());require(!names.contains(p.name),"Duplicate preset name");names.insert(p.name);out.append(p); }
        return out;
    }
    inline QByteArray nativePreset(const Preset& p)
    {
        const auto m=mode(p.kind);const auto profile=Particles::profile(m,p.speed,p.spread);
        const auto vec=[](const Particles::Vec& v){return QJsonArray{v[0],v[1],v[2]};};
        QJsonObject type{{"id","motionforge_particle_1"},{"name",p.name},{"temp_type","template"},
            {"sprite_tex","default"},{"sprite_template_tex","default"},{"sprite_template","generic"},
            {"sprite_template_still_frame",true},{"sprite_template_random_frame",false},{"spawn_rate",1},
            {"angle_extend",true},{"angle_israndom",QJsonArray{0,0,0}},{"angle",QJsonArray{0,0,0}},
            {"angle_speed",0},{"spd_extend",true},{"spd",QJsonArray{0,0,0}},
            {"spd_israndom",QJsonArray{1,1,1}},{"spd_random_min",vec(profile.minimum)},
            {"spd_random_max",vec(profile.maximum)},{"spd_add",vec(profile.acceleration)},
            {"spd_mul",QJsonArray{1,1,1}},{"scale",p.size},{"scale_israndom",false},
            {"alpha",p.opacity},{"alpha_israndom",false},{"alpha_add",-p.opacity/p.lifetime},
            {"color",p.color},{"color_israndom",false},{"spawn_region",true},{"bounding_box",true},{"bounce",false}};
        if (m==Particles::Mode::Circle)
        {
            type.insert("angle",QJsonArray{90,0,0});type.insert("angle_israndom",QJsonArray{0,0,1});
            type.insert("angle_random_min",QJsonArray{90,0,0});type.insert("angle_random_max",QJsonArray{90,0,360});
            type.insert("angle_speed",p.speed);type.insert("spd_israndom",QJsonArray{0,0,0});
        }
        QJsonObject particles{{"spawn_constant",true},{"spawn_amount",std::round(p.rate*60)},
            {"spawn_region_use",p.radius>0},{"spawn_region_type",m==Particles::Mode::Falling?"box":"sphere"},
            {"spawn_region_sphere_radius",p.radius},{"spawn_region_box_size",QJsonArray{p.radius*2,p.radius*2,0}},
            {"bounding_box_type",m==Particles::Mode::Falling?"ground":"none"},{"bounding_box_ground_z",0},
            {"destroy_at_amount",true},{"destroy_at_amount_val",std::clamp(std::ceil(p.rate*p.lifetime),1.,3000.)},
            {"destroy_at_time",true},{"destroy_at_time_seconds",p.lifetime},{"destroy_at_bounding_box",1},
            {"types",QJsonArray{type}}};
        return QJsonDocument(QJsonObject{{"format",36},{"created_with","MotionForge Particle SDK 1"},
            {"particles",particles},{"templates",QJsonArray{}},{"timelines",QJsonArray{}},{"resources",QJsonArray{}}}).toJson();
    }
}
