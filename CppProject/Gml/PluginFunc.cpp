#include "Generated/Scripts.hpp"
#include "AppHandler.hpp"
#include "AppWindow.hpp"
#include "../Plugins/PluginCatalog.hpp"
#include "../Plugins/PluginProjectProfile.hpp"
#include "../Plugins/PluginRenderOutput.hpp"
#include "Asset/Surface.hpp"
#include <QDialogButtonBox>
#include <QImageWriter>
#include <QPlainTextEdit>
#include <optional>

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
    namespace PluginRuntime = MotionForge::PluginRuntime;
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
            int visited=0;
            for (const auto& name:dir.entryList({"plugin-*.json"},QDir::Files,QDir::Name))
            {
                if(++visited>512||result.size()>=256)break;
                try {auto p=readInstalled(dir.filePath(name));result.insert(p.info.id,p);}
                catch (const std::exception&) { /* Invalid local data is not activated. */ }
            }
            return result;
        }
        ProjectProfile projectPins;
        uint64_t projectRevision=0;
        PluginRuntime::Context runtimeContext;
        struct ActiveOutput {RuntimeAction action;PluginRuntime::Context input;};
        std::optional<ActiveOutput> activeOutput;
        bool canUse(const Installed& plugin,bool project)
        {return enabled(plugin.info.id)&&(!project||projectAllows(projectPins,plugin.info));}
        bool localDeveloper(const Entry& e){return e.raw.value("local_developer").toBool();}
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
        void saveInstalled(const Entry& e,const QByteArray& bytes)
        {
            const auto current=installed();
            require(current.contains(e.id)||current.size()<256,"Installed plugin limit exceeded");
            package(bytes,e); // Verify checksum, identity, schema and every bounded preset first.
            const auto path=manifestPath(e.id);
            require(!QFileInfo(path).isSymLink(),"Unsafe plugin storage path");
            QSaveFile file(path);
            const auto data=QJsonDocument(QJsonObject{{"entry",e.raw},{"package",QString::fromLatin1(bytes.toBase64())}}).toJson(QJsonDocument::Compact);
            require(file.open(QIODevice::WriteOnly) && file.write(data)==data.size() && file.commit(),"Cannot install plugin atomically");
        }
        void install(const Entry& e)
        {saveInstalled(e,download(e.download(),MaxPackage));}
        QByteArray chooseLocalPackage(QWidget* parent)
        {
            QFileDialog browser(parent,"MotionForge local plugin");
            browser.setFileMode(QFileDialog::ExistingFile);browser.setNameFilter("MotionForge plugin (*.mfplugin *.json)");
            if(!App->ExecDialog(&browser)||browser.selectedFiles().isEmpty())return {};
            const QFileInfo info(browser.selectedFiles().first());
            require(info.isFile()&&!info.isSymLink(),"Choose an ordinary local plugin file");
            QFile f(info.filePath());
            require(f.open(QIODevice::ReadOnly)&&f.size()<=MaxPackage,"Cannot open bounded local SDK package");
            return f.read(MaxPackage+1);
        }
        bool confirm(QWidget* parent,const QString& title,const QString& body)
        {
            QMessageBox dialog(QMessageBox::Question,title,body,QMessageBox::Yes|QMessageBox::No,parent);
            dialog.setTextFormat(Qt::PlainText);dialog.setDefaultButton(QMessageBox::No);
            return dialog.exec()==QMessageBox::Yes;
        }
        bool installLocal(QWidget* parent)
        {
            auto bytes=chooseLocalPackage(parent);if(bytes.isEmpty())return false;
            previewPackage(bytes);
            const auto o=QJsonDocument::fromJson(bytes).object();
            const auto id=o.value("id").toString(),version=o.value("version").toString();
            const auto existing=installed();
            require(!existing.contains(id)||localDeveloper(existing.value(id).info),"Remove the marketplace plugin before installing a local package with its ID");
            QJsonObject raw{{"id",id},{"name",id},{"author","Local developer"},
              {"version",version},{"description","Local development package (not marketplace verified)."},
              {"website","https://github.com/KBRDevUz/MotionForgee"},{"icon",""},{"repository","local/developer"},
              {"release_tag","v"+version},{"asset",o.value("api_version").toInt()>=3?"motionforge-plugin.mfplugin":"motionforge-plugin.json"},
              {"sha256",QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex())},
              {"api_version",o.value("api_version")},{"kind","editor-extensions"},{"capabilities",o.value("capabilities")},{"local_developer",true}};
            const auto e=entry(raw);
            if(!confirm(parent,"Install local developer plugin",
                id+" "+version+"\nThis is a local package, not a marketplace release. It will not execute automatically. Enable it for a project after installation."))return false;
            saveInstalled(e,bytes);return true;
        }
        bool runAllowed(QWidget* parent,const RuntimeAction& action,const QString& origin)
        {
            return confirm(parent,"Run sandboxed plugin code",origin+"\n"+action.name+"\n"+action.description+
              "\n\nRun bounded numeric code with the current editor snapshot? No filesystem, network or external process access. Generated scene edits require a second confirmation.");
        }
        bool confirmGenerated(QWidget* parent,const Command& c,const QString& summary)
        {
            QDialog dialog(parent);dialog.setWindowTitle("Review generated native command");dialog.resize(680,520);
            auto* layout=new QVBoxLayout(&dialog);
            auto* intro=new QLabel(c.name+"\n"+c.description+"\n\n"+summary,&dialog);
            intro->setTextFormat(Qt::PlainText);intro->setWordWrap(true);layout->addWidget(intro);
            auto* output=new QPlainTextEdit(QString::fromUtf8(QJsonDocument(c.normalized).toJson(QJsonDocument::Indented)),&dialog);
            output->setReadOnly(true);layout->addWidget(output,1);
            auto* buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);layout->addWidget(buttons);
            QObject::connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
            QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
            buttons->button(QDialogButtonBox::Ok)->setText("Apply validated output");
            return App->ExecDialog(&dialog);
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
                auto* intro=new QLabel("Community extensions · Plugin SDK 1–4 (sandboxed runtime)",this);layout->addWidget(intro);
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
                auto* localButton=new QPushButton("Install local developer package…",this);layout->addWidget(localButton);
                connect(localButton,&QPushButton::clicked,this,[this]{run([this]{if(installLocal(this)){fill();status->setText("Local plugin installed. Enable it for a project.");}});});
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
                        "Install "+e.name+" "+e.version+"?\nPublisher: "+e.repository+"\nCapabilities: "+permissions.join(", ")+"\nRuntime code is user-invoked and runs in the bounded VM. Enable plugins separately for each project."))return;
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
            struct ScriptChoice {RuntimeAction action;QString origin;};
            QVector<ScriptChoice> scripts;
            const auto context=runtimeContext;
            const auto revision=projectRevision;
            const auto extensions=installed();
            for(const auto& extension:extensions)
                if(canUse(extension,true))
                    for(const auto& p:extension.data.presets){presets.append(p);names.append(extension.info.name+" ["+extension.info.id+"] / "+p.name);}
            for(const auto& extension:extensions)
                if(canUse(extension,true))
                    for(const auto& a:extension.data.runtime)
                        if(a.target=="particle"){scripts.append({a,extension.info.name});names.append(extension.info.name+" ["+extension.info.id+"] / "+a.name+" (code: "+a.id+")");}
            QInputDialog dialog(App->mainWindow);dialog.setWindowTitle("MotionForge Particle Studio");
            dialog.setLabelText("Add an editable particle emitter");dialog.setComboBoxItems(names);dialog.setComboBoxEditable(false);
            if(!App->ExecDialog(&dialog))return "";
            const int index=names.indexOf(dialog.textValue());if(index<0||revision!=projectRevision)return "";
            Preset presetData;
            if(index<presets.size())presetData=presets[index];
            else {
                const auto& item=scripts[index-presets.size()];
                if(!runAllowed(App->mainWindow,item.action,item.origin)||revision!=projectRevision)return "";
                presetData=runtimePreset(item.action,context);
                if(!confirm(App->mainWindow,"Apply generated particle emitter","Add "+presetData.name+" to this project?")||revision!=projectRevision)return "";
            }
            const auto bytes=nativePreset(presetData);
            const auto cache=QDir(root()).filePath("PresetCache");
            require(QDir().mkpath(cache) && !QFileInfo(cache).isSymLink(),"Cannot create preset cache");
            const auto path=QDir(cache).filePath(QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex())+".miparticles");
            QSaveFile file(path);
            require(!QFileInfo(path).isSymLink() && file.open(QIODevice::WriteOnly) && file.write(bytes)==bytes.size() && file.commit(),"Cannot prepare native particle preset");
            return path;
        }
        catch(const std::exception& e){QMessageBox::warning(App->mainWindow,"Particle Studio",QString::fromUtf8(e.what()));return "";}
    }
    StringType motionforge_plugin_choose(StringType requestedContext,BoolType projectScope)
    {
        if(App->headless)return "";
        try
        {
            const auto contexts=requestedContext.QStr().split('|');
            const auto input=runtimeContext;
            const auto revision=projectRevision;
            struct Choice{QString label;Command command;RuntimeAction script;QString plugin,version;bool scripted=false;};
            QVector<Choice> choices;
            auto add=[&](const Package& package,const QString& prefix,const QString& plugin,const QString& version,bool runtime){
                for(const auto& c:package.commands)
                    if(contexts.contains(c.context()))choices.append({prefix+c.name+" ("+c.id+")",c,{},plugin,version,false});
                if(runtime)for(const auto& a:package.runtime)
                    if(contexts.contains(a.context()))choices.append({prefix+a.name+" (code: "+a.id+")",{},a,plugin,version,true});
            };
            const auto extensions=installed();
            for(const auto& extension:extensions)
                if(canUse(extension,projectScope))
                    add(extension.data,extension.info.name+" ["+extension.info.id+"] / ",extension.info.id,extension.info.version,projectScope);
            QStringList options;
            for(const auto& item:choices)options.append(item.label);
            const QString preview="Preview local SDK 2–4 package…";
            const QString reset="Reset built-in appearance";
            if(contexts.contains("ui"))options.append(reset);
            options.append(preview);
            QInputDialog picker(App->mainWindow);picker.setWindowTitle("MotionForge Extension Studio");
            picker.setLabelText(projectScope?"Choose a project-enabled extension or local preview":"Choose an application appearance extension");
            picker.setComboBoxItems(options);picker.setComboBoxEditable(false);picker.setOkButtonText("Continue");
            if(!App->ExecDialog(&picker))return "";
            auto chosen=picker.textValue();
            if(projectScope&&revision!=projectRevision)return "";
            if(chosen==reset)
            {
                saveUi("","","");activeUi=QJsonObject{};
                return QStringLiteral("{\"target\":\"ui-reset\"}");
            }
            if(chosen==preview)
            {
                auto bytes=chooseLocalPackage(App->mainWindow);if(bytes.isEmpty())return "";
                const auto local=previewPackage(bytes);
                choices.clear();options.clear();add(local,"Local preview / ","","",projectScope);
                for(const auto& item:choices)options.append(item.label);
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
                    Command c=item.command;
                    if(item.scripted)
                    {
                        if(!runAllowed(App->mainWindow,item.script,item.plugin.isEmpty()?"Local preview":item.plugin)||revision!=projectRevision)return "";
                        c=runtimeCommand(item.script,input);
                        if(c.target=="tool")
                        {
                            QMessageBox message(QMessageBox::Information,"Plugin tool result",c.name+"\n"+QString::number(c.normalized.value("report").toDouble(),'g',12),QMessageBox::Ok,App->mainWindow);
                            message.setTextFormat(Qt::PlainText);App->ExecDialog(&message);return "";
                        }
                    }
                    const auto rows=c.normalized.value("frames").toArray();
                    const auto summary=c.target=="ui"?QString("Change application appearance. Project and local previews last until project change or resync; global installed themes can persist."):
                        c.target=="render"?QString("Apply project render settings. Undo/Redo is available."):
                        c.target=="audio"?QString("Change volume/pitch of the selected native audio keyframe."):
                        c.target=="physics"?QString("Apply a physics profile; baking is separate.") :
                        QString("Insert %1 native keyframe(s) at the playhead. Existing keys in the range will block the edit.").arg(rows.size());
                    const bool accepted=item.scripted?confirmGenerated(App->mainWindow,c,summary):
                        confirm(App->mainWindow,"Apply extension",c.name+"\n"+c.description+"\n\n"+summary+"\nApply this validated contribution?");
                    if(!accepted||(projectScope&&revision!=projectRevision))return "";
                    if(c.target=="ui")
                    {
                        if(!projectScope&&!item.scripted&&!item.plugin.isEmpty())saveUi(item.plugin,item.version,c.id);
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

    void motionforge_plugin_context_clear(){runtimeContext.clear();}
    void motionforge_plugin_context_set(StringType name,RealType value)
    {
        const auto key=name.QStr();
        if(contextField(key)&&std::isfinite(value)&&std::abs(value)<=1e12&&runtimeContext.size()<PluginRuntime::MaxInputs)
            runtimeContext[key.toStdString()]=value;
    }
    void motionforge_plugin_project_reset(){++projectRevision;projectPins.clear();runtimeContext.clear();activeOutput.reset();}
    BoolType motionforge_plugin_project_load(StringType raw)
    {
        ++projectRevision;projectPins.clear();runtimeContext.clear();activeOutput.reset();
        try{projectPins=projectProfile(raw.QStr().toUtf8());return true;}
        catch(const std::exception&){return false;} // Never load executable code or install plugins from a project.
    }
    StringType motionforge_plugin_project_profile()
    {return QString::fromUtf8(serializeProjectProfile(projectPins));}
    BoolType motionforge_plugin_project_manage()
    {
        if(App->headless)return false;
        try{
            const auto revision=projectRevision;
            QDialog dialog(App->mainWindow);dialog.setWindowTitle("MotionForge Project Plugins");dialog.resize(680,470);
            auto* layout=new QVBoxLayout(&dialog);
            auto* intro=new QLabel("Choose plugins for this project only. Exact package version and SHA-256 are saved with the project. Missing, disabled or updated packages will not run. Changes are saved with the project; installed plugins are shared.",&dialog);
            intro->setWordWrap(true);layout->addWidget(intro);
            auto* list=new QListWidget(&dialog);layout->addWidget(list,1);
            const auto plugins=installed();
            struct Candidate {QString id;ProjectPin pin;};
            QVector<Candidate> candidates;
            auto add=[&](const QString& label,const QString& id,const ProjectPin& pin,bool checked,bool enabledRow){
                auto* item=new QListWidgetItem(label,list);
                item->setData(Qt::UserRole,candidates.size());item->setFlags(item->flags()|Qt::ItemIsUserCheckable);
                item->setCheckState(checked?Qt::Checked:Qt::Unchecked);
                if(!enabledRow)item->setFlags(item->flags()&~Qt::ItemIsEnabled);
                candidates.append({id,pin});
            };
            for(auto it=projectPins.constBegin();it!=projectPins.constEnd();++it)
            {
                if(!plugins.contains(it.key())||!projectAllows(projectPins,plugins.value(it.key()).info))
                    add(it.key()+" "+it.value().version+" · saved pin unavailable (uncheck to remove)",it.key(),it.value(),true,true);
            }
            for(auto it=plugins.constBegin();it!=plugins.constEnd();++it)
            {
                const auto& e=it.value().info;
                const bool current=projectAllows(projectPins,e),globallyEnabled=enabled(e.id);
                const bool stale=projectPins.contains(e.id)&&!current;
                add(e.name+" ["+e.id+"] "+e.version+(localDeveloper(e)?" · local developer":"")+
                    (stale?" · select to replace saved pin":"")+(!globallyEnabled?" · globally disabled":""),
                    e.id,{e.version,e.sha},current,globallyEnabled||current);
            }
            auto* buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);layout->addWidget(buttons);
            QObject::connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
            QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
            if(!App->ExecDialog(&dialog)||revision!=projectRevision)return false;
            ProjectProfile next;
            for(int i=0;i<list->count();++i){auto* item=list->item(i);const int index=item->data(Qt::UserRole).toInt();
                if(item->checkState()==Qt::Checked&&index>=0&&index<candidates.size())
                    next.insert(candidates[index].id,candidates[index].pin);}
            // Current-version rows follow unavailable pins; selecting the new row explicitly replaces the old pin.
            require(next.size()<=128,"At most 128 plugins per project");
            if(serializeProjectProfile(next)==serializeProjectProfile(projectPins))return false;
            projectPins=std::move(next);++projectRevision;activeOutput.reset();return true;
        }catch(const std::exception& e){QMessageBox::warning(App->mainWindow,"Project Plugins",QString::fromUtf8(e.what()));return false;}
    }
    void motionforge_plugin_render_end(){activeOutput.reset();}
    void motionforge_plugin_render_begin(BoolType eligible)
    {
        activeOutput.reset();
        if(!eligible||App->headless)return;
        try{
            const auto revision=projectRevision;
            const auto input=runtimeContext;
            struct Choice {QString label,origin;RuntimeAction action;};
            QVector<Choice> choices;QStringList options{"Built-in image output"};
            const auto plugins=installed();
            for(const auto& plugin:plugins)if(canUse(plugin,true))
                for(const auto& a:plugin.data.runtime)if(a.target=="render-output"){
                    auto label=plugin.info.name+" ["+plugin.info.id+"] / "+a.name+" ("+a.id+")";
                    choices.append({label,plugin.info.id,a});options.append(label);}
            if(choices.isEmpty())return;
            QInputDialog picker(App->mainWindow);picker.setWindowTitle("MotionForge Render Output Provider");
            picker.setLabelText("Choose the output stage for this image/PNG sequence. Native 3D rendering stays unchanged.");
            picker.setComboBoxItems(options);picker.setComboBoxEditable(false);
            if(!App->ExecDialog(&picker))return;
            for(const auto& c:choices)if(c.label==picker.textValue()&&confirm(App->mainWindow,"Run render output provider",
                c.origin+"\n"+c.action.name+"\n"+c.action.description+"\n\nRun this bounded program once per finished image? It can modify RGB but not alpha, depth or destination path."))
            {if(revision==projectRevision)activeOutput=ActiveOutput{c.action,input};break;}
        }catch(const std::exception& e){QMessageBox::warning(App->mainWindow,"Render Output Provider",QString::fromUtf8(e.what()));}
    }
    IntType motionforge_plugin_render_save(IntType surfaceId,StringType filename,RealType frame)
    {
        if(!activeOutput)return 0;
        try{
            auto* surface=FindSurface(surfaceId);
            require(surface&&surface->frameBuffer&&surface->frameBuffer->format==surface_rgba8unorm,"Render provider needs a valid RGBA8 image");
            require(surface->size.width()>0&&surface->size.height()>0&&qint64(surface->size.width())*surface->size.height()<=67108864,"Render provider image size limit");
            auto input=activeOutput->input;input["project.frame"]=PluginRuntime::finite(frame);
            input["project.width"]=surface->size.width();input["project.height"]=surface->size.height();
            const auto transform=PluginRuntime::colorTransform(PluginRuntime::run(activeOutput->action.program,input));
            auto image=surface->ToImage();
            require(!image.isNull()&&image.format()==QImage::Format_RGBA8888,"Cannot read rendered image");
            PluginRuntime::transformRgba(image.bits(),size_t(image.width()),size_t(image.height()),size_t(image.bytesPerLine()),transform);
            QSaveFile file(filename.QStr());file.setDirectWriteFallback(false);
            require(file.open(QIODevice::WriteOnly),"Cannot open image output");
            QImageWriter writer(&file,QFileInfo(filename.QStr()).suffix().toLatin1());
            require(writer.write(image)&&file.commit(),"Cannot save transformed rendered image");
            return 1;
        }catch(const std::exception& e){
            activeOutput.reset();
            QMessageBox::warning(App->mainWindow,"MotionForge Render Output Provider",QString::fromUtf8(e.what())+"\nExport stopped; no unfiltered replacement was written.");
            return -1;
        }
    }

}

