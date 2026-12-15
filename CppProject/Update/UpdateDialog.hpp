#pragma once

#include "UpdateCore.hpp"
#include <functional>

class QDialog;
class QWidget;

namespace MotionForge::Updates
{
    QDialog* createDialog(const QString& version, const QString& installationDirectory,
                          bool projectSaved, QWidget* parent = nullptr);
    void scheduleStartupCheck(const QString& version, std::function<void(const Release&)> available);
}
