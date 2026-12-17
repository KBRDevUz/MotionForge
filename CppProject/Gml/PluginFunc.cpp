#include "Generated/Scripts.hpp"
#include "AppHandler.hpp"
#include "AppWindow.hpp"
#include "../Plugins/PluginNative.hpp"
#include "../Plugins/PluginProjectProfile.hpp"
#include "../Plugins/PluginRenderOutput.hpp"
#include "Asset/Surface.hpp"
#include <QDialogButtonBox>
#include <QFrame>
#include <QStyle>
#include <QSplitter>
#include <QAbstractItemView>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QLockFile>
#include <QDateTime>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QScrollArea>
#include <QGridLayout>
#include <functional>
#include <QImageWriter>
#include <QPlainTextEdit>
#include <optional>

#include <QCheckBox>
#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QDirIterator>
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
#include <QLineEdit>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <memory>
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
        bool safeMode()
        {
            if(QCoreApplication::arguments().contains("--safe-plugins"))return true;
            QSettings settings(QDir(root()).filePath("settings.ini"),QSettings::IniFormat);
            return settings.value("kernel/safe-mode",false).toBool();
        }
        void setSafeMode(bool value)
        {
            QSettings settings(QDir(root()).filePath("settings.ini"),QSettings::IniFormat);
            settings.setAtomicSyncRequired(true);settings.setValue("kernel/safe-mode",value);settings.sync();
            require(settings.status()==QSettings::NoError,"Cannot save safe mode");
        }
        void diagnostic(const QString& id,const QString& state,const QString& error={},qint64 ms=-1) noexcept
        {
            try{QSettings settings(QDir(root()).filePath("settings.ini"),QSettings::IniFormat);
                settings.setValue(id+"/state",state);settings.setValue(id+"/message",error.left(2048));settings.setValue(id+"/time",QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
                if(ms>=0)settings.setValue(id+"/duration_ms",ms);settings.sync();}catch(...){}
        }
        QString diagnosticText(const QString& id)
        {
            QSettings settings(QDir(root()).filePath("settings.ini"),QSettings::IniFormat);
            return settings.value(id+"/state","Installed").toString()+" · "+settings.value(id+"/time").toString()+"\n"+settings.value(id+"/message").toString()+"\nLast worker duration: "+settings.value(id+"/duration_ms","—").toString()+" ms";
        }
        QString historyDir(const QString& id)
        {
            require(Kernel::id(id.toStdString()),"Invalid history ID");
            auto base=QDir(root()).filePath("Versions");
            require(QDir().mkpath(base)&&!QFileInfo(base).isSymLink(),"Unsafe version history directory");
            auto path=QDir(base).filePath(id);
            require(QDir().mkpath(path)&&!QFileInfo(path).isSymLink(),"Unsafe version directory");
            return path;
        }
        QString historyPath(const QString& id,const QString& sha)
        {require(match(sha,"^[a-f0-9]{64}$"),"Invalid history digest");return QDir(historyDir(id)).filePath(sha+".json");}
        void writeRecord(const QString& path,const QByteArray& data)
        {
            require(!QFileInfo(path).isSymLink(),"Unsafe plugin record path");
            QSaveFile file(path);file.setDirectWriteFallback(false);
            require(file.open(QIODevice::WriteOnly)&&file.write(data)==data.size()&&file.commit(),"Cannot write plugin record atomically");
        }
        QString archivePath(const Entry& e)
        {
            const auto dir=QDir(root()).filePath("NativePackages");
            require(QDir().mkpath(dir)&&!QFileInfo(dir).isSymLink(),"Cannot create native plugin storage");
            return QDir(dir).filePath(e.id+"-"+e.sha+".mfplugin");
        }
        QByteArray readPackageFile(const QString& path,int limit)
        {
            QFile f(path);const QFileInfo info(path);
            require(info.isFile()&&!info.isSymLink()&&f.open(QIODevice::ReadOnly)&&f.size()<=limit,"Cannot open bounded package");
            auto bytes=f.read(limit+1);require(!bytes.isEmpty()&&bytes.size()<=limit,"Invalid package size");return bytes;
        }
        struct Installed {Entry info;QByteArray bytes;Package data;};
        Installed readInstalled(const QString& path,bool retained=false)
        {
            QFile f(path);
            require(!QFileInfo(f).isSymLink() && f.open(QIODevice::ReadOnly) && f.size()<=MaxPackage*2,"Invalid installed manifest");
            const auto o=QJsonDocument::fromJson(f.readAll()).object();
            const auto e=entry(o.value("entry").toObject());
            require(retained?QDir::cleanPath(path)==historyPath(e.id,e.sha):QFileInfo(path).fileName()==QFileInfo(manifestPath(e.id)).fileName(),"Plugin ID/digest does not match record filename");
            if(e.native())return {e,{},nativePackage(readPackageFile(archivePath(e),MaxNativePackage),&e).data};
            const auto bytes=QByteArray::fromBase64(o.value("package").toString().toLatin1());
            return {e,bytes,package(bytes,e)};
        }
        bool samePublisher(const Entry& a,const Entry& b)
        {return a.id==b.id&&a.native()==b.native()&&a.publisherKey==b.publisherKey&&a.repository.compare(b.repository,Qt::CaseInsensitive)==0;}
        QMap<QString,QString> invalidRecords;
        QMap<QString,Installed> installed()
        {
            QMap<QString,Installed> result;invalidRecords.clear();
            const QDir dir(root());
            int visited=0;
            for (const auto& name:dir.entryList({"plugin-*.json"},QDir::Files,QDir::Name))
            {
                if(++visited>512||result.size()>=256)break;
                try {auto p=readInstalled(dir.filePath(name));result.insert(p.info.id,p);}
                catch (const std::exception& e) {invalidRecords.insert(name,QString::fromUtf8(e.what()).left(2048));}
            }
            return result;
        }
        ProjectProfile projectPins;
        QByteArray preservedProjectProfile;
        QMap<QString,Installed> projectPackages(const QMap<QString,Installed>& current)
        {
            auto out=current;
            for(auto it=projectPins.constBegin();it!=projectPins.constEnd();++it){
                if(!current.contains(it.key())||projectAllows(projectPins,current.value(it.key()).info))continue;
                try{auto old=readInstalled(historyPath(it.key(),it.value().sha),true);
                    if(samePublisher(old.info,current.value(it.key()).info)&&projectAllows(projectPins,old.info))out.insert(it.key(),old);
                }catch(const std::exception&){}
            }
            return out;
        }
        std::map<std::string,Kernel::Candidate> candidates(const QMap<QString,Installed>& packages,bool project)
        {
            std::map<std::string,Kernel::Candidate> out;
            for(auto& p:packages){auto id=p.info.id.toStdString();out.emplace(id,Kernel::Candidate{id,Kernel::version(p.info.version.toStdString()),p.data.platform,enabled(p.info.id),!project||projectAllows(projectPins,p.info)});}
            return out;
        }
        Kernel::Resolution resolve(const std::map<std::string,Kernel::Candidate>& all)
        {
            const auto version=QCoreApplication::applicationVersion();
            try{return Kernel::resolve(all,Kernel::version(version.section('-',0,0).toStdString()),version.contains('-'),safeMode());}
            catch(const std::exception&){return Kernel::resolve(all,{0,0,0},true,true);}
        }
        QMap<QString,Installed> activePackages(bool project)
        {
            if(safeMode())return {};auto packages=installed();if(project)packages=projectPackages(packages);
            const auto resolved=resolve(candidates(packages,project));QMap<QString,Installed> active;
            for(auto& id:resolved.order){auto key=QString::fromStdString(id);active.insert(key,packages.value(key));}
            return active;
        }
        uint64_t projectRevision=0;
        PluginRuntime::Context runtimeContext;
        struct WorkspaceButton {QString label,key;};
        QVector<WorkspaceButton> toolbarWorkspace;
        uint64_t toolbarRevision=0;
        bool toolbarValid=false;
        QString workspaceKey(const Installed& extension,const QJsonObject& b)
        {return extension.info.id+":"+extension.info.sha+":"+b.value("id").toString();}
        const QVector<WorkspaceButton>& workspaceToolbar()
        {
            if(toolbarValid&&toolbarRevision==projectRevision)return toolbarWorkspace;
            toolbarWorkspace.clear();toolbarValid=true;toolbarRevision=projectRevision;
            try {
                for(const auto& extension:activePackages(true))
                    for(const auto& row:extension.data.workspace)
                    {
                        const auto b=row.toObject();
                        if(b.value("placement").toString()!="toolbar")continue;
                        toolbarWorkspace.append({b.value("label").toString(),workspaceKey(extension,b)});
                        if(toolbarWorkspace.size()==3)return toolbarWorkspace;
                    }
            }catch(const std::exception&){toolbarWorkspace.clear();}
            return toolbarWorkspace;
        }
        // A host-owned, scrollable dialog. All plugin strings are literal text, not markup.
        bool workspaceModal(QWidget* parent,const QJsonObject& modal,const QString& origin,PluginRuntime::Context& input)
        {
            if(modal.isEmpty())return true;
            QDialog dialog(parent);dialog.setWindowTitle("MotionForge · "+origin);
            dialog.resize(modal.value("size").toString()=="wide"?680:480,460);
            auto* outer=new QVBoxLayout(&dialog);outer->setContentsMargins(24,24,24,20);outer->setSpacing(12);
            auto label=[&](const QString& value,const char* style,QWidget* owner){
                auto* l=new QLabel(value,owner);l->setTextFormat(Qt::PlainText);l->setWordWrap(true);
                if(style)l->setObjectName(style);return l;
            };
            outer->addWidget(label(modal.value("title").toString(),"dialogTitle",&dialog));
            outer->addWidget(label(origin+" · Project extension","dialogSubtitle",&dialog));
            outer->addWidget(label(modal.value("description").toString(),"dialogSubtitle",&dialog));
            auto* scroll=new QScrollArea(&dialog);scroll->setWidgetResizable(true);
            auto* body=new QWidget(scroll);auto* grid=new QGridLayout(body);
            grid->setContentsMargins(0,0,0,0);grid->setSpacing(10);
            const int columns=modal.value("columns").toInt();int row=0,col=0;
            for(int c=0;c<columns;++c)grid->setColumnStretch(c,1);
            struct Field {std::string key;std::function<double()> value;};
            QVector<Field> fields;
            for(const auto& v:modal.value("controls").toArray())
            {
                const auto f=v.toObject();const auto type=f.value("type").toString();
                if(type=="heading"||type=="text"||type=="separator"){
                    if(col){++row;col=0;}
                    if(type=="separator"){auto* line=new QFrame(body);line->setFrameShape(QFrame::HLine);grid->addWidget(line,row++,0,1,columns);}
                    else grid->addWidget(label(f.value("label").toString(),type=="heading"?"sectionTitle":"dialogSubtitle",body),row++,0,1,columns);
                    continue;
                }
                auto* card=new QFrame(body);card->setObjectName("surfaceCard");
                auto* l=new QVBoxLayout(card);l->setContentsMargins(12,10,12,10);l->setSpacing(6);
                auto* title=label(f.value("label").toString(),nullptr,card);
                l->addWidget(title);
                const auto key=("ui."+f.value("id").toString()).toStdString();
                if(type=="number"){
                    auto* number=new QDoubleSpinBox(card);number->setDecimals(3);
                    number->setRange(f.value("min").toDouble(),f.value("max").toDouble());number->setSingleStep(f.value("step").toDouble());number->setValue(f.value("default").toDouble());
                    title->setBuddy(number);number->setAccessibleName(title->text());l->addWidget(number);
                    fields.append({key,[number]{return number->value();}});
                }else if(type=="switch"){
                    auto* toggle=new QCheckBox("Enabled",card);toggle->setChecked(f.value("default").toBool());
                    title->setBuddy(toggle);toggle->setAccessibleName(title->text());l->addWidget(toggle);
                    fields.append({key,[toggle]{return toggle->isChecked()?1.0:0.0;}});
                }else if(type=="select"){
                    auto* select=new QComboBox(card);for(const auto& option:f.value("options").toArray())select->addItem(option.toString());
                    select->setCurrentIndex(f.value("default").toInt());title->setBuddy(select);select->setAccessibleName(title->text());l->addWidget(select);
                    fields.append({key,[select]{return double(select->currentIndex());}});
                }
                grid->addWidget(card,row,col);if(++col==columns){++row;col=0;}
            }
            grid->setRowStretch(row+(col?1:0),1);scroll->setWidget(body);outer->addWidget(scroll,1);
            outer->addWidget(label("Only these numeric values are sent to the isolated plugin worker. Review the proposed edits before applying.","dialogSubtitle",&dialog));
            auto* box=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);
            box->button(QDialogButtonBox::Ok)->setText(modal.value("submit").toString());
            outer->addWidget(box);QObject::connect(box,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
            QObject::connect(box,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
            if(App->ExecDialog(&dialog)!=QDialog::Accepted)return false;
            require(input.size()+size_t(fields.size())<=PluginRuntime::MaxInputs,"Workspace input limit");
            for(const auto& field:fields)input.emplace(field.key,PluginRuntime::finite(field.value()));
            return true;
        }

        std::vector<Kernel::Choice> registeredProviders(const QMap<QString,Installed>& packages,const char* service)
        {
            auto all=candidates(packages,true);return Kernel::providers(all,resolve(all),service);
        }
        struct ActiveOutput {RuntimeAction action;PluginRuntime::Context input;std::optional<PluginRuntime::ColorTransform> nativeTransform;};
        std::optional<ActiveOutput> activeOutput;
        PluginRuntime::Output nativeOutput(const QString& id,const QString& version,const RuntimeAction& a,const PluginRuntime::Context& context,const QString& expectedSha={})
        {
            const auto packages=activePackages(true);const auto current=packages.value(id);
            require(current.info.native()&&current.info.version==version&&(expectedSha.isEmpty()||current.info.sha==expectedSha),"Native plugin is disabled, incompatible, blocked, or not pinned to this project");
            auto bytes=readPackageFile(archivePath(current.info),MaxNativePackage);
            nativePackage(bytes,&current.info);
            QElapsedTimer timer;timer.start();diagnostic(id,"Initializing");
            try{
                auto out=runNativeWorker(bytes,a,context);require(a.target=="tool"||!out.reported,"Only native tool actions may report");
                diagnostic(id,"Completed",{},timer.elapsed());return out;
            }catch(const std::exception& e){diagnostic(id,"Failed",QString::fromUtf8(e.what()),timer.elapsed());throw;}
        }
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
            const auto plugins=activePackages(false);
            const auto it=plugins.constFind(id);
            if(it==plugins.constEnd() || it.value().info.version!=version || !enabled(id))return {};
            for(const auto& c:it.value().data.commands)
                if(c.id==command && c.target=="ui")return c.normalized;
            return {};
        }
        bool networkHost(const QUrl& u)
        {
            return https(u.toString()) && QStringList{"kbrdevuz.github.io","s270.surkhandc2.uz","github.com",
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
                request.setRawHeader("User-Agent","MotionForge-PluginSDK/6");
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
        void checkStorageBudget(qint64 incoming)
        {
            constexpr qint64 budget=4LL*1024*1024*1024;
            QDirIterator files(root(),QDir::Files|QDir::NoSymLinks,QDirIterator::Subdirectories);
            qint64 used=0;int count=0;
            while(files.hasNext()){
                files.next();used+=files.fileInfo().size();
                require(++count<=20000&&used<=budget,"Plugin storage limit reached; remove unused packages");
            }
            require(incoming>=0&&incoming<=budget-used,"Plugin storage limit reached; remove unused retained versions");
        }
        void saveInstalled(const Entry& e,const QByteArray& bytes)
        {
            QLockFile lock(QDir(root()).filePath("kernel.lock"));require(lock.tryLock(2000),"Plugin registry is busy");
            checkStorageBudget(qint64(bytes.size())*3+MaxPackage*4); // allowance for atomic record writes
            const auto current=installed();
            require(current.contains(e.id)||current.size()<256,"Installed plugin limit exceeded");
            const auto history=QDir(historyDir(e.id));const auto existing=history.entryList({"*.json"},QDir::Files);
            require(existing.size()<64||existing.contains(e.sha+".json"),"Version history limit reached; remove unused retained versions explicitly");
            if(current.contains(e.id)){
                const auto old=current.value(e.id).info;
                require(samePublisher(old,e),"Publisher or package kind changed; remove the old package first");
                require(QVersionNumber::compare(QVersionNumber::fromString(e.version),QVersionNumber::fromString(old.version))>0,"Update must have a newer version");
                writeRecord(historyPath(old.id,old.sha),readPackageFile(manifestPath(old.id),MaxPackage*2));
            }
            if(e.native()){
                const auto verified=nativePackage(bytes,&e);const auto version=QCoreApplication::applicationVersion();
                require(verified.data.platform.app.contains(Kernel::version(version.section('-',0,0).toStdString()))&&
                    (!version.contains('-')||verified.data.platform.allowPrerelease),"Plugin is incompatible with this MotionForge version");
                writeRecord(archivePath(e),bytes);
            }else package(bytes,e);
            const auto data=QJsonDocument(QJsonObject{{"entry",e.raw},{"package",e.native()?QString():QString::fromLatin1(bytes.toBase64())}}).toJson(QJsonDocument::Compact);
            writeRecord(historyPath(e.id,e.sha),data);
            writeRecord(manifestPath(e.id),data); // The old record and package remain available.
            if(!current.contains(e.id))enable(e.id,true);diagnostic(e.id,"Installed");
        }
        QVector<Entry> history(const Entry& active)
        {
            QVector<Entry> out;const QDir dir(historyDir(active.id));int count=0;
            for(const auto& name:dir.entryList({"*.json"},QDir::Files,QDir::Name)){
                if(++count>64)break;
                try{auto p=readInstalled(dir.filePath(name),true);if(samePublisher(p.info,active)&&p.info.sha!=active.sha)out.append(p.info);}catch(const std::exception&){}
            }
            std::sort(out.begin(),out.end(),[](const Entry& a,const Entry& b){return Kernel::version(a.version.toStdString())>Kernel::version(b.version.toStdString());});
            return out;
        }
        void rollback(const Entry& active,const Entry& retained)
        {
            QLockFile lock(QDir(root()).filePath("kernel.lock"));require(lock.tryLock(2000),"Plugin registry is busy");
            auto current=readInstalled(manifestPath(active.id));auto previous=readInstalled(historyPath(retained.id,retained.sha),true);
            require(current.info.sha==active.sha&&samePublisher(current.info,previous.info),"Plugin changed or publisher mismatch");
            writeRecord(historyPath(current.info.id,current.info.sha),readPackageFile(manifestPath(current.info.id),MaxPackage*2));
            writeRecord(manifestPath(active.id),readPackageFile(historyPath(retained.id,retained.sha),MaxPackage*2));
            diagnostic(active.id,"Rolled back",retained.version);
        }
        void removeRetained(const Entry& active,const Entry& retained)
        {
            QLockFile lock(QDir(root()).filePath("kernel.lock"));require(lock.tryLock(2000),"Plugin registry is busy");
            auto current=readInstalled(manifestPath(active.id));auto previous=readInstalled(historyPath(retained.id,retained.sha),true);
            require(current.info.sha==active.sha&&previous.info.sha!=current.info.sha&&samePublisher(current.info,previous.info),"Refusing to remove active/different publisher version");
            require(!projectAllows(projectPins,previous.info),"Cannot remove a version pinned to the current project");
            const auto path=historyPath(previous.info.id,previous.info.sha);require(!QFileInfo(path).isSymLink()&&QFile::remove(path),"Cannot remove retained metadata");
            if(previous.info.native()){const auto archive=archivePath(previous.info);if(!QFileInfo(archive).isSymLink())QFile::remove(archive);}
        }
        bool confirm(QWidget* parent,const QString& title,const QString& body);
        QString metadataText(const Package& p)
        {
            QStringList permissions,deps,providers,conflicts,after;
            auto versionText=[](const Kernel::Version& v){return QString::number(v[0])+"."+QString::number(v[1])+"."+QString::number(v[2]);};
            for(auto& x:p.platform.permissions)permissions.append(QString::fromStdString(x));
            for(auto& x:p.platform.dependencies)deps.append(QString::fromStdString(x.id)+" ["+versionText(x.range.min)+", "+versionText(x.range.max)+")"+(x.optional?" (optional)":" (required)"));
            for(auto& x:p.platform.conflicts)conflicts.append(QString::fromStdString(x));
            for(auto& x:p.platform.loadAfter)after.append(QString::fromStdString(x));
            for(auto& x:p.platform.providers)providers.append(QString::fromStdString(x.service)+" / "+QString::fromStdString(x.id)+" ("+QString::number(x.priority)+")");
            return "Type: "+QString::fromStdString(p.platform.type)+" · Channel: "+QString::fromStdString(p.platform.channel)+
                "\nPermissions: "+(permissions.isEmpty()?QString("Legacy bounded capabilities"):permissions.join(", "))+
                "\nApplication: ["+versionText(p.platform.app.min)+", "+versionText(p.platform.app.max)+") · API "+QString::number(p.platform.apiMin)+"–"+QString::number(p.platform.apiMax)+(p.platform.allowPrerelease?" · prerelease allowed":" · stable only")+
                "\nDependencies: "+(deps.isEmpty()?QString("None"):deps.join(", "))+
                "\nConflicts: "+(conflicts.isEmpty()?QString("None"):conflicts.join(", "))+
                "\nLoad after: "+(after.isEmpty()?QString("None"):after.join(", "))+
                "\nProviders: "+(providers.isEmpty()?QString("None"):providers.join(", "))+
                "\nWorkspace buttons: "+QString::number(p.workspace.size());
        }
        bool install(const Entry& e,QWidget* parent)
        {
            auto bytes=download(e.download(),e.native()?MaxNativePackage:MaxPackage);
            if(e.native()){auto verified=nativePackage(bytes,&e);
                if(!confirm(parent,"Verified signed package",e.id+" "+e.version+"\nKey: "+e.publisherKey+"\n"+metadataText(verified.data)+"\nInstall without running code?"))return false;}
            saveInstalled(e,bytes);return true;
        }
        void uninstall(const Entry& active)
        {
            QLockFile lock(QDir(root()).filePath("kernel.lock"));require(lock.tryLock(2000),"Plugin registry is busy");
            const auto current=readInstalled(manifestPath(active.id));require(current.info.sha==active.sha,"Plugin changed");
            auto versions=history(current.info);versions.append(current.info);
            const auto path=manifestPath(active.id);require(!QFileInfo(path).isSymLink()&&QFile::remove(path),"Cannot remove active plugin record");
            for(auto& e:versions){
                const auto record=historyPath(e.id,e.sha);if(!QFileInfo(record).isSymLink())QFile::remove(record);
                if(e.native()){const auto archive=archivePath(e);if(!QFileInfo(archive).isSymLink())QFile::remove(archive);}
            }
            diagnostic(active.id,"Removed");
        }
        QByteArray localFile(const QString& path)
        {
            auto data=readPackageFile(path,MaxNativePackage);
            const auto suffix=QFileInfo(path).suffix().toLower();const bool native=data.startsWith("PK\003\004");
            if(native)require(suffix=="mfplugin","Native archives must use .mfplugin");
            else {const auto api=QJsonDocument::fromJson(data).object().value("api_version").toInt();
                require(api==5?suffix=="mfsettings":suffix=="json"||(suffix=="mfplugin"&&(api==3||api==4)),"Settings use .mfsettings; legacy SDK files use .json or .mfplugin");}
            return data;
        }
        QByteArray chooseLocalPackage(QWidget* parent)
        {
            QFileDialog browser(parent,"MotionForge local plugin");
            browser.setFileMode(QFileDialog::ExistingFile);browser.setNameFilter("MotionForge packages (*.mfplugin *.mfsettings *.json)");
            if(!App->ExecDialog(&browser)||browser.selectedFiles().isEmpty())return {};
            return localFile(browser.selectedFiles().first());
        }
        bool confirm(QWidget* parent,const QString& title,const QString& body)
        {
            QMessageBox dialog(QMessageBox::Question,title,body,QMessageBox::Yes|QMessageBox::No,parent);
            dialog.setTextFormat(Qt::PlainText);dialog.setDefaultButton(QMessageBox::No);
            return dialog.exec()==QMessageBox::Yes;
        }
        bool installLocalBytes(QWidget* parent,const QByteArray& bytes)
        {
            if(bytes.isEmpty())return false;
            const bool native=bytes.startsWith("PK\003\004");
            NativePackage verified;QJsonObject o;
            if(native){verified=nativePackage(bytes);o=verified.manifest;}else{previewPackage(bytes);o=QJsonDocument::fromJson(bytes).object();}
            const auto id=o.value("id").toString(),version=o.value("version").toString();const auto api=o.value("api_version").toInt();
            const auto existing=installed();
            require(!existing.contains(id)||localDeveloper(existing.value(id).info),"Remove the marketplace plugin before installing a local package with its ID");
            QJsonObject raw{{"id",id},{"name",native?o.value("name").toString():id},{"author",native?o.value("author").toString():QString("Local developer")},
              {"version",version},{"description",native?o.value("description").toString():QString("Local development package (not marketplace verified).")},
              {"website","https://github.com/KBRDevUz/MotionForgee"},{"icon",""},{"repository","local/developer"},
              {"release_tag","v"+version},{"asset",api==5&&!native?"motionforge-plugin.mfsettings":api>=3?"motionforge-plugin.mfplugin":"motionforge-plugin.json"},
              {"sha256",digest(bytes)},{"api_version",api},{"kind",native?"native-plugin":"editor-extensions"},{"capabilities",o.value("capabilities")},{"local_developer",true}};
            if(native)raw.insert("publisher_key_sha256",verified.fingerprint);
            if(api==6)raw.insert("update_channel",QString::fromStdString(verified.data.platform.channel));
            const auto e=entry(raw);
            if(!confirm(parent,"Install local developer package",
                id+" "+version+(native?"\nPublisher key SHA-256: "+verified.fingerprint+"\n"+metadataText(verified.data):"")+ "\nLocal package, not a marketplace identity verification. It will not execute automatically. Enable it for a project after installation."))return false;
            saveInstalled(e,bytes);return true;
        }
        bool installLocal(QWidget* parent){return installLocalBytes(parent,chooseLocalPackage(parent));}
        bool runAllowed(QWidget* parent,const RuntimeAction& action,const QString& origin,bool native=false)
        {
            return confirm(parent,native?"Run signed native worker":"Run sandboxed plugin code",origin+"\n"+action.name+"\n"+action.description+"\nRequested action: "+action.target+
              (native?"\n\nRun the Windows AppContainer worker with the numeric editor snapshot? It is third-party native code. Only reviewed outputs can modify the project.":"\n\nRun bounded numeric code with the current editor snapshot? No filesystem, network or external process access. Generated scene edits require a second confirmation."));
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
            QLineEdit* search;
            QComboBox *filter,*channel;
            Kernel::Resolution availability;
            QPlainTextEdit* detail;
            QLabel *status,*icon,*detailTitle,*detailMeta;
            QPushButton *refresh,*installButton,*removeButton,*settingsButton,*siteButton,*iconButton,*versionsButton,*safeButton,*diagButton;
            QMap<QString,Entry> rows;
            bool busy=false;
            Entry current() const
            {
                const auto item=list->currentItem();
                return item?rows.value(item->data(Qt::UserRole).toString()):Entry{};
            }
            static bool oneEdit(const QString& a,const QString& b)
            {
                if(std::abs(a.size()-b.size())>1)return false;
                int i=0,j=0,edits=0;
                while(i<a.size()&&j<b.size()){
                    if(a[i]==b[j]){++i;++j;continue;}
                    if(++edits>1)return false;
                    if(a.size()>=b.size())++i;
                    if(b.size()>=a.size())++j;
                }
                return edits+(i<a.size()||j<b.size()?1:0)<=1;
            }
            static int score(const Entry& e,const QStringList& words)
            {
                const auto name=e.name.toCaseFolded();
                const auto hay=(e.id+" "+e.name+" "+e.author+" "+e.description+" "+e.keywords.join(" ")+" "+e.kind).toCaseFolded();
                const auto tokens=hay.split(QRegularExpression("[^\\p{L}\\p{N}]+"),Qt::SkipEmptyParts);
                int total=0;
                for(const auto& word:words){
                    if(name.contains(word))total+=5;
                    else if(hay.contains(word))total+=3;
                    else if(word.size()>=4&&word.size()<=48&&std::any_of(tokens.begin(),tokens.end(),[&](const QString& t){return oneEdit(word,t);}))total+=1;
                    else return -1;
                }
                return total;
            }
            void fill()
            {
                local=installed();availability=resolve(candidates(local,false));rows.clear();
                for(const auto& p:local) rows.insert(p.info.id,p.info);
                for(const auto& e:catalog) rows.insert(e.id,e);
                const auto previous=current().id;
                list->clear();
                const auto words=search->text().left(256).simplified().toCaseFolded().split(' ',Qt::SkipEmptyParts);
                QVector<QPair<int,Entry>> ranked;
                for(const auto& e:rows){
                    const bool has=local.contains(e.id),on=has&&enabled(e.id),blocked=has&&!availability.active(e.id.toStdString());
                    const bool update=has&&samePublisher(local.value(e.id).info,e)&&Kernel::version(e.version.toStdString())>Kernel::version(local.value(e.id).info.version.toStdString());
                    const int f=filter->currentIndex();
                    if((f==1&&!has)||(f==2&&has)||(f==3&&!update)||(f==4&&(!has||on))||(f==5&&(!on||!blocked))||(f==6&&(!has||!localDeveloper(local.value(e.id).info))))continue;
                    if(channel->currentIndex()>0&&channel->currentText()!=e.channel)continue;
                    const int rank=score(e,words);if(rank>=0)ranked.append(qMakePair(rank,e));}
                std::sort(ranked.begin(),ranked.end(),[](const auto& a,const auto& b){return a.first!=b.first?a.first>b.first:a.second.id<b.second.id;});
                for(const auto& hit:ranked)
                {
                    const auto& e=hit.second;
                    const auto state=local.contains(e.id)?(availability.active(e.id.toStdString())?"Installed":"Blocked or disabled"):"Available";
                    auto* item=new QListWidgetItem(style()->standardIcon(e.native()?QStyle::SP_ComputerIcon:QStyle::SP_FileIcon),
                        e.name+"\n"+e.author+" · "+e.version+" · "+state,list);
                    item->setToolTip(e.name+" · "+e.id);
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
                detailTitle->setText(selected?e.name:"Select a plugin");
                detailMeta->setText(selected?e.author+" · "+e.version+" · "+(has?"Installed":"Available"):"Search the community catalog");
                QString notes=selected?e.description+"\n\n"+e.website:"No plugins listed.";
                if(selected)
                {
                    QStringList types;for(const auto& type:e.permissions)types.append(type);types.sort();
                    notes+="\nSDK "+QString::number(e.api)+" · "+(e.native()?"Native .mfplugin":e.api==5?"Settings .mfsettings":"Legacy extension")+" · "+types.join(", ");
                    if(e.native())notes+="\nPublisher key SHA-256: "+e.publisherKey;
                }
                if(has){notes+="\n\nInstalled: "+local.value(e.id).info.version+(enabled(e.id)?" (enabled)":" (disabled)")+"\n"+metadataText(local.value(e.id).data);
                    auto reason=availability.blocked.find(e.id.toStdString());if(reason!=availability.blocked.end())notes+="\nBlocked: "+QString::fromStdString(reason->second);
                    notes+="\n"+diagnosticText(e.id);
                }
                detail->setPlainText(notes);
                const bool newer=has && QVersionNumber::compare(QVersionNumber::fromString(e.version),QVersionNumber::fromString(local.value(e.id).info.version))>0;
                installButton->setText(has?"Update":"Install");
                installButton->setEnabled(!busy && selected && (!has || newer));
                removeButton->setEnabled(!busy && has);settingsButton->setEnabled(!busy && has);versionsButton->setEnabled(!busy&&has);settingsButton->setText(has&&enabled(e.id)?"Disable":"Enable");safeButton->setText(safeMode()?"Exit safe mode":"Enter safe mode");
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
                setWindowTitle("MotionForge Plugin Manager");resize(960,720);
                auto* layout=new QVBoxLayout(this);layout->setContentsMargins(24,24,24,20);layout->setSpacing(12);
                auto* title=new QLabel("Plugin Manager",this);title->setObjectName("dialogTitle");layout->addWidget(title);
                auto* intro=new QLabel("Discover, install and manage plugins and settings packs.",this);intro->setObjectName("dialogSubtitle");layout->addWidget(intro);
                auto* searchRow=new QHBoxLayout;
                search=new QLineEdit(this);search->setPlaceholderText("Search by name, author, keyword…");search->setMaxLength(256);search->setClearButtonEnabled(true);
                searchRow->addWidget(search,1);refresh=new QPushButton(style()->standardIcon(QStyle::SP_BrowserReload),"Search GitHub",this);refresh->setObjectName("primaryButton");searchRow->addWidget(refresh);layout->addLayout(searchRow);
                auto* filters=new QHBoxLayout;filter=new QComboBox(this);filter->addItems({"All","Installed","Available","Updates","Disabled","Incompatible / blocked","Development"});
                filter->setAccessibleName("Filter plugins");
                channel=new QComboBox(this);channel->addItems({"All channels","stable","beta","alpha","development"});channel->setAccessibleName("Release channel");
                filters->addWidget(filter,1);filters->addWidget(channel,1);layout->addLayout(filters);
                auto* body=new QSplitter(Qt::Horizontal,this);body->setChildrenCollapsible(false);layout->addWidget(body,1);
                auto* left=new QWidget(body);auto* leftLayout=new QVBoxLayout(left);leftLayout->setContentsMargins(0,0,0,0);leftLayout->setSpacing(8);
                auto* listTitle=new QLabel("Packages",left);listTitle->setObjectName("sectionTitle");leftLayout->addWidget(listTitle);
                list=new QListWidget(left);list->setSpacing(3);list->setWordWrap(true);list->setIconSize(QSize(26,26));leftLayout->addWidget(list,1);
                body->addWidget(left);
                auto* detailsCard=new QFrame(body);detailsCard->setObjectName("surfaceCard");auto* card=new QVBoxLayout(detailsCard);card->setContentsMargins(16,16,16,16);card->setSpacing(10);
                auto* profile=new QHBoxLayout;icon=new QLabel(detailsCard);icon->setObjectName("pluginIcon");icon->setFixedSize(64,64);icon->setAlignment(Qt::AlignCenter);profile->addWidget(icon);
                auto* identity=new QVBoxLayout;detailTitle=new QLabel("Select a plugin",detailsCard);detailTitle->setObjectName("sectionTitle");detailTitle->setTextFormat(Qt::PlainText);detailTitle->setWordWrap(true);identity->addWidget(detailTitle);
                detailMeta=new QLabel(detailsCard);detailMeta->setObjectName("dialogSubtitle");detailMeta->setTextFormat(Qt::PlainText);detailMeta->setWordWrap(true);identity->addWidget(detailMeta);profile->addLayout(identity,1);card->addLayout(profile);
                detail=new QPlainTextEdit(detailsCard);detail->setReadOnly(true);card->addWidget(detail,1);
                installButton=new QPushButton(style()->standardIcon(QStyle::SP_ArrowDown),"Install",detailsCard);installButton->setObjectName("primaryButton");
                settingsButton=new QPushButton("Enable",detailsCard);removeButton=new QPushButton(style()->standardIcon(QStyle::SP_TrashIcon),"Uninstall",detailsCard);removeButton->setObjectName("dangerButton");
                versionsButton=new QPushButton("Versions / rollback",detailsCard);
                siteButton=new QPushButton(style()->standardIcon(QStyle::SP_DialogOpenButton),"Website",detailsCard);iconButton=new QPushButton("Load icon",detailsCard);
                auto* actions=new QGridLayout;actions->setSpacing(8);actions->addWidget(installButton,0,0);actions->addWidget(settingsButton,0,1);
                actions->addWidget(versionsButton,1,0);actions->addWidget(removeButton,1,1);actions->addWidget(siteButton,2,0);actions->addWidget(iconButton,2,1);card->addLayout(actions);
                body->addWidget(detailsCard);body->setStretchFactor(0,2);body->setStretchFactor(1,3);
                status=new QLabel("Search to retrieve the public GitHub Pages catalog. Installed packages work offline.",this);
                status->setObjectName("statusPanel");status->setWordWrap(true);status->setTextFormat(Qt::PlainText);layout->addWidget(status);
                auto* recovery=new QHBoxLayout;safeButton=new QPushButton("Enter safe mode",this);diagButton=new QPushButton(style()->standardIcon(QStyle::SP_MessageBoxInformation),"Diagnostics",this);recovery->addWidget(safeButton);recovery->addWidget(diagButton);layout->addLayout(recovery);
                auto* footer=new QHBoxLayout;auto* localButton=new QPushButton(style()->standardIcon(QStyle::SP_DialogOpenButton),"Install local package…",this);footer->addWidget(localButton);footer->addStretch();auto* close=new QPushButton("Close",this);footer->addWidget(close);layout->addLayout(footer);
                connect(localButton,&QPushButton::clicked,this,[this]{run([this]{if(installLocal(this)){fill();status->setText("Local plugin installed. Enable it for a project.");}});});
                connect(close,&QPushButton::clicked,this,[this]{if(!busy)reject();});
                connect(list,&QListWidget::currentItemChanged,this,[this]{showDetails();});
                connect(search,&QLineEdit::returnPressed,refresh,&QPushButton::click);
                connect(refresh,&QPushButton::clicked,this,[this]{run([this]{
                    fill();catalog=registry(download(QUrl(CatalogUrl),MaxRegistry,true));fill();
                    status->setText(QString::number(list->count())+" matching packages · "+QString::number(catalog.size())+" registry entries.");
                });});
                connect(installButton,&QPushButton::clicked,this,[this]{
                    const auto e=current();
                    if(local.contains(e.id) && local.value(e.id).info.repository.compare(e.repository,Qt::CaseInsensitive)!=0)
                    {status->setText("Publisher repository changed; remove the old plugin before installing from a new publisher.");return;}
                    QStringList permissions;for(const auto& type:e.permissions)permissions.append(type);permissions.sort();
                    if(e.id.isEmpty() || !confirm(this,"Install verified plugin",
                        "Install "+e.name+" "+e.version+"?\nPublisher: "+e.repository+"\nCapabilities: "+permissions.join(", ")+"\nNative packages run only on explicit action requests in AppContainer; legacy VM code is bounded. Enable plugins separately for each project."))return;
                    run([this,e]{if(install(e,this)){fill();status->setText("Installed. Enable project pins to invoke actions.");}});
                });
                connect(settingsButton,&QPushButton::clicked,this,[this]{
                    const auto e=current();if(!local.contains(e.id))return;
                    const bool next=!enabled(e.id);
                    if(QMessageBox::question(this,"Plugin settings",next?"Enable this plugin's contributions?":"Disable this plugin? Previously applied project edits remain unchanged.")==QMessageBox::Yes)
                        run([this,e,next]{enable(e.id,next);diagnostic(e.id,next?"Enabled":"Disabled");fill();status->setText(next?"Plugin enabled.":"Plugin disabled.");});
                });
                connect(removeButton,&QPushButton::clicked,this,[this]{
                    const auto e=current();if(!local.contains(e.id))return;
                    if(confirm(this,"Uninstall plugin","Remove "+e.name+" and its retained versions? Existing project edits remain; projects pinned to this plugin will report it missing."))
                        run([this,e]{uninstall(local.value(e.id).info);fill();status->setText("Plugin uninstalled.");});
                });
                connect(filter,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int){if(!busy)fill();});
                connect(channel,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int){if(!busy)fill();});
                connect(safeButton,&QPushButton::clicked,this,[this]{run([this]{
                    if(QCoreApplication::arguments().contains("--safe-plugins")){status->setText("Restart without --safe-plugins to leave this recovery session.");return;}
                    const bool next=!safeMode();if(confirm(this,"Plugin recovery",next?"Disable all plugin contributions and restore built-in appearance?":"Allow enabled plugins again? Native actions still require approval.")){setSafeMode(next);activeUi=QJsonObject{};activeOutput.reset();fill();status->setText(next?"Safe mode enabled.":"Safe mode disabled.");}
                });});
                connect(diagButton,&QPushButton::clicked,this,[this]{run([this]{
                    QStringList lines;for(auto it=invalidRecords.begin();it!=invalidRecords.end();++it)lines.append(it.key()+": "+it.value());
                    for(auto& p:local){auto why=availability.blocked.find(p.info.id.toStdString());lines.append(p.info.id+" "+p.info.version+"\n"+(why==availability.blocked.end()?QString("Eligible"):QString::fromStdString(why->second))+"\n"+diagnosticText(p.info.id));}
                    QDialog d(this);d.setWindowTitle("Plugin diagnostics");d.resize(700,500);auto* l=new QVBoxLayout(&d);auto* log=new QPlainTextEdit(lines.isEmpty()?"No plugin records or errors.":lines.join("\n\n"),&d);log->setReadOnly(true);l->addWidget(log);auto* ok=new QDialogButtonBox(QDialogButtonBox::Close,&d);l->addWidget(ok);connect(ok,&QDialogButtonBox::rejected,&d,&QDialog::reject);App->ExecDialog(&d);
                });});
                connect(versionsButton,&QPushButton::clicked,this,[this]{const auto e=current();if(!local.contains(e.id))return;run([this,e]{
                    const auto active=local.value(e.id).info;const auto versions=history(active);if(versions.isEmpty()){status->setText("No verified retained versions.");return;}
                    QStringList options;for(const auto& v:versions)options.append(v.version+" · "+v.sha.left(12));
                    QInputDialog picker(this);picker.setWindowTitle("Retained plugin versions");picker.setLabelText("Choose a retained version");picker.setComboBoxItems(options);picker.setComboBoxEditable(false);if(!App->ExecDialog(&picker))return;
                    const int index=options.indexOf(picker.textValue());if(index<0)return;
                    QMessageBox action(QMessageBox::Question,"Version action","Restore or remove this retained version? Other projects may rely on it.",QMessageBox::NoButton,this);
                    auto* restore=action.addButton("Rollback / restore",QMessageBox::AcceptRole);auto* remove=action.addButton("Remove retained version",QMessageBox::DestructiveRole);action.addButton(QMessageBox::Cancel);action.exec();
                    if(action.clickedButton()==restore){rollback(active,versions.at(index));fill();status->setText("Active version restored. Existing project pins unchanged.");}
                    else if(action.clickedButton()==remove&&confirm(this,"Remove retained version","This version cannot be used by other projects after removal. Continue?")){removeRetained(active,versions.at(index));fill();status->setText("Retained version removed.");}
                });});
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
                fill();QTimer::singleShot(0,this,[this]{refresh->click();});
            }
        protected:
            void reject() override {if(!busy)QDialog::reject();}
        };
        // Searchable, index-based command browser. The selected row's stored
        // index, rather than display text, identifies the validated contribution.
        int chooseExtension(QWidget* parent,const QString& title,const QString& subtitle,
                            const QStringList& names,const QStringList& descriptions)
        {
            QDialog dialog(parent);dialog.setWindowTitle(title);dialog.resize(900,620);
            auto* layout=new QVBoxLayout(&dialog);layout->setContentsMargins(24,24,24,20);layout->setSpacing(12);
            auto* heading=new QLabel(title,&dialog);heading->setObjectName("dialogTitle");layout->addWidget(heading);
            auto* lead=new QLabel(subtitle,&dialog);lead->setObjectName("dialogSubtitle");lead->setWordWrap(true);layout->addWidget(lead);
            auto* search=new QLineEdit(&dialog);search->setPlaceholderText("Search actions, plugins or IDs");search->setClearButtonEnabled(true);layout->addWidget(search);
            auto* content=new QSplitter(Qt::Horizontal,&dialog);content->setChildrenCollapsible(false);layout->addWidget(content,1);
            auto* left=new QWidget(content);auto* leftLayout=new QVBoxLayout(left);leftLayout->setContentsMargins(0,0,0,0);
            auto* listTitle=new QLabel("Available actions",left);listTitle->setObjectName("sectionTitle");leftLayout->addWidget(listTitle);
            auto* list=new QListWidget(left);list->setSelectionMode(QAbstractItemView::SingleSelection);list->setWordWrap(true);list->setSpacing(4);list->setIconSize(QSize(24,24));leftLayout->addWidget(list,1);content->addWidget(left);
            auto* card=new QFrame(&dialog);card->setObjectName("surfaceCard");auto* info=new QVBoxLayout(card);
            auto* section=new QLabel("Action details",card);section->setObjectName("sectionTitle");info->addWidget(section);
            auto* details=new QPlainTextEdit(card);details->setReadOnly(true);info->addWidget(details,1);
            auto* docs=new QPushButton("Developer reference",card);info->addWidget(docs);
            content->addWidget(card);content->setStretchFactor(0,3);content->setStretchFactor(1,2);
            auto* buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);layout->addWidget(buttons);
            auto* accept=buttons->button(QDialogButtonBox::Ok);accept->setText("Open selected action");accept->setObjectName("primaryButton");
            auto selected=[&](){auto* row=list->currentItem();return row?row->data(Qt::UserRole).toInt():-1;};
            auto update=[&](){const int i=selected();accept->setEnabled(i>=0);details->setPlainText(i>=0?descriptions.value(i):"No matching actions. Clear the search or enable a compatible plugin for this project.");};
            auto populate=[&](){
                list->clear();auto query=search->text().trimmed();
                for(int i=0;i<names.size();++i)if((names[i]+" "+descriptions.value(i)).contains(query,Qt::CaseInsensitive)){
                    auto* row=new QListWidgetItem(dialog.style()->standardIcon(QStyle::SP_ArrowRight),names[i],list);
                    row->setData(Qt::UserRole,i);row->setToolTip(names[i]);
                    
                }
                if(list->count())list->setCurrentRow(0);update();
            };
            QObject::connect(search,&QLineEdit::textChanged,&dialog,populate);
            QObject::connect(list,&QListWidget::currentItemChanged,&dialog,update);
            QObject::connect(buttons,&QDialogButtonBox::accepted,&dialog,[&]{if(selected()>=0)dialog.accept();});
            QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
            QObject::connect(list,&QListWidget::itemDoubleClicked,&dialog,[&]{if(selected()>=0)dialog.accept();});
            QObject::connect(docs,&QPushButton::clicked,&dialog,[]{QDesktopServices::openUrl(QUrl("https://kbrdevuz.github.io/MotionForgee/api/"));});
            populate();search->setFocus();
            return App->ExecDialog(&dialog)==QDialog::Accepted?selected():-1;
        }

    }
    // Home's marketplace is integrated in the GML workspace. Network search is asynchronous;
    // native package validation remains the existing SDK installation path.
    namespace
    {
        QVector<Entry> homeRemote;
        QVector<Entry> homeRows;
        QMap<QString,Installed> homeInstalled;
        QString homeStatus="Refresh the marketplace to retrieve packages.";
        bool homeLoading=false;
        void homeCatalogRebuild()
        {
            homeInstalled=installed();
            QMap<QString,Entry> merged;
            for(const auto& p:homeInstalled)merged.insert(p.info.id,p.info);
            for(const auto& p:homeRemote)merged.insert(p.id,p);
            homeRows.clear();for(const auto& p:merged)homeRows.append(p);
        }
    }
    void motionforge_marketplace_refresh()
    {
        if(App->headless||homeLoading)return;
        try {homeCatalogRebuild();} catch(const std::exception&){homeStatus="Could not load local packages.";}
        homeLoading=true;homeStatus="Loading community catalog…";
        auto* manager=new QNetworkAccessManager(App->mainWindow);
        QNetworkRequest req{QUrl(CatalogUrl)};
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::ManualRedirectPolicy);
        req.setRawHeader("User-Agent","MotionForge-PluginSDK/6");
        auto* reply=manager->get(req);
        auto data=std::make_shared<QByteArray>();
        auto large=std::make_shared<bool>(false);
        QObject::connect(reply,&QNetworkReply::readyRead,reply,[reply,data,large]{
            const auto chunk=reply->readAll();
            if(chunk.size()>MaxRegistry-data->size()){*large=true;reply->abort();}
            else data->append(chunk);
        });
        QTimer::singleShot(15000,reply,[reply]{if(!reply->isFinished())reply->abort();});
        QObject::connect(reply,&QNetworkReply::finished,manager,[manager,reply,data,large]{
            try{
                const auto tail=reply->readAll();
                require(!*large&&tail.size()<=MaxRegistry-data->size(),"Catalog too large");
                data->append(tail);
                require(reply->error()==QNetworkReply::NoError&&reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt()==200,"Marketplace server unavailable");
                homeRemote=registry(*data);homeCatalogRebuild();
                homeStatus=QString::number(homeRows.size())+" packages · catalog updated";
            }catch(const std::exception&){homeStatus="Marketplace unavailable. Installed plugins remain accessible.";}
            homeLoading=false;reply->deleteLater();manager->deleteLater();
        });
    }
    IntType motionforge_marketplace_count(){return homeRows.size();}
    StringType motionforge_marketplace_field(IntType index,StringType field)
    {
        if(index<0||index>=homeRows.size())return "";
        const auto& p=homeRows.at(int(index));const auto f=field.QStr();
        if(f=="id")return p.id;if(f=="name")return p.name;if(f=="author")return p.author;
        if(f=="version")return p.version;if(f=="description")return p.description;if(f=="kind")return p.kind;
        if(f=="installed")return homeInstalled.contains(p.id)?"yes":"no";
        if(f=="enabled")return homeInstalled.contains(p.id)&&enabled(p.id)?"yes":"no";
        if(f=="update")return homeInstalled.contains(p.id)&&homeInstalled.value(p.id).info.version!=p.version?"yes":"no";
        return "";
    }
    StringType motionforge_marketplace_status(){return homeStatus;}
    void motionforge_marketplace_action(StringType operation,StringType identity)
    {
        if(App->headless||homeLoading)return;
        const auto op=operation.QStr(),id=identity.QStr();
        try{
            if(op=="local"){if(installLocal(App->mainWindow))++projectRevision;}
            else if(op=="enable"&&homeInstalled.contains(id)){enable(id,!enabled(id));++projectRevision;}
            else if(op=="uninstall"&&homeInstalled.contains(id)){
                if(confirm(App->mainWindow,"Uninstall plugin","Remove "+id+" and its retained versions?")){uninstall(homeInstalled.value(id).info);++projectRevision;}
            }else if(op=="install"){
                for(const auto& p:homeRemote)if(p.id==id){if(install(p,App->mainWindow))++projectRevision;break;}
            }
            homeCatalogRebuild();homeStatus="Package list updated.";
        }catch(const std::exception& e){homeStatus=QString::fromUtf8(e.what());}
    }
    void motionforge_marketplace_open()
    {
        if(App->headless)return;
        try {Marketplace dialog(App->mainWindow);App->ExecDialog(&dialog);++projectRevision;}
        catch(const std::exception& e){QMessageBox::warning(App->mainWindow,"MotionForge Marketplace",QString::fromUtf8(e.what()));}
    }
    BoolType motionforge_plugin_install_file(StringType filename)
    {
        if(App->headless)return false;
        try{const bool result=installLocalBytes(App->mainWindow,localFile(filename.QStr()));if(result)++projectRevision;return result;}
        catch(const std::exception& e){QMessageBox::warning(App->mainWindow,"MotionForge Plugin installer",QString::fromUtf8(e.what()));return false;}
    }
    BoolType motionforge_plugin_manage_file(StringType filename)
    {
        if(App->headless)return false;
        try{
            auto request=parseNativeJson(readPackageFile(filename.QStr(),8192));exact(request,{"schema","id","operation","action"});
            auto id=MotionForge::Plugins::string(request,"id",64),op=MotionForge::Plugins::string(request,"operation",24);
            require(request.value("schema").toDouble()==1&&Kernel::id(id.toStdString())&&QStringList{"enable","disable","uninstall","test"}.contains(op),"Invalid plugin management request");
            auto packages=installed();require(packages.contains(id),"Plugin is not installed");
            const auto plugin=packages.value(id);
            if(op=="test"){
                require(!safeMode()&&resolve(candidates(packages,false)).active(id.toStdString())&&plugin.info.native(),"Test requires an enabled, compatible native plugin with resolved dependencies");
                auto action=MotionForge::Plugins::string(request,"action",48);std::optional<RuntimeAction> selected;
                for(auto& a:plugin.data.runtime)if(a.id==action)selected=a;
                require(selected.has_value(),"Unknown plugin test action");
                if(!confirm(App->mainWindow,"Test isolated plugin",id+" "+plugin.info.version+" / "+action+"\nRun with synthetic numeric data? No project edits will be applied."))return false;
                auto bytes=readPackageFile(archivePath(plugin.info),MaxNativePackage);nativePackage(bytes,&plugin.info);
                PluginRuntime::Context input{{"project.frame",42},{"project.tempo",30},{"project.width",1920},{"project.height",1080},{"selection.count",1},{"selected.camera.fov",60},{"selected.audio.volume",1}};
                QElapsedTimer timer;timer.start();diagnostic(id,"Testing");
                try{
                    auto output=runNativeWorker(bytes,*selected,input);require(selected->target=="tool"||!output.reported,"Only tool actions may report");
                    if(selected->target=="render-output")PluginRuntime::colorTransform(output);
                    else if(selected->target=="particle")presetFromOutput(*selected,output);
                    else commandFromOutput(*selected,output);
                    diagnostic(id,"Test passed",action,timer.elapsed());
                    QMessageBox::information(App->mainWindow,"Plugin test passed","Validated native response. No editor changes applied.");return true;
                }catch(const std::exception& e){diagnostic(id,"Test failed",QString::fromUtf8(e.what()),timer.elapsed());throw;}
            }
            require(!request.contains("action"),"Unexpected management action");
            if(!confirm(App->mainWindow,"Plugin management request",op+" "+id+" "+plugin.info.version+"? Uninstall removes retained versions; project edits remain."))return false;
            if(op=="uninstall")uninstall(plugin.info);
            else{enable(id,op=="enable");diagnostic(id,op=="enable"?"Enabled":"Disabled");}
            ++projectRevision;return true;
        }catch(const std::exception& e){QMessageBox::warning(App->mainWindow,"Plugin request",QString::fromUtf8(e.what()));return false;}
    }
    StringType motionforge_particle_preset()
    {
        if(App->headless)return "";
        try
        {
            QVector<Preset> presets;QStringList names,descriptions;
            struct ScriptChoice {RuntimeAction action;QString origin,id,version;bool native=false;};
            QVector<ScriptChoice> scripts;
            const auto context=runtimeContext;
            const auto revision=projectRevision;
            const auto extensions=activePackages(true);
            for(const auto& extension:extensions)
                    for(const auto& p:extension.data.presets){presets.append(p);names.append(extension.info.name+" ["+extension.info.id+"] / "+p.name);descriptions.append("Settings contribution: creates an editable native emitter.");}
            for(const auto& extension:extensions)
                    for(const auto& a:extension.data.runtime)
                        if(a.target=="particle"){scripts.append({a,extension.info.name,extension.info.id,extension.info.version,extension.info.native()});names.append(extension.info.name+" ["+extension.info.id+"] / "+a.name+" (code: "+a.id+")");descriptions.append(a.description+"\nCreates an editable native emitter. The original engine performs rendering.");}
            auto providers=registeredProviders(extensions,"particle.emitter");
            if(!providers.empty()){
                const auto& provider=providers.front();const auto plugin=extensions.value(QString::fromStdString(provider.plugin));
                for(const auto& a:plugin.data.runtime)if(a.id.toStdString()==provider.action){
                    scripts.append({a,plugin.info.name,plugin.info.id,plugin.info.version,true});
                    names.append("Highest-priority registered emitter / "+plugin.info.name+" ("+a.name+")");descriptions.append(a.description+"\nRegistered provider: particle.emitter");break;
                }
            }
            const int index=chooseExtension(App->mainWindow,"Particle extensions",
                "Add an editable native emitter from an enabled project plugin. The original particle editor is unchanged.",names,descriptions);
            if(index<0||revision!=projectRevision)return "";
            Preset presetData;
            if(index<presets.size())presetData=presets[index];
            else {
                const auto& item=scripts[index-presets.size()];
                if(!runAllowed(App->mainWindow,item.action,item.origin,item.native)||revision!=projectRevision)return "";
                presetData=item.native?presetFromOutput(item.action,nativeOutput(item.id,item.version,item.action,context)):runtimePreset(item.action,context);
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
    StringType motionforge_plugin_workspace_label(IntType index)
    {
        if(App->headless||index<0||index>=3)return "";
        const auto& buttons=workspaceToolbar();return index<buttons.size()?buttons.at(index).label:QString();
    }
    StringType motionforge_plugin_workspace_key(IntType index)
    {
        if(App->headless||index<0||index>=3)return "";
        const auto& buttons=workspaceToolbar();return index<buttons.size()?buttons.at(index).key:QString();
    }
    static StringType choosePlugin(StringType requestedContext,BoolType projectScope,const QString& requestedKey)
    {
        if(App->headless)return "";
        try
        {
            const auto contexts=requestedContext.QStr().split('|');
            const auto input=runtimeContext;
            const auto revision=projectRevision;
            struct Choice{QString label;Command command;RuntimeAction script;QString plugin,version;bool scripted=false,native=false;QString key,sha;QJsonObject modal;};
            QVector<Choice> choices;
            auto add=[&](const Package& package,const QString& prefix,const QString& plugin,const QString& version,bool runtime,bool native=false){
                for(const auto& c:package.commands)
                    if(contexts.contains(c.context()))choices.append({prefix+c.name+" ("+c.id+")",c,{},plugin,version,false});
                if(runtime)for(const auto& a:package.runtime)
                    if(contexts.contains(a.context()))choices.append({prefix+a.name+" (code: "+a.id+")",{},a,plugin,version,true,native});
            };
            const auto extensions=activePackages(projectScope);
            for(const auto& extension:extensions)
            {
                if(projectScope)
                    for(const auto& row:extension.data.workspace)
                    {
                        const auto b=row.toObject();const auto id=b.value("action").toString();
                        const auto a=std::find_if(extension.data.runtime.begin(),extension.data.runtime.end(),[&](const RuntimeAction& r){return r.id==id;});
                        if(a!=extension.data.runtime.end()&&contexts.contains(a->context()))
                            choices.append({extension.info.name+" / "+b.value("label").toString()+" · Workspace",{},*a,extension.info.id,extension.info.version,true,true,workspaceKey(extension,b),extension.info.sha,b.value("modal").toObject()});
                    }
                if(requestedKey.isEmpty())
                    add(extension.data,extension.info.name+" ["+extension.info.id+"] / ",extension.info.id,extension.info.version,projectScope,extension.info.native());
            }
            QStringList options,descriptions;
            auto describe=[&](const Choice& item){return (item.scripted?item.script.description:item.command.description)+
                 "\n\nTarget: "+(item.scripted?item.script.target:item.command.target)+"\n"+
                 (item.native?"Native signed worker":item.scripted?"Bounded legacy code":"Declarative settings contribution");};
            for(const auto& item:choices){options.append(item.label);descriptions.append(describe(item));}
            const int resetIndex=contexts.contains("ui")?options.size():-1;
            if(resetIndex>=0){options.append("Reset built-in appearance");descriptions.append("Restore the built-in MotionForge appearance and clear the active theme plugin.");}
            const int previewIndex=options.size();
            options.append("Preview local SDK 2–5 settings / legacy package…");descriptions.append("Open and validate a local settings contribution without installing it.");
            int selected=-1;
            if(!requestedKey.isEmpty()){
                for(int i=0;i<choices.size();++i)if(choices[i].key==requestedKey){selected=i;break;}
                require(selected>=0,"This workspace button is not available for the current selection, project or plugin version. Open Extensions to see compatible tools.");
            }else selected=chooseExtension(App->mainWindow,"MotionForge Extension Studio",
                projectScope?"Project-enabled extensions · Choose an action to inspect":"Appearance · Choose an application extension",options,descriptions);
            if(selected<0)return "";
            if(projectScope&&revision!=projectRevision)return "";
            if(selected==resetIndex)
            {
                saveUi("","","");activeUi=QJsonObject{};
                return QStringLiteral("{\"target\":\"ui-reset\"}");
            }
            if(selected==previewIndex)
            {
                require(!safeMode(),"Safe mode disables local plugin previews");
                auto bytes=chooseLocalPackage(App->mainWindow);if(bytes.isEmpty())return "";
                const auto local=previewPackage(bytes);
                choices.clear();options.clear();descriptions.clear();add(local,"Local preview / ","","",projectScope);
                for(const auto& item:choices){options.append(item.label);descriptions.append(describe(item));}
                require(!choices.isEmpty(),"This package has no commands for this editor context");
                selected=chooseExtension(App->mainWindow,"Local developer preview","Choose a validated local contribution. The package is not installed.",options,descriptions);
                if(selected<0)return "";
            }
            if(selected>=0 && selected<choices.size())
                {
                    const auto& item=choices[selected];
                    Command c=item.command;
                    if(item.scripted)
                    {
                        auto values=input;
                        if(!item.modal.isEmpty()&&(!workspaceModal(App->mainWindow,item.modal,item.plugin,values)||revision!=projectRevision))return "";
                        if(!runAllowed(App->mainWindow,item.script,item.plugin.isEmpty()?"Local preview":item.plugin,item.native)||revision!=projectRevision)return "";
                        c=item.native?commandFromOutput(item.script,nativeOutput(item.plugin,item.version,item.script,values,item.sha)):runtimeCommand(item.script,values);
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

    StringType motionforge_plugin_choose(StringType requestedContext,BoolType projectScope)
    {return choosePlugin(requestedContext,projectScope,{});}
    StringType motionforge_plugin_workspace_run(StringType requestedContext,StringType key)
    {if(key.QStr().isEmpty())return "";return choosePlugin(requestedContext,true,key.QStr());}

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
        QStringList descriptions;
        for(const auto& action:actions)descriptions.append("Built-in host action: "+action);
        const int selected=chooseExtension(App->mainWindow,"MotionForge Plugin Tools","Choose a shortcut exposed by the active appearance extension.",names,descriptions);
        return selected>=0?actions.value(selected):QString();
    }

    void motionforge_plugin_context_clear(){runtimeContext.clear();}
    void motionforge_plugin_context_set(StringType name,RealType value)
    {
        const auto key=name.QStr();
        if(contextField(key)&&std::isfinite(value)&&std::abs(value)<=1e12&&runtimeContext.size()<PluginRuntime::MaxInputs)
            runtimeContext[key.toStdString()]=value;
    }
    void motionforge_plugin_project_reset(){++projectRevision;projectPins.clear();preservedProjectProfile.clear();runtimeContext.clear();activeOutput.reset();}
    BoolType motionforge_plugin_project_load(StringType raw)
    {
        ++projectRevision;projectPins.clear();preservedProjectProfile.clear();runtimeContext.clear();activeOutput.reset();
        const auto bytes=raw.QStr().toUtf8();try{projectPins=projectProfile(bytes);return true;}
        catch(const std::exception&){preservedProjectProfile=bytes;return false;} // Never load executable code or install plugins from a project.
    }
    StringType motionforge_plugin_project_status()
    {
        if(App->headless||projectPins.isEmpty())return "";
        try{
            const auto packages=projectPackages(installed());const auto result=resolve(candidates(packages,true));QStringList missing;
            for(auto it=projectPins.constBegin();it!=projectPins.constEnd();++it){
                const auto id=it.key().toStdString();
                if(!result.active(id)){auto why=result.blocked.find(id);missing.append(it.key()+": "+(why==result.blocked.end()?QString("not installed"):QString::fromStdString(why->second)));}
            }
            return missing.isEmpty()?QString():QString("Project plugins unavailable: ")+missing.join("; ").left(1000);
        }catch(...){return "Project plugin status could not be read; plugin actions remain disabled if invalid";}
    }
    StringType motionforge_plugin_project_profile()
    {return QString::fromUtf8(preservedProjectProfile.isEmpty()?serializeProjectProfile(projectPins):preservedProjectProfile);}
    BoolType motionforge_plugin_project_manage()
    {
        if(App->headless)return false;
        try{
            const auto revision=projectRevision;
            QDialog dialog(App->mainWindow);dialog.setWindowTitle("MotionForge Project Plugins");dialog.resize(760,540);
            auto* layout=new QVBoxLayout(&dialog);layout->setContentsMargins(24,24,24,20);layout->setSpacing(12);
            auto* title=new QLabel("Project plugins",&dialog);title->setObjectName("dialogTitle");layout->addWidget(title);
            auto* intro=new QLabel("Choose plugins for this project only. Exact package version and SHA-256 are saved with the project. Missing, disabled or updated packages will not run. Changes are saved with the project; installed plugins are shared.",&dialog);
            intro->setWordWrap(true);intro->setObjectName("dialogSubtitle");layout->addWidget(intro);
            auto* search=new QLineEdit(&dialog);search->setClearButtonEnabled(true);search->setPlaceholderText("Filter installed plugins…");layout->addWidget(search);
            auto* list=new QListWidget(&dialog);list->setWordWrap(true);list->setSpacing(3);layout->addWidget(list,1);
            QObject::connect(search,&QLineEdit::textChanged,&dialog,[list](const QString& query){
                for(int i=0;i<list->count();++i)list->item(i)->setHidden(!list->item(i)->text().contains(query.trimmed(),Qt::CaseInsensitive));
            });
            const auto current=installed();const auto pinned=projectPackages(current);const auto plugins=current;
            struct Candidate {QString id;ProjectPin pin;};
            QVector<Candidate> candidates;
            auto add=[&](const QString& label,const QString& id,const ProjectPin& pin,bool checked,bool enabledRow){
                auto* item=new QListWidgetItem(dialog.style()->standardIcon(QStyle::SP_FileIcon),label,list);item->setToolTip(label);
                item->setData(Qt::UserRole,candidates.size());item->setFlags(item->flags()|Qt::ItemIsUserCheckable);
                item->setCheckState(checked?Qt::Checked:Qt::Unchecked);
                if(!enabledRow)item->setFlags(item->flags()&~Qt::ItemIsEnabled);
                candidates.append({id,pin});
            };
            for(auto it=projectPins.constBegin();it!=projectPins.constEnd();++it)
            {
                if(!plugins.contains(it.key())||!projectAllows(projectPins,plugins.value(it.key()).info))
                    add(it.key()+" "+it.value().version+(pinned.contains(it.key())&&projectAllows(projectPins,pinned.value(it.key()).info)?" · retained version":" · saved pin unavailable")+" (uncheck to remove)",it.key(),it.value(),true,true);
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
            buttons->button(QDialogButtonBox::Ok)->setText("Save project selection");
            QObject::connect(buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
            QObject::connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
            if(!App->ExecDialog(&dialog)||revision!=projectRevision)return false;
            ProjectProfile next;
            for(int i=0;i<list->count();++i){auto* item=list->item(i);const int index=item->data(Qt::UserRole).toInt();
                if(item->checkState()==Qt::Checked&&index>=0&&index<candidates.size())
                    next.insert(candidates[index].id,candidates[index].pin);}
            // Current-version rows follow unavailable pins; selecting the new row explicitly replaces the old pin.
            require(next.size()<=128,"At most 128 plugins per project");
            if(preservedProjectProfile.isEmpty()&&serializeProjectProfile(next)==serializeProjectProfile(projectPins))return false;
            if(!preservedProjectProfile.isEmpty()&&!confirm(&dialog,"Replace unknown plugin profile","The original profile is preserved in the project. Replace it with this selection?"))return false;
            projectPins=std::move(next);preservedProjectProfile.clear();++projectRevision;activeOutput.reset();return true;
        }catch(const std::exception& e){QMessageBox::warning(App->mainWindow,"Project Plugins",QString::fromUtf8(e.what()));return false;}
    }
    void motionforge_plugin_render_end(){activeOutput.reset();}
    BoolType motionforge_plugin_render_begin(BoolType eligible)
    {
        activeOutput.reset();
        if(!eligible||App->headless)return true;
        try{
            if(safeMode())return true;
            const auto revision=projectRevision;
            const auto input=runtimeContext;
            struct Choice {QString label,origin,version;RuntimeAction action;bool native=false;};
            QVector<Choice> choices;QStringList options{"Built-in image output"};
            const auto plugins=activePackages(true);
            const auto providers=registeredProviders(plugins,"render.output");
            for(auto& provider:providers){
                auto plugin=plugins.value(QString::fromStdString(provider.plugin));
                for(const auto& a:plugin.data.runtime)if(a.id.toStdString()==provider.action){
                    auto label=plugin.info.name+" / "+a.name+" ["+QString::fromStdString(provider.provider)+"] · priority "+QString::number(provider.priority);
                    choices.append({label,plugin.info.id,plugin.info.version,a,true});options.append(label);
                }
            }
            const int automaticIndex=choices.isEmpty()?-1:options.size();
            if(automaticIndex>=0)options.append("Highest-priority registered provider");
            for(const auto& plugin:plugins)if(!plugin.info.native())
                for(const auto& a:plugin.data.runtime)if(a.target=="render-output"){
                    auto label=plugin.info.name+" ["+plugin.info.id+"] / "+a.name+" ("+a.id+")";
                    choices.append({label,plugin.info.id,plugin.info.version,a,false});options.append(label);}
            if(choices.isEmpty())return true;
            QStringList descriptions{"Use MotionForge's native image output unchanged."};
            for(int i=0;i<choices.size();++i)descriptions.append(choices[i].action.description);
            if(automaticIndex>=0)descriptions.insert(automaticIndex,"Select the first resolved native provider in priority order.");
            const int selected=chooseExtension(App->mainWindow,"Render Output Provider","Choose the output stage for still/PNG export. Native 3D rendering stays unchanged.",options,descriptions);
            if(selected<0||revision!=projectRevision)return false;
            if(selected==0)return true;
            const int choice=selected==automaticIndex?0:selected-1-(automaticIndex>=0&&selected>automaticIndex?1:0);
            if(choice>=0&&choice<choices.size()){
                const auto& c=choices[choice];
                if(!confirm(App->mainWindow,"Run render output provider",c.origin+" / "+c.action.name+"\n"+c.action.description+
                   (c.native?"\n\nRun signed DLL once before export, then apply its validated RGB transform to each completed image?":"\n\nRun the bounded program once per completed image?")+
                    "\nIt cannot modify alpha, depth, geometry or destination path."))return false;
                if(revision!=projectRevision)return false;
                if(c.native){
                    auto output=nativeOutput(c.origin,c.version,c.action,input);
                    auto transform=PluginRuntime::colorTransform(output);
                    if(revision!=projectRevision)return false;
                    activeOutput=ActiveOutput{c.action,input,transform};
                }else activeOutput=ActiveOutput{c.action,input,std::nullopt};
                return true;
            }
            return false;
        }catch(const std::exception& e){QMessageBox::warning(App->mainWindow,"Render Output Provider",QString::fromUtf8(e.what())+"\nExport cancelled. Start again and select built-in image output.");return false;}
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
            const auto transform=activeOutput->nativeTransform?*activeOutput->nativeTransform:PluginRuntime::colorTransform(PluginRuntime::run(activeOutput->action.program,input));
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

