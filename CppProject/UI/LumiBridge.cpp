#include "LumiBridge.hpp"
#include "AIAssistant.hpp"

namespace MotionForge::AI {
QString bridge(QMainWindow* window,const QString& input,std::function<Ui::DialogTheme()> theme,
               std::function<void(QDialog*)> settings) {
    static QPointer<Panel> panel;
    static QPointer<QShortcut> toggle;
    if(!panel || panel->parentWidget()!=window) {
        if(input=="reset") return {};
        panel=new Panel(window);
        panel->runSettings=settings;
        toggle=new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_L),window);
        toggle->setAutoRepeat(false);
        toggle->setEnabled(false);
        QObject::connect(toggle,&QShortcut::activated,panel,[]{panel->setVisible(!panel->isVisible());});
    }
    if(input=="settings") panel->configure();
    else if(input=="reset") {toggle->setEnabled(false);panel->reset();}
    else if(input=="toggle") panel->setVisible(!panel->isVisible());
    else if(input=="tick") {
        toggle->setEnabled(true);
        if(panel->due()) {panel->theme(theme());return "read";}
    } else if(input.startsWith("result:")) panel->result(input.mid(7));
    else {
        const auto snapshot=QJsonDocument::fromJson(input.toUtf8()).object();
        if(snapshot.contains("epoch") && snapshot["tracks"].isArray()) return panel->exchange(snapshot);
        panel->reset();
    }
    return {};
}
}
