#pragma once

#include "CharacterPresets.hpp"
#include "LucideIcons.hpp"
#include <QCheckBox>
#include <QDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QScrollBar>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace MotionForge::Ui
{
// The catalog is backed by verified original archives, never a synthetic model.
// File/directory selection is handled outside this modal by the app's native
// QFileDialog, then the same selection state is restored on return.
class CharacterStudio final : public QDialog
{
public:
    enum class Action { None, Add, InstallFiles, InstallFolder };
    struct ViewState {
        QString selectedId,query;
        bool installedOnly=false;
        bool attachToHead=true;
    };

    explicit CharacterStudio(const QString& root, const ViewState& initial, const QString& notice={}, QWidget* parent=nullptr,const QString& headLabel={})
        :QDialog(parent),rows(CharacterPresets::catalog(root)),view(initial)
    {
        setObjectName("characterStudio");setWindowTitle("Character Studio · MotionForge");
        setMinimumSize(520,480);resize(720,580);
        auto* layout=new QVBoxLayout(this);
        auto* heading=new QLabel("Character Studio",this);
        heading->setObjectName("dialogHeading");layout->addWidget(heading);
        auto* summary=new QLabel(this);summary->setObjectName("dialogSubtitle");
        int ready=0;for(const auto& row:rows)if(row.toObject().value("installed").toBool())++ready;
        summary->setText(QString("%1 of %2 presets ready  ·  Original rigs and accessories").arg(ready).arg(rows.size()));
        summary->setWordWrap(true);layout->addWidget(summary);
        auto* filterLine=new QHBoxLayout;layout->addLayout(filterLine);
        search=new QLineEdit(this);search->setObjectName("characterSearch");
        search->setAccessibleName("Search character presets");search->setClearButtonEnabled(true);
        search->setPlaceholderText("Search face rigs, ears or controls…");
        filterLine->addWidget(search,1);
        installedOnly=new QCheckBox("Installed only",this);installedOnly->setObjectName("characterInstalledOnly");
        filterLine->addWidget(installedOnly);
        catalog=new QListWidget(this);catalog->setObjectName("characterPresetCatalog");
        catalog->setAccessibleName("Character rig presets");catalog->setTextElideMode(Qt::ElideRight);
        catalog->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);layout->addWidget(catalog,1);
        details=new QTextBrowser(this);details->setObjectName("characterPresetDetails");
        details->setOpenLinks(false);details->setOpenExternalLinks(false);details->setMinimumHeight(145);
        details->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);layout->addWidget(details,1);

        if(!headLabel.isEmpty()){
            auto* attach=new QCheckBox("Attach to selected head",this);attach->setObjectName("characterAttachToHead");
            attach->setChecked(view.attachToHead);layout->addWidget(attach);
            auto* target=new QLabel("Target: "+headLabel.left(128),this);
            target->setObjectName("dialogSubtitle");target->setWordWrap(true);layout->addWidget(target);
            connect(attach,&QCheckBox::toggled,this,[this](bool on){view.attachToHead=on;});
        }else view.attachToHead=false;

        if(!notice.isEmpty()){
            auto* feedback=new QTextBrowser(this);feedback->setObjectName("characterInstallResult");
            feedback->setOpenLinks(false);feedback->setOpenExternalLinks(false);
            feedback->setPlainText(notice);feedback->setMaximumHeight(85);layout->addWidget(feedback);
        }

        auto* actions=new QHBoxLayout;layout->addLayout(actions);
        auto* files=new QPushButton("Install ZIPs",this);
        auto* folder=new QPushButton("Scan folder",this);
        files->setObjectName("characterInstallFiles");files->setProperty("mfIcon","file-archive");
        folder->setObjectName("characterInstallFolder");folder->setProperty("mfIcon","folder-open");
        files->setToolTip("Select the original ZIP archives. Each archive is checked against its source SHA-256.");
        folder->setToolTip("Find original archive filenames in one chosen folder; only verified archives are installed.");
        actions->addWidget(files);actions->addWidget(folder);actions->addStretch();
        auto* cancel=new QPushButton("Cancel",this);cancel->setProperty("mfIcon","x");
        cancel->setObjectName("characterCancel");actions->addWidget(cancel);
        add=new QPushButton("Add preset",this);add->setToolTip("Add the selected verified original rig to the current project.");
        add->setObjectName("primaryButton");add->setProperty("mfIcon","plus");actions->addWidget(add);
        for(auto* button:{files,folder,cancel,add})button->setAutoDefault(false);
        // A filter edit must not implicitly choose a new rig for an add action.
        // Rebuild restores the same matching preset ID or clears the selection.
        search->setText(view.query);installedOnly->setChecked(view.installedOnly);
        connect(search,&QLineEdit::textChanged,this,[this](const QString& value){view.query=value;rebuild();});
        connect(installedOnly,&QCheckBox::toggled,this,[this](bool enabled){view.installedOnly=enabled;rebuild();});
        connect(catalog,&QListWidget::currentItemChanged,this,[this](QListWidgetItem* item,QListWidgetItem*){
            if(rebuilding)return;
            view.selectedId=item?item->data(Qt::UserRole).toString():QString();
            updateDetails();
        });
        connect(catalog,&QListWidget::itemActivated,this,[this](QListWidgetItem*){choose(Action::Add);});
        connect(add,&QPushButton::clicked,this,[this]{choose(Action::Add);});
        connect(cancel,&QPushButton::clicked,this,&QDialog::reject);
        connect(files,&QPushButton::clicked,this,[this]{choose(Action::InstallFiles);});
        connect(folder,&QPushButton::clicked,this,[this]{choose(Action::InstallFolder);});
        rebuild();
    }
    Action action()const{return chosen;}
    const ViewState& selection()const{return view;}

private:
    QJsonArray rows;
    ViewState view;
    Action chosen=Action::None;
    QLineEdit* search;
    QCheckBox* installedOnly;
    QListWidget* catalog;
    QTextBrowser* details;
    QPushButton* add;
    bool rebuilding=false;

    QJsonObject currentRow()const
    {
        auto* item=catalog->currentItem();if(!item)return {};
        const auto id=item->data(Qt::UserRole).toString();
        for(const auto& value:rows){auto row=value.toObject();if(row.value("id").toString()==id)return row;}
        return {};
    }
    void rebuild()
    {
        rebuilding=true;
        catalog->clear();
        QListWidgetItem* restored=nullptr;
        const auto query=view.query.simplified();
        for(const auto& value:rows){
            const auto row=value.toObject();
            const auto id=row.value("id").toString(), name=row.value("name").toString();
            const bool available=row.value("installed").toBool();
            if(view.installedOnly&&!available)continue;
            const auto searchable=name+" "+id+" "+row.value("description").toString()+" "+row.value("controlHints").toString()+" "+row.value("credit").toString();
            bool match=true;for(const auto& word:query.split(' ',Qt::SkipEmptyParts))if(!searchable.contains(word,Qt::CaseInsensitive))match=false;
            if(!match)continue;
            auto* item=new QListWidgetItem(name+"  ·  "+(available?"Ready":"Not installed"),catalog);
            item->setData(Qt::UserRole,id);
            item->setToolTip(name+"\n"+(available?"Verified original archive":"Original archive required"));
            if(id==view.selectedId)restored=item;
        }
        if(restored)catalog->setCurrentItem(restored);
        else catalog->setCurrentItem(nullptr);
        rebuilding=false;
        updateDetails();
    }
    void updateDetails()
    {
        const auto row=currentRow();const auto* preset=CharacterPresets::find(row.value("id").toString());
        add->setEnabled(preset&&row.value("installed").toBool());
        if(!preset){
            details->setPlainText(catalog->count()==0?
                "No matching presets. Clear the search or Installed only filter. Install the original archives if needed.":
                "Select a preset to read its source, rig controls and installation status.");
            return;
        }
        // Catalog prose is fixed local text, not external HTML; escape values anyway.
        const auto escaped=[](const QString& text){return text.toHtmlEscaped();};
        const QString status=row.value("installed").toBool()?"Verified original archive; ready to add.":"Install the original "+preset->file+" to enable Add preset.";
        details->setHtml("<b>"+escaped(preset->label)+"</b><p>"+escaped(preset->description)+
            "</p><p><b>Author / source</b> · "+escaped(preset->credit)+"</p><p><b>Rig controls</b><br>"+
            escaped(preset->controls)+"</p><p><b>Availability</b> · "+escaped(status)+"</p>");
    }
    void choose(Action action)
    {
        if(action==Action::Add&&!add->isEnabled())return;
        chosen=action;accept();
    }
};
}
