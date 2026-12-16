#include "Generated/Scripts.hpp"
#include "AppHandler.hpp"
#include "AppWindow.hpp"
#include "../Plugins/PluginCatalog.hpp"

#include <QCheckBox>
#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QImageReader>
#include <QBuffer>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QSaveFile>
#include <QSettings>
#include <QTimer>
#include <QVBoxLayout>
#include <QMap>
#include <QPixmap>

namespace CppProject
{
    namespace
    {
        using namespace MotionForge::Plugins;
        QString root()
        {
            const auto path=QDir(user_directory_get().QStr()).filePath("Plugins");
            require(QDir().mkpath(path) && !QFileInfo(path).isSymLink(),"Cannot create plugin directory");
            return path;
        }
        QString manifestPath(const QString& id)
        {return QDir(root()).filePath("plugin-"+id+".json");}
        bool enabled(const QString& id)
        {
            QSettings settings(QDir(root()).filePath("settings.ini"),QSettings::IniFormat);
            return settings.value(id+"/enabled",true).toBool();
        }
        void enable(const QString& id,bool value)
        {
            QSettings settings(QDir(root()).filePath("settings.ini"),QSettings::IniFormat);
            settings.setAtomicSyncRequired(true);settings.setValue(id+"/enabled",value);settings.sync();
            require(settings.status()==QSettings::NoError,"Cannot save plugin settings");
        }
        struct Installed {Entry info;QByteArray bytes;Package data;};
        Installed readInstalled(const QString& path)
        {
            QFile f(path);
            require(!QFileInfo(f).isSymLink() && f.open(QIODevice::ReadOnly) && f.size()<=MaxPackage*2,"Invalid installed manifest");
            const auto o=QJsonDocument::fromJson(f.readAll()).object();
            const auto e=entry(o.value("entry").toObject());
            require(QFileInfo(path).fileName()==QFileInfo(manifestPath(e.id)).fileName(),"Plugin ID does not match filename");
            const auto bytes=QByteArray::fromBase64(o.value("package").toString().toLatin1());
            return {e,bytes,package(bytes,e)};
        }
        QMap<QString,Installed> installed()
        {
            QMap<QString,Installed> result;
            const QDir dir(root());
            for (const auto& name:dir.entryList({"plugin-*.json"},QDir::Files,QDir::Name))
            {
                try {auto p=readInstalled(dir.filePath(name));result.insert(p.info.id,p);}
                catch (const std::exception&) { /* Invalid local data is not activated. */ }
            }
            return result;
        }
        QJsonObject activeUi;
        QByteArray encodeUi(const QJsonObject& o)
        {return QJsonDocument(o).toJson(QJsonDocument::Compact);}
        void saveUi(const QString& id,const QString& version,const QString& command)
        {
            QSettings settings(QDir(root()).filePath("settings.ini"),QSettings::IniFormat);
            settings.setAtomicSyncRequired(true);
            settings.setValue("appearance/plugin",id);
            settings.setValue("appearance/version",version);
            settings.setValue("appearance/command",command);
            settings.sync();
            require(settings.status()==QSettings::NoError,"Cannot save appearance choice");
        }
        QJsonObject loadUi()
        {
            QSettings settings(QDir(root()).filePath("settings.ini"),QSettings::IniFormat);
            const auto id=settings.value("appearance/plugin").toString();
            const auto version=settings.value("appearance/version").toString();
            const auto command=settings.value("appearance/command").toString();
            if(id.isEmpty())return {};
            const auto plugins=installed();
            const auto it=plugins.constFind(id);
            if(it==plugins.constEnd() || it.value().info.version!=version || !enabled(id))return {};
            for(const auto& c:it.value().data.commands)
                if(c.id==command && c.target=="ui")return c.normalized;
            return {};
        }
        bool networkHost(const QUrl& u)
        {
            return https(u.toString()) && QStringList{"kbrdevuz.github.io","github.com",
                "objects.githubusercontent.com","release-assets.githubusercontent.com",
                "github-releases.githubusercontent.com","raw.githubusercontent.com"}.contains(u.host());
        }
        QByteArray download(QUrl url,int limit,bool registryOnly=false)
        {
            QNetworkAccessManager manager;
            for(int hop=0;hop<5;++hop)
            {
                require(networkHost(url) && (!registryOnly || url==QUrl(CatalogUrl)),"Unexpected plugin download host");
                QNetworkRequest request(url);
                request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::ManualRedirectPolicy);
                request.setRawHeader("User-Agent","MotionForge-PluginSDK/3");
                request.setRawHeader("Accept-Encoding","identity");
                auto* reply=manager.get(request);
                QEventLoop loop;QTimer timeout;timeout.setSingleShot(true);
                QByteArray bytes;bool oversized=false,timedOut=false;
                QObject::connect(reply,&QNetworkReply::readyRead,&loop,[&]{
                    const auto chunk=reply->readAll();
                    if(chunk.size()>limit-bytes.size()){oversized=true;reply->abort();}
                    else bytes+=chunk;
                });
                QObject::connect(reply,&QNetworkReply::finished,&loop,&QEventLoop::quit);
                QObject::connect(&timeout,&QTimer::timeout,&loop,[&]{timedOut=true;reply->abort();loop.quit();});
                timeout.start(15000);
                if (!reply->isFinished()) loop.exec();
                const auto tail=reply->readAll();
                if(tail.size()>limit-bytes.size()) oversized=true;else bytes+=tail;
                const auto status=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                const auto redirect=reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
                const auto error=reply->error();
                delete reply;
                require(!oversized && !timedOut,"Plugin request exceeded size or time limit");
                if (status>=300 && status<400 && !redirect.isEmpty())
                { require(!registryOnly,"Registry redirect rejected");url=url.resolved(redirect);continue; }
                require(status==200 && error==QNetworkReply::NoError,"Plugin request failed (check GitHub, Pages and network access)");
                return bytes;
            }
            throw std::runtime_error("Too many plugin download redirects");
        }
        void install(const Entry& e)
        {
            const auto bytes=download(e.download(),MaxPackage);
            package(bytes,e); // Verify checksum, identity, schema and every bounded preset first.
            const auto path=manifestPath(e.id);
            require(!QFileInfo(path).isSymLink(),"Unsafe plugin storage path");
            QSaveFile file(path);
            const auto data=QJsonDocument(QJsonObject{{"entry",e.raw},{"package",QString::fromLatin1(bytes.toBase64())}}).toJson(QJsonDocument::Compact);
            require(file.open(QIODevice::WriteOnly) && file.write(data)==data.size() && file.commit(),"Cannot install plugin atomically");
        }
        bool confirm(QWidget* parent,const QString& title,const QString& body)
        {
            QMessageBox dialog(QMessageBox::Question,title,body,QMessageBox::Yes|QMessageBox::No,parent);
            dialog.setTextFormat(Qt::PlainText);dialog.setDefaultButton(QMessageBox::No);
            return dialog.exec()==QMessageBox::Yes;
        }
        class Marketplace final : public QDialog
        {
            QVector<Entry> catalog;
            QMap<QString,Installed> local;
            QListWidget* list;
            QLabel *detail,*status,*icon;
            QPushButton *refresh,*installButton,*removeButton,*settingsButton,*siteButton,*iconButton;
            QMap<QString,Entry> rows;
            bool busy=false;
            Entry current() const
            {
                const auto item=list->currentItem();
                return item?rows.value(item->data(Qt::UserRole).toString()):Entry{};
            }
            void fill()
            {
                local=installed();rows.clear();
                for(const auto& p:local) rows.insert(p.info.id,p.info);
                for(const auto& e:catalog) rows.insert(e.id,e);
                const auto previous=current().id;
                list->clear();
                for(const auto& e:rows)
                {
                    auto* item=new QListWidgetItem(e.name+"  •  "+e.version+(local.contains(e.id)?"  (installed)":""),list);
                    item->setData(Qt::UserRole,e.id);
                    if(e.id==previous) list->setCurrentItem(item);
                }
                if(!list->currentItem() && list->count()) list->setCurrentRow(0);
                showDetails();
            }
            void showDetails()
            {
                const auto e=current();const bool selected=!e.id.isEmpty();const bool has=local.contains(e.id);
                icon->setPixmap(QPixmap());icon->setText(selected?e.name.left(2).toUpper():"—");
                QString notes=selected?e.name+"\n"+e.author+" · "+e.version+"\n\n"+e.description+"\n\n"+e.website:"No plugins listed.";
                if(selected)
                {
                    QStringList types;for(const auto& type:e.permissions)types.append(type);types.sort();
                    notes+="\nSDK "+QString::number(e.api)+" · "+types.join(", ");
                }
                if(has) notes+="\n\nInstalled: "+local.value(e.id).info.version+(enabled(e.id)?" (enabled)":" (disabled)");
                detail->setText(notes);
                const bool newer=has && QVersionNumber::compare(QVersionNumber::fromString(e.version),QVersionNumber::fromString(local.value(e.id).info.version))>0;
                installButton->setText(has?"Update":"Install");
                installButton->setEnabled(!busy && selected && (!has || newer));
                removeButton->setEnabled(!busy && has);settingsButton->setEnabled(!busy && has);
                siteButton->setEnabled(!busy && selected);iconButton->setEnabled(!busy && selected && !e.icon.isEmpty());
            }
            template<class F> void run(F operation)
            {
                if(busy)return;
                busy=true;refresh->setEnabled(false);list->setEnabled(false);showDetails();
                status->setText("Working…");
                try{operation();}
                catch(const std::exception& e){status->setText(QString::fromUtf8(e.what()));}
                busy=false;refresh->setEnabled(true);list->setEnabled(true);showDetails();
            }
        public:
            explicit Marketplace(QWidget* parent):QDialog(parent)
            {
                setWindowTitle("MotionForge Marketplace");resize(740,510);
                auto* layout=new QVBoxLayout(this);
                auto* intro=new QLabel("Community data-only extensions · Plugin SDK 1–3",this);layout->addWidget(intro);
                auto* body=new QHBoxLayout;list=new QListWidget(this);body->addWidget(list,1);
                auto* card=new QVBoxLayout;icon=new QLabel(this);icon->setFixedSize(64,64);icon->setAlignment(Qt::AlignCenter);card->addWidget(icon);
                detail=new QLabel(this);detail->setTextFormat(Qt::PlainText);detail->setWordWrap(true);card->addWidget(detail);card->addStretch();
                siteButton=new QPushButton("Website",this);iconButton=new QPushButton("Load icon",this);
                card->addWidget(siteButton);card->addWidget(iconButton);body->addLayout(card,1);layout->addLayout(body,1);
                auto* buttons=new QHBoxLayout;
                refresh=new QPushButton("Refresh GitHub registry",this);installButton=new QPushButton("Install",this);
                settingsButton=new QPushButton("Settings",this);removeButton=new QPushButton("Remove",this);
                for(auto* b:{refresh,installButton,settingsButton,removeButton})buttons->addWidget(b);
                layout->addLayout(buttons);
                status=new QLabel("Refresh to retrieve the public GitHub Pages catalog. Installed extensions work offline.",this);
                status->setWordWrap(true);status->setTextFormat(Qt::PlainText);layout->addWidget(status);
                auto* close=new QPushButton("Close",this);layout->addWidget(close);
                connect(close,&QPushButton::clicked,this,[this]{if(!busy)reject();});
                connect(list,&QListWidget::currentItemChanged,this,[this]{showDetails();});
                connect(refresh,&QPushButton::clicked,this,[this]{run([this]{
                    catalog=registry(download(QUrl(CatalogUrl),MaxRegistry,true));fill();
                    status->setText(QString::number(catalog.size())+" published plugins in the registry.");
                });});
                connect(installButton,&QPushButton::clicked,this,[this]{
                    const auto e=current();
                    if(local.contains(e.id) && local.value(e.id).info.repository.compare(e.repository,Qt::CaseInsensitive)!=0)
                    {status->setText("Publisher repository changed; remove the old plugin before installing from a new publisher.");return;}
                    QStringList permissions;for(const auto& type:e.permissions)permissions.append(type);permissions.sort();
                    if(e.id.isEmpty() || !confirm(this,"Install verified plugin",
                        "Install "+e.name+" "+e.version+"?\nPublisher: "+e.repository+"\nCapabilities: "+permissions.join(", ")+"\nOnly validated, user-invoked data contributions will be available."))return;
                    run([this,e]{install(e);fill();status->setText("Installed. Open Extension Studio or Particle Studio in the editor.");});
                });
                connect(settingsButton,&QPushButton::clicked,this,[this]{
                    const auto e=current();if(!local.contains(e.id))return;
                    const bool next=!enabled(e.id);
                    if(QMessageBox::question(this,"Plugin settings",next?"Enable this plugin's contributions?":"Disable this plugin? Previously applied project edits remain unchanged.")==QMessageBox::Yes)
                        run([this,e,next]{enable(e.id,next);status->setText(next?"Plugin enabled.":"Plugin disabled.");});
                });
                connect(removeButton,&QPushButton::clicked,this,[this]{
                    const auto e=current();if(!local.contains(e.id))return;
                    if(confirm(this,"Remove plugin","Remove "+e.name+"? Existing project edits are preserved."))
                        run([this,e]{const auto path=manifestPath(e.id);require(!QFileInfo(path).isSymLink() && QFile::remove(path),"Cannot remove plugin");fill();status->setText("Plugin removed.");});
                });
                connect(siteButton,&QPushButton::clicked,this,[this]{const auto e=current();if(https(e.website))QDesktopServices::openUrl(QUrl(e.website));});
                connect(iconButton,&QPushButton::clicked,this,[this]{
                    const auto e=current();QPixmap picture;
                    run([&]{auto bytes=download(QUrl(e.icon),256*1024);QBuffer buffer(&bytes);buffer.open(QIODevice::ReadOnly);
                        QImageReader reader(&buffer);const auto format=reader.format();
                        require(format=="png" || format=="jpeg" || format=="jpg","Only PNG/JPEG icons are supported");
                        const auto size=reader.size();
                        require(size.isValid() && size.width()<=512 && size.height()<=512,"Unsupported plugin icon");
                        reader.setScaledSize(size.scaled(64,64,Qt::KeepAspectRatio));const auto image=reader.read();
                        require(!image.isNull(),"Invalid icon image");picture=QPixmap::fromImage(image);status->setText("Icon loaded.");});
                    if(!picture.isNull())icon->setPixmap(picture);
                });
                fill();
            }
        protected:
            void reject() override {if(!busy)QDialog::reject();}
        };
        QVector<Preset> builtinPresets()
        {
            return {{"Plume sparks","plume","#FFC36C",40,2,45,12,.65,1,1},
                    {"Falling rain","falling","#8DBDFF",180,4,110,4,.55,.8,160},
                    {"Rising smoke","rising","#A0A0A0",35,4,12,5,2,.7,2},
                    {"Horizontal ring","circle","#63D5FF",60,2,48,0,.6,1,0},
                    {"Random burst","random","#FFFFFF",50,1.5,30,30,.75,1,1},
                    {"Falling snow","falling","#FFFFFF",100,8,12,5,.7,.95,160}};
        }
    }
    void motionforge_marketplace_open()
    {
        if(App->headless)return;
        try {Marketplace dialog(App->mainWindow);App->ExecDialog(&dialog);}
        catch(const std::exception& e){QMessageBox::warning(App->mainWindow,"MotionForge Marketplace",QString::fromUtf8(e.what()));}
    }
    StringType motionforge_particle_preset()
    {
        if(App->headless)return "";
        try
        {
            auto presets=builtinPresets();QStringList names;
            for(const auto& p:presets)names.append("MotionForge / "+p.name);
            const auto extensions=installed();
            for(const auto& extension:extensions)
                if(enabled(extension.info.id))
                    for(const auto& p:extension.data.presets){presets.append(p);names.append(extension.info.name+" ["+extension.info.id+"] / "+p.name);}
            QInputDialog dialog(App->mainWindow);dialog.setWindowTitle("MotionForge Particle Studio");
            dialog.setLabelText("Add an editable particle emitter");dialog.setComboBoxItems(names);dialog.setComboBoxEditable(false);
            if(!App->ExecDialog(&dialog))return "";
            const int index=names.indexOf(dialog.textValue());if(index<0)return "";
            const auto bytes=nativePreset(presets[index]);
            const auto cache=QDir(root()).filePath("PresetCache");
            require(QDir().mkpath(cache) && !QFileInfo(cache).isSymLink(),"Cannot create preset cache");
            const auto path=QDir(cache).filePath(QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex())+".miparticles");
            QSaveFile file(path);
            require(!QFileInfo(path).isSymLink() && file.open(QIODevice::WriteOnly) && file.write(bytes)==bytes.size() && file.commit(),"Cannot prepare native particle preset");
            return path;
        }
        catch(const std::exception& e){QMessageBox::warning(App->mainWindow,"Particle Studio",QString::fromUtf8(e.what()));return "";}
    }
    StringType motionforge_plugin_choose(StringType requestedContext)
    {
        if(App->headless)return "";
        try
        {
            const auto contexts=requestedContext.QStr().split('|');
            struct Choice{QString label;Command command;QString plugin,version;};
            QVector<Choice> choices;
            const auto extensions=installed();
            for(const auto& extension:extensions)
                if(enabled(extension.info.id))
                    for(const auto& c:extension.data.commands)
                        if(contexts.contains(c.context()))
                            choices.append({extension.info.name+" ["+extension.info.id+"] / "+c.name+" ("+c.id+")",c,extension.info.id,extension.info.version});
            QStringList options;
            for(const auto& item:choices)options.append(item.label);
            const QString preview="Preview local SDK 2/3 package…";
            const QString reset="Reset built-in appearance";
            if(contexts.contains("ui"))options.append(reset);
            options.append(preview);
            QInputDialog picker(App->mainWindow);picker.setWindowTitle("MotionForge Extension Studio");
            picker.setLabelText("Choose an extension for the current editor context");
            picker.setComboBoxItems(options);picker.setComboBoxEditable(false);picker.setOkButtonText("Continue");
            if(!App->ExecDialog(&picker))return "";
            auto chosen=picker.textValue();
            if(chosen==reset)
            {
                saveUi("","","");activeUi=QJsonObject{};
                return QStringLiteral("{\"target\":\"ui-reset\"}");
            }
            if(chosen==preview)
            {
                QFileDialog browser(App->mainWindow,"Preview local SDK 2/3 package");
                browser.setFileMode(QFileDialog::ExistingFile);browser.setNameFilter("MotionForge plugin (*.mfplugin *.json)");
                if(!App->ExecDialog(&browser) || browser.selectedFiles().isEmpty())return "";
                const QFileInfo info(browser.selectedFiles().first());
                require(info.isFile() && !info.isSymLink(),"Choose an ordinary local plugin file");
                QFile f(info.filePath());
                require(f.open(QIODevice::ReadOnly) && f.size()<=MaxPackage,"Cannot open bounded local SDK package");
                const auto local=previewPackage(f.read(MaxPackage+1));
                choices.clear();options.clear();
                for(const auto& c:local.commands)
                    if(contexts.contains(c.context()))
                    {choices.append({c.name+" ("+c.id+")",c,{}, {}});options.append(choices.last().label);}
                require(!choices.isEmpty(),"This package has no commands for this editor context");
                QInputDialog select(App->mainWindow);select.setWindowTitle("Local developer preview — not installed");
                select.setLabelText("Choose a validated local contribution");select.setComboBoxItems(options);
                select.setComboBoxEditable(false);select.setOkButtonText("Continue");
                if(!App->ExecDialog(&select))return "";
                chosen=select.textValue();
            }
            for(const auto& item:choices)
                if(item.label==chosen)
                {
                    const auto& c=item.command;
                    const auto rows=c.normalized.value("frames").toArray();
                    const auto summary=c.target=="ui"?QString("Change application appearance. Installed themes persist; local preview lasts until resync/restart."):
                        c.target=="render"?QString("Apply project render settings. Undo/Redo is available."):
                        c.target=="audio"?QString("Change volume/pitch of the selected native audio keyframe."):
                        c.target=="physics"?QString("Apply a physics profile; baking is separate.") :
                        QString("Insert %1 native keyframe(s) at the playhead. Existing keys in the range will block the edit.").arg(rows.size());
                    if(!confirm(App->mainWindow,"Apply extension",
                        c.name+"\n"+c.description+"\n\n"+summary+"\nApply this validated contribution?"))return "";
                    if(c.target=="ui")
                    {
                        if(!item.plugin.isEmpty())saveUi(item.plugin,item.version,c.id);
                        activeUi=c.normalized;
                    }
                    return QString::fromUtf8(QJsonDocument(c.normalized).toJson(QJsonDocument::Compact));
                }
            return "";
        }
        catch(const std::exception& e){QMessageBox::warning(App->mainWindow,"Extension Studio",QString::fromUtf8(e.what()));return "";}
    }

    StringType motionforge_plugin_ui_active()
    {
        if(App->headless)return "";
        try {activeUi=loadUi();return activeUi.isEmpty()?QString():QString::fromUtf8(encodeUi(activeUi));}
        catch(const std::exception&) {activeUi=QJsonObject{};return "";}
    }
    bool motionforge_plugin_ui_clear()
    {
        try {saveUi("","","");activeUi=QJsonObject{};return true;}
        catch(const std::exception&) {return false;}
    }
    bool motionforge_plugin_ui_has_tools()
    {return !activeUi.value("shortcuts").toArray().isEmpty();}
    StringType motionforge_plugin_ui_menu()
    {
        if(App->headless)return "";
        const auto tools=activeUi.value("shortcuts").toArray();
        QStringList names,actions;
        for(const auto& item:tools)
        {
            const auto row=item.toArray();
            names.append(row.at(0).toString()+" ["+row.at(1).toString()+"]");
            actions.append(row.at(1).toString());
        }
        if(names.isEmpty())return "";
        QInputDialog picker(App->mainWindow);picker.setWindowTitle("MotionForge Plugin Tools");
        picker.setLabelText("Choose a built-in action");picker.setComboBoxItems(names);picker.setComboBoxEditable(false);
        if(!App->ExecDialog(&picker))return "";
        return actions.value(names.indexOf(picker.textValue()));
    }

}

