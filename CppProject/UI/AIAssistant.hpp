#pragma once
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>
#include <QPointer>
#include <QSet>
#include <algorithm>
#include <cmath>
#include <vector>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <wincred.h>
#endif

namespace MotionForge::AI {
inline const QMap<QString, QString>& providers() {
    static const QMap<QString, QString> values{
        {"openai","gpt-4.1-mini"}, {"gemini","gemini-2.5-flash"},
        {"groq","llama-3.3-70b-versatile"}, {"grok","grok-3-mini"},
        {"deepseek","deepseek-chat"}, {"mistral","mistral-small-latest"},
        {"openrouter","openai/gpt-4.1-mini"}};
    return values;
}
inline QSettings preferences() { return QSettings("KBRDevUz","MotionForge AI"); }
inline QMap<QString,QString>& sessionKeys() { static QMap<QString,QString> keys; return keys; }
inline QString credentialName(const QString& provider) { return "MotionForge/AI/" + provider; }
inline QString apiKey(const QString& provider) {
#ifdef Q_OS_WIN
    PCREDENTIALW credential = nullptr;
    const auto target = credentialName(provider).toStdWString();
    if (CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &credential)) {
        const auto key = QString::fromUtf8(reinterpret_cast<const char*>(credential->CredentialBlob), int(credential->CredentialBlobSize));
        CredFree(credential);
        return key;
    }
#endif
    return sessionKeys().value(provider);
}
inline bool saveKey(const QString& provider, const QString& key) {
#ifdef Q_OS_WIN
    auto target = credentialName(provider).toStdWString();
    if (key.isEmpty()) {
        const bool ok = CredDeleteW(target.c_str(), CRED_TYPE_GENERIC, 0) || GetLastError() == ERROR_NOT_FOUND;
        sessionKeys().remove(provider);
        return ok;
    }
    auto blob = key.toUtf8();
    CREDENTIALW credential{};
    credential.Type = CRED_TYPE_GENERIC;
    credential.TargetName = &target[0];
    credential.CredentialBlobSize = DWORD(blob.size());
    credential.CredentialBlob = reinterpret_cast<LPBYTE>(blob.data());
    credential.Persist = CRED_PERSIST_LOCAL_MACHINE;
    const bool ok = CredWriteW(&credential,0);
    blob.fill('\0');
    return ok;
#else
    if (key.isEmpty()) sessionKeys().remove(provider);
    else sessionKeys()[provider] = key;
    return true;
#endif
}
inline QString modelFor(const QString& provider) {
    return preferences().value("models/"+provider,providers().value(provider)).toString();
}
inline QLabel* heading(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text,parent); label->setTextFormat(Qt::PlainText); label->setObjectName("dialogTitle"); return label;
}
inline QLabel* note(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text,parent); label->setTextFormat(Qt::PlainText); label->setObjectName("dialogSubtitle"); label->setWordWrap(true); return label;
}
class SettingsDialog : public QDialog {
public:
    SettingsDialog() {
        setWindowTitle("MotionForge — Lumi Agentic settings"); resize(850,550);
        auto* layout = new QVBoxLayout(this); layout->setContentsMargins(24,24,24,24); layout->setSpacing(14);
        layout->addWidget(heading("Lumi Agentic · Providers",this));
        layout->addWidget(note("Bring your own provider API key. Requests and selected scene properties are sent through https://s270.surkhandc2.uz. Windows keys are stored in Credential Manager; other platforms keep keys only for the session.",this));
        auto* form = new QFormLayout; layout->addLayout(form);
        auto* preferred = new QComboBox(this);
        QMap<QString,QLineEdit*> keys,models;
        for (auto it=providers().cbegin(); it!=providers().cend(); ++it) {
            const QString p=it.key();
            preferred->addItem(p,p);
            auto* row=new QHBoxLayout;
            auto* model=new QLineEdit(modelFor(p),this); model->setMaxLength(128); model->setPlaceholderText("Model ID");
            auto* key=new QLineEdit(apiKey(p),this); key->setEchoMode(QLineEdit::Password); key->setMaxLength(512); key->setPlaceholderText("API key");
            models[p]=model; keys[p]=key; row->addWidget(model,1); row->addWidget(key,2);
            form->addRow(p,row);
        }
        preferred->setCurrentText(preferences().value("provider","gemini").toString());
        form->addRow("Default provider",preferred);
        auto* status=note("Clear a key and save to remove it. Provider billing remains with your provider.",this); layout->addWidget(status);
        layout->addStretch();
        auto* buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel,this); layout->addWidget(buttons);
        buttons->button(QDialogButtonBox::Save)->setObjectName("primaryButton");
        connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
        connect(buttons,&QDialogButtonBox::accepted,this,[=] {
            auto prefs=preferences();
            for(auto i=keys.cbegin();i!=keys.cend();++i) {
                if (!saveKey(i.key(),i.value()->text().trimmed())) {status->setText("Credential storage failed for "+i.key()+". Check Windows Credential Manager."); return;}
                const auto model=models.value(i.key())->text().trimmed();
                prefs.setValue("models/"+i.key(),model.isEmpty()?providers().value(i.key()):model);
            }
            prefs.setValue("provider",preferred->currentData().toString()); prefs.sync(); accept();
        });
    }
};
class ChatDialog : public QDialog {
    QNetworkAccessManager network;
    QPointer<QNetworkReply> reply;
    QTimer timer;
    QJsonArray scene, history, proposals, sentTracks;
    QJsonObject context;
    QComboBox *provider,*model,*target,*effect;
    QLabel* contextLabel;
    QString targetLabel(const QJsonObject& track) const {
        return track.value("name").toString()+" · "+track.value("kind").toString();
    }
    QJsonArray filteredScene() const {
        QJsonArray result;
        for(const auto& item:scene) {
            const auto t=item.toObject();
            if(!target->currentData().toString().isEmpty()&&t.value("id").toString()!=target->currentData().toString())continue;
            if(!effect->currentData().toString().isEmpty()&&t.value("effect").toString()!=effect->currentData().toString())continue;
            result.append(t);
        }
        return result;
    }
    void scopeChanged() {
        proposals=QJsonArray(); history=QJsonArray(); apply->setEnabled(false);
        contextLabel->setText(QString("%1 · %2 · Frame %3 · %4 fps · %5 eligible track(s)")
            .arg(context.value("project").toString().isEmpty()?QString("Untitled project"):context.value("project").toString())
            .arg(context.value("workspace").toString("Editor"))
            .arg(context.value("frame").toDouble(),0,'g',8)
            .arg(context.value("tempo").toDouble(),0,'g',8).arg(filteredScene().size()));
    }
    void populateModels(const QString& p) {
        model->clear(); const auto saved=modelFor(p); model->addItem(saved);
        const auto fallback=providers().value(p); if(saved!=fallback)model->addItem(fallback);
        model->setCurrentText(saved);
    }
    bool proposalAllowed(const QJsonObject& edit) const {
        if(!edit.value("value").isDouble()||!edit.value("frame").isDouble()||
           !std::isfinite(edit.value("value").toDouble())||!std::isfinite(edit.value("frame").toDouble()))return false;
        for(const auto& item:sentTracks) {
            const auto t=item.toObject();
            if(t.value("id").toString()==edit.value("target").toString()&&
               t.value("properties").toObject().contains(edit.value("property").toString()))return true;
        }
        return false;
    }
    QString trackName(const QString& id)const{
        for(const auto& v:sentTracks){const auto t=v.toObject();if(t.value("id").toString()==id)return t.value("name").toString();}
        return id;
    }
    QPlainTextEdit *transcript,*prompt;
    QLabel* status;
    QPushButton *send,*stop,*apply;
    QByteArray pending;
    QString event, answer, output;
    bool done=false, failed=false;
    qint64 bytes=0;
    void append(const QString& text) {
        transcript->moveCursor(QTextCursor::End); transcript->insertPlainText(text); transcript->ensureCursorVisible();
    }
    void fail(const QString& message) { failed=true; proposals=QJsonArray(); status->setText(message); apply->setEnabled(false); }
    void read() {
        if (!reply) return;
        const QByteArray chunk=reply->readAll(); bytes+=chunk.size();
        if(bytes>2*1024*1024) { fail("Response exceeds the limit."); reply->abort(); return; }
        pending+=chunk;
        int at;
        while((at=pending.indexOf('\n'))>=0) {
            QByteArray line=pending.left(at).trimmed(); pending.remove(0,at+1);
            if(line.startsWith("event:")) {event=QString::fromUtf8(line.mid(6).trimmed()); continue;}
            if(!line.startsWith("data:")) continue;
            const auto json=QJsonDocument::fromJson(line.mid(5)).object();
            if(event=="delta") {const auto text=json.value("text").toString(); answer+=text; append(text);}
            else if(event=="error") fail(json.value("message").toString("Lumi Agentic request failed. Check provider key, quota, model and gateway.").left(240));
            else if(event=="edits") { if(!failed) proposals=json.value("edits").toArray(); }
            else if(event=="done") done=json.value("complete").toBool(false);
        }
    }
    void finish() {
        timer.stop(); if(!reply) return;
        read();
        if(reply->error()!=QNetworkReply::NoError || reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()!=200 || !done || failed) {
            fail(failed?status->text():QString("Incomplete AI response (HTTP %1). No edits accepted.").arg(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()));
        } else {
            if(!answer.isEmpty()) history.append(QJsonObject{{"role","assistant"},{"content",answer.left(8000)}});
            if(proposals.size()>0 && proposals.size()<=64) {
                for(const auto& item:proposals)if(!proposalAllowed(item.toObject())){fail("Response tried an out-of-scope target or property.");break;}
            }
            if(!failed&&proposals.size()>0&&proposals.size()<=64) {
                append("\n\nProposed keyframes (not yet applied):\n");
                for(const auto& item:proposals) {
                    const auto e=item.toObject();
                    append(QString("%1 · frame %2 · %3 = %4\n").arg(trackName(e.value("target").toString())).arg(e.value("frame").toInt()).arg(e.value("property").toString()).arg(e.value("value").toDouble(),0,'g',10));
                }
                apply->setEnabled(true); status->setText("Review the proposed edits. Apply only if you approve.");
            } else {proposals=QJsonArray(); if(!failed)status->setText("Response complete.");}
        }
        auto* completed=reply.data(); reply=nullptr; completed->deleteLater(); send->setEnabled(true); stop->setEnabled(false); provider->setEnabled(true); model->setEnabled(true); target->setEnabled(true); effect->setEnabled(true);
    }
    void request() {
        if(reply) return;
        const auto p=provider->currentData().toString();
        const auto key=apiKey(p); const auto msg=prompt->toPlainText().trimmed(); const auto selectedModel=model->currentText().trimmed();
        if(key.isEmpty() || msg.isEmpty() || selectedModel.isEmpty()) {status->setText("Set the provider API key and model in AI settings, then enter a message."); return;}
        if(msg.size()>8000) {status->setText("Message exceeds 8000 characters."); return;}
        while(history.size()>12) history.removeFirst();
        history.append(QJsonObject{{"role","user"},{"content",msg}});
        sentTracks=filteredScene();
        if(!scene.isEmpty()&&sentTracks.isEmpty()){status->setText("The model/effect filters do not match any selected track.");return;}
        auto requestContext=context; requestContext.insert("scope",target->currentData().toString().isEmpty()?QString("all selected"):target->currentData().toString());
        requestContext.insert("effect",effect->currentData().toString().isEmpty()?QString("all"):effect->currentData().toString());
        QJsonObject payload{{"provider",p},{"model",selectedModel},{"api_key",key},{"messages",history},{"context",requestContext},{"scene",sentTracks},{"stream",true}};
        const auto body=QJsonDocument(payload).toJson(QJsonDocument::Compact);
        if(body.size()>230000) {status->setText("Request exceeds the gateway limit."); return;}
        QNetworkRequest req(QUrl("https://s270.surkhandc2.uz/api/ai/chat"));
        req.setHeader(QNetworkRequest::ContentTypeHeader,"application/json"); req.setRawHeader("Accept","text/event-stream");
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::ManualRedirectPolicy);
        proposals=QJsonArray(); answer.clear(); pending.clear(); event.clear(); done=failed=false; bytes=0;
        apply->setEnabled(false); send->setEnabled(false); stop->setEnabled(true); provider->setEnabled(false); model->setEnabled(false); target->setEnabled(false); effect->setEnabled(false);
        append("\n\nYou: "+msg+"\nLumi Agentic: "); prompt->clear(); status->setText("Connecting to AI gateway…");
        reply=network.post(req,body);
        connect(reply.data(),&QNetworkReply::readyRead,this,[this]{read();});
        connect(reply.data(),&QNetworkReply::finished,this,[this]{finish();});
        timer.start(110000);
    }
public:
    explicit ChatDialog(const QString& snapshot):network(this) {
        const auto document=QJsonDocument::fromJson(snapshot.toUtf8());
        scene=document.isObject()?document.object().value("tracks").toArray():document.array();
        context=document.object().value("context").toObject();
        setWindowTitle("MotionForge — Lumi Agentic"); resize(940,720);
        auto* layout=new QVBoxLayout(this); layout->setContentsMargins(24,24,24,24); layout->setSpacing(12);
        layout->addWidget(heading("Lumi Agentic",this));
        contextLabel=note("",this); contextLabel->setObjectName("statusPanel"); layout->addWidget(contextLabel);
        layout->addWidget(note("Choose an AI model, target model/track and effect. Sending shares the filtered scene context, conversation and your provider key with the MotionForge gateway.",this));
        auto* controls=new QHBoxLayout; layout->addLayout(controls);
        provider=new QComboBox(this); for(auto i=providers().cbegin();i!=providers().cend();++i) provider->addItem(i.key(),i.key());
        provider->setCurrentText(preferences().value("provider","gemini").toString());
        model=new QComboBox(this); model->setEditable(true); model->setInsertPolicy(QComboBox::NoInsert);
        model->lineEdit()->setMaxLength(128); model->setToolTip("Select a saved provider model or enter a custom model ID.");
        populateModels(provider->currentData().toString());
        controls->addWidget(new QLabel("Provider",this)); controls->addWidget(provider); controls->addWidget(new QLabel("AI model",this)); controls->addWidget(model,1);
        connect(provider,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int){populateModels(provider->currentData().toString());});
        auto* selection=new QHBoxLayout; layout->addLayout(selection);
        target=new QComboBox(this); target->addItem("All selected models / tracks",QString());
        effect=new QComboBox(this); effect->addItem("All effects",QString());
        QSet<QString> effectNames;
        for(const auto& v:scene){const auto t=v.toObject();target->addItem(targetLabel(t),t.value("id").toString());
            const auto subtype=t.value("effect").toString();if(!subtype.isEmpty()&&!effectNames.contains(subtype)){effectNames.insert(subtype);effect->addItem(subtype,subtype);}}
        selection->addWidget(new QLabel("Scene target",this));selection->addWidget(target,2);
        selection->addWidget(new QLabel("Effect",this));selection->addWidget(effect,1);
        transcript=new QPlainTextEdit(this); transcript->setReadOnly(true); layout->addWidget(transcript,1);
        prompt=new QPlainTextEdit(this); prompt->setPlaceholderText("Ask about your scene or propose keyframes for multiple selected objects…"); prompt->setMaximumHeight(105); layout->addWidget(prompt);
        status=note("Choose a model and describe what Lumi should do. No change is applied without your review.",this); layout->addWidget(status);
        auto* actions=new QHBoxLayout; layout->addLayout(actions);
        stop=new QPushButton("Stop",this); stop->setEnabled(false); actions->addWidget(stop);
        auto* close=new QPushButton("Close",this); actions->addWidget(close); actions->addStretch();
        send=new QPushButton("Send",this); actions->addWidget(send);
        apply=new QPushButton("Apply reviewed keyframes",this); apply->setObjectName("primaryButton"); apply->setEnabled(false); actions->addWidget(apply);
        connect(target,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int){scopeChanged();});
        connect(effect,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int){scopeChanged();});
        scopeChanged();
        connect(send,&QPushButton::clicked,this,[this]{request();});
        connect(stop,&QPushButton::clicked,this,[this]{if(reply){fail("Request cancelled.");reply->abort();}});
        connect(close,&QPushButton::clicked,this,&QDialog::reject);
        timer.setSingleShot(true); connect(&timer,&QTimer::timeout,this,[this]{if(reply){fail("AI request timed out.");reply->abort();}});
        connect(apply,&QPushButton::clicked,this,[this]{
            if(reply || failed || !done || proposals.isEmpty() || proposals.size()>64) return;
            for(const auto& v:proposals)if(!proposalAllowed(v.toObject()))return;
            std::vector<QJsonObject> ordered;
            for(const auto& v:proposals) ordered.push_back(v.toObject());
            std::sort(ordered.begin(),ordered.end(),[](const QJsonObject& a,const QJsonObject& b){
                const auto x=a.value("target").toString(),y=b.value("target").toString();
                return x==y?a.value("frame").toDouble()<b.value("frame").toDouble():x<y;
            });
            QJsonArray sorted; for(const auto& e:ordered) sorted.append(e);
            output=QString::fromUtf8(QJsonDocument(QJsonObject{{"edits",sorted}}).toJson(QJsonDocument::Compact)); accept();
        });
    }
    ~ChatDialog() override {if(reply){disconnect(reply.data(),nullptr,this,nullptr);reply->abort();}}
    QString resultText() const {return output;}
};
}
