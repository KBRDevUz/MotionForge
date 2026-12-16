#pragma once
#include "PluginCatalog.hpp"

namespace MotionForge::Plugins
{
    // Optional signed SDK 6 resource. No new manifest or worker protocol version.
    inline QJsonArray workspaceLayout(const QJsonObject& layout,const QVector<RuntimeAction>& actions)
    {
        exact(layout,{"schema","buttons"});
        require(layout.value("schema").toDouble()==1 && layout.value("buttons").isArray(),"Invalid workspace layout");
        const auto buttons=layout.value("buttons").toArray();
        require(buttons.size()>=1 && buttons.size()<=12,"Workspace button limit (1–12)");
        QSet<QString> ids;
        auto identifier=[](const QJsonObject& o,const char* key){
            auto id=string(o,key,48);
            require(match(id,"^[a-z][a-z0-9-]{0,47}$"),"Invalid workspace identifier");
            return id;
        };
        auto caption=[](const QJsonObject& o,const char* key,int limit){
            auto s=string(o,key,limit);
            require(!s.contains('\n')&&!s.contains('\r')&&!s.trimmed().isEmpty(),"Invalid workspace caption");
            return s;
        };
        int toolbarCount=0;
        for(const auto& item:buttons)
        {
            require(item.isObject(),"Invalid workspace button");
            auto b=item.toObject();
            exact(b,{"id","label","placement","action","modal"});
            auto id=identifier(b,"id"), action=identifier(b,"action");
            require(!ids.contains(id),"Duplicate workspace button");ids.insert(id);
            caption(b,"label",40);
            auto place=string(b,"placement",16);
            require(place=="toolbar"||place=="workspace","Unknown workspace placement");
            if(place=="toolbar")require(++toolbarCount<=3,"At most three toolbar buttons per package");
            auto found=std::find_if(actions.begin(),actions.end(),[&](const RuntimeAction& a){return a.id==action;});
            require(found!=actions.end()&&found->target!="particle"&&found->target!="render-output","Workspace button must bind to a supported action in this package");
            if(!b.contains("modal"))continue;
            require(b.value("modal").isObject(),"Invalid workspace modal");
            auto m=b.value("modal").toObject();
            exact(m,{"title","description","columns","size","submit","controls"});
            caption(m,"title",80);string(m,"description",512);caption(m,"submit",32);
            const auto columns=m.value("columns").toDouble();
            require(columns==1||columns==2,"Workspace modal columns: 1 or 2");
            auto size=string(m,"size",16);require(size=="compact"||size=="wide","Unknown workspace modal size");
            require(m.value("controls").isArray(),"Missing workspace controls");
            auto controls=m.value("controls").toArray();
            require(controls.size()<=16,"Workspace control limit (16)");
            QSet<QString> fields;
            for(const auto& value:controls)
            {
                require(value.isObject(),"Invalid workspace control");
                auto f=value.toObject();auto type=string(f,"type",16);
                if(type=="heading"||type=="text"){
                    exact(f,{"type","label"});string(f,"label",type=="heading"?80:512);continue;
                }
                if(type=="separator"){exact(f,{"type"});continue;}
                auto field=identifier(f,"id");
                require(!fields.contains(field),"Duplicate workspace control");fields.insert(field);
                caption(f,"label",80);
                if(type=="number"){
                    exact(f,{"type","id","label","min","max","default","step"});
                    auto number=[&](const char* k){
                        const auto v=f.value(k);const auto n=v.toDouble();
                        require(v.isDouble()&&std::isfinite(n)&&std::abs(n)<=1000000&&std::abs(n*1000-std::round(n*1000))<1e-6,"Workspace numeric values must have at most 3 decimal places");
                        return n;
                    };
                    auto low=number("min"),high=number("max"),initial=number("default"),step=number("step");
                    require(low<high&&initial>=low&&initial<=high&&step>0&&step<=high-low,"Invalid workspace number range");
                }else if(type=="switch"){
                    exact(f,{"type","id","label","default"});require(f.value("default").isBool(),"Invalid switch default");
                }else if(type=="select"){
                    exact(f,{"type","id","label","default","options"});
                    auto options=f.value("options").toArray();
                    require(f.value("options").isArray()&&options.size()>=1&&options.size()<=12,"Workspace select options (1–12)");
                    QSet<QString> labels;
                    for(const auto& o:options){
                        auto s=o.toString();
                        require(o.isString()&&!s.trimmed().isEmpty()&&s.size()<=80&&!s.contains(QChar(0))&&!s.contains('\n')&&!s.contains('\r')&&!labels.contains(s),"Invalid or duplicate select option");
                        labels.insert(s);
                    }
                    const auto index=f.value("default").toDouble(-1);
                    require(f.value("default").isDouble()&&index>=0&&index<options.size()&&std::floor(index)==index,"Invalid select default index");
                }else require(false,"Unknown workspace control type");
            }
        }
        return buttons;
    }
}
