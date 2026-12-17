#pragma once
// MotionForge data-only Plugin SDK v1–v5. Runtime code executes only in the bounded numeric VM.
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QRegularExpression>
#include <QStringList>
#include <QUrl>
#include <QVector>
#include <QSet>
#include <QMap>
#include "PluginRuntime.hpp"
#include <QVersionNumber>
#include <QCryptographicHash>
#include <cmath>
#include <algorithm>
#include <iterator>
#include <initializer_list>
#include "PluginContract.hpp"
#include "PluginKernel.hpp"
#include <stdexcept>
#include "../Particles/ParticleSimulation.hpp"

namespace MotionForge::Plugins
{
    constexpr int ApiVersion=6, MaxRegistry=512*1024, MaxPackage=256*1024;
    static_assert(ApiVersion==PluginKernel::Api,"Plugin API version mismatch");
    inline constexpr const char* CatalogUrl="https://s270.surkhandc2.uz/api/plugin.json";
    inline void require(bool ok,const char* why){if(!ok) throw std::runtime_error(why);}
    inline bool match(const QString& value,const char* pattern)
    {
        const auto result=QRegularExpression(QString::fromLatin1(pattern)).match(value);
        return result.hasMatch() && result.capturedStart()==0 && result.capturedLength()==value.size();
    }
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
    inline QString qstr(std::string_view s);
    inline QSet<QString> capabilities(const QJsonValue& value);
    inline bool allowedCapability(const QString& name,int api);
    struct Entry
    {
        QString id,name,author,version,description,website,icon,repository,tag,sha,asset,kind,publisherKey,hostedDownload,channel="stable";
        QStringList keywords;
        bool native()const{return kind=="native-plugin";}
        QJsonObject raw;
        int api=0; QSet<QString> permissions;
        QUrl download() const
        {return QUrl(hostedDownload.isEmpty()?"https://github.com/"+repository+"/releases/download/"+tag+"/"+asset:hostedDownload);}
    };
    inline Entry entry(const QJsonObject& o)
    {
        Entry e;
        e.id=string(o,"id",64); e.name=string(o,"name",96);e.author=string(o,"author",96);
        e.version=string(o,"version",32);e.description=string(o,"description",1024);e.website=string(o,"website",512);
        require(o.value("icon").isString(),"Missing plugin icon field");
        e.icon=o.value("icon").toString();e.repository=string(o,"repository",200);e.tag=string(o,"release_tag",40);
        e.sha=string(o,"sha256",64);
        require(PluginKernel::id(e.id.toStdString()),"Invalid plugin ID");
        require(match(e.version,R"(^(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})$)"),"Invalid plugin version");
        require(match(e.repository,R"(^[A-Za-z0-9][A-Za-z0-9-]{0,38}/[A-Za-z0-9][A-Za-z0-9_.-]{0,99}$)") &&
            !e.repository.contains("..") && !e.repository.endsWith('.'),"Invalid plugin repository");
        e.api=o.value("api_version").toInt();
        e.asset=string(o,"asset",64);e.kind=string(o,"kind",32);
        if(e.api==6){e.channel=string(o,"update_channel",16);require(QStringList{"stable","beta","alpha","development"}.contains(e.channel),"Invalid update channel");}
        if(e.native()){e.publisherKey=string(o,"publisher_key_sha256",64);require(match(e.publisherKey,R"(^[a-f0-9]{64}$)"),"Missing native publisher fingerprint");}
        else require(!o.contains("publisher_key_sha256"),"Unexpected publisher fingerprint");
        if(o.contains("keywords")){require(o.value("keywords").isArray()&&o.value("keywords").toArray().size()<=16,"Invalid plugin keywords");for(const auto& word:o.value("keywords").toArray()){require(word.isString()&&!word.toString().isEmpty()&&word.toString().size()<=48,"Invalid plugin keyword");e.keywords.append(word.toString());}}
        require(e.tag=="v"+e.version && e.asset==(e.api==5&&!e.native()?"motionforge-plugin.mfsettings":e.api>=3?"motionforge-plugin.mfplugin":"motionforge-plugin.json"),"Invalid release asset");
        require(match(e.sha,R"(^[a-f0-9]{64}$)") && o.value("api_version").isDouble() &&
            o.value("api_version").toDouble()==e.api && ((e.api==1 && o.value("kind").toString()=="particle-presets") ||
            ((e.api>=2 && e.api<=5) && e.kind=="editor-extensions") || ((e.api==5||e.api==6) && e.native())),"Unsupported plugin API or checksum");
        if(o.contains("download_url"))
        {
            e.hostedDownload=string(o,"download_url",512);
            require(e.hostedDownload=="https://s270.surkhandc2.uz/api/plugins/download/"+e.id+"/"+e.version,"Invalid hosted package URL");
        }
        e.permissions=e.api==1?QSet<QString>{"particle"}:capabilities(o.value("capabilities"));
        for(const auto& c:e.permissions)require(allowedCapability(c,e.api)&&(!e.native()||e.api>=6||c!="render-output")&&(e.api!=5||e.native()||(c!="tool"&&c!="render-output")),"Capability requires a different SDK package type");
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
            require(v.isObject(),"Invalid catalog entry");const auto data=v.toObject();
            require(!data.contains("local_developer"),"Local developer metadata is not accepted from registry");
            const auto id=string(data,"id",64);
            require(!ids.contains(id),"Duplicate plugin ID");ids.insert(id);
            const auto api=data.value("api_version");
            require(api.isDouble() && api.toDouble()==api.toInt() && api.toInt()>0,"Invalid plugin API version");
            if(api.toInt()>ApiVersion)continue; // Unsupported future entries never activate.
            out.append(entry(data));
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
// SDK validator: complete fixed-schema commands; no file paths, dynamic code or engine IDs.
    inline QString qstr(std::string_view s)
    {return QString::fromLatin1(s.data(),static_cast<int>(s.size()));}
    inline void exact(const QJsonObject& o, std::initializer_list<const char*> keys)
    {
        QSet<QString> allowed;for(const auto* k:keys)allowed.insert(QString::fromLatin1(k));
        for(auto it=o.begin();it!=o.end();++it)require(allowed.contains(it.key()),"Unknown SDK field");
    }
    inline double bounded(const QJsonValue& v,double lo,double hi,bool integral=false)
    {
        const auto x=v.toDouble();
        require(v.isDouble() && std::isfinite(x) && x>=lo && x<=hi && (!integral || std::floor(x)==x),"Invalid SDK numeric value");
        return x;
    }
    inline QSet<QString> capabilities(const QJsonValue& value)
    {
        require(value.isArray(),"Missing SDK capabilities");
        const auto a=value.toArray();require(a.size()>0 && a.size()<=static_cast<int>(Capabilities.size()),"Invalid capabilities count");
        QSet<QString> result;
        for(const auto& v:a)
        {
            const auto s=v.toString();
            require(v.isString() && std::any_of(Capabilities.begin(),Capabilities.end(),[&](auto k){return s==qstr(k);}) &&
                !result.contains(s),"Invalid or duplicate SDK capability");
            result.insert(s);
        }
        return result;
    }
    inline const ChannelRule& rule(const QString& target,const QString& effect,const QString& channel)
    {
        for(const auto& r:ChannelRules)
            if(target==qstr(r.target) && effect==qstr(r.effect) && channel==qstr(r.name))return r;
        throw std::runtime_error("Unsupported SDK channel for target");
    }
    inline int rgb(const QJsonValue& v)
    {
        const auto s=v.toString();require(v.isString() && match(s,R"(^#[a-fA-F0-9]{6}$)"),"Expected #RRGGBB color");
        const auto n=s.mid(1).toUInt(nullptr,16);
        // MotionForge/GML colors are packed R | G<<8 | B<<16.
        return static_cast<int>(((n&0xff)<<16)|(n&0xff00)|((n>>16)&0xff));
    }
    inline bool allowedCapability(const QString& name,int api)
    {
        for(size_t i=0;i<Capabilities.size();++i)
            if(name==qstr(Capabilities[i]))return api>=4 || (api>=3 && i<11) || i<7;
        return false;
    }
    template<size_t N>
    inline QJsonArray profileFields(const QJsonValue& raw,const ProfileRule (&rules)[N])
    {
        require(raw.isObject(),"Missing profile settings");
        const auto settings=raw.toObject();
        require(!settings.isEmpty() && settings.size()<=static_cast<int>(N),"Invalid profile field count");
        QJsonArray values;
        for(const auto& r:rules)
        {
            const auto key=qstr(r.name);
            if(!settings.contains(key))continue;
            const auto v=settings.value(key);
            const auto value=r.color?static_cast<double>(rgb(v)):bounded(v,r.minimum,r.maximum,r.integral);
            values.append(QJsonArray{key,value});
        }
        require(values.size()==settings.size(),"Unknown profile field");
        return values;
    }
    inline double luminance(int c)
    {
        const auto component=[](double x){x/=255.;return x<=.04045?x/12.92:std::pow((x+.055)/1.055,2.4);};
        return .2126*component(c&255)+.7152*component((c>>8)&255)+.0722*component((c>>16)&255);
    }
    inline double contrast(int a,int b)
    {
        const double x=luminance(a),y=luminance(b);
        return (std::max(x,y)+.05)/(std::min(x,y)+.05);
    }
    inline QJsonObject uiProfile(const QJsonValue& raw)
    {
        require(raw.isObject(),"Missing UI profile settings");const auto p=raw.toObject();
        exact(p,{"base","density","colors","shortcuts"});
        const auto base=string(p,"base",8),density=string(p,"density",16);
        require(base=="dark" || base=="light","Invalid UI base");
        const QStringList densities{"inherit","compact","comfortable"};
        require(densities.contains(density),"Invalid UI density");
        const auto colors=p.value("colors").toObject();
        require(p.value("colors").isObject() && colors.size()==static_cast<int>(UiColors.size()),"UI profile requires all palette roles");
        QJsonArray palette{base=="dark"?1:0,densities.indexOf(density)};
        QVector<int> values;
        for(const auto& role:UiColors){const int v=rgb(colors.value(qstr(role)));values.append(v);palette.append(v);}
        // Main and secondary text must be readable on all five base surfaces.
        for(int i=1;i<=5;++i)
            require(contrast(values[6],values[i])>=4.5 && contrast(values[7],values[i])>=4.5,"UI text contrast too low");
        require(contrast(values[0],values[9])>=4.5,"UI button contrast too low");
        require(contrast(values[0],values[2])>=3.0,"UI accent contrast too low");
        QJsonArray tools;QSet<QString> actions;
        require(!p.contains("shortcuts") || p.value("shortcuts").isArray(),"Invalid UI shortcuts");
        const auto shortcuts=p.value("shortcuts").toArray();require(shortcuts.size()<=6,"Too many UI shortcuts");
        for(const auto& item:shortcuts)
        {
            require(item.isObject(),"Invalid UI shortcut");const auto row=item.toObject();
            exact(row,{"label","action"});
            const auto label=string(row,"label",40),action=string(row,"action",24);
            require(!actions.contains(action) && std::any_of(UiActions.begin(),UiActions.end(),[&](auto a){return action==qstr(a);}),"Unsupported or duplicate UI action");
            actions.insert(action);tools.append(QJsonArray{label,action});
        }
        return QJsonObject{{"palette",palette},{"shortcuts",tools}};
    }
    struct Command
    {
        QString id,name,description,target,effect;
        QJsonObject normalized;
        QString context()const {return effect.isEmpty()?target:target+":"+effect;}
    };
    inline Command command(const QJsonObject& o,int api=ApiVersion)
    {
        Command c;
        c.id=string(o,"id",48);c.name=string(o,"name",80);c.description=string(o,"description",512);
        c.target=string(o,"target",32);
        require(allowedCapability(c.target,api) && c.target!="particle" && c.target!="tool" && c.target!="render-output","Unsupported command capability");
        require(match(c.id,R"(^[a-z][a-z0-9-]{1,47}$)"),"Invalid command ID");
        c.normalized=QJsonObject{{"id",c.id},{"name",c.name},{"target",c.target}};
        if(c.target=="render" || c.target=="audio")
        {
            exact(o,{"id","name","description","target","settings"});
            c.normalized.insert("settings",c.target=="render"?profileFields(o.value("settings"),RenderRules):profileFields(o.value("settings"),AudioRules));
            return c;
        }
        if(c.target=="ui")
        {
            exact(o,{"id","name","description","target","settings"});
            const auto ui=uiProfile(o.value("settings"));
            c.normalized.insert("palette",ui.value("palette"));c.normalized.insert("shortcuts",ui.value("shortcuts"));
            return c;
        }
        if(c.target=="physics")
        {
            exact(o,{"id","name","description","target","settings"});
            require(o.value("settings").isObject(),"Missing physics profile");
            const auto p=o.value("settings").toObject();
            require(p.size()==static_cast<int>(std::size(PhysicsRules)),"Physics profile must specify all 11 fields");
            QJsonArray settings;
            for(const auto& r:PhysicsRules)settings.append(bounded(p.value(qstr(r.name)),r.minimum,r.maximum,r.integral));
            c.normalized.insert("settings",settings);
            return c;
        }
        exact(o,{"id","name","description","target","effect","channels","frames","transition"});
        if(c.target=="camera-effect")c.effect=string(o,"effect",32);
        else require(!o.contains("effect"),"Effect field is only valid for camera-effect");
        const auto transition=string(o,"transition",24);
        require(std::any_of(Transitions.begin(),Transitions.end(),[&](auto v){return transition==qstr(v);}),"Unsupported transition");
        require(o.value("channels").isArray() && o.value("frames").isArray(),"Missing clip channels or frames");
        const auto channels=o.value("channels").toArray();const auto frames=o.value("frames").toArray();
        require(channels.size()>0 && channels.size()<=MaxChannels && frames.size()>0 && frames.size()<=MaxFrames,"Clip exceeds bounded channel/frame count");
        QSet<QString> seen;QVector<const ChannelRule*> rules;
        for(const auto& v:channels)
        {
            require(v.isString() && !seen.contains(v.toString()),"Invalid or duplicate clip channel");
            const auto key=v.toString();seen.insert(key);rules.append(&rule(c.target,c.effect,key));
        }
        QJsonArray clean;int previous=-1;
        for(const auto& v:frames)
        {
            require(v.isArray(),"Invalid frame row");const auto row=v.toArray();
            require(row.size()==channels.size()+1,"Frame row does not match channels");
            const int frame=static_cast<int>(bounded(row.at(0),0,MaxFrameOffset,true));
            require(frame>previous && (previous!=-1 || frame==0),"Frame offsets must start at 0 and strictly increase");
            previous=frame;QJsonArray out{frame};
            for(int i=0;i<rules.size();++i)
            {
                const auto& r=*rules[i];
                if(r.color)out.append(rgb(row.at(i+1)));
                else out.append(bounded(row.at(i+1),r.minimum,r.maximum,r.integral));
            }
            clean.append(out);
        }
        c.normalized.insert("effect",c.effect);c.normalized.insert("transition",transition);
        c.normalized.insert("channels",channels);c.normalized.insert("frames",clean);
        return c;
    }

    // Runtime action metadata is validated at installation. All emitted data is
    // independently passed through the exact same native command validator after execution.
    struct RuntimeAction
    {
        QString id,name,description,target,effect,transition,module,particleMode;
        QJsonArray channels;
        QJsonObject ui;
        PluginRuntime::Program program;
        QString context()const {return effect.isEmpty()?target:target+":"+effect;}
    };
    inline bool clipTarget(const QString& target)
    {return QStringList{"camera","timeline","camera-effect","material","light","environment"}.contains(target);}
    inline bool contextField(const QString& name)
    {
        if(QStringList{"project.tempo","project.frame","project.width","project.height","selection.count"}.contains(name))return true;
        for(const auto& r:RenderRules)if(name=="render."+qstr(r.name))return true;
        for(const auto& r:AudioRules)if(name=="selected.audio."+qstr(r.name))return true;
        for(const auto& r:PhysicsRules)if(name=="selected.physics."+qstr(r.name))return true;
        for(const auto& r:ChannelRules)
        {
            auto prefix="selected."+qstr(r.target)+".";
            if(!r.effect.empty())prefix+=qstr(r.effect)+".";
            if(name==prefix+qstr(r.name))return true;
        }
        return false;
    }
    template<typename Rules> inline bool profileKey(const Rules& rules,const QString& field)
    {
        return std::any_of(std::begin(rules),std::end(rules),[&](auto r){return field==qstr(r.name);});
    }
    inline bool runtimeField(const RuntimeAction& action,const QString& field)
    {
        if(action.target=="render")return profileKey(RenderRules,field);
        if(action.target=="render-output")return QStringList{"r.r","r.g","r.b","r.bias","g.r","g.g","g.b","g.bias","b.r","b.g","b.b","b.bias","gamma"}.contains(field);
        if(action.target=="audio")return profileKey(AudioRules,field);
        if(action.target=="physics")return profileKey(PhysicsRules,field);
        if(action.target=="ui")return std::any_of(UiColors.begin(),UiColors.end(),[&](auto r){return field==qstr(r);});
        if(action.target=="particle")return QStringList{"color","rate","lifetime","speed","spread","size","opacity","radius"}.contains(field);
        return false;
    }
    inline RuntimeAction actionMetadata(const QJsonObject& o,bool native,bool nativeRender=false)
    {
        RuntimeAction a;
        a.id=string(o,"id",48);a.name=string(o,"name",80);a.description=string(o,"description",512);
        a.target=string(o,"target",32);
        if(native)require(!o.contains("module")&&(nativeRender||a.target!="render-output"),"Native action cannot declare a VM module or render output hook");
        else a.module=string(o,"module",64);
        require(match(a.id,R"(^[a-z][a-z0-9-]{1,47}$)") && allowedCapability(a.target,4),"Invalid runtime action identity or target");
        if(clipTarget(a.target))
        {
            exact(o,{"id","name","description","target","module","effect","channels","transition"});
            if(a.target=="camera-effect")a.effect=string(o,"effect",32);
            else require(!o.contains("effect"),"Unexpected runtime effect selector");
            a.transition=string(o,"transition",24);
            require(std::any_of(Transitions.begin(),Transitions.end(),[&](auto t){return a.transition==qstr(t);}),"Unknown runtime clip transition");
            require(o.value("channels").isArray(),"Missing runtime clip channels");a.channels=o.value("channels").toArray();
            require(a.channels.size()>=1 && a.channels.size()<=MaxChannels,"Invalid runtime clip channel count");
            QSet<QString> used;
            for(const auto& c:a.channels)
            {require(c.isString()&&!used.contains(c.toString()),"Invalid or duplicate runtime channel");used.insert(c.toString());rule(a.target,a.effect,c.toString());}
        }
        else if(a.target=="ui")
        {
            exact(o,{"id","name","description","target","module","ui"});
            require(o.value("ui").isObject(),"Missing runtime UI metadata");a.ui=o.value("ui").toObject();
            exact(a.ui,{"base","density","shortcuts"});
            require(QStringList{"dark","light"}.contains(string(a.ui,"base",8))&&QStringList{"inherit","compact","comfortable"}.contains(string(a.ui,"density",16)),"Invalid runtime UI metadata");
            // Validate shortcut structure and actions using a dummy readable palette.
            QJsonObject colors;for(const auto& role:UiColors)colors.insert(qstr(role),"#101010");
            colors.insert("accent","#FFFFFF");colors.insert("text","#FFFFFF");colors.insert("secondary","#DDDDDD");
            auto test=a.ui;test.insert("colors",colors);uiProfile(test);
        }
        else if(a.target=="particle")
        {
            exact(o,{"id","name","description","target","module","particle_mode"});
            a.particleMode=string(o,"particle_mode",16);mode(a.particleMode);
        }
        else exact(o,{"id","name","description","target","module"});
        return a;
    }
    inline RuntimeAction runtimeAction(const QJsonObject& o,const QMap<QString,PluginRuntime::Program>& modules)
    {
        auto a=actionMetadata(o,false);require(modules.contains(a.module),"Missing runtime module");
        a.program=modules.value(a.module);
        bool hasReport=false,hasOutput=false;
        for(const auto& op:a.program)
        {
            using PluginRuntime::Op;
            const auto field=QString::fromStdString(op.name);
            if(op.op==Op::Read || op.op==Op::Present)require(contextField(field),"Unknown runtime input key");
            if(op.op==Op::Set){require(runtimeField(a,field),"Runtime field not allowed for target");hasOutput=true;}
            if(op.op==Op::Frame){require(clipTarget(a.target)&&op.index==static_cast<size_t>(a.channels.size()+1),"Runtime frame width does not match channels");hasOutput=true;}
            if(op.op==Op::Report)hasReport=true;
        }
        require(a.target=="tool"?hasReport:hasOutput,"Runtime action has no output intrinsic");
        return a;
    }
    inline QString runtimeColor(double v)
    {
        require(std::isfinite(v)&&v>=0&&v<=16777215&&std::floor(v)==v,"Runtime color must be an integer RGB value");
        return QString("#%1").arg(static_cast<unsigned int>(v),6,16,QLatin1Char('0'));
    }
    inline QJsonObject runtimeFields(const RuntimeAction& a,const PluginRuntime::Output& out)
    {
        require(out.frames.empty()&&!out.fields.empty(),"Invalid runtime profile output");
        QJsonObject settings;
        for(const auto& pair:out.fields)
        {
            const auto k=QString::fromStdString(pair.first);require(runtimeField(a,k),"Invalid emitted runtime field");
            bool color=a.target=="ui"||(a.target=="particle"&&k=="color");
            if(a.target=="render")for(const auto& r:RenderRules)if(k==qstr(r.name))color=r.color;
            settings.insert(k,color?QJsonValue(runtimeColor(pair.second)):QJsonValue(pair.second));
        }
        return settings;
    }
    inline Command commandFromOutput(const RuntimeAction& a,const PluginRuntime::Output& result)
    {
        if(a.target=="tool")
        {
            require(result.reported&&result.frames.empty()&&result.fields.empty(),"Tool must report one number without scene edits");
            return {a.id,a.name,a.description,a.target,{},QJsonObject{{"target","tool"},{"report",result.report}}};
        }
        QJsonObject o{{"id",a.id},{"name",a.name},{"description",a.description},{"target",a.target}};
        if(clipTarget(a.target))
        {
            require(result.fields.empty()&&!result.frames.empty(),"Runtime clip must emit keyframe rows only");
            QJsonArray rows;
            for(const auto& row:result.frames)
            {
                require(row.size()==static_cast<size_t>(a.channels.size()+1),"Runtime keyframe row width mismatch");
                QJsonArray clean{row.at(0)};
                for(int col=0;col<a.channels.size();++col)
                {
                    const auto& r=rule(a.target,a.effect,a.channels.at(col).toString());
                    clean.append(r.color?QJsonValue(runtimeColor(row.at(size_t(col)+1))):QJsonValue(row.at(size_t(col)+1)));
                }
                rows.append(clean);
            }
            o.insert("channels",a.channels);o.insert("frames",rows);o.insert("transition",a.transition);
            if(a.target=="camera-effect")o.insert("effect",a.effect);
        }
        else
        {
            auto settings=runtimeFields(a,result);
            if(a.target=="ui"){auto profile=a.ui;profile.insert("colors",settings);settings=profile;}
            o.insert("settings",settings);
        }
        return command(o,4);
    }
    inline Command runtimeCommand(const RuntimeAction& a,const PluginRuntime::Context& input){return commandFromOutput(a,PluginRuntime::run(a.program,input));}
    inline Preset presetFromOutput(const RuntimeAction& a,const PluginRuntime::Output& result)
    {
        require(a.target=="particle","Expected runtime particle action");
        auto fields=runtimeFields(a,result);
        fields.insert("name",a.name);fields.insert("mode",a.particleMode);
        return preset(fields);
    }
    inline Preset runtimePreset(const RuntimeAction& a,const PluginRuntime::Context& input){return presetFromOutput(a,PluginRuntime::run(a.program,input));}
    inline QVector<RuntimeAction> runtimeActions(const QJsonValue& value)
    {
        require(value.isObject(),"Missing runtime object");auto object=value.toObject();exact(object,{"modules","actions"});
        require(object.value("modules").isArray()&&object.value("actions").isArray(),"Missing runtime modules/actions");
        auto modules=object.value("modules").toArray(),actions=object.value("actions").toArray();
        require(modules.size()>=1&&modules.size()<=8&&actions.size()>=1&&actions.size()<=MaxCommands,"Runtime module/action count exceeded");
        QMap<QString,PluginRuntime::Program> compiled;
        for(const auto& value:modules)
        {
            require(value.isObject(),"Invalid runtime module");auto module=value.toObject();exact(module,{"name","language","source"});
            auto name=string(module,"name",64),language=string(module,"language",32),source=string(module,"source",PluginRuntime::MaxSource);
            require(match(name,R"(^[a-z][a-z0-9_-]{0,47}\.(js|mfs)$)")&&!compiled.contains(name),"Invalid or duplicate runtime module name");
            require((language=="mfs-1"&&name.endsWith(".mfs"))||(language=="js-subset-1"&&name.endsWith(".js")),"Runtime source language does not match module");
            compiled.insert(name,PluginRuntime::compile(language.toStdString(),source.toStdString()));
        }
        QVector<RuntimeAction> out;QSet<QString> usedModules;
        for(const auto& value:actions){require(value.isObject(),"Invalid runtime action");auto a=runtimeAction(value.toObject(),compiled);usedModules.insert(a.module);out.append(std::move(a));}
        require(usedModules.size()==compiled.size(),"Unused runtime module");
        return out;
    }

    struct Package
    {
        QVector<Preset> presets;
        QVector<Command> commands;
        QVector<RuntimeAction> runtime;
        PluginKernel::Metadata platform;
        QJsonArray workspace; // Verified optional native SDK 6 UI resource
    };
    inline Package package(const QByteArray& bytes,const Entry& e)
    {
        require(!e.native()&&!bytes.isEmpty() && bytes.size()<=MaxPackage,"Plugin package size exceeded");
        require(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()==e.sha.toLatin1(),"Plugin checksum mismatch");
        QJsonParseError error;const auto doc=QJsonDocument::fromJson(bytes,&error);const auto o=doc.object();
        require(error.error==QJsonParseError::NoError && doc.isObject() && o.value("schema").toDouble()==e.api &&
            o.value("id").toString()==e.id && o.value("version").toString()==e.version &&
            o.value("api_version").toDouble()==e.api &&
            o.value("kind").toString()==(e.api==1?"particle-presets":"editor-extensions"),"Plugin manifest does not match catalog");
        if(e.api==1)require(o.value("presets").isArray(),"Missing particle presets");
        else if(e.api==4)exact(o,{"schema","id","version","api_version","kind","capabilities","presets","commands","runtime"});
        else exact(o,{"schema","id","version","api_version","kind","capabilities","presets","commands"});
        require(!o.contains("presets") || o.value("presets").isArray(),"Invalid presets array");
        require(e.api==1 || !o.contains("commands") || o.value("commands").isArray(),"Invalid commands array");
        const auto a=o.value("presets").toArray();
        const auto commands=e.api>=2?o.value("commands").toArray():QJsonArray{};
        Package out;QSet<QString> names,ids,used;
        if(e.api==4&&o.contains("runtime"))out.runtime=runtimeActions(o.value("runtime"));
        require(a.size()+commands.size()+out.runtime.size()>0 && a.size()+commands.size()+out.runtime.size()<=MaxCommands,"Package contribution count exceeded");
        for(const auto& v:a)
        {
            require(v.isObject(),"Invalid preset");
            const auto obj=v.toObject();
            if(e.api>=2)exact(obj,{"name","mode","color","rate","lifetime","speed","spread","size","opacity","radius"});
            const auto p=preset(obj);
            require(!names.contains(p.name),"Duplicate preset name");names.insert(p.name);out.presets.append(p);used.insert("particle");
        }
        for(const auto& v:commands)
        {
            require(v.isObject(),"Invalid editor command");const auto c=command(v.toObject(),e.api);
            require(!ids.contains(c.id),"Duplicate command ID");ids.insert(c.id);out.commands.append(c);used.insert(c.target);
        }
        for(const auto& r:out.runtime){require(!ids.contains(r.id),"Duplicate runtime command ID");ids.insert(r.id);used.insert(r.target);}
        require(used==e.permissions && (e.api==1 || capabilities(o.value("capabilities"))==used),
            "Declared capabilities must exactly match validated contributions");
        return out;
    }
    // Local developer preview uses a checksum computed from the selected bytes, not a remote trust assertion.
    inline Package previewPackage(const QByteArray& bytes)
    {
        require(!bytes.isEmpty() && bytes.size()<=MaxPackage,"Local package exceeds size limit");
        const auto d=QJsonDocument::fromJson(bytes);require(d.isObject(),"Invalid local package JSON");const auto o=d.object();
        const auto api=o.value("api_version").toInt();
        require((api>=2 && api<=5) && o.value("api_version").toDouble()==api,"Developer preview requires SDK 2–5");
        Entry e;e.api=api;e.id=string(o,"id",64);e.version=string(o,"version",32);
        require(match(e.id,R"(^[a-z][a-z0-9-]{1,30}\.[a-z][a-z0-9-]{1,30}$)") &&
            match(e.version,R"(^(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})\.(0|[1-9][0-9]{0,5})$)"),"Invalid local package identity");
        e.permissions=capabilities(o.value("capabilities"));
        for(const auto& c:e.permissions)require(allowedCapability(c,e.api)&&(!e.native()||e.api>=6||c!="render-output")&&(e.api!=5||e.native()||(c!="tool"&&c!="render-output")),"Capability requires a different SDK package type");
        e.sha=QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex());
        return package(bytes,e);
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

