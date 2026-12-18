// Live network smoke: no fixture server, no user project, no private token.
#include "../../CppProject/UI/AIAssistant.hpp"
#include "../../CppProject/UI/NativeDialogTheme.hpp"
#include <QApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QTemporaryDir>
#include <QThread>
#include <iostream>
using namespace MotionForge::AI;
int main(int argc,char** argv) {
    QApplication app(argc,argv);
    QTemporaryDir storage;
    if(!storage.isValid())return 1;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,storage.path());
    auto prefs=preferences();
    prefs.setValue("privacy/shareScene",false);
    prefs.setValue("permissions/proposeEdits",false);
    prefs.setValue("request/timeout",300);
    QNetworkAccessManager network;
    network.setProxy(QNetworkProxy(QNetworkProxy::NoProxy));
    QEventLoop discovery;QStringList models;QString error;bool finished=false;
    const QString provider="aihorde";
    discoverModels(network,&discovery,provider,endpointFor(provider),QString(),[&](QStringList ids,QString failure){
        models=ids;error=failure;finished=true;discovery.quit();
    });
    QTimer::singleShot(35000,&discovery,&QEventLoop::quit);
    discovery.exec();
    if(!finished||!error.isEmpty()||models.isEmpty()){
        qCritical()<<"LIVE provider catalog unavailable:"<<error<<"finished"<<finished<<"models"<<models.size();
        return 2;
    }
    saveCatalog(provider,models,QJsonObject{});
    prefs.setValue("provider",provider);
    prefs.setValue("models/"+provider,models.first());
    prefs.sync();
    ChatPanel panel(R"({"context":{"editable":true},"tracks":[]})",nullptr,false);
    const MotionForge::Ui::DialogTheme theme;
    panel.setStyleSheet(MotionForge::Ui::DialogStyleSheet(theme));
    QPalette palette=panel.palette();palette.setColor(QPalette::Base,theme.input);palette.setColor(QPalette::Text,theme.text);palette.setColor(QPalette::WindowText,theme.text);palette.setColor(QPalette::ButtonText,theme.text);panel.setPalette(palette);
    panel.resize(640,800);panel.show();
    app.processEvents();
    auto* selector=panel.findChild<QComboBox*>("lumiUnifiedModel");
    auto* composer=panel.findChild<QPlainTextEdit*>("lumiComposer");
    auto* send=panel.findChild<QPushButton*>("lumiSend");
    auto* status=panel.findChild<QLabel*>("lumiRequestStatus");
    if(!selector||!composer||!send||!status||selector->currentData().toString()!=provider||selectedModelId(selector)!=models.first())return 3;
    qInfo()<<"LIVE AI Horde catalog from official endpoint:"<<models.size()<<"models; selected:"<<selectedModelId(selector);
    composer->setPlainText("Reply with the short sentence: MotionForge connection works.");
    send->click();
    if(send->isEnabled()){qCritical()<<status->text();return 4;}
    QElapsedTimer deadline;deadline.start();
    while(!send->isEnabled()&&deadline.elapsed()<310000){
        app.processEvents(QEventLoop::AllEvents,50);QThread::msleep(20);
    }
    app.processEvents();
    const auto screenshot=qEnvironmentVariable("MF_LUMI_LIVE_SCREENSHOT");
    const auto response=panel.findChild<QFrame*>("lumiAssistantMessage");
    const auto body=response?response->findChild<QTextBrowser*>("lumiMessageBody"):nullptr;
    const QString answer=body?body->toPlainText().trimmed():QString();
    if(!send->isEnabled()||status->text()!="Response complete."||answer.isEmpty()){
        qCritical()<<"LIVE chat failed:"<<status->text()<<"elapsed ms"<<deadline.elapsed();return 6;
    }
    qInfo()<<"LIVE completion received:"<<answer.left(240)<<"elapsed ms"<<deadline.elapsed();
    if(!screenshot.isEmpty()){
        // Capture the actual provider response, not a second request or a fixture.
        QToolButton* model=panel.findChild<QToolButton*>("lumiModelPicker");
        auto* conversation=panel.findChild<QScrollArea*>("lumiConversation");
        if(!model||!conversation)return 5;
        for(int width:{280,440,640,920}){
            panel.resize(width,width==920?900:800);
            for(int i=0;i<8;++i)app.processEvents();
            auto inside=[&](QWidget* widget){
                const QPoint top=widget->mapTo(&panel,QPoint(0,0));
                return widget->isVisible()&&panel.rect().contains(QRect(top,widget->size()));
            };
            if(panel.width()!=width||!inside(composer)||!inside(model)||!inside(send)
                ||conversation->widget()->width()>conversation->viewport()->width()){
                qCritical()<<"LIVE responsive layout failed at width"<<width;return 5;
            }
            if(!panel.grab().save(screenshot+"."+QString::number(width)+".png"))return 5;
            qInfo()<<"LIVE responsive layout verified:"<<width;
        }
        panel.resize(640,800);app.processEvents();
        if(!panel.grab().save(screenshot))return 5;
    }
    return 0;
}
