#pragma once
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QSet>
#include <QSettings>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QObject>
#include <QUuid>
#include <functional>
#include <memory>

namespace MotionForge::AI {
struct Provider {
    QString name, category, base;
    bool gateway, configurable, optionalKey;
};
inline QSettings preferences() { return QSettings("KBRDevUz","MotionForge AI"); }
inline QMap<QString,Provider>& providerRegistry() {
    static QMap<QString,Provider> entries=[] {
    QMap<QString,Provider> result{
        {"openai",{"OpenAI","Cloud","https://api.openai.com/v1",true,false,false}},
        {"gemini",{"Google Gemini","Cloud","https://generativelanguage.googleapis.com/v1beta",true,false,false}},
        {"groq",{"Groq","Cloud","https://api.groq.com/openai/v1",true,false,false}},
        {"grok",{"xAI Grok","Cloud","https://api.x.ai/v1",true,false,false}},
        {"deepseek",{"DeepSeek","Cloud","https://api.deepseek.com/v1",true,false,false}},
        {"mistral",{"Mistral","Cloud","https://api.mistral.ai/v1",true,false,false}},
        {"openrouter",{"OpenRouter","Cloud","https://openrouter.ai/api/v1",true,false,false}},
        {"ollama",{"Ollama","Local","http://127.0.0.1:11434/v1",false,true,true}},
        {"lmstudio",{"LM Studio","Local","http://127.0.0.1:1234/v1",false,true,true}},
        {"llamacpp",{"llama.cpp","Local","http://127.0.0.1:8080/v1",false,true,true}},
        {"aihorde",{"AI Horde","Community","https://oai.aihorde.net/v1",false,false,true}},
        {"kilo",{"Kilo AI Gateway","Cloud","https://ai-gateway.kilo.ai/api/v1",false,false,true}},
        {"grexlabs",{"GrexLabs","Cloud","https://www.grexlabs.in/api/v1",false,false,true}},
        {"jarvisclaw",{"JarvisClaw","Cloud","https://api.jarvisclaw.ai/v1",false,false,true}},
        {"custom",{"OpenAI-compatible endpoint","Custom","",false,true,true}}
    };
    auto prefs=preferences(); prefs.beginGroup("customProviders");
    for(const auto& id:prefs.childKeys()) {
        const auto name=prefs.value(id).toString().trimmed();
        if(id.startsWith("custom-")&&!name.isEmpty()&&name.size()<=80&&result.size()<79)
            result.insert(id,{name,"Custom","",false,true,true});
    }
    return result;
    }();
    return entries;
}
inline const QMap<QString,Provider>& providers() { return providerRegistry(); }
inline bool isCustom(const QString& id) { return id=="custom"||id.startsWith("custom-"); }
inline QString addCustomProvider(QString name) {
    name=name.trimmed(); if(name.isEmpty()||name.size()>80||providers().size()>=79)return {};
    const auto id="custom-"+QUuid::createUuid().toString(QUuid::WithoutBraces);
    providerRegistry().insert(id,{name,"Custom","",false,true,true});
    preferences().setValue("customProviders/"+id,name);return id;
}
inline void eraseCustomProvider(const QString& id) {
    if(!id.startsWith("custom-")||!providers().contains(id))return;
    auto prefs=preferences();
    for(const auto& group:{"customProviders/","endpoints/","catalog/","catalogMeta/","models/","favorites/","configured/","lastSync/"})prefs.remove(QString(group)+id);
    if(prefs.value("provider").toString()==id)prefs.remove("provider");
    providerRegistry().remove(id);
}
inline QString endpointFor(const QString& p) {
    const auto cfg=providers().value(p);
    return cfg.configurable ? preferences().value("endpoints/"+p,cfg.base).toString() : cfg.base;
}
inline QUrl apiUrl(const QString& base,const QString& path) {
    const QUrl url(base.trimmed(),QUrl::StrictMode);
    if(!url.isValid() || url.host().isEmpty() || !url.userInfo().isEmpty() || url.hasQuery() || url.hasFragment()) return {};
    const bool loopback=url.host()=="localhost" || url.host()=="127.0.0.1" || url.host()=="::1";
    if(url.scheme()!="https" && !(url.scheme()=="http" && loopback)) return {};
    auto result=url;
    QString prefix=url.path();
    while(prefix.endsWith('/')) prefix.chop(1);
    result.setPath(prefix+path);
    return result;
}
inline QString modelFor(const QString& p) { return preferences().value("models/"+p).toString(); }
inline QStringList cachedModels(const QString& p) { return preferences().value("catalog/"+p).toStringList(); }
inline QJsonObject cachedModelMetadata(const QString& p) {
    return QJsonDocument::fromJson(preferences().value("catalogMeta/"+p).toByteArray()).object();
}
inline bool freeModel(const QString& p,const QString& id) {
    if(p=="aihorde") return true;
    if(providers().value(p).category=="Local") {
        const auto host=QUrl(endpointFor(p)).host();
        return host=="localhost"||host=="127.0.0.1"||host=="::1";
    }
    return (p=="openrouter"&&(id.endsWith(":free")||id=="openrouter/free"))||
           (p=="kilo"&&(id.endsWith(":free")||id=="kilo-auto/free"));
}
inline bool supportsThinking(const QString& p,const QString& id) {
    // Only enable an advertised capability when our request route supports it.
    if(p!="openrouter") return false;
    const auto params=cachedModelMetadata(p).value(id).toArray();
    return params.contains(QJsonValue("reasoning"))||params.contains(QJsonValue("reasoning_effort"));
}
inline void saveCatalog(const QString& p,const QStringList& ids,const QJsonObject& metadata) {
    auto prefs=preferences();prefs.setValue("catalog/"+p,ids);
    prefs.setValue("catalogMeta/"+p,QJsonDocument(metadata).toJson(QJsonDocument::Compact));
}
inline QStringList favorites(const QString& p) { return preferences().value("favorites/"+p).toStringList(); }
inline void toggleFavorite(const QString& p,const QString& model) {
    if(model.isEmpty()) return;
    auto f=favorites(p);
    if(f.contains(model)) f.removeAll(model); else { f.prepend(model); if(f.size()>128) f.removeLast(); }
    preferences().setValue("favorites/"+p,f);
}
inline QNetworkRequest authorizedRequest(const QUrl& url,const QString& provider,const QString& key) {
    QNetworkRequest req(url);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::ManualRedirectPolicy);
    if(provider=="gemini" && !key.isEmpty()) req.setRawHeader("x-goog-api-key",key.toUtf8());
    else if(!key.isEmpty()) req.setRawHeader("Authorization","Bearer "+key.toUtf8());
    else if(provider=="aihorde") req.setRawHeader("Authorization","Bearer 0000000000");
    return req;
}
inline QStringList parseModelList(const QString& provider,const QByteArray& bytes) {
    const auto doc=QJsonDocument::fromJson(bytes);
    if(!doc.isObject()) return {};
    const auto models=doc.object().value(provider=="gemini"?"models":"data").toArray();
    QStringList result; QSet<QString> seen;
    for(const auto& entry:models) {
        const auto obj=entry.toObject();
        QString id;
        if(provider=="gemini") {
            if(!obj.value("supportedGenerationMethods").toArray().contains(QJsonValue("generateContent"))) continue;
            id=obj.value("name").toString();
            if(id.startsWith("models/")) id.remove(0,7);
        } else {
            id=obj.value("id").toString();
            const auto architecture=obj.value("architecture").toObject();
            const auto output=architecture.value("output_modalities").toArray();
            if(!output.isEmpty()&&!output.contains(QJsonValue("text"))) continue;
            // Some compatible APIs do not include modality metadata. Exclude known non-chat families.
            const auto lower=id.toLower();
            if(lower.contains("embedding")||lower.contains("rerank")||lower.contains("whisper")||
               lower.contains("text-to-speech")||lower.contains("dall-e")||lower.contains("moderation")||
               lower.startsWith("tts-")||lower.startsWith("gpt-image")) continue;
        }
        if(id.isEmpty()||id.size()>256||seen.contains(id)) continue;
        seen.insert(id); result.append(id);
        
    }
    result.sort(Qt::CaseInsensitive); return result;
}
// Bounded pagination on the same trusted endpoint only; never forward credentials
// to URLs returned by a remote provider.
struct CatalogFetch : QObject {
    QNetworkAccessManager& network;
    QString provider,key;
    QUrl base;
    QStringList ids;
    QSet<QString> seen,tokens;
    QJsonObject metadata;
    int pages=0;
    std::function<void(QStringList,QString,QJsonObject)> completed;
    CatalogFetch(QNetworkAccessManager& n,QObject* owner,const QString& p,const QString& k,
                 const QUrl& url,std::function<void(QStringList,QString,QJsonObject)> cb)
        :QObject(owner),network(n),provider(p),key(k),base(url),completed(std::move(cb)) {}
    void finish(const QString& error) {
        ids.sort(Qt::CaseInsensitive);
        auto callback=std::move(completed);
        deleteLater();
        callback(error.isEmpty()?ids:QStringList{},error,error.isEmpty()?metadata:QJsonObject{});
    }
    void page(const QString& token=QString()) {
        if(++pages>32 || (!token.isEmpty()&&tokens.contains(token))) {
            finish("Provider catalog pagination did not complete.");return;
        }
        if(!token.isEmpty())tokens.insert(token);
        auto url=base;
        QUrlQuery query;
        if(provider=="gemini") {
            query.addQueryItem("pageSize","1000");
            if(!token.isEmpty())query.addQueryItem("pageToken",token);
        } else if(!token.isEmpty())query.addQueryItem("after",token);
        if(!query.isEmpty())url.setQuery(query);
        auto req=authorizedRequest(url,provider,key);
        req.setRawHeader("Accept","application/json");
        auto* reply=network.get(req);
        auto* timer=new QTimer(reply);
        timer->setSingleShot(true);timer->start(20000);
        QObject::connect(timer,&QTimer::timeout,reply,&QNetworkReply::abort);
        QObject::connect(reply,&QNetworkReply::downloadProgress,reply,[reply](qint64 received,qint64 total){
            if(received>8*1024*1024||total>8*1024*1024)reply->abort();
        });
        QObject::connect(reply,&QNetworkReply::finished,this,[this,reply]{
            const int code=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const auto data=reply->readAll();const auto err=reply->error();reply->deleteLater();
            if(err!=QNetworkReply::NoError||code!=200||data.size()>8*1024*1024) {
                const QString reason=code==401||code==403?"Invalid API key or access denied.":code==429?"Rate limited. Try again later.":code>=500?"Provider unavailable.":code==0?"Network error or timeout.":"Unexpected provider response.";
                finish(QString("%1 (HTTP %2)").arg(reason).arg(code));return;
            }
            const auto doc=QJsonDocument::fromJson(data);
            if(!doc.isObject()){finish("Invalid provider catalog.");return;}
            const auto root=doc.object();
            const auto entries=root.value(provider=="gemini"?"models":"data");
            if(!entries.isArray()){finish("Provider did not return a model list.");return;}
            for(const auto& id:parseModelList(provider,data))if(!seen.contains(id)&&
                !(provider=="kilo"&&key.isEmpty()&&!freeModel(provider,id))){
                seen.insert(id);ids.append(id);
            }
            // Retain the provider's advertised request capabilities; no guessed
            // capabilities or hardcoded cloud model identifiers.
            if(provider=="openrouter")for(const auto& entry:entries.toArray()){
                const auto obj=entry.toObject();const auto id=obj.value("id").toString();
                if(seen.contains(id))metadata.insert(id,obj.value("supported_parameters").toArray());
            }
            if(ids.size()>20000){finish("Provider catalog exceeds 20000 chat models.");return;}
            QString next;
            if(provider=="gemini")next=root.value("nextPageToken").toString();
            else if(root.value("has_more").toBool()) {
                next=root.value("last_id").toString();
                if(next.isEmpty()&&!entries.toArray().isEmpty())next=entries.toArray().last().toObject().value("id").toString();
                if(next.isEmpty()){finish("Provider returned an incomplete catalog.");return;}
            }
            if(!next.isEmpty()){
                if(next.size()>4096){finish("Invalid catalog continuation token.");return;}
                page(next);return;
            }
            finish(ids.isEmpty()?QString("Server returned no compatible chat models."):QString());
        });
    }
};
inline void discoverModelCatalog(QNetworkAccessManager& network,QObject* receiver,const QString& provider,
                                 const QString& base,const QString& key,
                                 std::function<void(QStringList,QString,QJsonObject)> completed) {
    const auto url=apiUrl(base,"/models");
    if(url.isEmpty()){completed({},"Use HTTPS or a loopback HTTP API base URL.",{});return;}
    (new CatalogFetch(network,receiver,provider,key,url,std::move(completed)))->page();
}
inline void discoverModels(QNetworkAccessManager& network,QObject* receiver,const QString& provider,
                           const QString& base,const QString& key,std::function<void(QStringList,QString)> completed) {
    discoverModelCatalog(network,receiver,provider,base,key,[completed](QStringList ids,QString error,QJsonObject){completed(ids,error);});
}
}
