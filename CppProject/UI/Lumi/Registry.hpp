#pragma once
#include "Provider.hpp"
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPointer>
#include <QTimer>
#include <QDateTime>
#include <QSet>

namespace MotionForge::AI {
struct Connection {
    QString status="Not connected", synced;
    QList<Model> models;
    QPointer<QNetworkReply> pending;
    bool manual=false;
};

class Registry : public QObject {
    QNetworkAccessManager network;
    void persist() {
        QJsonArray items;
        for(const auto& p:providers) if(p.custom())
            items.append(QJsonObject{{"id",p.id},{"name",p.name},{"base",p.base},{"auth",p.auth},{"api",p.compatibility}});
        preferences().setValue("custom",QJsonDocument(items).toJson(QJsonDocument::Compact));
    }
    void page(Provider p, QString suffix, QMap<QString,Model> collected={}, int depth=0) {
        const auto id=p.id;
        auto* r=network.get(p.request(suffix));
        states[id].pending=r;
        r->setReadBufferSize(8*1024*1024+1);
        connect(r,&QNetworkReply::readyRead,r,[r]{if(r->bytesAvailable()>8*1024*1024) r->abort();});
        QTimer::singleShot(20000,r,[r]{if(r->isRunning()) r->abort();});
        connect(r,&QNetworkReply::finished,this,[this,p,id,r,suffix,collected,depth]() mutable {
            r->deleteLater();
            if(states.value(id).pending!=r) return;
            auto& s=states[id];
            s.pending=nullptr;
            const int code=r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const auto obj=QJsonDocument::fromJson(r->isOpen()?r->readAll():QByteArray()).object();
            if(r->error()!=QNetworkReply::NoError || code!=200 || obj.contains("error")) {
                s.manual=p.custom() && (code==404 || code==405 || code==501);
                s.status=s.manual?"Listing unsupported. Enter a model ID to test.":failure(code);
            } else if(suffix=="/key") {
                if(obj["data"].isObject()) return page(p,"/models");
                s.status="Invalid key response";
            } else {
                auto data=obj[p.id=="gemini"?"models":"data"];
                if(!data.isArray()) {s.status="Malformed model list"; changed(); return;}
                const auto list=data.toArray();
                for(const auto& item:list) {
                    auto m=normalize(id,item.toObject());
                    if(!m.id.isEmpty()) collected.insert(m.id,m);
                }
                const bool cursor=obj["has_more"].toBool();
                auto next=cursor?obj["last_id"].toString():obj["nextPageToken"].toString();
                if(cursor && next.isEmpty() && !list.isEmpty()) next=list.last().toObject()["id"].toString();
                if(depth>=100 || collected.size()>20000 || (cursor && next.isEmpty())) s.status="Invalid pagination or too many models";
                else if(!next.isEmpty()) return page(p,"/models?"+QString(cursor?"after=":"pageToken=")+QString::fromLatin1(QUrl::toPercentEncoding(next)),collected,depth+1);
                else {
                    s.models=collected.values();
                    s.status=s.models.isEmpty()?"No compatible models":"Connected";
                    s.synced=QDateTime::currentDateTime().toString(Qt::ISODate);
                }
            }
            changed();
        });
    }
public:
    QList<Provider> providers=builtins();
    QMap<QString,Connection> states;
    std::function<void()> changed=[] {};
    explicit Registry(QObject* parent=nullptr):QObject(parent) {
        for(auto v:QJsonDocument::fromJson(preferences().value("custom").toByteArray()).array()) {
            auto o=v.toObject();
            Provider p{o["id"].toString(),o["name"].toString(),o["base"].toString(),o["auth"].toString(),o["api"].toString()};
            if(p.custom() && !QUuid(p.id.mid(7)).isNull() && p.valid()) providers.append(p);
        }
        for(const auto& p:providers) if(!apiKey(p.id).isEmpty() || p.auth=="None") discover(p);
    }
    Provider find(const QString& id) const {
        for(const auto& p:providers) if(p.id==id) return p;
        return {};
    }
    void cancel(const QString& id) {
        auto& s=states[id];
        auto previous=s.pending;
        s.pending=nullptr;
        s.models.clear(); s.manual=false; s.status="Not connected";
        if(previous) previous->abort();
    }
    void discover(const Provider& p) {
        cancel(p.id);
        if(p.valid() && (p.auth=="None" || !apiKey(p.id).isEmpty())) {
            states[p.id].status="Connecting";
            page(p,p.id=="openrouter"?"/key":"/models");
        }
        changed();
    }
    bool update(const Provider& p,const QString& key,const QJsonObject& headers) {
        if(!p.valid() || !Provider::safeHeaders(headers) || key.contains(QRegularExpression("[^!-~]"))) return false;
        const auto old=find(p.id);
        if(old.base!=p.base && !old.id.isEmpty() && ((!key.isEmpty() && key==apiKey(p.id)) ||
            (!headers.isEmpty() && headers==old.headers()))) return false;
        const QString previous=apiKey(p.id);
        if(!saveKey(p.id,key)) return false;
        if(p.custom()) {
            if(!saveKey(p.secretHeaders(),headers.isEmpty()?QString():QString::fromUtf8(compact(headers)))) {
                saveKey(p.id,previous); return false;
            }
            if(old.id.isEmpty()) providers.append(p);
            else for(auto& item:providers) if(item.id==p.id) item=p;
            persist();
        }
        discover(p); return true;
    }
    bool erase(Provider p) {
        if(!p.custom() || !saveKey(p.id,{}) || !saveKey(p.secretHeaders(),{})) return false;
        cancel(p.id); states.remove(p.id);
        for(int i=providers.size()-1;i>=0;--i) if(providers[i].id==p.id) providers.removeAt(i);
        auto prefs=preferences();
        prefs.remove("models/"+p.id);
        if(prefs.value("provider").toString()==p.id) prefs.remove("provider");
        for(auto field:{"recent","favorites"}) {
            QStringList keep;
            for(auto k:prefs.value(field).toStringList()) if(!k.startsWith(p.id+"|")) keep<<k;
            prefs.setValue(field,keep);
        }
        persist(); changed(); return true;
    }
    void testManual(Provider p,QString id) {
        auto& s=states[p.id];
        auto model=normalize(p.id,{{"id",id}});
        if(!s.manual || s.pending || model.id.isEmpty()) return;
        QJsonArray input{QJsonObject{{"role","user"},{"content","Hi"}}};
        auto* r=network.post(p.request("/chat/completions"),compact({{"model",id},{"messages",input},{"max_tokens",1}}));
        s.status="Connecting"; s.pending=r; s.models.clear();
        QTimer::singleShot(20000,r,[r]{if(r->isRunning()) r->abort();});
        r->setReadBufferSize(65536);
        connect(r,&QNetworkReply::finished,this,[this,r,p,model]{
            r->deleteLater();
            if(states.value(p.id).pending!=r) return;
            auto& state=states[p.id]; state.pending=nullptr;
            if(!r->error() && !QJsonDocument::fromJson(r->readAll()).object()["choices"].toArray().isEmpty()) {
                state.models={model}; state.status="Connected";
                state.synced=QDateTime::currentDateTime().toString(Qt::ISODate);
            } else state.status=failure(r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt());
            changed();
        });
        changed();
    }
};
}
