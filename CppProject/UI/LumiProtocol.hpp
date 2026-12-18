#pragma once
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QString>
#include <QRegularExpression>

namespace MotionForge::AI {
struct LumiResponse {
    QString markdown;
    QJsonArray blocks, edits;
    QString warning;
};
inline bool boundedUiValue(const QJsonValue& value,int depth,int& count) {
    if(depth>12||++count>2048)return false;
    if(value.isString())return value.toString().size()<=12000;
    if(value.isArray())for(const auto& item:value.toArray())if(!boundedUiValue(item,depth+1,count))return false;
    if(value.isObject()){
        const auto object=value.toObject();
        for(auto it=object.begin();it!=object.end();++it)
            if(it.key().size()>80||!boundedUiValue(it.value(),depth+1,count))return false;
    }
    return true;
}
inline LumiResponse decodeLumiResponse(const QString& answer) {
    LumiResponse result;result.markdown=answer;
    // Only a final fenced protocol envelope is interpreted. No HTML, scripts,
    // arbitrary action URLs, or commands can be executed by this parser.
    const QRegularExpression opening(QStringLiteral("(?:^|\\n)```(lumi-ui|mf-ui)[ \\t]*\\r?\\n"));
    auto matches=opening.globalMatch(answer);
    QRegularExpressionMatch marker;
    while(matches.hasNext())marker=matches.next();
    if(!marker.hasMatch())return result;
    const int begin=marker.capturedEnd();
    const int end=answer.indexOf(QStringLiteral("\n```"),begin);
    result.markdown=answer.left(marker.capturedStart()).trimmed();
    if(end<0 || !answer.mid(end+4).trimmed().isEmpty() || end-begin>65536) {
        result.warning="Structured response is incomplete or exceeds its limit.";return result;
    }
    QJsonParseError parseError;
    const auto document=QJsonDocument::fromJson(answer.mid(begin,end-begin).trimmed().toUtf8(),&parseError);
    if(parseError.error!=QJsonParseError::NoError||!document.isObject()){
        result.warning="Invalid structured response. No UI actions were accepted.";return result;
    }
    const auto object=document.object();
    const bool legacy=marker.captured(1)=="mf-ui"&&object.value("version").toInt()==1;
    const bool current=marker.captured(1)=="lumi-ui"&&object.value("protocol").toString()=="lumi.ui"&&object.value("version").toString()=="1.0";
    int count=0;
    if((!legacy&&!current)||!object.value("blocks").isArray()||object.value("blocks").toArray().size()>32||
       !boundedUiValue(object,0,count)|| (object.contains("edits")&&(!object.value("edits").isArray()||object.value("edits").toArray().size()>64))){
        result.warning="Unsupported or invalid Lumi UI envelope. No UI actions were accepted.";return result;
    }
    for(const auto& value:object.value("blocks").toArray()){
        if(!value.isObject()||!value.toObject().value("type").isString()){
            result.warning="Invalid component record. No UI actions were accepted.";return result;
        }
    }
    result.blocks=object.value("blocks").toArray();result.edits=object.value("edits").toArray();
    return result;
}
}
