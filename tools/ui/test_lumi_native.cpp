#include "../../CppProject/UI/AIAssistant.hpp"
#include <QApplication>
#include <QTemporaryDir>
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
    const QString snapshot=R"({"context":{"epoch":1,"project":"Native fixture","frame":0,"tempo":24,"editable":true},"tracks":[{"id":"one","name":"Steve","kind":"model","effect":"none","properties":{"position.x":0}}]})";
    ChatPanel panel(snapshot,nullptr,false);
    assert(panel.findChild<QTextBrowser*>()!=nullptr);
    assert(panel.takeResult().isEmpty());
    panel.updateSnapshot(R"({"context":{"epoch":2,"project":"Other","frame":4,"tempo":30,"editable":true},"tracks":[]})");
    assert(panel.takeResult().isEmpty());
    panel.invalidate();
    SettingsDialog settings;
    assert(settings.findChild<QListWidget*>()->count()==15);
    return 0;
}
