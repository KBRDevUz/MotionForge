#include "../../CppProject/Plugins/PluginWorkspace.hpp"
#include <QFile>
#include <cassert>
#include <iostream>

int main()
{
    using namespace MotionForge::Plugins;
    QFile sample("docs/sdk/examples/workspace.json");
    assert(sample.open(QIODevice::ReadOnly));
    const auto doc=QJsonDocument::fromJson(sample.readAll());
    assert(doc.isObject());
    auto layout=doc.object();
    RuntimeAction camera;camera.id="lens-studio";camera.target="camera";
    QVector<RuntimeAction> actions{camera};
    assert(workspaceLayout(layout,actions).size()==1);
    auto reject=[&](const QJsonObject& o,const QVector<RuntimeAction>& a){
        bool rejected=false;try{workspaceLayout(o,a);}catch(const std::exception&){rejected=true;}
        assert(rejected);
    };
    reject(layout,{});
    auto denied=camera;denied.target="render-output";reject(layout,{denied});
    auto buttons=layout.value("buttons").toArray();
    auto button=buttons.at(0).toObject();
    auto modal=button.value("modal").toObject();
    auto controls=modal.value("controls").toArray();
    auto test=[&](QJsonObject changed){
        QJsonObject next=layout;next.insert("buttons",QJsonArray{changed});reject(next,actions);
    };
    auto invalid=button;invalid.insert("placement","global");test(invalid);
    invalid=button;invalid.insert("html","<script>");test(invalid);
    auto f=controls.at(2).toObject();f.insert("step",0);
    auto badControls=controls;badControls[2]=f;
    auto badModal=modal;badModal.insert("controls",badControls);invalid=button;invalid.insert("modal",badModal);test(invalid);
    f=controls.at(2).toObject();f.insert("id","preset");badControls=controls;badControls[2]=f;
    badModal=modal;badModal.insert("controls",badControls);invalid=button;invalid.insert("modal",badModal);test(invalid);
    auto duplicate=layout;buttons.append(button);duplicate.insert("buttons",buttons);reject(duplicate,actions);
    std::cout<<"Workspace layout host validation and rejection fixtures passed.\n";
}
