#pragma once
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QString>
#include <QRegularExpression>
#include "CharacterMotionJson.hpp"
#include "CharacterPresets.hpp"

namespace MotionForge::AI {
struct LumiResponse {
    QString markdown;
    QJsonArray blocks, edits;
    QString warning, characterPreset, characterAttachTo;
    QJsonObject characterMotion;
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
// Presentation blocks are data only. Invalid supported schemas invalidate
// the envelope. Unknown types still use a safe, non-interactive fallback.
inline bool validUiBlock(const QJsonObject& block){
    const auto kind=block.value("type").toString();
    if(kind.isEmpty()||kind.size()>80)return false;
    for(const auto& field:{"title","content","text","language"})
        if(block.contains(field)&&!block.value(field).isString())return false;
    if(kind=="list"||kind=="checklist"){
        const auto items=block.value("items");if(!items.isArray()||items.toArray().size()>30)return false;
        for(const auto& item:items.toArray())
            if(!item.isString()&&(!item.isObject()||!item.toObject().value("label").isString()))return false;
    }
    if(kind=="table"||kind=="comparison"){
        const auto rows=block.value("rows"),columns=block.value("columns");
        if(!rows.isArray()||rows.toArray().size()>30)return false;
        if(block.contains("columns")&&(!columns.isArray()||columns.toArray().size()>8))return false;
        for(const auto& column:columns.toArray())if(!column.isString())return false;
        int width=columns.toArray().size();
        for(const auto& row:rows.toArray()){
            const auto cells=row.toArray();
            if(!row.isArray()||cells.isEmpty()||cells.size()>8)return false;
            if(width==0)width=cells.size();
            if(cells.size()!=width)return false;
            for(const auto& cell:cells)if(!cell.isString()&&!cell.isDouble())return false;
        }
    }
    if(kind=="code_block"&&!block.value("content").isString()&&!block.value("text").isString())return false;
    return true;
}
// Providers sometimes send the wire envelope as raw JSON or use a normal
// JSON fence. Only the exact Lumi signature opts these forms into rendering;
// unlike the explicit protocol fence, they can never propose scene edits.
struct LumiWireRegion {
    int start=-1,payload=-1,end=-1,after=-1;
    QString kind;
};
inline bool startsLumiJson(const QString& answer,int from,bool partial) {
    static const QRegularExpression space(QStringLiteral("\\s+"));
    const QString signature=QStringLiteral("{\"protocol\":\"lumi.ui\"");
    const QString sample=answer.mid(from,512);
    static const QRegularExpression header(QStringLiteral("^\\s*\\{\\s*\"protocol\"\\s*:\\s*\"lumi\\.ui\""));
    if(header.match(sample).hasMatch())return true;
    if(!partial)return false;
    QString beginning=sample;
    beginning.remove(space);
    return !beginning.isEmpty()&&signature.startsWith(beginning);
}
inline LumiWireRegion lumiWireRegion(const QString& answer,bool streaming=false) {
    static const QRegularExpression fence(QStringLiteral("^ {0,3}(`{3,}|~{3,})(.*)$"));
    LumiWireRegion wire;
    QString delimiter;
    for(int start=0;start<answer.size();){
        const int newline=answer.indexOf('\n',start);
        const int end=newline<0?answer.size():newline;
        const int next=newline<0?end:end+1;
        QString line=answer.mid(start,end-start);
        if(line.endsWith('\r'))line.chop(1);
        const auto match=fence.match(line);
        if(!delimiter.isEmpty()){
            if(match.hasMatch()&&match.captured(1).front()==delimiter.front()&&
               match.capturedLength(1)>=delimiter.size()&&match.captured(2).trimmed().isEmpty()){
                if(wire.start>=0){wire.end=start;wire.after=next;return wire;}
                delimiter.clear();
            }
        }else if(match.hasMatch()){
            delimiter=match.captured(1);
            const auto language=match.captured(2).trimmed().toLower();
            if(language=="lumi-ui"||language=="mf-ui")
                wire={start,next,-1,-1,language};
            else if((language.isEmpty()||language=="json")&&startsLumiJson(answer,next,streaming))
                wire={start,next,-1,-1,QStringLiteral("presentation")};
        }else if(line.indexOf('{')>=0&&line.indexOf('{')<=3&&line.trimmed().startsWith('{')&&
                 startsLumiJson(answer,start,streaming)){
            return {start,start,answer.size(),answer.size(),QStringLiteral("presentation")};
        }
        start=next;
    }
    return wire;
}
inline QString visibleLumiStream(const QString& answer) {
    const auto wire=lumiWireRegion(answer,true);
    return wire.start<0?answer:answer.left(wire.start);
}
inline LumiResponse decodeLumiResponse(const QString& answer) {
    LumiResponse result;result.markdown=answer;
    // Only a final bounded wire envelope is interpreted. Other language
    // fences and ordinary JSON remain normal, copyable Markdown.
    const auto wire=lumiWireRegion(answer);
    if(wire.start<0)return result;
    const int begin=wire.payload,end=wire.end;
    result.markdown=answer.left(wire.start).trimmed();
    if(end<0||!answer.mid(wire.after).trimmed().isEmpty()||end-begin>65536) {
        result.warning="Structured response is incomplete or exceeds its limit.";return result;
    }
    QJsonParseError parseError;
    const auto document=QJsonDocument::fromJson(answer.mid(begin,end-begin).trimmed().toUtf8(),&parseError);
    if(parseError.error!=QJsonParseError::NoError||!document.isObject()){
        result.warning="Invalid structured response. No UI actions were accepted.";return result;
    }
    const auto object=document.object();
    const bool legacy=wire.kind=="mf-ui"&&object.value("version").toInt()==1;
    const bool current=(wire.kind=="lumi-ui"||wire.kind=="presentation")&&object.value("protocol").toString()=="lumi.ui"&&object.value("version").toString()=="1.0";
    int count=0;
    if((!legacy&&!current)||!object.value("blocks").isArray()||object.value("blocks").toArray().size()>32||
       !boundedUiValue(object,0,count)|| (object.contains("edits")&&(!object.value("edits").isArray()||object.value("edits").toArray().size()>64))){
        result.warning="Unsupported or invalid Lumi UI envelope. No UI actions were accepted.";return result;
    }
    for(const auto& value:object.value("blocks").toArray()){
        if(!value.isObject()||!value.toObject().value("type").isString()||!validUiBlock(value.toObject())){
            result.warning="Invalid component record. No UI actions were accepted.";return result;
        }
    }
    // Character operations are exclusive reviewed commands. Ordinary JSON
    // and legacy presentation never grant authority to attach or animate.
    if(wire.kind=="lumi-ui"){
        const bool preset=object.contains("characterPreset"),motion=object.contains("characterMotion"),attach=object.contains("attachTo");
        if((preset&&motion)||(attach&&!preset)||((preset||motion)&&!object.value("edits").toArray().isEmpty())){
            result.warning="Character actions cannot be mixed with other edits.";return result;
        }
        if(preset){
            const auto id=object.value("characterPreset");
            const auto* item=id.isString()?CharacterPresets::find(id.toString()):nullptr;
            if(!item||(item->kind=="clip"&&!attach)||(attach&&(!item->attachable&&item->kind!="clip"))||
               (attach&&(!object.value("attachTo").isString()||!CharacterMotion::validTarget(object.value("attachTo").toString())))){
                result.warning="Invalid character preset action. No scene changes accepted.";return result;
            }
            result.characterPreset=id.toString();
            if(attach)result.characterAttachTo=object.value("attachTo").toString();
        }
        if(motion){
            const auto command=object.value("characterMotion");
            if(!command.isObject()||!CharacterMotion::validRequest(command.toObject())){
                result.warning="Invalid character motion action. No scene changes accepted.";return result;
            }
            result.characterMotion=command.toObject();
        }
    }
    result.blocks=object.value("blocks").toArray();
    if(wire.kind!="presentation")result.edits=object.value("edits").toArray();
    return result;
}
}
