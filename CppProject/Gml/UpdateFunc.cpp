#include "Generated/Scripts.hpp"
#include "AppHandler.hpp"
#include "AppWindow.hpp"
#include "../Update/UpdateDialog.hpp"

#include <QApplication>
#include <QDialog>
#include <QMessageBox>
#include <memory>

namespace CppProject
{
    StringType motionforge_version()
    {
        return MOTIONFORGE_VERSION;
    }

    void motionforge_updates_open(BoolType projectSaved)
    {
        if (App->headless) return;
        std::unique_ptr<QDialog> dialog(MotionForge::Updates::createDialog(
            MOTIONFORGE_VERSION, QCoreApplication::applicationDirPath(), projectSaved, App->mainWindow));
        App->ExecDialog(dialog.get());
    }

    void motionforge_updates_startup()
    {
        if (App->headless) return;
        MotionForge::Updates::scheduleStartupCheck(MOTIONFORGE_VERSION, [](const MotionForge::Updates::Release& release)
        {
            if (!App->headless) App->startupUpdateVersion = release.version;
        });
    }

    StringType motionforge_update_available()
    {
        return App->startupUpdateVersion;
    }
}
