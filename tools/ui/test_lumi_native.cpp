#include "../../CppProject/UI/AIAssistant.hpp"
#include "../../CppProject/UI/NativeDialogTheme.hpp"
#include <QApplication>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QTemporaryDir>
#include <QTcpServer>
#include <QTcpSocket>
#include <QEventLoop>
#include <QMainWindow>
#include <QDockWidget>
#include <QElapsedTimer>
#include <cassert>
using namespace MotionForge::AI;
int main(int argc,char** argv) {
    QApplication app(argc,argv);
    assert(hasSceneToken("@Steve arm", "@Steve arm"));
    assert(!hasSceneToken("@Stevens", "@Steve"));
    assert(!hasSceneToken("mail@Steve", "@Steve"));
    const auto longest=presentSceneTokens("@Steve arm",{"@Steve","@Steve arm"});
    assert(longest.size()==1&&longest.contains("@Steve arm"));

    QTemporaryDir storage;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,storage.path());
    assert(providers().size()==15);
    assert(apiUrl("http://127.0.0.1:11434/v1/","/models").toString()=="http://127.0.0.1:11434/v1/models");
    assert(apiUrl("http://example.com/v1","/models").isEmpty());
    assert(apiUrl("https://user:password@example.com/v1","/models").isEmpty());
    assert(apiUrl("https://example.com/v1?token=x","/models").isEmpty());
    assert(apiUrl("https://example.com/v1","/chat/completions").toString()=="https://example.com/v1/chat/completions");
    auto list=parseModelList("ollama",R"({"data":[{"id":"local-chat"},{"id":"embed-embedding"},{"id":"local-chat"},{"id":"test-chat"}]})");
    assert(list.size()==2 && list.contains("local-chat") && list.contains("test-chat"));
    list=parseModelList("gemini",R"({"models":[{"name":"models/chat","supportedGenerationMethods":["generateContent"]},{"name":"models/embed","supportedGenerationMethods":["embedContent"]}]})");
    assert(list==QStringList({"chat"}));
    assert(freeModel("kilo","kilo-auto/free")&&freeModel("kilo","x:free")&&!freeModel("kilo","x")&&freeModel("aihorde","any-worker-model")&&freeModel("openrouter","vendor/model:free")&&!freeModel("openrouter","vendor/model"));
    saveCatalog("openrouter",{"a:free","b"},QJsonObject{{"a:free",QJsonArray{"reasoning"}},{"b",QJsonArray{"temperature"}}});
    assert(supportsThinking("openrouter","a:free")&&!supportsThinking("openrouter","b"));
    // Real asynchronous HTTP transport against a loopback fixture, not a cloud provider.
    QTcpServer server;
    QJsonObject lastPost;
    int posts=0;
    assert(server.listen(QHostAddress::LocalHost,0));
    QObject::connect(&server,&QTcpServer::newConnection,&server,[&]{
        auto* socket=server.nextPendingConnection();
        QObject::connect(socket,&QTcpSocket::readyRead,socket,[socket,&lastPost,&posts,request=QByteArray()]() mutable {
            request+=socket->readAll();
            const int split=request.indexOf("\r\n\r\n");if(split<0)return;
            const auto headers=request.left(split).split('\n');int length=0;
            for(auto header:headers)if(header.toLower().startsWith("content-length:"))length=header.mid(15).trimmed().toInt();
            if(request.size()<split+4+length)return;
            if(request.startsWith("POST /v1/chat/completions")) {
                ++posts;lastPost=QJsonDocument::fromJson(request.mid(split+4,length)).object();
                const QString content=QString("## Fixture answer\n\n**Native response**\n\n```lumi-ui\n")+R"({"protocol":"lumi.ui","version":"1.0","blocks":[{"type":"checklist","items":[{"label":"Inspect scene"}]}],"edits":[{"target":"one","frame":2,"property":"position.x","value":3}]})"+"\n```";
                const auto messages=lastPost.value("messages").toArray();
                const bool raw=messages.last().toObject().value("content").toString().contains("Raw UI fixture");
                const QString rawContent=QString("Scene sharing is off.\n")+
                    R"({"protocol":"lumi.ui","version":"1.0","blocks":[{"type":"notice","title":"Private scene","text":"No edits can be performed."}],"edits":[{"target":"one","frame":2,"property":"position.x","value":3}]})";
                const bool unknownPreset=messages.last().toObject().value("content").toString().contains("Unknown preset fixture");
                const QString presetContent=QString("Proposed rig\n```lumi-ui\n")+
                    R"({"protocol":"lumi.ui","version":"1.0","blocks":[],"characterPreset":"unknown-rig"})"+"\n```";
                const QJsonObject delta{{"content",unknownPreset?presetContent:raw?rawContent:content}};
                const QJsonArray choices{QJsonObject{{"delta",delta}}};
                const QByteArray data=QJsonDocument(QJsonObject{{"choices",choices}}).toJson(QJsonDocument::Compact);
                // Real SSE may split JSON over multiple data lines and use CRLF.
                const QByteArray body=": heartbeat\r\ndata: {\r\ndata: "+data.mid(1)+"\r\n\r\ndata: [DONE]\r\n\r\n";
                socket->write("HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\nContent-Length: "+QByteArray::number(body.size())+"\r\nConnection: close\r\n\r\n"+body);
                socket->disconnectFromHost();return;
            }
            if(request.startsWith("GET /v1/models?") && request.contains("pageSize=1000")) {
                const QByteArray body=request.contains("pageToken=next")
                    ? QByteArray(R"({"models":[{"name":"models/second","supportedGenerationMethods":["generateContent"]}]})")
                    : QByteArray(R"({"models":[{"name":"models/first","supportedGenerationMethods":["generateContent"]}],"nextPageToken":"next"})");
                socket->write("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: "+QByteArray::number(body.size())+"\r\nConnection: close\r\n\r\n"+body);
                socket->disconnectFromHost();return;
            }
            const bool good=request.contains("Authorization: Bearer fixture-key")||request.contains("authorization: Bearer fixture-key");
            const QByteArray body=good?QByteArray(R"({"data":[{"id":"fixture-chat"}]})"):QByteArray(R"({"error":"unauthorized"})");
            const QByteArray code=good?"200 OK":"401 Unauthorized";
            socket->write("HTTP/1.1 "+code+"\r\nContent-Type: application/json\r\nContent-Length: "+QByteArray::number(body.size())+"\r\nConnection: close\r\n\r\n"+body);
            socket->disconnectFromHost();
        });
    });
    QNetworkAccessManager network;
    network.setProxy(QNetworkProxy(QNetworkProxy::NoProxy));
    const QString base=QString("http://127.0.0.1:%1/v1").arg(server.serverPort());
    {
        QEventLoop loop;QStringList models;QString error;
        QTimer::singleShot(4000,&loop,&QEventLoop::quit);
        discoverModels(network,&loop,"gemini",base,"key",[&](QStringList ids,QString failure){models=ids;error=failure;loop.quit();});
        loop.exec();assert(error.isEmpty()&&models==QStringList({"first","second"}));
    }

    for(const auto& key:{QString("fixture-key"),QString("wrong")}) {
        QEventLoop loop;QStringList discovered;QString failure;bool finished=false;
        discoverModels(network,&loop,"ollama",base,key,[&](QStringList models,QString error){discovered=models;failure=error;finished=true;loop.quit();});
        QTimer::singleShot(3000,&loop,&QEventLoop::quit);loop.exec();assert(finished);
        if(key=="fixture-key")assert(discovered==QStringList({"fixture-chat"})&&failure.isEmpty());
        else assert(discovered.isEmpty()&&failure.contains("401"));
    }
    const QString first=addCustomProvider("Loopback one"),second=addCustomProvider("Loopback two");
    assert(!first.isEmpty()&&!second.isEmpty()&&first!=second&&providers().size()==17);
    preferences().setValue("catalog/"+first,QStringList({"same-model"}));
    preferences().setValue("catalog/"+second,QStringList({"same-model"}));
    preferences().setValue("configured/"+first,true);preferences().setValue("configured/"+second,true);
    preferences().setValue("endpoints/"+first,base);
    preferences().setValue("endpoints/"+second,base);
    const auto valid=decodeLumiResponse(QString("Hello\n```lumi-ui\n")+R"({"protocol":"lumi.ui","version":"1.0","blocks":[{"type":"checklist","items":[{"label":"Review"}]}],"edits":[]})"+"\n```");
    assert(valid.warning.isEmpty()&&valid.markdown=="Hello"&&valid.blocks.size()==1);
    const QString presetWire=QString("Ready to add\n```lumi-ui\n")+R"({"protocol":"lumi.ui","version":"1.0","blocks":[],"characterPreset":"lapis-masculine"})"+"\n```";
    assert(decodeLumiResponse(presetWire).characterPreset=="lapis-masculine");
    assert(decodeLumiResponse(QString(presetWire).replace("lumi-ui","json")).characterPreset.isEmpty());
    assert(!decodeLumiResponse(QString(presetWire).replace("lapis-masculine","../../local.zip")).warning.isEmpty());
    QString mixed=presetWire;
    mixed.replace("\"characterPreset\"","\"edits\":[{}],\"characterPreset\"");
    assert(!decodeLumiResponse(mixed).warning.isEmpty());
    const QString attachment=QString("Ready\n```lumi-ui\n")+R"({"protocol":"lumi.ui","version":"1.0","blocks":[],"characterPreset":"cat-ears","attachTo":"head-1"})"+"\n```";
    assert(decodeLumiResponse(attachment).characterAttachTo=="head-1");
    assert(!decodeLumiResponse(QString(attachment).replace("head-1","../test.zip")).warning.isEmpty());
    const QString motion=QString("Ready\n```lumi-ui\n")+R"({"protocol":"lumi.ui","version":"1.0","blocks":[],"characterMotion":{"target":"rig-1","clip":"ear-twitch","frames":12,"strength":0.8}})"+"\n```";
    assert(decodeLumiResponse(motion).characterMotion.value("target")=="rig-1");
    assert(decodeLumiResponse(QString(motion).replace("lumi-ui","json")).characterMotion.isEmpty());
    assert(!decodeLumiResponse(QString(motion).replace("12","3")).warning.isEmpty());
    assert(!decodeLumiResponse(QString(motion).replace("ear-twitch","unknown-motion")).warning.isEmpty());
    assert(!decodeLumiResponse(QString(motion).replace("\"characterMotion\"","\"characterPreset\":\"cat-ears\",\"characterMotion\"")).warning.isEmpty());
    const QString prop=QString("Ready\n```lumi-ui\n")+R"({"protocol":"lumi.ui","version":"1.0","blocks":[],"characterPreset":"school-desk"})"+"\n```";
    assert(decodeLumiResponse(prop).characterPreset=="school-desk");
    assert(!decodeLumiResponse(QString(attachment).replace("cat-ears","school-desk")).warning.isEmpty());
    assert(!decodeLumiResponse(QString(prop).replace("school-desk","fc5-walking-confident")).warning.isEmpty());
    assert(decodeLumiResponse(QString(attachment).replace("cat-ears","fc5-walking-confident")).characterPreset=="fc5-walking-confident");
    assert(decodeLumiResponse(QString(attachment).replace("cat-ears","new-year-hat")).characterAttachTo=="head-1");
    const auto wrong=decodeLumiResponse(QString("```lumi-ui\n")+R"({"protocol":"lumi.ui","version":"2.0","blocks":[]})"+"\n```");
    assert(!wrong.warning.isEmpty()&&wrong.edits.isEmpty());
    assert(!decodeLumiResponse("```lumi-ui\n{broken\n```").warning.isEmpty());
    assert(!decodeLumiResponse(QString("```lumi-ui\n")+QString(70000,'x')+"\n```").warning.isEmpty());
    const auto badTable=decodeLumiResponse(QString("Answer\n```lumi-ui\n")+R"({"protocol":"lumi.ui","version":"1.0","blocks":[{"type":"table","columns":["A"],"rows":[["A","B"]]}],"edits":[{"target":"one","frame":2,"property":"position.x","value":3}]})"+"\n```");
    assert(!badTable.warning.isEmpty()&&badTable.edits.isEmpty());
    // The screenshot case: prose followed by a plain JSON Lumi envelope.
    const QString rawEnvelope=R"({"protocol":"lumi.ui","version":"1.0","blocks":[{"type":"markdown","text":"# No edits\nScene sharing is off."}],"edits":[{"target":"one","frame":2,"property":"position.x","value":3}]})";
    for(const auto& response:{QString("Scene is private.\n")+rawEnvelope,
                             QString("Scene is private.\r\n```json\r\n")+rawEnvelope+"\r\n```"}){
        const auto parsed=decodeLumiResponse(response);
        assert(parsed.warning.isEmpty()&&parsed.markdown=="Scene is private."&&parsed.blocks.size()==1&&parsed.edits.isEmpty());
        assert(!visibleLumiStream(response).contains("lumi.ui"));
    }
    const QString ordinaryJson=QString("```json\n")+R"({"example":42})"+"\n```";
    assert(decodeLumiResponse(ordinaryJson).markdown==ordinaryJson&&visibleLumiStream(ordinaryJson)==ordinaryJson);
    const QString example=QString("````text\n```lumi-ui\n")+rawEnvelope+"\n```\n````";
    assert(decodeLumiResponse(example).markdown==example);
    const auto malformed=decodeLumiResponse(QString("Text\n")+rawEnvelope.left(rawEnvelope.size()-3));
    assert(malformed.markdown=="Text"&&!malformed.warning.isEmpty()&&malformed.edits.isEmpty());
    SafeTranscript markdown;markdown.markdown("# Heading\n\n| A | B |\n| --- | --- |\n| 1 | 2 |\n\n**bold**");
    assert(markdown.toPlainText().contains("Heading")&&markdown.toPlainText().contains("bold"));
    ConversationView conversation(nullptr);conversation.resize(360,600);conversation.show();
    conversation.start("You","<script>literal</script>",false);conversation.start("Lumi Agentic","",true);
    conversation.append("**Reply**");conversation.finish("**Reply**");conversation.card("Review","No changes made.");
    assert(conversation.findChildren<QTextBrowser*>().size()>=3);
    conversation.restore({"### Lumi Agentic\nScene is private.\n"+rawEnvelope});
    assert(conversation.findMessage("Scene sharing is off."));
    assert(!conversation.findMessage("\"protocol\""));
    assert(conversation.findChildren<QFrame*>("lumiResponseCard").size()==1);
    assert(conversation.findChildren<QPushButton*>("lumiProposalApply").isEmpty());
    conversation.clear();
    for(int i=0;i<80;++i){conversation.start("Lumi Agentic",QString("Message %1").arg(i),true);conversation.finish("**Reply**");}
    app.processEvents();assert(conversation.findChildren<QTextBrowser*>().size()<=49);conversation.clear();
    const QString snapshot=R"({"context":{"epoch":1,"project":"Native fixture","frame":0,"tempo":24,"editable":true},"tracks":[{"id":"one","name":"Steve","kind":"model","modelRoot":"one","effect":"none","properties":{"position.x":0}},{"id":"arm","name":"Steve arm","kind":"model-part","modelRoot":"one","selected":false,"properties":{"position.x":1}},{"id":"unrelated","name":"Other scene track","kind":"model","modelRoot":"unrelated","selected":false,"properties":{"position.x":2}}]})";
    const auto modelScene=QJsonDocument::fromJson(R"([{"id":"root","modelRoot":"root","selected":true},{"id":"child","modelRoot":"root","parentId":"root","selected":false},{"id":"other","modelRoot":"other","selected":false}])").array();
    const auto group=expandSceneMentions(modelScene,QStringList{"root"});
    assert(group.size()==2&&group[1].toObject().value("selected").toBool()==false);
    assert(expandSceneMentions(modelScene,QStringList{"child"}).size()==1);
    assert(sceneMentionsPresent(group,QStringList{"root"})&&!sceneMentionsPresent(group,QStringList{"other"}));
    ChatPanel panel(snapshot,nullptr,false);
    assert(panel.findChild<QTextBrowser*>()!=nullptr);
    auto* selector=panel.findChild<QComboBox*>("lumiUnifiedModel");
    assert(selector&&selector->count()>=2&&!selector->isEditable());
    assert(selector->findData(first)>=0&&selector->findData(second)>=0);
    const MotionForge::Ui::DialogTheme theme;
    panel.setStyleSheet(MotionForge::Ui::DialogStyleSheet(theme));
    QPalette palette=panel.palette();palette.setColor(QPalette::Base,theme.input);palette.setColor(QPalette::Text,theme.text);palette.setColor(QPalette::WindowText,theme.text);palette.setColor(QPalette::ButtonText,theme.text);panel.setPalette(palette);
    panel.resize(360,620);panel.show();app.processEvents();assert(panel.findChild<QScrollArea*>("lumiConversation"));
    selector->setCurrentIndex(selector->findData(first));
    assert(selectedModelId(selector)=="same-model");
    auto* composer=panel.findChild<QPlainTextEdit*>("lumiComposer");assert(composer);
    QPushButton *send=nullptr;QPointer<QPushButton> apply,reject;
    for(auto* button:panel.findChildren<QPushButton*>()){
        if(button->objectName()=="lumiSend")send=button;
        
    }
    assert(send&&!panel.findChild<QPushButton*>("lumiProposalApply"));
    assert(selector->parentWidget()==composer->parentWidget()&&send->parentWidget()==composer->parentWidget());
    const auto submit=[&](const QString& input){
        composer->setPlainText(input);send->click();assert(!send->isEnabled());
        QElapsedTimer wait;wait.start();while(!send->isEnabled()&&wait.elapsed()<4000)app.processEvents(QEventLoop::AllEvents,20);
        assert(send->isEnabled());app.processEvents();
    };
    auto* picker=panel.findChild<QToolButton*>("lumiModelPicker");assert(picker&&picker->isVisible()&&!selector->isVisible());picker->click();app.processEvents();
    auto* search=panel.findChild<QLineEdit*>("lumiCatalogSearch");auto* results=panel.findChild<QListView*>("lumiCatalogResults");
    assert(search&&results);search->setText("Loopback two");app.processEvents();assert(results->model()->rowCount()==1);
    static_cast<CatalogComboBox*>(selector)->hidePopup();app.processEvents();
    composer->clear();composer->setFocus();
    QKeyEvent mentionKey(QEvent::KeyPress,Qt::Key_At,Qt::NoModifier,"@");
    QApplication::sendEvent(composer,&mentionKey);app.processEvents();
    auto* mentionList=panel.findChild<QListWidget*>("lumiSceneMentions");assert(mentionList&&mentionList->count()==3);
    mentionList->setCurrentRow(0);
    auto* mentionDialog=qobject_cast<QDialog*>(mentionList->window());assert(mentionDialog);
    auto* mentionSearch=mentionDialog->findChild<QLineEdit*>("lumiMentionSearch");assert(mentionSearch);
    QKeyEvent chooseKey(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);
    QApplication::sendEvent(mentionSearch,&chooseKey);app.processEvents();
    assert(composer->toPlainText().startsWith("@Steve"));
    assert(!panel.findChild<QPushButton*>("lumiSceneAttachment"));
    composer->insertPlainText("Propose an edit");
    composer->setFocus();
    QKeyEvent sendKey(QEvent::KeyPress,Qt::Key_Enter,Qt::KeypadModifier);
    QApplication::sendEvent(composer,&sendKey);assert(!send->isEnabled());
    QElapsedTimer mentionWait;mentionWait.start();while(!send->isEnabled()&&mentionWait.elapsed()<4000)app.processEvents(QEventLoop::AllEvents,20);
    assert(send->isEnabled());app.processEvents();
    const auto sentInstruction=lastPost.value("messages").toArray()[0].toObject().value("content").toString();
    assert(sentInstruction.contains("Steve arm")&&!sentInstruction.contains("Other scene track"));

    apply=panel.findChild<QPushButton*>("lumiProposalApply");reject=panel.findChild<QPushButton*>("lumiProposalReject");
    if(!(posts==1&&apply&&reject&&apply->isVisible()&&reject->isVisible()))qWarning()<<posts<<apply.data()<<reject.data()<<panel.findChild<QLabel*>("lumiRequestStatus")->text();
    assert(posts==1&&apply&&reject&&apply->isVisible()&&reject->isVisible());
    assert(apply->parentWidget()==reject->parentWidget()&&apply->parentWidget()->objectName()=="lumiProposalReview");
    assert(lastPost.value("model").toString()=="same-model");
    assert(panel.takeResult().isEmpty());
    const auto screenshot=qEnvironmentVariable("MF_LUMI_SCREENSHOT");
    if(!screenshot.isEmpty()){
        panel.resize(440,780);for(int i=0;i<5;++i)app.processEvents();assert(panel.grab().save(screenshot));
        panel.resize(280,700);for(int i=0;i<5;++i)app.processEvents();
        assert(panel.width()<340);
        bool compactReview=false;for(auto* list:panel.findChildren<QListWidget*>())if(list->isVisible()&&list->count()==1&&list->item(0)->text().contains("position.x = 3"))compactReview=true;
        auto* conversation=panel.findChild<QScrollArea*>("lumiConversation");
        assert(conversation&&conversation->widget()->width()<=conversation->viewport()->width());
        const auto applyPos=apply->mapTo(conversation->viewport(),QPoint(0,0));
        assert(applyPos.x()>=0&&applyPos.x()+apply->width()<=conversation->viewport()->width());
        assert(compactReview&&panel.grab().save(screenshot+".narrow.png"));
        panel.resize(640,800);for(int i=0;i<5;++i)app.processEvents();assert(panel.grab().save(screenshot+".wide.png"));
        panel.resize(360,620);app.processEvents();
    }
    reject->click();assert(!apply->isVisible()&&panel.takeResult().isEmpty());
    preferences().setValue("privacy/shareScene",false);
    submit("General chat only");assert(posts==2&&!apply->isVisible());
    const auto messages=lastPost.value("messages").toArray();assert(messages.size()==2);
    const auto instruction=messages[0].toObject().value("content").toString();
    assert(!instruction.contains("Native fixture")&&!instruction.contains("Steve")&&instruction.contains("Eligible tracks: []"));
    submit("General follow-up");
    assert(posts==3&&lastPost.value("messages").toArray().size()==4);
    assert(lastPost.value("messages").toArray()[1].toObject().value("content").toString()=="General chat only");
    selector->setCurrentIndex(selector->findData(second));
    submit("Different provider");
    assert(posts==4&&lastPost.value("messages").toArray().size()==2);
    selector->setCurrentIndex(selector->findData(first));
    preferences().setValue("privacy/shareScene",true);
    submit("Apply exactly once");auto buttons=panel.findChildren<QPushButton*>("lumiProposalApply");
    assert(buttons.size()==2&&buttons.back()->isVisible());buttons.back()->click();
    assert(!panel.takeResult().isEmpty()&&panel.takeResult().isEmpty());buttons.back()->click();assert(panel.takeResult().isEmpty());
    submit("Stale proposal");buttons=panel.findChildren<QPushButton*>("lumiProposalApply");assert(buttons.back()->isVisible());
    panel.updateSnapshot(R"({"context":{"epoch":1,"project":"Native fixture","frame":1,"tempo":24,"editable":true},"tracks":[{"id":"one","name":"Steve","kind":"model","effect":"none","properties":{"position.x":0}}]})");
    assert(!buttons.back()->isVisible()&&panel.takeResult().isEmpty());
    submit("Raw UI fixture");
    const auto answers=panel.findChildren<QFrame*>("lumiAssistantMessage");
    assert(!answers.isEmpty());
    auto* last=answers.back();
    const auto uiCards=last->findChildren<QFrame*>("lumiResponseCard");
    assert(uiCards.size()==1&&last->findChildren<QPushButton*>("lumiProposalApply").isEmpty());
    bool noticeRendered=false;
    for(auto* label:uiCards.front()->findChildren<QLabel*>())noticeRendered|=label->text()=="No edits can be performed.";
    assert(noticeRendered&&panel.takeResult().isEmpty());
    assert(last->findChild<QTextBrowser*>("lumiMessageBody")->toPlainText()=="Scene sharing is off.");
    submit("Unknown preset fixture");
    assert(panel.findChildren<QPushButton*>("lumiPresetApply").isEmpty()&&panel.takeResult().isEmpty());
    assert(panel.findChild<QLabel*>("lumiRequestStatus")->text().contains("Invalid character preset action"));
    selector->setCurrentIndex(-1);assert(selectedModelId(selector).isEmpty());
    assert(panel.takeResult().isEmpty());
    panel.updateSnapshot(R"({"context":{"epoch":2,"project":"Other","frame":4,"tempo":30,"editable":true},"tracks":[]})");
    assert(panel.takeResult().isEmpty());
    panel.invalidate();
    ChatPanel scoped(R"({"context":{"editable":true},"tracks":[{"id":"a","name":"A","kind":"model","effect":"glow"},{"id":"b","name":"B","kind":"model","effect":"blur"}]})",nullptr,false);
    auto* scopeTarget=scoped.findChild<QComboBox*>("lumiSceneTarget");
    auto* scopeEffect=scoped.findChild<QComboBox*>("lumiSceneEffect");
    assert(scopeTarget&&scopeEffect&&scopeEffect->count()==3);
    scopeTarget->setCurrentIndex(scopeTarget->findData("a"));
    assert(scopeEffect->count()==2&&scopeEffect->findData("glow")>=0&&scopeEffect->findData("blur")==-1);
    QMainWindow window;window.resize(800,640);
    auto* dock=new QDockWidget("Lumi Agentic",&window);dock->setAllowedAreas(Qt::LeftDockWidgetArea|Qt::RightDockWidgetArea);
    dock->setFeatures(QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetFloatable);
    dock->setWidget(new ChatPanel(snapshot,dock,false));
    window.addDockWidget(Qt::LeftDockWidgetArea,dock);window.show();app.processEvents();
    assert(window.dockWidgetArea(dock)==Qt::LeftDockWidgetArea);
    dock->setFloating(true);app.processEvents();assert(dock->isFloating());
    dock->setFloating(false);window.addDockWidget(Qt::RightDockWidgetArea,dock);
    app.processEvents();assert(window.dockWidgetArea(dock)==Qt::RightDockWidgetArea);
    window.close();
    eraseCustomProvider(first);eraseCustomProvider(second);
    assert(cachedModels(first).isEmpty()&&providers().size()==15);
    SettingsDialog settings;
    assert(settings.findChild<QListWidget*>("lumiProviderList")->count()==15);
    settings.setStyleSheet(MotionForge::Ui::DialogStyleSheet(theme));settings.setPalette(palette);settings.show();
    const auto clickItem=[&](QListWidget* list,QListWidgetItem* item){
        list->scrollToItem(item);app.processEvents();const auto pos=list->visualItemRect(item).center();
        QMouseEvent press(QEvent::MouseButtonPress,pos,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
        QMouseEvent release(QEvent::MouseButtonRelease,pos,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
        QApplication::sendEvent(list->viewport(),&press);QApplication::sendEvent(list->viewport(),&release);app.processEvents();
    };
    for(const int width:{280,440,640,920}){
        settings.resize(width,700);for(int i=0;i<5;++i)app.processEvents();
        assert(settings.width()==width);
        const auto screenshot=qEnvironmentVariable("MF_LUMI_SCREENSHOT");
        auto* settingsSearch=settings.findChild<QLineEdit*>("settingsSearch");assert(settingsSearch);
        auto* categoryList=settings.findChild<QListWidget*>("settingsCategoryList");assert(categoryList);
        settingsSearch->setText("privacy");app.processEvents();
        assert(categoryList->currentItem()->text()=="Privacy");clickItem(categoryList,categoryList->currentItem());
        if(!screenshot.isEmpty())assert(settings.grab().save(screenshot+".privacy-"+QString::number(width)+".png"));
        settingsSearch->clear();app.processEvents();clickItem(categoryList,categoryList->item(0));
        auto* providerList=settings.findChild<QListWidget*>("lumiProviderList");assert(providerList&&providerList->isVisible());
        clickItem(providerList,providerList->currentItem());
        auto* providerForm=settings.findChild<QFormLayout*>("providerSettingsForm");assert(providerForm);
        assert(providerForm->rowWrapPolicy()==(width<650?QFormLayout::WrapAllRows:QFormLayout::WrapLongRows));
        auto* endpointControl=settings.findChild<QLineEdit*>("providerEndpoint");assert(endpointControl&&endpointControl->isVisible()&&endpointControl->width()>160);
        if(!screenshot.isEmpty())assert(settings.grab().save(screenshot+".settings-"+QString::number(width)+".png"));
    }
    settings.close();
    {
        SettingsDialog privacy(2);
        assert(privacy.findChild<QListWidget*>("settingsCategoryList")->currentRow()==2);
        auto* share=privacy.findChild<QCheckBox*>("lumiShareScene");assert(share);share->setChecked(false);
        auto* proposed=privacy.findChild<QCheckBox*>("lumiProposeEdits");assert(proposed);proposed->setChecked(false);
        SettingsDialog requests(1);
        assert(requests.findChild<QListWidget*>("settingsCategoryList")->currentRow()==1);
        auto* timeout=requests.findChild<QSpinBox*>("lumiRequestTimeout");assert(timeout);timeout->setValue(73);
        requests.findChild<QSpinBox*>("lumiRequestHistory")->setValue(5);
        requests.findChild<QSpinBox*>("lumiTrackLimit")->setValue(31);
    }
    {
        SettingsDialog reopened(2);
        assert(!reopened.findChild<QCheckBox*>("lumiShareScene")->isChecked());
        assert(!reopened.findChild<QCheckBox*>("lumiProposeEdits")->isChecked());
        assert(reopened.findChild<QSpinBox*>("lumiRequestTimeout")->value()==73);
        assert(reopened.findChild<QSpinBox*>("lumiRequestHistory")->value()==5);
        assert(reopened.findChild<QSpinBox*>("lumiTrackLimit")->value()==31);
        reopened.findChild<QPushButton*>("lumiResetPrivacy")->click();
        reopened.findChild<QPushButton*>("lumiResetRequest")->click();
    }
    {
        SettingsDialog reset(0);
        assert(reset.findChild<QCheckBox*>("lumiShareScene")->isChecked());
        assert(reset.findChild<QCheckBox*>("lumiProposeEdits")->isChecked());
        assert(reset.findChild<QSpinBox*>("lumiRequestTimeout")->value()==110);
        assert(reset.findChild<QSpinBox*>("lumiRequestHistory")->value()==12);
        assert(reset.findChild<QSpinBox*>("lumiTrackLimit")->value()==128);
    }
    return 0;
}
