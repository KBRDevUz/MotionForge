#pragma once
#include "Credentials.hpp"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QUrlQuery>
#include <QUuid>
#include <QIcon>

namespace MotionForge::AI {
inline QByteArray compact(const QJsonObject& o) { return QJsonDocument(o).toJson(QJsonDocument::Compact); }

struct Provider {
    QString id, name, base;
    QString auth = "Bearer", compatibility = "OpenAI";
    bool custom() const { return id.startsWith("custom-"); }
    QIcon icon() const { return QIcon(":/Lumi/"+id+".png"); }
    QString secretHeaders() const { return id+"-headers"; }
    QJsonObject headers() const { return QJsonDocument::fromJson(apiKey(secretHeaders()).toUtf8()).object(); }

    bool valid() const {
        QUrl url(base,QUrl::StrictMode);
        const auto host=url.host();
        const bool local=host=="localhost" || host=="127.0.0.1" || host=="::1";
        return !name.trimmed().isEmpty() && !host.isEmpty() && !url.authority().contains('@') &&
            !url.hasQuery() && !url.hasFragment() && !base.contains('\\') && !base.contains('%') &&
            !base.contains("..") && (url.scheme()=="https" || (local && url.scheme()=="http")) &&
            (auth=="None" || auth=="Bearer" || auth=="X-API-Key" || auth=="x-goog-api-key");
    }
    static bool safeHeaders(const QJsonObject& values) {
        static const QRegularExpression allowed("^X-[A-Za-z0-9-]{1,60}$",QRegularExpression::CaseInsensitiveOption);
        for(auto i=values.begin();i!=values.end();++i) {
            if(!allowed.match(i.key()).hasMatch() || i.key().startsWith("x-forwarded",Qt::CaseInsensitive)
                || i.key().compare("x-api-key",Qt::CaseInsensitive)==0 || !i.value().isString()
                || i.value().toString().contains(QRegularExpression("[^ -~]"))) return false;
        }
        return compact(values).size()<=2000;
    }
    QNetworkRequest request(const QString& suffix) const {
        QNetworkRequest r{QUrl(base+suffix)};
        r.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::ManualRedirectPolicy);
        r.setAttribute(QNetworkRequest::CookieLoadControlAttribute,QNetworkRequest::Manual);
        r.setAttribute(QNetworkRequest::CookieSaveControlAttribute,QNetworkRequest::Manual);
        r.setAttribute(QNetworkRequest::AuthenticationReuseAttribute,QNetworkRequest::Manual);
        r.setHeader(QNetworkRequest::ContentTypeHeader,"application/json");
        if(custom()) {
            const auto extra=headers();
            if(safeHeaders(extra)) for(auto i=extra.begin();i!=extra.end();++i)
                r.setRawHeader(i.key().toLatin1(),i.value().toString().toLatin1());
        }
        const auto key=apiKey(id).toUtf8();
        if(auth=="Bearer") r.setRawHeader("Authorization","Bearer "+key);
        else if(auth!="None") r.setRawHeader(auth.toLatin1(),key);
        return r;
    }
};

inline QList<Provider> builtins() {
    return {{"openai","OpenAI","https://api.openai.com/v1"},
        {"gemini","Google Gemini","https://generativelanguage.googleapis.com/v1beta","x-goog-api-key"},
        {"deepseek","DeepSeek","https://api.deepseek.com"},
        {"groq","Groq","https://api.groq.com/openai/v1"},
        {"grok","xAI / Grok","https://api.x.ai/v1"},
        {"mistral","Mistral AI","https://api.mistral.ai/v1"},
        {"openrouter","OpenRouter","https://openrouter.ai/api/v1"}};
}

struct Model {
    QString provider,id,name;
    QJsonObject metadata;
    QString key() const {return provider+"|"+id;}
    QString details() const {return id+"  "+QString::fromUtf8(compact(metadata));}
};

inline Model normalize(const QString& provider,const QJsonObject& raw) {
    const bool gemini=provider=="gemini";
    QString id=raw[gemini?"name":"id"].toString();
    if(gemini && id.startsWith("models/")) id.remove(0,7);
    static const QRegularExpression validId("^[a-zA-Z0-9_][a-zA-Z0-9/_.:@+-]{0,255}$");
    static const QRegularExpression excluded("(^|[/_.:-])(embed(ding|dings)?|whisper|tts|moderation|dall-e|image(gen)?|imagen|audio|realtime|transcribe|rerank(er)?|sora|veo|babbage|davinci|guard|safeguard|ocr|speech|omni-moderation)([0-9/_.:-]|$)",QRegularExpression::CaseInsensitiveOption);
    const auto caps=raw["capabilities"].toObject(), arch=raw["architecture"].toObject();
    const auto output=arch["output_modalities"].toArray();
    if(!validId.match(id).hasMatch() || id.contains("..") || excluded.match(id).hasMatch() ||
        (gemini && !raw["supportedGenerationMethods"].toArray().contains("generateContent")) ||
        !caps["completion_chat"].toBool(true) || !raw["active"].toBool(true) ||
        (!output.isEmpty() && !output.contains("text"))) return {};
    QJsonObject meta;
    for(auto field:{"context_length","inputTokenLimit","outputTokenLimit","context_window","max_context_length","active","streaming","reasoning","vision","tool_calling"})
        if(raw[field].isDouble() || raw[field].isBool()) meta.insert(field,raw[field]);
    for(auto field:{"input_modalities","output_modalities"}) {
        auto value=arch.contains(field)?arch[field]:raw[field];
        if(value.isArray()) meta.insert(field,value);
    }
    if(meta["output_modalities"].isArray() && !meta["output_modalities"].toArray().contains("text")) return {};
    for(auto field:{"function_calling","vision","reasoning","streaming"})
        if(caps[field].isBool()) meta.insert(field,caps[field]);
    for(auto field:{"tools","reasoning"}) if(raw["supported_parameters"].toArray().contains(field)) meta.insert(field,true);
    if(meta["input_modalities"].toArray().contains("image")) meta.insert("vision",true);
    return {provider,id,raw[gemini?"displayName":"name"].toString(id).left(128),meta};
}

inline QString failure(int code) {
    if(code==401 || code==403) return "Invalid API key or access denied";
    if(code==429) return "Rate limited. Retry later";
    if(code>=300 && code<400) return "Redirect blocked";
    if(!code) return "Network error. Check the host and TLS certificate";
    return QString("Provider unavailable (HTTP %1)").arg(code);
}
}
