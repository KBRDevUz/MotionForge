#include "../../CppProject/UI/AIAssistant.hpp"
#include <QApplication>
#include <QTemporaryDir>
#include <QTcpServer>
#include <QTcpSocket>
#include <QEventLoop>
#include <cassert>
using namespace MotionForge::AI;
int main(int argc,char** argv) {
    QApplication app(argc,argv);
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
    // Real asynchronous HTTP transport against a loopback fixture, not a cloud provider.
    QTcpServer server;
    assert(server.listen(QHostAddress::LocalHost,0));
    QObject::connect(&server,&QTcpServer::newConnection,&server,[&]{
        auto* socket=server.nextPendingConnection();
        QObject::connect(socket,&QTcpSocket::readyRead,socket,[socket]{
            if(!socket->peek(socket->bytesAvailable()).contains("\r\n\r\n"))return;
            const auto request=socket->readAll();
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
    preferences().setValue("endpoints/"+first,base);
    preferences().setValue("endpoints/"+second,base);
    const QString snapshot=R"({"context":{"epoch":1,"project":"Native fixture","frame":0,"tempo":24,"editable":true},"tracks":[{"id":"one","name":"Steve","kind":"model","effect":"none","properties":{"position.x":0}}]})";
    ChatPanel panel(snapshot,nullptr,false);
    assert(panel.findChild<QTextBrowser*>()!=nullptr);
    auto* selector=panel.findChild<QComboBox*>("lumiUnifiedModel");
    assert(selector&&selector->count()>=2);
    assert(selector->findData(first)>=0&&selector->findData(second)>=0);
    selector->setCurrentIndex(selector->findData(first));
    assert(selectedModelId(selector)=="same-model");
    selector->setEditText("invented-model");assert(selectedModelId(selector).isEmpty());
    assert(panel.takeResult().isEmpty());
    panel.updateSnapshot(R"({"context":{"epoch":2,"project":"Other","frame":4,"tempo":30,"editable":true},"tracks":[]})");
    assert(panel.takeResult().isEmpty());
    panel.invalidate();
    eraseCustomProvider(first);eraseCustomProvider(second);
    assert(cachedModels(first).isEmpty()&&providers().size()==15);
    SettingsDialog settings;
    assert(settings.findChild<QListWidget*>()->count()==15);
    return 0;
}
