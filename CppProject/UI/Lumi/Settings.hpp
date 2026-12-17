#pragma once
#include "Registry.hpp"
#include <QComboBox>
#include <QDialog>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QMessageBox>

namespace MotionForge::AI {
inline QLabel* label(QString text,QString style={}) {
    auto* w=new QLabel(text);
    w->setTextFormat(Qt::PlainText); w->setWordWrap(true); w->setObjectName(style);
    return w;
}
inline QPushButton* button(QBoxLayout* layout,QString title,std::function<void()> action) {
    auto* b=new QPushButton(title);
    b->setAutoDefault(false);
    layout->addWidget(b);
    QObject::connect(b,&QPushButton::clicked,b,[action]{action();});
    return b;
}
inline void makeDefault(QString provider,QString id) {
    preferences().setValue("provider",provider);
    preferences().setValue("models/"+provider,id);
}
class SettingsDialog final:public QDialog {
    Registry& registry;
    Provider selected;
    QTimer delay;
    QListWidget *list=new QListWidget,*models=new QListWidget;
    QLabel *status=label("","statusPanel"),*title=label("","sectionTitle"),*info=label("","dialogSubtitle");
    QLineEdit *key=new QLineEdit,*name=new QLineEdit,*base=new QLineEdit,*extra=new QLineEdit,*manual=new QLineEdit;
    QComboBox *auth=new QComboBox,*api=new QComboBox;
    QWidget* editor=new QWidget;
    QPushButton *remove,*probe,*prefer;
    void load(Provider p) {
        delay.stop(); selected=p;
        title->setText(p.name+"  ·  "+p.id);
        editor->setVisible(p.custom()); remove->setVisible(p.custom() && !registry.find(p.id).id.isEmpty());
        base->setText(p.base); name->setText(p.name); auth->setCurrentText(p.auth); api->setCurrentText(p.compatibility);
        key->setEchoMode(QLineEdit::Password); key->setText(apiKey(p.id)); extra->setText(apiKey(p.secretHeaders()));
        manual->clear(); refresh();
    }
    void save() {
        delay.stop();
        auto p=selected;
        QJsonObject headers;
        if(p.custom()) {
            p.name=name->text().trimmed(); p.base=base->text().trimmed();
            while(p.base.endsWith('/')) p.base.chop(1);
            p.auth=auth->currentText(); p.compatibility=api->currentText();
            if(!extra->text().isEmpty()) {
                const auto json=QJsonDocument::fromJson(extra->text().toUtf8());
                if(!json.isObject()) {status->setText("Use a JSON object of X- headers");return;}
                headers=json.object();
            }
        }
        if(!registry.update(p,p.auth=="None"?QString():key->text().trimmed(),headers)) {
            status->setText("Check name, HTTPS or loopback URL, X- headers and credential storage. Clear old credentials before changing URL."); return;
        }
        if(list->count()!=registry.providers.size()) list->addItem(p.name);
        list->setCurrentRow(registry.providers.size()==list->count() && registry.providers.last().id==p.id?list->count()-1:list->currentRow());
        load(p);
    }
public:
    void refresh() {
        for(int i=0;i<list->count() && i<registry.providers.size();++i) {
            const auto p=registry.providers[i];
            list->item(i)->setText(p.name+"\n"+registry.states.value(p.id).status.section('.',0,0));
            list->item(i)->setIcon(p.icon());
        }
        const auto state=registry.states.value(selected.id);
        status->setText(state.status+"  ·  Last sync "+(state.synced.isEmpty()?"—":state.synced));
        models->clear();
        for(const auto& model:state.models) {
            auto* item=new QListWidgetItem(selected.icon(),model.name+"  ·  "+model.id,models);
            item->setData(Qt::UserRole,model.id); item->setToolTip(model.details());
        }
        manual->setVisible(state.manual); probe->setVisible(state.manual);
        prefer->setEnabled(false);
    }
    explicit SettingsDialog(Registry& source):registry(source) {
        setWindowTitle("Lumi Agentic settings"); resize(920,710);
        auto* layout=new QHBoxLayout(this);
        auto* sidebar=new QVBoxLayout; layout->addLayout(sidebar);
        sidebar->addWidget(label("Providers","sectionTitle"));
        sidebar->addWidget(list); list->setIconSize({28,28}); list->setMinimumWidth(205);
        for(const auto& p:registry.providers) list->addItem(p.name);
        button(sidebar,"Add custom API",[this]{
            list->setCurrentRow(-1);
            load({"custom-"+QUuid::createUuid().toString(QUuid::WithoutBraces),"","","None"});
        });
        auto* scroll=new QScrollArea; scroll->setWidgetResizable(true);
        auto* content=new QWidget; content->setObjectName("motionforgeDialogContent");
        scroll->setWidget(content); layout->addWidget(scroll,3);
        auto* right=new QVBoxLayout(content);
        right->addWidget(title);
        right->addWidget(label("Direct connection. Windows uses Credential Manager. Other platforms keep secrets for this session.","dialogSubtitle"));
        auto* form=new QFormLayout(editor);
        form->setRowWrapPolicy(QFormLayout::WrapLongRows);
        api->addItems({"OpenAI","Ollama","LM Studio","vLLM"});
        auth->addItems({"None","Bearer","X-API-Key"});
        base->setPlaceholderText("https://host/v1 or http://localhost:11434/v1");
        extra->setPlaceholderText("Optional JSON with X- headers");
        extra->setEchoMode(QLineEdit::Password);
        form->addRow("Provider name",name); form->addRow("Compatible API",api);
        form->addRow("API base URL",base); form->addRow("Authentication",auth); form->addRow("Headers",extra);
        right->addWidget(editor);
        auto* keys=new QHBoxLayout; right->addLayout(keys);
        key->setPlaceholderText("API key"); key->setMaxLength(1024); keys->addWidget(key);
        button(keys,"Show / hide",[this]{key->setEchoMode(key->echoMode()==QLineEdit::Normal?QLineEdit::Password:QLineEdit::Normal);});
        button(keys,"Remove key",[this]{
            delay.stop();
            if(!saveKey(selected.id,{})) {status->setText("Credential removal failed");return;}
            key->clear(); registry.cancel(selected.id); registry.changed();
        });
        auto* controls=new QHBoxLayout; right->addLayout(controls);
        button(controls,"Save && test",[this]{save();});
        button(controls,"Refresh models",[this]{save();});
        remove=button(controls,"Delete provider",[this]{
            if(QMessageBox::question(this,"Delete provider","Remove this server and its credentials?")!=QMessageBox::Yes) return;
            delay.stop(); int row=list->currentRow();
            if(!registry.erase(selected)) {status->setText("Credential removal failed");return;}
            delete list->takeItem(row); list->setCurrentRow(0); load(registry.providers.first());
        });
        right->addWidget(status);
        manual->setPlaceholderText("Manual model ID"); right->addWidget(manual);
        probe=button(right,"Test model (sends Hi, may incur cost)",[this]{registry.testManual(selected,manual->text().trimmed());});
        right->addWidget(label("Available models","sectionTitle")); right->addWidget(models,1); models->setMinimumHeight(125);
        right->addWidget(info);
        prefer=button(right,"Set default model",[this]{
            if(!models->currentItem()) return;
            makeDefault(selected.id,models->currentItem()->data(Qt::UserRole).toString());
            info->setText("Default saved");
        });
        button(right,"Done",[this]{if(delay.isActive()) save(); accept();});
        connect(models,&QListWidget::currentRowChanged,this,[this](int i){
            prefer->setEnabled(i>=0); info->setText(i>=0?models->item(i)->toolTip():QString());
        });
        connect(list,&QListWidget::currentRowChanged,this,[this](int i){
            if(i>=0 && i<registry.providers.size()) load(registry.providers[i]);
        });
        delay.setSingleShot(true);
        connect(key,&QLineEdit::textEdited,this,[this]{
            if(!selected.custom()) {registry.cancel(selected.id);registry.changed();delay.start(650);}
        });
        connect(&delay,&QTimer::timeout,this,[this]{save();});
        list->setCurrentRow(0);
    }
};
}
