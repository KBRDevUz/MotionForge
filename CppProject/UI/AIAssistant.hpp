#pragma once
#include "Lumi/Chat.hpp"
#include "Lumi/Selector.hpp"
#include "NativeDialogTheme.hpp"
#include <QDockWidget>
#include <QMainWindow>
#include <QShortcut>
#include <QTextBrowser>
#include <QPlainTextEdit>
#include <QScrollBar>
#include <QInputDialog>
#include <QApplication>
#include <QClipboard>
#include <QKeyEvent>

namespace MotionForge::AI {
struct Transcript:QTextBrowser {
    QVariant loadResource(int,const QUrl&) override {return {};}
};
struct Prompt:QPlainTextEdit {
    std::function<void()> submit;
    void keyPressEvent(QKeyEvent* e) override {
        if((e->key()==Qt::Key_Return || e->key()==Qt::Key_Enter) && !(e->modifiers()&Qt::ShiftModifier)) {
            if(!e->isAutoRepeat()) submit();
            return;
        }
        QPlainTextEdit::keyPressEvent(e);
    }
};

class Panel final:public QDockWidget {
    Registry registry;
    ChatService chat;
    Conversations history;
    Selector* selector=new Selector(registry);
    QPointer<SettingsDialog> settings;
    QLabel *context=label("","statusPanel"),*destination=label("","dialogSubtitle"),*status=label("","dialogSubtitle");
    QComboBox *target=new QComboBox,*effect=new QComboBox,*threads=new QComboBox;
    Transcript* transcript=new Transcript;
    Prompt* prompt=new Prompt;
    QPushButton *send,*stop,*apply,*reject,*retry,*undo;
    QJsonObject scene,sent;
    QJsonArray sentTracks,edits;
    QString project,last,preview,activeProvider,style;
    bool queued=false,applying=false,undoing=false;
    QTimer tick,paint;
    QString partial;
    void showText() {
        auto* bar=transcript->verticalScrollBar();
        int pos=bar->value(); bool bottom=pos>=bar->maximum()-8;
        QString markdown;
        for(const auto& v:history.messages) {
            auto item=v.toObject();
            markdown+=(item["role"]=="user"?"**You**\n\n":"**Lumi Agentic**\n\n")+item["content"].toString()+"\n\n";
        }
        if(!partial.isEmpty()) markdown+="**Lumi Agentic**\n\n"+partial;
        transcript->document()->setMarkdown(markdown,QTextDocument::MarkdownNoHTML);
        if(!preview.isEmpty()) {
            transcript->moveCursor(QTextCursor::End); transcript->insertPlainText("\n"+preview);
        }
        bar->setValue(bottom?bar->maximum():pos);
    }
    void controls() {
        const bool running=queued || chat.busy();
        const auto p=registry.find(selector->current().provider);
        destination->setText(p.id.isEmpty()?"Choose a connected model in Settings":"Sends chat history and scoped scene directly to "+p.base);
        selector->setEnabled(!running); stop->setEnabled(running);
        send->setEnabled(!running && !p.id.isEmpty() && !scene.isEmpty());
        retry->setEnabled(send->isEnabled() && !last.isEmpty());
        apply->setEnabled(!running && !edits.isEmpty() && !applying);
        reject->setEnabled(apply->isEnabled());
        target->setEnabled(!running); effect->setEnabled(!running);
    }
    void cancel(QString message={}) {
        queued=applying=undoing=false; chat.cancel(); partial.clear(); preview.clear(); edits={}; sent={}; sentTracks={};
        activeProvider.clear(); status->setText(message); controls(); showText();
    }
    void titles() {
        QSignalBlocker guard(threads);
        threads->clear(); threads->addItems(history.names()); threads->setCurrentIndex(history.index());
    }
    void switchChat(int index) {
        cancel(); last.clear(); prompt->clear();
        if(index==-2) history.remove(); else history.select(index);
        titles(); showText(); controls();
    }
    QString clean(QString value) const {
        for(const auto& p:registry.providers) {
            const auto secret=apiKey(p.id);
            if(!secret.isEmpty()) value.replace(secret,"[redacted]");
            if(p.custom()) for(const auto& h:p.headers()) if(!h.toString().isEmpty()) value.replace(h.toString(),"[redacted]");
        }
        return value;
    }
    void complete(QString answer,QString error) {
        partial.clear(); activeProvider.clear();
        if(!error.isEmpty()) {cancel(error);return;}
        answer=clean(answer);
        int pos=answer.lastIndexOf("```lumi\n");
        status->setText("Response complete");
        if(pos>=0) {
            const auto block=answer.mid(pos+8).trimmed();
            answer.truncate(pos);
            if(block.endsWith("```")) edits=QJsonDocument::fromJson(block.left(block.size()-3).toUtf8()).object()["edits"].toArray();
            if(!validate(edits,sentTracks)) {edits={};status->setText("Invalid proposal rejected");}
            else {
                QSet<QString> count;
                for(auto item:edits) {
                    auto e=item.toObject();
                    auto id=e["target"].toString();
                    QString name;
                    for(auto t:sentTracks) if(t.toObject()["id"]==id) name=t.toObject()["name"].toString();
                    count.insert(id+"|"+QString::number(e["frame"].toInt()));
                    preview+=QString("\n%1 [%2] · %3 · frame %4 = %5").arg(name,id,e["property"].toString()).arg(e["frame"].toInt()).arg(e["value"].toDouble(),0,'g',10);
                }
                preview.prepend(QString("Preview · %1 keyframe(s)").arg(count.size()));
                status->setText("Review before applying");
            }
        }
        history.messages.append(QJsonObject{{"role","assistant"},{"content",answer.left(32000)}});
        history.save(); controls(); showText(); transcript->verticalScrollBar()->setValue(transcript->verticalScrollBar()->maximum());
    }
    void request() {
        if(!send->isEnabled() || queued || chat.busy()) return;
        auto input=prompt->toPlainText().trimmed();
        if(input.isEmpty() || input.size()>8000) {status->setText("Enter 1 to 8000 characters");return;}
        cancel("Reading editor selection…"); queued=true; sent=scene; controls();
    }
    void dispatch() {
        queued=false;
        const auto m=selector->current();
        if(sent!=scene || m.id.isEmpty()) {cancel("Context changed. Check selection and send again.");return;}
        for(auto v:scene["tracks"].toArray()) {
            const auto t=v.toObject();
            if(target->currentIndex()>0 && t["id"]!=target->currentData().toString()) continue;
            if(effect->currentIndex()>0 && t["effect"]!=effect->currentData().toString()) continue;
            sentTracks.append(t);
        }
        if(sentTracks.isEmpty() && !scene["tracks"].toArray().isEmpty()) {cancel("No matching tracks");return;}
        last=clean(prompt->toPlainText().trimmed()); prompt->clear();
        bool first=history.messages.isEmpty();
        history.messages.append(QJsonObject{{"role","user"},{"content",last}});
        history.save(first?last.left(36):QString()); titles(); showText();
        selector->remember(); activeProvider=m.provider; status->setText("Generating…");
        chat.send(registry.find(m.provider),m,history.messages,instructions(scene["context"].toObject(),sentTracks));
        controls();
    }
    void updateScene(QJsonObject next) {
        const auto tracks=next["tracks"].toArray();
        const auto c=next["context"].toObject();
        auto oldTarget=target->currentData(),oldEffect=effect->currentData();
        target->clear(); target->addItem("All selected tracks");
        effect->clear(); effect->addItem("All effects");
        QStringList names;
        for(auto v:tracks) {
            const auto t=v.toObject();
            auto fx=t["effect"].toString(),name=t["name"].toString()+" · "+t["kind"].toString();
            names<<name+(fx.isEmpty()?"":" / "+fx);
            target->addItem(name,t["id"].toString());
            if(!fx.isEmpty() && effect->findData(fx)<0) effect->addItem(fx,fx);
        }
        target->setCurrentIndex(qMax(0,target->findData(oldTarget)));
        effect->setCurrentIndex(qMax(0,effect->findData(oldEffect)));
        context->setText(QString("%1 · %2 fps · Frame %3 / %4\n%5 editable · %6")
            .arg(c["project"].toString().left(48)).arg(c["tempo"].toDouble()).arg(c["frame"].toDouble())
            .arg(c["duration"].toDouble()).arg(tracks.size()).arg(names.join(", ").left(80)));
        context->setToolTip(names.join("\n"));
        undo->setEnabled(next["undo"].toBool());
        scene=next; controls();
    }
public:
    std::function<void(QDialog*)> runSettings;
    void configure() {
        SettingsDialog dialog(registry);
        settings=&dialog; runSettings(&dialog); settings=nullptr;
        selector->refresh();
    }
    void reset() {
        cancel(); scene={}; project.clear(); history.open({}); titles(); prompt->clear(); last.clear();
        hide(); controls(); showText();
    }
    bool due() const {return applying || queued || undoing || (isVisible() && !tick.isActive());}
    QString exchange(QJsonObject next) {
        tick.start(150);
        const QString path=next.take("path").toString(),identity=path+"|"+next.take("epoch").toVariant().toString();
        if(identity!=project) {
            cancel(); last.clear(); prompt->clear(); history.open(path); titles(); showText(); project=identity;
        }
        if(next!=scene) updateScene(next);
        if(queued) dispatch();
        if(undoing) {undoing=false; if(scene["undo"].toBool()) return "undo";}
        if(!applying) return {};
        if(sent!=scene || !validate(edits,sentTracks)) {cancel("Expired proposal. Request a fresh preview.");return {};}
        auto response=compact({{"edits",edits}});
        cancel("Submitted for editor validation"); return QString::fromUtf8(response);
    }
    void result(QString message) {status->setText(message);}
    void theme(const Ui::DialogTheme& t) {
        auto css=Ui::DialogStyleSheet(t);
        if(css==style) return;
        style=css; setStyleSheet(css);
        QFont f=QApplication::font(); f.setPixelSize(qMax(10,qRound(13*t.scale))); setFont(f);
    }
    explicit Panel(QMainWindow* owner):QDockWidget(owner) {
        setObjectName("LumiAgentic"); setFeatures(QDockWidget::NoDockWidgetFeatures);
        setAllowedAreas(Qt::RightDockWidgetArea); setTitleBarWidget(new QWidget);
        auto* scroll=new QScrollArea; scroll->setWidgetResizable(true);
        auto* content=new QWidget; content->setObjectName("motionforgeDialogContent");
        content->setAttribute(Qt::WA_StyledBackground); content->setAttribute(Qt::WA_NoMousePropagation);
        scroll->setWidget(content); setWidget(scroll);
        auto* layout=new QVBoxLayout(content);
        auto row=[layout]{auto* r=new QHBoxLayout;layout->addLayout(r);return r;};
        auto* header=row(); header->addWidget(label("Lumi Agentic","sectionTitle"),1);
        button(header,"Settings",[this]{configure();}); button(header,"Close",[this]{hide();});
        auto* chats=row(); button(chats,"New chat",[this]{switchChat(-1);});
        threads->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed); threads->setToolTip("Chat history"); chats->addWidget(threads,1);
        auto* menu=new QMenu(this); auto* manage=new QToolButton; manage->setText("History");
        manage->setMenu(menu); manage->setPopupMode(QToolButton::InstantPopup); chats->addWidget(manage);
        menu->addAction("Rename",this,[this]{
            auto s=QInputDialog::getText(this,"Rename conversation","Name").trimmed();
            if(!s.isEmpty()) {history.save(clean(s)); titles();}
        });
        menu->addAction("Clear conversation",this,[this]{history.messages={}; history.save();switchChat(history.index());});
        menu->addAction("Delete conversation",this,[this]{switchChat(-2);});
        connect(threads,qOverload<int>(&QComboBox::activated),this,[this](int i){switchChat(i);});
        layout->addWidget(selector); layout->addWidget(context);
        transcript->setOpenLinks(false); transcript->setOpenExternalLinks(false); transcript->setMinimumHeight(135);
        layout->addWidget(transcript,1);
        auto* actions=row();
        button(actions,"Copy",[this]{
            auto selection=transcript->textCursor().selectedText();
            if(selection.isEmpty() && !history.messages.isEmpty()) selection=history.messages.last().toObject()["content"].toString()+preview;
            QApplication::clipboard()->setText(selection);
        });
        retry=button(actions,"Retry",[this]{
            if(!history.messages.isEmpty() && history.messages.last().toObject()["role"]=="assistant") history.messages.removeLast();
            if(!history.messages.isEmpty()) history.messages.removeLast();
            prompt->setPlainText(last);request();
        });
        undo=button(actions,"Undo",[this]{undoing=true;}); undo->setEnabled(false);
        auto* review=row();
        apply=button(review,"Apply",[this]{applying=true;controls();});
        reject=button(review,"Reject",[this]{cancel("Proposal rejected");});
        layout->addWidget(status);
        auto* scope=row();
        for(auto* combo:{target,effect}) {combo->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);scope->addWidget(combo,1);}
        prompt->setPlaceholderText("Ask Lumi · Shift+Enter for a new line"); prompt->setFixedHeight(70);
        layout->addWidget(prompt); layout->addWidget(destination);
        auto* bottom=row();
        stop=button(bottom,"Stop",[this]{cancel("Generation stopped");});
        send=button(bottom,"Send",[this]{request();});send->setObjectName("primaryButton");
        prompt->submit=[this]{request();};
        tick.setSingleShot(true); paint.setSingleShot(true);
        connect(&paint,&QTimer::timeout,this,[this]{showText();});
        chat.progress=[this](QString text){partial=text;if(!paint.isActive())paint.start(75);};
        chat.finish=[this](QString text,QString error){complete(text,error);};
        registry.changed=[this]{
            if(!activeProvider.isEmpty() && registry.states.value(activeProvider).models.isEmpty()) cancel("Connection changed");
            if(settings) settings->refresh();
            selector->refresh();
        };
        selector->changed=[this]{controls();}; selector->refresh();
        owner->addDockWidget(Qt::RightDockWidgetArea,this);
        hide(); owner->resizeDocks({this},{380},Qt::Horizontal);
    }
};
}
