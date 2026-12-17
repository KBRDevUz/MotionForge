#pragma once
#include "Settings.hpp"
#include <QMenu>
#include <QToolButton>
#include <QStandardItemModel>
#include <QSignalBlocker>
namespace MotionForge::AI {
class Selector:public QWidget {
    Registry& registry;
    QLineEdit* search=new QLineEdit;
    QComboBox* box=new QComboBox;
    QToolButton* more=new QToolButton;
    QMap<QString,Model> models;
    QString chosen;
public:
    std::function<void()> changed=[]{};
    Model current() const {return models.value(box->currentData().toString());}
    explicit Selector(Registry& r):registry(r) {
        auto* layout=new QVBoxLayout(this); layout->setContentsMargins(0,0,0,0);
        auto* row=new QHBoxLayout; layout->addLayout(row);
        box->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        search->setPlaceholderText("Search provider or model"); search->setClearButtonEnabled(true);
        row->addWidget(search); row->addWidget(more); layout->addWidget(box);
        more->setText("Model"); more->setPopupMode(QToolButton::InstantPopup);
        auto* menu=new QMenu(more); more->setMenu(menu);
        menu->addAction("Toggle favorite",this,[this]{
            auto favorites=preferences().value("favorites").toStringList();
            if(!favorites.removeAll(current().key())) favorites<<current().key();
            preferences().setValue("favorites",favorites); refresh();
        });
        menu->addAction("Set as default",this,[this]{makeDefault(current().provider,current().id); refresh();});
        connect(search,&QLineEdit::textChanged,this,[this]{refresh();});
        connect(box,qOverload<int>(&QComboBox::activated),this,[this]{chosen=current().key(); box->setToolTip(current().details());more->setEnabled(true);changed();});
    }
    void remember() {
        auto recent=preferences().value("recent").toStringList();
        recent.removeAll(current().key()); recent.prepend(current().key());
        preferences().setValue("recent",QStringList(recent.mid(0,6)));
    }
    void refresh() {
        QSignalBlocker guard(box);
        models.clear(); box->clear();
        const auto provider=preferences().value("provider","gemini").toString();
        const auto def=provider+"|"+preferences().value("models/"+provider).toString();
        auto group=[this,def](QString title,QStringList keys) {
            bool first=true;
            for(const auto& k:keys) if(models.contains(k)) {
                if(first) {
                    box->addItem(title);
                    static_cast<QStandardItemModel*>(box->model())->item(box->count()-1)->setEnabled(false);
                    first=false;
                }
                auto m=models[k]; auto p=registry.find(m.provider);
                box->addItem(p.icon(),(k==def?"Default · ":"")+p.name+" / "+m.name+(m.id==m.name?"":" · "+m.id),k);
                box->setItemData(box->count()-1,m.details(),Qt::ToolTipRole);
            }
        };
        QMap<QString,QStringList> groups;
        for(const auto& p:registry.providers) for(const auto& m:registry.states.value(p.id).models) {
            if(!(p.name+" "+m.name+" "+m.id).contains(search->text(),Qt::CaseInsensitive)) continue;
            models.insert(m.key(),m); groups[p.id]<<m.key();
        }
        group("Favorites",preferences().value("favorites").toStringList());
        group("Recent",preferences().value("recent").toStringList());
        for(const auto& p:registry.providers) group(p.name,groups[p.id]);
        box->setCurrentIndex(models.contains(chosen)?box->findData(chosen):models.contains(def)?box->findData(def):-1);
        box->setPlaceholderText(models.isEmpty()?"No matching models":"Select a model");
        box->setToolTip(current().details()); more->setEnabled(!current().id.isEmpty()); changed();
    }
};
}
